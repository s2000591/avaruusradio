#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>

// =============================================================================
// Construction & parameters
// =============================================================================

AvaruusradioProcessor::AvaruusradioProcessor()
    : AudioProcessor (BusesProperties()
                          // Instrument: no audio input, stereo output.
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AvaruusradioState", createParameterLayout())
{
    volumeParam = apvts.getRawParameterValue (ParamIDs::volume);
    jassert (volumeParam != nullptr);
}

juce::AudioProcessorValueTreeState::ParameterLayout AvaruusradioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Volume: 0..1, default low (0.25). Scaled by maxAmplitude in the audio
    // code, so even 1.0 never exceeds -24 dBFS.
    // ParameterID version hint (1) is required by JUCE for AU/VST3 hosts.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::volume, 1 },
        "Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.25f));

    return layout;
}

// =============================================================================
// Audio setup
// =============================================================================

void AvaruusradioProcessor::prepareToPlay (double newSampleRate, int /*samplesPerBlock*/)
{
    sampleRate = newSampleRate;

    // Reset all audio state so a restart never begins with stale values.
    phase = 0.0;
    envelope = 0.0f;
    envelopeStep = static_cast<float> (1.0 / (rampSeconds * sampleRate));
    numHeldNotes = 0;
    phaseIncrement = 0.0;

    // 20 ms smoothing so Volume changes don't cause zipper noise.
    smoothedVolume.reset (sampleRate, 0.02);
    smoothedVolume.setCurrentAndTargetValue (volumeParam->load());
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

    smoothedVolume.setTargetValue (volumeParam->load());

    // Sample-accurate MIDI: render up to each event, then apply it.
    int position = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventPos = std::clamp (metadata.samplePosition, 0, numSamples);
        renderSine (buffer, position, eventPos);
        handleMidi (metadata.getMessage());
        position = eventPos;
    }
    renderSine (buffer, position, numSamples);

    // --- Output safety chain (must always be the LAST step) ----------------
    // Hard clipper: no sample may ever exceed +/-1.0.
    // (Later: NaN guard, DC blocker and limiter go here too, before this.)
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            data[i] = std::clamp (data[i], -1.0f, 1.0f);
    }
}

void AvaruusradioProcessor::renderSine (juce::AudioBuffer<float>& buffer,
                                        int startSample, int endSample)
{
    const float target = numHeldNotes > 0 ? 1.0f : 0.0f;
    const int numChannels = buffer.getNumChannels();

    for (int i = startSample; i < endSample; ++i)
    {
        // Linear envelope toward target (attack / release ramp).
        if (envelope < target)
            envelope = std::min (envelope + envelopeStep, target);
        else if (envelope > target)
            envelope = std::max (envelope - envelopeStep, target);

        const float volume = smoothedVolume.getNextValue();

        float sample = 0.0f;
        if (envelope > 0.0f)
        {
            sample = static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * phase))
                     * envelope * volume * maxAmplitude;

            phase += phaseIncrement;
            if (phase >= 1.0)
                phase -= 1.0;
        }

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, sample);
    }
}

// =============================================================================
// MIDI handling (monophonic, last-note priority)
// =============================================================================

void AvaruusradioProcessor::handleMidi (const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
    {
        const int note = msg.getNoteNumber();

        // Remove the note if already held, then push it on top.
        auto* end = heldNotes.data() + numHeldNotes;
        end = std::remove (heldNotes.data(), end, note);
        numHeldNotes = static_cast<int> (end - heldNotes.data());

        if (numHeldNotes < static_cast<int> (heldNotes.size()))
            heldNotes[static_cast<size_t> (numHeldNotes++)] = note;

        updateFrequencyFromHeldNotes();
    }
    else if (msg.isNoteOff())
    {
        auto* end = std::remove (heldNotes.data(), heldNotes.data() + numHeldNotes,
                                 msg.getNoteNumber());
        numHeldNotes = static_cast<int> (end - heldNotes.data());
        updateFrequencyFromHeldNotes();
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        numHeldNotes = 0; // envelope ramps down to silence
    }
}

void AvaruusradioProcessor::updateFrequencyFromHeldNotes()
{
    // If no note is held, keep the old frequency so the release ramp
    // fades out at the same pitch.
    if (numHeldNotes == 0)
        return;

    const int note = heldNotes[static_cast<size_t> (numHeldNotes - 1)];
    const double frequency = juce::MidiMessage::getMidiNoteInHertz (note);
    phaseIncrement = frequency / sampleRate;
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
