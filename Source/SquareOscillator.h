#pragma once

#include <cmath>

// -----------------------------------------------------------------------------
// Band-limited square wave (PolyBLEP).
//
// A naive square (+1 / -1 jump) creates loud aliasing at high pitches. PolyBLEP
// rounds each jump over ~2 samples with a small polynomial, which removes most
// of the aliasing at almost no CPU cost.
// Output range is about +/-1.0. No memory allocation: safe for the audio thread.
// -----------------------------------------------------------------------------
class SquareOscillator
{
public:
    void reset() noexcept { phase = 0.0; }

    void setFrequency (double frequencyHz, double sampleRate) noexcept
    {
        // Keep below Nyquist / 2 so the PolyBLEP regions never overlap.
        increment = std::fmin (frequencyHz / sampleRate, 0.25);
    }

    float nextSample() noexcept
    {
        double value = phase < 0.5 ? 1.0 : -1.0;
        value += polyBlep (phase, increment);                          // rising edge at phase 0
        value -= polyBlep (std::fmod (phase + 0.5, 1.0), increment);   // falling edge at 0.5

        phase += increment;
        if (phase >= 1.0)
            phase -= 1.0;

        return static_cast<float> (value);
    }

private:
    // Correction near a discontinuity; t = phase (0..1), dt = phase increment.
    static double polyBlep (double t, double dt) noexcept
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0;
        }
        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return t * t + t + t + 1.0;
        }
        return 0.0;
    }

    double phase = 0.0;      // 0..1, one full cycle
    double increment = 0.0;  // cycles per sample
};
