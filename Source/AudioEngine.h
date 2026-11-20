#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

#include "Parameters.h"
#include "SquareOscillator.h"

// -----------------------------------------------------------------------------
// Äänimoottori: kuusi kanttioskillaattoria (myöhemmin FM-ketju, logiikka,
// takaisinkytkennät, drift).
//
// Moottori ei tiedä mitään DAW:sta eikä parametriobjekteista: prosessori
// antaa sille valmiit todelliset arvot (Hz) EngineParams-rakenteessa. Siksi
// moottori on helppo ajaa myöhemmin kahtena rinnakkaisena kopiona (stereo L/R).
//
// Ei muistinvarauksia renderöinnissä: turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------

// Parametrit, jotka prosessori antaa moottorille kerran lohkossa.
// (struct = luokka, jonka kentät ovat julkisia; vrt. Pythonin dataclass.)
struct EngineParams
{
    std::array<float, numOscillators> oscFrequencyHz {};

    // FM-ketjun syvyydet oktaaveina: [0] = 1→2, [1] = 2→3, ... [4] = 5→6.
    std::array<float, numOscillators - 1> fmDepthOctaves {};
};

class AudioEngine
{
public:
    void prepare (double sampleRate, float frequencySmoothingSeconds, float depthSmoothingSeconds);

    // Nollaa vaiheet ja hyppää suoraan annettuihin arvoihin (ei liukumaa).
    void reset (const EngineParams& params) noexcept;

    // Uudet tavoitearvot; pehmentimet liukuvat niihin.
    void setTargets (const EngineParams& params) noexcept;

    // Laskee yhden näytteen (n. ±1,0) ja edistää kaikkia oskillaattoreita.
    float renderSample() noexcept;

private:
    double sampleRate = 44100.0;

    std::array<SquareOscillator, numOscillators> oscillators;

    // Multiplicative = tasaiset musiikilliset askeleet, luonteva sävelkorkeudelle.
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>,
               numOscillators> smoothedFrequencies;

    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>,
               numOscillators - 1> smoothedDepths;

    // Kuuntelukohta (TAP) ketjussa: indeksi 0–5. Toistaiseksi kiinteästi
    // osc 6 (= TAP-skannauksen oletus); oma parametri myöhemmin.
    static constexpr int tapOscillator = numOscillators - 1;
};
