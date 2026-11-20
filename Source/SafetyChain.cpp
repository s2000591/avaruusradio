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

    // Fade-in hiljaisuudesta käynnistyksessä.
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

void SafetyChain::requestPresetFade() noexcept
{
    // Ensin nopea hiljennys nykyisestä tasosta nollaan (ei naksahdusta);
    // process() aloittaa fade-inin, kun nolla on saavutettu.
    fadeGain.reset (sampleRate, presetDipSeconds);
    fadeGain.setTargetValue (0.0f);
    dippingForPreset = true;
}

bool SafetyChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = std::min (buffer.getNumChannels(), numPreparedChannels);

    // Ylimääräiset kanavat, joita emme käsittele, hiljennetään – niitä ei päästetä läpi.
    for (int ch = numChannels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    lastBlockMinLimiterGain = 1.0f;

    // --- 1. NaN/Inf-vahti --------------------------------------------------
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
        dippingForPreset = false;

        // Ääni palaa hitaasti hiljaisuudesta.
        fadeGain.reset (sampleRate, recoverySeconds);
        fadeGain.setCurrentAndTargetValue (0.0f);
        fadeGain.setTargetValue (1.0f);
        return true;
    }

    // --- 2. Fade-vahvistus (käynnistys / palautus) --------------------------
    fadeGain.applyGain (buffer, numSamples);

    // Presetin vaihdon hiljennys valmis -> fade-in alkaa.
    if (dippingForPreset && ! fadeGain.isSmoothing())
    {
        dippingForPreset = false;
        fadeGain.reset (sampleRate, fadeInSeconds);
        fadeGain.setTargetValue (1.0f);
    }

    // --- 3. DC-esto -----------------------------------------------------------
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);

        // auto& = viittaus: muutokset x1:een ja y1:een menevät suoraan
        // taulukkoon (vrt. Pythonissa listan alkion muokkaus paikallaan).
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

    // --- 4. Brickwall-limitteri (-1 dBFS) ------------------------------------
    // Välitön attack: jos näyte ylittäisi katon, vahvistus pudotetaan heti niin,
    // että näyte osuu tasan kattoon. Sen jälkeen vahvistus palaa pehmeästi.
    for (int i = 0; i < numSamples; ++i)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            peak = std::max (peak, std::abs (buffer.getSample (ch, i)));

        // Release: vahvistus palaa kohti arvoa 1,0.
        limiterGain = 1.0f - (1.0f - limiterGain) * limiterReleaseCoeff;

        if (peak * limiterGain > limiterCeiling)
            limiterGain = limiterCeiling / peak;

        lastBlockMinLimiterGain = std::min (lastBlockMinLimiterGain, limiterGain);

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, i, buffer.getSample (ch, i) * limiterGain);
    }

    // --- 5. Kova leikkuri ±1,0 -------------------------------------------------
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            data[i] = std::clamp (data[i], -1.0f, 1.0f);
    }

    return false;
}
