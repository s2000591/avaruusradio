#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresetData.h"

#include <algorithm>
#include <cmath>

// =============================================================================
// Rakentaja
// =============================================================================

AvaruusradioProcessor::AvaruusradioProcessor()
    : AudioProcessor (BusesProperties()
                          // Instrumentti: ei äänituloa, stereolähtö.
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AvaruusradioState", createParameterLayout())
{
    for (std::size_t i = 0; i < paramTable.size(); ++i)
    {
        normalisedValues[i] = apvts.getRawParameterValue (paramTable[i].id);
        jassert (normalisedValues[i] != nullptr);
    }

    // Upotetut tehdaspresetit (factory-presets/*.avr) aakkosjärjestykseen.
    for (int i = 0; i < FactoryPresetData::namedResourceListSize; ++i)
    {
        const char* resource = FactoryPresetData::namedResourceList[i];
        int size = 0;
        const char* data = FactoryPresetData::getNamedResource (resource, size);
        const juce::String fileName = FactoryPresetData::getNamedResourceOriginalFilename (resource);
        if (data != nullptr && size > 0 && fileName.endsWithIgnoreCase (".avr"))
            embeddedPresets.push_back ({ fileName.upToLastOccurrenceOf (".", false, false), data, size });
    }
    std::sort (embeddedPresets.begin(), embeddedPresets.end(),
               [] (const EmbeddedPreset& a, const EmbeddedPreset& b) { return a.name.compareNatural (b.name) < 0; });
}

// =============================================================================
// Äänen valmistelu
// =============================================================================

void AvaruusradioProcessor::prepareToPlay (double newSampleRate, int /*samplesPerBlock*/)
{
    sampleRate = newSampleRate;

    noteHeld.fill (false);
    numHeldNotes = 0;

    smoothedVolume.reset (sampleRate, spec (Param::volume).smoothingSeconds);
    for (auto* e : { &engine, &engineRight })
        e->prepare (sampleRate,
                    spec (Param::frequency).smoothingSeconds,
                    spec (Param::fmDepth12).smoothingSeconds,
                    spec (Param::oscLevel).smoothingSeconds);
    engine.setStereoSide (-1, nullptr);
    engineRight.setStereoSide (1, &engine);
    resetVoiceState();

    safetyChain.prepare (sampleRate, getTotalNumOutputChannels());
}

void AvaruusradioProcessor::resetVoiceState()
{
    // Puhdas alkutila: gate kiinni, vaihe 0, pehmentimet suoraan nykyisiin
    // parametriarvoihin (ei ramppia vanhoista arvoista).
    modOffset.fill (0.0f);
    modSmoothed.fill (0.0f);
    for (auto& envelope : envelopes)
        envelope.reset();
    seedAutomaton();
    flexDivCounter = 0;
    flexPreviousClockHigh = false;
    readFlexParams();
    controlCounter = 0;
    // Molemmat kanavat samaan alkutilaan (Spread 0 = identtiset = mono).
    engine.reset (readEngineParams());
    engineRight.reset (readEngineParams());
    gate = 0.0f;
    smoothedVolume.setCurrentAndTargetValue (paramValue (Param::volume));
}

EngineParams AvaruusradioProcessor::readEngineParams() const noexcept
{
    EngineParams params;

    // Yleisviritys: 12 puolisävelaskelta = kaksinkertainen taajuus,
    // joten kerroin = 2^(st / 12). Sama kerroin kaikille kuudelle.
    const float tuneMultiplier = std::exp2 (paramValue (Param::tune) / 12.0f);

    for (std::size_t i = 0; i < oscFreqParams.size(); ++i)
    {
        // Oskillaattorin oma Range: LO = LFO-alue (0,05–50 Hz), HI = audioalue
        // (20–5000 Hz). Nupin 0–1-asento tulkitaan valitun alueen mukaan.
        const bool lowRange = oscHasRangeSwitch (i)
                              && juce::roundToInt (paramValue (oscRangeParams[i])) == 0;
        params.oscLowRange[i] = lowRange;

        const auto index = static_cast<std::size_t> (oscFreqParams[i]);
        params.oscFrequencyHz[i] = toRealValue (activeSpec (paramTable[index], lowRange),
                                                modulatedNormalised (oscFreqParams[i]))
                                   * tuneMultiplier;
    }

    // Parametrikerrokset (suunnitelma): nupin perusarvo -> (morph, modulaatio,
    // drift myöhemmin) -> kaaos-makro -> moottori.
    // Kaaos-makro kertoo kaikki FM-syvyydet: 100 % = nupit sellaisinaan.
    const float chaosMultiplier = paramValue (Param::chaos) / 100.0f;

    for (std::size_t i = 0; i < fmDepthParams.size(); ++i)
        params.fmDepthOctaves[i] = paramValue (fmDepthParams[i]) * chaosMultiplier;

    // Takaisinkytkennät A ja B: paikat prosentteina -> 0..1, Amount kerrotaan
    // kaaos-makrolla (suunnitelma: kaaos kertoo myös takaisinkytkentöjen määrät).
    params.feedback[0].sourcePosition = paramValue (Param::fbASource) / 100.0f;
    params.feedback[0].destPosition   = paramValue (Param::fbADest) / 100.0f;
    // Feedbackin mute/solo (I-088): pois kytketyn polun määrä 0 (liukuu pehmennyksellä).
    params.feedback[0].amountOctaves  = isFeedbackActive (0) ? paramValue (Param::fbAAmount) * chaosMultiplier : 0.0f;
    params.feedback[1].sourcePosition = paramValue (Param::fbBSource) / 100.0f;
    params.feedback[1].destPosition   = paramValue (Param::fbBDest) / 100.0f;
    params.feedback[1].amountOctaves  = isFeedbackActive (1) ? paramValue (Param::fbBAmount) * chaosMultiplier : 0.0f;

    // CLEAN (0) / RAW (1).
    params.rawMode = juce::roundToInt (paramValue (Param::aliasMode)) == 1;

    // Stereo (v2).
    params.stereoSpread   = paramValue (Param::stereoSpread) / 100.0f;
    params.stereoCoupling = paramValue (Param::stereoCoupling) / 100.0f;
    params.mixMode        = paramValue (Param::mixMode) >= 0.5f ? 1 : 0;

    // FM-tyyppi (v2, I-079): 0 = EXP, 1 = LIN, 2 = TZ.
    params.fmMode = juce::jlimit (0, 2, juce::roundToInt (paramValue (Param::fmMode)));

    // Aaltomuodot (v2, I-075): valinta SQR / W1 / W2 ja lohkojen Shape/Skew.
    for (std::size_t i = 0; i < oscWaveParams.size(); ++i)
        params.oscWave[i] = juce::jlimit (0, numWaveBlocks, juce::roundToInt (paramValue (oscWaveParams[i])));
    for (std::size_t w = 0; w < waveBlockParams.size(); ++w)
    {
        params.waves[w].shape = paramValue (waveBlockParams[w].shape) / 100.0f;
        params.waves[w].skew  = paramValue (waveBlockParams[w].skew) / 100.0f;
    }

    // Drift: määrä prosentteina -> 0..1, kierroksen kesto sekunteina.
    params.driftAmount       = paramValue (Param::driftAmount) / 100.0f;
    params.driftCycleSeconds = paramValue (Param::driftRate);

    params.tunerCutoffHz  = paramValue (Param::tunerFreq);
    params.tunerResonance = paramValue (Param::tunerReso) / 100.0f;
    params.tunerMode      = paramValue (Param::tunerMode) / 100.0f;
    params.tunerDrift     = paramValue (Param::tunerDrift) / 100.0f;

    // TAP: kuuntelukohta ja sen valintakytkimet.
    params.tapPosition = paramValue (Param::tap) / 100.0f;
    for (std::size_t i = 0; i < tapSelectParams.size(); ++i)
        params.tapSelected[i] = paramValue (tapSelectParams[i]) >= 0.5f;

    // Skannausjoukot: kytkin ON (arvo 1) = mukana skannauksessa.
    for (std::size_t k = 0; k < 2; ++k)
    {
        for (std::size_t i = 0; i < fbSourceSelectParams[k].size(); ++i)
            params.feedback[k].sourceSelected[i] = paramValue (fbSourceSelectParams[k][i]) >= 0.5f;

        for (std::size_t j = 0; j < fbDestSelectParams[k].size(); ++j)
            params.feedback[k].destSelected[j] = paramValue (fbDestSelectParams[k][j]) >= 0.5f;
    }

    // Logiikkaportit: valinnat ovat indeksejä (0–5). jlimit varmistaa, ettei
    // indeksi koskaan osoita taulukon ulkopuolelle.
    auto choiceIndex = [this] (Param p)
    {
        return juce::jlimit (0, 5, juce::roundToInt (paramValue (p)));
    };

    params.gates[0] = { choiceIndex (Param::gateAIn1), choiceIndex (Param::gateAIn2),
                        static_cast<GateType> (choiceIndex (Param::gateAType)) };
    params.gates[1] = { choiceIndex (Param::gateBIn1), choiceIndex (Param::gateBIn2),
                        static_cast<GateType> (choiceIndex (Param::gateBType)) };

    // Siirtorekisteri ja DAC.
    params.registerClock  = choiceIndex (Param::regClock);
    params.registerData   = choiceIndex (Param::regData);
    params.registerLoop   = paramValue (Param::regLoop) / 100.0f;
    params.registerSlew   = paramValue (Param::regSlew) / 100.0f;

    // Jakajat ja pituus (I-081, I-083): valintaindeksi -> arvo.
    auto divOf = [this] (Param p)
    {
        return divValues[static_cast<std::size_t> (juce::jlimit (0, numDivChoices - 1, juce::roundToInt (paramValue (p))))];
    };
    params.registerClockDiv = divOf (Param::regClockDiv);
    params.registerDataDiv  = divOf (Param::regDataDiv);
    params.registerLength   = 2 + juce::jlimit (0, 6, juce::roundToInt (paramValue (Param::regLength)));

    // DAC → viritys (I-084).
    params.dacPitchTarget = juce::roundToInt (paramValue (Param::dacPitchTarget));
    params.dacPitchRange  = juce::roundToInt (paramValue (Param::dacPitchRange));
    params.dacPitchScale  = juce::roundToInt (paramValue (Param::dacPitchScale));

    // Lähtötasot prosentteina -> 0..1.
    const float oscLevel   = paramValue (Param::oscLevel) / 100.0f;
    const float logicLevel = paramValue (Param::logicLevel) / 100.0f;
    const float dacLevel   = paramValue (Param::dacLevel) / 100.0f;

    if (isAnySolo())
    {
        // Solo: vain soolatut kuuluvat, vähintään 50 %:n tasolla (myös jos
        // tasonuppi on 0) -> osan voi kuunnella, vaikka se ei ole miksauksessa.
        auto soloLevel = [this] (SoloSource s, float level) { return solo[s].load() ? juce::jmax (level, 0.5f) : 0.0f; };
        params.oscLevel      = soloLevel (soloTap, oscLevel);
        params.gateLevels[0] = soloLevel (soloGateA, logicLevel);
        params.gateLevels[1] = soloLevel (soloGateB, logicLevel);
        params.dacLevel      = soloLevel (soloDac, dacLevel);
    }
    else
    {
        params.oscLevel   = oscLevel;
        params.gateLevels = { logicLevel * 0.5f, logicLevel * 0.5f };   // = (A + B) / 2 × Logic
        params.dacLevel   = dacLevel;
    }

    // Mute voittaa solon (kuten mikserissä).
    if (mute[soloTap].load())   params.oscLevel = 0.0f;
    if (mute[soloGateA].load()) params.gateLevels[0] = 0.0f;
    if (mute[soloGateB].load()) params.gateLevels[1] = 0.0f;
    if (mute[soloDac].load())   params.dacLevel = 0.0f;

    return params;
}

bool AvaruusradioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Vain mono- tai stereolähtö.
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

// =============================================================================
// Äänenkäsittely
// =============================================================================

void AvaruusradioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals; // estää hitaat denormaaliluvut

    const int numSamples = buffer.getNumSamples();
    buffer.clear(); // tuotamme kaiken äänen itse

    smoothedVolume.setTargetValue (paramValue (Param::volume));
    pushEngineTargets();

    // Skoopin kanavien lähteet luetaan kerran lohkossa (skooppi kiinni -> ei kirjoiteta).
    scopeActive = scope.enabled.load();
    scopeBase = scope.writeCount.load (std::memory_order_relaxed);
    for (int ch = 0; ch < ScopeBuffer::numChannels; ++ch)
    {
        const int src = scope.source[static_cast<std::size_t> (ch)].load();
        scopeSources[static_cast<std::size_t> (ch)] = (scopeActive && src >= 0 && src < ScopeBuffer::numSources)
                                                          ? src : ScopeBuffer::off;
    }

    // Gaten asetukset luetaan kerran lohkossa. Ajat ovat millisekunteja:
    // askel per näyte = 1 / (aika sekunteina * näytetaajuus).
    droneMode = juce::roundToInt (paramValue (Param::gateMode)) == 1;
    attackStep  = static_cast<float> (1000.0 / (paramValue (Param::attack)  * sampleRate));
    releaseStep = static_cast<float> (1000.0 / (paramValue (Param::release) * sampleRate));
    droneFadeStep = static_cast<float> (1.0 / (droneFadeInSeconds * sampleRate));

    // Näytetarkka MIDI: piirretään ääni tapahtumaan asti, sitten käsitellään se.
    int position = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventPos = std::clamp (metadata.samplePosition, 0, numSamples);
        renderVoice (buffer, position, eventPos);
        handleMidi (metadata.getMessage());
        position = eventPos;
    }
    renderVoice (buffer, position, numSamples);

    // Presetti vaihtui (viestisäikeessä): turvaketju hiljentää ja tekee fade-inin.
    if (presetFadeRequested.exchange (false))
        safetyChain.requestPresetFade();

    // --- Turvaketju: AINA viimeisenä, ei koskaan ohitettavissa -------------
    // NaN-vahti -> fade -> DC-esto -> limitteri -1 dBFS -> kova leikkuri ±1,0
    if (safetyChain.process (buffer))
        resetVoiceState(); // NaN/Inf löytyi: myös oma tilamme voi olla rikki

    // Skooppi: OUT L/R lopullisesta lähdöstä (turvaketjun jälkeen); sisäiset lähteet
    // kirjoitettiin jo renderVoicessa samoihin paikkoihin. Lopuksi lohko julkaistaan.
    if (scopeActive)
    {
        for (int ch = 0; ch < ScopeBuffer::numChannels; ++ch)
        {
            const int src = scopeSources[static_cast<std::size_t> (ch)];
            if (src != ScopeBuffer::out && src != ScopeBuffer::outRight)
                continue;
            const int bufferChannel = (src == ScopeBuffer::outRight && buffer.getNumChannels() > 1) ? 1 : 0;
            for (int i = 0; i < numSamples; ++i)
                scope.write (ch, scopeBase + static_cast<std::uint32_t> (i), buffer.getSample (bufferChannel, i));
        }
        scope.commit (static_cast<std::uint32_t> (numSamples));
    }

    // --- Tila käyttöliittymän LEDeille (lukitukseton, ks. UiMeters) -----------
    uiMeters.gate.store (gate);
    uiMeters.driftX.store (engine.getDriftX());
    uiMeters.driftY.store (engine.getDriftY());
    uiMeters.registerBits.store (engine.getRegisterBits());

    int highBits = 0;
    for (int i = 0; i < numOscillators; ++i)
    {
        uiMeters.oscFrequency[static_cast<std::size_t> (i)].store (engine.getOscillatorFrequency (i));
        if (engine.getOscillatorOutput (i) > 0.0f)
            highBits |= (1 << i);
    }
    uiMeters.oscHighBits.store (highBits);
    uiMeters.registerClockEdges.store (engine.getRegisterClockEdges());
    for (int g = 0; g < 2; ++g)
        uiMeters.gateEdges[static_cast<std::size_t> (g)].store (engine.getGateEdges (g));
    uiMeters.tunerGainDb.store (engine.getTunerGainDb());

    // VU-mittarit: suurin huippu talteen, kunnes UI lukee sen ("ota suurempi" ilman lukkoa).
    for (int m = 0; m < 3; ++m)
    {
        const float peak = engine.takeMeterPeak (m);
        auto& slot = uiMeters.sourcePeak[static_cast<std::size_t> (m)];
        float current = slot.load();
        while (peak > current && ! slot.compare_exchange_weak (current, peak)) {}
    }

    // Pienin limitterin vahvistus talteen, kunnes UI lukee sen (compare-exchange
    // -silmukka = "ota pienempi" ilman lukkoa).
    const float blockMin = safetyChain.getLastBlockMinLimiterGain();
    float stored = uiMeters.limiterMinGain.load();
    while (blockMin < stored && ! uiMeters.limiterMinGain.compare_exchange_weak (stored, blockMin)) {}
}

void AvaruusradioProcessor::renderVoice (juce::AudioBuffer<float>& buffer,
                                         int startSample, int endSample)
{
    // GATE: auki, kun jokin gate-nuotti on pohjassa. DRONE: aina auki.
    const float target = (droneMode || numHeldNotes > 0) ? 1.0f : 0.0f;
    const int numChannels = buffer.getNumChannels();

    // DRONE ilman nuottia: nousu vähintään 4 s (käynnistys ja GATE -> DRONE),
    // jottei kaaosdrone pamahda kerralla täyteen voimakkuuteen (I-080).
    const float riseStep = (droneMode && numHeldNotes == 0) ? std::min (attackStep, droneFadeStep) : attackStep;

    // MONO (v2 stereo): L + R summataan molempiin kanaviin.
    const bool monoOut = numChannels == 1 || paramValue (Param::stereoMono) >= 0.5f;

    for (int i = startSample; i < endSample; ++i)
    {
        // Gate liukuu kohti tavoitetta: ylös Attack-, alas Release-nopeudella.
        if (gate < target)
            gate = std::min (gate + riseStep, target);
        else if (gate > target)
            gate = std::max (gate - releaseStep, target);

        // Modulaatio ohjausnopeudella: uudet modulaatiolisäykset ja moottorin
        // tavoitearvot controlInterval näytteen välein.
        if (--controlCounter <= 0)
        {
            controlCounter = controlInterval;
            if (oscResetRequest.exchange (false))
                { engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); }
            for (int s = 0; s < 5; ++s)
                uiMeters.scanPosition[static_cast<std::size_t> (s)].store (engine.getLiveScanPosition (s));

            // FLEX: asetukset ohjausnopeudella, käsipainikkeet.
            readFlexParams();
            if (flexSeedRequest.exchange (false))
                seedAutomaton();
            if (flexStepRequest.exchange (false))
                stepAutomaton();
            updateModulation();
            pushEngineTargets();
        }

        // Moottori pyörii aina, myös gaten ollessa kiinni: ääni on kuin
        // radio, jonka voimakkuus vain nostetaan (suunnitelma).
        const float volume = smoothedVolume.getNextValue();
        // FLEX-automaatin kello: valitun oskillaattorin (L) nouseva reuna, jakajalla.
        {
            const bool clockHigh = engine.getOscillatorOutput (flexClockOsc) > 0.0f;
            if (clockHigh && ! flexPreviousClockHigh && ++flexDivCounter >= flexDivision)
            {
                flexDivCounter = 0;
                stepAutomaton();
            }
            flexPreviousClockHigh = clockHigh;
        }

        // Stereo: L ensin, R sen jälkeen (Coupling lukee L:n tämän näytteen lähdöt).
        const float engineSample = engine.renderSample();
        const float engineSampleRight = engineRight.renderSample();

        // Skooppi: moottorin sisäiset lähteet näyte kerrallaan (OUT kirjoitetaan
        // vasta turvaketjun jälkeen processBlockissa).
        // (-1 = skooppi kiinni: ei mitään. Aiemmin ehto "!= out" päästi -1:n läpi
        // ja luki oskillaattoria -2 -> kaatuminen käynnistyksessä, 21.11.2026.)
        if (scopeActive)
        {
            for (int ch = 0; ch < ScopeBuffer::numChannels; ++ch)
            {
                const int src = scopeSources[static_cast<std::size_t> (ch)];
                if (src > ScopeBuffer::out && src != ScopeBuffer::outRight)
                    scope.write (ch, scopeBase + static_cast<std::uint32_t> (i), scopeInternalValue (src));
            }
        }

        const float gain = gate * volume * maxAmplitude;
        const float sample = engineSample * gain;
        const float sampleRight = engineSampleRight * gain;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, monoOut ? 0.5f * (sample + sampleRight)
                                             : (ch == 1 ? sampleRight : sample));
    }
}

// =============================================================================
// MIDI: nuotit vain avaavat ja sulkevat gaten
// =============================================================================

void AvaruusradioProcessor::handleMidi (const juce::MidiMessage& msg)
{
    // Modulaatiolähteet (v2): modulaatiopyörä (CC1) ja aftertouch.
    if (msg.isControllerOfType (1))
        midiModWheel = static_cast<float> (msg.getControllerValue()) / 127.0f;
    else if (msg.isChannelPressure())
        midiAftertouch = static_cast<float> (msg.getChannelPressureValue()) / 127.0f;
    else if (msg.isAftertouch())
        midiAftertouch = static_cast<float> (msg.getAfterTouchValue()) / 127.0f;

    // Laukaisuoktaavien nuotit eivät vaikuta gateen. v2: C0 laukaisee ENV 1:n,
    // D0 ENV 2:n (laukaisunuottien kartta, suunnitelma). E0 varattu FLEXille.
    if ((msg.isNoteOn() || msg.isNoteOff()) && msg.getNoteNumber() < firstGateNote)
    {
        if (msg.isNoteOn())
        {
            for (std::size_t e = 0; e < envelopes.size(); ++e)
                if (msg.getNoteNumber() == envelopeParams[e].triggerNote)
                    triggerEnvelopeNow (e);

            // E0: FLEX-automaatti yksi sukupolvi eteenpäin (soitettava kello).
            if (msg.getNoteNumber() == flexStepNote)
                stepAutomaton();

            // F0: kaikkien oskillaattorien reset, näytetarkasti (v2 askel 3).
            if (msg.getNoteNumber() == resetAllNote)
                { engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); }
        }
        return;
    }

    if (msg.isNoteOn())
    {
        midiVelocity = msg.getFloatVelocity();   // modulaatiolähde VELOCITY
        auto& held = noteHeld[static_cast<std::size_t> (msg.getNoteNumber())];
        if (! held)
        {
            held = true;
            ++numHeldNotes;
        }
    }
    else if (msg.isNoteOff())
    {
        auto& held = noteHeld[static_cast<std::size_t> (msg.getNoteNumber())];
        if (held)
        {
            held = false;
            --numHeldNotes;
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        noteHeld.fill (false);
        numHeldNotes = 0; // gate liukuu hiljaisuuteen (DRONE-tilassa pysyy auki)
    }
}

// =============================================================================
// Tehdaspresetit
// =============================================================================

const juce::String AvaruusradioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return {};

    if (index < static_cast<int> (factoryPresets.size()))
        return factoryPresets[static_cast<std::size_t> (index)].name;
    return embeddedPresets[static_cast<std::size_t> (index) - factoryPresets.size()].name;
}

void AvaruusradioProcessor::setCurrentProgram (int index)
{
    // Sama presetti uudelleen ei tee mitään: jotkin hostit kutsuvat tätä
    // projektia ladattaessa, eikä tallennettua tilaa saa silloin ylikirjoittaa.
    if (index < 0 || index >= getNumPrograms() || index == currentProgram)
        return;

    loadFactoryPreset (index);
}

void AvaruusradioProcessor::loadFactoryPreset (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;

    if (index >= static_cast<int> (factoryPresets.size()))
    {
        // Upotettu .avr: sama lataus kuin LOAD-tiedostolla (puuttuvat parametrit oletusarvoon),
        // mutta ohjelmanumero ja nimi tehdaspresetin mukaan.
        const auto& preset = embeddedPresets[static_cast<std::size_t> (index) - factoryPresets.size()];
        if (auto xml = juce::XmlDocument::parse (juce::String::fromUTF8 (preset.data, preset.size)))
            applyStateXml (*xml);   // pyytää myös fade-inin
        currentProgram = index;
        userPresetName.clear();
        return;
    }

    currentProgram = index;
    userPresetName.clear();
    applyPreset (factoryPresets[static_cast<std::size_t> (index)]);
    presetFadeRequested = true;
}

void AvaruusradioProcessor::applyPreset (const Preset& preset)
{
    // Etsii presetistä parametrin arvon; nullptr = ei mainittu.
    // (Lambda = nimetön apufunktio, vrt. Pythonin lambda / sisäfunktio.)
    auto findValue = [&preset] (Param p) -> const float*
    {
        for (const auto& v : preset.values)
            if (v.param == p)
                return &v.value;
        return nullptr;
    };

    // Taajuusnupin 0–1-asento riippuu sen oman Range-kytkimen arvosta presetissä.
    auto isLowRangeInPreset = [&findValue] (Param p)
    {
        const Param rangeParam = rangeParamFor (p);
        if (rangeParam == Param::count)
            return false;

        const float* range = findValue (rangeParam);
        const float rangeValue = range != nullptr ? *range : spec (rangeParam).defaultValue;
        return juce::roundToInt (rangeValue) == 0;
    };

    for (std::size_t i = 0; i < paramTable.size(); ++i)
    {
        auto* param = apvts.getParameter (paramTable[i].id);
        const float* value = findValue (static_cast<Param> (i));
        const bool lowRange = isLowRangeInPreset (static_cast<Param> (i));

        // Mainitsematon parametri -> nupin oletusasento.
        const float normalised = value != nullptr
                                     ? toNormalised (activeSpec (paramTable[i], lowRange), *value)
                                     : param->getDefaultValue();

        param->setValueNotifyingHost (normalised);
    }
}

// =============================================================================
// Editori ja tila
// =============================================================================

juce::AudioProcessorEditor* AvaruusradioProcessor::createEditor()
{
    // Väliaikainen editori: presettivalikko + geneerinen parametrieditori.
    return new AvaruusradioEditor (*this);
}

std::unique_ptr<juce::XmlElement> AvaruusradioProcessor::createStateXml()
{
    // Mukaan tilan versionumero, jotta tulevat versiot osaavat lukea vanhan tilan.
    auto state = apvts.copyState();
    state.setProperty ("stateVersion", stateVersion, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("presetName", userPresetName, nullptr);

    // Tallennetaan JOKAISEN parametrin arvo. JUCE jättää muuten arvon pois
    // parametreilta, joita ei ole koskaan liikutettu, ja ne saisivat ladattaessa
    // silloisen oletusarvon -> vanha projekti voisi kuulostaa eri tavalla, jos
    // oletusarvoja joskus muutetaan.
    for (std::size_t i = 0; i < paramTable.size(); ++i)
    {
        auto child = state.getChildWithProperty ("id", paramTable[i].id);
        if (child.isValid())
            child.setProperty ("value", normalisedValues[i]->load(), nullptr);
    }

    return state.createXml();
}

bool AvaruusradioProcessor::applyStateXml (const juce::XmlElement& xml)
{
    if (! xml.hasTagName (apvts.state.getType()))
        return false;

    auto state = juce::ValueTree::fromXml (xml);

    // Versio 0 = vanha tila ilman versionumeroa. Tähän tulevat
    // muunnokset, jos tilan rakenne joskus muuttuu.
    [[maybe_unused]] const int loadedVersion = state.getProperty ("stateVersion", 0);

    // Puuttuvat parametrit (tallennettu ennen niiden lisäämistä) -> oletusarvo.
    // JUCE jättäisi niihin EDELLISEN tilan arvon, jolloin vanha preset kuulostaisi
    // eri tavalla sen mukaan, mitä oli ladattu ennen sitä (korjattu 23.11.2026).
    for (const auto& p : paramTable)
    {
        if (state.getChildWithProperty ("id", p.id).isValid())
            continue;
        if (auto* param = apvts.getParameter (p.id))
        {
            juce::ValueTree child ("PARAM");
            child.setProperty ("id", p.id, nullptr);
            child.setProperty ("value", param->convertFrom0to1 (param->getDefaultValue()), nullptr);
            state.appendChild (child, nullptr);
        }
    }

    currentProgram = juce::jlimit (0, getNumPrograms() - 1,
                                   static_cast<int> (state.getProperty ("program", 0)));
    userPresetName = state.getProperty ("presetName", juce::String()).toString();
    apvts.replaceState (state);

    // Tilan lataus = presetin vaihto (esim. FL:n oma preset-selain): fade-in.
    presetFadeRequested = true;
    return true;
}

void AvaruusradioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Parametrit -> XML -> binääridata, joka tallentuu DAW-projektiin.
    if (auto xml = createStateXml())
        copyXmlToBinary (*xml, destData);
}

void AvaruusradioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        applyStateXml (*xml);
}

// =============================================================================
// Tehdasfunktio: JUCEn plugin-kääreet luovat pluginin tällä.
// =============================================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AvaruusradioProcessor();
}

// =============================================================================
// Modulaatio (v2, M-36)
// =============================================================================

float AvaruusradioProcessor::modSourceValue (int source) const noexcept
{
    // Bipolaariset lähteet -1..1, MIDI-lähteet 0..1.
    if (source >= modOsc1 && source <= modOsc6)
        return engine.getOscillatorOutput (source - modOsc1);

    switch (source)
    {
        case modGateA:      return engine.getGateOutput (0);
        case modGateB:      return engine.getGateOutput (1);
        case modDac:        return engine.getDacOutput();
        case modDriftX:     return engine.getDriftX();
        case modDriftY:     return engine.getDriftY();
        case modVelocity:   return midiVelocity;
        case modWheel:      return midiModWheel;
        case modAftertouch: return midiAftertouch;
        case modEnv1:       return envelopes[0].getLevel();
        case modEnv2:       return envelopes[1].getLevel();
        case modFlex:       return flexDensity;
        default:            return 0.0f;
    }
}

void AvaruusradioProcessor::readFlexParams() noexcept
{
    auto value = [this] (Param p)
    {
        return juce::roundToInt (toRealValue (spec (p), normalisedValues[static_cast<std::size_t> (p)]->load()));
    };
    flexRuleValue = juce::jlimit (0, 255, value (Param::flexRule));
    flexClockOsc  = juce::jlimit (0, numOscillators - 1, value (Param::flexClock));
    flexDivision  = divValues[static_cast<std::size_t> (juce::jlimit (0, numDivChoices - 1, value (Param::flexClockDiv)))];
    flexTapCell   = juce::jlimit (1, flexNumCells, value (Param::flexTap)) - 1;
    flexTarget    = juce::jlimit (0, 4, value (Param::flexTrigTarget));
    flexTap2Cell  = juce::jlimit (0, flexNumCells, value (Param::flexTap2)) - 1;
}

void AvaruusradioProcessor::seedAutomaton() noexcept
{
    flexCells = flexSeedPattern;
    flexDensity = 1.0f / static_cast<float> (flexNumCells);
    uiMeters.flexCells.store (flexCells);
}

void AvaruusradioProcessor::stepAutomaton() noexcept
{
    // Uusi sukupolvi: jokaisen solun uusi tila on säännön (0–255) bitti numero
    // (vasen naapuri, solu itse, oikea naapuri) binäärilukuna 0–7. Reunat yhdessä.
    std::uint16_t next = 0;
    for (int i = 0; i < flexNumCells; ++i)
    {
        const int left   = (flexCells >> ((i + 1) % flexNumCells)) & 1;
        const int centre = (flexCells >> i) & 1;
        const int right  = (flexCells >> ((i + flexNumCells - 1) % flexNumCells)) & 1;
        const int pattern = (left << 2) | (centre << 1) | right;
        if ((flexRuleValue >> pattern) & 1)
            next = static_cast<std::uint16_t> (next | (1u << i));
    }

    // Kuollut rivi kylvetään uudelleen, ettei automaatti jää hiljaiseksi.
    flexCells = next != 0 ? next : flexSeedPattern;

    int alive = 0;
    for (int i = 0; i < flexNumCells; ++i)
        alive += (flexCells >> i) & 1;
    flexDensity = static_cast<float> (alive) / static_cast<float> (flexNumCells);
    uiMeters.flexCells.store (flexCells);

    // Triggeri: Tap-solu elossa tässä sukupolvessa (sarake luetaan rytmiksi).
    // ENV 1+2: Tap 1 -> ENV 1 ja Tap 2 -> ENV 2 (I-098; LINK = sama solu kuin Tap 1),
    // jolloin samasta automaatista saa kaksi eri rytmiä.
    auto isAlive = [this] (int cell) { return ((flexCells >> cell) & 1) != 0; };
    const bool tap1 = isAlive (flexTapCell);
    const bool tap2 = isAlive (flexTap2Cell >= 0 ? flexTap2Cell : flexTapCell);

    bool fired = false;
    switch (flexTarget)
    {
        case 1: if (tap1) { triggerEnvelopeNow (0); fired = true; } break;
        case 2: if (tap1) { triggerEnvelopeNow (1); fired = true; } break;
        case 3:
            if (tap1) { triggerEnvelopeNow (0); fired = true; }
            if (tap2) { triggerEnvelopeNow (1); fired = true; }
            break;
        case 4: if (tap1) { engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); fired = true; } break;
        default: fired = tap1; break;   // OFF: LED vilkkuu silti Tap 1:n tahdissa
    }
    if (fired)
        uiMeters.flexTriggers.fetch_add (1);
}

float AvaruusradioProcessor::scopeInternalValue (int source) const noexcept
{
    // Skoopin sisäiset lähteet (L-kanavan moottori). Drift, envelopet, MOD ja
    // AUTOMATA päivittyvät ohjausnopeudella; skooppi näyttää ne portaina.
    switch (source)
    {
        case ScopeBuffer::gateA:    return engine.getGateOutput (0);
        case ScopeBuffer::gateB:    return engine.getGateOutput (1);
        case ScopeBuffer::dac:      return engine.getDacOutput();
        case ScopeBuffer::driftX:   return engine.getDriftX();
        case ScopeBuffer::driftY:   return engine.getDriftY();
        case ScopeBuffer::env1:     return envelopes[0].getLevel();
        case ScopeBuffer::env2:     return envelopes[1].getLevel();
        case ScopeBuffer::mod1:     return modSmoothed[0];
        case ScopeBuffer::mod2:     return modSmoothed[1];
        case ScopeBuffer::automata: return flexDensity;
        default: break;
    }
    if (source >= ScopeBuffer::osc1 && source <= ScopeBuffer::osc6)
        return engine.getOscillatorOutput (source - ScopeBuffer::osc1);
    return 0.0f;
}

void AvaruusradioProcessor::triggerEnvelopeNow (std::size_t index) noexcept
{
    // DECAY-envelopen Random: huippu arvotaan välille (1 - Random)..1.
    const auto& params = envelopeParams[index];
    float peak = 1.0f;
    if (params.random != Param::count)
    {
        const float random = toRealValue (spec (params.random), normalisedValues[static_cast<std::size_t> (params.random)]->load()) / 100.0f;
        peak = 1.0f - random * envelopeRandom.nextFloat();
    }
    envelopes[index].trigger (peak);
}

void AvaruusradioProcessor::updateModulation() noexcept
{
    modOffset.fill (0.0f);

    // Parametrit luetaan ilman modulaatiota (ei silmukoita).
    auto baseValue = [this] (Param p)
    {
        return toRealValue (spec (p), normalisedValues[static_cast<std::size_t> (p)]->load());
    };

    // --- Envelopet (v2 askel 2) ensin, jotta MOD-paikat näkevät tämän askeleen arvon.
    const double controlSeconds = static_cast<double> (controlInterval) / sampleRate;
    for (std::size_t e = 0; e < envelopes.size(); ++e)
    {
        const auto& params = envelopeParams[e];
        if (envTriggerRequest[e].exchange (false))
            triggerEnvelopeNow (e);

        auto seconds = [&baseValue] (Param p) { return p == Param::count ? 0.0 : baseValue (p) * 0.001; };
        const float level = envelopes[e].process (controlSeconds, seconds (params.attack), seconds (params.hold),
                                                  seconds (params.decay));
        uiMeters.envValue[e].store (level);
    }

    for (std::size_t k = 0; k < modSlotParams.size(); ++k)
    {
        const auto& slot = modSlotParams[k];

        // Paikan omat parametrit luetaan ilman modulaatiota (ei silmukoita).
        auto base = [this] (Param p)
        {
            return toRealValue (spec (p), normalisedValues[static_cast<std::size_t> (p)]->load());
        };

        const int source = juce::roundToInt (base (slot.from));
        const Param target = modTargetParam (juce::roundToInt (base (slot.to)));
        const float amount = base (slot.amount) / 100.0f;
        const float smoothMs = base (slot.smooth);

        // Smooth: yksinapainen pehmennys ohjausnopeudella (0 ms = raaka).
        const float raw = modSourceValue (source);
        const float coefficient = smoothMs <= 0.0f
            ? 1.0f
            : 1.0f - std::exp (-static_cast<float> (controlInterval)
                               / (smoothMs * 0.001f * static_cast<float> (sampleRate)));
        modSmoothed[k] += coefficient * (raw - modSmoothed[k]);
        uiMeters.modValue[k].store (modSmoothed[k]);

        if (target != Param::count && source != modNone)
            modOffset[static_cast<std::size_t> (target)] += amount * modSmoothed[k];
    }

    // --- Envelopejen suorat kohteet MOD-paikkojen jälkeen, jotta MOD voi moduloida
    // envelopen Amountia (kohteet ENV 1 AMOUNT / ENV 2 AMOUNT).
    for (std::size_t e = 0; e < envelopes.size(); ++e)
    {
        const auto& params = envelopeParams[e];
        const Param target = modTargetParam (juce::roundToInt (baseValue (params.target)));
        if (target == Param::count)
            continue;

        // Amount + sitä moduloiva lisäys (0–1-asteikolla), rajattuna.
        const auto a = static_cast<std::size_t> (params.amount);
        const float amountNormalised = juce::jlimit (0.0f, 1.0f, normalisedValues[a]->load() + modOffset[a]);
        const float amount = toRealValue (spec (params.amount), amountNormalised) / 100.0f;
        modOffset[static_cast<std::size_t> (target)] += amount * envelopes[e].getLevel();
    }
}

void AvaruusradioProcessor::pushEngineTargets() noexcept
{
    applyModulation = false;
    const auto base = readEngineParams();
    applyModulation = true;
    const auto modulated = readEngineParams();
    engine.setTargets (base, modulated);
    engineRight.setTargets (base, modulated);
}
