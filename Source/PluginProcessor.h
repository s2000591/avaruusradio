#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

#include "Parameters.h"
#include "SafetyChain.h"
#include "SquareOscillator.h"

// -----------------------------------------------------------------------------
// AvaruusradioProcessor
//
// Monophonic square-wave instrument. Pitch comes from the Frequency parameter;
// MIDI notes only open the gate (sound plays while any note is held).
// Output is quiet by design: at Volume = 1.0 the oscillator peak is -24 dBFS.
// The SafetyChain always ends processBlock.
// -----------------------------------------------------------------------------
class AvaruusradioProcessor final : public juce::AudioProcessor
{
public:
    AvaruusradioProcessor();
    ~AvaruusradioProcessor() override = default;

    // --- Audio -------------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock; // keep the double-precision overload visible

    // --- Editor ------------------------------------------------------------
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // --- Info --------------------------------------------------------------
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // --- Programs (unused, but the API requires them) ----------------------
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    // --- State (save/restore parameters with the DAW project) ---------------
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Holds all parameters; the generic editor builds its UI from this.
    juce::AudioProcessorValueTreeState apvts;

private:
    // Renders the oscillator into [startSample, endSample) of the buffer.
    void renderVoice (juce::AudioBuffer<float>& buffer, int startSample, int endSample);
    void handleMidi (const juce::MidiMessage& msg);
    void resetVoiceState();

    float paramValue (Param p) const noexcept
    {
        return paramValues[static_cast<std::size_t> (p)]->load();
    }

    // Absolute maximum oscillator amplitude: -24 dBFS ~= 0.0631.
    static constexpr float maxAmplitude = 0.0630957f;

    // Gate ramp time for note on/off (avoids clicks).
    static constexpr double gateRampSeconds = 0.005;

    double sampleRate = 44100.0;

    SquareOscillator oscillator;

    float gate = 0.0f;           // 0..1, ramps toward target
    float gateStep = 0.0f;       // change per sample

    // Raw atomic parameter values (real units), indexed by Param. Lock-free.
    std::array<std::atomic<float>*, static_cast<std::size_t> (Param::count)> paramValues {};

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedVolume;
    // Multiplicative = equal musical steps, sounds natural for pitch.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedFrequency;

    // Which MIDI notes are held. Fixed-size: no allocation on the audio thread.
    std::array<bool, 128> noteHeld {};
    int numHeldNotes = 0;

    SafetyChain safetyChain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AvaruusradioProcessor)
};
