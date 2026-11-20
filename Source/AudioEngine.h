#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

#include "Parameters.h"
#include "SquareOscillator.h"

// -----------------------------------------------------------------------------
// Äänimoottori: kuusi kanttioskillaattoria FM-ketjussa + logiikkaportit A ja B
// (myöhemmin siirtorekisteri, takaisinkytkennät, drift).
//
// Moottori ei tiedä mitään DAW:sta eikä parametriobjekteista: prosessori
// antaa sille valmiit todelliset arvot EngineParams-rakenteessa. Siksi
// moottori on helppo ajaa myöhemmin kahtena rinnakkaisena kopiona (stereo L/R).
//
// Ei muistinvarauksia renderöinnissä: turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------

// Porttityypit. Järjestys = gateTypeChoices (Parameters.h).
// enum class = nimetty vakiojoukko (vrt. Pythonin Enum).
enum class GateType { Xor, Xnor, And, Nand, Or, Nor };

struct LogicGateParams
{
    int input1 = 0;               // oskillaattorin indeksi 0–5
    int input2 = 1;
    GateType type = GateType::Xor;
};

// Parametrit, jotka prosessori antaa moottorille kerran lohkossa.
// (struct = luokka, jonka kentät ovat julkisia; vrt. Pythonin dataclass.)
struct EngineParams
{
    std::array<float, numOscillators> oscFrequencyHz {};

    // FM-ketjun syvyydet oktaaveina: [0] = 1→2, [1] = 2→3, ... [4] = 5→6.
    std::array<float, numOscillators - 1> fmDepthOctaves {};

    std::array<LogicGateParams, 2> gates {};   // [0] = A, [1] = B

    float oscLevel = 1.0f;     // 0..1
    float logicLevel = 0.0f;   // 0..1
};

class AudioEngine
{
public:
    void prepare (double sampleRate, float frequencySmoothingSeconds,
                  float depthSmoothingSeconds, float levelSmoothingSeconds);

    // Nollaa vaiheet ja hyppää suoraan annettuihin arvoihin (ei liukumaa).
    void reset (const EngineParams& params) noexcept;

    // Uudet tavoitearvot; pehmentimet liukuvat niihin.
    void setTargets (const EngineParams& params) noexcept;

    // Laskee yhden näytteen ja edistää kaikkia oskillaattoreita.
    // Taso enintään n. ±1 (osc + logiikka voivat yhdessä olla n. ±2).
    float renderSample() noexcept;

private:
    // Logiikkaportti kahdelle bitille (true = 1).
    static bool evaluateGate (GateType type, bool a, bool b) noexcept;

    double sampleRate = 44100.0;

    std::array<SquareOscillator, numOscillators> oscillators;

    // Multiplicative = tasaiset musiikilliset askeleet, luonteva sävelkorkeudelle.
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>,
               numOscillators> smoothedFrequencies;

    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>,
               numOscillators - 1> smoothedDepths;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOscLevel;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedLogicLevel;

    // Porttien valinnat (porrastettuja: ei pehmennystä, vaihtuvat heti).
    std::array<LogicGateParams, 2> gates {};

    // Kuuntelukohta (TAP) ketjussa: indeksi 0–5. Toistaiseksi kiinteästi
    // osc 6 (= TAP-skannauksen oletus); oma parametri myöhemmin.
    static constexpr int tapOscillator = numOscillators - 1;
};
