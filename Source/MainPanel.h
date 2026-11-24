#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "UiComponents.h"

class AvaruusradioProcessor;

// -----------------------------------------------------------------------------
// MAIN-välilehti: paneelit signaalivirran mukaan (v3-mockupin asettelu,
// ilman vielä toteuttamattomia v2/v3-osioita).
//
//   Ylärivi:     DRIFT · CONTROL · OSCILLATORS · MIDI · OUTPUT
//   Logiikka:    GATE A · GATE B · REGISTER
//   Alarivi:     FEEDBACK A · FEEDBACK B
// -----------------------------------------------------------------------------
class MainPanel final : public juce::Component,
                        private juce::Timer
{
public:
    explicit MainPanel (AvaruusradioProcessor& processor);

    void resized() override;

    // Help-tila (v2): selitysruudut paneelien päälle. Klikkaus sulkee ja kutsuu onHelpClosed.
    void setHelpVisible (bool shouldBeVisible);
    std::function<void()> onHelpClosed;

private:
    // Help-kerros: päällimmäinen läpinäkyvä komponentti, joka piirtää jokaisen
    // paneelin päälle ruudun (paneelin nimi + PanelHelp-teksti).
    class HelpOverlay final : public juce::Component
    {
    public:
        explicit HelpOverlay (MainPanel& owner) : panel (owner) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
    private:
        MainPanel& panel;
    };
    HelpOverlay helpOverlay { *this };
    std::vector<std::pair<Panel*, const char*>> helpTexts();
    void timerCallback() override;

    // Korostus osoittamalla (I-037): hiiri oskillaattorinupin päällä ->
    // kohteet, joihin sen signaali menee, saavat kehyksen.
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void paintOverChildren (juce::Graphics&) override;

    // Roolimerkit ja korostuksen kohteet parametreista (I-037).
    void updateRoles();

    // Apufunktiot: luovat palikan, lisäävät sen paneeliin ja listoihin.
    Knob& addKnob (Panel& panel, Param param, const juce::String& name, int diameter);
    ChoiceSwitch& addSwitch (Panel& panel, Param param, const juce::StringArray& names);

    // Asettelee nupit vierekkäin annetulle alueelle tasaisin välein.
    static void layoutRow (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs);

    // Paneelien sisällön asettelu.
    void layoutDrift();
    void layoutControl();
    void layoutOscillators();
    void layoutMidi();
    void layoutOutput();
    void layoutGate (Panel& panel, std::array<Knob*, 3>& gateKnobs);
    void layoutRegister();
    void layoutFeedback (int index);

    // "Kuuluuko tämä?" -analyysi (I-023): himmentää paneelit ja nupit, joilla
    // ei ole reittiä kuuluvaan ääneen. tapWeights = Tapin painot (OSC 1–6, ALL).
    void updateAudibility (const std::vector<float>& tapWeights, const std::vector<bool>& oscAudible);

    // Päivittää skannausjoukon LEDien kirkkauden nupin paikan mukaan.
    // livePosition >= 0: LEDit näyttävät tämän (todellisen) paikan asetuksen sijaan (I-089).
    std::vector<float> updateScanLeds (float livePosition, Param positionParam, std::span<const Param> selectParams,
                         std::span<LedToggle* const> leds);

    AvaruusradioProcessor& processorRef;
    APVTS& state;

    Panel drift      { "DRIFT" };
    Panel control    { "CONTROL" };
    Panel oscillators { "OSCILLATORS", "FM chain 1 > 6" };
    juce::TextButton resetAllButton { "RESET" };
    // Kokeilu (I-109): oskillaattoriosion satunnaistus, vain Debug-käännöksessä.
    juce::TextButton randomOscButton { "RND" };
    juce::Random oscRandom;
    void randomiseOscillators();

    // I-089: skannaus-LEDien LIVE / SET (Output Tap, Feedback A/B). I-088: Feedbackin S/M.
    juce::TextButton outputLiveButton;
    Knob* stereoSpread = nullptr;     // v2 stereo
    Knob* stereoCoupling = nullptr;
    ChoiceCycleButton* monoButton = nullptr;   // STEREO / MONO
    ChoiceCycleButton* mixModeButton = nullptr;   // SUM / DIFF (difference rectifier)

    // Output-paneelin välilehdet (22.11.2026): TAP (Tap, LEDit, LIVE, SUM/DIFF) ja
    // STEREO (Spread, Couple, MONO). Tasonupit näkyvät aina. Ei tallennu.
    std::array<juce::TextButton, 2> outputTabs;
    bool outputStereoTab = false;
    void showOutputTab (bool stereo);
    std::array<juce::TextButton, 2> feedbackLiveButtons, feedbackSoloButtons, feedbackMuteButtons;
    void setupLiveButton (juce::TextButton& button, Panel& panel);
    void layoutFeedbackTitleButtons();   // v2 askel 3: kaikkien oskillaattorien vaihe alkuun
    Panel midi       { "MIDI" };
    Panel output     { "OUTPUT" };
    Panel gateA      { "GATE A" };
    Panel gateB      { "GATE B" };
    Panel shiftRegister { "REGISTER  8 BIT" };
    Panel tunerPanel { "TUNER" };
    Panel feedbackA  { "FEEDBACK A" };
    Panel feedbackB  { "FEEDBACK B" };

    // --- Modulaatiopaikat MOD 1 / MOD 2 (v2, M-36) ---------------------------------
    Panel mod1Panel  { "MOD 1" };
    Panel mod2Panel  { "MOD 2" };

    // --- Aaltomuodot WAVE 1 / WAVE 2 (v2, I-075) ---------------------------------
    // 22.11.2026: WAVE 1 ja WAVE 2 yhdeksi WAVES-paneeliksi (1/2-valitsin), jotta
    // alariville mahtuvat envelopet (ikkunaa ei kasvateta).
    Panel wavesPanel { "WAVES" };
    std::array<juce::TextButton, numWaveBlocks> waveSelectButtons;
    std::size_t shownWave = 0;
    void showWave (std::size_t w);
    struct WaveUi
    {
        Panel* panel = nullptr;
        Knob* shape = nullptr;
        Knob* skew = nullptr;
        WaveDisplay display;
        juce::TextButton liveButton { "LIVE" };   // LIVE = modulaatio mukana, SET = asetettu muoto
    };
    std::array<WaveUi, numWaveBlocks> waveUi;
    void layoutWaveBlock (std::size_t w);
    // Näytöt ajan tasalle (asetettu muoto + modulaatio); offsets = modulaatiolisäykset 0–1-asteikolla.
    void updateWaveDisplays (const std::array<float, static_cast<std::size_t> (Param::count)>& offsets);
    struct ModUi
    {
        Panel* panel = nullptr;
        juce::Label fromLabel, toLabel;
        juce::ComboBox from, to;   // vain käytössä olevat vaihtoehdot (ei varattuja "-")
        std::unique_ptr<StepButtons> fromStep, toStep;   // < > -selaus (I-094)
        Knob* amount = nullptr;
        Knob* smooth = nullptr;
        Led led;                   // lähteen hetkellinen arvo
    };
    std::array<ModUi, numModSlots> modUi;

    // --- Envelopet ENV 1 DECAY / ENV 2 AHD (v2 askel 2) ---------------------------
    Panel env1Panel { "ENV 1 DECAY" };
    Panel env2Panel { "ENV 2 AHD" };

    // FLEX-paikka (M-40, M-42): varattu v2:een, sisältö päätetään myöhemmin (nuotti E0).
    // 23.11.2026: näkyvä nimi FLEX -> AUTOMATA (väliaikainen ratkaisu v2:een, M-46).
    Panel flexPanel { "AUTOMATA" };
    CellRow flexCells;
    std::array<Knob*, 4> flexKnobs {};                 // Rule, Clock, Div, Trig
    juce::TextButton flexStepButton { "STEP" }, flexSeedButton { "SEED" };
    Led flexLed;                                        // välähtää triggerissä
    std::uint32_t lastFlexTriggers = 0;
    int flexFlashFrames = 0;
    void layoutFlex();
    void updateFlex();
    struct EnvUi
    {
        Panel* panel = nullptr;
        juce::Label toLabel;
        juce::ComboBox to;                         // kohde (sama lista kuin MOD To)
        std::unique_ptr<StepButtons> toStep;       // < > -selaus (I-094)
        std::vector<Knob*> knobs;                  // aikanupit (+ Random) ja Amount
        juce::TextButton trig { "TRIG" };          // käsilaukaisu (I-076)
        Led led;                                   // envelopen taso
    };
    std::array<EnvUi, numEnvelopes> envUi;
    void setupEnvelope (std::size_t e);
    void layoutEnvelope (std::size_t e);
    static constexpr int envMenuWidth = 86;   // envelopen TO-valikon leveys
    static constexpr int stepButtonsWidth = 30;   // < > -napit valikon nimirivillä (I-094)
    void setupModSlot (std::size_t k);
    void layoutModSlot (std::size_t k);
    void syncModSlots();   // parametrit -> valikot (DAW, presetit) ja LEDit

    // Parametri -> sen nuppi pääsivulla (modulaatiorenkaita varten; nullptr = ei nuppia).
    std::array<Knob*, static_cast<std::size_t> (Param::count)> knobForParam {};
    std::array<bool, static_cast<std::size_t> (Param::count)> modulatedLastFrame {};

    // Kaikki palikat omistetaan täällä (OwnedArray tuhoaa ne lopuksi).
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ChoiceSwitch> switches;
    juce::OwnedArray<LedToggle> ledToggles;
    juce::OwnedArray<ChoiceCycleButton> cycleButtons;

    // --- Ylärivin palikat (osoittimet yllä olevien listojen sisältöön) -----
    Knob* driftAmount = nullptr;
    Knob* driftCycle = nullptr;
    XyScope driftScope;   // Driftin kiertorata (I-031)

    Knob* tune = nullptr;
    Knob* chaos = nullptr;
    ChoiceSwitch* cleanRaw = nullptr;
    ChoiceSwitch* fmModeSwitch = nullptr;   // EXP / LIN / TZ (I-079)

    std::array<Knob*, numOscillators> oscKnobs {};
    std::array<Led, numOscillators> oscLeds;   // aktiivisuus-LEDit (I-036)
    std::array<juce::Label, numOscillators> oscRoleLabels;   // roolimerkit (I-037)
    int hoveredOsc = -1;                                        // -1 = ei korostusta

    // Skannausnupin säädön aikainen hehku: kun Tap tai Feedback Source/Dest
    // muuttuu, kuunneltava/kohteena oleva osa hehkuu painonsa mukaan ja hehku
    // häipyy säädön jälkeen. Järjestys: Tap, FB A Src, FB A Dst, FB B Src, FB B Dst.
    std::array<float, 5> scanLastValues { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };

    // Kohteen korostus valintanuppia käännettäessä (I-093): nämä parametrit ja
    // viimeksi nähdyt arvot. activeScanGlow >= choiceGlowBase = choiceGlowParams[i].
    static constexpr int choiceGlowBase = 100;
    static constexpr std::array<Param, 12> choiceGlowParams {
        Param::dacPitchTarget, Param::regClock, Param::regData, Param::flexClock,
        Param::gateAIn1, Param::gateAIn2, Param::gateBIn1, Param::gateBIn2,
        Param::mod1To, Param::mod2To, Param::env1Target, Param::env2Target };
    std::array<float, 12> choiceLastValues { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
                                             -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };
    int activeScanGlow = -1;
    // I-074: hiiri skannausnupin päällä (0 = Tap, 1 = FB A Src, 2 = FB A Dst,
    // 3 = FB B Src, 4 = FB B Dst, -1 = ei) -> hehku jo ennen kääntämistä.
    int hoveredScanKnob = -1;
    Knob* scanKnobAt (int index) const;
    double scanGlowChangedMs = -1.0e9;
    std::vector<std::pair<juce::Component*, float>> scanGlowTargets;

    // Reitityksen korostus (v2 viimeistely): hiiri modulaattoripaneelin päällä
    // (0 = MOD 1, 1 = MOD 2, 2 = ENV 1, 3 = ENV 2, 4 = AUTOMATA) -> sen lähde ja
    // kohde hehkuvat vihreinä; hiiri moduloidun nupin päällä -> sitä moduloivat
    // paneelit hehkuvat. activeScanGlow = routeGlowBase + paneeli / routeKnobGlow.
    static constexpr int routeGlowBase = 200;
    static constexpr int routeKnobGlow = 300;
    int hoveredRoutePanel = -1;
    Param hoveredKnobParam = Param::count;
    Panel* routePanelAt (int index);
    void addRouteGlowTargets (const std::function<void (juce::Component*)>& add);
    bool isKnobModulated (Param param) const;   // jokin MOD/ENV moduloi tätä (Amount ≠ 0)

    // Suorituskyky (22.11.2026): piirretään uudelleen vain kehysten/hehkujen alue,
    // ei koko pääpaneelia 30 kertaa sekunnissa (UI:n ruudunpäivitys putosi).
    juce::Rectangle<int> overlayArea (const juce::Component* target, int margin) const;
    void repaintOverlay (const std::vector<juce::Component*>& components, int margin);
    void updateWaveUsage();   // WAVES himmeäksi, jos mikään oskillaattori ei soita W1/W2
    float scanGlowFade = 0.0f;
    void updateScanGlow (const std::vector<float>& tapWeights, const std::vector<bool>& tapSelected,
                         const std::array<std::vector<float>, 4>& feedbackWeights);
    std::array<std::vector<juce::Component*>, numOscillators> roleTargets;

    // FM-ketjun viivat LED-rivillä (I-035): paksuus = syvyys × Chaos (oktaavia),
    // kirkkaus sykkii hitaan modulaattorin tahdissa.
    std::array<float, numOscillators - 1> chainOctaves {};
    std::array<float, numOscillators - 1> chainPulse {};
    void paintChain (juce::Graphics&);
    std::array<ChoiceSwitch*, numOscillators> rangeSwitches {};
    std::array<ChoiceCycleButton*, numOscillators> waveButtons {};   // SQR / W1 / W2
    std::array<Knob*, numOscillators - 1> depthKnobs {};

    ChoiceSwitch* gateMode = nullptr;
    Knob* attack = nullptr;
    Knob* release = nullptr;
    Led noteLed;
    juce::Label noteLabel;

    Knob* tap = nullptr;
    std::array<LedToggle*, numTapPositions> tapLeds {};
    Knob* oscLevel = nullptr;
    Knob* logicLevel = nullptr;
    Knob* dacLevel = nullptr;
    Knob* volume = nullptr;
    Knob* tunerFreq = nullptr;
    Knob* tunerReso = nullptr;
    Knob* tunerMode = nullptr;
    Knob* tunerDrift = nullptr;
    std::array<LevelMeter, 3> sourceMeters;   // Osc, Logic, DAC (I-038)

    // Solo-painikkeet (järjestys = AvaruusradioProcessor::SoloSource: Tap, Gate A, Gate B, DAC).
    std::array<juce::TextButton, 4> soloButtons;
    std::array<juce::TextButton, 4> muteButtons;   // [0] (Tap) ei käytössä
    void layoutSoloButton (int index, Panel& panel, int rightInset);

    // --- Logiikkarivi ------------------------------------------------------
    std::array<Knob*, 3> gateAKnobs {};   // In 1, In 2, Type
    std::array<Knob*, 3> gateBKnobs {};
    std::array<Knob*, 4> registerKnobs {}; // Clock, Data, Loop, Slew
    Knob* clockDivKnob = nullptr;           // I-081
    Knob* dataDivKnob = nullptr;
    Knob* lengthKnob = nullptr;             // I-083
    std::array<Knob*, 3> dacPitchKnobs {};  // Pitch, Range, Scale (I-084)
    std::array<Led, 8> registerBitLeds;

    // Kellomittari (I-039): todellinen kellotaajuus, keskiarvo n. 2 s.
    juce::Label clockRateLabel;
    struct ClockSample { juce::uint32 ms; std::uint32_t edges; };
    std::array<ClockSample, 64> clockHistory {};
    int clockHistoryIndex = 0;
    int clockHistoryCount = 0;
    void updateClockMeter();

    // Porttimittarit: lähdön todellinen vaihtotaajuus n. 2 s:n ikkunassa.
    // Jos lähtö ei vaihdu lainkaan, se on tasajännitettä, jonka DC-esto poistaa
    // -> portti ei kuulu suoraan (vain takaisinkytkennän kautta voi vaikuttaa).
    struct EdgeRate
    {
        std::array<ClockSample, 64> history {};
        int index = 0, count = 0;
        // Palauttaa taajuuden (Hz) tai < 0, jos dataa ei vielä ole tarpeeksi.
        double update (juce::uint32 now, std::uint32_t edges);
    };
    std::array<EdgeRate, 2> gateRates;
    std::array<juce::Label, 2> gateRateLabels;
    std::array<bool, 2> gateChanging { true, true };

    // Tuner-mittari: näkyy, kun filtteri leikkaa suurimman osan äänestä.
    juce::Label tunerCutLabel;

    // --- Takaisinkytkennät A ja B --------------------------------------------
    struct FeedbackUi
    {
        Panel* panel = nullptr;
        std::array<LedToggle*, numFeedbackSources> sourceLeds {};
        std::array<LedToggle*, numFeedbackDests> destLeds {};
        juce::Label sourceLabel, destLabel;
        Knob* source = nullptr;
        Knob* dest = nullptr;
        Knob* amount = nullptr;
    };
    std::array<FeedbackUi, 2> feedbackUi;

    // Rekisterin "jumissa"-tunnistus: milloin bitit viimeksi muuttuivat.
    int lastRegisterBits = -1;
    juce::uint32 lastRegisterChangeMs = 0;
    bool registerSlow = false;   // askeltahti alle 50 Hz -> DAC ei miksauksessa (I-087)

    // Rivien korkeudet (100 %:n skaalauksella).
    // v2:n tiivistys (M-35, luonnos docs/ui-mockups/v2-compact-layout-draft.png):
    // 200 / 124 / 176 -> 180 / 110 / 100 + uusi modulaatiorivi (loput, n. 106).
    static constexpr int topRowHeight = 180;
    static constexpr int logicRowHeight = 110;
    static constexpr int feedbackRowHeight = 100;
    static constexpr int rowGap = 8;   // rivien väli (vaakasuunnassa UiTheme::gap)
    juce::Rectangle<int> modulationRow;   // v2: MOD/ENV-paneelien paikka

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
