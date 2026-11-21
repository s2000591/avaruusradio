#pragma once

#include <cmath>
#include <juce_core/juce_core.h>

// -----------------------------------------------------------------------------
// Tuner-filtteri: tilamuuttujasuodin (SVF, Zavalishinin "TPT"-rakenne).
// Yksi laskenta antaa yhtä aikaa alipäästön (LP), kaistanpäästön (BP) ja
// ylipäästön (HP), joten tila voidaan liu'uttaa portaattomasti LP -> BP -> HP.
// (JUCEn StateVariableTPTFilter antaa kerrallaan vain yhden tyypin, siksi oma
// toteutus – Muutosloki M-25.) Ei muistinvarauksia: turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------
class TunerFilter
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        reset();
    }

    void reset() noexcept { ic1 = ic2 = 0.0f; }

    // cutoffHz: rajataajuus; resonance 0..1 (Q 0,5–10); mode 0..1 (0 = LP, 0,5 = BP, 1 = HP).
    float process (float input, float cutoffHz, float resonance, float mode) noexcept
    {
        // Rajataajuus turvalliselle alueelle (yli n. 0,45 × fs suodin muuttuu epävakaaksi).
        const double fc = juce::jlimit (20.0, 0.45 * sampleRate, static_cast<double> (cutoffHz));
        const float g = static_cast<float> (std::tan (juce::MathConstants<double>::pi * fc / sampleRate));

        // Resonanssi: Q = 0,5 · 20^r -> 0,5 (ei korostusta) ... 10 (selvä soiva huippu).
        // Maltillinen yläraja kuulon turvallisuuden vuoksi (CLAUDE.md).
        const float q = 0.5f * std::pow (20.0f, juce::jlimit (0.0f, 1.0f, resonance));
        const float k = 1.0f / q;

        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = input - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;

        const float lp = v2;
        const float bp = v1 * k;   // normalisoitu: huippu = 1 (muuten BP olisi Q kertaa kovempi)
        const float hp = input - k * v1 - v2;

        // Liukuma: 0..0,5 = LP -> BP, 0,5..1 = BP -> HP.
        // Tasatehoinen häivytys (cos/sin): vierekkäiset lähdöt ovat SVF:ssä aina
        // 90° eri vaiheessa, joten lineaarinen häivytys notkahti puolivälissä
        // n. 3 dB (kehittäjän havainto 21.11.2026). cos² + sin² = 1 -> teho pysyy.
        const float m = juce::jlimit (0.0f, 1.0f, mode) * 2.0f;
        const float t = (m <= 1.0f ? m : m - 1.0f) * juce::MathConstants<float>::halfPi;
        const float from = std::cos (t), to = std::sin (t);
        const float mixed = m <= 1.0f ? lp * from + bp * to
                                      : bp * from + hp * to;

        // Tasonkorjaus BP-alueelle: kaistanpäästö päästää läpi vain kapean kaistan,
        // joten laajakaistainen ääni hiljenee. +6 dB puhtaassa BP:ssä, liukuu
        // 0 dB:iin LP:tä ja HP:tä kohti (sin-käyrä). Limitteri suojaa aina.
        const float bpWeight = std::sin (juce::jlimit (0.0f, 1.0f, mode) * juce::MathConstants<float>::pi);
        return mixed * (1.0f + bpMakeup * bpWeight);
    }

private:
    static constexpr float bpMakeup = 1.0f;   // 1,0 = ×2 = +6 dB puhtaassa BP:ssä
    double sampleRate = 44100.0;
    float ic1 = 0.0f, ic2 = 0.0f;   // integraattorien tilat
};
