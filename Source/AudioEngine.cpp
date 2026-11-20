#include "AudioEngine.h"

void AudioEngine::prepare (double newSampleRate, float frequencySmoothingSeconds)
{
    sampleRate = newSampleRate;

    for (auto& smoothed : smoothedFrequencies)
        smoothed.reset (sampleRate, frequencySmoothingSeconds);
}

void AudioEngine::reset (const EngineParams& params) noexcept
{
    for (std::size_t i = 0; i < oscillators.size(); ++i)
    {
        oscillators[i].reset();
        smoothedFrequencies[i].setCurrentAndTargetValue (params.oscFrequencyHz[i]);
    }
}

void AudioEngine::setTargets (const EngineParams& params) noexcept
{
    for (std::size_t i = 0; i < smoothedFrequencies.size(); ++i)
        smoothedFrequencies[i].setTargetValue (params.oscFrequencyHz[i]);
}

float AudioEngine::renderSample() noexcept
{
    // Kaikki kuusi oskillaattoria pyörivät aina, vaikka toistaiseksi kuullaan
    // vain yksi: FM-ketju (vaihe 4b) tarvitsee niiden kaikkien lähdöt.
    std::array<float, numOscillators> outputs {};

    for (std::size_t i = 0; i < oscillators.size(); ++i)
    {
        oscillators[i].setFrequency (smoothedFrequencies[i].getNextValue(), sampleRate);
        outputs[i] = oscillators[i].nextSample();
    }

    return outputs[static_cast<std::size_t> (tapOscillator)];
}
