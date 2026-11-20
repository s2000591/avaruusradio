#include "PluginProcessor.h"

#include <algorithm>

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
    engine.prepare (sampleRate,
                    spec (Param::frequency).smoothingSeconds,
                    spec (Param::fmDepth12).smoothingSeconds);
    resetVoiceState();

    safetyChain.prepare (sampleRate, getTotalNumOutputChannels());
}

void AvaruusradioProcessor::resetVoiceState()
{
    // Puhdas alkutila: gate kiinni, vaihe 0, pehmentimet suoraan nykyisiin
    // parametriarvoihin (ei ramppia vanhoista arvoista).
    engine.reset (readEngineParams());
    gate = 0.0f;
    smoothedVolume.setCurrentAndTargetValue (paramValue (Param::volume));
}

EngineParams AvaruusradioProcessor::readEngineParams() const noexcept
{
    EngineParams params;

    // Range-kytkin: LO = LFO-alue (0,05–50 Hz), HI = audioalue (20–5000 Hz).
    // Nupin 0–1-asento tulkitaan valitun alueen mukaan.
    const bool lowRange = juce::roundToInt (paramValue (Param::oscRange)) == 0;

    for (std::size_t i = 0; i < oscFreqParams.size(); ++i)
    {
        const auto index = static_cast<std::size_t> (oscFreqParams[i]);
        params.oscFrequencyHz[i] = toRealValue (activeSpec (paramTable[index], lowRange),
                                                normalisedValues[index]->load());
    }

    // Parametrikerrokset (suunnitelma): nupin perusarvo -> (morph, modulaatio,
    // drift myöhemmin) -> kaaos-makro -> moottori.
    // Kaaos-makro kertoo kaikki FM-syvyydet: 100 % = nupit sellaisinaan.
    const float chaosMultiplier = paramValue (Param::chaos) / 100.0f;

    for (std::size_t i = 0; i < fmDepthParams.size(); ++i)
        params.fmDepthOctaves[i] = paramValue (fmDepthParams[i]) * chaosMultiplier;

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
    engine.setTargets (readEngineParams());

    // Gaten asetukset luetaan kerran lohkossa. Ajat ovat millisekunteja:
    // askel per näyte = 1 / (aika sekunteina * näytetaajuus).
    droneMode = juce::roundToInt (paramValue (Param::gateMode)) == 1;
    attackStep  = static_cast<float> (1000.0 / (paramValue (Param::attack)  * sampleRate));
    releaseStep = static_cast<float> (1000.0 / (paramValue (Param::release) * sampleRate));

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

    // --- Turvaketju: AINA viimeisenä, ei koskaan ohitettavissa -------------
    // NaN-vahti -> fade -> DC-esto -> limitteri -1 dBFS -> kova leikkuri ±1,0
    if (safetyChain.process (buffer))
        resetVoiceState(); // NaN/Inf löytyi: myös oma tilamme voi olla rikki
}

void AvaruusradioProcessor::renderVoice (juce::AudioBuffer<float>& buffer,
                                         int startSample, int endSample)
{
    // GATE: auki, kun jokin gate-nuotti on pohjassa. DRONE: aina auki.
    const float target = (droneMode || numHeldNotes > 0) ? 1.0f : 0.0f;
    const int numChannels = buffer.getNumChannels();

    for (int i = startSample; i < endSample; ++i)
    {
        // Gate liukuu kohti tavoitetta: ylös Attack-, alas Release-nopeudella.
        if (gate < target)
            gate = std::min (gate + attackStep, target);
        else if (gate > target)
            gate = std::max (gate - releaseStep, target);

        // Moottori pyörii aina, myös gaten ollessa kiinni: ääni on kuin
        // radio, jonka voimakkuus vain nostetaan (suunnitelma).
        const float volume = smoothedVolume.getNextValue();
        const float engineSample = engine.renderSample();

        const float sample = engineSample * gate * volume * maxAmplitude;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, sample);
    }
}

// =============================================================================
// MIDI: nuotit vain avaavat ja sulkevat gaten
// =============================================================================

void AvaruusradioProcessor::handleMidi (const juce::MidiMessage& msg)
{
    // Laukaisuoktaavien nuotit eivät vaikuta gateen (v1: eivät tee vielä mitään).
    if ((msg.isNoteOn() || msg.isNoteOff()) && msg.getNoteNumber() < firstGateNote)
        return;

    if (msg.isNoteOn())
    {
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
// Editori ja tila
// =============================================================================

juce::AudioProcessorEditor* AvaruusradioProcessor::createEditor()
{
    // Automaattinen käyttöliittymä: yksi liukusäädin per parametri.
    return new juce::GenericAudioProcessorEditor (*this);
}

void AvaruusradioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Parametrit -> XML -> binääridata, joka tallentuu DAW-projektiin.
    // Mukaan tilan versionumero, jotta tulevat versiot osaavat lukea vanhan tilan.
    auto state = apvts.copyState();
    state.setProperty ("stateVersion", stateVersion, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AvaruusradioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);

            // Versio 0 = vanha tila ilman versionumeroa. Tähän tulevat
            // muunnokset, jos tilan rakenne joskus muuttuu. Puuttuvat
            // parametrit saavat JUCEssa automaattisesti oletusarvonsa.
            [[maybe_unused]] const int loadedVersion = state.getProperty ("stateVersion", 0);

            apvts.replaceState (state);
        }
    }
}

// =============================================================================
// Tehdasfunktio: JUCEn plugin-kääreet luovat pluginin tällä.
// =============================================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AvaruusradioProcessor();
}
