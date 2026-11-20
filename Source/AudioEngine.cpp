#include "AudioEngine.h"

#include <cmath>

void AudioEngine::prepare (double newSampleRate, float frequencySmoothingSeconds,
                           float depthSmoothingSeconds, float levelSmoothingSeconds)
{
    sampleRate = newSampleRate;

    for (auto& smoothed : smoothedFrequencies)
        smoothed.reset (sampleRate, frequencySmoothingSeconds);

    for (auto& smoothed : smoothedDepths)
        smoothed.reset (sampleRate, depthSmoothingSeconds);

    smoothedOscLevel.reset (sampleRate, levelSmoothingSeconds);
    smoothedLogicLevel.reset (sampleRate, levelSmoothingSeconds);
    smoothedDacLevel.reset (sampleRate, levelSmoothingSeconds);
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

    smoothedOscLevel.setCurrentAndTargetValue (params.oscLevel);
    smoothedLogicLevel.setCurrentAndTargetValue (params.logicLevel);
    smoothedDacLevel.setCurrentAndTargetValue (params.dacLevel);

    // Rekisteri tunnettuun alkutilaan (kaikki bitit 0) ja satunnaisuus alkuun.
    registerBits = 0;
    previousClockHigh = false;
    dacOutput = -1.0f;   // = DAC-arvo, kun kaikki bitit ovat 0
    random.setSeed (randomSeed);

    applyDiscreteParams (params);
}

void AudioEngine::applyDiscreteParams (const EngineParams& params) noexcept
{
    gates = params.gates;
    registerClock = params.registerClock;
    registerData = params.registerData;
    registerLoop = params.registerLoop;

    // Slew yksinapaisena alipäästönä: kerroin = e^(-1 / (aika * näytetaajuus)).
    // 0 ms -> kerroin 0 -> DAC hyppää suoraan uuteen arvoon.
    slewCoefficient = params.registerSlewMs <= 0.0f
                          ? 0.0f
                          : static_cast<float> (std::exp (-1000.0 / (params.registerSlewMs * sampleRate)));
}

void AudioEngine::setTargets (const EngineParams& params) noexcept
{
    for (std::size_t i = 0; i < smoothedFrequencies.size(); ++i)
        smoothedFrequencies[i].setTargetValue (params.oscFrequencyHz[i]);

    for (std::size_t i = 0; i < smoothedDepths.size(); ++i)
        smoothedDepths[i].setTargetValue (params.fmDepthOctaves[i]);

    smoothedOscLevel.setTargetValue (params.oscLevel);
    smoothedLogicLevel.setTargetValue (params.logicLevel);
    smoothedDacLevel.setTargetValue (params.dacLevel);
    applyDiscreteParams (params);
}

bool AudioEngine::evaluateGate (GateType type, bool a, bool b) noexcept
{
    switch (type)
    {
        case GateType::Xor:  return a != b;
        case GateType::Xnor: return a == b;
        case GateType::And:  return a && b;
        case GateType::Nand: return ! (a && b);
        case GateType::Or:   return a || b;
        case GateType::Nor:  return ! (a || b);
    }
    return false;
}

float AudioEngine::renderSample() noexcept
{
    // --- FM-ketju 1→2→3→4→5→6 --------------------------------------------
    // Oskillaattorit lasketaan järjestyksessä, joten oskillaattori i näkee
    // edellisen lähdön jo tältä näytteeltä.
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

    // --- Logiikkaportit A ja B ----------------------------------------------
    // Logiikka näkee oskillaattorista vain etumerkin: > 0 = 1, muuten 0.
    // Portin lähtö on ±1-kantti (1 -> +1, 0 -> -1).
    // Huom: porttien hypyt eivät ole PolyBLEP-pyöristettyjä, joten niissä on
    // laskostumista ("raaka" logiikkasointi). CLEAN/RAW-kytkin myöhemmin.
    float logicSum = 0.0f;

    for (const auto& gate : gates)
    {
        const bool a = outputs[static_cast<std::size_t> (gate.input1)] > 0.0f;
        const bool b = outputs[static_cast<std::size_t> (gate.input2)] > 0.0f;
        logicSum += evaluateGate (gate.type, a, b) ? 1.0f : -1.0f;
    }

    // --- Siirtorekisteri ----------------------------------------------------
    // Kello-oskillaattorin nousevalla reunalla (etumerkki - -> +) bitit
    // siirtyvät askeleen vasemmalle ja uusi bitti luetaan data-oskillaattorista.
    const bool clockHigh = outputs[static_cast<std::size_t> (registerClock)] > 0.0f;

    if (clockHigh && ! previousClockHigh)
    {
        // Loop (Turing Machine -tyyli): todennäköisyydellä registerLoop uusi
        // bitti on rekisterin oma viimeinen bitti (bitti 7) eikä data.
        //   0 %   = kaikki bitit datasta -> kuvio muuttuu koko ajan
        //   100 % = kuvio lukittuu: samat 8 bittiä kiertävät ikuisesti
        //   välissä kuvio on "melkein toistuva" ja muuttuu hitaasti.
        // (Alkuperäinen XOR-kierrätys kuului huonosti, ks. viritysmuistiinpanot.)
        const bool lastBit = (registerBits & 0x80) != 0;
        const bool dataBit = outputs[static_cast<std::size_t> (registerData)] > 0.0f;

        const bool recycle = registerLoop > 0.0f && random.nextFloat() < registerLoop;
        const bool newBit = recycle ? lastBit : dataBit;

        // << 1 = siirto vasemmalle; | lisää uuden bitin oikeaan reunaan.
        registerBits = static_cast<std::uint8_t> ((registerBits << 1) | (newBit ? 1 : 0));
    }
    previousClockHigh = clockHigh;

    // --- DAC: 8 bittiä luvuksi 0–255 -> -1..+1, slew pehmentää portaat -----
    const float dacTarget = static_cast<float> (registerBits) / 255.0f * 2.0f - 1.0f;
    dacOutput = dacTarget + slewCoefficient * (dacOutput - dacTarget);

    // Logiikkasignaali = porttien A ja B keskiarvo. DAC:lla on oma tasonsa,
    // koska sen porrastettu ääni on omanlaisensa ja kuului 1/3-osuutena huonosti.
    const float logicSignal = logicSum / static_cast<float> (gates.size());

    // --- Lähtömiksaus (tavallinen summa; difference rectifier vaiheessa 9) --
    const float oscSignal = outputs[static_cast<std::size_t> (tapOscillator)];

    return oscSignal * smoothedOscLevel.getNextValue()
         + logicSignal * smoothedLogicLevel.getNextValue()
         + dacOutput * smoothedDacLevel.getNextValue();
}
