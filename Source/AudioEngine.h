#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

#include "Drift.h"
#include "Parameters.h"
#include "SquareOscillator.h"
#include "TunerFilter.h"
#include "RadioFx.h"   // kirjasto: PLL-radiovirittin (v4 build 4)
#include "WaveShape.h"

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
    int div = 1;                  // v4: In 2 jaetaan (1, 2, 4, 8, 16)
};

// Parametrit, jotka prosessori antaa moottorille kerran lohkossa.
// (struct = luokka, jonka kentät ovat julkisia; vrt. Pythonin dataclass.)
struct EngineParams
{
    // Stereo (v2): 0..1. Vaikuttaa vain, kun moottorille on asetettu puoli (setStereoSide).
    float stereoSpread = 0.0f;
    float stereoCoupling = 0.0f;

    // Lähtömiksaus (M-44): 0 = SUM, 1 = DIFF (difference rectifier).
    int mixMode = 0;

    std::array<float, numOscillators> oscFrequencyHz {};

    // FM-ketjun syvyydet oktaaveina: [0] = 1→2, [1] = 2→3, ... [4] = 5→6.
    std::array<float, numOscillators - 1> fmDepthOctaves {};

    std::array<LogicGateParams, 2> gates {};   // [0] = A, [1] = B

    // Siirtorekisteri + DAC
    int registerClock = 0;       // oskillaattorin indeksi 0–5
    int registerData = 1;
    float registerLoop = 0.0f;   // todennäköisyys 0..1
    float registerSlew = 0.0f;   // DAC-liukuma 0..1 yhden askeleen pituudesta (I-044)
    int registerClockDiv = 1;    // siirto joka N:nnellä kellon reunalla (I-081)
    int registerDataDiv = 1;     // data jaetaan N:llä (I-081)
    int registerLength = 8;      // 2–8 bittiä (I-083)
    // v4 build 1: lähteet, Loopin tila ja analogitila.
    int registerClockSource = 0; // RegClockSource: OSC / GATE A / GATE B / MIDI / SYNC
    int registerDataSource = 0;  // 0 = OSC, 1 = GATE A, 2 = GATE B
    bool registerLoopXor = false;// false = LOCK, true = XOR (I-028)
    bool registerAnalog = false; // true = vaiheet tallentavat datan todellisen arvon (I-003)
    // Takaisinkytkentä logiikkaan (I-004): 0..1 polkua kohti.
    std::array<float, 2> feedbackLogic {};
    // v4 build 2: Driftin tyyppi, Character ja Spread (0..1).
    int driftType = 0;
    float driftCharacter = 0.5f;
    float driftSpread = 0.5f;

    // DAC → viritys (I-084): 0 = pois, 1–6 = oskillaattori, 7 = kaikki.
    int dacPitchTarget = 0;
    int dacPitchRange = 12;      // puolisävelaskelta
    int dacPitchScale = 3;       // 0 CHROM, 1 MAJOR, 2 MINOR, 3 PENTA, 4 5TH, 5 OCT

    float oscLevel = 1.0f;     // 0..1
    // Porttien tasot erikseen (solo vaatii): normaalisti kumpikin = Logic Level / 2,
    // jolloin summa vastaa aiempaa (A + B) / 2 × Logic Level.
    std::array<float, 2> gateLevels {};
    float dacLevel = 0.0f;     // 0..1

    // Takaisinkytkennät A ja B (Trace/Path).
    struct Feedback
    {
        float sourcePosition = 0.0f;  // 0..1 valittujen lähteiden yli (OSC 1–6, GATE A, GATE B, DAC)
        float destPosition = 0.0f;    // 0..1 valittujen oskillaattorien FM-tulojen yli
        float amountOctaves = 0.0f;   // syvyys oktaaveina (Chaos jo kerrottu)

        // Skannausjoukot (vaihe 6b): mitkä lähteet ja kohteet ovat mukana.
        std::array<bool, numFeedbackSources> sourceSelected { true, true, true, true, true, true, true, true, true };
        std::array<bool, numFeedbackDests> destSelected { true, true, true, true, true, true };
    };
    std::array<Feedback, 2> feedback {};

    // TAP: kuuntelukohta 0..1 valittujen kohtien OSC 1–6, ALL yli.
    float tapPosition = 5.0f / 6.0f;   // = OSC 6, kun kaikki 7 valittuina
    std::array<bool, numTapPositions> tapSelected { true, true, true, true, true, true, true };

    // Drift: määrä 0..1 ja kierroksen kesto sekunteina.
    float driftAmount = 0.0f;
    float driftCycleSeconds = 15.0f;

    // Tuner-filtteri (vaihe 10).
    float tunerCutoffHz = 20000.0f;
    float tunerResonance = 0.1f;   // 0..1
    float tunerMode = 0.0f;        // 0 = LP, 0,5 = BP, 1 = HP
    float tunerDrift = 0.0f;       // 0..1 -> Drift vaeltaa taajuutta enintään ±2 oktaavia
    int tunerType = 0;             // v4 build 4: 0 = SVF, 1 = PLL-radiovirittin

    // false = CLEAN (PolyBLEP + FM-hyppyjen pehmennys), true = RAW.
    bool rawMode = false;

    // Oskillaattorien alueet (true = LO). Määräävät taajuuden alarajan FM:n jälkeen.
    std::array<bool, numOscillators> oscLowRange {};

    // FM-tyyppi (v2, I-079): 0 = EXP, 1 = LIN, 2 = TZ (through-zero).
    int fmMode = 0;

    // Aaltomuodot (v2, I-075): 0 = SQR (alkuperäinen kantti), 1 = WAVE 1, 2 = WAVE 2.
    std::array<int, numOscillators> oscWave {};

    // WAVE 1 / WAVE 2: Shape 0..1 (sini -> kolmio -> kantti), Skew -1..1.
    struct WaveBlock { float shape = 0.5f, skew = 0.0f; };
    std::array<WaveBlock, numWaveBlocks> waves {};

    // v3: pulssinleveys 0,05..0,95 (I-117), mikserin tasot 0..1 (I-099) ja
    // virityslukko (I-091): lukittu oskillaattori ei seuraa DAC Pitch ALL -kohdetta.
    float pulseWidth = 0.5f;
    std::array<float, numOscillators> oscMixLevel { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    std::array<bool, numOscillators> tuneLocked {};
    // v4 build 3: panorointi -1 (vasen) … +1 (oikea). Toteutus: L-moottori (puoli -1) ja
    // R-moottori (puoli +1) painottavat oskillaattoria eri tavoin (balanssi: keskellä molemmat 1).
    std::array<float, numOscillators> oscPan {};
};

class AudioEngine
{
public:
    // Hidas rekisteri (I-087): alle n. 50 Hz:n askeltahdin DAC:n ääni on pelkkiä
    // napsahduksia -> DAC jätetään pois miksauksesta (ohjauskäytöt säilyvät).
    // Häivytys välillä dacSlowFadeLowHz..dacSlowFadeHighHz.
    static constexpr float dacSlowFadeLowHz = 40.0f;
    static constexpr float dacSlowFadeHighHz = 60.0f;
    static constexpr float dacSlowNoticeHz = 50.0f;   // UI:n ilmoitusraja

    void prepare (double sampleRate, float frequencySmoothingSeconds,
                  float depthSmoothingSeconds, float levelSmoothingSeconds);

    // Nollaa vaiheet ja hyppää suoraan annettuihin arvoihin (ei liukumaa).
    void reset (const EngineParams& params) noexcept;

    // Oskillaattorien reset (v2 askel 3): kaikkien vaihe alkuun -> kaaos lähtee
    // samasta kohdasta, iskut toistettavia. Muut tilat (FM, rekisteri) jatkavat.
    // Stereo (v2): side -1 = L, +1 = R, 0 = mono. R saa kytkentälähteeksi L-moottorin:
    // Coupling sekoittaa L:n modulaattorisignaalit R:n FM-ketjuun ja takaisinkytkentöihin.
    void setStereoSide (int side, const AudioEngine* source) noexcept
    {
        stereoSide = side;
        couplingSource = source;
    }

    // Skannauskohtien todelliset paikat 0..1 (I-089, UI:n LIVE-näyttö):
    // 0 = Tap, 1 = FB A Source, 2 = FB A Dest, 3 = FB B Source, 4 = FB B Dest.
    // Modulaatio ja Drift mukana.
    float getLiveScanPosition (int index) const noexcept { return liveScanPositions[static_cast<std::size_t> (index)]; }

    void resetOscillatorPhases() noexcept
    {
        for (auto& oscillator : oscillators)
            oscillator.reset();
    }

    // Uudet tavoitearvot; pehmentimet liukuvat niihin.
    void setTargets (const EngineParams& params) noexcept;

    // Modulaation kanssa (v2): base = nuppien perusarvot (pehmennetään kuten
    // ennen), modulated = modulaatio mukana. Erotus lisätään vasta pehmennyksen
    // jälkeen, jotta nopea modulaatio (envelopet, LFO:t) ei laimene parametrien
    // 50 ms:n pehmennyksessä. Pehmentämättömät asetukset tulevat modulatedista.
    void setTargets (const EngineParams& base, const EngineParams& modulated) noexcept;

    // Laskee yhden näytteen ja edistää kaikkia oskillaattoreita.
    // Taso enintään n. ±1 (osc + logiikka voivat yhdessä olla n. ±2).
    float renderSample() noexcept;

    // Tila käyttöliittymän LEDejä varten (luetaan äänisäikeessä lohkon lopussa).
    float getDriftX() const noexcept { return drift.getX(); }
    float getDriftY() const noexcept { return drift.getY(); }
    std::uint8_t getRegisterBits() const noexcept { return registerBits; }

    // v4: rekisterin vaihe (0 = uusin … 7 = vanhin) -1..+1. Digitaalisessa tilassa ±1,
    // analogisessa vaiheen tallentama todellinen arvo.
    float getRegisterStage (int stage) const noexcept { return registerStages[static_cast<std::size_t> (juce::jlimit (0, 7, stage))]; }

    // v4: ulkoinen kellopulssi rekisterille (MIDI- ja SYNC-lähteet). Kuluu seuraavalla
    // näytteellä; vaikuttaa vain, kun kellolähde on MIDI tai SYNC.
    void tickRegisterClock() noexcept { externalClockPending = true; }

    // Rekisterin kellon nousevien reunojen kokonaismäärä (kellomittari, I-039).
    std::uint32_t getRegisterClockEdges() const noexcept { return registerClockEdges; }

    // Porttien A/B lähdön nousevien reunojen kokonaismäärä (porttimittari).
    std::uint32_t getGateEdges (int g) const noexcept { return gateEdges[static_cast<std::size_t> (g)]; }

    // Tuner-filtterin vaikutus tasoon (dB, < 0 = leikkaa). Jos sisään ei tule
    // juuri mitään, palauttaa 0 (ei voi sanoa mitään).
    float getTunerGainDb() const noexcept
    {
        if (tunerInPower < 1.0e-8f)
            return 0.0f;
        return 10.0f * std::log10 (std::max (tunerOutPower, 1.0e-12f) / tunerInPower);
    }

    // VU-mittarin huippu (0 = Osc, 1 = Logic, 2 = DAC) edellisen luvun jälkeen; nollaa.
    float takeMeterPeak (int source) noexcept;

    // Oskillaattorin todellinen taajuus (FM:n jälkeen) ja lähtö viimeisimmältä näytteeltä.
    float getOscillatorFrequency (int i) const noexcept { return currentFrequencies[static_cast<std::size_t> (i)]; }
    float getOscillatorOutput (int i) const noexcept    { return previousOutputs[static_cast<std::size_t> (i)]; }

    // Skoopin lähteet: porttien raaka lähtö (±1) ja DAC (Slew mukana).
    float getGateOutput (int g) const noexcept { return previousGateOutputs[static_cast<std::size_t> (g)]; }
    float getDacOutput() const noexcept        { return dacOutput; }

private:
    // v4: oskillaattorin taso tämän moottorin puolella (balanssi-pan; keskellä täsmälleen 1).
    float panGain (float pan) const noexcept
    {
        if (stereoSide < 0) return pan > 0.0f ? 1.0f - pan : 1.0f;
        if (stereoSide > 0) return pan < 0.0f ? 1.0f + pan : 1.0f;
        return 1.0f;
    }

private:
    // Porrastetut ja harvoin muuttuvat asetukset (portit, rekisteri, slew).
    void applyDiscreteParams (const EngineParams& params) noexcept;

    // Logiikkaportti kahdelle bitille (true = 1).
    static bool evaluateGate (GateType type, bool a, bool b) noexcept;

    // Skannauksen painot: paikka 0..1 valittujen kohtien yli -> jokaiselle
    // kohdalle paino 0..1 (enintään kaksi vierekkäistä valittua saa painoa,
    // ristihäivytys niiden välillä). Ei valittuja -> kaikki painot 0.
    template <std::size_t N>
    static std::array<float, N> scanWeights (float position, const std::array<bool, N>& selected) noexcept;

    // Laskee skannausnuppien (takaisinkytkennät, TAP) tavoitepainot nupin
    // paikasta + Driftin siirtymästä ja asettaa ne pehmentimille.
    void updateScanTargets (bool jumpImmediately) noexcept;

    // Driftin askel: päivittää viritysten siirtymät ja skannausten painot.
    void updateDrift() noexcept;

    // Suurin FM-siirtymä oktaaveina (ketju + takaisinkytkennät yhteensä).
    // Rajaa taajuudet järkeviksi, vaikka takaisinkytkentä villiintyisi.
    static constexpr float maxFmOctaves = 8.0f;

    // Takaisinkytkentöjen pehmentimet: jokaisen lähteen ja kohteen paino
    // erikseen. Näin sekä nupin liike että skannausjoukon muutos liukuvat
    // pehmeästi (suunnitelma: "valintoja vaihdettaessa ei hyppyä").
    using LinearSmoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    struct FeedbackSmoothers
    {
        std::array<LinearSmoother, numFeedbackSources> sourceWeights;
        std::array<LinearSmoother, numFeedbackDests> destWeights;
        LinearSmoother amount;
    };
    std::array<FeedbackSmoothers, 2> smoothedFeedback;

    // Edellisen näytteen lähdöt: takaisinkytkentä lukee nämä (yhden näytteen
    // viive on väistämätön, koska oskillaattorit tarvitsevat FM:n ennen kuin
    // tämän näytteen lähdöt on laskettu).
    std::array<float, numOscillators> previousOutputs {};
    std::array<float, numOscillators> currentFrequencies {};   // UI:lle (aktiivisuus-LEDit, kellomittari)
    std::array<float, 2> previousGateOutputs {};
    std::array<std::uint32_t, 2> gateEdges {};   // kasvaa porttilähdön noustessa

    double sampleRate = 44100.0;

    std::array<SquareOscillator, numOscillators> oscillators;

    // Multiplicative = tasaiset musiikilliset askeleet, luonteva sävelkorkeudelle.
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>,
               numOscillators> smoothedFrequencies;

    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>,
               numOscillators - 1> smoothedDepths;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOscLevel;
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, 2> smoothedGateLevels;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDacLevel;

    // Tuner: taajuus pehmennetään oktaaveina (log2), jolloin liuku kuulostaa tasaiselta.
    TunerFilter tuner;
    // v4 build 4: PLL-tila. Paino liukuu 0 <-> 1 (n. 30 ms), jotta tilan vaihto ei naksahda;
    // painolla 0 PLL:ää ei lasketa lainkaan (SVF bittitarkasti ennallaan).
    kfx::PllTuner pllTuner;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> pllWeight;

    // Modulaation erotukset (v2), lisätään pehmennettyjen arvojen päälle.
    struct ModulationDeltas
    {
        std::array<double, numOscillators> frequencyRatio;   // kerroin (1 = ei muutosta)
        std::array<float, numOscillators - 1> depthOctaves {};
        std::array<float, 2> feedbackAmount {};
        float oscLevel = 0.0f, dacLevel = 0.0f, driftAmount = 0.0f;
        std::array<float, 2> gateLevels {};
        float tunerOctave = 0.0f, tunerReso = 0.0f, tunerMode = 0.0f, tunerDrift = 0.0f;
        std::array<float, numWaveBlocks> waveShape {}, waveSkew {};
        float pulseWidth = 0.0f;

        ModulationDeltas() { frequencyRatio.fill (1.0); }
    };
    ModulationDeltas modDeltas;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedTunerOctave, smoothedTunerReso,
                                                                  smoothedTunerMode, smoothedTunerDrift;
    float tunerDriftOctaves = 0.0f;   // Driftin siirtymä, päivitetään 32 näytteen välein
    static constexpr float tunerDriftMaxOctaves = 2.0f;

    // Porttien valinnat (porrastettuja: ei pehmennystä, vaihtuvat heti).
    std::array<LogicGateParams, 2> gates {};

    // --- Siirtorekisteri + DAC ---------------------------------------------
    // uint8_t = 8-bittinen etumerkitön kokonaisluku (0–255): täsmälleen
    // rekisterin 8 bittiä. Bitti 7 (0x80) on "viimeinen", joka putoaa pois.
    // Alkukuvio (22.11.2026): ei nollia, jotta Loop 100 % -preset soi heti
    // latauksen jälkeen (nollista lukittu silmukka pysyisi hiljaa ikuisesti).
    // Alimmat bitit 10010 -> jokainen Length 2–8 sisältää sekä 1:n että 0:n.
    static constexpr std::uint8_t registerStartPattern = 0xB2;
    std::uint8_t registerBits = registerStartPattern;
    bool previousClockHigh = false;   // nousevan reunan tunnistus
    std::uint32_t registerClockEdges = 0;   // kasvaa joka siirrossa (kellomittari, I-039)
    int registerClock = 0;
    int registerData = 1;
    float registerLoop = 0.0f;

    // v4 build 1.
    int registerClockSource = 0, registerDataSource = 0;
    bool registerLoopXor = false, registerAnalog = false;
    bool externalClockPending = false;
    // Vaiheiden arvot -1..+1 (analogitila; digitaalisessa ±1 bittien mukaan).
    std::array<float, 8> registerStages {};
    // Porttien In 2 -jakajat: nousevien reunojen laskuri ja jaettu signaali.
    std::array<int, 2> gateDivCounters {};
    std::array<bool, 2> gateDivPreviousHigh {};
    std::array<bool, 2> gateDividedHigh {};
    // Takaisinkytkentä logiikkaan: polkujen määrät ja lähdesignaalit tältä näytteeltä.
    std::array<float, 2> feedbackLogic {};
    std::array<float, 2> feedbackRawSignal {};
    // Edellisen kellolähteen tila (porttien reunat).
    bool previousSourceClockHigh = false;

    // Jakajat (I-081) ja pituus (I-083).
    int registerClockDiv = 1, registerDataDiv = 1, registerLength = 8;
    int clockDivCounter = 0;          // kellon reunat edellisestä siirrosta
    int dataDivCounter = 0;           // datan nousevat reunat (jaettu data)
    bool previousDataHigh = false;
    bool dividedDataHigh = false;     // jaettu datasignaali

    // DAC → viritys (I-084): asteikon sävelet 0..Range (puolisävelinä) ja
    // nykyinen siirtymä oktaaveina (rekisterin edellisestä tilasta).
    int dacPitchTarget = 0;
    std::array<int, 40> dacPitchNotes {};
    int dacPitchNoteCount = 1;
    float dacPitchOctaves = 0.0f;

    float dacOutput = 0.0f;           // liukuva DAC-lähtö -1..+1
    float slewCoefficient = 0.0f;     // 0 = ei liukumaa
    float registerSlew = 0.0f;        // 0..1 askeleen pituudesta

    // Laskee slew-kertoimen kellon todellisesta taajuudesta (I-044).
    void updateSlewCoefficient() noexcept;

    // Loopin satunnaisuus kiinteällä siemenellä: sama asetus tuottaa saman
    // kuvion joka käynnistyksen/resetin jälkeen (toistettavuus).
    // juce::Random ei varaa muistia: turvallinen äänisäikeessä.
    static constexpr juce::int64 randomSeed = 20261120;
    juce::Random random { randomSeed };

    // --- TAP: kuuntelukohta ketjussa ------------------------------------------
    // Jokaisen kohdan (OSC 1–6, ALL) paino pehmennetään erikseen, kuten
    // takaisinkytkennöissä -> nupin liike ja valintojen muutos liukuvat.
    std::array<LinearSmoother, numTapPositions> tapWeights;
    LinearSmoother mixDiffWeight;   // 0 = SUM, 1 = DIFF; liukuu 10 ms (ei naksahdusta)

    // ALL-summan skaalaus: kuusi kanttia yhteen olisi enimmillään ±6.
    // 1/sqrt(6) pitää keskimääräisen voimakkuuden lähellä yhden oskillaattorin
    // tasoa (huiput voivat olla suurempia; turvaketjun limitteri on varalla).
    float allSumScale = 0.40824829f;   // 1 / sqrt(kuultavien määrä), alussa 1/sqrt(6)

    // VU-mittarit (I-038): Osc, Logic, DAC – huippu vaihtelevasta osasta.
    std::array<float, 3> meterPeak {};
    std::array<float, 3> meterMean {};
    float meterMeanCoefficient = 0.001f;

    // Kuultavat oskillaattorit Tapia ja ALL-summaa varten: perustaajuus
    // vähintään minAudibleHz. Hitaammat kuuluisivat vain naksuina (I-030).
    std::array<bool, numOscillators> oscAudible { true, true, true, true, true, true };
    static constexpr float minAudibleHz = 20.0f;

    // Skannausnuppien viimeisimmät asetukset (prosessorilta); Drift lisää
    // niihin oman siirtymänsä aina askeleen välein.
    std::array<EngineParams::Feedback, 2> scanFeedback {};
    float scanTapPosition = 5.0f / 6.0f;
    std::array<float, 5> liveScanPositions {};   // ks. getLiveScanPosition

    // Stereo (v2).
    int stereoSide = 0;
    const AudioEngine* couplingSource = nullptr;
    float stereoSpread = 0.0f, stereoCoupling = 0.0f;
    float driftXStereo = 0.0f, driftYStereo = 0.0f;              // Drift R-kanavan vaihe-erolla
    std::array<float, numOscillators> stereoDetuneOctaves {};    // Spreadin virityserö
    static constexpr float stereoMaxDetuneOctaves = 6.0f / 1200.0f;   // ±6 senttiä / kanava
    std::array<bool, numTapPositions> scanTapSelected { true, true, true, true, true, true, true };

    // --- Drift ---------------------------------------------------------------
    DriftGenerator drift;
    int driftCountdown = 0;                          // näytteitä seuraavaan askeleeseen
    LinearSmoother smoothedDriftAmount;
    float currentDriftAmount = 0.0f;
    std::array<float, numOscillators> driftOctaves {};   // viritysten siirtymä oktaaveina

    // --- Aaltomuodot (v2, I-075) ------------------------------------------------
    // WAVE 1/2 -lohkojen Shape ja Skew pehmennetään kuten muutkin nupit.
    std::array<LinearSmoother, numWaveBlocks> smoothedWaveShape, smoothedWaveSkew;

    // v3: pulssinleveys (I-117) ja mikserin tasot (I-099), pehmennetyt.
    LinearSmoother smoothedPulseWidth;
    std::array<LinearSmoother, numOscillators> smoothedMixLevels;
    std::array<bool, numOscillators> tuneLocked {};

    // Oskillaattorin aaltomuodon valinta liukuu (n. 10 ms ristihäivytys
    // SQR / W1 / W2 välillä), jotta vaihto ei napsahda.
    // [oskillaattori][0 = SQR, 1 = W1, 2 = W2]
    std::array<std::array<LinearSmoother, 1 + numWaveBlocks>, numOscillators> waveSelectWeights;
    static constexpr double waveSelectSeconds = 0.01;

    // Logiikka ja rekisteri näkevät edelleen alkuperäisen kantin etumerkin
    // (kehittäjän päätös 22.11.2026: aluksi kantti, vaihtoehto myöhemmin).
    std::array<float, numOscillators> squareOutputs {};

    // Asettaa aaltomuotovalintojen tavoitepainot (true = hyppää heti).
    void setWaveSelection (const std::array<int, numOscillators>& oscWave, bool jumpImmediately) noexcept;

    // --- CLEAN / RAW ------------------------------------------------------------
    // CLEAN: jokaisen oskillaattorin FM-siirtymä (ketju + takaisinkytkentä)
    // liukuu hyvin lyhyesti (yksinapainen alipäästö, n. 0,2 ms) -> taajuus ei
    // hyppää hetkessä, mikä vaimentaa harvaa rätinää. RAW: hypyt raakoina.
    bool rawMode = false;
    int fmMode = 0;   // 0 = EXP, 1 = LIN, 2 = TZ
    std::array<float, numOscillators> smoothedFmOctaves {};   // FM-määrä (EXP: oktaavit, LIN/TZ: indeksi)
    float fmSmoothingCoefficient = 1.0f;
    static constexpr double fmSmoothingSeconds = 0.0002;

    // CLEAN: porttien lähtöjen reunat ja DAC:n portaat pehmennetään miksaukseen,
    // jotta hitaasti vaihtuva portti / DAC ei napsahda (I-067, I-073).
    // Mukautuva lineaarinen liukuma: 10 % edellisten muutosten välisestä ajasta,
    // enintään 1,5 ms. Hidas portti -> 1,5 ms (napsahdus pehmenee), nopea
    // audiotaajuinen portti -> lähes terävä (ei vaimene). Kiinteä 1,5 ms:n
    // pehmennys toimi n. 100 Hz:n alipäästönä ja hiljensi nopeat portit
    // (ufo_rock_crushing_plant, 21.11.2026). Logiikka ja takaisinkytkentä
    // käyttävät raakoja arvoja. RAW: ei pehmennystä.
    struct AdaptiveEdge
    {
        float out = 0.0f, target = 0.0f, increment = 0.0f;
        int remaining = 0;
        int sinceChange = 1 << 20;   // näytteitä edellisestä muutoksesta

        float process (float input, bool raw, float maxRampSamples) noexcept
        {
            if (sinceChange < (1 << 20))
                ++sinceChange;

            if (input != target)
            {
                target = input;
                const float ramp = juce::jlimit (1.0f, maxRampSamples, 0.1f * static_cast<float> (sinceChange));
                sinceChange = 0;
                remaining = static_cast<int> (ramp);
                increment = (target - out) / ramp;
            }

            if (raw || remaining <= 0)
            {
                out = target;
                remaining = 0;
            }
            else
            {
                out += increment;
                if (--remaining == 0)
                    out = target;
            }
            return out;
        }

        void reset() noexcept { *this = {}; }
    };
    std::array<AdaptiveEdge, 2> gateEdgeSmoothers;
    AdaptiveEdge dacEdgeSmoother;
    float dacMixOutput = 0.0f;        // pehmennetty porras + Slew (miksaukseen)
    float dacSlowGain = 1.0f;         // hitaan rekisterin häivytys miksauksesta (I-087)
    float dacSlowCoefficient = 0.0f;  // n. 100 ms liukuma
    float edgeMaxRampSamples = 1.0f;
    static constexpr double edgeMaxRampSeconds = 0.0015;

    // Tuner-mittari (ks. getTunerGainDb).
    float tunerInMean = 0.0f, tunerOutMean = 0.0f;
    float tunerInPower = 0.0f, tunerOutPower = 0.0f;
    float tunerPowerCoefficient = 1.0f;

    // --- Taajuuden alaraja FM:n, takaisinkytkennän ja Driftin jälkeen ----------
    // HI-alue on audioaluetta: ilman rajaa syvä FM painaisi oskillaattorin
    // infraäänelle, jolloin sen reunat kuuluvat yksittäisinä naksuina
    // ("rätinä"). LO-alueella raja vain estää täydellisen jäätymisen.
    std::array<bool, numOscillators> oscLowRange {};
    static constexpr double hiRangeMinHz = 50.0;   // 20.11.2026: 20 -> 50 Hz (M-19)
    static constexpr double loRangeMinHz = 0.05;

    // Amount 100 %:n vaikutus (alustavat arvot, viritetään myöhemmin korvalla):
    static constexpr float driftMaxPitchOctaves = 0.5f;   // ±6 puolisävelaskelta
    static constexpr float driftMaxScan = 0.25f;          // ±25 % skannausnupin liikkeestä
};
