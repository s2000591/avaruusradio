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
    for (auto& level : smoothedGateLevels)
        level.reset (sampleRate, levelSmoothingSeconds);
    smoothedDacLevel.reset (sampleRate, levelSmoothingSeconds);

    tuner.prepare (sampleRate);
    pllTuner.prepare (sampleRate);
    pllWeight.reset (sampleRate, 0.03);
    for (auto* s : { &smoothedTunerOctave, &smoothedTunerReso, &smoothedTunerMode, &smoothedTunerDrift })
        s->reset (sampleRate, 0.05);

    for (auto& fb : smoothedFeedback)
    {
        for (auto& w : fb.sourceWeights) w.reset (sampleRate, depthSmoothingSeconds);
        for (auto& w : fb.destWeights)   w.reset (sampleRate, depthSmoothingSeconds);
        fb.amount.reset (sampleRate, depthSmoothingSeconds);
    }

    for (auto& w : tapWeights)
        w.reset (sampleRate, depthSmoothingSeconds);

    smoothedDriftAmount.reset (sampleRate, depthSmoothingSeconds);

    for (std::size_t w = 0; w < smoothedWaveShape.size(); ++w)
    {
        smoothedWaveShape[w].reset (sampleRate, depthSmoothingSeconds);
        smoothedWaveSkew[w].reset (sampleRate, depthSmoothingSeconds);
    }
    for (auto& weights : waveSelectWeights)
        for (auto& weight : weights)
            weight.reset (sampleRate, waveSelectSeconds);
    smoothedPulseWidth.reset (sampleRate, depthSmoothingSeconds);
    for (auto& level : smoothedMixLevels)
        level.reset (sampleRate, levelSmoothingSeconds);
    mixDiffWeight.reset (sampleRate, waveSelectSeconds);

    // VU-mittarien tasajännitteen poisto: n. 10 Hz:n yksinapainen keskiarvo.
    meterMeanCoefficient = static_cast<float> (1.0 - std::exp (-juce::MathConstants<double>::twoPi * 10.0 / sampleRate));

    // Yksinapaisen alipäästön kerroin: kuinka suuren osan matkasta kohti
    // uutta arvoa liu'utaan yhden näytteen aikana.
    fmSmoothingCoefficient = static_cast<float> (1.0 - std::exp (-1.0 / (fmSmoothingSeconds * sampleRate)));
    edgeMaxRampSamples     = static_cast<float> (juce::jmax (1.0, edgeMaxRampSeconds * sampleRate));
    tunerPowerCoefficient  = static_cast<float> (1.0 - std::exp (-1.0 / (0.3 * sampleRate)));
    dacSlowCoefficient     = static_cast<float> (1.0 - std::exp (-1.0 / (0.1 * sampleRate)));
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

void AudioEngine::updateScanTargets (bool jumpImmediately) noexcept
{
    // Lambda: aseta joko suoraan (reset) tai liukuen (normaali päivitys).
    auto set = [jumpImmediately] (LinearSmoother& smoother, float value)
    {
        if (jumpImmediately)
            smoother.setCurrentAndTargetValue (value);
        else
            smoother.setTargetValue (value);
    };

    // Drift siirtää skannausnuppeja: X ja Y eri nuppeihin, jotta ne eivät
    // liiku samaan tahtiin. Siirtymä on enintään ±driftMaxScan * Amount.
    const float scanOffsetX = driftXStereo * driftMaxScan * currentDriftAmount;
    const float scanOffsetY = driftYStereo * driftMaxScan * currentDriftAmount;
    const std::array<float, 2> sourceOffsets { scanOffsetX, scanOffsetY };   // FB A, FB B
    const std::array<float, 2> destOffsets   { scanOffsetY, scanOffsetX };

    for (std::size_t k = 0; k < smoothedFeedback.size(); ++k)
    {
        const auto& in = scanFeedback[k];
        auto& fb = smoothedFeedback[k];

        liveScanPositions[1 + 2 * k] = in.sourcePosition + sourceOffsets[k];
        liveScanPositions[2 + 2 * k] = in.destPosition + destOffsets[k];
        const auto sourceWeights = scanWeights (in.sourcePosition + sourceOffsets[k], in.sourceSelected);
        const auto destWeights   = scanWeights (in.destPosition + destOffsets[k], in.destSelected);

        for (std::size_t i = 0; i < sourceWeights.size(); ++i) set (fb.sourceWeights[i], sourceWeights[i]);
        for (std::size_t i = 0; i < destWeights.size(); ++i)   set (fb.destWeights[i], destWeights[i]);
        set (fb.amount, in.amountOctaves);
    }

    // TAP käyttää samaa skannauslogiikkaa (Drift ei liikuta sitä).
    // Infraääni-oskillaattorit (perustaajuus < 20 Hz) ohitetaan, vaikka käyttäjä
    // olisi valinnut ne: hitaina ne kuuluisivat vain naksuina (I-030).
    auto tapSelectedAudible = scanTapSelected;
    for (std::size_t i = 0; i < oscAudible.size(); ++i)
        tapSelectedAudible[i] = tapSelectedAudible[i] && oscAudible[i];

    liveScanPositions[0] = scanTapPosition;
    const auto tapTargets = scanWeights (scanTapPosition, tapSelectedAudible);
    for (std::size_t i = 0; i < tapTargets.size(); ++i)
        set (tapWeights[i], tapTargets[i]);
}

void AudioEngine::updateSlewCoefficient() noexcept
{
    // Slew yksinapaisena alipäästönä, aikavakio suhteessa yhden rekisteriaskeleen
    // pituuteen (1 / kellon todellinen taajuus): 100 % -> aikavakio = askel / 3,
    // jolloin DAC ehtii liukua n. 95 % matkasta ennen seuraavaa askelta.
    // Näin Slew toimii samoin 5 Hz:n ja 5 kHz:n kellolla.
    if (registerSlew <= 0.0f)
    {
        slewCoefficient = 0.0f;   // terävät portaat
        return;
    }

    // Clock Div hidastaa askeleita -> slew'n aikavakio pitenee samassa suhteessa.
    const double clockHz = juce::jmax (0.05, static_cast<double> (currentFrequencies[static_cast<std::size_t> (registerClock)]))
                           / registerClockDiv;
    const double timeConstant = registerSlew * (1.0 / clockHz) / 3.0;
    slewCoefficient = static_cast<float> (std::exp (-1.0 / (timeConstant * sampleRate)));
}

void AudioEngine::updateDrift() noexcept
{
    drift.step();

    // Stereo (Spread): R-kanavan Drift kiertää X/Y-tasossa (90° täydellä Spreadilla)
    // -> sama liike, eri vaihe; lisäksi pieni vastakkainen virityserö L/R.
    driftXStereo = drift.getX();
    driftYStereo = drift.getY();
    if (stereoSide > 0 && stereoSpread > 0.0f)
    {
        const float angle = stereoSpread * juce::MathConstants<float>::halfPi;
        const float c = std::cos (angle), s = std::sin (angle);
        driftXStereo = drift.getX() * c - drift.getY() * s;
        driftYStereo = drift.getX() * s + drift.getY() * c;
    }
    for (std::size_t i = 0; i < stereoDetuneOctaves.size(); ++i)
        stereoDetuneOctaves[i] = static_cast<float> (stereoSide) * (i % 2 == 0 ? 1.0f : -1.0f)
                                 * stereoSpread * stereoMaxDetuneOctaves;

    // Kellon taajuus voi muuttua (FM, takaisinkytkentä, Drift) -> slew seuraa.
    updateSlewCoefficient();

    // Viritys: X siirtää parittomia oskillaattoreita (1, 3, 5), Y parillisia
    // (2, 4, 6) -> oskillaattorien keskinäiset suhteet vaeltavat hitaasti.
    const float pitchX = driftXStereo * driftMaxPitchOctaves * currentDriftAmount;
    const float pitchY = driftYStereo * driftMaxPitchOctaves * currentDriftAmount;

    for (std::size_t i = 0; i < driftOctaves.size(); ++i)
        driftOctaves[i] = (i % 2 == 0) ? pitchX : pitchY;

    // Tuner: Drift vaeltaa filtterin taajuutta (X:n ja Y:n keskiarvo -> eri
    // liike kuin kummassakaan oskillaattoriryhmässä). Oma määränuppi (Tuner Drift).
    tunerDriftOctaves = 0.5f * (driftXStereo + driftYStereo) * tunerDriftMaxOctaves;

    updateScanTargets (false);
}

void AudioEngine::reset (const EngineParams& params) noexcept
{
    modDeltas = {};

    for (std::size_t i = 0; i < oscillators.size(); ++i)
    {
        oscillators[i].reset();
        smoothedFrequencies[i].setCurrentAndTargetValue (params.oscFrequencyHz[i]);
    }

    for (std::size_t i = 0; i < smoothedDepths.size(); ++i)
        smoothedDepths[i].setCurrentAndTargetValue (params.fmDepthOctaves[i]);

    smoothedOscLevel.setCurrentAndTargetValue (params.oscLevel);
    for (std::size_t g = 0; g < smoothedGateLevels.size(); ++g)
        smoothedGateLevels[g].setCurrentAndTargetValue (params.gateLevels[g]);
    smoothedDacLevel.setCurrentAndTargetValue (params.dacLevel);
    mixDiffWeight.setCurrentAndTargetValue (params.mixMode == 1 ? 1.0f : 0.0f);

    tuner.reset();
    pllTuner.reset();
    pllWeight.setCurrentAndTargetValue (params.tunerType == 1 ? 1.0f : 0.0f);
    smoothedTunerOctave.setCurrentAndTargetValue (std::log2 (params.tunerCutoffHz));
    smoothedTunerReso.setCurrentAndTargetValue (params.tunerResonance);
    smoothedTunerMode.setCurrentAndTargetValue (params.tunerMode);
    smoothedTunerDrift.setCurrentAndTargetValue (params.tunerDrift);
    tunerDriftOctaves = 0.0f;

    // Drift tunnettuun alkutilaan (toistettavuus).
    drift.reset();
    driftCountdown = 0;
    smoothedDriftAmount.setCurrentAndTargetValue (params.driftAmount);
    currentDriftAmount = params.driftAmount;
    driftOctaves.fill (0.0f);

    previousOutputs.fill (0.0f);
    previousGateOutputs.fill (0.0f);
    for (auto& smoother : gateEdgeSmoothers)
        smoother.reset();
    dacEdgeSmoother.reset();
    dacMixOutput = 0.0f;
    smoothedFmOctaves.fill (0.0f);
    squareOutputs.fill (0.0f);

    for (std::size_t w = 0; w < smoothedWaveShape.size(); ++w)
    {
        smoothedWaveShape[w].setCurrentAndTargetValue (params.waves[w].shape);
        smoothedWaveSkew[w].setCurrentAndTargetValue (params.waves[w].skew);
    }
    setWaveSelection (params.oscWave, true);
    smoothedPulseWidth.setCurrentAndTargetValue (params.pulseWidth);
    for (std::size_t i = 0; i < smoothedMixLevels.size(); ++i)
        smoothedMixLevels[i].setCurrentAndTargetValue (params.oscMixLevel[i] * panGain (params.oscPan[i]));

    // Rekisteri tunnettuun alkutilaan (kaikki bitit 0) ja satunnaisuus alkuun.
    registerBits = registerStartPattern;
    previousClockHigh = false;
    clockDivCounter = 0;
    dataDivCounter = 0;
    previousDataHigh = false;
    dividedDataHigh = false;
    // v4: vaiheet alkukuviosta (±1), jakajat ja ulkoinen kello nollaan.
    for (std::size_t b = 0; b < registerStages.size(); ++b)
        registerStages[b] = ((registerStartPattern >> b) & 1) != 0 ? 1.0f : -1.0f;
    gateDivCounters = {};
    gateDivPreviousHigh = {};
    gateDividedHigh = {};
    feedbackRawSignal = {};
    previousSourceClockHigh = false;
    externalClockPending = false;
    dacOutput = 0.0f;
    random.setSeed (randomSeed);

    applyDiscreteParams (params);
    updateScanTargets (true);
}

void AudioEngine::setWaveSelection (const std::array<int, numOscillators>& oscWave, bool jumpImmediately) noexcept
{
    for (std::size_t i = 0; i < waveSelectWeights.size(); ++i)
    {
        for (std::size_t option = 0; option < waveSelectWeights[i].size(); ++option)
        {
            const float target = static_cast<int> (option) == oscWave[i] ? 1.0f : 0.0f;
            if (jumpImmediately)
                waveSelectWeights[i][option].setCurrentAndTargetValue (target);
            else
                waveSelectWeights[i][option].setTargetValue (target);
        }
    }
}

void AudioEngine::applyDiscreteParams (const EngineParams& params) noexcept
{
    gates = params.gates;
    registerClock = params.registerClock;
    registerData = params.registerData;
    registerLoop = params.registerLoop;
    registerClockDiv = juce::jmax (1, params.registerClockDiv);
    registerDataDiv  = juce::jmax (1, params.registerDataDiv);
    registerLength   = juce::jlimit (2, 8, params.registerLength);
    registerClockSource = juce::jlimit (0, static_cast<int> (regClockSync), params.registerClockSource);
    registerDataSource  = juce::jlimit (0, 2, params.registerDataSource);
    registerLoopXor     = params.registerLoopXor;
    registerAnalog      = params.registerAnalog;
    for (std::size_t k = 0; k < feedbackLogic.size(); ++k)
        feedbackLogic[k] = juce::jlimit (0.0f, 1.0f, params.feedbackLogic[k]);

    mixDiffWeight.setTargetValue (params.mixMode == 1 ? 1.0f : 0.0f);
    stereoSpread   = juce::jlimit (0.0f, 1.0f, params.stereoSpread);
    stereoCoupling = juce::jlimit (0.0f, 1.0f, params.stereoCoupling);

    // DAC → viritys (I-084): asteikon sävelet valmiiksi listaksi (ei muistinvarausta).
    dacPitchTarget = juce::jlimit (0, numOscillators + 1, params.dacPitchTarget);
    {
        static constexpr std::array<int, 6> scaleMasks {
            0xFFF,                                                                          // CHROM
            (1 << 0) | (1 << 2) | (1 << 4) | (1 << 5) | (1 << 7) | (1 << 9) | (1 << 11),   // MAJOR
            (1 << 0) | (1 << 2) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 8) | (1 << 10),   // MINOR
            (1 << 0) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 10),                         // PENTA (molli)
            (1 << 0) | (1 << 7),                                                            // 5TH: perussävel + kvintti
            (1 << 0) };                                                                     // OCT
        const int mask = scaleMasks[static_cast<std::size_t> (juce::jlimit (0, 5, params.dacPitchScale))];
        const int range = juce::jlimit (1, 36, params.dacPitchRange);
        dacPitchNoteCount = 0;
        for (int semitone = 0; semitone <= range && dacPitchNoteCount < static_cast<int> (dacPitchNotes.size()); ++semitone)
            if (((mask >> (semitone % 12)) & 1) != 0)
                dacPitchNotes[static_cast<std::size_t> (dacPitchNoteCount++)] = semitone;
    }

    registerSlew = params.registerSlew;
    updateSlewCoefficient();

    // Skannausnuppien asetukset talteen (Drift lisää niihin siirtymänsä).
    scanFeedback = params.feedback;
    scanTapPosition = params.tapPosition;
    scanTapSelected = params.tapSelected;

    drift.setCycleSeconds (params.driftCycleSeconds, sampleRate);
    drift.setShape (params.driftType, params.driftCharacter, params.driftSpread);   // v4
    pllWeight.setTargetValue (params.tunerType == 1 ? 1.0f : 0.0f);                // v4 build 4

    rawMode = params.rawMode;
    fmMode = params.fmMode;
    oscLowRange = params.oscLowRange;
    tuneLocked = params.tuneLocked;

    // Kuultavuus perustaajuuden mukaan (alue + Tune, ennen FM:ää) ja ALL-summan
    // skaalaus mukana olevien määrän mukaan: 1/sqrt(n) pitää tason tasaisena.
    int numAudible = 0;
    for (std::size_t i = 0; i < oscAudible.size(); ++i)
    {
        // Sama alaraja kuin itse oskillaattorilla (HI >= 50 Hz, LO >= 0,05 Hz),
        // jotta HI-oskillaattori ei koskaan jää Tapista pois (esim. Tune alaspäin).
        const double floorHz = params.oscLowRange[i] ? loRangeMinHz : hiRangeMinHz;
        oscAudible[i] = juce::jmax (static_cast<double> (params.oscFrequencyHz[i]), floorHz) >= minAudibleHz;
        numAudible += oscAudible[i] ? 1 : 0;
    }
    allSumScale = numAudible > 0 ? 1.0f / std::sqrt (static_cast<float> (numAudible)) : 0.0f;
    for (auto& osc : oscillators)
        osc.setBandLimited (! rawMode);
}

void AudioEngine::setTargets (const EngineParams& params) noexcept
{
    for (std::size_t i = 0; i < smoothedFrequencies.size(); ++i)
        smoothedFrequencies[i].setTargetValue (params.oscFrequencyHz[i]);

    for (std::size_t i = 0; i < smoothedDepths.size(); ++i)
        smoothedDepths[i].setTargetValue (params.fmDepthOctaves[i]);

    smoothedOscLevel.setTargetValue (params.oscLevel);
    for (std::size_t g = 0; g < smoothedGateLevels.size(); ++g)
        smoothedGateLevels[g].setTargetValue (params.gateLevels[g]);
    smoothedDacLevel.setTargetValue (params.dacLevel);
    smoothedDriftAmount.setTargetValue (params.driftAmount);

    smoothedTunerOctave.setTargetValue (std::log2 (params.tunerCutoffHz));
    smoothedTunerReso.setTargetValue (params.tunerResonance);
    smoothedTunerMode.setTargetValue (params.tunerMode);
    smoothedTunerDrift.setTargetValue (params.tunerDrift);

    for (std::size_t w = 0; w < smoothedWaveShape.size(); ++w)
    {
        smoothedWaveShape[w].setTargetValue (params.waves[w].shape);
        smoothedWaveSkew[w].setTargetValue (params.waves[w].skew);
    }
    setWaveSelection (params.oscWave, false);
    smoothedPulseWidth.setTargetValue (params.pulseWidth);
    for (std::size_t i = 0; i < smoothedMixLevels.size(); ++i)
        smoothedMixLevels[i].setTargetValue (params.oscMixLevel[i] * panGain (params.oscPan[i]));   // v4: pan

    applyDiscreteParams (params);
    updateScanTargets (false);
}

void AudioEngine::setTargets (const EngineParams& base, const EngineParams& modulated) noexcept
{
    // Kaikki (myös pehmentämättömät asetukset) moduloiduista arvoista...
    setTargets (modulated);

    // ...mutta pehmennetyt arvot liukuvat perusarvoihin, ja modulaatio lisätään
    // erotuksena pehmennyksen jälkeen (renderSample).
    for (std::size_t i = 0; i < smoothedFrequencies.size(); ++i)
    {
        smoothedFrequencies[i].setTargetValue (base.oscFrequencyHz[i]);
        modDeltas.frequencyRatio[i] = base.oscFrequencyHz[i] > 0.0f
            ? static_cast<double> (modulated.oscFrequencyHz[i]) / base.oscFrequencyHz[i] : 1.0;
    }
    for (std::size_t i = 0; i < smoothedDepths.size(); ++i)
    {
        smoothedDepths[i].setTargetValue (base.fmDepthOctaves[i]);
        modDeltas.depthOctaves[i] = modulated.fmDepthOctaves[i] - base.fmDepthOctaves[i];
    }
    for (std::size_t k = 0; k < 2; ++k)
        modDeltas.feedbackAmount[k] = modulated.feedback[k].amountOctaves - base.feedback[k].amountOctaves;

    smoothedOscLevel.setTargetValue (base.oscLevel);
    modDeltas.oscLevel = modulated.oscLevel - base.oscLevel;
    for (std::size_t g = 0; g < smoothedGateLevels.size(); ++g)
    {
        smoothedGateLevels[g].setTargetValue (base.gateLevels[g]);
        modDeltas.gateLevels[g] = modulated.gateLevels[g] - base.gateLevels[g];
    }
    smoothedDacLevel.setTargetValue (base.dacLevel);
    modDeltas.dacLevel = modulated.dacLevel - base.dacLevel;
    smoothedDriftAmount.setTargetValue (base.driftAmount);
    modDeltas.driftAmount = modulated.driftAmount - base.driftAmount;

    smoothedTunerOctave.setTargetValue (std::log2 (base.tunerCutoffHz));
    modDeltas.tunerOctave = std::log2 (modulated.tunerCutoffHz) - std::log2 (base.tunerCutoffHz);
    smoothedTunerReso.setTargetValue (base.tunerResonance);
    modDeltas.tunerReso = modulated.tunerResonance - base.tunerResonance;
    smoothedTunerMode.setTargetValue (base.tunerMode);
    modDeltas.tunerMode = modulated.tunerMode - base.tunerMode;
    smoothedTunerDrift.setTargetValue (base.tunerDrift);
    modDeltas.tunerDrift = modulated.tunerDrift - base.tunerDrift;

    for (std::size_t w = 0; w < smoothedWaveShape.size(); ++w)
    {
        smoothedWaveShape[w].setTargetValue (base.waves[w].shape);
        modDeltas.waveShape[w] = modulated.waves[w].shape - base.waves[w].shape;
        smoothedWaveSkew[w].setTargetValue (base.waves[w].skew);
        modDeltas.waveSkew[w] = modulated.waves[w].skew - base.waves[w].skew;
    }
    smoothedPulseWidth.setTargetValue (base.pulseWidth);
    modDeltas.pulseWidth = modulated.pulseWidth - base.pulseWidth;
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
    // --- Drift: askel 32 näytteen välein (hidas liike, kevyt laskea) ---------
    currentDriftAmount = juce::jlimit (0.0f, 1.0f, smoothedDriftAmount.getNextValue() + modDeltas.driftAmount);

    if (--driftCountdown <= 0)
    {
        driftCountdown = DriftGenerator::stepSamples;
        updateDrift();
    }

    // --- Takaisinkytkennät A ja B (Trace -> Path) --------------------------
    // Lähteet edelliseltä näytteeltä: OSC 1–6, GATE A, GATE B, DAC.
    // Source-nuppi ristihäivyttää valittujen lähteiden välillä; Dest-nuppi
    // jakaa signaalin valittujen oskillaattorien FM-tuloihin. Painot on
    // laskettu valmiiksi (scanWeights) ja ne liukuvat pehmeästi.
    // Tulos: FM-siirtymä oktaaveina jokaiselle oskillaattorille.
    std::array<float, numFeedbackSources> sources {
        previousOutputs[0], previousOutputs[1], previousOutputs[2],
        previousOutputs[3], previousOutputs[4], previousOutputs[5],
        previousGateOutputs[0], previousGateOutputs[1], dacOutput
    };

    // Stereo Coupling (R-kanava): lähteet osittain L-moottorista -> kaaos ei
    // erkaannu kanavien välillä täysin (100 % = R:n takaisinkytkennät L:stä).
    const bool coupled = couplingSource != nullptr && stereoCoupling > 0.0f;
    if (coupled)
    {
        const std::array<float, numFeedbackSources> left {
            couplingSource->getOscillatorOutput (0), couplingSource->getOscillatorOutput (1),
            couplingSource->getOscillatorOutput (2), couplingSource->getOscillatorOutput (3),
            couplingSource->getOscillatorOutput (4), couplingSource->getOscillatorOutput (5),
            couplingSource->getGateOutput (0), couplingSource->getGateOutput (1), couplingSource->getDacOutput()
        };
        for (std::size_t i = 0; i < sources.size(); ++i)
            sources[i] += stereoCoupling * (left[i] - sources[i]);
    }

    std::array<float, numOscillators> feedbackOctaves {};

    for (std::size_t k = 0; k < smoothedFeedback.size(); ++k)
    {
        auto& fb = smoothedFeedback[k];

        // Kaikkia pehmentimiä edistetään joka näytteellä (myös Amountin
        // ollessa 0), jotta ne pysyvät ajassa.
        const float amount = fb.amount.getNextValue() + modDeltas.feedbackAmount[k];

        float signal = 0.0f;
        for (std::size_t i = 0; i < sources.size(); ++i)
            signal += sources[i] * fb.sourceWeights[i].getNextValue();
        feedbackRawSignal[k] = signal;   // v4: logiikkaan (I-004) ilman Amountia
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
    std::array<float, numOscillators> audioGains {};   // kuuluvuuden tasaus miksaukseen

    // WAVE 1/2 -lohkojen tämän näytteen Shape ja Skew (modulaatio mukana).
    std::array<float, numWaveBlocks> waveShapes {}, waveSkews {};
    for (std::size_t w = 0; w < waveShapes.size(); ++w)
    {
        waveShapes[w] = juce::jlimit (0.0f, 1.0f, smoothedWaveShape[w].getNextValue() + modDeltas.waveShape[w]);
        waveSkews[w]  = juce::jlimit (-1.0f, 1.0f, smoothedWaveSkew[w].getNextValue() + modDeltas.waveSkew[w]);
    }

    // Pulssinleveys (I-117) kaikille oskillaattoreille (vaikuttaa SQR-aaltoon, logiikkaan ja rekisteriin).
    const float pulseWidth = juce::jlimit (0.05f, 0.95f, smoothedPulseWidth.getNextValue() + modDeltas.pulseWidth);

    for (std::size_t i = 0; i < oscillators.size(); ++i)
    {
        oscillators[i].setPulseWidth (pulseWidth);
        const double baseFrequency = smoothedFrequencies[i].getNextValue() * modDeltas.frequencyRatio[i];

        // FM-määrä: ketjun edellinen oskillaattori + takaisinkytkennät.
        // EXP: oktaaveina; LIN/TZ: lineaarinen indeksi (sama nupin arvo).
        // Driftin hidas viritysvaellus lisätään erikseen aina oktaaveina.
        float fmOctaves = feedbackOctaves[i];

        if (i > 0)
        {
            const float depth = smoothedDepths[i - 1].getNextValue() + modDeltas.depthOctaves[i - 1];
            // Coupling: R:n modulaattori sekoitetaan L:n samaan oskillaattoriin
            // (L on jo laskettu tältä näytteeltä).
            float modulator = outputs[i - 1];
            if (coupled)
                modulator += stereoCoupling * (couplingSource->getOscillatorOutput (static_cast<int> (i) - 1) - modulator);
            fmOctaves += depth * modulator;
        }

        // Rajaus: takaisinkytkentä ei voi viedä taajuutta järjettömyyksiin.
        fmOctaves = juce::jlimit (-maxFmOctaves, maxFmOctaves, fmOctaves);

        // CLEAN: FM-siirtymä liukuu hyvin lyhyesti (n. 0,2 ms), jotta taajuus
        // ei hyppää hetkessä. RAW: raaka hyppy (tila pidetään silti ajan
        // tasalla, ettei tilan vaihto aiheuta hyppyä).
        auto& smoothed = smoothedFmOctaves[i];
        if (rawMode)
            smoothed = fmOctaves;
        else
            smoothed += fmSmoothingCoefficient * (fmOctaves - smoothed);
        fmOctaves = smoothed;

        // Alaraja: HI-oskillaattori ei vajoa infraäänelle (naksut -> surina).
        const double minFrequency = oscLowRange[i] ? loRangeMinHz : hiRangeMinHz;
        // DAC → viritys (I-084): kvantisoitu sävelaskel lisätään Driftin tapaan oktaaveina.
        // Virityslukko (I-091): ALL ei koske lukittua oskillaattoria (yksittäinen kohde koskee).
        const bool dacPitchHere = dacPitchTarget == static_cast<int> (i) + 1
                                  || (dacPitchTarget == numOscillators + 1 && ! tuneLocked[i]);
        const float pitchOctaves = driftOctaves[i] + stereoDetuneOctaves[i] + (dacPitchHere ? dacPitchOctaves : 0.0f);
        const double drifted = baseFrequency * std::exp2 (static_cast<double> (pitchOctaves));
        double frequency;

        if (fmMode == 0)
        {
            // EXP (v1): modulaattori ±1 siirtää taajuutta ±syvyys oktaavia.
            frequency = juce::jmax (minFrequency, drifted * std::exp2 (static_cast<double> (fmOctaves)));
        }
        else
        {
            // LIN / TZ: taajuus = perus × (1 + indeksi × modulaattori). Keskitaajuus
            // pysyy paikallaan -> metallisia sivukaistoja vaelluksen sijaan.
            frequency = drifted * (1.0 + static_cast<double> (fmOctaves));

            if (fmMode == 1)
                frequency = juce::jmax (minFrequency, frequency);   // LIN: pysähtyy alarajaan
            // TZ: negatiivinen taajuus sallitaan -> vaihe kulkee taaksepäin,
            // ääni pysyy vireessä syvälläkin modulaatiolla.
        }

        oscillators[i].setFrequency (frequency, sampleRate);
        currentFrequencies[i] = static_cast<float> (std::abs (frequency));

        // Aaltomuoto: SQR = alkuperäinen kantti; W1/W2 = muotoiltu aalto samasta
        // vaiheesta. Valinnan vaihto ristihäivyttää (painot liukuvat).
        // Muotoiltu aalto menee FM-ketjuun, takaisinkytkentään ja miksaukseen;
        // logiikka ja rekisteri lukevat kantin (squareOutputs).
        auto& weights = waveSelectWeights[i];
        const double phase = oscillators[i].getPhase();
        const double increment = std::abs (oscillators[i].getIncrement());
        const float square = oscillators[i].nextSample();

        const float squareWeight = weights[0].getNextValue();
        float wave = square * squareWeight;
        float gain = squareWeight;
        for (std::size_t w = 0; w < static_cast<std::size_t> (numWaveBlocks); ++w)
        {
            const float weight = weights[1 + w].getNextValue();
            if (weight > 0.0f)
            {
                wave += weight * WaveShape::render (phase, increment, waveShapes[w], waveSkews[w], ! rawMode);
                gain += weight * WaveShape::loudnessGain (waveShapes[w]);
            }
        }

        squareOutputs[i] = square;
        outputs[i] = wave;
        audioGains[i] = gain;
    }

    // --- Logiikkaportit A ja B ----------------------------------------------
    // Logiikka näkee oskillaattorista vain etumerkin: > 0 = 1, muuten 0.
    // Portin lähtö on ±1-kantti (1 -> +1, 0 -> -1).
    // Huom: porttien hypyt eivät ole PolyBLEP-pyöristettyjä, joten niissä on
    // laskostumista ("raaka" logiikkasointi). CLEAN/RAW-kytkin myöhemmin.

    // v4 (I-004): takaisinkytkentä logiikkaan. Polun lähdesignaali (Source-skannaus,
    // ilman Amountia) lisätään logiikan näkemään arvoon ennen etumerkin tulkintaa.
    // Kantti on ±1, joten pieni häiriö ei vaikuta; kun |häiriö| > 1 vastakkaiseen
    // suuntaan, bitti kääntyy -> takaisinkytkentä "rikkoo" logiikkaa kaoottisesti.
    // 100 % = häiriö enintään ±2. 0 % = ei vaikutusta (bittitarkasti ennallaan).
    const float logicNoise = 2.0f * (feedbackLogic[0] * feedbackRawSignal[0] + feedbackLogic[1] * feedbackRawSignal[1]);
    auto logicHigh = [this, logicNoise] (int osc)
    {
        return squareOutputs[static_cast<std::size_t> (osc)] + logicNoise > 0.0f;
    };

    for (std::size_t g = 0; g < gates.size(); ++g)
    {
        const auto& gate = gates[g];
        const bool a = logicHigh (gate.input1);

        // v4: Div jakaa In 2:n (Dichotomy Paradox -henkinen): binäärilaskuri laskee
        // nousevia reunoja; jaettu signaali on ylhäällä jakson ensimmäisen puoliskon.
        // ÷2 = oktaavi alas, ÷16 = neljä oktaavia -> porttiin tulee aliharmoninen.
        const bool in2High = logicHigh (gate.input2);
        bool b = in2High;
        if (gate.div > 1)
        {
            if (in2High && ! gateDivPreviousHigh[g])
            {
                gateDivCounters[g] = (gateDivCounters[g] + 1) % gate.div;
                gateDividedHigh[g] = gateDivCounters[g] < gate.div / 2;
            }
            b = gateDividedHigh[g];
        }
        gateDivPreviousHigh[g] = in2High;

        const float gateOutput = evaluateGate (gate.type, a, b) ? 1.0f : -1.0f;

        // Nouseva reuna -> laskuri UI:n porttimittarille (vaihteleeko lähtö oikeasti).
        if (gateOutput > 0.0f && previousGateOutputs[g] <= 0.0f)
            ++gateEdges[g];

        previousGateOutputs[g] = gateOutput;   // takaisinkytkennälle seuraavalla näytteellä

        // Miksaukseen menevä versio: CLEAN pehmentää reunat, RAW ei.
        gateEdgeSmoothers[g].process (gateOutput, rawMode, edgeMaxRampSamples);
    }

    // --- Siirtorekisteri ----------------------------------------------------
    // Kellon nousevalla reunalla bitit siirtyvät askeleen vasemmalle ja uusi
    // bitti luetaan datasta. v4: kello voi tulla myös porteista, MIDI-nuoteista
    // tai DAW-tahdista (ulkoinen pulssi), data myös porteista.
    bool clockEdge = false;
    if (registerClockSource == regClockOsc)
    {
        const bool clockHigh = logicHigh (registerClock);
        clockEdge = clockHigh && ! previousClockHigh;
        previousClockHigh = clockHigh;
    }
    else if (registerClockSource == regClockGateA || registerClockSource == regClockGateB)
    {
        const bool clockHigh = previousGateOutputs[registerClockSource == regClockGateA ? 0u : 1u] > 0.0f;
        clockEdge = clockHigh && ! previousSourceClockHigh;
        previousSourceClockHigh = clockHigh;
    }
    else
    {
        clockEdge = externalClockPending;
    }
    externalClockPending = false;

    // Datan arvo: OSC = oskillaattori (analogitilassa todellinen aaltomuoto, W1/W2
    // mukaan lukien), GATE A/B = portin lähtö (±1).
    float dataValue;
    bool dataHigh;
    if (registerDataSource == 0)
    {
        dataHigh = logicHigh (registerData);
        dataValue = juce::jlimit (-1.0f, 1.0f, outputs[static_cast<std::size_t> (registerData)]);
    }
    else
    {
        const float gateValue = previousGateOutputs[registerDataSource == 1 ? 0u : 1u];
        dataHigh = gateValue > 0.0f;
        dataValue = gateValue;
    }

    // Data Div (I-081): jaettu data on hidas kantti, jonka jakso = N datajaksoa
    // (ylhäällä ensimmäiset puolet reunoista). 1:1 = alkuperäinen data.
    if (dataHigh && ! previousDataHigh)
    {
        dataDivCounter = (dataDivCounter + 1) % registerDataDiv;
        dividedDataHigh = dataDivCounter < (registerDataDiv + 1) / 2;
    }
    previousDataHigh = dataHigh;
    const bool dataBit = registerDataDiv <= 1 ? dataHigh : dividedDataHigh;
    if (registerDataDiv > 1)
        dataValue = dividedDataHigh ? 1.0f : -1.0f;   // jaettu data on aina kantti

    // Clock Div (I-081): siirto vain joka N:nnellä nousevalla reunalla.
    bool shiftNow = false;
    if (clockEdge)
    {
        clockDivCounter = (clockDivCounter + 1) % registerClockDiv;
        shiftNow = clockDivCounter == 0;
    }

    if (shiftNow)
    {
        ++registerClockEdges;
        // Loop (Turing Machine -tyyli): todennäköisyydellä registerLoop uusi
        // bitti on rekisterin oma viimeinen bitti (bitti 7) eikä data.
        //   0 %   = kaikki bitit datasta -> kuvio muuttuu koko ajan
        //   100 % = kuvio lukittuu: samat 8 bittiä kiertävät ikuisesti
        //   välissä kuvio on "melkein toistuva" ja muuttuu hitaasti.
        // (Alkuperäinen XOR-kierrätys kuului huonosti, ks. viritysmuistiinpanot.)
        // Length (I-083): "viimeinen" bitti on Length - 1 -> lyhyt silmukka.
        // v4 XOR (I-028): kun bitti ei kierrä, sisään tulee data XOR viimeinen bitti
        // (eikä pelkkä data) -> kuvio muuttuu omasta historiastaan käsin.
        const auto lastIndex = static_cast<std::size_t> (registerLength - 1);
        const bool lastBit = ((registerBits >> (registerLength - 1)) & 1) != 0;
        const float lastValue = registerStages[lastIndex];

        const bool recycle = registerLoop > 0.0f && random.nextFloat() < registerLoop;

        float newValue;
        if (registerAnalog)
        {
            // Analogitila (I-003): vaihe tallentaa datan todellisen arvon. XOR analogisesti
            // = -(data × viimeinen): eri merkit -> +, samat -> - (kuten bittien XOR).
            if (recycle)              newValue = lastValue;
            else if (registerLoopXor) newValue = -(dataValue * lastValue);
            else                      newValue = dataValue;
        }
        else
        {
            const bool newBit = recycle ? lastBit : (registerLoopXor ? (dataBit != lastBit) : dataBit);
            newValue = newBit ? 1.0f : -1.0f;
        }

        for (std::size_t b = registerStages.size() - 1; b > 0; --b)
            registerStages[b] = registerStages[b - 1];
        registerStages[0] = newValue;

        // << 1 = siirto vasemmalle; | lisää uuden bitin oikeaan reunaan.
        // Analogitilassa bitti = vaiheen etumerkki (LEDit, MOD-bitti, laukaisu).
        registerBits = static_cast<std::uint8_t> ((registerBits << 1) | (newValue > 0.0f ? 1 : 0));
    }

    // --- DAC: 8 bittiä luvuksi 0–255 -> -1..+1, slew pehmentää portaat -----
    // DAC lukee Length alinta bittiä täydelle alueelle (2 bittiä = 4 tasoa).
    const int dacMax = (1 << registerLength) - 1;
    float dacLevel01 = static_cast<float> (registerBits & dacMax) / static_cast<float> (dacMax);
    if (registerAnalog)
    {
        // Analogitila: sama painotus (vaihe i paino 2^i), mutta vaiheiden todellisilla
        // arvoilla 0..1 -> ±1-arvoilla tulos on täsmälleen sama kuin digitaalisessa.
        float sum = 0.0f;
        for (int b = 0; b < registerLength; ++b)
            sum += (registerStages[static_cast<std::size_t> (b)] + 1.0f) * 0.5f * static_cast<float> (1 << b);
        dacLevel01 = juce::jlimit (0.0f, 1.0f, sum / static_cast<float> (dacMax));
    }
    const float dacTarget = dacLevel01 * 2.0f - 1.0f;
    dacOutput = dacTarget + slewCoefficient * (dacOutput - dacTarget);

    // DAC → viritys (I-084): DAC:n tasot jaetaan tasaisesti asteikon sävelille
    // (alin taso = perusviritys, ylin = Rangen ylin asteikon sävel). Porras ilman
    // liukumaa; käytetään seuraavalla näytteellä oskillaattoreissa.
    if (dacPitchTarget > 0)
    {
        const float level = dacLevel01;
        const int note = juce::roundToInt (level * static_cast<float> (dacPitchNoteCount - 1));
        dacPitchOctaves = static_cast<float> (dacPitchNotes[static_cast<std::size_t> (juce::jlimit (0, dacPitchNoteCount - 1, note))]) / 12.0f;
    }
    else
    {
        dacPitchOctaves = 0.0f;
    }

    // Miksaukseen menevä versio: CLEAN pehmentää portaat (kuten porttien reunat),
    // RAW ei. Takaisinkytkentä käyttää edelleen dacOutputia.
    // Porras pehmennetään ennen Slew'ta (porras muuttuu vain kellon tahdissa).
    const float dacStep = dacEdgeSmoother.process (dacTarget, rawMode, edgeMaxRampSamples);
    dacMixOutput = dacStep + slewCoefficient * (dacMixOutput - dacStep);

    // Hidas rekisteri (I-087): kun askeltahti (kello / Clock Div) on alle n. 50 Hz,
    // DAC:sta kuuluisi vain napsahduksia ja matalaa jytinää -> häivytetään pois
    // miksauksesta. Takaisinkytkentä, MOD ja DAC Pitch käyttävät DAC:ia edelleen.
    {
        const float stepHz = currentFrequencies[static_cast<std::size_t> (registerClock)]
                             / static_cast<float> (registerClockDiv);
        const float target = juce::jlimit (0.0f, 1.0f, (stepHz - dacSlowFadeLowHz) / (dacSlowFadeHighHz - dacSlowFadeLowHz));
        dacSlowGain += dacSlowCoefficient * (target - dacSlowGain);
    }

    // Logiikkasignaali = porttien A ja B keskiarvo. DAC:lla on oma tasonsa,
    // koska sen porrastettu ääni on omanlaisensa ja kuului 1/3-osuutena huonosti.

    // --- Lähtömiksaus (tavallinen summa; difference rectifier vaiheessa 9) --
    // TAP: oskillaattoriääni valitusta kohdasta ketjua (ristihäivytys
    // kahden vierekkäisen kohdan välillä). ALL = kuultavien oskillaattorien
    // summa skaalattuna (infraääni-oskillaattorit eivät ole mukana, I-030).
    // Mikserin tasot (v3, I-099) painottavat Tapin jälkeen: koskevat vain kuultavaa
    // oskillaattoriääntä, eivät FM-ketjua, takaisinkytkentää eikä logiikkaa.
    std::array<float, numOscillators> mixLevels {};
    for (std::size_t i = 0; i < mixLevels.size(); ++i)
        mixLevels[i] = smoothedMixLevels[i].getNextValue();

    float allSum = 0.0f;
    for (std::size_t i = 0; i < outputs.size(); ++i)
        if (oscAudible[i])
            allSum += outputs[i] * audioGains[i] * mixLevels[i];

    float oscSignal = 0.0f;
    for (std::size_t i = 0; i < outputs.size(); ++i)
        oscSignal += outputs[i] * audioGains[i] * mixLevels[i] * tapWeights[i].getNextValue();
    oscSignal += allSum * allSumScale * tapWeights[numOscillators].getNextValue();

    previousOutputs = outputs;   // takaisinkytkennälle seuraavalla näytteellä

    const std::array<float, 3> contributions {
        oscSignal * juce::jmax (0.0f, smoothedOscLevel.getNextValue() + modDeltas.oscLevel),
        gateEdgeSmoothers[0].out * juce::jmax (0.0f, smoothedGateLevels[0].getNextValue() + modDeltas.gateLevels[0])
            + gateEdgeSmoothers[1].out * juce::jmax (0.0f, smoothedGateLevels[1].getNextValue() + modDeltas.gateLevels[1]),
        dacMixOutput * dacSlowGain * juce::jmax (0.0f, smoothedDacLevel.getNextValue() + modDeltas.dacLevel)
    };

    // VU-mittarit (I-038): huippu vaihtelevasta osasta – tasajännite (esim.
    // jumissa oleva DAC) poistetaan hitaalla keskiarvolla, koska DC-esto
    // poistaa sen myöhemmin eikä sitä kuule.
    for (std::size_t m = 0; m < contributions.size(); ++m)
    {
        meterMean[m] += meterMeanCoefficient * (contributions[m] - meterMean[m]);
        meterPeak[m] = juce::jmax (meterPeak[m], std::abs (contributions[m] - meterMean[m]));
    }

    // Tuner-filtteri miksauksen jälkeen (ennen voimakkuutta, gatea ja turvaketjua).
    // SUM: tavallinen summa. DIFF (difference rectifier): oskillaattoriäänen ja
    // logiikan (portit + DAC) erotuksen itseisarvo -> epälineaarinen yhdistelmä:
    // kun lähteet ovat samassa vaiheessa ne kumoavat toisensa, muuten ne vahvistuvat,
    // ja tasasuuntaus tuplaa taajuuksia. Tasajännite poistuu DC-estossa.
    const float sum = contributions[0] + contributions[1] + contributions[2];
    const float diff = std::abs (contributions[0] - (contributions[1] + contributions[2]));
    const float diffWeight = mixDiffWeight.getNextValue();
    const float mix = sum + diffWeight * (diff - sum);
    const float cutoffOctave = smoothedTunerOctave.getNextValue() + modDeltas.tunerOctave
                             + tunerDriftOctaves * juce::jlimit (0.0f, 1.0f, smoothedTunerDrift.getNextValue() + modDeltas.tunerDrift);
    const float tunerReso = smoothedTunerReso.getNextValue() + modDeltas.tunerReso;
    const float tunerModeValue = smoothedTunerMode.getNextValue() + modDeltas.tunerMode;
    float filtered = tuner.process (mix, std::exp2 (cutoffOctave), tunerReso, tunerModeValue);

    // v4 build 4: PLL-radiovirittin (Freq = virityskohta, Reso = kaappaus, Mode = asema ->
    // heterodyni -> lukittu oskillaattori). Ristihäivytys SVF:n kanssa tilaa vaihdettaessa.
    const float pll = pllWeight.getNextValue();
    if (pll > 0.0f)
    {
        const float pllOut = static_cast<float> (pllTuner.process (mix, std::exp2 (cutoffOctave), tunerReso, tunerModeValue));
        filtered += pll * (pllOut - filtered);
    }

    // Tuner-mittari: filtterin sisään- ja ulostulon teho (tasajännite poistettu,
    // koska DC-esto poistaa sen joka tapauksessa), n. 0,3 s keskiarvo.
    tunerInMean  += meterMeanCoefficient * (mix - tunerInMean);
    tunerOutMean += meterMeanCoefficient * (filtered - tunerOutMean);
    const float inAc = mix - tunerInMean, outAc = filtered - tunerOutMean;
    tunerInPower  += tunerPowerCoefficient * (inAc * inAc - tunerInPower);
    tunerOutPower += tunerPowerCoefficient * (outAc * outAc - tunerOutPower);

    return filtered;
}

float AudioEngine::takeMeterPeak (int source) noexcept
{
    const auto i = static_cast<std::size_t> (source);
    const float peak = meterPeak[i];
    meterPeak[i] = 0.0f;
    return peak;
}
