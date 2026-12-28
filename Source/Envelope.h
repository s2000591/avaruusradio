#pragma once

#include <algorithm>
#include <cmath>

// -----------------------------------------------------------------------------
// Envelope (v2 askel 2, v3 moodit I-102): ajetaan modulaation ohjausnopeudella.
//
// Moodit (EnvMode, Parameters.h):
//   DECAY  – isku ja eksponentiaalinen lasku (AHD, jossa Attack = Hold = 0).
//   AHD    – Attack (lineaarinen nousu), Hold (huippu pysyy), Decay (eksp. lasku).
//   LOOP   – kuten AHD, mutta alkaa alusta heti laskun päätyttyä: kiertää itsestään
//            (Rise / Hold / Fall). Laukaisu aloittaa kierroksen alusta.
//   BOUNCE – pomppiva pallo: isku, ja Gap-ajan päästä uusi matalampi isku, jonka
//            jälkeen väli ja korkeus pienenevät (Damp määrää kuinka nopeasti).
//   S&H    – (v4) sample & hold: laukaisu näytteistää valitun lähteen (kutsuja antaa
//            arvon sampleHold-funktiolla), lähtö liukuu siihen Slew-ajassa. Lähtö -1..1.
//
// - Uusi isku kesken envelopen ei hyppää nollaan (nousu nykyisestä tasosta)
//   -> ei naksahdusta. Attack vähintään 1 ms.
// - Decay: Decay-ajassa taso on pudonnut -60 dB:iin.
// - Moodin vaihto ristihäivyttää (n. 50 ms), jotta lähtö ei hyppää.
// Lähtö 0..1.
// -----------------------------------------------------------------------------
class Envelope
{
public:
    struct Settings
    {
        int mode = 0;               // EnvMode
        double attackSeconds = 0.0;
        double holdSeconds = 0.0;
        double decaySeconds = 0.4;
        float random = 0.0f;        // 0..1: DECAY/LOOP huipun arvonta, BOUNCE Damp
    };

    void reset() noexcept
    {
        stage = Stage::idle;
        level = output = 0.0f;
        stageSeconds = 0.0;
        fadeRemaining = 0.0;
        currentMode = -1;
        shTarget = 0.0f;
    }

    // peakLevel = iskun huippu (DECAY-moodin Random arvotaan kutsujassa).
    void trigger (float peakLevel) noexcept
    {
        peak = std::clamp (peakLevel, 0.0f, 1.0f);
        startLevel = level;
        stage = Stage::attack;
        stageSeconds = 0.0;
        bounceGap = -1.0;   // BOUNCE: ensimmäinen väli asetetaan processissa
        bounceHeight = peak;
    }

    // S&H (v4): uusi pidettävä arvo (-1..1). Kutsuja päättää todennäköisyydestä (Keep).
    void sampleHold (float value) noexcept { shTarget = std::clamp (value, -1.0f, 1.0f); }

    // dt = ohjausaskeleen kesto sekunteina. randomPeak = uusi huippu LOOP-kierrokselle
    // (kutsuja arpoo; käytetään vain LOOP-moodissa). Palauttaa tason 0..1.
    float process (double dt, const Settings& s, float randomPeak) noexcept
    {
        // Moodin vaihto: ristihäivytys vanhasta lähdöstä (I-102: Mode-valitsin ristiinhäivytyksellä).
        if (s.mode != currentMode)
        {
            if (currentMode >= 0)
            {
                fadeFrom = output;
                fadeRemaining = modeFadeSeconds;
            }
            currentMode = s.mode;
            // LOOP käynnistyy itsestään, muut odottavat laukaisua.
            if (s.mode != loopMode && stage == Stage::idle)
                level = 0.0f;
        }

        if (s.mode == shMode)
        {
            // Slew = Decay-nuppi: lähtö on 99 %:ssa uudesta arvosta Slew-ajassa.
            stage = Stage::idle;
            const double slew = s.decaySeconds;
            if (slew <= 0.002)
                level = shTarget;
            else
                level = shTarget + (level - shTarget) * static_cast<float> (std::exp (-4.6 * dt / slew));
            output = level;
            if (fadeRemaining > 0.0)
            {
                const float t = static_cast<float> (fadeRemaining / modeFadeSeconds);
                output = level + t * (fadeFrom - level);
                fadeRemaining -= dt;
            }
            return output;
        }

        if (s.mode == loopMode && stage == Stage::idle)
            trigger (randomPeak);

        stageSeconds += dt;
        const double attackTime = (s.mode == decayMode || s.mode == bounceMode) ? 0.0 : s.attackSeconds;
        const double holdTime   = (s.mode == decayMode || s.mode == bounceMode) ? 0.0 : s.holdSeconds;

        if (stage == Stage::attack)
        {
            const double attack = std::max (attackTime, minAttackSeconds);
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
            if (stageSeconds >= holdTime)
            {
                stage = Stage::decay;
                stageSeconds -= holdTime;
            }
        }

        if (stage == Stage::decay)
        {
            // exp(-6,9 * t / Decay): Decay-ajassa taso = 0,001 (-60 dB).
            const double decay = std::max (s.decaySeconds, 0.001);
            level = peak * static_cast<float> (std::exp (-6.9077552789821 * stageSeconds / decay));

            if (s.mode == bounceMode)
            {
                // Ensimmäinen väli = Gap (vähintään 20 ms); seuraavat lyhenevät ja
                // iskut madaltuvat kertoimella (Damp 0 % -> 0,85, 100 % -> 0,35).
                if (bounceGap < 0.0)
                    bounceGap = std::max (s.holdSeconds, 0.02);
                if (stageSeconds >= bounceGap)
                {
                    const double ratio = 0.85 - 0.5 * static_cast<double> (std::clamp (s.random, 0.0f, 1.0f));
                    bounceGap *= ratio;
                    bounceHeight *= static_cast<float> (ratio);
                    if (bounceHeight < 0.02f || bounceGap < 0.005)
                    {
                        bounceGap = 1.0e9;   // ei enää pomppuja; viimeinen lasku loppuun
                    }
                    else
                    {
                        peak = bounceHeight;
                        startLevel = level;
                        stage = Stage::attack;
                        stageSeconds = 0.0;
                    }
                }
            }

            // LOOP: kierros päättyy täsmälleen Fall-ajan kohdalla (-60 dB), jotta tahti = Rise + Hold + Fall.
            if (stage == Stage::decay && (level < 1.0e-4f || (s.mode == loopMode && stageSeconds >= decay)))
            {
                level = 0.0f;
                stage = Stage::idle;
                // LOOP: seuraava kierros heti (seuraavalla askeleella uusi huippu).
            }
        }

        output = level;
        if (fadeRemaining > 0.0)
        {
            const float t = static_cast<float> (fadeRemaining / modeFadeSeconds);
            output = level + t * (fadeFrom - level);
            fadeRemaining -= dt;
        }
        return output;
    }

    float getLevel() const noexcept { return output; }
    bool isActive() const noexcept { return stage != Stage::idle; }

private:
    enum class Stage { idle, attack, hold, decay };
    static constexpr double minAttackSeconds = 0.001;
    static constexpr double modeFadeSeconds = 0.05;
    static constexpr int decayMode = 0, loopMode = 2, bounceMode = 3, shMode = 4;   // = EnvMode

    Stage stage = Stage::idle;
    float level = 0.0f, output = 0.0f, peak = 1.0f, startLevel = 0.0f;
    double stageSeconds = 0.0;
    int currentMode = -1;
    float fadeFrom = 0.0f;
    double fadeRemaining = 0.0;
    double bounceGap = -1.0;
    float bounceHeight = 1.0f;
    float shTarget = 0.0f;
};
