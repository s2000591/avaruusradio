#include "PluginProcessor.h"

#include <algorithm>

// =============================================================================
// Construction
// =============================================================================

AvaruusradioProcessor::AvaruusradioProcessor()
    : AudioProcessor (BusesProperties()
                          // Instrument: no audio input, stereo output.
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AvaruusradioState", createParameterLayout())
{
    for (std::size_t i = 0; i < paramTable.size(); ++i)
    {
        paramValues[i] = apvts.getRawParameterValue (paramTable[i].id);
        jassert (paramValues[i] != nullptr);
    }
}

// =============================================================================
// Audio setup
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
    // Start from a clean state: silent gate, phase 0, smoothers at the
    // current parameter values (no ramp from stale values).
    oscillator.reset();
    gate = 0.0f;
    smoothedVolume.setCurrentAndTargetValue (paramValue (Param::volume));
    smoothedFrequency.setCurrentAndTargetValue (paramValue (Param::frequency));
}

bool AvaruusradioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Accept mono or stereo output only.
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

// =============================================================================
// Audio processing
// =============================================================================

void AvaruusradioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals; // avoid slow denormal floats

    const int numSamples = buffer.getNumSamples();
    buffer.clear(); // we generate everything ourselves

    smoothedVolume.setTargetValue (paramValue (Param::volume));
    smoothedFrequency.setTargetValue (paramValue (Param::frequency));

    // Sample-accurate MIDI: render up to each event, then apply it.
    int position = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventPos = std::clamp (metadata.samplePosition, 0, numSamples);
        renderVoice (buffer, position, eventPos);
        handleMidi (metadata.getMessage());
        position = eventPos;
    }
    renderVoice (buffer, position, numSamples);

    // --- Output safety chain: ALWAYS the last step, never bypassed ---------
    // NaN guard -> fade -> DC blocker -> limiter -1 dBFS -> hard clip +/-1.0
    if (safetyChain.process (buffer))
        resetVoiceState(); // NaN/Inf found: our own state may be broken too
}

void AvaruusradioProcessor::renderVoice (juce::AudioBuffer<float>& buffer,
                                         int startSample, int endSample)
{
    const float target = numHeldNotes > 0 ? 1.0f : 0.0f;
    const int numChannels = buffer.getNumChannels();

    for (int i = startSample; i < endSample; ++i)
    {
        // Linear gate ramp toward target (attack / release).
        if (gate < target)
            gate = std::min (gate + gateStep, target);
        else if (gate > target)
            gate = std::max (gate - gateStep, target);

        // Advance the smoothers every sample so they stay in time,
        // even while the gate is closed.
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
// MIDI handling: notes only open/close the gate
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
        numHeldNotes = 0; // gate ramps down to silence
    }
}

// =============================================================================
// Editor & state
// =============================================================================

juce::AudioProcessorEditor* AvaruusradioProcessor::createEditor()
{
    // Auto-generated UI with one slider per parameter.
    return new juce::GenericAudioProcessorEditor (*this);
}

void AvaruusradioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Parameters -> XML -> binary blob stored in the DAW project.
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AvaruusradioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// =============================================================================
// Factory function: JUCE's plugin wrappers call this to create the plugin.
// =============================================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AvaruusradioProcessor();
}
