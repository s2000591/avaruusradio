#pragma once

#include <algorithm>
#include <cmath>

// -----------------------------------------------------------------------------
// Envelope (v2, askel 2): AHD-envelope, jota ajetaan modulaation ohjausnopeudella.
// ENV 1 DECAY = AHD, jossa Attack ja Hold ovat nollia.
//
// - Attack: lineaarinen nousu nykyisestä tasosta huippuun (uusi isku kesken
//   envelopen ei hyppää nollaan -> ei naksahdusta). Vähintään 1 ms.
// - Hold: huippu pysyy.
// - Decay: eksponentiaalinen lasku; Decay-ajassa taso on pudonnut -60 dB:iin.
// Lähtö 0..1 (huippu voi olla alle 1, esim. DECAY-envelopen Random).
// -----------------------------------------------------------------------------
class Envelope
{
public:
    void reset() noexcept
    {
        stage = Stage::idle;
        level = 0.0f;
        stageSeconds = 0.0;
    }

    void trigger (float peakLevel) noexcept
    {
        peak = std::clamp (peakLevel, 0.0f, 1.0f);
        startLevel = level;
        stage = Stage::attack;
        stageSeconds = 0.0;
    }

    // dt = ohjausaskeleen kesto sekunteina; ajat sekunteina. Palauttaa tason 0..1.
    float process (double dt, double attackSeconds, double holdSeconds, double decaySeconds) noexcept
    {
        stageSeconds += dt;

        if (stage == Stage::attack)
        {
            const double attack = std::max (attackSeconds, minAttackSeconds);
            if (stageSeconds >= attack)
            {
                level = peak;
                stage = Stage::hold;
                stageSeconds -= attack;
            }
            else
            {
                level = startLevel + (peak - startLevel) * static_cast<float> (stageSeconds / attack);
            }
        }

        if (stage == Stage::hold)
        {
            level = peak;
            if (stageSeconds >= holdSeconds)
            {
                stage = Stage::decay;
                stageSeconds -= holdSeconds;
            }
        }

        if (stage == Stage::decay)
        {
            // exp(-6,9 * t / Decay): Decay-ajassa taso = 0,001 (-60 dB).
            const double decay = std::max (decaySeconds, 0.001);
            level = peak * static_cast<float> (std::exp (-6.9077552789821 * stageSeconds / decay));
            if (level < 1.0e-4f)
            {
                level = 0.0f;
                stage = Stage::idle;
            }
        }

        return level;
    }

    float getLevel() const noexcept { return level; }
    bool isActive() const noexcept { return stage != Stage::idle; }

private:
    enum class Stage { idle, attack, hold, decay };
    static constexpr double minAttackSeconds = 0.001;

    Stage stage = Stage::idle;
    float level = 0.0f, peak = 1.0f, startLevel = 0.0f;
    double stageSeconds = 0.0;
};
