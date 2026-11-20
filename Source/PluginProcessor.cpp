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
    gateStep = static_cast<float> (1.0 / (gateRampSeconds * sampleRate));

    noteHeld.fill (false);
    numHeldNotes = 0;

    smoothedVolume.reset (sampleRate, spec (Param::volume).smoothingSeconds);
    smoothedFrequency.reset (sampleRate, spec (Param::frequency).smoothingSeconds);
    resetVoiceState();

    safetyChain.prepare (sampleRate, getTotalNumOutputChannels());
}

void AvaruusradioProcessor::resetVoiceState()
{
    // Puhdas alkutila: gate kiinni, vaihe 0, pehmentimet suoraan nykyisiin
    // parametriarvoihin (ei ramppia vanhoista arvoista).
    oscillator.reset();
    gate = 0.0f;
    smoothedVolume.setCurrentAndTargetValue (paramValue (Param::volume));
    smoothedFrequency.setCurrentAndTargetValue (paramValue (Param::frequency));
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
    smoothedFrequency.setTargetValue (paramValue (Param::frequency));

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
    const float target = numHeldNotes > 0 ? 1.0f : 0.0f;
    const int numChannels = buffer.getNumChannels();

    for (int i = startSample; i < endSample; ++i)
    {
        // Lineaarinen gate-ramppi kohti tavoitetta (nousu / lasku).
        if (gate < target)
            gate = std::min (gate + gateStep, target);
        else if (gate > target)
            gate = std::max (gate - gateStep, target);

        // Pehmentimiä edistetään joka näytteellä, myös gaten ollessa kiinni,
        // jotta ne pysyvät ajassa.
        const float volume = smoothedVolume.getNextValue();
        oscillator.setFrequency (smoothedFrequency.getNextValue(), sampleRate);

        float sample = 0.0f;
        if (gate > 0.0f)
            sample = oscillator.nextSample() * gate * volume * maxAmplitude;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, sample);
    }
}

// =============================================================================
// MIDI: nuotit vain avaavat ja sulkevat gaten
// =============================================================================

void AvaruusradioProcessor::handleMidi (const juce::MidiMessage& msg)
{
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
        numHeldNotes = 0; // gate liukuu hiljaisuuteen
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
