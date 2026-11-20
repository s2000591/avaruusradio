#include "SafetyChain.h"

#include <algorithm>
#include <cmath>

void SafetyChain::prepare (double newSampleRate, int numChannels)
{
    sampleRate = newSampleRate;
    numPreparedChannels = std::clamp (numChannels, 1, maxChannels);

    dcR = std::exp (-juce::MathConstants<double>::twoPi * dcCutoffHz / sampleRate);
    limiterReleaseCoeff = static_cast<float> (std::exp (-1.0 / (limiterReleaseSeconds * sampleRate)));

    resetFilterState();

    // Start-up fade-in from silence.
    fadeGain.reset (sampleRate, fadeInSeconds);
    fadeGain.setCurrentAndTargetValue (0.0f);
    fadeGain.setTargetValue (1.0f);
}

void SafetyChain::resetFilterState() noexcept
{
    dcPrevIn.fill (0.0);
    dcPrevOut.fill (0.0);
    limiterGain = 1.0f;
}

bool SafetyChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = std::min (buffer.getNumChannels(), numPreparedChannels);

    // Any extra channels we don't handle are silenced, never passed through.
    for (int ch = numChannels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // --- 1. NaN/Inf guard ---------------------------------------------------
    bool foundNonFinite = false;
    for (int ch = 0; ch < numChannels && ! foundNonFinite; ++ch)
    {
        const auto* data = buffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            if (! std::isfinite (data[i]))
            {
                foundNonFinite = true;
                break;
            }
        }
    }

    if (foundNonFinite)
    {
        buffer.clear();
        resetFilterState();

        // Fade back in slowly from silence.
        fadeGain.reset (sampleRate, recoverySeconds);
        fadeGain.setCurrentAndTargetValue (0.0f);
        fadeGain.setTargetValue (1.0f);
        return true;
    }

    // --- 2. Fade gain (start-up / recovery) ----------------------------------
    fadeGain.applyGain (buffer, numSamples);

    // --- 3. DC blocker -------------------------------------------------------
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        auto& x1 = dcPrevIn[static_cast<size_t> (ch)];
        auto& y1 = dcPrevOut[static_cast<size_t> (ch)];

        for (int i = 0; i < numSamples; ++i)
        {
            const double x = data[i];
            const double y = x - x1 + dcR * y1;
            x1 = x;
            y1 = y;
            data[i] = static_cast<float> (y);
        }
    }

    // --- 4. Brickwall limiter (-1 dBFS) -------------------------------------
    // Instant attack: if a sample would exceed the ceiling, the gain drops at
    // once so that it lands exactly on the ceiling. Then it recovers smoothly.
    for (int i = 0; i < numSamples; ++i)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            peak = std::max (peak, std::abs (buffer.getSample (ch, i)));

        // Release: move gain back toward 1.0.
        limiterGain = 1.0f - (1.0f - limiterGain) * limiterReleaseCoeff;

        if (peak * limiterGain > limiterCeiling)
            limiterGain = limiterCeiling / peak;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, buffer.getSample (ch, i) * limiterGain);
    }

    // --- 5. Hard clipper ±1.0 -------------------------------------------------
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            data[i] = std::clamp (data[i], -1.0f, 1.0f);
    }

    return false;
}
