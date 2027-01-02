#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "ModPicker.h"
#include "UiComponents.h"

class AvaruusradioProcessor;

// -----------------------------------------------------------------------------
// MAIN-välilehti: paneelit signaalivirran mukaan.
//
// Versio 4.1 (2.1.2027, M-68): viisi yhtä leveää saraketta, oikea sarake = ulostulo ja soitto.
//   Rivi 1:      DRIFT · CONTROL · OSCILLATORS · OUTPUT
//   Rivi 2:      GATE A · GATE B · REGISTER · TUNER
//   Rivi 3:      FEEDBACK (A|B) · TRIGGER · WAVES (W1|W2) · MIDI
//   Rivi 4:      LFO 1 · LFO 2 · MOD 1 · MORPH
//   Rivi 5:      ENV (1|2) · ENV (3|4) · MOD 2 · (MORPH jatkuu)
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

    void visibilityChanged() override;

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

    // v4.1 (I-101): lähteiden ja kohteiden ruudukkovalitsin.
    ModPicker modPicker;
    std::vector<ModBox*> modTargetBoxes;
    void setupModBox (ModBox& box, bool isTarget, const juce::String& title);
    void openModPicker (ModBox& box);
    std::vector<std::pair<Panel*, const char*>> helpTexts();
    void timerCallback() override;

    // Korostus osoittamalla (I-037): hiiri oskillaattorinupin päällä ->
    // kohteet, joihin sen signaali menee, saavat kehyksen.
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;   // v3: oikea klikkaus Morph-kulmiin ja kirjanmerkkeihin
    void paintOverChildren (juce::Graphics&) override;

    // Roolimerkit ja korostuksen kohteet parametreista (I-037).
    void updateRoles();

    // Apufunktiot: luovat palikan, lisäävät sen paneeliin ja listoihin.
    Knob& addKnob (Panel& panel, Param param, const juce::String& name, int diameter);
    ChoiceSwitch& addSwitch (Panel& panel, Param param, const juce::StringArray& names);

    // Asettelee nupit vierekkäin annetulle alueelle tasaisin välein.
    static void layoutRow (juce::Rectangle<int> area, const std::vector<Knob*>& knobs);

    // Paneelien sisällön asettelu.
    void layoutDrift();
    void layoutControl();
    void layoutOscillators();
    void layoutMidi();
    void layoutOutput();
    void layoutGate (Panel& panel, std::array<Knob*, 5>& gateKnobs);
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
    // RND (I-116, M-52): oskillaattoriosion satunnaistus.
    juce::TextButton randomOscButton { "RND" };
    juce::TextButton nudgeOscButton { "NUDGE" };   // I-120
    void nudgeOscillators();
    bool isOscLocked (std::size_t osc) const;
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
    Panel shiftRegister { "REGISTER" };
    Panel tunerPanel { "TUNER" };
    // v3 (I-097): Feedback A ja B yhdessä paneelissa, A | B -valitsin otsikossa.
    // feedbackB jää vain nimeksi (ei näkyvissä); molemmat polut ovat feedbackA-paneelissa.
    Panel feedbackA  { "FEEDBACK" };
    Panel feedbackB  { "FEEDBACK B" };
    std::array<juce::TextButton, 2> feedbackSelectButtons;
    std::size_t shownFeedback = 0;
    void showFeedback (std::size_t k);

    // --- Modulaatiopaikat MOD 1 / MOD 2 (v2, M-36; v3: yhteinen MOD-paneeli, I-103) ----
    Panel mod1Panel  { "MOD 1" };
    Panel mod2Panel  { "MOD 2" };

    // --- Aaltomuodot WAVE 1 / WAVE 2 (v2, I-075) ---------------------------------
    // 22.11.2026: WAVE 1 ja WAVE 2 yhdeksi WAVES-paneeliksi (1/2-valitsin), jotta
    // alariville mahtuvat envelopet (ikkunaa ei kasvateta).
    Panel wavesPanel { "WAVES" };
    std::array<juce::TextButton, numWaveBlocks> waveSelectButtons;
    std::size_t shownWave = 0;
    void showWave (std::size_t w);
    Knob* pulseWidthKnob = nullptr;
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
        ModBox from, to;   // vain käytössä olevat vaihtoehdot (ei varattuja "-")
        std::unique_ptr<StepButtons> fromStep, toStep;   // < > -selaus (I-094)
        Knob* amount = nullptr;
        Knob* smooth = nullptr;
        Led led;                   // lähteen hetkellinen arvo
    };
    std::array<ModUi, numModSlots> modUi;

    // --- Envelopet (v3, I-102): kaksi paneelia, kummassakin kaksi välilehteä ------------
    // envContainers[0] = ENV 1 | 2, [1] = ENV 3 | 4. Envelopejen omat (kehyksettömät)
    // alipaneelit ovat konttien päällä; vain valittu näkyy.
    std::array<Panel, 2> envContainers { Panel ("ENV"), Panel ("ENV") };
    std::array<Panel, numEnvelopes> envPanels { Panel (""), Panel (""), Panel (""), Panel ("") };
    std::array<juce::TextButton, numEnvelopes> envTabButtons;
    std::array<Led, numEnvelopes> envTabLeds;       // piilossa olevan välilehden aktiivisuus
    std::array<std::size_t, 2> shownEnv { 0, 2 };
    void showEnvelope (std::size_t e);
    juce::Component* visibleTarget (juce::Component* c);   // piilossa oleva envelope -> sen kontti

    // TRIGGER-paneeli (v3, I-104): AUTOMATA siirtyi FLEX-paikasta omaan paneeliinsa.
    Panel flexPanel { "TRIGGER  /  AUTOMATA" };

    // --- LFO 1 / LFO 2 (v3, I-103, I-105) ----------------------------------------------
    struct LfoUi
    {
        Panel* panel = nullptr;
        ChoiceCycleButton* mode = nullptr;
        ChoiceCycleButton* sync = nullptr;
        ChoiceCycleButton* clock = nullptr;
        ChoiceCycleButton* trig = nullptr;
        juce::Label toLabel;
        ModBox to;
        std::unique_ptr<StepButtons> toStep;
        Knob* rate = nullptr;
        Knob* div = nullptr;
        Knob* shape = nullptr;
        Knob* morph = nullptr;
        Knob* length = nullptr;
        Knob* amount = nullptr;
        std::unique_ptr<StepSliders> steps;
        Led ledX, ledY;
        juce::Label xLabel, yLabel;
        int lastMode = -1, lastSync = -1;
    };
    std::array<Panel, numLfos> lfoPanels { Panel ("LFO 1"), Panel ("LFO 2") };
    std::array<LfoUi, numLfos> lfoUi;
    void setupLfo (std::size_t l);
    void layoutLfo (std::size_t l);
    void updateLfoPanel (std::size_t l);

    // --- MORPH (v3 build 2, M-49) ja sweet spot -kirjanmerkit (I-020) --------------------
    Panel morphPanel { "MORPH" };
    std::unique_ptr<MorphPad> morphPad;
    std::array<juce::TextButton, numMorphSnapshots> cornerButtons;
    std::array<juce::TextButton, 8> bookmarkButtons;   // = AvaruusradioProcessor::numBookmarks
    juce::TextButton markButton { "MARK" };
    Knob* morphXKnob = nullptr;
    Knob* morphYKnob = nullptr;
    Knob* morphGlideKnob = nullptr;
    void setupMorph();
    void layoutMorph();
    void updateMorphPanel();
    void showCornerMenu (int corner);
    void showBookmarkMenu (int slot);
    CellRow flexCells;
    std::array<Knob*, 4> flexKnobs {};                 // Rule, Clock, Div, Trig
    // v4 build 2: moodi ja moodikohtaiset nupit.
    ChoiceCycleButton* trigModeButton = nullptr;
    Knob* trigClockSrcKnob = nullptr;
    Knob* trigSyncKnob = nullptr;
    std::array<Knob*, 4> compareKnobs {};               // Source, Thresh, Hyst, Window
    std::array<Knob*, 3> euclidKnobs {};                // Steps, Hits, Rotate
    Knob* chanceKnob = nullptr;
    int lastTrigMode = -1, lastTrigClockSrc = -1;
    void updateTriggerModeUi (int mode, int clockSource);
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
        ModBox to;                         // kohde (sama lista kuin MOD To)
        std::unique_ptr<StepButtons> toStep;       // < > -selaus (I-094)
        std::array<Knob*, 4> timeKnobs {};         // Attack, Hold, Decay, Random (moodin mukaan)
        Knob* amount = nullptr;
        Knob* shSource = nullptr;                  // v4: S&H-lähde (vain S&H-moodissa)
        ChoiceCycleButton* mode = nullptr;         // DECAY / AHD / LOOP / BOUNCE / S&H
        juce::TextButton trig { "TRIG" };          // käsilaukaisu (I-076)
        juce::TextButton mute { "M" };             // I-108
        Led led;                                   // envelopen taso
        int lastMode = -1;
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
    Knob* driftCharacter = nullptr;              // v4
    Knob* driftSpread = nullptr;                 // v4
    ChoiceCycleButton* driftTypeButton = nullptr; // v4: SLOTH / TRIPLE / HYPER / JERK / WELL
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
    static constexpr std::array<Param, 16> choiceGlowParams {
        Param::dacPitchTarget, Param::regClock, Param::regData, Param::flexClock,
        Param::gateAIn1, Param::gateAIn2, Param::gateBIn1, Param::gateBIn2,
        Param::mod1To, Param::mod2To, Param::env1Target, Param::env2Target,
        Param::env3Target, Param::env4Target, Param::lfo1Target, Param::lfo2Target };
    std::array<float, 16> choiceLastValues { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
                                             -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };
    int activeScanGlow = -1;
    // I-074: hiiri skannausnupin päällä (0 = Tap, 1 = FB A Src, 2 = FB A Dst,
    // 3 = FB B Src, 4 = FB B Dst, -1 = ei) -> hehku jo ennen kääntämistä.
    int hoveredScanKnob = -1;
    Knob* scanKnobAt (int index) const;
    double scanGlowChangedMs = -1.0e9;
    std::vector<std::pair<juce::Component*, float>> scanGlowTargets;

    // Reitityksen korostus (v2 viimeistely): hiiri modulaattoripaneelin päällä
    // (0 = MOD 1, 1 = MOD 2, 2–5 = ENV 1–4, 6 = TRIGGER, 7–8 = LFO 1–2) -> sen lähde ja
    // kohde hehkuvat vihreinä; hiiri moduloidun nupin päällä -> sitä moduloivat
    // paneelit hehkuvat. activeScanGlow = routeGlowBase + paneeli / routeKnobGlow.
    static constexpr int routeGlowBase = 200;
    static constexpr int routeKnobGlow = 300;
    static constexpr int numRoutePanels = 9;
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
    std::array<LockToggle*, numOscillators> lockToggles {};          // v3: virityslukko (I-091)
    juce::OwnedArray<LockToggle> lockToggleOwner;
    std::array<Knob*, numOscillators - 1> depthKnobs {};

    ChoiceCycleButton* receiverButton = nullptr;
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
    ChoiceCycleButton* tunerTypeButton = nullptr;   // v4 build 4: SVF / PLL
    int lastTunerType = -1;
    std::array<LevelMeter, 3> sourceMeters;   // Osc, Logic, DAC (I-038)

    // Solo-painikkeet (järjestys = AvaruusradioProcessor::SoloSource: Tap, Gate A, Gate B, DAC).
    std::array<juce::TextButton, 4> soloButtons;
    std::array<juce::TextButton, 4> muteButtons;   // [0] (Tap) ei käytössä
    void layoutSoloButton (int index, Panel& panel, int rightInset);

    // --- Logiikkarivi ------------------------------------------------------
    std::array<Knob*, 5> gateAKnobs {};   // In 1, In 2, Type, Div (v4), Level (v4.1)
    std::array<Knob*, 5> gateBKnobs {};
    std::array<Knob*, 4> registerKnobs {}; // Clock, Data, Loop, Slew
    Knob* clockDivKnob = nullptr;           // I-081
    Knob* dataDivKnob = nullptr;
    Knob* lengthKnob = nullptr;             // I-083
    std::array<Knob*, 3> dacPitchKnobs {};  // Pitch, Range, Scale (I-084)
    std::array<Led, 8> registerBitLeds;

    // v4 build 1: rekisterin välilehdet MAIN / SETUP. SETUP: kello- ja datalähde,
    // SYNC-jako, Loopin tila, analogitila, bittilähtö ja sen laukaisu.
    std::array<juce::TextButton, 2> registerTabs;
    std::array<Knob*, 7> registerSetupKnobs {};
    bool registerSetupTab = false;
    void showRegisterTab (bool setup);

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
    std::array<GateTable, 2> gateTables;                    // I-047
    std::array<float, 6> bandLow {}, bandHigh {};           // I-024: pehmennetyt kaistat (log2 Hz)
    void updateLiveDisplays();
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
        Knob* logic = nullptr;   // v4 (I-004): takaisinkytkentä logiikkaan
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
    static constexpr int modulationRowHeight = 109;   // v3: rivit 4 ja 5
    static constexpr int rowGap = 8;   // rivien väli (vaakasuunnassa UiTheme::gap)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
