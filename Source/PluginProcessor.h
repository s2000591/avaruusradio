#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

// -----------------------------------------------------------------------------
// Parameter IDs.
// These strings are saved into DAW projects and presets. They are PERMANENT:
// never rename or reuse them, only add new ones.
// -----------------------------------------------------------------------------
namespace ParamIDs
{
    inline constexpr const char* volume = "volume";
}

// -----------------------------------------------------------------------------
// AvaruusradioProcessor
//
// Minimal monophonic sine instrument. Sound plays only while a MIDI note is
// held (last-note priority). Output is quiet by design: at Volume = 1.0 the
// peak level is -24 dBFS, and a hard clipper (+/-1.0) ends the output chain.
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
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Renders the sine into [startSample, endSample) of the buffer.
    void renderSine (juce::AudioBuffer<float>& buffer, int startSample, int endSample);
    void handleMidi (const juce::MidiMessage& msg);
    void updateFrequencyFromHeldNotes();

    // Absolute maximum output amplitude: -24 dBFS ~= 0.0631.
    static constexpr float maxAmplitude = 0.0630957f;

    // Envelope ramp time for note on/off (avoids clicks).
    static constexpr double rampSeconds = 0.005;

    double sampleRate = 44100.0;
    double phase = 0.0;          // 0..1, one full cycle
    double phaseIncrement = 0.0; // cycles per sample

    float envelope = 0.0f;       // 0..1, ramps toward target
    float envelopeStep = 0.0f;   // change per sample

    // Pointer to the raw atomic value of the Volume parameter (lock-free read).
    std::atomic<float>* volumeParam = nullptr;
    juce::SmoothedValue<float> smoothedVolume;

    // Held notes in press order. Fixed-size: no memory allocation on the
    // audio thread.
    std::array<int, 128> heldNotes {};
    int numHeldNotes = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AvaruusradioProcessor)
};
