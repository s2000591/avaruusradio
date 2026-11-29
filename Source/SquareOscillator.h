#pragma once

#include <algorithm>
#include <cmath>

// -----------------------------------------------------------------------------
// Kaistarajoitettu kanttiaalto (PolyBLEP).
//
// Suora +1/-1-hyppy synnyttää korkeilla taajuuksilla voimakasta laskostumista
// (aliasing). PolyBLEP pyöristää jokaisen hypyn noin kahden näytteen matkalle
// pienellä polynomilla: suurin osa laskostumisesta katoaa lähes ilmaiseksi.
// (Myöhemmin CLEAN/RAW-kytkin voi valita, halutaanko raaka laskostuva kantti.)
// Lähtö on noin ±1,0. Ei muistinvarauksia: turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------
class SquareOscillator
{
public:
    // noexcept = lupaus kääntäjälle, ettei funktio heitä poikkeusta.
    void reset() noexcept { phase = 0.0; }

    void setFrequency (double frequencyHz, double sampleRate) noexcept
    {
        // Pidetään alle neljäsosan näytetaajuudesta, jotta PolyBLEP-alueet
        // eivät mene päällekkäin. Negatiivinen taajuus (through-zero-FM) =
        // vaihe kulkee taaksepäin.
        increment = std::clamp (frequencyHz / sampleRate, -0.25, 0.25);
    }

    // Nykyinen vaihe ja vaiheen kasvu: muotoiltu aalto (WaveShape) lasketaan
    // samasta vaiheesta ennen nextSample-kutsua, joten se pysyy kantin tahdissa.
    double getPhase() const noexcept     { return phase; }
    double getIncrement() const noexcept { return increment; }

    // true = PolyBLEP-pyöristys (CLEAN), false = naiivi kantti (RAW: laskostuu).
    void setBandLimited (bool shouldBeBandLimited) noexcept { bandLimited = shouldBeBandLimited; }

    // Pulssinleveys 0..1 (rajattu 0,05–0,95). Epäsymmetrinen pulssi sisältää tasakomponentin,
    // joka FM-ketjussa myös virittää (hyväksytty sivuvaikutus, I-117).
    void setPulseWidth (double width) noexcept { pulseWidth = std::clamp (width, 0.05, 0.95); }

    float nextSample() noexcept
    {
        // Pulssinleveys (v3, I-117): ylhäällä vaiheessa 0..pulseWidth. 0,5 = alkuperäinen kantti.
        double value = phase < pulseWidth ? 1.0 : -1.0;

        if (bandLimited)
        {
            // Pyöristys riippuu vain etäisyydestä reunaan, joten se toimii
            // myös taaksepäin kulkiessa (askeleen pituus itseisarvona).
            const double dt = std::abs (increment);
            value += polyBlep (phase, dt);                          // reuna vaiheessa 0
            value -= polyBlep (std::fmod (phase + 1.0 - pulseWidth, 1.0), dt);   // reuna vaiheessa pulseWidth
        }

        phase += increment;
        if (phase >= 1.0)
            phase -= 1.0;
        else if (phase < 0.0)
            phase += 1.0;

        return static_cast<float> (value);
    }

private:
    // Korjaus hypyn lähellä; t = vaihe (0..1), dt = vaiheen kasvu per näyte.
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

    double phase = 0.0;      // 0..1, yksi kokonainen jakso
    double increment = 0.0;  // jaksoja per näyte
    bool bandLimited = true;
    double pulseWidth = 0.5;
};
