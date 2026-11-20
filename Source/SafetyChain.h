#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// -----------------------------------------------------------------------------
// Output safety chain. ALWAYS the last step of processBlock, and it has no
// bypass of any kind (no parameter, no flag, no #ifdef).
//
//   1. NaN/Inf guard  - any non-finite sample: mute the block, reset all state,
//                       fade back in slowly
//   2. Fade gain      - start-up fade-in (also used by the NaN recovery)
//   3. DC blocker     - 1st-order high-pass at ~7 Hz
//   4. Limiter        - brickwall peak limiter, ceiling -1 dBFS, instant attack
//   5. Hard clipper   - +/-1.0, the last line of defence
// -----------------------------------------------------------------------------
class SafetyChain
{
public:
    void prepare (double sampleRate, int numChannels);

    // Processes the buffer in place. Returns true if NaN/Inf was found, so the
    // caller can reset its own sound generators too.
    bool process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    void resetFilterState() noexcept;

    static constexpr int maxChannels = 2;            // plugin supports mono/stereo only
    static constexpr double dcCutoffHz = 7.0;
    static constexpr float limiterCeiling = 0.891251f; // -1 dBFS
    static constexpr double limiterReleaseSeconds = 0.1;
    static constexpr double fadeInSeconds = 0.1;      // start-up fade
    static constexpr double recoverySeconds = 0.5;    // fade back after NaN/Inf

    double sampleRate = 44100.0;
    int numPreparedChannels = maxChannels;

    // DC blocker: y[n] = x[n] - x[n-1] + R * y[n-1]
    double dcR = 0.999;
    std::array<double, maxChannels> dcPrevIn {};
    std::array<double, maxChannels> dcPrevOut {};

    // Limiter: one shared gain for all channels (keeps the stereo image).
    float limiterGain = 1.0f;
    float limiterReleaseCoeff = 0.9999f;

    juce::SmoothedValue<float> fadeGain;
};
