#include "AudioEngine.h"

#include <cmath>

void AudioEngine::prepare (double newSampleRate, float frequencySmoothingSeconds, float depthSmoothingSeconds)
{
    sampleRate = newSampleRate;

    for (auto& smoothed : smoothedFrequencies)
        smoothed.reset (sampleRate, frequencySmoothingSeconds);

    for (auto& smoothed : smoothedDepths)
        smoothed.reset (sampleRate, depthSmoothingSeconds);
}

void AudioEngine::reset (const EngineParams& params) noexcept
{
    for (std::size_t i = 0; i < oscillators.size(); ++i)
    {
        oscillators[i].reset();
        smoothedFrequencies[i].setCurrentAndTargetValue (params.oscFrequencyHz[i]);
    }

    for (std::size_t i = 0; i < smoothedDepths.size(); ++i)
        smoothedDepths[i].setCurrentAndTargetValue (params.fmDepthOctaves[i]);
}

void AudioEngine::setTargets (const EngineParams& params) noexcept
{
    for (std::size_t i = 0; i < smoothedFrequencies.size(); ++i)
        smoothedFrequencies[i].setTargetValue (params.oscFrequencyHz[i]);

    for (std::size_t i = 0; i < smoothedDepths.size(); ++i)
        smoothedDepths[i].setTargetValue (params.fmDepthOctaves[i]);
}

float AudioEngine::renderSample() noexcept
{
    // FM-ketju 1→2→3→4→5→6. Oskillaattorit lasketaan järjestyksessä, joten
    // oskillaattori i näkee edellisen lähdön jo tältä näytteeltä.
    //
    // Eksponentiaalinen FM (kuten analogimoduulin CV-tulo): modulaattorin
    // lähtö ±1 siirtää kantoaallon taajuutta ±syvyys oktaavia:
    //     taajuus = perustaajuus * 2^(syvyys * modulaattori)
    // Kanttiaallolla kantoaalto hyppii kahden taajuuden välillä. Taajuus ei
    // voi koskaan mennä negatiiviseksi.
    std::array<float, numOscillators> outputs {};

    for (std::size_t i = 0; i < oscillators.size(); ++i)
    {
        double frequency = smoothedFrequencies[i].getNextValue();

        if (i > 0)
        {
            const float depth = smoothedDepths[i - 1].getNextValue();
            frequency *= std::exp2 (static_cast<double> (depth * outputs[i - 1]));
        }

        oscillators[i].setFrequency (frequency, sampleRate);
        outputs[i] = oscillators[i].nextSample();
    }

    return outputs[static_cast<std::size_t> (tapOscillator)];
}
