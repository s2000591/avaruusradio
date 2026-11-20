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

    for (auto& fb : smoothedFeedback)
    {
        for (auto& w : fb.sourceWeights) w.reset (sampleRate, depthSmoothingSeconds);
        for (auto& w : fb.destWeights)   w.reset (sampleRate, depthSmoothingSeconds);
        fb.amount.reset (sampleRate, depthSmoothingSeconds);
    }

    for (auto& w : tapWeights)
        w.reset (sampleRate, depthSmoothingSeconds);
}

template <std::size_t N>
std::array<float, N> AudioEngine::scanWeights (float position, const std::array<bool, N>& selected) noexcept
{
    std::array<float, N> weights {};

    // Valittujen kohtien indeksit järjestyksessä (kiinteä taulukko, ei muistinvarausta).
    std::array<int, N> chosen {};
    int numChosen = 0;
    for (std::size_t i = 0; i < N; ++i)
        if (selected[i])
            chosen[static_cast<std::size_t> (numChosen++)] = static_cast<int> (i);

    if (numChosen == 0)
        return weights;   // ei valittuja -> takaisinkytkentä hiljaa

    if (numChosen == 1)
    {
        weights[static_cast<std::size_t> (chosen[0])] = 1.0f;   // yksi valinta = kiinteä reititys
        return weights;
    }

    // Esim. 4 valittua: paikka 0..1 -> 0..3; kokonaisosa = vasen valittu,
    // desimaaliosa = kuinka paljon oikeaa valittua sekoitetaan mukaan.
    const float scaled = juce::jlimit (0.0f, 1.0f, position) * static_cast<float> (numChosen - 1);
    const int index = juce::jlimit (0, numChosen - 2, static_cast<int> (scaled));
    const float fraction = scaled - static_cast<float> (index);

    weights[static_cast<std::size_t> (chosen[static_cast<std::size_t> (index)])]     = 1.0f - fraction;
    weights[static_cast<std::size_t> (chosen[static_cast<std::size_t> (index + 1)])] = fraction;
    return weights;
}

void AudioEngine::setFeedbackTargets (const EngineParams& params, bool jumpImmediately) noexcept
{
    for (std::size_t k = 0; k < smoothedFeedback.size(); ++k)
    {
        const auto& in = params.feedback[k];
        auto& fb = smoothedFeedback[k];

        const auto sourceWeights = scanWeights (in.sourcePosition, in.sourceSelected);
        const auto destWeights   = scanWeights (in.destPosition, in.destSelected);

        // Lambda: aseta joko suoraan (reset) tai liukuen (normaali päivitys).
        auto set = [jumpImmediately] (LinearSmoother& smoother, float value)
        {
            if (jumpImmediately)
                smoother.setCurrentAndTargetValue (value);
            else
                smoother.setTargetValue (value);
        };

        for (std::size_t i = 0; i < sourceWeights.size(); ++i) set (fb.sourceWeights[i], sourceWeights[i]);
        for (std::size_t i = 0; i < destWeights.size(); ++i)   set (fb.destWeights[i], destWeights[i]);
        set (fb.amount, in.amountOctaves);
    }

    // TAP käyttää samaa skannauslogiikkaa.
    const auto tapTargets = scanWeights (params.tapPosition, params.tapSelected);
    for (std::size_t i = 0; i < tapTargets.size(); ++i)
    {
        if (jumpImmediately)
            tapWeights[i].setCurrentAndTargetValue (tapTargets[i]);
        else
            tapWeights[i].setTargetValue (tapTargets[i]);
    }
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

    setFeedbackTargets (params, true);

    previousOutputs.fill (0.0f);
    previousGateOutputs.fill (0.0f);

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

    setFeedbackTargets (params, false);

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
    // --- Takaisinkytkennät A ja B (Trace -> Path) --------------------------
    // Lähteet edelliseltä näytteeltä: OSC 1–6, GATE A, GATE B, DAC.
    // Source-nuppi ristihäivyttää valittujen lähteiden välillä; Dest-nuppi
    // jakaa signaalin valittujen oskillaattorien FM-tuloihin. Painot on
    // laskettu valmiiksi (scanWeights) ja ne liukuvat pehmeästi.
    // Tulos: FM-siirtymä oktaaveina jokaiselle oskillaattorille.
    const std::array<float, numFeedbackSources> sources {
        previousOutputs[0], previousOutputs[1], previousOutputs[2],
        previousOutputs[3], previousOutputs[4], previousOutputs[5],
        previousGateOutputs[0], previousGateOutputs[1], dacOutput
    };

    std::array<float, numOscillators> feedbackOctaves {};

    for (auto& fb : smoothedFeedback)
    {
        // Kaikkia pehmentimiä edistetään joka näytteellä (myös Amountin
        // ollessa 0), jotta ne pysyvät ajassa.
        const float amount = fb.amount.getNextValue();

        float signal = 0.0f;
        for (std::size_t i = 0; i < sources.size(); ++i)
            signal += sources[i] * fb.sourceWeights[i].getNextValue();
        signal *= amount;

        for (std::size_t j = 0; j < feedbackOctaves.size(); ++j)
            feedbackOctaves[j] += signal * fb.destWeights[j].getNextValue();
    }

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
        const double baseFrequency = smoothedFrequencies[i].getNextValue();

        // FM-siirtymä oktaaveina: ketjun edellinen oskillaattori + takaisinkytkennät.
        float fmOctaves = feedbackOctaves[i];

        if (i > 0)
        {
            const float depth = smoothedDepths[i - 1].getNextValue();
            fmOctaves += depth * outputs[i - 1];
        }

        // Rajaus: takaisinkytkentä ei voi viedä taajuutta järjettömyyksiin.
        fmOctaves = juce::jlimit (-maxFmOctaves, maxFmOctaves, fmOctaves);

        oscillators[i].setFrequency (baseFrequency * std::exp2 (static_cast<double> (fmOctaves)), sampleRate);
        outputs[i] = oscillators[i].nextSample();
    }

    // --- Logiikkaportit A ja B ----------------------------------------------
    // Logiikka näkee oskillaattorista vain etumerkin: > 0 = 1, muuten 0.
    // Portin lähtö on ±1-kantti (1 -> +1, 0 -> -1).
    // Huom: porttien hypyt eivät ole PolyBLEP-pyöristettyjä, joten niissä on
    // laskostumista ("raaka" logiikkasointi). CLEAN/RAW-kytkin myöhemmin.
    float logicSum = 0.0f;

    for (std::size_t g = 0; g < gates.size(); ++g)
    {
        const auto& gate = gates[g];
        const bool a = outputs[static_cast<std::size_t> (gate.input1)] > 0.0f;
        const bool b = outputs[static_cast<std::size_t> (gate.input2)] > 0.0f;
        const float gateOutput = evaluateGate (gate.type, a, b) ? 1.0f : -1.0f;

        previousGateOutputs[g] = gateOutput;   // takaisinkytkennälle seuraavalla näytteellä
        logicSum += gateOutput;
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
    // TAP: oskillaattoriääni valitusta kohdasta ketjua (ristihäivytys
    // kahden vierekkäisen kohdan välillä). ALL = kaikkien summa skaalattuna.
    float allSum = 0.0f;
    for (const float out : outputs)
        allSum += out;

    float oscSignal = 0.0f;
    for (std::size_t i = 0; i < outputs.size(); ++i)
        oscSignal += outputs[i] * tapWeights[i].getNextValue();
    oscSignal += allSum * allSumScale * tapWeights[numOscillators].getNextValue();

    previousOutputs = outputs;   // takaisinkytkennälle seuraavalla näytteellä

    return oscSignal * smoothedOscLevel.getNextValue()
         + logicSignal * smoothedLogicLevel.getNextValue()
         + dacOutput * smoothedDacLevel.getNextValue();
}
