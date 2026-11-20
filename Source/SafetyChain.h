#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// -----------------------------------------------------------------------------
// Lähtöketjun turvaketju. AINA processBlockin viimeinen vaihe, eikä sitä voi
// ohittaa millään tavalla (ei parametria, kytkintä, lippua eikä #ifdefiä).
//
//   1. NaN/Inf-vahti  - jos löytyy virheellinen luku: lohko vaimennetaan,
//                       kaikki tila nollataan ja ääni palaa hitaasti
//   2. Fade-vahvistus - fade-in käynnistyksessä (käytetään myös NaN-palautukseen)
//   3. DC-esto        - 1. kertaluvun ylipäästö n. 7 Hz:ssä
//   4. Limitteri      - brickwall-huippulimitteri, katto -1 dBFS, välitön attack
//   5. Kova leikkuri  - ±1,0, viimeinen varmistus
//
// Miksi oma limitteri eikä juce::dsp::Limiter: JUCEn limitteri lisää
// automaattisesti n. +8,5 dB make-up-vahvistusta ja sen katto on n. 0 dBFS,
// ei -1 dBFS. Turvalaitteeksi halutaan yksinkertainen, ennustettava katto.
//
// C++-huomio: tämä .h-tiedosto kertoo, MITÄ luokassa on (vrt. Pythonin
// luokan "sisällysluettelo"); toteutus on SafetyChain.cpp:ssä.
// -----------------------------------------------------------------------------
class SafetyChain
{
public:
    void prepare (double sampleRate, int numChannels);

    // Käsittelee puskurin paikallaan. Palauttaa true, jos NaN/Inf löytyi,
    // jotta kutsuja voi nollata myös omat äänilähteensä.
    bool process (juce::AudioBuffer<float>& buffer) noexcept;

    // Limitterin pienin vahvistus viimeisimmässä lohkossa (1 = ei rajoitusta).
    // LIMIT-LEDiä varten.
    float getLastBlockMinLimiterGain() const noexcept { return lastBlockMinLimiterGain; }

    // Presetin vaihto: ääni painuu nopeasti hiljaiseksi ja palaa fade-inillä.
    // Kutsutaan äänisäikeestä (prosessori välittää pyynnön atomic-lipulla).
    void requestPresetFade() noexcept;

private:
    void resetFilterState() noexcept;

    static constexpr int maxChannels = 2;               // plugin tukee vain monoa/stereota
    static constexpr double dcCutoffHz = 7.0;
    static constexpr float limiterCeiling = 0.891251f;  // -1 dBFS
    static constexpr double limiterReleaseSeconds = 0.1;
    static constexpr double fadeInSeconds = 0.1;        // fade-in käynnistyksessä
    static constexpr double recoverySeconds = 0.5;      // paluu NaN/Inf-tapauksen jälkeen
    static constexpr double presetDipSeconds = 0.02;    // presetin vaihto: hiljennys ennen fade-iniä

    double sampleRate = 44100.0;
    int numPreparedChannels = maxChannels;

    // DC-esto: y[n] = x[n] - x[n-1] + R * y[n-1]
    double dcR = 0.999;
    std::array<double, maxChannels> dcPrevIn {};
    std::array<double, maxChannels> dcPrevOut {};

    // Limitteri: yksi yhteinen vahvistus kaikille kanaville (stereokuva säilyy).
    float limiterGain = 1.0f;
    float lastBlockMinLimiterGain = 1.0f;
    float limiterReleaseCoeff = 0.9999f;

    juce::SmoothedValue<float> fadeGain;
    bool dippingForPreset = false;   // true = hiljennetään, sen jälkeen fade-in
};
