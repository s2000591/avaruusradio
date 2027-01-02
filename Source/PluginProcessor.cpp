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

    // Morphin kulmanuotit (F1–B1) asettavat X/Y:n viestisäikeessä (v3 build 2).
    startTimerHz (30);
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
    for (auto& slot : rxSlots)   // v4: muisti varataan tässä (ei äänisäikeessä)
        slot.prepare (sampleRate);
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
    for (auto& lfo : lfos)
        lfo.reset();
    lfoOut = {};
    previousModOffset.fill (0.0f);
    automataTicked = midiNoteTicked = false;
    lastGateEdgeCounts = { engine.getGateEdges (0), engine.getGateEdges (1) };
    regSyncFreePosition = 0.0;
    regSyncLastStep = -1;
    trigGatePreviousHigh = false;
    trigSyncFreePosition = 0.0;
    trigSyncLastStep = -1;
    compareHigh = false;
    euclidStep = 0;
    chanceHistory = 0;
    trigRandom.setSeed (20261130);
    seedLife();
    for (auto& slot : rxSlots)
        slot.reset();
    updateRxSlots();
    regBitPrevious = false;
    regBitValue = 0.0f;
    seedAutomaton();
    flexDivCounter = 0;
    flexPreviousClockHigh = false;
    readFlexParams();
    controlCounter = 0;
    // Molemmat kanavat samaan alkutilaan (Spread 0 = identtiset = mono).
    engine.reset (readEngineParams());
    engineRight.reset (readEngineParams());
    gate = 0.0f;
    keysMode = paramValue (Param::receiverMode) >= 0.5f;
    receivers.prepare (sampleRate, keysMode);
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
        // Virityslukko (I-091): lukittu oskillaattori ei seuraa Tunea (FM, Drift ja MOD toimivat).
        const bool locked = paramValue (oscLockParams[i]) >= 0.5f;
        params.tuneLocked[i] = locked;

        // Oskillaattorin oma Range: LO = LFO-alue (0,05–50 Hz), HI = audioalue
        // (20–5000 Hz). Nupin 0–1-asento tulkitaan valitun alueen mukaan.
        const bool lowRange = oscHasRangeSwitch (i)
                              && juce::roundToInt (paramValue (oscRangeParams[i])) == 0;
        params.oscLowRange[i] = lowRange;

        const auto index = static_cast<std::size_t> (oscFreqParams[i]);
        params.oscFrequencyHz[i] = toRealValue (activeSpec (paramTable[index], lowRange),
                                                modulatedNormalised (oscFreqParams[i]))
                                   * (locked ? 1.0f : tuneMultiplier);

        // Mikserin taso (I-099), pan ja mute / solo (v4 build 3).
        params.oscMixLevel[i] = paramValue (oscLevelParams[i]) / 100.0f;
        params.oscPan[i] = paramValue (oscPanParams[i]) / 100.0f;
        bool anyOscSolo = false;
        for (const auto& so : oscSolo)
            anyOscSolo = anyOscSolo || so.load();
        if (oscMute[i].load() || (anyOscSolo && ! oscSolo[i].load()))
            params.oscMixLevel[i] = 0.0f;
    }

    // Pulssinleveys (I-117) prosentteina -> 0..1.
    params.pulseWidth = paramValue (Param::pulseWidth) / 100.0f;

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
    params.driftType         = juce::jlimit (0, 4, juce::roundToInt (paramValue (Param::driftType)));   // v4
    params.driftCharacter    = paramValue (Param::driftCharacter) / 100.0f;
    params.driftSpread       = paramValue (Param::driftSpread) / 100.0f;

    params.tunerCutoffHz  = paramValue (Param::tunerFreq);
    params.tunerResonance = paramValue (Param::tunerReso) / 100.0f;
    params.tunerMode      = paramValue (Param::tunerMode) / 100.0f;
    params.tunerDrift     = paramValue (Param::tunerDrift) / 100.0f;
    params.tunerType      = juce::roundToInt (paramValue (Param::tunerType)) == 1 ? 1 : 0;   // v4 build 4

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

    // v4 build 1: porttien jakajat, rekisterin lähteet ja tilat, takaisinkytkentä logiikkaan.
    auto gateDivOf = [this] (Param p)
    {
        return gateDivValues[static_cast<std::size_t> (juce::jlimit (0, 4, juce::roundToInt (paramValue (p))))];
    };
    params.gates[0].div = gateDivOf (Param::gateADiv);
    params.gates[1].div = gateDivOf (Param::gateBDiv);
    params.registerClockSource = juce::jlimit (0, static_cast<int> (regClockSync), juce::roundToInt (paramValue (Param::regClockSrc)));
    params.registerDataSource  = juce::jlimit (0, 2, juce::roundToInt (paramValue (Param::regDataSrc)));
    params.registerLoopXor     = juce::roundToInt (paramValue (Param::regLoopMode)) == 1;
    params.registerAnalog      = juce::roundToInt (paramValue (Param::regMode)) == 1;
    params.feedbackLogic[0]    = isFeedbackActive (0) ? paramValue (Param::fbALogic) / 100.0f : 0.0f;
    params.feedbackLogic[1]    = isFeedbackActive (1) ? paramValue (Param::fbBLogic) / 100.0f : 0.0f;

    // DAC → viritys (I-084).
    params.dacPitchTarget = juce::roundToInt (paramValue (Param::dacPitchTarget));
    params.dacPitchRange  = juce::roundToInt (paramValue (Param::dacPitchRange));
    params.dacPitchScale  = juce::roundToInt (paramValue (Param::dacPitchScale));

    // Lähtötasot prosentteina -> 0..1.
    const float oscLevel   = paramValue (Param::oscLevel) / 100.0f;
    const float logicLevel = paramValue (Param::logicLevel) / 100.0f;
    const float dacLevel   = paramValue (Param::dacLevel) / 100.0f;
    // v4.1 (I-107): portin oma taso kertoo yhteisen Logic-tason (100 % = ennallaan).
    const float gateALevel = logicLevel * (paramValue (Param::gateALevel) / 100.0f);
    const float gateBLevel = logicLevel * (paramValue (Param::gateBLevel) / 100.0f);

    if (isAnySolo())
    {
        // Solo: vain soolatut kuuluvat, vähintään 50 %:n tasolla (myös jos
        // tasonuppi on 0) -> osan voi kuunnella, vaikka se ei ole miksauksessa.
        auto soloLevel = [this] (SoloSource s, float level) { return solo[s].load() ? juce::jmax (level, 0.5f) : 0.0f; };
        params.oscLevel      = soloLevel (soloTap, oscLevel);
        params.gateLevels[0] = soloLevel (soloGateA, gateALevel);
        params.gateLevels[1] = soloLevel (soloGateB, gateBLevel);
        params.dacLevel      = soloLevel (soloDac, dacLevel);
    }
    else
    {
        params.oscLevel   = oscLevel;
        params.gateLevels = { gateALevel * 0.5f, gateBLevel * 0.5f };   // = (A + B) / 2 × Logic
        params.dacLevel   = dacLevel;
    }

    // Mute voittaa solon (kuten mikserissä).
    if (mute[soloTap].load())   params.oscLevel = 0.0f;
    if (mute[soloGateA].load()) params.gateLevels[0] = 0.0f;
    if (mute[soloGateB].load()) params.gateLevels[1] = 0.0f;
    if (mute[soloDac].load())   params.dacLevel = 0.0f;

    return params;
}

juce::String AvaruusradioProcessor::randomTagline()
{
    static constexpr const char* places[] { "station", "observatory", "lab", "probe", "testbed", "proving ground", "receiver" };
    static constexpr const char* lines[] { "alien ambience generator", "deep space drone synthesizer", "interstellar static receiver",
                                           "cosmic background hum machine", "orbital noise transmitter", "signals from nowhere",
                                           "unidentified frequency source", "numbers station for nobody",
                                           "long-range listening device", "radio telescope for your DAW" };
    juce::Random random;   // siemen kellosta: eri joka latauksella
    return juce::String ("space noise ") + places[random.nextInt (static_cast<int> (std::size (places)))]
         + juce::String (juce::CharPointer_UTF8 (" \xc2\xb7 ")) + lines[random.nextInt (static_cast<int> (std::size (lines)))];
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

    // Hostin tahti LFO:jen SYNC-tilaa varten (ei tahtia -> 120 BPM, vapaa kulku).
    hostPlaying = false;
    if (auto* playHead = getPlayHead())
        if (const auto position = playHead->getPosition())
        {
            if (const auto bpm = position->getBpm())
                hostBpm = juce::jlimit (20.0, 400.0, *bpm);
            if (const auto ppq = position->getPpqPosition())
            {
                hostPpqAtBlockStart = *ppq;
                hostPlaying = position->getIsPlaying();
            }
        }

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
    keysMode = paramValue (Param::receiverMode) >= 0.5f;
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
    uiMeters.gate.store (keysMode ? receivers.level() : gate);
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
            sampleInBlock = i;
            if (oscResetRequest.exchange (false))
                { engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); }
            for (int s = 0; s < 5; ++s)
                uiMeters.scanPosition[static_cast<std::size_t> (s)].store (engine.getLiveScanPosition (s));

            // FLEX: asetukset ohjausnopeudella, käsipainikkeet.
            readFlexParams();
            if (flexSeedRequest.exchange (false))
            {
                seedAutomaton();
                seedLife();          // v4: SEED kylvää myös LIFE-ruudukon
                euclidStep = 0;
            }
            if (flexStepRequest.exchange (false))
                stepTriggerMode();
            updateModulation();
            updateMorph (static_cast<double> (controlInterval) / sampleRate);   // v3 build 2
            updateRegisterClockAndBit (static_cast<double> (controlInterval) / sampleRate);   // v4 build 1
            updateTriggerPanel (static_cast<double> (controlInterval) / sampleRate);          // v4 build 2
            updateRxSlots();                                                                    // v4 build 3
            pushEngineTargets();
        }

        // Moottori pyörii aina, myös gaten ollessa kiinni: ääni on kuin
        // radio, jonka voimakkuus vain nostetaan (suunnitelma).
        const float volume = smoothedVolume.getNextValue();
        // FLEX-automaatin kello: valitun oskillaattorin (L) nouseva reuna, jakajalla.
        // v4: kellolähde OSC (kuten ennen) tai portti; MIDI ja SYNC tulevat muualta.
        if (trigClockSourceValue == trigClockOsc)
        {
            const bool clockHigh = engine.getOscillatorOutput (flexClockOsc) > 0.0f;
            if (clockHigh && ! flexPreviousClockHigh)
                clockTriggerPanel();
            flexPreviousClockHigh = clockHigh;
        }
        else if (trigClockSourceValue == trigClockGateA || trigClockSourceValue == trigClockGateB)
        {
            const bool clockHigh = engine.getGateOutput (trigClockSourceValue == trigClockGateA ? 0 : 1) > 0.0f;
            if (clockHigh && ! trigGatePreviousHigh)
                clockTriggerPanel();
            trigGatePreviousHigh = clockHigh;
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
        float sample = engineSample * gain;
        float sampleRight = engineSampleRight * gain;

        // Yksi lähetys, neljä kosketinkohtaista vastaanotinta. Sama turvaketju ja RX-hännät.
        receivers.mix (keysMode, engineSample, engineSampleRight, volume * maxAmplitude,
                       attackStep, releaseStep, midiModWheel, sample, sampleRight);

        // v4 build 3: RX 1 -> RX 2 (kirjaston radioefektit). Gaten jälkeen, jotta kaiut
        // soivat loppuun nuotin päätyttyä; turvaketju tulee aina näiden jälkeen.
        // OFF-asennossa efektipaikka ei koske signaaliin (vanhat soundit ennallaan).
        if (rxSlots[0].isActive() || rxSlots[1].isActive())
        {
            kfx::RxContext context;
            context.bitA = engine.getGateOutput (0) > 0.0f;
            context.bitB = engine.getGateOutput (1) > 0.0f;
            context.bitC = regBitValue > 0.0f;
            context.drift = engine.getDriftX();
            double l = sample, r = sampleRight;
            for (auto& slot : rxSlots)
                slot.process (l, r, context);
            sample = static_cast<float> (l);
            sampleRight = static_cast<float> (r);
        }

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, monoOut ? 0.5f * (sample + sampleRight)
                                             : (ch == 1 ? sampleRight : sample));
    }
}

// =============================================================================
// MIDI: alkuperäinen gate, valinnaiset vastaanottimet ja yhteiset kellot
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
                stepTriggerMode();   // v4: valitun moodin askel

            // F0: kaikkien oskillaattorien reset, näytetarkasti (v2 askel 3).
            if (msg.getNoteNumber() == resetAllNote)
                { engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); }

            // F1 / G1 / A1 / B1: Morph kulmaan A / B / C / D (I-011). Viestisäie asettaa
            // X/Y-parametrit (näkyy nupeissa ja DAW:ssa), Glide liu'uttaa.
            for (int c = 0; c < numMorphSnapshots; ++c)
                if (msg.getNoteNumber() == morphCornerNotes[static_cast<std::size_t> (c)])
                    morphCornerRequest = c;
        }
        return;
    }

    if (msg.isNoteOn())
    {
        midiVelocity = msg.getFloatVelocity();   // modulaatiolähde VELOCITY
        receivers.noteOn (msg.getChannel(), msg.getNoteNumber(), midiVelocity);
        midiNoteTicked = true;                   // STEPS-kello MIDI (v3)
        if (regClockSourceCached == regClockMidi)  // v4: rekisterin MIDI-kello (sama sääntö kuin STEPSillä)
            { engine.tickRegisterClock(); engineRight.tickRegisterClock(); }
        if (trigClockSourceValue == trigClockMidi)  // v4: TRIGGER-paneelin MIDI-kello
            clockTriggerPanel();
        auto& held = noteHeld[static_cast<std::size_t> (msg.getNoteNumber())];
        if (! held)
        {
            held = true;
            ++numHeldNotes;
        }
    }
    else if (msg.isNoteOff())
    {
        receivers.noteOff (msg.getChannel(), msg.getNoteNumber());
        auto& held = noteHeld[static_cast<std::size_t> (msg.getNoteNumber())];
        if (held)
        {
            held = false;
            --numHeldNotes;
        }
    }
    else if (msg.isControllerOfType (64) || msg.isControllerOfType (121))
    {
        receivers.sustain (msg.getChannel(), msg.isControllerOfType (64) && msg.getControllerValue() >= 64);
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        receivers.allOff (msg.isAllSoundOff());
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

std::unique_ptr<juce::XmlElement> AvaruusradioProcessor::createStateXml (bool includeBookmarks)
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

    auto xml = state.createXml();
    if (xml != nullptr)
        writeMorphXml (*xml, includeBookmarks);   // v3: snapshotit (+ kirjanmerkit)
    return xml;
}

bool AvaruusradioProcessor::applyStateXml (const juce::XmlElement& xml)
{
    if (! xml.hasTagName (apvts.state.getType()))
        return false;

    auto state = juce::ValueTree::fromXml (xml);

    // v3: Morph-snapshotit ja kirjanmerkit omista elementeistään; ne eivät kuulu APVTS:n puuhun.
    readMorphXml (xml);
    for (auto type : { "MORPH", "BOOKMARKS" })
        if (auto child = state.getChildWithName (type); child.isValid())
            state.removeChild (child, nullptr);

    // Versio 0 = vanha tila ilman versionumeroa. Tähän tulevat
    // muunnokset, jos tilan rakenne joskus muuttuu.
    const int loadedVersion = state.getProperty ("stateVersion", 0);

    // v3 (stateVersion 2): TRIGGER-paneelin kohde siirtyi uuteen parametriin trigDest.
    // Vanha flexTrigTarget (OFF|ENV 1|ENV 2|ENV 1+2|RESET) muunnetaan uuteen listaan.
    if (loadedVersion < 2 && ! state.getChildWithProperty ("id", ParamIDs::trigDest).isValid())
    {
        const auto old = state.getChildWithProperty ("id", ParamIDs::flexTrigTarget);
        if (old.isValid())
        {
            // Tallennettu "value" on 0–1-asento (DAW:n arvo); muunnos taulukon kautta.
            const float oldNormalised = static_cast<float> (old.getProperty ("value", 0.0f));
            const int oldIndex = juce::jlimit (0, 4, juce::roundToInt (toRealValue (spec (Param::flexTrigTarget), oldNormalised)));
            static constexpr int mapping[] { trigOff, trigEnv1, trigEnv2, trigEnv12, trigReset };
            juce::ValueTree child ("PARAM");
            child.setProperty ("id", ParamIDs::trigDest, nullptr);
            child.setProperty ("value", toNormalised (spec (Param::trigDest), static_cast<float> (mapping[oldIndex])), nullptr);
            state.appendChild (child, nullptr);
        }
    }

    // v4 (stateVersion 3): LFO- ja envelope-moodit siirtyivät uusiin parametreihin, joiden
    // listat ovat pidempiä (PENDULUM, LORENZ, S&H). Vanha valinta kopioidaan indeksinä
    // (järjestys sama, uudet moodit lopussa).
    if (loadedVersion < 3)
    {
        auto migrate = [&state] (Param oldParam, Param newParam)
        {
            if (state.getChildWithProperty ("id", spec (newParam).id).isValid())
                return;
            const auto old = state.getChildWithProperty ("id", spec (oldParam).id);
            if (! old.isValid())
                return;
            const float oldNormalised = static_cast<float> (old.getProperty ("value", 0.0f));
            const float index = static_cast<float> (juce::roundToInt (toRealValue (spec (oldParam), oldNormalised)));
            juce::ValueTree child ("PARAM");
            child.setProperty ("id", spec (newParam).id, nullptr);
            child.setProperty ("value", toNormalised (spec (newParam), index), nullptr);
            state.appendChild (child, nullptr);
        };
        for (const auto& l : lfoParams)      migrate (l.oldMode, l.mode);
        for (const auto& e : envelopeParams) migrate (e.oldMode, e.mode);
    }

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
        case modEnv1:       return envelopeOutput (0);
        case modEnv2:       return envelopeOutput (1);
        case modEnv3:       return envelopeOutput (2);
        case modEnv4:       return envelopeOutput (3);
        case modLfo1X:      return lfoOut[0].x;
        case modLfo1Y:      return lfoOut[0].y;
        case modLfo2X:      return lfoOut[1].x;
        case modLfo2Y:      return lfoOut[1].y;
        case modFlex:       return flexDensity;
        case modRegBit:     return regBitValue;
        default:            return 0.0f;
    }
}

void AvaruusradioProcessor::readFlexParams() noexcept
{
    auto value = [this] (Param p)
    {
        return juce::roundToInt (toRealValue (spec (p), baseNormalised (static_cast<std::size_t> (p))));
    };
    flexRuleValue = juce::jlimit (0, 255, value (Param::flexRule));
    flexClockOsc  = juce::jlimit (0, numOscillators - 1, value (Param::flexClock));
    flexDivision  = divValues[static_cast<std::size_t> (juce::jlimit (0, numDivChoices - 1, value (Param::flexClockDiv)))];
    flexTapCell   = juce::jlimit (1, flexNumCells, value (Param::flexTap)) - 1;
    flexTarget    = juce::jlimit (0, static_cast<int> (trigReset), value (Param::trigDest));   // v3: TrigDest
    flexTap2Cell  = juce::jlimit (0, flexNumCells, value (Param::flexTap2)) - 1;

    // v4 build 2
    const int newMode = juce::jlimit (0, static_cast<int> (trigModeChance), value (Param::trigMode));
    if (newMode != trigModeValue && newMode == trigModeLife)
        seedLife();
    trigModeValue        = newMode;
    trigClockSourceValue = juce::jlimit (0, static_cast<int> (trigClockGateB), value (Param::trigClockSrc));
    trigStepsValue       = juce::jlimit (1, 16, value (Param::trigSteps));
    trigHitsValue        = juce::jlimit (0, 16, juce::roundToInt (paramValue (Param::trigHits)));   // MOD-kohde
    trigRotateValue      = juce::jlimit (0, 15, value (Param::trigRotate));
    trigChanceValue      = paramValue (Param::trigChance) / 100.0f;   // MOD-kohde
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

    automataTicked = true;   // STEPS-kello AUTOMATA (v3)
    fireTriggers (tap1, tap2);
}

void AvaruusradioProcessor::fireTriggers (bool tap1, bool tap2, int guardEnvelope) noexcept
{
    // v3 (trigDest): yksittäinen envelope Tap 1:stä (TRIG A); parit (ENV 1+2, ENV 3+4) Tap 1 -> ensimmäinen,
    // Tap 2 (TRIG B) -> toinen. Envelopet eivät laukaise mitään eteenpäin, joten ketju ei voi kiertää silmukkaa.
    // v4: guardEnvelope = COMPAREn lähteenä oleva envelope; sitä ei laukaista (suora kehä).
    auto triggerEnv = [this, guardEnvelope] (std::size_t e)
    {
        if (static_cast<int> (e) != guardEnvelope)
            triggerEnvelopeNow (e);
    };
    bool fired = false;
    switch (flexTarget)
    {
        case trigEnv1: case trigEnv2: case trigEnv3: case trigEnv4:
            if (tap1) { triggerEnv (static_cast<std::size_t> (flexTarget - trigEnv1)); fired = true; }
            break;
        case trigEnv12: case trigEnv34:
        {
            const std::size_t first = flexTarget == trigEnv12 ? 0 : 2;
            if (tap1) { triggerEnv (first); fired = true; }
            if (tap2) { triggerEnv (first + 1); fired = true; }
            break;
        }
        case trigReset: if (tap1) { engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); fired = true; } break;
        default: fired = tap1; break;   // OFF: LED vilkkuu silti Tap 1:n tahdissa
    }
    if (fired)
        uiMeters.flexTriggers.fetch_add (1);
}

// =============================================================================
// v4 build 2: TRIGGER-paneelin moodit
// =============================================================================

void AvaruusradioProcessor::clockTriggerPanel() noexcept
{
    if (trigModeValue == trigModeCompare)
        return;   // COMPARE ei käytä kelloa
    if (++flexDivCounter >= flexDivision)
    {
        flexDivCounter = 0;
        stepTriggerMode();
    }
}

void AvaruusradioProcessor::stepTriggerMode() noexcept
{
    switch (trigModeValue)
    {
        case trigModeLife:
            stepLife();
            break;

        case trigModeEuclid:
        {
            // Euklidinen rytmi: Hits iskua jaettuna tasaisesti Steps askeleelle, Rotate siirtää.
            // TRIG A = isku, TRIG B = väli (komplementti).
            euclidStep = (euclidStep + 1) % trigStepsValue;
            auto isHit = [this] (int i)
            {
                return trigHitsValue > 0 && ((i + trigRotateValue) * trigHitsValue) % trigStepsValue < trigHitsValue;
            };
            const bool hit = isHit (euclidStep);
            int pattern = 0;
            for (int i = 0; i < trigStepsValue; ++i)
                if (isHit (i))
                    pattern |= 1 << i;
            uiMeters.flexCells.store (pattern);
            uiMeters.trigStep.store (euclidStep);
            flexDensity = hit ? 1.0f : 0.0f;
            automataTicked = true;
            fireTriggers (hit, ! hit);
            break;
        }

        case trigModeChance:
        {
            // Bernoulli-portti (Branches-henkinen): jokainen pulssi A:lle todennäköisyydellä Chance, muuten B:lle.
            const bool toA = trigRandom.nextFloat() < trigChanceValue;
            chanceHistory = static_cast<std::uint16_t> ((chanceHistory << 1) | (toA ? 1 : 0));
            uiMeters.flexCells.store (chanceHistory);
            flexDensity = toA ? 1.0f : 0.0f;
            automataTicked = true;
            fireTriggers (toA, ! toA);
            break;
        }

        case trigModeCompare:
            break;

        default:   // AUTOMATA
            stepAutomaton();
            break;
    }
}

void AvaruusradioProcessor::seedLife() noexcept
{
    // Satunnainen n. 35 %:n täyttö (kiinteä siemen -> toistettavissa SEEDillä).
    lifeCells = 0;
    for (int i = 0; i < 64; ++i)
        if (trigRandom.nextFloat() < 0.35f)
            lifeCells |= std::uint64_t { 1 } << i;
    lifePrevious = lifePrevious2 = 0;
    lifePopulation = 0;
    for (int i = 0; i < 64; ++i)
        lifePopulation += static_cast<int> ((lifeCells >> i) & 1u);
}

void AvaruusradioProcessor::stepLife() noexcept
{
    // Game of Life 8 × 8, reunat yhdessä (torus), säännöt B3/S23.
    auto alive = [this] (int r, int c) { return static_cast<int> ((lifeCells >> (((r + 8) % 8) * 8 + (c + 8) % 8)) & 1u); };
    std::uint64_t next = 0;
    int population = 0;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
        {
            int n = 0;
            for (int dr = -1; dr <= 1; ++dr)
                for (int dc = -1; dc <= 1; ++dc)
                    if (dr != 0 || dc != 0)
                        n += alive (r + dr, c + dc);
            const bool live = alive (r, c) ? (n == 2 || n == 3) : n == 3;
            if (live)
            {
                next |= std::uint64_t { 1 } << (r * 8 + c);
                ++population;
            }
        }

    // Kuollut, pysähtynyt tai kahden tilan välillä vilkkuva ruudukko kylvetään uudelleen.
    lifePrevious2 = lifePrevious;
    lifePrevious = lifeCells;
    lifeCells = next;
    if (next == 0 || next == lifePrevious || next == lifePrevious2)
    {
        seedLife();
        population = lifePopulation;
    }

    // TRIG A = populaatio kasvoi, TRIG B = väheni.
    const bool grew = population > lifePopulation;
    const bool shrank = population < lifePopulation;
    lifePopulation = population;
    flexDensity = static_cast<float> (population) / 64.0f;
    uiMeters.flexCells.store (static_cast<int> ((lifeCells >> 24) & 0xFFFFu));   // keskimmäiset rivit 4–5
    automataTicked = true;
    fireTriggers (grew, shrank);
}

float AvaruusradioProcessor::compareSourceValue (int source) const noexcept
{
    if (source >= cmpOsc1 && source <= cmpOsc6)
        return engine.getOscillatorOutput (source - cmpOsc1);
    switch (source)
    {
        case cmpGateA:  return engine.getGateOutput (0);
        case cmpGateB:  return engine.getGateOutput (1);
        case cmpDac:    return engine.getDacOutput();
        case cmpDriftX: return engine.getDriftX();
        case cmpDriftY: return engine.getDriftY();
        case cmpLfo1X:  return lfoOut[0].x;
        case cmpLfo1Y:  return lfoOut[0].y;
        case cmpLfo2X:  return lfoOut[1].x;
        case cmpLfo2Y:  return lfoOut[1].y;
        case cmpEnv1: case cmpEnv2: case cmpEnv3: case cmpEnv4:
            return envelopeOutput (static_cast<std::size_t> (source - cmpEnv1));
        default:        return 0.0f;
    }
}

void AvaruusradioProcessor::updateRxSlots() noexcept
{
    // Asetukset ohjausnopeudella. A on MOD-kohde (RX 1 A, RX 2 A).
    for (std::size_t k = 0; k < rxSlots.size(); ++k)
    {
        const auto& p = rxSlotParams[k];
        const int type = juce::jlimit (0, static_cast<int> (kfx::rxCount) - 1, juce::roundToInt (paramValue (p.type)));
        rxSlots[k].set (type, paramValue (p.mix) / 100.0, paramValue (p.a) / 100.0, paramValue (p.b) / 100.0);
    }
}

void AvaruusradioProcessor::updateTriggerPanel (double controlSeconds) noexcept
{
    auto real = [this] (Param p) { return toRealValue (spec (p), baseNormalised (static_cast<std::size_t> (p))); };

    if (trigModeValue != trigModeEuclid)
        uiMeters.trigStep.store (-1);

    // SYNC-kello: pulssi jokaisen tahtijaon alussa (kuten rekisterissä).
    if (trigClockSourceValue == trigClockSync)
    {
        const double beats = lfoDivBeats[static_cast<std::size_t> (juce::jlimit (0, 10, juce::roundToInt (real (Param::trigSyncDiv))))];
        double position;
        if (hostPlaying)
        {
            position = (hostPpqAtBlockStart + static_cast<double> (sampleInBlock) / sampleRate * hostBpm / 60.0) / beats;
            trigSyncFreePosition = position;
        }
        else
        {
            trigSyncFreePosition += controlSeconds * hostBpm / 60.0 / beats;
            position = trigSyncFreePosition;
        }
        const auto step = static_cast<long long> (std::floor (position));
        if (step != trigSyncLastStep)
        {
            if (trigSyncLastStep >= 0)
                clockTriggerPanel();
            trigSyncLastStep = step;
        }
    }
    else
    {
        trigSyncLastStep = -1;
    }

    if (trigModeValue != trigModeCompare)
        return;

    // COMPARE: tekee kaaoksesta rytmiä. SINGLE (Window 0): A kun signaali ylittää kynnyksen,
    // B kun se alittaa. WINDOW: A kun signaali tulee ikkunaan (kynnys ± leveys/2), B kun lähtee.
    // Hysteresis estää rätinän, kun signaali värisee rajalla.
    const int source = juce::roundToInt (real (Param::trigCmpSource));
    const float v = compareSourceValue (source);
    const float threshold = paramValue (Param::trigThreshold) / 100.0f;   // MOD-kohde
    const float hysteresis = real (Param::trigHyst) / 100.0f;
    const float window = real (Param::trigWindow) / 100.0f;

    bool high = compareHigh;
    if (window <= 0.0f)
    {
        if (! compareHigh && v > threshold + 0.5f * hysteresis) high = true;
        else if (compareHigh && v < threshold - 0.5f * hysteresis) high = false;
    }
    else
    {
        const float distance = std::abs (v - threshold);
        if (! compareHigh && distance < 0.5f * window - 0.5f * hysteresis) high = true;
        else if (compareHigh && distance > 0.5f * window + 0.5f * hysteresis) high = false;
    }

    // Näyttö: lähteen taso 16 solun palkkina (-1..1), kynnys korostettuna.
    const int level = juce::jlimit (0, 16, juce::roundToInt ((v + 1.0f) * 8.0f));
    uiMeters.flexCells.store (level >= 16 ? 0xFFFF : ((1 << level) - 1));
    flexDensity = high ? 1.0f : 0.0f;

    if (high != compareHigh)
    {
        compareHigh = high;
        // Silmukkasuoja: COMPARE ei laukaise envelopea, jota se itse kuuntelee.
        const int guard = (source >= cmpEnv1 && source <= cmpEnv4) ? source - cmpEnv1 : -1;
        if (high)
            automataTicked = true;
        fireTriggers (high, ! high, guard);
    }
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
        case ScopeBuffer::env1:     return envelopeOutput (0);
        case ScopeBuffer::env2:     return envelopeOutput (1);
        case ScopeBuffer::env3:     return envelopeOutput (2);
        case ScopeBuffer::env4:     return envelopeOutput (3);
        case ScopeBuffer::lfo1X:    return lfoOut[0].x;
        case ScopeBuffer::lfo1Y:    return lfoOut[0].y;
        case ScopeBuffer::lfo2X:    return lfoOut[1].x;
        case ScopeBuffer::lfo2Y:    return lfoOut[1].y;
        case ScopeBuffer::mod1:     return modSmoothed[0];
        case ScopeBuffer::mod2:     return modSmoothed[1];
        case ScopeBuffer::automata: return flexDensity;
        default: break;
    }
    if (source >= ScopeBuffer::osc1 && source <= ScopeBuffer::osc6)
        return engine.getOscillatorOutput (source - ScopeBuffer::osc1);
    return 0.0f;
}

float AvaruusradioProcessor::sampleHoldSourceValue (int source) noexcept
{
    switch (source)
    {
        case shNoise:  return envelopeRandom.nextFloat() * 2.0f - 1.0f;
        case shGateA:  return engine.getGateOutput (0);
        case shGateB:  return engine.getGateOutput (1);
        case shDac:    return engine.getDacOutput();
        case shDriftX: return engine.getDriftX();
        case shDriftY: return engine.getDriftY();
        case shLfo1X:  return lfoOut[0].x;
        case shLfo1Y:  return lfoOut[0].y;
        case shLfo2X:  return lfoOut[1].x;
        case shLfo2Y:  return lfoOut[1].y;
        case shRegBit: return regBitValue;
        default: break;
    }
    if (source >= shOsc1 && source <= shOsc6)
        return engine.getOscillatorOutput (source - shOsc1);
    return 0.0f;
}

void AvaruusradioProcessor::triggerEnvelopeNow (std::size_t index) noexcept
{
    // DECAY-moodin Random: huippu arvotaan välille (1 - Random)..1. (LOOP arpoo
    // jokaisen kierroksen huipun itse, BOUNCE käyttää Randomia Damp-säätönä.)
    const auto& params = envelopeParams[index];
    auto real = [this] (Param p) { return toRealValue (spec (p), baseNormalised (static_cast<std::size_t> (p))); };
    // S&H (v4): näytteistää valitun lähteen. Keep (Random-nuppi) = todennäköisyys pitää
    // vanha arvo -> 0 % aina uusi, suurilla arvoilla "hidas mutaatio".
    if (juce::roundToInt (real (params.mode)) == envSampleHold)
    {
        const float keep = real (params.random) / 100.0f;
        if (keep <= 0.0f || envelopeRandom.nextFloat() >= keep)
            envelopes[index].sampleHold (sampleHoldSourceValue (juce::roundToInt (real (params.shSource))));
        return;
    }

    float peak = 1.0f;
    if (juce::roundToInt (real (params.mode)) == envDecay)
        peak = 1.0f - real (params.random) / 100.0f * envelopeRandom.nextFloat();
    envelopes[index].trigger (peak);
}

void AvaruusradioProcessor::updateLfos (double controlSeconds) noexcept
{
    // Rate ja Shape luetaan edellisen askeleen modulaatiolla (MOD voi moduloida niitä
    // ilman silmukkaa); muut asetukset sellaisinaan.
    auto modulated = [this] (Param p)
    {
        const auto i = static_cast<std::size_t> (p);
        return toRealValue (spec (p), juce::jlimit (0.0f, 1.0f, baseNormalised (i) + previousModOffset[i]));
    };
    auto real = [this] (Param p) { return toRealValue (spec (p), baseNormalised (static_cast<std::size_t> (p))); };

    // Ulkoiset STEPS-kellot tältä askeleelta.
    std::array<bool, 5> ticks {};
    ticks[lfoClockAutomata] = automataTicked;
    ticks[lfoClockMidi] = midiNoteTicked;
    for (int g = 0; g < 2; ++g)
    {
        const auto edges = engine.getGateEdges (g);
        ticks[static_cast<std::size_t> (lfoClockGateA + g)] = edges != lastGateEdgeCounts[static_cast<std::size_t> (g)];
        lastGateEdgeCounts[static_cast<std::size_t> (g)] = edges;
    }
    automataTicked = midiNoteTicked = false;

    // Hostin paikka neljäsosina tämän askeleen kohdalla.
    const double ppqNow = hostPpqAtBlockStart + static_cast<double> (sampleInBlock) / sampleRate * hostBpm / 60.0;

    for (std::size_t l = 0; l < lfos.size(); ++l)
    {
        const auto& p = lfoParams[l];
        Lfo::Settings s;
        s.mode = juce::jlimit (0, static_cast<int> (lfoLorenz), juce::roundToInt (real (p.mode)));
        s.shape = modulated (p.shape) / 100.0f;
        s.morph = real (p.morph) / 100.0f;
        s.length = juce::jlimit (1, numLfoSteps, juce::roundToInt (real (p.length)));
        for (std::size_t k = 0; k < s.steps.size(); ++k)
            s.steps[k] = real (p.steps[k]) / 100.0f;

        const int clock = juce::jlimit (0, 4, juce::roundToInt (real (p.clock)));
        s.externalClock = s.mode == lfoSteps && clock != lfoClockRate;

        if (juce::roundToInt (real (p.sync)) == 1)
        {
            // SYNC: kierroksen pituus tahtijakona; toiston aikana paikka lukitaan hostiin.
            const double beats = lfoDivBeats[static_cast<std::size_t> (juce::jlimit (0, 10, juce::roundToInt (real (p.div))))];
            s.rateHz = hostBpm / 60.0 / beats;
            s.syncCycles = hostPlaying ? ppqNow / beats : -1.0;
        }
        else
        {
            s.rateHz = modulated (p.rate);
        }

        lfoOut[l] = lfos[l].process (controlSeconds, s, ticks[static_cast<std::size_t> (clock)]);
        uiMeters.lfoX[l].store (lfoOut[l].x);
        uiMeters.lfoY[l].store (lfoOut[l].y);
        uiMeters.lfoStep[l].store (lfoOut[l].step);

        if (lfoOut[l].trigger)
        {
            uiMeters.lfoTriggers[l].fetch_add (1);
            // Trig: kierroksen / askeleen alku laukaisee envelopen. Envelopet eivät laukaise
            // mitään eteenpäin -> laukaisuketju ei voi kiertää silmukkaa.
            const int trig = juce::jlimit (0, numEnvelopes, juce::roundToInt (real (p.trig)));
            if (trig > 0)
                triggerEnvelopeNow (static_cast<std::size_t> (trig - 1));
        }
    }
}

void AvaruusradioProcessor::updateRegisterClockAndBit (double controlSeconds) noexcept
{
    auto real = [this] (Param p) { return toRealValue (spec (p), baseNormalised (static_cast<std::size_t> (p))); };

    // --- Rekisterin kellolähde (v4, I-005). MIDI-kello lähetetään handleMidissa.
    regClockSourceCached = juce::jlimit (0, static_cast<int> (regClockSync), juce::roundToInt (real (Param::regClockSrc)));

    if (regClockSourceCached == regClockSync)
    {
        // SYNC: pulssi jokaisen tahtijaon alussa. Toiston aikana paikka hostista
        // (pysyy kappaleen tahdissa), muuten oma kello hostin tempolla.
        const double beats = lfoDivBeats[static_cast<std::size_t> (juce::jlimit (0, 10, juce::roundToInt (real (Param::regSyncDiv))))];
        double position;
        if (hostPlaying)
        {
            const double ppqNow = hostPpqAtBlockStart + static_cast<double> (sampleInBlock) / sampleRate * hostBpm / 60.0;
            position = ppqNow / beats;
            regSyncFreePosition = position;
        }
        else
        {
            regSyncFreePosition += controlSeconds * hostBpm / 60.0 / beats;
            position = regSyncFreePosition;
        }
        const auto step = static_cast<long long> (std::floor (position));
        if (step != regSyncLastStep)
        {
            if (regSyncLastStep >= 0)
                { engine.tickRegisterClock(); engineRight.tickRegisterClock(); }
            regSyncLastStep = step;
        }
    }
    else
    {
        regSyncLastStep = -1;
    }

    // --- Bittilähtö (v4, I-086): valittu vaihe MOD-lähteeksi ja laukaisuksi.
    // Bit 1 = uusin, 8 = vanhin. Laukaisu, kun bitti nousee 0 -> 1 (tarkistetaan
    // ohjausnopeudella). Envelopet eivät laukaise mitään eteenpäin; RESET ja
    // AUTOMATA voivat, mutta enintään kerran ohjausaskeleella -> ei hallitsematonta kehää.
    const int stage = juce::jlimit (1, 8, juce::roundToInt (real (Param::regBitOut))) - 1;
    regBitValue = engine.getRegisterStage (stage);
    const bool bitHigh = ((engine.getRegisterBits() >> stage) & 1) != 0;
    if (bitHigh && ! regBitPrevious)
    {
        switch (juce::jlimit (0, static_cast<int> (bitTrigAutomata), juce::roundToInt (real (Param::regBitTrig))))
        {
            case bitTrigEnv1: case bitTrigEnv2: case bitTrigEnv3: case bitTrigEnv4:
                triggerEnvelopeNow (static_cast<std::size_t> (juce::roundToInt (real (Param::regBitTrig)) - bitTrigEnv1));
                break;
            case bitTrigReset:    engine.resetOscillatorPhases(); engineRight.resetOscillatorPhases(); break;
            case bitTrigAutomata: stepTriggerMode(); break;
            default: break;
        }
    }
    regBitPrevious = bitHigh;
}

void AvaruusradioProcessor::updateModulation() noexcept
{
    previousModOffset = modOffset;
    modOffset.fill (0.0f);

    // Parametrit luetaan ilman modulaatiota (ei silmukoita).
    auto baseValue = [this] (Param p)
    {
        return toRealValue (spec (p), baseNormalised (static_cast<std::size_t> (p)));
    };

    // --- Envelopet ensin, jotta MOD-paikat näkevät tämän askeleen arvon.
    const double controlSeconds = static_cast<double> (controlInterval) / sampleRate;
    for (std::size_t e = 0; e < envelopes.size(); ++e)
    {
        const auto& params = envelopeParams[e];
        if (envTriggerRequest[e].exchange (false))
            triggerEnvelopeNow (e);

        Envelope::Settings s;
        s.mode = juce::jlimit (0, static_cast<int> (envSampleHold), juce::roundToInt (baseValue (params.mode)));
        s.attackSeconds = baseValue (params.attack) * 0.001;
        s.holdSeconds = baseValue (params.hold) * 0.001;
        s.decaySeconds = baseValue (params.decay) * 0.001;
        s.random = baseValue (params.random) / 100.0f;
        // LOOP: jokaisen kierroksen huippu (1 - Random)..1.
        const float loopPeak = 1.0f - s.random * envelopeRandom.nextFloat();

        const float level = envelopes[e].process (controlSeconds, s, loopPeak);
        uiMeters.envValue[e].store (envMute[e].load() ? 0.0f : level);
    }

    // --- LFO:t (v3) ennen MOD-paikkoja: ne ovat MOD-lähteitä.
    updateLfos (controlSeconds);

    for (std::size_t k = 0; k < modSlotParams.size(); ++k)
    {
        const auto& slot = modSlotParams[k];

        const int source = juce::roundToInt (baseValue (slot.from));
        const Param target = modTargetParam (juce::roundToInt (baseValue (slot.to)));
        const float amount = baseValue (slot.amount) / 100.0f;
        const float smoothMs = baseValue (slot.smooth);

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

    // --- Suorat kohteet MOD-paikkojen jälkeen, jotta MOD voi moduloida Amountia.
    auto addDirect = [this, &baseValue] (Param targetParam, Param amountParam, float sourceValue)
    {
        const Param target = modTargetParam (juce::roundToInt (baseValue (targetParam)));
        if (target == Param::count)
            return;
        const auto a = static_cast<std::size_t> (amountParam);
        const float amountNormalised = juce::jlimit (0.0f, 1.0f, baseNormalised (a) + modOffset[a]);
        const float amount = toRealValue (spec (amountParam), amountNormalised) / 100.0f;
        modOffset[static_cast<std::size_t> (target)] += amount * sourceValue;
    };

    for (std::size_t e = 0; e < envelopes.size(); ++e)
        addDirect (envelopeParams[e].target, envelopeParams[e].amount, envelopeOutput (e));
    for (std::size_t l = 0; l < lfos.size(); ++l)
        addDirect (lfoParams[l].target, lfoParams[l].amount, lfoOut[l].x);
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

// =============================================================================
// Morph (v3 build 2, M-49) ja sweet spot -kirjanmerkit (I-020)
// =============================================================================

void AvaruusradioProcessor::updateMorph (double controlSeconds) noexcept
{
    bool anyStored = false;
    for (const auto& stored : morphStored)
        anyStored = anyStored || stored.load();

    if (! anyStored)
    {
        morphActive = false;
        morphPrimed = false;
        uiMeters.morphActive = false;
        return;
    }

    // Asento: perusarvo + modulaatio (MOD/ENV/LFO voivat liikuttaa Morphia), Glide pehmentää.
    auto position = [this] (Param p)
    {
        const auto i = static_cast<std::size_t> (p);
        return juce::jlimit (0.0f, 1.0f, normalisedValues[i]->load() + modOffset[i]);
    };
    const float targetX = position (Param::morphX);
    const float targetY = position (Param::morphY);
    const double glideSeconds = toRealValue (spec (Param::morphGlide), normalisedValues[static_cast<std::size_t> (Param::morphGlide)]->load()) * 0.001;
    if (! morphPrimed || glideSeconds <= 0.0)
    {
        morphSmoothX = targetX;
        morphSmoothY = targetY;
        morphPrimed = true;
    }
    else
    {
        const auto k = static_cast<float> (1.0 - std::exp (-controlSeconds / glideSeconds));
        morphSmoothX += k * (targetX - morphSmoothX);
        morphSmoothY += k * (targetY - morphSmoothY);
    }

    // Bilineaarinen sekoitus: A (0,0), B (1,0), C (0,1), D (1,1).
    const float x = morphSmoothX, y = morphSmoothY;
    const std::array<float, numMorphSnapshots> weights { (1.0f - x) * (1.0f - y), x * (1.0f - y),
                                                         (1.0f - x) * y,          x * y };
    std::array<bool, numMorphSnapshots> stored {};
    for (std::size_t c = 0; c < stored.size(); ++c)
        stored[c] = morphStored[c].load();

    for (std::size_t i = 0; i < morphedBase.size(); ++i)
    {
        const float live = normalisedValues[i]->load();
        float value = live;
        if (isMorphable (static_cast<Param> (i)))
        {
            // Tyhjä kulma = nupin oma arvo.
            value = 0.0f;
            for (std::size_t c = 0; c < weights.size(); ++c)
                value += weights[c] * (stored[c] ? morphSnapshots[c][i].load() : live);
        }
        morphedBase[i] = value;
        uiMeters.morphed[i].store (value);
    }

    morphActive = true;
    uiMeters.morphActive = true;
    uiMeters.morphX = x;
    uiMeters.morphY = y;
}

std::vector<float> AvaruusradioProcessor::captureParameterValues() const
{
    std::vector<float> values (paramTable.size());
    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = normalisedValues[i]->load();
    return values;
}

void AvaruusradioProcessor::storeSnapshot (int corner)
{
    const auto c = static_cast<std::size_t> (juce::jlimit (0, numMorphSnapshots - 1, corner));
    const auto values = captureParameterValues();
    for (std::size_t i = 0; i < values.size(); ++i)
        morphSnapshots[c][i].store (values[i]);
    morphStored[c] = true;
}

void AvaruusradioProcessor::clearSnapshot (int corner)
{
    morphStored[static_cast<std::size_t> (juce::jlimit (0, numMorphSnapshots - 1, corner))] = false;
}

void AvaruusradioProcessor::moveMorphToCorner (int corner)
{
    const float x = (corner == 1 || corner == 3) ? 1.0f : 0.0f;
    const float y = (corner >= 2) ? 1.0f : 0.0f;
    for (auto [param, value] : { std::pair { Param::morphX, x }, std::pair { Param::morphY, y } })
        if (auto* p = apvts.getParameter (spec (param).id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (value);
            p->endChangeGesture();
        }
}

void AvaruusradioProcessor::timerCallback()
{
    // F1–B1-nuotit (äänisäie) -> Morph X/Y -parametrit viestisäikeessä.
    const int corner = morphCornerRequest.exchange (-1);
    if (corner >= 0)
        moveMorphToCorner (corner);
}

int AvaruusradioProcessor::storeBookmark()
{
    const juce::ScopedLock lock (bookmarkLock);
    // Ensimmäinen vapaa paikka; jos kaikki käytössä, korvataan vanhin (paikka 1 siirtyy pois).
    int slot = -1;
    for (int b = 0; b < numBookmarks && slot < 0; ++b)
        if (! bookmarks[static_cast<std::size_t> (b)].used)
            slot = b;
    if (slot < 0)
    {
        std::rotate (bookmarks.begin(), bookmarks.begin() + 1, bookmarks.end());
        slot = numBookmarks - 1;
    }
    auto& bookmark = bookmarks[static_cast<std::size_t> (slot)];
    bookmark.used = true;
    bookmark.values = captureParameterValues();
    bookmark.label = juce::Time::getCurrentTime().formatted ("%H:%M:%S");
    return slot;
}

void AvaruusradioProcessor::recallBookmark (int slot)
{
    std::vector<float> values;
    {
        const juce::ScopedLock lock (bookmarkLock);
        const auto& bookmark = bookmarks[static_cast<std::size_t> (juce::jlimit (0, numBookmarks - 1, slot))];
        if (! bookmark.used)
            return;
        values = bookmark.values;
    }
    for (std::size_t i = 0; i < paramTable.size() && i < values.size(); ++i)
        if (auto* p = apvts.getParameter (paramTable[i].id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (values[i]);
            p->endChangeGesture();
        }
    presetFadeRequested = true;   // pehmeä vaihto kuten presetissä
}

void AvaruusradioProcessor::clearBookmark (int slot)
{
    const juce::ScopedLock lock (bookmarkLock);
    bookmarks[static_cast<std::size_t> (juce::jlimit (0, numBookmarks - 1, slot))] = {};
}

void AvaruusradioProcessor::bookmarkToCorner (int slot, int corner)
{
    std::vector<float> values;
    {
        const juce::ScopedLock lock (bookmarkLock);
        const auto& bookmark = bookmarks[static_cast<std::size_t> (juce::jlimit (0, numBookmarks - 1, slot))];
        if (! bookmark.used)
            return;
        values = bookmark.values;
    }
    const auto c = static_cast<std::size_t> (juce::jlimit (0, numMorphSnapshots - 1, corner));
    for (std::size_t i = 0; i < values.size() && i < paramTable.size(); ++i)
        morphSnapshots[c][i].store (values[i]);
    morphStored[c] = true;
}

bool AvaruusradioProcessor::isBookmarkUsed (int slot) const
{
    const juce::ScopedLock lock (bookmarkLock);
    return bookmarks[static_cast<std::size_t> (juce::jlimit (0, numBookmarks - 1, slot))].used;
}

juce::String AvaruusradioProcessor::getBookmarkLabel (int slot) const
{
    const juce::ScopedLock lock (bookmarkLock);
    return bookmarks[static_cast<std::size_t> (juce::jlimit (0, numBookmarks - 1, slot))].label;
}

void AvaruusradioProcessor::writeMorphXml (juce::XmlElement& xml, bool includeBookmarks)
{
    // Arvot tallennetaan parametrin ID:n mukaan, jotta uudet parametrit eivät sotke vanhoja.
    auto writeValues = [] (juce::XmlElement& element, auto&& valueAt)
    {
        for (std::size_t i = 0; i < paramTable.size(); ++i)
            if (auto* v = element.createNewChildElement ("V"))
            {
                v->setAttribute ("id", paramTable[i].id);
                v->setAttribute ("value", static_cast<double> (valueAt (i)));
            }
    };

    auto* morph = xml.createNewChildElement ("MORPH");
    for (std::size_t c = 0; c < morphSnapshots.size(); ++c)
        if (morphStored[c].load())
        {
            auto* snap = morph->createNewChildElement ("SNAP");
            snap->setAttribute ("corner", static_cast<int> (c));
            writeValues (*snap, [this, c] (std::size_t i) { return morphSnapshots[c][i].load(); });
        }

    if (! includeBookmarks)
        return;
    const juce::ScopedLock lock (bookmarkLock);
    auto* marks = xml.createNewChildElement ("BOOKMARKS");
    for (std::size_t b = 0; b < bookmarks.size(); ++b)
        if (bookmarks[b].used)
        {
            auto* mark = marks->createNewChildElement ("MARK");
            mark->setAttribute ("slot", static_cast<int> (b));
            mark->setAttribute ("label", bookmarks[b].label);
            const auto& values = bookmarks[b].values;
            writeValues (*mark, [&values] (std::size_t i) { return i < values.size() ? values[i] : 0.0f; });
        }
}

void AvaruusradioProcessor::readMorphXml (const juce::XmlElement& xml)
{
    // Puuttuva arvo (vanhempi tila) -> parametrin oletus 0–1-asentona.
    auto readValues = [this] (const juce::XmlElement& element)
    {
        std::vector<float> values (paramTable.size());
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            auto* p = apvts.getParameter (paramTable[i].id);
            values[i] = p != nullptr ? p->getDefaultValue() : 0.0f;
        }
        for (auto* v : element.getChildWithTagNameIterator ("V"))
            for (std::size_t i = 0; i < paramTable.size(); ++i)
                if (v->getStringAttribute ("id") == paramTable[i].id)
                {
                    values[i] = juce::jlimit (0.0f, 1.0f, static_cast<float> (v->getDoubleAttribute ("value")));
                    break;
                }
        return values;
    };

    // Snapshotit kuuluvat soundiin: tila ilman MORPH-osaa tyhjentää ne.
    for (auto& stored : morphStored)
        stored = false;
    if (auto* morph = xml.getChildByName ("MORPH"))
        for (auto* snap : morph->getChildWithTagNameIterator ("SNAP"))
        {
            const int corner = snap->getIntAttribute ("corner", -1);
            if (corner < 0 || corner >= numMorphSnapshots)
                continue;
            const auto values = readValues (*snap);
            for (std::size_t i = 0; i < values.size(); ++i)
                morphSnapshots[static_cast<std::size_t> (corner)][i].store (values[i]);
            morphStored[static_cast<std::size_t> (corner)] = true;
        }

    // Kirjanmerkit vain, jos tila sisältää ne (presetin lataus ei pyyhi projektin kirjanmerkkejä).
    if (auto* marks = xml.getChildByName ("BOOKMARKS"))
    {
        const juce::ScopedLock lock (bookmarkLock);
        for (auto& b : bookmarks)
            b = {};
        for (auto* mark : marks->getChildWithTagNameIterator ("MARK"))
        {
            const int slot = mark->getIntAttribute ("slot", -1);
            if (slot < 0 || slot >= numBookmarks)
                continue;
            auto& b = bookmarks[static_cast<std::size_t> (slot)];
            b.used = true;
            b.label = mark->getStringAttribute ("label");
            b.values = readValues (*mark);
        }
    }
}
