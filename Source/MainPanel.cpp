#include "MainPanel.h"
#include "PluginProcessor.h"
#include "PanelHelp.h"

#include <cmath>

namespace
{
    // Pieni tarra (esim. LEDin nimi "X").
    void setupSmallLabel (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, UiTheme::muted);
        label.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
    }

    // --- Ryhmitellyt MOD-valikot (I-090) -----------------------------------------
    // Valikko avautuu sarakkeina; ryhmillä otsikko ja kevyt taustasävy. Id = indeksi + 1
    // kuten ennen (tallennukset ennallaan); vain järjestys valikossa muuttuu. < > -napit
    // selaavat valikon järjestyksessä eli ryhmä kerrallaan.
    struct MenuGroup
    {
        const char* name;               // nullptr = ei otsikkoa (NONE)
        std::initializer_list<int> indices;
        bool columnBreakAfter = false;
    };

    void fillGroupedMenu (juce::ComboBox& box, const char* choices, [[maybe_unused]] int numChoices,
                          std::initializer_list<MenuGroup> groups)
    {
        // Sävyt teemasta (v4.1): paneelin väri hieman kunkin ryhmävärin suuntaan.
        const juce::Colour tints[] { UiTheme::panel.interpolatedWith (UiTheme::accent, 0.10f),
                                     UiTheme::panel.interpolatedWith (UiTheme::modulation, 0.10f),
                                     UiTheme::panel.interpolatedWith (UiTheme::lfo, 0.10f),
                                     UiTheme::panel.interpolatedWith (UiTheme::muted, 0.10f) };
        const auto names = juce::StringArray::fromTokens (choices, "|", "");
        auto* menu = box.getRootMenu();
        menu->clear();   // v4.1: valikko rakennetaan uudelleen, kun teema vaihtuu
        int groupIndex = 0;
        [[maybe_unused]] int added = 0;
        for (const auto& group : groups)
        {
            if (group.name != nullptr)
                menu->addSectionHeader (group.name);
            for (const int i : group.indices)
            {
                jassert (i >= 0 && i < numChoices);
                juce::PopupMenu::Item item (names[i]);
                item.itemID = i + 1;
                if (group.name != nullptr)
                    item.colour = tints[groupIndex % 4];
                menu->addItem (std::move (item));
                ++added;
            }
            if (group.name != nullptr)
                ++groupIndex;
            if (group.columnBreakAfter)
                menu->addColumnBreak();
        }
        jassert (added == numChoices);   // jokainen vaihtoehto täsmälleen kerran
    }

    // Lähteet: 0 NONE, 1–6 OSC, 7 GATE A, 8 GATE B, 9 DAC, 10–11 DRIFT X/Y,
    // 12 VELOCITY, 13 MOD WHEEL, 14 AFTERTOUCH, 15–16 ENV 1/2, 17 AUTOMATA,
    // v3: 18–19 ENV 3/4, 20–23 LFO 1 X/Y, LFO 2 X/Y; v4: 24 REG BIT.
    void fillModSourceMenu (juce::ComboBox& box)
    {
        fillGroupedMenu (box, modSourceChoices, numModSources, {
            { nullptr,           { 0 } },
            { "Oscillators",     { 1, 2, 3, 4, 5, 6 }, true },
            { "Logic",           { 7, 8, 9, 24 } },
            { "Drift",           { 10, 11 }, true },
            { "Envelopes",       { 15, 16, 18, 19 } },
            { "MIDI",            { 12, 13, 14 }, true },
            { "LFO / Trigger",   { 20, 21, 22, 23, 17 } },
        });
    }

    // Kohteet (I-101, v4.1): sarakkeet samassa järjestyksessä kuin paneelit ja suunnilleen
    // yhtä korkeat. Mukana kaikki moottorin kohteet: v4:n 49–62 puuttuivat valikosta
    // (GATE TYPE / DIV, FB LOGIC, DRIFT CHARACTER / SPREAD, TRIGGER, RX, TUNER TYPE).
    void fillModTargetMenu (juce::ComboBox& box)
    {
        fillGroupedMenu (box, modTargetChoices, numModTargets, {
            { nullptr,           { 0 } },
            { "Oscillators",     { 1, 2, 3, 4, 5, 6, 13, 45 } },
            { "FM",              { 7, 8, 9, 10, 11, 12, 46 }, true },
            { "Waves",           { 31, 32, 33, 34 } },
            { "Gates",           { 49, 50, 51, 52 } },
            { "Register",        { 24, 25 } },
            { "Drift",           { 30, 55, 56 }, true },
            { "Feedback",        { 14, 15, 16, 53, 17, 18, 19, 54 } },
            { "Tuner",           { 26, 27, 28, 29, 62 } },
            { "Morph",           { 47, 48 }, true },
            { "Output",          { 20, 21, 22, 23, 60, 61 } },
            { "Trigger",         { 57, 58, 59 } },
            { "Envelopes",       { 35, 36, 37, 38 } },
            { "LFO",             { 39, 40, 41, 42, 43, 44 } },
        });
    }
}

MainPanel::MainPanel (AvaruusradioProcessor& p)
    : processorRef (p),
      state (p.apvts)
{
    for (auto* panel : { &tunerPanel, &drift, &control, &oscillators, &midi, &output,
                         &gateA, &gateB, &shiftRegister, &feedbackA,
                         &wavesPanel, &flexPanel })
        addAndMakeVisible (panel);

    // v4.1: MOD 1 ja MOD 2 omina paneeleinaan (samat sarakkeet kuin muilla riveillä).
    for (auto* mod : { &mod1Panel, &mod2Panel })
        addAndMakeVisible (mod);

    // v4.1: ryhmän tunnusväri otsikon edessä: ääni, logiikka, modulaatio, ulostulo.
    for (auto* p : { &control, &oscillators, &wavesPanel, &feedbackA })
        p->setZone (&UiTheme::zoneSound);
    for (auto* p : { &gateA, &gateB, &shiftRegister })
        p->setZone (&UiTheme::zoneLogic);
    for (auto* p : { &drift, &flexPanel, &mod1Panel, &mod2Panel, &envContainers[0], &envContainers[1],
                     &lfoPanels[0], &lfoPanels[1] })
        p->setZone (&UiTheme::zoneModulation);
    for (auto* p : { &output, &tunerPanel, &midi, &morphPanel })
        p->setZone (&UiTheme::zoneOutput);

    // v3: envelopejen kontit ja välilehdet (I-102). Alipaneelit konttien päällä.
    for (auto& container : envContainers)
        addAndMakeVisible (container);
    for (std::size_t e = 0; e < envPanels.size(); ++e)
    {
        envPanels[e].setFrameless (true);
        addChildComponent (envPanels[e]);

        auto& tab = envTabButtons[e];
        tab.setButtonText (juce::String (static_cast<int> (e) + 1));
        tab.setClickingTogglesState (true);
        tab.setRadioGroupId (0x456e + static_cast<int> (e / 2));
        tab.setTooltip ("Show ENV " + juce::String (static_cast<int> (e) + 1)
                        + ". The small LED shows its level even when the tab is hidden.");
        tab.onClick = [this, e] { showEnvelope (e); };
        envContainers[e / 2].addAndMakeVisible (tab);
        envTabLeds[e].setTooltip ("ENV " + juce::String (static_cast<int> (e) + 1) + " level");
        envContainers[e / 2].addAndMakeVisible (envTabLeds[e]);
    }

    for (auto& panel : lfoPanels)
        addAndMakeVisible (panel);

    addChildComponent (helpOverlay);   // help-tila: piilossa, kunnes ?-painike avaa

    for (std::size_t k = 0; k < modUi.size(); ++k)
        setupModSlot (k);
    for (std::size_t e = 0; e < envUi.size(); ++e)
        setupEnvelope (e);
    showEnvelope (0);
    showEnvelope (2);
    for (std::size_t l = 0; l < lfoUi.size(); ++l)
        setupLfo (l);
    setupMorph();

    // --- DRIFT ------------------------------------------------------------------
    drift.addAndMakeVisible (driftScope);
    driftScope.setTooltip ("Drift orbit: the slow chaotic X/Y motion that moves the tuning and the feedback scan knobs.");
    // v4: pienemmät nupit, jotta Character ja Spread mahtuvat toiselle riville.
    driftAmount = &addKnob (drift, Param::driftAmount, "Amount", 18);
    driftCycle  = &addKnob (drift, Param::driftRate, "Cycle", 18);
    driftCharacter = &addKnob (drift, Param::driftCharacter, "Char", 18);
    driftSpread    = &addKnob (drift, Param::driftSpread, "Spread", 18);
    driftTypeButton = cycleButtons.add (new ChoiceCycleButton (state, Param::driftType, { "SLOTH", "TRIPLE", "HYPER", "JERK", "WELL" }));
    driftTypeButton->setTooltip ("Drift type (click = next). SLOTH: the original slow Roessler orbit. "
                                 "TRIPLE: fast, medium and glacial layers at once. HYPER: two coupled orbits, restless. "
                                 "JERK: simple jerk equation, sharper turns. WELL: long calm stretches and sudden jumps "
                                 "between two wells, like a radio changing stations.");
    drift.addAndMakeVisible (driftTypeButton);

    // --- CONTROL ----------------------------------------------------------------
    tune     = &addKnob (control, Param::tune, "Tune", 40);
    chaos    = &addKnob (control, Param::chaos, "Global FM", 40);
    // v4.1 (I-124): yhteinen pulssinleveys on globaali säätö, joten se on aina näkyvissä täällä
    // (ennen WAVES-paneelin SQR-välilehdellä).
    pulseWidthKnob = &addKnob (control, Param::pulseWidth, "Width", 40);
    cleanRaw = &addSwitch (control, Param::aliasMode, { "CLEAN", "RAW" });
    fmModeSwitch = &addSwitch (control, Param::fmMode, { "EXP", "LIN", "TZ" });

    // --- OSCILLATORS: 6 taajuusnuppia, väleissä FM-syvyydet ----------------------
    for (int i = 0; i < numOscillators; ++i)
    {
        const auto index = static_cast<std::size_t> (i);
        oscKnobs[index] = &addKnob (oscillators, oscFreqParams[index], "Osc " + juce::String (i + 1), 40);
        rangeSwitches[index] = &addSwitch (oscillators, oscRangeParams[index], { "LO", "HI" });
        rangeSwitches[index]->setVertical (false);  // v2-tiivistys: vierekkäin (oli allekkain)
        rangeSwitches[index]->setVisible (oscHasRangeSwitch (index));   // Osc 6 aina HI

        // Aaltomuoto SQR / W1 / W2 (v2, I-075): klikkaus vaihtaa seuraavaan.
        waveButtons[index] = cycleButtons.add (new ChoiceCycleButton (state, oscWaveParams[index], { "SQR", "W1", "W2" }));
        oscillators.addAndMakeVisible (waveButtons[index]);
        oscKnobs[index]->setInfoText ({});          // varaa rivin todelliselle taajuudelle

        // Virityslukko (v3, I-091): pieni lukko LEDin oikealla puolella.
        lockToggles[index] = lockToggleOwner.add (new LockToggle (state, oscLockParams[index]));
        oscillators.addAndMakeVisible (lockToggles[index]);

        // Syvyys oktaaveina ilman yksikköä, jotta arvo mahtuu kapeaan väliin.
        if (i < numOscillators - 1)
        {
            // Ei nimeä ("1>2"): paikka ja ketjun nuolet kertovat sen, tooltip selittää.
            depthKnobs[index] = knobs.add (new Knob (state, fmDepthParams[index], {}, 24, false));
            oscillators.addAndMakeVisible (depthKnobs[index]);
        }
    }

    // --- WAVE 1 / WAVE 2 ---------------------------------------------------------
    for (std::size_t w = 0; w < waveUi.size(); ++w)
    {
        auto& ui = waveUi[w];
        ui.panel = &wavesPanel;   // molemmat samassa paneelissa, valittu näkyy
        ui.shape = &addKnob (*ui.panel, waveBlockParams[w].shape, "Shape", 30);
        ui.skew  = &addKnob (*ui.panel, waveBlockParams[w].skew, "Skew", 30);

        ui.panel->addAndMakeVisible (ui.display);
        ui.display.setTooltip ("One cycle of this waveform. Oscillators set to W" + juce::String (static_cast<int> (w) + 1)
                               + " play it.");

        // SET / LIVE: näytetäänkö asetettu muoto vai modulaation hetkellinen muoto.
        ui.liveButton.setClickingTogglesState (true);
        ui.liveButton.setToggleState (true, juce::dontSendNotification);
        ui.liveButton.setTooltip ("LIVE: the display follows modulation (MOD and envelopes) in real time; the set shape stays faint behind it. "
                                  "SET: shows only the shape set by the knobs.");
        ui.liveButton.onClick = [&ui] { ui.liveButton.setButtonText (ui.liveButton.getToggleState() ? "LIVE" : "SET"); };
        ui.panel->addAndMakeVisible (ui.liveButton);

        // 1 / 2: kumpi aalto näytetään paneelissa.
        auto& select = waveSelectButtons[w];
        select.setButtonText ("W" + juce::String (static_cast<int> (w) + 1));
        select.setClickingTogglesState (true);
        select.setRadioGroupId (0x5741);
        select.setTooltip ("Show WAVE " + juce::String (static_cast<int> (w) + 1)
                           + " (oscillators set to W" + juce::String (static_cast<int> (w) + 1) + " play it).");
        select.onClick = [this, w] { showWave (w); };
        wavesPanel.addAndMakeVisible (select);
    }
    showWave (0);

    // --- LIVE / SET (I-089) ja Feedbackin S / M (I-088) ---------------------------
    setupLiveButton (outputLiveButton, output);
    for (std::size_t k = 0; k < 2; ++k)
    {
        auto& panel = feedbackA;   // v3: molemmat polut samassa paneelissa (I-097)
        const juce::String name = (k == 0) ? "Feedback A" : "Feedback B";

        // A | B -valitsin; painike näyttää polun aktiivisuuden (Amount > 0) värillään.
        auto& select = feedbackSelectButtons[k];
        select.setButtonText (k == 0 ? "A" : "B");
        select.setClickingTogglesState (true);
        select.setRadioGroupId (0x4642);
        select.setTooltip ("Show " + name + ". A dot after the letter = the path is active (Amount > 0).");
        select.onClick = [this, k] { showFeedback (k); };
        panel.addAndMakeVisible (select);
        setupLiveButton (feedbackLiveButtons[k], panel);

        auto& soloButton = feedbackSoloButtons[k];
        soloButton.setButtonText ("S");
        soloButton.setClickingTogglesState (true);
        soloButton.setTooltip ("Solo " + name + ": only soloed feedback paths are active, the other is switched off. Not saved.");
        soloButton.onClick = [this, k] { processorRef.feedbackSolo[k].store (feedbackSoloButtons[k].getToggleState()); };
        panel.addAndMakeVisible (soloButton);

        auto& muteButton = feedbackMuteButtons[k];
        muteButton.setButtonText ("M");
        muteButton.setClickingTogglesState (true);
        muteButton.setTooltip ("Mute " + name + ": the feedback path is switched off (Amount fades to 0). Overrides Solo. Not saved.");
        muteButton.onClick = [this, k] { processorRef.feedbackMute[k].store (feedbackMuteButtons[k].getToggleState()); };
        panel.addAndMakeVisible (muteButton);
    }

    // --- FLEX (varaus, M-42) -----------------------------------------------------
    // FLEX = AUTOMATA (M-44): solurivi, nupit, STEP / SEED ja triggeri-LED.
    flexKnobs = { &addKnob (flexPanel, Param::flexRule, "Rule", 20),
                  &addKnob (flexPanel, Param::flexClock, "Clock", 20),
                  &addKnob (flexPanel, Param::flexClockDiv, "Div", 20),
                  &addKnob (flexPanel, Param::trigDest, "Trig", 20) };   // v3: trigDest (ENV 1–4)
    // v4 build 2: TRIGGER-paneelin moodit.
    flexPanel.setTitleText ("TRIGGER");
    trigModeButton = cycleButtons.add (new ChoiceCycleButton (state, Param::trigMode, { "AUTOMATA", "COMPARE", "LIFE", "EUCLID", "CHANCE" }));
    trigModeButton->setTooltip ("Trigger mode (click = next). AUTOMATA: 1D cellular automaton. "
                                "COMPARE: rhythm from any signal crossing a threshold (no clock). "
                                "LIFE: 8 x 8 Game of Life (A = population grows, B = shrinks). "
                                "EUCLID: Hits spread evenly over Steps (B = the rests). "
                                "CHANCE: every clock goes to A with probability Chance, otherwise to B. "
                                "With Trig = ENV 1+2 / ENV 3+4, A triggers the first and B the second envelope.");
    flexPanel.addAndMakeVisible (trigModeButton);
    trigClockSrcKnob = &addKnob (flexPanel, Param::trigClockSrc, "Src", 20);
    trigSyncKnob     = &addKnob (flexPanel, Param::trigSyncDiv, "Sync", 20);
    compareKnobs = { &addKnob (flexPanel, Param::trigCmpSource, "Source", 20),
                     &addKnob (flexPanel, Param::trigThreshold, "Thresh", 20),
                     &addKnob (flexPanel, Param::trigHyst, "Hyst", 20),
                     &addKnob (flexPanel, Param::trigWindow, "Window", 20) };
    euclidKnobs = { &addKnob (flexPanel, Param::trigSteps, "Steps", 20),
                    &addKnob (flexPanel, Param::trigHits, "Hits", 20),
                    &addKnob (flexPanel, Param::trigRotate, "Rotate", 20) };
    chanceKnob = &addKnob (flexPanel, Param::trigChance, "Chance", 20);
    updateTriggerModeUi (0, 0);
    flexCells.setTooltip ("Cellular automaton: 16 cells, a new generation on every clock step (Rule). "
                          "Left-click a cell to choose Tap 1 (orange): when it is alive, Trig fires. "
                          "With Trig = ENV 1+2 or ENV 3+4, right-click a cell to give the second envelope its own Tap 2 (blue); "
                          "right-click it again to link it back to Tap 1.");
    flexCells.onCellClicked = [this] (int cell)
    {
        if (auto* p = state.getParameter (spec (Param::flexTap).id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (toNormalised (spec (Param::flexTap), static_cast<float> (cell + 1)));
            p->endChangeGesture();
        }
    };
    // Oikea klikkaus: Tap 2 (I-098). Sama solu uudelleen -> LINK (0).
    flexCells.onCellRightClicked = [this] (int cell)
    {
        if (auto* p = state.getParameter (spec (Param::flexTap2).id))
        {
            const int current = juce::roundToInt (toRealValue (spec (Param::flexTap2), p->getValue()));
            const int next = (current == cell + 1) ? 0 : cell + 1;
            p->beginChangeGesture();
            p->setValueNotifyingHost (toNormalised (spec (Param::flexTap2), static_cast<float> (next)));
            p->endChangeGesture();
        }
    };
    flexPanel.addAndMakeVisible (flexCells);
    flexStepButton.setTooltip ("Step one generation by hand. MIDI note E0 (trigger octave) does the same.");
    flexStepButton.onClick = [this] { processorRef.requestFlexStep(); };
    flexSeedButton.setTooltip ("Restart from a single cell in the middle.");
    flexSeedButton.onClick = [this] { processorRef.requestFlexSeed(); };
    flexLed.setTooltip ("Flashes on every trigger (Tap cell alive)");
    for (juce::Component* c : { static_cast<juce::Component*> (&flexStepButton),
                                static_cast<juce::Component*> (&flexSeedButton),
                                static_cast<juce::Component*> (&flexLed) })
        flexPanel.addAndMakeVisible (c);

    // --- RESET (v2 askel 3) ----------------------------------------------------
    resetAllButton.setTooltip ("Reset all oscillators: every phase restarts from the beginning, so the chaos starts "
                               "from the same point (repeatable hits). MIDI note F0 (trigger octave) does the same.");
    resetAllButton.onClick = [this] { processorRef.requestOscillatorReset(); };
    oscillators.addAndMakeVisible (resetAllButton);

    // --- RND (I-116, M-52): arpoo oskillaattoriosion. Versiossa 2 sellaisenaan. ----
    randomOscButton.setTooltip ("Randomise the oscillator section: frequencies, LO/HI, waveforms and FM depths "
                                "(depths kept moderate). Locked oscillators and the FM into them stay as they are, "
                                "and so do feedback, register and filter.");
    randomOscButton.onClick = [this] { randomiseOscillators(); };
    oscillators.addAndMakeVisible (randomOscButton);

    // --- NUDGE (I-120): pieni satunnainen siirtymä nykyisestä (mutaatio). ----------
    nudgeOscButton.setTooltip ("Nudge: moves the unlocked oscillators and FM depths a little at random from where they are now. "
                               "Press again to wander on. LO/HI and waveforms stay.");
    nudgeOscButton.onClick = [this] { nudgeOscillators(); };
    oscillators.addAndMakeVisible (nudgeOscButton);

    // --- MIDI -------------------------------------------------------------------
    gateMode = &addSwitch (midi, Param::gateMode, { "GATE", "DRONE" });
    attack   = &addKnob (midi, Param::attack, "Attack", 26);
    release  = &addKnob (midi, Param::release, "Release", 26);
    receiverButton = cycleButtons.add (new ChoiceCycleButton (state, Param::receiverMode, { "KEYS", "KEYS" }));
    receiverButton->setTooltip ("KEYS (lit) replaces GATE / DRONE with four tuned receivers. Notes 24-127, "
                                "velocity, sustain pedal. Raise the mod wheel to let more of the station through.");
    midi.addAndMakeVisible (receiverButton);
    setupSmallLabel (noteLabel, "NOTE");
    midi.addAndMakeVisible (noteLabel);
    midi.addAndMakeVisible (noteLed);
    noteLed.setTooltip ("Gate: lights while a note holds the sound open (always open in DRONE).");

    // --- OUTPUT -----------------------------------------------------------------
    tap = &addKnob (output, Param::tap, "Tap", 34);
    tap->setValueVisible (false);   // LEDit ja hehku näyttävät kohdan
    const juce::StringArray tapNames { "1", "2", "3", "4", "5", "6", "ALL" };
    for (std::size_t i = 0; i < tapLeds.size(); ++i)
    {
        tapLeds[i] = ledToggles.add (new LedToggle (state, tapSelectParams[i], tapNames[static_cast<int> (i)]));
        output.addAndMakeVisible (tapLeds[i]);
    }
    oscLevel   = &addKnob (output, Param::oscLevel, "Osc", 28);
    logicLevel = &addKnob (output, Param::logicLevel, "Logic", 28);
    dacLevel   = &addKnob (output, Param::dacLevel, "DAC", 28);
    volume     = &addKnob (output, Param::volume, "Volume", 40);
    stereoSpread   = &addKnob (output, Param::stereoSpread, "Spread", 26);
    stereoCoupling = &addKnob (output, Param::stereoCoupling, "Couple", 26);
    monoButton = cycleButtons.add (new ChoiceCycleButton (state, Param::stereoMono, { "MONO", "MONO" }));
    monoButton->setTooltip ("MONO (lit): left and right are summed into both channels - "
                            "check how the stereo sound (Spread) works in mono.");
    output.addAndMakeVisible (monoButton);
    mixModeButton = cycleButtons.add (new ChoiceCycleButton (state, Param::mixMode, { "SUM", "DIFF" }));
    mixModeButton->setTooltip ("Output mix. SUM: oscillators + logic + DAC added (classic). "
                               "DIFF (difference rectifier): the absolute difference between the oscillator sound and "
                               "the logic (gates + DAC) - they cancel when in step and reinforce when not; "
                               "rougher, with doubled frequencies. With Logic and DAC at 0 it rectifies the oscillators.");
    output.addAndMakeVisible (mixModeButton);

    // Välilehdet TAP / STEREO.
    for (std::size_t t = 0; t < outputTabs.size(); ++t)
    {
        auto& tab = outputTabs[t];
        tab.setButtonText (t == 0 ? "TAP" : "STEREO");
        tab.setClickingTogglesState (true);
        tab.setRadioGroupId (0x4f54);
        tab.setTooltip (t == 0 ? "Tap (where the oscillator chain is heard) and the output mix mode."
                               : "Stereo: Spread, Couple and MONO.");
        tab.onClick = [this, t] { showOutputTab (t == 1); };
        output.addAndMakeVisible (tab);
    }
    showOutputTab (false);

    // --- TUNER (vaihe 10) ---------------------------------------------------------
    tunerFreq  = &addKnob (tunerPanel, Param::tunerFreq, "Freq", 30);
    tunerReso  = &addKnob (tunerPanel, Param::tunerReso, "Reso", 26);
    tunerMode  = &addKnob (tunerPanel, Param::tunerMode, "Mode", 26);
    tunerDrift = &addKnob (tunerPanel, Param::tunerDrift, "Drift", 26);
    tunerTypeButton = cycleButtons.add (new ChoiceCycleButton (state, Param::tunerType, { "SVF", "PLL" }));
    tunerTypeButton->setTooltip ("Tuner type. SVF: the LP / BP / HP filter. PLL: a radio tuner - Tune picks the station, "
                                 "a PLL locks onto it and howls, glides and slips. Capture: narrow and stable -> wide, fast and "
                                 "slipping. Output: station -> heterodyne whistle -> the locked oscillator alone.");
    tunerPanel.addAndMakeVisible (tunerTypeButton);

    // --- GATE A / GATE B ----------------------------------------------------------
    gateAKnobs = { &addKnob (gateA, Param::gateAIn1, "In 1", 26),
                   &addKnob (gateA, Param::gateAIn2, "In 2", 26),
                   &addKnob (gateA, Param::gateAType, "Type", 26),
                   &addKnob (gateA, Param::gateADiv, "Div", 22),
                   &addKnob (gateA, Param::gateALevel, "Level", 26) };
    gateBKnobs = { &addKnob (gateB, Param::gateBIn1, "In 1", 26),
                   &addKnob (gateB, Param::gateBIn2, "In 2", 26),
                   &addKnob (gateB, Param::gateBType, "Type", 26),
                   &addKnob (gateB, Param::gateBDiv, "Div", 22),
                   &addKnob (gateB, Param::gateBLevel, "Level", 26) };

    // --- REGISTER -------------------------------------------------------------------
    registerKnobs = { &addKnob (shiftRegister, Param::regClock, "Clock", 26),
                      &addKnob (shiftRegister, Param::regData, "Data", 26),
                      &addKnob (shiftRegister, Param::regLoop, "Loop", 26),
                      &addKnob (shiftRegister, Param::regSlew, "Slew", 26) };
    clockDivKnob = &addKnob (shiftRegister, Param::regClockDiv, "Div", 20);
    dataDivKnob  = &addKnob (shiftRegister, Param::regDataDiv, "Div", 20);
    lengthKnob   = &addKnob (shiftRegister, Param::regLength, "Length", 26);
    dacPitchKnobs = { &addKnob (shiftRegister, Param::dacPitchTarget, "Pitch", 20),
                      &addKnob (shiftRegister, Param::dacPitchRange, "Range", 20),
                      &addKnob (shiftRegister, Param::dacPitchScale, "Scale", 20) };
    // v4 build 1: SETUP-välilehden säätimet.
    registerSetupKnobs = { &addKnob (shiftRegister, Param::regClockSrc, "Clk Src", 22),
                           &addKnob (shiftRegister, Param::regSyncDiv, "Sync", 22),
                           &addKnob (shiftRegister, Param::regDataSrc, "Data Src", 22),
                           &addKnob (shiftRegister, Param::regLoopMode, "Loop Mode", 22),
                           &addKnob (shiftRegister, Param::regMode, "Mode", 22),
                           &addKnob (shiftRegister, Param::regBitOut, "Bit", 22),
                           &addKnob (shiftRegister, Param::regBitTrig, "Bit Trig", 22) };
    for (std::size_t t = 0; t < registerTabs.size(); ++t)
    {
        auto& tab = registerTabs[t];
        tab.setButtonText (t == 0 ? "MAIN" : "SETUP");
        tab.setClickingTogglesState (true);
        tab.setRadioGroupId (0x5245);
        tab.setTooltip (t == 0 ? "Register: clock, data, loop, length, slew and DAC pitch."
                               : "Register setup: clock and data sources (gates, MIDI, DAW sync), loop mode (LOCK / XOR), "
                                 "DIGITAL / ANALOG mode and the bit output (REG BIT mod source and trigger).");
        tab.onClick = [this, t] { showRegisterTab (t == 1); };
        shiftRegister.addAndMakeVisible (tab);
    }

    for (auto& bitLed : registerBitLeds)
    {
        shiftRegister.addAndMakeVisible (bitLed);
        bitLed.setTooltip ("Register bits (8). Not changing = no sound from the DAC: try another Clock / Data or lower Loop.");
    }

    // Tietorivi (oskillaattorin taajuus) varataan heti, jotta asettelu huomioi sen.
    for (auto* knob : { registerKnobs[0], registerKnobs[1], gateAKnobs[0], gateAKnobs[1], gateBKnobs[0], gateBKnobs[1] })
        knob->setInfoText ({});

    setupSmallLabel (clockRateLabel, "");
    clockRateLabel.setJustificationType (juce::Justification::centredRight);
    clockRateLabel.setColour (juce::Label::textColourId, UiTheme::value);
    clockRateLabel.setTooltip ("Real register clock rate (rising edges of the clock oscillator, 2 s average, after FM and feedback)");
    shiftRegister.addAndMakeVisible (clockRateLabel);

    setupSmallLabel (tunerCutLabel, "");
    tunerCutLabel.setJustificationType (juce::Justification::centredRight);
    tunerCutLabel.setColour (juce::Label::textColourId, UiTheme::led);
    tunerCutLabel.setTooltip ("The Tuner filter removes most of the sound (level after vs. before the filter). "
                              "Raise Freq, move Mode towards LP, or lower Drift.");
    tunerPanel.addAndMakeVisible (tunerCutLabel);

    for (std::size_t g = 0; g < gateRateLabels.size(); ++g)
    {
        auto& label = gateRateLabels[g];
        setupSmallLabel (label, "");
        label.setJustificationType (juce::Justification::centredRight);
        label.setColour (juce::Label::textColourId, UiTheme::value);
        label.setTooltip ("Real gate output rate (rising edges, 2 s average). "
                          "A gate that never changes outputs a constant level, which the DC blocker removes.");
        (g == 0 ? gateA : gateB).addAndMakeVisible (label);
    }

    // --- FEEDBACK A / B ---------------------------------------------------------------
    const juce::StringArray sourceNames { "1", "2", "3", "4", "5", "6", "A", "B", "D" };
    const juce::StringArray destNames   { "1", "2", "3", "4", "5", "6" };

    for (std::size_t k = 0; k < feedbackUi.size(); ++k)
    {
        auto& ui = feedbackUi[k];
        ui.panel = &feedbackA;   // v3: yhteinen paneeli, valittu polku näkyy

        for (std::size_t i = 0; i < ui.sourceLeds.size(); ++i)
        {
            ui.sourceLeds[i] = ledToggles.add (new LedToggle (state, fbSourceSelectParams[k][i], sourceNames[static_cast<int> (i)]));
            ui.panel->addAndMakeVisible (ui.sourceLeds[i]);
        }
        for (std::size_t i = 0; i < ui.destLeds.size(); ++i)
        {
            ui.destLeds[i] = ledToggles.add (new LedToggle (state, fbDestSelectParams[k][i], destNames[static_cast<int> (i)]));
            ui.panel->addAndMakeVisible (ui.destLeds[i]);
        }

        setupSmallLabel (ui.sourceLabel, "SRC");
        setupSmallLabel (ui.destLabel, "DST");
        ui.panel->addAndMakeVisible (ui.sourceLabel);
        ui.panel->addAndMakeVisible (ui.destLabel);

        const bool a = (k == 0);
        ui.source = &addKnob (*ui.panel, a ? Param::fbASource : Param::fbBSource, "Source", 28);
        ui.dest   = &addKnob (*ui.panel, a ? Param::fbADest : Param::fbBDest, "Dest", 28);
        ui.amount = &addKnob (*ui.panel, a ? Param::fbAAmount : Param::fbBAmount, "Amount", 28);
        ui.logic  = &addKnob (*ui.panel, a ? Param::fbALogic : Param::fbBLogic, "Logic", 24);
    }

    showFeedback (0);
    showRegisterTab (false);

    for (auto& led : oscLeds)
        oscillators.addAndMakeVisible (led);

    // Roolimerkit (I-037) ja korostus osoittamalla.
    for (std::size_t i = 0; i < oscRoleLabels.size(); ++i)
    {
        auto& label = oscRoleLabels[i];
        label.setJustificationType (juce::Justification::centredTop);
        // Hieman näkyvämpi kuin muut pienet tekstit (I-072): tummempi väri, 10,5 pt.
        label.setColour (juce::Label::textColourId, UiTheme::text);
        label.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::plain));
        label.setMinimumHorizontalScale (0.7f);
        label.setInterceptsMouseClicks (false, false);
        oscillators.addAndMakeVisible (label);
        oscKnobs[i]->addMouseListener (this, true);
    }

    for (auto& meter : sourceMeters)
    {
        output.addAndMakeVisible (meter);
        meter.setTooltip ("Level meters: oscillator sound, logic gates and DAC (before the Tuner and Volume).");
    }

    // Solo-painikkeet: kuuntelutyökalu, ei tallennu (prosessorin liput).
    const std::array<Panel*, 4> soloPanels { &output, &gateA, &gateB, &shiftRegister };
    const juce::StringArray soloTips {
        "Solo the oscillator sound (Tap). Soloed sources play at least at 50 %, others are muted. Not saved.",
        "Solo Gate A. Soloed sources play at least at 50 %, others are muted. Not saved.",
        "Solo Gate B. Soloed sources play at least at 50 %, others are muted. Not saved.",
        "Solo the register DAC. Soloed sources play at least at 50 %, others are muted. Not saved." };
    for (std::size_t i = 0; i < soloButtons.size(); ++i)
    {
        auto& button = soloButtons[i];
        button.setButtonText ("S");
        button.setClickingTogglesState (true);
        button.setTooltip (soloTips[static_cast<int> (i)]);
        button.onClick = [this, i]
        {
            processorRef.solo[i].store (soloButtons[i].getToggleState());
        };
        soloPanels[i]->addAndMakeVisible (button);

        if (i == 0)
            continue;   // Tapille ei mutea
        auto& muteButton = muteButtons[i];
        muteButton.setButtonText ("M");
        muteButton.setClickingTogglesState (true);
        muteButton.setTooltip ("Mute " + juce::String (i == 1 ? "Gate A" : i == 2 ? "Gate B" : "the register DAC")
                               + ". Overrides Solo. Not saved.");
        muteButton.onClick = [this, i] { processorRef.mute[i].store (muteButtons[i].getToggleState()); };
        soloPanels[i]->addAndMakeVisible (muteButton);
    }

    // I-074: skannausnuppien hover-korostus (Tap, Feedback Source/Dest).
    for (int s = 0; s < 5; ++s)
        if (auto* knob = scanKnobAt (s))
            knob->addMouseListener (this, true);

    // Reitityksen korostus: modulaattoripaneelit ja kaikki nupit (moduloitu nuppi
    // -> sitä moduloivat paneelit). JUCE ei lisää samaa kuuntelijaa kahdesti.
    for (int r = 0; r < numRoutePanels; ++r)
        routePanelAt (r)->addMouseListener (this, true);
    for (auto& container : envContainers)
        container.addMouseListener (this, true);
    for (auto* knob : knobs)
        knob->addMouseListener (this, true);

    // 30 Hz: hitaiden oskillaattorien LEDit vilkkuvat sulavasti.
    startTimerHz (30);

    // v4.1: välilehdet, S ja M omannäköisiksi.
    for (auto& b : envTabButtons)         setButtonKind (b, "tab");
    for (auto& b : waveSelectButtons)     setButtonKind (b, "tab");
    for (auto& b : feedbackSelectButtons) setButtonKind (b, "tab");
    for (auto& b : outputTabs)            setButtonKind (b, "tab");
    for (auto& b : registerTabs)          setButtonKind (b, "tab");
    for (auto& b : soloButtons)           setButtonKind (b, "solo");
    for (auto& b : feedbackSoloButtons)   setButtonKind (b, "solo");
    for (auto& b : muteButtons)           setButtonKind (b, "mute");
    for (auto& b : feedbackMuteButtons)   setButtonKind (b, "mute");
    for (auto& ui : envUi)                setButtonKind (ui.mute, "mute");
}

void MainPanel::themeChanged()
{
    // Valikoiden ryhmäsävyt ovat teemasta: rakennetaan uudelleen, valinta säilyy.
    auto refill = [] (juce::ComboBox& box, auto fill)
    {
        const int id = box.getSelectedId();
        fill (box);
        box.setSelectedId (id, juce::dontSendNotification);
    };
    for (auto& ui : modUi)
    {
        refill (ui.from, fillModSourceMenu);
        refill (ui.to, fillModTargetMenu);
    }
    for (auto& ui : envUi) refill (ui.to, fillModTargetMenu);
    for (auto& ui : lfoUi) refill (ui.to, fillModTargetMenu);
}

Knob& MainPanel::addKnob (Panel& panel, Param param, const juce::String& name, int diameter)
{
    auto* knob = knobs.add (new Knob (state, param, name, diameter));
    panel.addAndMakeVisible (knob);
    knobForParam[static_cast<std::size_t> (param)] = knob;
    return *knob;
}

ChoiceSwitch& MainPanel::addSwitch (Panel& panel, Param param, const juce::StringArray& names)
{
    auto* sw = switches.add (new ChoiceSwitch (state, param, names));
    panel.addAndMakeVisible (sw);
    return *sw;
}

void MainPanel::layoutRow (juce::Rectangle<int> area, const std::vector<Knob*>& rowKnobs)
{
    // Jaetaan alue tasan nuppien kesken. Erikokoiset nupit asetetaan niin, että kiekkojen
    // alareunat ja siten arvot ja nimet ovat koko rivillä samalla korkeudella (v4.1).
    int dial = 0;
    bool info = false;
    for (auto* knob : rowKnobs)
    {
        dial = juce::jmax (dial, knob->getDialSize());
        info = info || knob->hasInfoRow();
    }
    const int rowHeight = dial + 30 + (info ? 12 : 0);
    const int top = area.getY() + juce::jmax (0, (area.getHeight() - rowHeight) / 2);
    const int slot = area.getWidth() / juce::jmax (1, static_cast<int> (rowKnobs.size()));
    for (auto* knob : rowKnobs)
    {
        const auto cell = area.removeFromLeft (slot);
        const int width = juce::jmin (slot, knob->getPreferredWidth() + 14);
        knob->setBounds (cell.getCentreX() - width / 2, top + dial - knob->getDialSize(), width, knob->getPreferredHeight());
    }
}

// =============================================================================
// Asettelu
// =============================================================================

// =============================================================================
// Help-tila (v2)
// =============================================================================

std::vector<std::pair<Panel*, const char*>> MainPanel::helpTexts()
{
    return { { &drift, PanelHelp::drift }, { &control, PanelHelp::control },
             { &oscillators, PanelHelp::oscillators }, { &midi, PanelHelp::midi },
             { &output, PanelHelp::output }, { &tunerPanel, PanelHelp::tuner },
             { &gateA, PanelHelp::gate }, { &gateB, PanelHelp::gate },
             { &shiftRegister, PanelHelp::shiftRegister },
             { &feedbackA, PanelHelp::feedback },
             { &mod1Panel, PanelHelp::mod }, { &mod2Panel, PanelHelp::mod },
             { &wavesPanel, PanelHelp::waves },
             { &envContainers[0], PanelHelp::envelope }, { &envContainers[1], PanelHelp::envelope },
             { &flexPanel, PanelHelp::automata },
             { &lfoPanels[0], PanelHelp::lfo }, { &lfoPanels[1], PanelHelp::lfo },
             { &morphPanel, PanelHelp::morph } };
}

void MainPanel::setHelpVisible (bool shouldBeVisible)
{
    helpOverlay.setVisible (shouldBeVisible);
    if (shouldBeVisible)
        helpOverlay.toFront (false);
    repaint();   // FM-nuolet ja hehkut pois / takaisin heti
}

void MainPanel::HelpOverlay::mouseDown (const juce::MouseEvent&)
{
    setVisible (false);
    if (panel.onHelpClosed)
        panel.onHelpClosed();
}

void MainPanel::HelpOverlay::paint (juce::Graphics& g)
{
    // Koko sivu hieman himmeäksi, jotta ruudut erottuvat.
    g.fillAll (UiTheme::background.withAlpha (0.35f));

    for (const auto& [target, text] : panel.helpTexts())
    {
        if (target == nullptr || ! target->isVisible())
            continue;
        const auto box = getLocalArea (target, target->getLocalBounds()).toFloat().reduced (3.0f);

        g.setColour (UiTheme::panel.withAlpha (0.95f));
        g.fillRoundedRectangle (box, UiTheme::panelRadius);
        g.setColour (UiTheme::modulation.withAlpha (0.8f));
        g.drawRoundedRectangle (box, UiTheme::panelRadius, 1.5f);

        // Otsikko (paneelin nimi) ja teksti; fontti pienenee, kunnes teksti mahtuu.
        auto area = box.reduced (10.0f, 7.0f);
        g.setColour (UiTheme::modulation.darker (0.3f));
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withKerningFactor (0.12f));
        g.drawText (target->getTitle(), area.removeFromTop (14.0f), juce::Justification::centredLeft);
        area.removeFromTop (2.0f);

        juce::AttributedString attributed;
        juce::TextLayout layout;
        for (float size = 12.5f; size >= 8.5f; size -= 0.5f)
        {
            attributed = {};
            attributed.setJustification (juce::Justification::topLeft);
            attributed.setWordWrap (juce::AttributedString::byWord);
            attributed.append (text, juce::FontOptions (size), UiTheme::title);
            layout.createLayout (attributed, area.getWidth());
            if (layout.getHeight() <= area.getHeight())
                break;
        }
        layout.draw (g, area);
    }

    // Ohje alalaitaan.
    g.setColour (UiTheme::muted);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Click anywhere to close help", getLocalBounds().removeFromBottom (14), juce::Justification::centred);
}

void MainPanel::resized()
{
    using namespace UiTheme;
    helpOverlay.setBounds (getLocalBounds());

    auto area = getLocalBounds();

    // v4.1: viisi yhtä leveää saraketta (240 + 10). Jokaisen rivin paneelit osuvat samoihin
    // reunoihin: joko sarakkeisiin (1|1|2|1) tai puolikkaisiin (1,5|1,5|1|1). Ääni kulkee
    // vasemmalta oikealle; oikea sarake on ulostulo ja soittaminen, kaksi alinta riviä modulaatio.
    constexpr int column = 240;
    constexpr int wide = (3 * column + gap) / 2;                 // 1,5 saraketta (365)
    static_assert (5 * column + 4 * gap == baseWidth - 2 * padding);
    auto take = [] (juce::Rectangle<int>& row, int width)
    {
        auto cell = row.removeFromLeft (width);
        row.removeFromLeft (gap);
        return cell;
    };

    // Rivi 1: DRIFT ja CONTROL (yhdessä 1,5) · OSCILLATORS · OUTPUT
    auto row = area.removeFromTop (topRowHeight);
    output.setBounds (row.removeFromRight (column));
    row.removeFromRight (gap);
    drift.setBounds (take (row, 150));
    control.setBounds (take (row, wide - 150 - gap));
    oscillators.setBounds (row);
    area.removeFromTop (rowGap);

    // Rivi 2: GATE A · GATE B · REGISTER · TUNER
    row = area.removeFromTop (logicRowHeight);
    gateA.setBounds (take (row, column));
    gateB.setBounds (take (row, column));
    shiftRegister.setBounds (take (row, 2 * column + gap));
    tunerPanel.setBounds (row);
    layoutRow (tunerPanel.getContentArea(), { tunerFreq, tunerReso, tunerMode, tunerDrift });
    tunerCutLabel.setBounds (tunerPanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                                       .withTrimmedTop (10).withHeight (Panel::titleHeight)
                                       .removeFromRight (110));
    tunerTypeButton->setBounds (tunerPanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                                          .withTrimmedTop (9).withHeight (Panel::titleHeight + 2)
                                          .withTrimmedLeft (60).withWidth (40));
    area.removeFromTop (rowGap);

    // Rivi 3: FEEDBACK · TRIGGER · WAVES · MIDI
    row = area.removeFromTop (feedbackRowHeight);
    feedbackA.setBounds (take (row, wide));
    flexPanel.setBounds (take (row, wide));
    wavesPanel.setBounds (take (row, column));
    midi.setBounds (row);
    area.removeFromTop (rowGap);

    // Rivit 4–5: LFO 1 · LFO 2 · MOD 1 / ENV 1|2 · ENV 3|4 · MOD 2, oikealla korkea MORPH.
    morphPanel.setBounds (area.removeFromRight (column).withHeight (2 * modulationRowHeight + rowGap));
    area.removeFromRight (gap);
    row = area.removeFromTop (modulationRowHeight);
    lfoPanels[0].setBounds (take (row, wide));
    lfoPanels[1].setBounds (take (row, wide));
    mod1Panel.setBounds (row);
    area.removeFromTop (rowGap);
    row = area.removeFromTop (modulationRowHeight);
    envContainers[0].setBounds (take (row, wide));
    envContainers[1].setBounds (take (row, wide));
    mod2Panel.setBounds (row);
    for (std::size_t e = 0; e < envPanels.size(); ++e)
        envPanels[e].setBounds (envContainers[e / 2].getBounds());

    layoutFlex();
    for (std::size_t e = 0; e < envUi.size(); ++e)
        layoutEnvelope (e);
    for (std::size_t k = 0; k < modUi.size(); ++k)
        layoutModSlot (k);
    for (std::size_t w = 0; w < waveUi.size(); ++w)
        layoutWaveBlock (w);
    for (std::size_t l = 0; l < lfoUi.size(); ++l)
        layoutLfo (l);
    layoutMorph();

    layoutDrift();
    layoutControl();
    layoutOscillators();
    layoutMidi();
    layoutOutput();
    layoutGate (gateA, gateAKnobs);
    layoutGate (gateB, gateBKnobs);
    layoutRegister();
    layoutFeedback (0);
    layoutFeedback (1);
    layoutFeedbackTitleButtons();
    // Välilehtipainikkeet envelope-konttien otsikkoriville "ENV"-tekstin perään.
    for (std::size_t c = 0; c < envContainers.size(); ++c)
    {
        auto row = envContainers[c].getLocalBounds().reduced (Panel::innerPadding, 0)
                                    .withTrimmedTop (9).withHeight (Panel::titleHeight + 2)
                                    .withTrimmedLeft (38);
        for (std::size_t e = c * 2; e < c * 2 + 2; ++e)
        {
            envTabButtons[e].setBounds (row.removeFromLeft (24));
            envTabButtons[e].setConnectedEdges (e % 2 == 0 ? juce::Button::ConnectedOnRight : juce::Button::ConnectedOnLeft);
        }
        row.removeFromLeft (5);
        for (std::size_t e = c * 2; e < c * 2 + 2; ++e)
            envTabLeds[e].setBounds (row.removeFromLeft (11).withSizeKeepingCentre (8, 8));
    }

    layoutSoloButton (0, output, 0);
    layoutSoloButton (1, gateA, 0);
    layoutSoloButton (2, gateB, 0);
    for (std::size_t g = 0; g < gateRateLabels.size(); ++g)
    {
        // Mittari otsikkorivillä mute- ja solo-painikkeiden vasemmalla puolella.
        auto& gatePanel = (g == 0 ? gateA : gateB);
        auto titleRow = gatePanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                             .withTrimmedTop (10).withHeight (Panel::titleHeight);
        titleRow.removeFromRight (22 + 4 + 22 + 8);
        gateRateLabels[g].setBounds (titleRow.removeFromRight (90));
    }
    layoutSoloButton (3, shiftRegister, 8 * 15 + 10 + 86 + 6);   // bittien ja kellomittarin vasemmalle puolelle
}

void MainPanel::setupLiveButton (juce::TextButton& button, Panel& panel)
{
    // LIVE = LEDit näyttävät todellisen skannauskohdan (MOD, envelopet, Drift); SET = nupin asetus.
    button.setButtonText ("LIVE");
    button.setClickingTogglesState (true);
    button.setToggleState (true, juce::dontSendNotification);
    button.setTooltip ("LIVE: the LEDs show where the scan really is (MOD, envelopes and Drift included). "
                       "SET: the LEDs show only the knob setting.");
    button.onClick = [&button] { button.setButtonText (button.getToggleState() ? "LIVE" : "SET"); };
    panel.addAndMakeVisible (button);
}

void MainPanel::layoutFeedbackTitleButtons()
{
    auto titleRowOf = [] (Panel& panel)
    {
        return panel.getLocalBounds().reduced (Panel::innerPadding, 0)
                    .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    };

    // Output: välilehdet otsikon perään, LIVE (TAP-välilehdellä) solo-painikkeen vasemmalle.
    auto outputRow = titleRowOf (output);
    outputRow.removeFromRight (22 + 4);
    mixModeButton->setBounds (outputRow.removeFromRight (38));   // SUM / DIFF koskee koko lähtöä
    outputRow.removeFromLeft (62);
    // Välilehdet kiinni toisissaan (segmenttiryhmä), jotta ne erottuvat SUM- ja S-painikkeista.
    outputTabs[0].setBounds (outputRow.removeFromLeft (32));
    outputTabs[1].setBounds (outputRow.removeFromLeft (52));
    outputTabs[0].setConnectedEdges (juce::Button::ConnectedOnRight);
    outputTabs[1].setConnectedEdges (juce::Button::ConnectedOnLeft);

    // Feedback: A | B otsikon perään, oikealta S, M, LIVE (valitun polun painikkeet).
    for (std::size_t k = 0; k < 2; ++k)
    {
        auto row = titleRowOf (feedbackA);
        feedbackSoloButtons[k].setBounds (row.removeFromRight (22));
        row.removeFromRight (4);
        feedbackMuteButtons[k].setBounds (row.removeFromRight (22));
        row.removeFromRight (6);
        feedbackLiveButtons[k].setBounds (row.removeFromRight (40));
    }
    {
        auto row = titleRowOf (feedbackA).withTrimmedLeft (82);
        feedbackSelectButtons[0].setBounds (row.removeFromLeft (30));
        feedbackSelectButtons[1].setBounds (row.removeFromLeft (30));
        feedbackSelectButtons[0].setConnectedEdges (juce::Button::ConnectedOnRight);
        feedbackSelectButtons[1].setConnectedEdges (juce::Button::ConnectedOnLeft);
    }
}

void MainPanel::layoutSoloButton (int index, Panel& panel, int rightInset)
{
    auto titleRow = panel.getLocalBounds().reduced (Panel::innerPadding, 0)
                         .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    titleRow.removeFromRight (rightInset);
    soloButtons[static_cast<std::size_t> (index)].setBounds (titleRow.removeFromRight (22));
    titleRow.removeFromRight (4);
    if (index > 0)
        muteButtons[static_cast<std::size_t> (index)].setBounds (titleRow.removeFromRight (22));
}

void MainPanel::layoutGate (Panel& panel, std::array<Knob*, 5>& gateKnobs)
{
    auto area = panel.getContentArea();
    layoutRow (area, { gateKnobs[0], gateKnobs[1], gateKnobs[2], gateKnobs[3], gateKnobs[4] });
}

void MainPanel::layoutRegister()
{
    // Bittien LEDit otsikkorivin oikeaan reunaan (kuten mockupissa).
    auto titleRow = shiftRegister.getLocalBounds().reduced (Panel::innerPadding, 0)
                                  .withTrimmedTop (10).withHeight (Panel::titleHeight);
    auto bitsArea = titleRow.removeFromRight (8 * 15);
    for (auto& bitLed : registerBitLeds)
        bitLed.setBounds (bitsArea.removeFromLeft (15).withSizeKeepingCentre (11, 11));
    titleRow.removeFromRight (10);
    clockRateLabel.setBounds (titleRow.removeFromRight (86));

    // Välilehdet MAIN | SETUP otsikon perään (kiinni toisissaan, kuten Outputissa).
    {
        auto tabRow = shiftRegister.getLocalBounds().reduced (Panel::innerPadding, 0)
                                    .withTrimmedTop (9).withHeight (Panel::titleHeight + 2)
                                    .withTrimmedLeft (80);   // "REGISTER"
        registerTabs[0].setBounds (tabRow.removeFromLeft (40));
        registerTabs[1].setBounds (tabRow.removeFromLeft (46));
        registerTabs[0].setConnectedEdges (juce::Button::ConnectedOnRight);
        registerTabs[1].setConnectedEdges (juce::Button::ConnectedOnLeft);
    }

    auto area = shiftRegister.getContentArea();
    // Clock | Div | Data | Div | Loop | Length | Slew – jakajat tulonsa vieressä.
    layoutRow (area, { registerKnobs[0], clockDivKnob, registerKnobs[1], dataDivKnob,
                       registerKnobs[2], lengthKnob, registerKnobs[3],
                       dacPitchKnobs[0], dacPitchKnobs[1], dacPitchKnobs[2] });
    layoutRow (area, { registerSetupKnobs[0], registerSetupKnobs[1], registerSetupKnobs[2], registerSetupKnobs[3],
                       registerSetupKnobs[4], registerSetupKnobs[5], registerSetupKnobs[6] });
}

void MainPanel::showRegisterTab (bool setup)
{
    registerSetupTab = setup;
    registerTabs[0].setToggleState (! setup, juce::dontSendNotification);
    registerTabs[1].setToggleState (setup, juce::dontSendNotification);
    for (auto* knob : { registerKnobs[0], registerKnobs[1], registerKnobs[2], registerKnobs[3],
                        clockDivKnob, dataDivKnob, lengthKnob, dacPitchKnobs[0], dacPitchKnobs[1], dacPitchKnobs[2] })
        if (knob != nullptr)
            knob->setVisible (! setup);
    for (auto* knob : registerSetupKnobs)
        if (knob != nullptr)
            knob->setVisible (setup);
}

void MainPanel::layoutFeedback (int index)
{
    auto& ui = feedbackUi[static_cast<std::size_t> (index)];
    auto area = ui.panel->getContentArea();

    // Vasemmalla LED-rivit (SRC: 9 lähdettä, DST: 6 kohdetta), oikealla nupit.
    // Tiivistetty 22.11.2026 (WAVES-paneelille tilaa).
    auto knobsArea = area.removeFromRight (168);   // v4: + Logic
    area.removeFromRight (4);

    constexpr int ledWidth = 16;
    constexpr int labelWidth = 26;

    auto sourceRow = area.removeFromTop (26);
    ui.sourceLabel.setBounds (sourceRow.removeFromLeft (labelWidth).removeFromTop (14));
    for (auto* led : ui.sourceLeds)
        led->setBounds (sourceRow.removeFromLeft (ledWidth));

    area.removeFromTop (4);
    auto destRow = area.removeFromTop (26);
    ui.destLabel.setBounds (destRow.removeFromLeft (labelWidth).removeFromTop (14));
    for (auto* led : ui.destLeds)
        led->setBounds (destRow.removeFromLeft (ledWidth));

    layoutRow (knobsArea, { ui.source, ui.dest, ui.amount, ui.logic });
}

void MainPanel::layoutDrift()
{
    auto area = drift.getContentArea();

    // Ylhäällä X/Y-näyttö (kiertorata), alla nupit vierekkäin.
    // v4: tyyppipainike otsikkoriville, näyttö matalampi, nupit kahdessa rivissä.
    driftTypeButton->setBounds (drift.getLocalBounds().reduced (Panel::innerPadding, 0)
                                     .withTrimmedTop (9).withHeight (Panel::titleHeight + 2).removeFromRight (58));
    driftScope.setBounds (area.removeFromTop (40).withSizeKeepingCentre (juce::jmin (area.getWidth(), 116), 40));
    area.removeFromTop (1);
    layoutRow (area.removeFromTop (driftAmount->getPreferredHeight()), { driftAmount, driftCycle });
    layoutRow (area.removeFromTop (driftCharacter->getPreferredHeight()), { driftCharacter, driftSpread });
}

void MainPanel::layoutControl()
{
    auto area = control.getContentArea();
    cleanRaw->setBounds (area.removeFromBottom (20));
    area.removeFromBottom (4);
    fmModeSwitch->setBounds (area.removeFromBottom (20));
    area.removeFromBottom (2);
    layoutRow (area, { tune, chaos, pulseWidthKnob });
}

// I-116 (M-52): arpoo oskillaattoriosion uusiksi. Taajuudet tasaisesti nupin
// koko alueelta (nupin käyrä huolehtii järkevästä jakaumasta), LO/HI ja
// aaltomuoto satunnaisesti, FM-syvyydet maltillisesti (enintään 3 oct / 4), jotta
// tulos ei ole aina pelkkää kohinaa. Taajuuksien ja syvyyksien pehmennys estää
// naksahdukset; kaikki muu (feedback, rekisteri, filtteri) jää ennalleen.
void MainPanel::randomiseOscillators()
{
    auto setReal = [this] (Param param, float realValue)
    {
        if (auto* p = state.getParameter (spec (param).id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (toNormalised (spec (param), realValue));
            p->endChangeGesture();
        }
    };
    auto setNormalised = [this] (Param param, float normalised)
    {
        if (auto* p = state.getParameter (spec (param).id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (normalised);
            p->endChangeGesture();
        }
    };

    for (std::size_t i = 0; i < static_cast<std::size_t> (numOscillators); ++i)
    {
        if (! isOscLocked (i))   // I-120: lukittu oskillaattori säilyy arvonnassa
        {
            setNormalised (oscFreqParams[i], oscRandom.nextFloat());
            if (oscHasRangeSwitch (i))
                setReal (oscRangeParams[i], static_cast<float> (oscRandom.nextInt (2)));
            setReal (oscWaveParams[i], static_cast<float> (oscRandom.nextInt (3)));
        }
        // Syvyys i -> i+1 kuuluu kohteen sointiin: säilyy, jos kohde on lukittu.
        if (i + 1 < static_cast<std::size_t> (numOscillators) && ! isOscLocked (i + 1))
            setReal (fmDepthParams[i], oscRandom.nextFloat() * 3.0f);
    }
}

bool MainPanel::isOscLocked (std::size_t osc) const
{
    return state.getRawParameterValue (spec (oscLockParams[osc]).id)->load() >= 0.5f;
}

// I-120: mutaatio. Taajuudet liikkuvat enintään n. 5 % nupin alueesta (painottuen pieniin
// muutoksiin) ja syvyydet enintään 0,3 oktaavia; LO/HI ja aaltomuodot pysyvät.
void MainPanel::nudgeOscillators()
{
    auto shift = [this] (Param param, float range)
    {
        if (auto* p = state.getParameter (spec (param).id))
        {
            const float d = (oscRandom.nextFloat() + oscRandom.nextFloat() - 1.0f) * range;
            p->beginChangeGesture();
            p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + d));
            p->endChangeGesture();
        }
    };
    for (std::size_t i = 0; i < static_cast<std::size_t> (numOscillators); ++i)
    {
        if (! isOscLocked (i))
            shift (oscFreqParams[i], 0.05f);
        if (i + 1 < static_cast<std::size_t> (numOscillators) && ! isOscLocked (i + 1))
        {
            // Nollassa oleva syvyys pysyy nollassa: katkaistu ketju ei ala soida itsestään.
            const auto& depth = spec (fmDepthParams[i]);
            auto* p = state.getParameter (depth.id);
            const float now = toRealValue (depth, p->getValue());
            if (now <= 0.0f)
                continue;
            const float next = juce::jlimit (0.01f, depth.maxValue, now + (oscRandom.nextFloat() + oscRandom.nextFloat() - 1.0f) * 0.3f);
            p->beginChangeGesture();
            p->setValueNotifyingHost (toNormalised (depth, next));
            p->endChangeGesture();
        }
    }
}

void MainPanel::layoutOscillators()
{
    // RESET otsikon oikealle puolelle.
    resetAllButton.setBounds (oscillators.getLocalBounds().reduced (Panel::innerPadding, 0)
                                         .withTrimmedTop (9).withHeight (Panel::titleHeight + 2)
                                         .withTrimmedLeft (110).withWidth (50));
    randomOscButton.setBounds (resetAllButton.getBounds().translated (58, 0).withWidth (40));
    nudgeOscButton.setBounds (resetAllButton.getBounds().translated (102, 0).withWidth (52));

    // Sarakkeet: Osc 1 | 1>2 | Osc 2 | 2>3 | ... | Osc 6.
    // Syvyysnupit ovat pienempiä ja hieman alempana (kuten mockupissa),
    // jolloin ketju 1 -> 6 näkyy suoraan.
    auto area = oscillators.getContentArea().withTrimmedTop (6);

    constexpr int oscColumn = 68;
    constexpr int depthColumn = 36;
    const int totalWidth = numOscillators * oscColumn + (numOscillators - 1) * depthColumn;
    auto row = area.withSizeKeepingCentre (totalWidth, area.getHeight());

    for (int i = 0; i < numOscillators; ++i)
    {
        const auto index = static_cast<std::size_t> (i);
        auto column = row.removeFromLeft (oscColumn);

        // Aktiivisuus-LED nupin yläpuolella (I-036), virityslukko sen oikealla puolella (I-091).
        auto ledRow = column.removeFromTop (12);
        oscLeds[index].setBounds (ledRow.withSizeKeepingCentre (11, 11));
        lockToggles[index]->setBounds (ledRow.withSizeKeepingCentre (12, 12).translated (22, 0));
        column.removeFromTop (2);

        auto* knob = oscKnobs[index];
        knob->setBounds (column.removeFromTop (knob->getPreferredHeight())
                               .withSizeKeepingCentre (oscColumn, knob->getPreferredHeight()));
        column.removeFromTop (3);
        // LO|HI ja aaltomuotopainike samalla rivillä (Osc 6: vain aaltomuoto, keskellä).
        auto switchRow = column.removeFromTop (16).withSizeKeepingCentre (oscColumn, 16);
        if (oscHasRangeSwitch (index))
        {
            rangeSwitches[index]->setBounds (switchRow.removeFromLeft (36));
            switchRow.removeFromLeft (3);
            waveButtons[index]->setBounds (switchRow);
        }
        else
        {
            waveButtons[index]->setBounds (switchRow.withSizeKeepingCentre (30, 16));
        }
        column.removeFromTop (3);
        oscRoleLabels[index].setBounds (column.removeFromTop (16).expanded (8, 0));

        if (i < numOscillators - 1)
        {
            auto depthArea = row.removeFromLeft (depthColumn);
            auto* depth = depthKnobs[index];
            depth->setBounds (depthArea.withTrimmedTop (50).removeFromTop (depth->getPreferredHeight())
                                       .withSizeKeepingCentre (depthColumn, depth->getPreferredHeight()));
        }
    }
}

void MainPanel::showWave (std::size_t w)
{
    // Valittu aalto näkyviin, toinen piiloon (parametrit toimivat silti).
    shownWave = w;
    for (std::size_t i = 0; i < waveUi.size(); ++i)
    {
        auto& ui = waveUi[i];
        const bool visible = i == w;
        for (juce::Component* c : { static_cast<juce::Component*> (ui.shape), static_cast<juce::Component*> (ui.skew),
                                    static_cast<juce::Component*> (&ui.display), static_cast<juce::Component*> (&ui.liveButton) })
            if (c != nullptr)
                c->setVisible (visible);
        waveSelectButtons[i].setToggleState (visible, juce::dontSendNotification);
    }
}

void MainPanel::layoutWaveBlock (std::size_t w)
{
    auto& ui = waveUi[w];
    auto area = ui.panel->getContentArea();

    // Otsikkorivin oikeaan reunaan SET/LIVE ja sen vasemmalle puolelle 1 / 2.
    auto titleRow = ui.panel->getLocalBounds().reduced (Panel::innerPadding, 0)
                              .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    ui.liveButton.setBounds (titleRow.removeFromRight (40));
    titleRow.removeFromLeft (60);
    for (auto& button : waveSelectButtons)
        button.setBounds (titleRow.removeFromLeft (30));

    // Vasemmalla Shape ja Skew, oikealla aaltomuotonäyttö.
    auto knobsArea = area.removeFromLeft (juce::jmin (area.getWidth() / 2, 120));
    layoutRow (knobsArea, { ui.shape, ui.skew });
    area.removeFromLeft (6);
    ui.display.setBounds (area.withTrimmedTop (2).withTrimmedBottom (2));
}

void MainPanel::layoutMidi()
{
    auto area = midi.getContentArea();

    // NOTE-LED otsikkorivin oikeaan reunaan.
    auto titleRow = midi.getLocalBounds().reduced (Panel::innerPadding, 0).withTrimmedTop (10).withHeight (Panel::titleHeight);
    noteLed.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));
    noteLabel.setBounds (titleRow.removeFromRight (40));
    titleRow.removeFromRight (5);
    receiverButton->setBounds (titleRow.removeFromRight (48).withSizeKeepingCentre (48, 20));

    // Vasemmalla GATE/DRONE allekkain, oikealla Attack ja Release.
    gateMode->setVertical (true);
    gateMode->setBounds (area.removeFromLeft (62).withSizeKeepingCentre (62, 40));
    area.removeFromLeft (8);
    layoutRow (area, { attack, release });
}

void MainPanel::layoutOutput()
{
    auto area = output.getContentArea();

    // Ylhäällä TAP- tai STEREO-välilehti (sama paikka), alhaalla tasot ja Volume.
    auto upper = area.removeFromTop (tap->getPreferredHeight());
    {
        auto stereoRow = upper;
        monoButton->setBounds (stereoRow.removeFromRight (52).withSizeKeepingCentre (52, 20));
        layoutRow (stereoRow, { stereoSpread, stereoCoupling });
    }
    // TAP: nuppi vasemmalla, LED-rivi sen vieressä ja LIVE rivin alla oikealla.
    tap->setBounds (upper.removeFromLeft (48));
    upper.removeFromLeft (6);
    auto ledRow = upper.removeFromTop (34).withTrimmedTop (6).withHeight (26);
    const int ledWidth = ledRow.getWidth() / static_cast<int> (tapLeds.size());
    for (auto* led : tapLeds)
        led->setBounds (ledRow.removeFromLeft (ledWidth));
    outputLiveButton.setBounds (upper.removeFromTop (18).removeFromRight (44));

    layoutRow (area.withTrimmedBottom (4), { oscLevel, logicLevel, dacLevel, volume });

    // VU-mittarit tasonuppien alle (I-038).
    const std::array<Knob*, 3> levelKnobs { oscLevel, logicLevel, dacLevel };
    for (std::size_t m = 0; m < sourceMeters.size(); ++m)
    {
        const auto knobBounds = levelKnobs[m]->getBounds();
        sourceMeters[m].setBounds (knobBounds.getCentreX() - 20, knobBounds.getBottom() + 1, 40, 4);
    }
}

// =============================================================================
// Päivitys (UI-säie, 15 kertaa sekunnissa)
// =============================================================================

void MainPanel::timerCallback()
{
    // Arvotekstit voivat riippua muista parametreista (esim. LO/HI, skannaus-
    // joukot), joten ne päivitetään säännöllisesti.
    for (auto* knob : knobs)
        knob->refreshValueText();

    const bool keys = state.getRawParameterValue (ParamIDs::receiverMode)->load() >= 0.5f;
    gateMode->setEnabled (! keys);
    gateMode->setAlpha (keys ? 0.4f : 1.0f);

    // v4 build 4: Tunerin nuppien nimet tilan mukaan.
    {
        const int type = juce::roundToInt (toRealValue (spec (Param::tunerType), state.getRawParameterValue (spec (Param::tunerType).id)->load()));
        if (type != lastTunerType)
        {
            lastTunerType = type;
            tunerFreq->setDisplayName (type == 1 ? "Tune" : "Freq");
            tunerReso->setDisplayName (type == 1 ? "Capture" : "Reso");
            tunerMode->setDisplayName (type == 1 ? "Output" : "Mode");
        }
    }

    // Elävät LEDit äänisäikeen tilasta (UiMeters).
    auto& meters = processorRef.uiMeters;

    // Oskillaattorien aktiivisuus-LEDit (I-036): hidas oskillaattori (alle
    // n. 12 Hz) vilkkuu kanttinsa tahdissa -> LFO:n rytmin näkee silmällä;
    // nopeampi palaa tasaisesti (vilkkumista ei silmällä erottaisi).
    const int highBits = meters.oscHighBits.load();
    for (std::size_t i = 0; i < oscLeds.size(); ++i)
    {
        const float hz = meters.oscFrequency[i].load();
        const bool high = ((highBits >> static_cast<int> (i)) & 1) != 0;
        oscLeds[i].setBrightness (hz < 12.0f ? (high ? 1.0f : 0.0f) : 0.75f);

        // Ketjun viiva i -> i+1 (I-035): sama sykintä kuin modulaattorin LEDillä.
        if (i + 1 < oscLeds.size())
            chainPulse[i] = hz < 12.0f ? (high ? 1.0f : 0.35f) : 0.8f;
    }

    {
        const float chaosAmount = toRealValue (spec (Param::chaos), state.getRawParameterValue (spec (Param::chaos).id)->load()) / 100.0f;
        for (std::size_t i = 0; i < chainOctaves.size(); ++i)
            chainOctaves[i] = toRealValue (spec (fmDepthParams[i]), state.getRawParameterValue (spec (fmDepthParams[i]).id)->load()) * chaosAmount;

        // Piirretään uudelleen vain oskillaattoripaneelin LED-rivi.
        repaint (oscillators.getBounds().withHeight (Panel::titleHeight + 40));
    }
    noteLed.setBrightness (meters.gate.load());
    driftScope.push (meters.driftX.load(), meters.driftY.load());

    updateClockMeter();
    updateRoles();
    syncModSlots();
    updateFlex();

    // Päällä olevat solo- ja mute-painikkeet sykkivät hitaasti (I-071), jotteivät
    // jää huomaamatta: läpinäkyvyys 0,45–1,0 n. 0,7 Hz:n tahdissa.
    const double seconds = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    const float pulse = 0.45f + 0.55f * (0.5f + 0.5f * static_cast<float> (std::cos (juce::MathConstants<double>::twoPi * 0.7 * seconds)));

    // Feedbackin S / M (I-088): tila prosessorista, sykkivät päällä ollessaan.
    for (std::size_t k = 0; k < feedbackSoloButtons.size(); ++k)
    {
        if (feedbackSoloButtons[k].getToggleState() != processorRef.feedbackSolo[k].load())
            feedbackSoloButtons[k].setToggleState (processorRef.feedbackSolo[k].load(), juce::dontSendNotification);
        if (feedbackMuteButtons[k].getToggleState() != processorRef.feedbackMute[k].load())
            feedbackMuteButtons[k].setToggleState (processorRef.feedbackMute[k].load(), juce::dontSendNotification);
        for (auto* button : { &feedbackSoloButtons[k], &feedbackMuteButtons[k] })
        {
            const float alpha = button->getToggleState() ? pulse : 1.0f;
            if (std::abs (button->getAlpha() - alpha) > 0.01f)
                button->setAlpha (alpha);
        }
    }

    for (std::size_t i = 0; i < soloButtons.size(); ++i)
    {
        if (soloButtons[i].getToggleState() != processorRef.solo[i].load())
            soloButtons[i].setToggleState (processorRef.solo[i].load(), juce::dontSendNotification);
        if (muteButtons[i].getToggleState() != processorRef.mute[i].load())
            muteButtons[i].setToggleState (processorRef.mute[i].load(), juce::dontSendNotification);

        for (auto* button : { &soloButtons[i], &muteButtons[i] })
        {
            const float alpha = button->getToggleState() ? pulse : 1.0f;
            if (std::abs (button->getAlpha() - alpha) > 0.01f)
                button->setAlpha (alpha);
        }
    }

    // Valitun oskillaattorin todellinen taajuus Clock/Data- ja porttien tulonuppien alle.
    auto showOscFrequency = [this, &meters] (Knob* knob, Param choice)
    {
        const int osc = juce::jlimit (0, 5, juce::roundToInt (toRealValue (spec (choice),
                                          state.getRawParameterValue (spec (choice).id)->load())));
        knob->setInfoText (formatFrequency (meters.oscFrequency[static_cast<std::size_t> (osc)].load()));
    };
    showOscFrequency (registerKnobs[0], Param::regClock);
    showOscFrequency (registerKnobs[1], Param::regData);
    showOscFrequency (gateAKnobs[0], Param::gateAIn1);
    showOscFrequency (gateAKnobs[1], Param::gateAIn2);
    showOscFrequency (gateBKnobs[0], Param::gateBIn1);
    showOscFrequency (gateBKnobs[1], Param::gateBIn2);

    // VU-mittarit (I-038).
    for (int m = 0; m < 3; ++m)
        sourceMeters[static_cast<std::size_t> (m)].update (meters.takeSourcePeak (m), 1.0f / 30.0f);

    // Rekisterin bitit: vasemmalla vanhin (bitti 7), oikealla uusin (bitti 0)
    // -> uudet bitit tulevat oikealta ja liukuvat vasemmalle.
    // Length: käyttämättömät (vasemmanpuoleiset) bitit himmeinä.
    const int bits = meters.registerBits.load();
    const int length = 2 + juce::jlimit (0, 6, juce::roundToInt (toRealValue (spec (Param::regLength),
                           state.getRawParameterValue (spec (Param::regLength).id)->load())));
    for (int i = 0; i < 8; ++i)
    {
        auto& bitLed = registerBitLeds[static_cast<std::size_t> (i)];
        bitLed.setBrightness (((bits >> (7 - i)) & 1) != 0 ? 1.0f : 0.0f);
        bitLed.setAlpha (7 - i < length ? 1.0f : 0.3f);
    }

    // Tap: infraääni-oskillaattorit (perustaajuus < 20 Hz) ohitetaan moottorissa
    // (I-030) -> LED katkoviivaisena ja painot lasketaan ilman niitä.
    const float tuneMultiplier = std::exp2 (toRealValue (spec (Param::tune),
                                            state.getRawParameterValue (spec (Param::tune).id)->load()) / 12.0f);
    std::vector<bool> tapSelected;
    std::vector<bool> oscAudible (static_cast<std::size_t> (numOscillators), true);
    for (std::size_t i = 0; i < tapSelectParams.size(); ++i)
    {
        bool selected = state.getRawParameterValue (spec (tapSelectParams[i]).id)->load() >= 0.5f;

        if (i < oscFreqParams.size())
        {
            const auto& freqSpec = spec (oscFreqParams[i]);
            const bool lowRange = oscHasRangeSwitch (i)
                                  && toRealValue (spec (oscRangeParams[i]),
                                               state.getRawParameterValue (spec (oscRangeParams[i]).id)->load()) < 0.5f;
            const float hz = toRealValue (activeSpec (freqSpec, lowRange),
                                          state.getRawParameterValue (freqSpec.id)->load()) * tuneMultiplier;
            // Todellinen taajuus (FM, takaisinkytkentä, Tune, Drift) nupin alle vain,
            // kun se poikkeaa nupin arvosta (yli n. 1 %) -> näkee, mitä jokin liikuttaa.
            const float realHz = meters.oscFrequency[i].load();
            const float knobHz = hz / tuneMultiplier;
            const bool moved = realHz > 0.0f && knobHz > 0.0f && std::abs (std::log2 (realHz / knobHz)) > 0.015f;
            oscKnobs[i]->setInfoText (moved ? "now " + formatFrequency (realHz) : juce::String());

            // Sama alaraja kuin moottorissa (HI >= 50 Hz, LO >= 0,05 Hz).
            const bool audible = juce::jmax (hz, lowRange ? 0.05f : 50.0f) >= 20.0f;
            oscAudible[i] = audible;

            // LO-oskillaattori näyttää modulaattorilta (I-034): sininen rengas + "LFO".
            const juce::String oscName = "OSC " + juce::String (static_cast<int> (i) + 1);
            oscKnobs[i]->setRole (lowRange ? UiTheme::lfo : UiTheme::accent,
                                  lowRange ? oscName + " LFO" : oscName);

            tapLeds[i]->setUnavailable (! audible,
                                        "OSC " + juce::String (static_cast<int> (i) + 1)
                                        + " is below 20 Hz (infrasonic) - skipped by Tap and ALL");
            selected = selected && audible;
        }
        tapSelected.push_back (selected);
    }
    const auto tapWeights = computeScanWeights (
        toRealValue (spec (Param::tap), state.getRawParameterValue (spec (Param::tap).id)->load()) / 100.0f,
        tapSelected);
    // LIVE (I-089): LEDit todellisesta paikasta; kuuluvuusanalyysi käyttää asetusta.
    const auto tapLedWeights = outputLiveButton.getToggleState()
        ? computeScanWeights (processorRef.uiMeters.scanPosition[0].load(), tapSelected)
        : tapWeights;
    for (std::size_t i = 0; i < tapLeds.size(); ++i)
        tapLeds[i]->setScanBrightness (tapLedWeights[i]);

    updateAudibility (tapWeights, oscAudible);

    // Takaisinkytkentöjen LEDit: kirkkaus = skannauskohdan paino (kuten moottorissa).
    std::array<std::vector<float>, 4> feedbackWeights;
    for (std::size_t k = 0; k < feedbackUi.size(); ++k)
    {
        auto& ui = feedbackUi[k];
        const bool a = (k == 0);
        const bool live = feedbackLiveButtons[k].getToggleState();
        auto livePosition = [this, live] (int s) { return live ? processorRef.uiMeters.scanPosition[static_cast<std::size_t> (s)].load() : -1.0f; };
        feedbackWeights[k * 2]     = updateScanLeds (livePosition (1 + 2 * static_cast<int> (k)),
                                                     a ? Param::fbASource : Param::fbBSource, fbSourceSelectParams[k], ui.sourceLeds);
        feedbackWeights[k * 2 + 1] = updateScanLeds (livePosition (2 + 2 * static_cast<int> (k)),
                                                     a ? Param::fbADest : Param::fbBDest, fbDestSelectParams[k], ui.destLeds);
    }

    updateScanGlow (tapWeights, tapSelected, feedbackWeights);
}

void MainPanel::updateScanGlow (const std::vector<float>& tapWeights, const std::vector<bool>& tapSelected,
                                const std::array<std::vector<float>, 4>& feedbackWeights)
{
    // Mikä skannausnuppi muuttui viimeksi? (Ensimmäinen kierros vain tallentaa arvot.)
    const std::array<Param, 5> scanParams { Param::tap, Param::fbASource, Param::fbADest,
                                            Param::fbBSource, Param::fbBDest };
    const double now = juce::Time::getMillisecondCounterHiRes();
    for (std::size_t i = 0; i < scanParams.size(); ++i)
    {
        const float v = state.getRawParameterValue (spec (scanParams[i]).id)->load();
        if (scanLastValues[i] >= 0.0f && std::abs (v - scanLastValues[i]) > 1.0e-6f)
        {
            activeScanGlow = static_cast<int> (i);
            scanGlowChangedMs = now;
        }
        scanLastValues[i] = v;
    }

    // Hiiri skannausnupin päällä (I-074): hehku pysyy täytenä niin kauan.
    if (hoveredScanKnob >= 0)
    {
        activeScanGlow = hoveredScanKnob;
        scanGlowChangedMs = now;
    }
    // Reitityksen korostus: hiiri modulaattoripaneelin tai moduloidun nupin päällä.
    else if (hoveredRoutePanel >= 0)
    {
        activeScanGlow = routeGlowBase + hoveredRoutePanel;
        scanGlowChangedMs = now;
    }
    else if (hoveredKnobParam != Param::count && isKnobModulated (hoveredKnobParam))
    {
        activeScanGlow = routeKnobGlow;
        scanGlowChangedMs = now;
    }

    // Valintanupit (I-093): kohdeoskillaattori tai kohdenuppi hehkuu samalla tavalla.
    for (std::size_t i = 0; i < choiceGlowParams.size(); ++i)
    {
        const float v = state.getRawParameterValue (spec (choiceGlowParams[i]).id)->load();
        if (choiceLastValues[i] >= 0.0f && std::abs (v - choiceLastValues[i]) > 1.0e-6f)
        {
            activeScanGlow = choiceGlowBase + static_cast<int> (i);
            scanGlowChangedMs = now;
        }
        choiceLastValues[i] = v;
    }

    // Hehku pysyy täytenä 0,8 s viimeisestä muutoksesta ja häipyy sitten 0,6 s:ssa.
    const double sinceChange = now - scanGlowChangedMs;
    const float previousFade = scanGlowFade;
    scanGlowFade = activeScanGlow < 0 ? 0.0f
                 : static_cast<float> (juce::jlimit (0.0, 1.0, 1.0 - (sinceChange - 800.0) / 600.0));

    std::vector<juce::Component*> dirty;
    for (const auto& [target, weight] : scanGlowTargets)
        dirty.push_back (target);

    scanGlowTargets.clear();
    if (scanGlowFade > 0.0f)
    {
        auto add = [this] (juce::Component* c, float w) { if (c != nullptr && w > 0.01f) scanGlowTargets.emplace_back (visibleTarget (c), w); };

        if (activeScanGlow >= routeGlowBase)
        {
            addRouteGlowTargets ([&add] (juce::Component* c) { add (c, 1.0f); });
        }
        else if (activeScanGlow >= choiceGlowBase)
        {
            const Param param = choiceGlowParams[static_cast<std::size_t> (activeScanGlow - choiceGlowBase)];
            const int choice = juce::roundToInt (toRealValue (spec (param), state.getRawParameterValue (spec (param).id)->load()));
            auto oscKnob = [this] (int osc) -> juce::Component*
            {
                return (osc >= 0 && osc < numOscillators) ? oscKnobs[static_cast<std::size_t> (osc)] : nullptr;
            };

            if (param == Param::dacPitchTarget)
            {
                // 0 = OFF, 1–6 = oskillaattori, 7 = ALL.
                for (int osc = 0; osc < numOscillators; ++osc)
                    if (choice == osc + 1 || choice == numOscillators + 1)
                        add (oscKnob (osc), 1.0f);
            }
            else if (param == Param::mod1To || param == Param::mod2To
                     || param == Param::env1Target || param == Param::env2Target
                     || param == Param::env3Target || param == Param::env4Target
                     || param == Param::lfo1Target || param == Param::lfo2Target)
            {
                // Kohteen nuppi (jos sillä on nuppi pääsivulla).
                const Param target = modTargetParam (choice);
                if (target == Param::fmMode)
                    add (fmModeSwitch, 1.0f);
                else if (target != Param::count)
                    add (knobForParam[static_cast<std::size_t> (target)], 1.0f);
            }
            else
            {
                add (oscKnob (choice), 1.0f);   // OSC 1–6 -valinta
            }
        }
        else if (activeScanGlow == 0)
        {
            // Tap: oskillaattorit painonsa mukaan; ALL jakautuu tasaisesti kuultaville.
            const float all = tapWeights[static_cast<std::size_t> (numOscillators)];
            for (std::size_t i = 0; i < oscKnobs.size(); ++i)
                add (oscKnobs[i], juce::jmax (tapWeights[i], tapSelected[i] ? all : 0.0f));
        }
        else
        {
            const auto& weights = feedbackWeights[static_cast<std::size_t> (activeScanGlow - 1)];
            for (std::size_t i = 0; i < oscKnobs.size(); ++i)
                add (oscKnobs[i], weights[i]);

            // Lähteenä myös portit ja DAC -> koko paneeli hehkuu.
            const bool isSource = (activeScanGlow == 1 || activeScanGlow == 3);
            if (isSource)
            {
                add (&gateA, weights[6]);
                add (&gateB, weights[7]);
                add (&shiftRegister, weights[8]);
            }
        }
    }
    else if (previousFade <= 0.0f)
    {
        activeScanGlow = -1;
        return;   // ei mitään piirrettävää eikä poistettavaa
    }

    for (const auto& [target, weight] : scanGlowTargets)
        dirty.push_back (target);
    repaintOverlay (dirty, 6);
}

juce::Rectangle<int> MainPanel::overlayArea (const juce::Component* target, int margin) const
{
    return getLocalArea (target, target->getLocalBounds()).expanded (margin);
}

void MainPanel::repaintOverlay (const std::vector<juce::Component*>& components, int margin)
{
    // Kunkin kohteen alue erikseen (JUCE yhdistää alueet itse).
    for (auto* c : components)
        if (c != nullptr)
            repaint (overlayArea (c, margin));
}

void MainPanel::layoutFlex()
{
    // Otsikkorivin oikeaan reunaan LED, SEED ja STEP.
    auto titleRow = flexPanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                             .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    flexLed.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));
    titleRow.removeFromRight (4);
    flexSeedButton.setBounds (titleRow.removeFromRight (38));
    titleRow.removeFromRight (3);
    flexStepButton.setBounds (titleRow.removeFromRight (38));

    // v4: moodipainike otsikon perään.
    {
        auto modeRow = flexPanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                                .withTrimmedTop (9).withHeight (Panel::titleHeight + 2).withTrimmedLeft (66);
        trigModeButton->setBounds (modeRow.removeFromLeft (78));
    }

    // Ylhäällä solurivi, alla moodin mukaiset nupit.
    auto area = flexPanel.getContentArea();
    flexCells.setBounds (area.removeFromTop (12));
    area.removeFromTop (2);

    const int mode = lastTrigMode < 0 ? 0 : lastTrigMode;
    const int clockSource = lastTrigClockSrc < 0 ? 0 : lastTrigClockSrc;
    std::vector<Knob*> row;
    if (mode == trigModeCompare)
    {
        row = { compareKnobs[0], compareKnobs[1], compareKnobs[2], compareKnobs[3] };
    }
    else
    {
        row.push_back (trigClockSrcKnob);
        if (clockSource == trigClockOsc)  row.push_back (flexKnobs[1]);
        if (clockSource == trigClockSync) row.push_back (trigSyncKnob);
        row.push_back (flexKnobs[2]);
        if (mode == trigModeAutomata) row.push_back (flexKnobs[0]);
        if (mode == trigModeEuclid)   row.insert (row.end(), euclidKnobs.begin(), euclidKnobs.end());
        if (mode == trigModeChance)   row.push_back (chanceKnob);
    }
    row.push_back (flexKnobs[3]);

    layoutRow (area, row);
}

void MainPanel::updateTriggerModeUi (int mode, int clockSource)
{
    lastTrigMode = mode;
    lastTrigClockSrc = clockSource;
    const bool clocked = mode != trigModeCompare;
    flexKnobs[0]->setVisible (mode == trigModeAutomata);
    flexKnobs[1]->setVisible (clocked && clockSource == trigClockOsc);
    flexKnobs[2]->setVisible (clocked);
    trigClockSrcKnob->setVisible (clocked);
    trigSyncKnob->setVisible (clocked && clockSource == trigClockSync);
    for (auto* k : compareKnobs) k->setVisible (mode == trigModeCompare);
    for (auto* k : euclidKnobs)  k->setVisible (mode == trigModeEuclid);
    chanceKnob->setVisible (mode == trigModeChance);

    static const char* const cellTips[] {
        "Cellular automaton: 16 cells, a new generation on every clock step (Rule). "
        "Left-click a cell to choose Tap 1 (orange): when it is alive, Trig fires. "
        "With Trig = ENV 1+2 or ENV 3+4, right-click a cell to give the second envelope its own Tap 2 (blue); "
        "right-click it again to link it back to Tap 1.",
        "COMPARE: the source level as a bar (-1 left ... +1 right).",
        "LIFE: the two middle rows of the 8 x 8 grid. A dead, frozen or blinking grid is reseeded.",
        "EUCLID: the rhythm pattern (lit = hit); the highlighted cell is the current step.",
        "CHANCE: the last 16 decisions (lit = A, dark = B), newest on the right."
    };
    flexCells.setTooltip (cellTips[juce::jlimit (0, 4, mode)]);
    layoutFlex();
}

void MainPanel::updateFlex()
{
    // Solut, Tap-solu ja triggerin välähdys (n. 100 ms).
    const auto triggers = processorRef.uiMeters.flexTriggers.load();
    if (triggers != lastFlexTriggers)
    {
        lastFlexTriggers = triggers;
        flexFlashFrames = 3;
    }
    else if (flexFlashFrames > 0)
    {
        --flexFlashFrames;
    }

    const int tapCell = juce::roundToInt (toRealValue (spec (Param::flexTap),
                                                   state.getRawParameterValue (spec (Param::flexTap).id)->load())) - 1;
    // Tap 2 näytetään vain parikohteissa (ENV 1+2, ENV 3+4) ja kun sillä on oma solu (ei LINK).
    const int trigTarget = juce::roundToInt (toRealValue (spec (Param::trigDest),
                                                       state.getRawParameterValue (spec (Param::trigDest).id)->load()));
    const int tap2Value = juce::roundToInt (toRealValue (spec (Param::flexTap2),
                                                      state.getRawParameterValue (spec (Param::flexTap2).id)->load()));
    const bool pair = trigTarget == trigEnv12 || trigTarget == trigEnv34;
    const int tap2Cell = (pair && tap2Value > 0) ? tap2Value - 1 : -1;
    // v4: moodi ja kellolähde -> näkyvät nupit.
    const int mode = juce::jlimit (0, static_cast<int> (trigModeChance), juce::roundToInt (toRealValue (spec (Param::trigMode),
                                       state.getRawParameterValue (spec (Param::trigMode).id)->load())));
    const int clockSource = juce::roundToInt (toRealValue (spec (Param::trigClockSrc),
                                              state.getRawParameterValue (spec (Param::trigClockSrc).id)->load()));
    if (mode != lastTrigMode || clockSource != lastTrigClockSrc)
        updateTriggerModeUi (mode, clockSource);

    // Tap-solut vain AUTOMATAssa; EUCLIDissa korostetaan nykyinen askel.
    if (mode == trigModeAutomata)
        flexCells.setState (processorRef.uiMeters.flexCells.load(), tapCell, tap2Cell, flexFlashFrames > 0);
    else
        flexCells.setState (processorRef.uiMeters.flexCells.load(), mode == trigModeEuclid ? processorRef.uiMeters.trigStep.load() : -1,
                            -1, flexFlashFrames > 0);
    flexLed.setBrightness (flexFlashFrames > 0 ? 1.0f : 0.0f);

    // Himmeä, jos triggeri ei ohjaa mitään eikä FLEX ole MOD-lähteenä.
    bool usedAsSource = false;
    for (const auto& slot : modSlotParams)
        usedAsSource = usedAsSource || juce::roundToInt (toRealValue (spec (slot.from),
                                           state.getRawParameterValue (spec (slot.from).id)->load())) == modFlex;
    // v3: AUTOMATA voi myös kellottaa LFO:n STEPS-sekvensseriä.
    for (std::size_t l = 0; l < lfoParams.size(); ++l)
    {
        auto real = [this] (Param p) { return juce::roundToInt (toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load())); };
        usedAsSource = usedAsSource || (real (lfoParams[l].mode) == lfoSteps && real (lfoParams[l].clock) == lfoClockAutomata);
    }
    const bool trigOff = trigTarget == 0;
    flexPanel.setInactive (trigOff && ! usedAsSource,
                           "TRIGGER does nothing yet: set Trig (envelopes or RESET), use it as a MOD source (AUTOMATA) "
                           "or as the clock of an LFO in STEPS mode.");
}

void MainPanel::showOutputTab (bool stereo)
{
    outputStereoTab = stereo;
    outputTabs[0].setToggleState (! stereo, juce::dontSendNotification);
    outputTabs[1].setToggleState (stereo, juce::dontSendNotification);

    for (juce::Component* c : { static_cast<juce::Component*> (tap), static_cast<juce::Component*> (&outputLiveButton) })
        if (c != nullptr)
            c->setVisible (! stereo);
    for (auto* led : tapLeds)
        if (led != nullptr)
            led->setVisible (! stereo);
    for (juce::Component* c : { static_cast<juce::Component*> (stereoSpread), static_cast<juce::Component*> (stereoCoupling),
                                static_cast<juce::Component*> (monoButton) })
        if (c != nullptr)
            c->setVisible (stereo);
}

void MainPanel::updateWaveUsage()
{
    // Mitkä aallot ovat jonkin oskillaattorin valintana (SQR = 0, W1 = 1, W2 = 2).
    std::array<bool, numWaveBlocks> used {};
    for (auto p : oscWaveParams)
    {
        const int wave = juce::roundToInt (toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load()));
        if (wave >= 1 && wave <= numWaveBlocks)
            used[static_cast<std::size_t> (wave - 1)] = true;
    }

    const bool any = std::any_of (used.begin(), used.end(), [] (bool u) { return u; });
    wavesPanel.setInactive (! any, "No oscillator plays W1 or W2: set an oscillator's SQR button to W1 or W2.");
    bool anySquare = false;
    for (auto p : oscWaveParams)
        anySquare = anySquare || juce::roundToInt (toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load())) == 0;
    if (pulseWidthKnob != nullptr)
        pulseWidthKnob->setInactive (! anySquare, "No oscillator plays SQR: Width has no effect.");
    for (std::size_t w = 0; w < waveSelectButtons.size(); ++w)
        setTabDot (waveSelectButtons[w], used[w]);

    // Jos vain toinen on käytössä: käyttämättömän valintanappi ja nupit himmeinä.
    for (std::size_t w = 0; w < waveUi.size(); ++w)
    {
        const float alpha = (! any || used[w]) ? 1.0f : Hints::dimAlpha (0.4f);
        waveSelectButtons[w].setAlpha (alpha);
        auto& ui = waveUi[w];
        for (juce::Component* c : { static_cast<juce::Component*> (ui.shape), static_cast<juce::Component*> (ui.skew),
                                    static_cast<juce::Component*> (&ui.display) })
            if (c != nullptr)   // konstruktorissa nupit eivät ole vielä olemassa (syncModSlots)
                c->setAlpha (alpha);
    }
}

std::vector<float> MainPanel::updateScanLeds (float livePosition, Param positionParam, std::span<const Param> selectParams,
                                              std::span<LedToggle* const> leds)
{
    std::vector<bool> selected;
    for (auto p : selectParams)
        selected.push_back (state.getRawParameterValue (spec (p).id)->load() >= 0.5f);

    const float normalised = state.getRawParameterValue (spec (positionParam).id)->load();
    const float position = livePosition >= 0.0f ? livePosition : toRealValue (spec (positionParam), normalised) / 100.0f;
    const auto weights = computeScanWeights (position, selected);

    for (std::size_t i = 0; i < leds.size(); ++i)
        leds[i]->setScanBrightness (weights[i]);
    return weights;
}

// =============================================================================
// "Kuuluuko tämä?" -analyysi (I-023)
// =============================================================================

void MainPanel::updateAudibility (const std::vector<float>& tapWeights, const std::vector<bool>& oscAudible)
{
    constexpr float tiny = 0.001f;

    // Parametrin todellinen arvo (Hz, %, oktaavia...).
    auto value = [this] (Param p)
    {
        return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
    };
    auto index = [&value] (Param p) { return juce::jlimit (0, 5, juce::roundToInt (value (p))); };

    const float chaosAmount = value (Param::chaos) / 100.0f;

    // Drift siirtää takaisinkytkentöjen skannauskohtia enintään ±25 % × Amount
    // (AudioEngine::driftMaxScan). Tutkitaan koko tämä alue.
    const float driftReach = 0.25f * value (Param::driftAmount) / 100.0f;

    // --- 1. Suoraan kuuluvat ---------------------------------------------------
    std::array<bool, numOscillators> osc {};

    // Solo: vain soolatut kuuluvat suoraan (vähintään 50 %:n tasolla).
    const bool anySolo = processorRef.isAnySolo();
    auto soloed = [this] (int s) { return processorRef.solo[static_cast<std::size_t> (s)].load(); };

    const bool oscLevelOn = anySolo ? soloed (AvaruusradioProcessor::soloTap) : value (Param::oscLevel) > tiny;
    const bool allTapped = tapWeights[static_cast<std::size_t> (numOscillators)] > tiny;
    for (std::size_t i = 0; i < osc.size(); ++i)
        osc[i] = oscLevelOn && (tapWeights[i] > tiny || (allTapped && oscAudible[i]));

    const bool logicOn = value (Param::logicLevel) > tiny;
    // Portti kuuluu suoraan vain, jos sen lähtö myös vaihtuu (vakiolähtö = DC, poistetaan).
    // v4.1: myös portin oman tason pitää olla auki.
    std::array<bool, 2> gate { (anySolo ? soloed (AvaruusradioProcessor::soloGateA) : logicOn && value (Param::gateALevel) > tiny) && gateChanging[0],
                               (anySolo ? soloed (AvaruusradioProcessor::soloGateB) : logicOn && value (Param::gateBLevel) > tiny) && gateChanging[1] };
    bool dac = anySolo ? soloed (AvaruusradioProcessor::soloDac) : value (Param::dacLevel) > tiny;
    gate[0] = gate[0] && ! processorRef.mute[AvaruusradioProcessor::soloGateA].load();
    gate[1] = gate[1] && ! processorRef.mute[AvaruusradioProcessor::soloGateB].load();
    dac = dac && ! processorRef.mute[AvaruusradioProcessor::soloDac].load();

    // v4 build 1: rekisteri on käytössä myös bittilähdön kautta (REG BIT -MOD-lähde tai Bit Trig).
    auto rawChoice = [&value] (Param p) { return juce::roundToInt (value (p)); };
    const bool registerBitUsed = rawChoice (Param::regBitTrig) > 0
                                 || rawChoice (Param::mod1From) == modRegBit || rawChoice (Param::mod2From) == modRegBit;
    const int registerClockSource = rawChoice (Param::regClockSrc);
    const int registerDataSource  = rawChoice (Param::regDataSrc);

    // Takaisinkytkentöjen painot. Jos Drift liikuttaa skannauskohtaa, otetaan
    // mukaan kaikki kohdat, jotka voivat saada painoa Driftin ulottuvilla
    // (näytteet välillä paikka ± driftReach), jottei mitään himmennetä väärin.
    struct FeedbackInfo { bool active; std::vector<float> source, dest; };
    std::array<FeedbackInfo, 2> fb;
    for (std::size_t k = 0; k < fb.size(); ++k)
    {
        const bool a = (k == 0);
        auto weights = [&] (Param position, std::span<const Param> selectParams)
        {
            std::vector<bool> selected;
            for (auto p : selectParams)
                selected.push_back (value (p) >= 0.5f);

            const float centre = value (position) / 100.0f;
            auto w = computeScanWeights (centre, selected);

            if (driftReach > tiny)
            {
                constexpr int samples = 16;
                for (int n = 0; n <= samples; ++n)
                {
                    const float pos = centre + driftReach * (2.0f * static_cast<float> (n) / samples - 1.0f);
                    const auto wn = computeScanWeights (pos, selected);
                    for (std::size_t i = 0; i < w.size(); ++i)
                        w[i] = juce::jmax (w[i], wn[i]);
                }
            }
            return w;
        };

        // Mute/solo (I-088) kytkee polun pois kuten äänessäkin -> kaavio näyttää sen.
        fb[k].active = processorRef.isFeedbackActive (k)
                       && value (a ? Param::fbAAmount : Param::fbBAmount) * chaosAmount > tiny;
        fb[k].source = weights (a ? Param::fbASource : Param::fbBSource, fbSourceSelectParams[k]);
        fb[k].dest   = weights (a ? Param::fbADest : Param::fbBDest, fbDestSelectParams[k]);
    }

    // --- 2. Epäsuorat reitit: toistetaan, kunnes mitään uutta ei löydy ---------
    for (int round = 0; round < 12; ++round)
    {
        bool changed = false;
        auto mark = [&changed] (bool& flag) { if (! flag) { flag = true; changed = true; } };

        // FM-ketju: oskillaattori i vaikuttaa, jos se moduloi kuuluvaa i+1:tä.
        for (std::size_t i = 0; i + 1 < osc.size(); ++i)
            if (osc[i + 1] && value (fmDepthParams[i]) * chaosAmount > tiny)
                mark (osc[i]);

        // Kuuluvien porttien tulot.
        const std::array<std::pair<Param, Param>, 2> gateInputs {{
            { Param::gateAIn1, Param::gateAIn2 }, { Param::gateBIn1, Param::gateBIn2 } }};
        for (std::size_t g = 0; g < gate.size(); ++g)
            if (gate[g])
            {
                mark (osc[static_cast<std::size_t> (index (gateInputs[g].first))]);
                mark (osc[static_cast<std::size_t> (index (gateInputs[g].second))]);
            }

        // Kuuluvan DAC:n kello ja data.
        // v4: lähde voi olla myös portti (tai MIDI / SYNC, jolloin oskillaattoria ei tarvita).
        if (dac || registerBitUsed)
        {
            if (registerClockSource == regClockOsc)        mark (osc[static_cast<std::size_t> (index (Param::regClock))]);
            else if (registerClockSource == regClockGateA) mark (gate[0]);
            else if (registerClockSource == regClockGateB) mark (gate[1]);
            if (registerDataSource == 0)      mark (osc[static_cast<std::size_t> (index (Param::regData))]);
            else if (registerDataSource == 1) mark (gate[0]);
            else                              mark (gate[1]);
        }

        // Takaisinkytkentä: jos jokin kohde kuuluu, kaikki käytetyt lähteet vaikuttavat.
        for (const auto& f : fb)
        {
            if (! f.active)
                continue;

            bool reachesHeard = false;
            for (std::size_t j = 0; j < f.dest.size(); ++j)
                reachesHeard = reachesHeard || (f.dest[j] > tiny && osc[j]);

            if (reachesHeard)
                for (std::size_t s = 0; s < f.source.size(); ++s)
                    if (f.source[s] > tiny)
                    {
                        if (s < 6)       mark (osc[s]);
                        else if (s == 6) mark (gate[0]);
                        else if (s == 7) mark (gate[1]);
                        else             mark (dac);
                    }
        }

        if (! changed)
            break;
    }

    // --- 3. Himmennys ja syyt ----------------------------------------------------
    for (std::size_t g = 0; g < gate.size(); ++g)
    {
        const juce::String name = g == 0 ? "Gate A" : "Gate B";
        (g == 0 ? gateA : gateB).setInactive (! gate[g], ! gateChanging[g]
            ? name + " is not heard: its output has not changed for 2 s (a constant level is removed by the DC blocker). "
                     "Try other inputs or another type."
            : name + " is not heard: its Level or the Logic level is 0 and " + name + " is not used by a feedback path that reaches the output.");
    }

    // Rekisteri "jumissa": bitit eivät ole muuttuneet kahteen sekuntiin.
    const int bits = processorRef.uiMeters.registerBits.load();
    const auto now = juce::Time::getMillisecondCounter();
    if (bits != lastRegisterBits)
    {
        lastRegisterBits = bits;
        lastRegisterChangeMs = now;
    }
    // DAC → Pitch (I-084): rekisteri kuuluu myös virityksen kautta.
    const bool dacPitch = value (Param::dacPitchTarget) > 0.5f;
    const bool registerStuck = (dac || dacPitch) && (now - lastRegisterChangeMs) > 2000;

    if (! dac && ! dacPitch && ! registerBitUsed)
        shiftRegister.setInactive (true, "The DAC is not heard: DAC level is 0, DAC Pitch is OFF and the DAC is not used by a feedback path that reaches the output.");
    else if (registerSlow && ! dacPitch)
        shiftRegister.setInactive (true, "The register steps slower than 50 Hz, so the DAC is not sent to the mix (it would only click). "
                                         "Use DAC Pitch or MOD, or make the clock faster.");
    else if (registerStuck)
        shiftRegister.setInactive (true, index (Param::regClock) == index (Param::regData)
                                         && registerClockSource == regClockOsc && registerDataSource == 0
            ? "Register bits are not changing: Clock and Data are the same oscillator (the new bit is always 1)."
            : "Register bits are not changing: try another Clock / Data pair (Data may be too slow, or a multiple of the Clock).");
    else
        shiftRegister.setInactive (false);

    for (std::size_t i = 0; i < osc.size(); ++i)
    {
        const juce::String reason = "OSC " + juce::String (static_cast<int> (i) + 1)
            + " does not reach the output: not tapped, and no audible path through FM, gates, register or feedback.";
        oscKnobs[i]->setInactive (! osc[i], reason);
        oscLeds[i].setAlpha (osc[i] ? 1.0f : Hints::dimAlpha());
        rangeSwitches[i]->setAlpha (osc[i] ? 1.0f : Hints::dimAlpha());
        waveButtons[i]->setAlpha (osc[i] ? 1.0f : Hints::dimAlpha());

        if (i + 1 < osc.size())
            depthKnobs[i]->setInactive (! osc[i + 1],
                "No effect: OSC " + juce::String (static_cast<int> (i) + 2) + " does not reach the output.");

        // Takaisinkytkennän kohde-LED: kohteen moduloinnilla ei ole vaikutusta,
        // jos oskillaattori ei itse vaikuta kuuluvaan ääneen.
        for (auto& ui : feedbackUi)
        {
            ui.destLeds[i]->setAlpha (osc[i] ? 1.0f : Hints::dimAlpha());
            ui.destLeds[i]->setStatusText (osc[i] ? juce::String()
                : "OSC " + juce::String (static_cast<int> (i) + 1)
                  + " does not reach the output - feeding it has no effect on the sound.");
        }
    }
}

// =============================================================================
// Rekisterin kellomittari (I-039)
// =============================================================================

void MainPanel::updateClockMeter()
{
    // Talletetaan (aika, reunojen määrä) -pareja; taajuus = reunojen muutos /
    // aika n. 2 sekunnin ikkunassa.
    const auto now = juce::Time::getMillisecondCounter();
    const auto edges = processorRef.uiMeters.registerClockEdges.load();

    clockHistory[static_cast<std::size_t> (clockHistoryIndex)] = { now, edges };
    clockHistoryIndex = (clockHistoryIndex + 1) % static_cast<int> (clockHistory.size());
    clockHistoryCount = juce::jmin (clockHistoryCount + 1, static_cast<int> (clockHistory.size()));

    // Vanhin näyte, joka on enintään 2 s vanha.
    const ClockSample* oldest = nullptr;
    for (int n = clockHistoryCount; n >= 1; --n)
    {
        const auto& sample = clockHistory[static_cast<std::size_t> ((clockHistoryIndex - n + static_cast<int> (clockHistory.size()))
                                                                    % static_cast<int> (clockHistory.size()))];
        if (now - sample.ms <= 2000)
        {
            oldest = &sample;
            break;
        }
    }

    juce::String text;
    if (oldest != nullptr && now - oldest->ms >= 200)
    {
        const double seconds = (now - oldest->ms) / 1000.0;
        const double hz = static_cast<double> (edges - oldest->edges) / seconds;

        text = "CLOCK " + formatFrequency (static_cast<float> (hz));
        registerSlow = hz < AudioEngine::dacSlowNoticeHz;
    }

    // Hidas rekisteri (I-087): lukema oranssiksi ja selitys tooltipiin.
    if (registerSlow)
        text = "SLOW " + text.fromFirstOccurrenceOf (" ", false, false);

    if (clockRateLabel.getText() != text)
    {
        clockRateLabel.setText (text, juce::dontSendNotification);
        clockRateLabel.setColour (juce::Label::textColourId, registerSlow ? UiTheme::led : UiTheme::value);
        clockRateLabel.setTooltip (registerSlow
            ? "The register steps slower than 50 Hz: the DAC would only click, so it is not sent to the mix. "
              "DAC Pitch, MOD and feedback still use it. Faster Clock or lower Clock Div brings the DAC sound back."
            : "Real register clock rate (rising edges of the clock oscillator, 2 s average, after FM and feedback)");
    }

    // Tuner-mittari: varoitus vasta, kun filtteri vie yli 12 dB.
    const float tunerDb = processorRef.uiMeters.tunerGainDb.load();
    const juce::String tunerText = tunerDb < -12.0f ? "CUT " + juce::String (juce::roundToInt (tunerDb)) + " dB"
                                                    : juce::String();
    if (tunerCutLabel.getText() != tunerText)
        tunerCutLabel.setText (tunerText, juce::dontSendNotification);

    // Porttimittarit.
    for (std::size_t g = 0; g < gateRates.size(); ++g)
    {
        const double hz = gateRates[g].update (now, processorRef.uiMeters.gateEdges[g].load());
        gateChanging[g] = hz != 0.0;   // < 0 = ei vielä dataa -> oletetaan vaihtuvaksi
        const juce::String gateText = hz < 0.0 ? juce::String()
                                    : hz == 0.0 ? juce::String ("STATIC")
                                                : "OUT " + formatFrequency (static_cast<float> (hz));
        if (gateRateLabels[g].getText() != gateText)
            gateRateLabels[g].setText (gateText, juce::dontSendNotification);
    }
}

double MainPanel::EdgeRate::update (juce::uint32 now, std::uint32_t edges)
{
    history[static_cast<std::size_t> (index)] = { now, edges };
    const int size = static_cast<int> (history.size());
    index = (index + 1) % size;
    count = juce::jmin (count + 1, size);

    // Vanhin näyte, joka on enintään 2 s vanha (kuten kellomittarissa).
    for (int n = count; n >= 1; --n)
    {
        const auto& sample = history[static_cast<std::size_t> ((index - n + size) % size)];
        if (now - sample.ms <= 2000)
        {
            if (now - sample.ms < 1500)   // liian lyhyt ikkuna -> ei vielä päätöstä
                return -1.0;
            return static_cast<double> (edges - sample.edges) / ((now - sample.ms) / 1000.0);
        }
    }
    return -1.0;
}

// =============================================================================
// Mihin oskillaattorin signaali menee (I-037)
// =============================================================================

void MainPanel::updateRoles()
{
    constexpr float tiny = 0.001f;
    auto value = [this] (Param p)
    {
        return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
    };
    auto index = [&value] (Param p) { return juce::jlimit (0, 5, juce::roundToInt (value (p))); };

    const float chaosAmount = value (Param::chaos) / 100.0f;

    // Tap: samat painot kuin LEDeissä.
    std::vector<bool> tapSelected;
    for (auto p : tapSelectParams)
        tapSelected.push_back (value (p) >= 0.5f);
    const auto tapWeights = computeScanWeights (value (Param::tap) / 100.0f, tapSelected);
    const bool oscLevelOn = value (Param::oscLevel) > tiny;

    for (std::size_t i = 0; i < oscRoleLabels.size(); ++i)
    {
        const int osc = static_cast<int> (i);
        juce::StringArray roles;
        auto& targets = roleTargets[i];
        targets.clear();

        if (oscLevelOn && (tapWeights[i] > tiny || (tapWeights[6] > tiny && tapSelected[i])))
        {
            roles.add ("TAP");
            targets.push_back (tap);
            targets.push_back (tapLeds[i]);
        }

        if (i + 1 < oscKnobs.size() && value (fmDepthParams[i]) * chaosAmount > tiny)
        {
            roles.add ("FM>" + juce::String (osc + 2));
            targets.push_back (oscKnobs[i + 1]);
            targets.push_back (depthKnobs[i]);
        }

        // v4: roolit vain, kun rekisterin lähde on OSC (MAIN-välilehden Clock / Data).
        if (index (Param::regClock) == osc && juce::roundToInt (value (Param::regClockSrc)) == regClockOsc)
            { roles.add ("CLK");  targets.push_back (registerKnobs[0]); }
        if (index (Param::regData) == osc && juce::roundToInt (value (Param::regDataSrc)) == 0)
            { roles.add ("DATA"); targets.push_back (registerKnobs[1]); }

        if (index (Param::gateAIn1) == osc) targets.push_back (gateAKnobs[0]);
        if (index (Param::gateAIn2) == osc) targets.push_back (gateAKnobs[1]);
        if (index (Param::gateAIn1) == osc || index (Param::gateAIn2) == osc) roles.add ("GA");

        if (index (Param::gateBIn1) == osc) targets.push_back (gateBKnobs[0]);
        if (index (Param::gateBIn2) == osc) targets.push_back (gateBKnobs[1]);
        if (index (Param::gateBIn1) == osc || index (Param::gateBIn2) == osc) roles.add ("GB");

        // Takaisinkytkennän lähde: oskillaattori on valittuna ja skannaus osuu siihen.
        for (std::size_t k = 0; k < feedbackUi.size(); ++k)
        {
            const bool a = (k == 0);
            if (! processorRef.isFeedbackActive (k)
                || value (a ? Param::fbAAmount : Param::fbBAmount) * chaosAmount <= tiny)
                continue;

            std::vector<bool> selected;
            for (auto p : fbSourceSelectParams[k])
                selected.push_back (value (p) >= 0.5f);
            const auto w = computeScanWeights (value (a ? Param::fbASource : Param::fbBSource) / 100.0f, selected);

            if (w[i] > tiny)
            {
                roles.add (a ? "FBA" : "FBB");
                targets.push_back (feedbackUi[k].sourceLeds[i]);
                targets.push_back (feedbackUi[k].source);
            }

            // Saapuva: tämä oskillaattori on takaisinkytkennän kohteena.
            std::vector<bool> destSelected;
            for (auto p : fbDestSelectParams[k])
                destSelected.push_back (value (p) >= 0.5f);
            const auto dw = computeScanWeights (value (a ? Param::fbADest : Param::fbBDest) / 100.0f, destSelected);
            if (dw[i] > tiny)
                roles.add (a ? "<FBA" : "<FBB");
        }

        const auto text = roles.joinIntoString (" ");
        if (oscRoleLabels[i].getText() != text)
            oscRoleLabels[i].setText (text, juce::dontSendNotification);
    }

    if (hoveredOsc >= 0)
    {
        // Korostuksen kehykset seuraavat muutoksia: vain kehysten alue uudelleen.
        auto dirty = roleTargets[static_cast<std::size_t> (hoveredOsc)];
        dirty.push_back (oscKnobs[static_cast<std::size_t> (hoveredOsc)]);
        repaintOverlay (dirty, 4);
    }
}

Knob* MainPanel::scanKnobAt (int index) const
{
    switch (index)
    {
        case 0:  return tap;
        case 1:  return feedbackUi[0].source;
        case 2:  return feedbackUi[0].dest;
        case 3:  return feedbackUi[1].source;
        case 4:  return feedbackUi[1].dest;
        default: return nullptr;
    }
}

bool MainPanel::isKnobModulated (Param param) const
{
    // Vain moduloitu nuppi käynnistää korostuksen; muuten valintanuppien oma
    // kohdehehku (I-093) jäisi hiiren alle peittoon.
    auto real = [this] (Param p)
    {
        return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
    };
    for (const auto& slot : modSlotParams)
        if (juce::roundToInt (real (slot.from)) != modNone && modTargetParam (juce::roundToInt (real (slot.to))) == param
            && std::abs (real (slot.amount)) > 0.0f)
            return true;
    for (const auto& env : envelopeParams)
        if (modTargetParam (juce::roundToInt (real (env.target))) == param && std::abs (real (env.amount)) > 0.0f)
            return true;
    for (const auto& lfo : lfoParams)
        if (modTargetParam (juce::roundToInt (real (lfo.target))) == param && std::abs (real (lfo.amount)) > 0.0f)
            return true;
    return false;
}

Panel* MainPanel::routePanelAt (int index)
{
    // 0–1 MOD 1/2, 2–5 ENV 1–4, 6 TRIGGER, 7–8 LFO 1/2.
    if (index == 0) return &mod1Panel;
    if (index == 1) return &mod2Panel;
    if (index >= 2 && index < 2 + numEnvelopes) return &envPanels[static_cast<std::size_t> (index - 2)];
    if (index == 2 + numEnvelopes) return &flexPanel;
    return &lfoPanels[static_cast<std::size_t> (juce::jlimit (0, numLfos - 1, index - 3 - numEnvelopes))];
}

void MainPanel::addRouteGlowTargets (const std::function<void (juce::Component*)>& addRaw)
{
    // Piilossa olevan envelopen korostus näkyy sen välilehtipainikkeessa.
    auto add = [this, &addRaw] (juce::Component* c) { addRaw (visibleTarget (c)); };

    auto real = [this] (Param p)
    {
        return juce::roundToInt (toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load()));
    };
    auto realFloat = [this] (Param p)
    {
        return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
    };
    auto targetKnob = [this] (int targetIndex) -> juce::Component*
    {
        const Param target = modTargetParam (targetIndex);
        if (target == Param::fmMode)
            return fmModeSwitch;   // porrastettu kohde ilman nuppia (I-100)
        return target != Param::count ? knobForParam[static_cast<std::size_t> (target)] : nullptr;
    };
    const int envBase = 2, trigPanel = 2 + numEnvelopes, lfoBase = trigPanel + 1;

    // MOD-lähteen paikka pääsivulla (oskillaattori, paneeli; MIDI-lähteillä ei paikkaa).
    auto sourceComponent = [this, envBase, lfoBase] (int source) -> juce::Component*
    {
        if (source >= modOsc1 && source <= modOsc6)
            return oscKnobs[static_cast<std::size_t> (source - modOsc1)];
        switch (source)
        {
            case modGateA:  return &gateA;
            case modGateB:  return &gateB;
            case modDac:    return &shiftRegister;
            case modDriftX:
            case modDriftY: return &drift;
            case modEnv1:   return routePanelAt (envBase);
            case modEnv2:   return routePanelAt (envBase + 1);
            case modEnv3:   return routePanelAt (envBase + 2);
            case modEnv4:   return routePanelAt (envBase + 3);
            case modLfo1X:
            case modLfo1Y:  return routePanelAt (lfoBase);
            case modLfo2X:
            case modLfo2Y:  return routePanelAt (lfoBase + 1);
            case modFlex:   return &flexPanel;
            default:        return nullptr;
        }
    };

    // Mitkä envelopet AUTOMATA laukaisee (trigDest).
    const int trigDestValue = real (Param::trigDest);
    auto automataFires = [trigDestValue] (int e)
    {
        switch (trigDestValue)
        {
            case trigEnv1: case trigEnv2: case trigEnv3: case trigEnv4: return e == trigDestValue - trigEnv1;
            case trigEnv12: return e == 0 || e == 1;
            case trigEnv34: return e == 2 || e == 3;
            default: return false;
        }
    };

    if (activeScanGlow == routeKnobGlow)
    {
        // Moduloitu nuppi -> sitä moduloivat paneelit (Amount ≠ 0).
        for (std::size_t k = 0; k < modSlotParams.size(); ++k)
        {
            const auto& slot = modSlotParams[k];
            if (real (slot.from) != modNone && modTargetParam (real (slot.to)) == hoveredKnobParam
                && std::abs (realFloat (slot.amount)) > 0.0f)
                add (routePanelAt (static_cast<int> (k)));
        }
        for (std::size_t e = 0; e < envelopeParams.size(); ++e)
            if (modTargetParam (real (envelopeParams[e].target)) == hoveredKnobParam
                && std::abs (realFloat (envelopeParams[e].amount)) > 0.0f)
                add (routePanelAt (envBase + static_cast<int> (e)));
        for (std::size_t l = 0; l < lfoParams.size(); ++l)
            if (modTargetParam (real (lfoParams[l].target)) == hoveredKnobParam
                && std::abs (realFloat (lfoParams[l].amount)) > 0.0f)
                add (routePanelAt (lfoBase + static_cast<int> (l)));
        return;
    }

    const int panel = activeScanGlow - routeGlowBase;
    auto modSlotsUsing = [&] (int source)
    {
        for (std::size_t k = 0; k < modSlotParams.size(); ++k)
            if (real (modSlotParams[k].from) == source)
                add (routePanelAt (static_cast<int> (k)));
    };

    if (panel <= 1)
    {
        // MOD 1/2: lähde ja kohde.
        const auto& slot = modSlotParams[static_cast<std::size_t> (panel)];
        add (sourceComponent (real (slot.from)));
        add (targetKnob (real (slot.to)));
    }
    else if (panel < trigPanel)
    {
        // ENV 1–4: kohde, laukaisijat (AUTOMATA, LFO:n Trig) ja MOD-paikat, jotka käyttävät sitä.
        const int e = panel - envBase;
        add (targetKnob (real (envelopeParams[static_cast<std::size_t> (e)].target)));
        if (automataFires (e))
            add (&flexPanel);
        for (std::size_t l = 0; l < lfoParams.size(); ++l)
            if (real (lfoParams[l].trig) == e + 1)
                add (routePanelAt (lfoBase + static_cast<int> (l)));
        modSlotsUsing (envModSource (e));
    }
    else if (panel == trigPanel)
    {
        // TRIGGER (AUTOMATA): kello-oskillaattori, laukaistavat envelopet / oskillaattorit (RESET),
        // MOD-paikat, jotka käyttävät sitä lähteenä, ja LFO:t, joita se kellottaa.
        const int clock = real (Param::flexClock);
        if (clock >= 0 && clock < numOscillators)
            add (oscKnobs[static_cast<std::size_t> (clock)]);
        for (int e = 0; e < numEnvelopes; ++e)
            if (automataFires (e))
                add (routePanelAt (envBase + e));
        if (trigDestValue == trigReset)
            add (&oscillators);
        modSlotsUsing (modFlex);
        for (std::size_t l = 0; l < lfoParams.size(); ++l)
            if (real (lfoParams[l].mode) == lfoSteps && real (lfoParams[l].clock) == lfoClockAutomata)
                add (routePanelAt (lfoBase + static_cast<int> (l)));
    }
    else
    {
        // LFO 1/2: kohde, Trig-envelope, STEPS-kellon lähde ja MOD-paikat, jotka käyttävät sitä.
        const int l = panel - lfoBase;
        const auto& p = lfoParams[static_cast<std::size_t> (l)];
        add (targetKnob (real (p.target)));
        if (real (p.trig) > 0)
            add (routePanelAt (envBase + real (p.trig) - 1));
        if (real (p.mode) == lfoSteps)
        {
            switch (real (p.clock))
            {
                case lfoClockAutomata: add (&flexPanel); break;
                case lfoClockMidi:     add (&midi); break;
                case lfoClockGateA:    add (&gateA); break;
                case lfoClockGateB:    add (&gateB); break;
                default: break;
            }
        }
        modSlotsUsing (l == 0 ? modLfo1X : modLfo2X);
        modSlotsUsing (l == 0 ? modLfo1Y : modLfo2Y);
    }
}

void MainPanel::mouseEnter (const juce::MouseEvent& e)
{
    // Hints OFF: ei hiiren alla syttyviä korostuksia (säätämisen aikainen hehku jää).
    if (! Hints::highlightsOn())
        return;

    // Reitityksen korostus: modulaattoripaneeli tai moduloitu nuppi (ei poissulje alla olevia).
    for (int r = 0; r < numRoutePanels; ++r)
        if (auto* panel = routePanelAt (r); panel->isVisible() && (panel == e.eventComponent || panel->isParentOf (e.eventComponent)))
            hoveredRoutePanel = r;
    // Envelope-kontin tyhjä kohta tai välilehti -> näkyvissä oleva envelope.
    for (std::size_t c = 0; c < envContainers.size(); ++c)
        if (&envContainers[c] == e.eventComponent || envContainers[c].isParentOf (e.eventComponent))
            hoveredRoutePanel = 2 + static_cast<int> (shownEnv[c]);
    for (std::size_t p = 0; p < knobForParam.size(); ++p)
        if (auto* knob = knobForParam[p]; knob != nullptr && (knob == e.eventComponent || knob->isParentOf (e.eventComponent)))
            hoveredKnobParam = static_cast<Param> (p);

    for (int s = 0; s < 5; ++s)
        if (auto* knob = scanKnobAt (s); knob != nullptr && (knob == e.eventComponent || knob->isParentOf (e.eventComponent)))
        {
            hoveredScanKnob = s;
            return;
        }

    for (std::size_t i = 0; i < oscKnobs.size(); ++i)
        if (oscKnobs[i] == e.eventComponent || oscKnobs[i]->isParentOf (e.eventComponent))
        {
            hoveredOsc = static_cast<int> (i);
            repaint();
            return;
        }
}

void MainPanel::mouseExit (const juce::MouseEvent& e)
{
    // Siirtyminen paneelin tai nupin osasta toiseen ei poista korostusta.
    if (hoveredRoutePanel >= 0 && ! routePanelAt (hoveredRoutePanel)->getScreenBounds().contains (e.getScreenPosition()))
        hoveredRoutePanel = -1;
    if (hoveredKnobParam != Param::count)
    {
        auto* knob = knobForParam[static_cast<std::size_t> (hoveredKnobParam)];
        if (knob == nullptr || ! knob->getScreenBounds().contains (e.getScreenPosition()))
            hoveredKnobParam = Param::count;
    }

    if (hoveredScanKnob >= 0)
    {
        auto* knob = scanKnobAt (hoveredScanKnob);
        if (knob == nullptr || ! knob->getScreenBounds().contains (e.getScreenPosition()))
            hoveredScanKnob = -1;
    }

    // Siirtyminen saman nupin osasta toiseen ei poista korostusta.
    if (hoveredOsc >= 0)
    {
        auto* knob = oscKnobs[static_cast<std::size_t> (hoveredOsc)];
        if (! knob->getScreenBounds().contains (e.getScreenPosition()))
        {
            hoveredOsc = -1;
            repaint();
        }
    }
}

void MainPanel::paintOverChildren (juce::Graphics& g)
{
    // Help-tilassa selitysruudut peittävät paneelit: FM-nuolia ja hehkuja ei
    // piirretä, muuten ne näkyisivät ruutujen läpi (piirto tapahtuu lasten päälle).
    if (helpOverlay.isVisible())
        return;

    paintChain (g);

    // Skannausnupin hehku (hillitty meripihka, voimakkuus = paino × häivytys).
    for (const auto& [target, weight] : scanGlowTargets)
    {
        if (target == nullptr || ! target->isShowing())
            continue;
        const auto area = getLocalArea (target, target->getLocalBounds()).toFloat().expanded (3.0f);
        const float a = weight * scanGlowFade;
        const auto colour = activeScanGlow >= routeGlowBase ? UiTheme::modulation : UiTheme::value;
        g.setColour (colour.withAlpha (0.10f * a));
        g.fillRoundedRectangle (area, 6.0f);
        g.setColour (colour.withAlpha (0.70f * a));
        g.drawRoundedRectangle (area, 6.0f, 1.5f);
    }

    if (hoveredOsc < 0)
        return;

    // Kehys jokaisen kohteen ympärille (koordinaatit muunnetaan tähän komponenttiin).
    g.setColour (UiTheme::accent);
    for (auto* target : roleTargets[static_cast<std::size_t> (hoveredOsc)])
    {
        if (target == nullptr || ! target->isShowing())
            continue;
        const auto area = getLocalArea (target, target->getLocalBounds()).toFloat().expanded (2.0f);
        g.drawRoundedRectangle (area, 4.0f, 2.0f);
    }

    // Itse oskillaattori ohuemmalla kehyksellä.
    auto* source = oscKnobs[static_cast<std::size_t> (hoveredOsc)];
    const auto sourceArea = getLocalArea (source, source->getLocalBounds()).toFloat().expanded (2.0f);
    g.setColour (UiTheme::accent.withAlpha (0.6f));
    g.drawRoundedRectangle (sourceArea, 4.0f, 1.0f);
}

// =============================================================================
// FM-ketjun viivat (I-035)
// =============================================================================

void MainPanel::paintChain (juce::Graphics& g)
{
    // Viiva LEDistä i seuraavaan: paksuus kertoo todellisen FM-syvyyden
    // (syvyys × Chaos), nolla = ei viivaa (katkennut ketju näkyy heti).
    for (std::size_t i = 0; i < chainOctaves.size(); ++i)
    {
        const float octaves = chainOctaves[i];
        if (octaves <= 0.01f)
            continue;

        const auto from = getLocalArea (&oscLeds[i], oscLeds[i].getLocalBounds()).toFloat();
        const auto to   = getLocalArea (&oscLeds[i + 1], oscLeds[i + 1].getLocalBounds()).toFloat();

        const float thickness = juce::jlimit (1.0f, 5.0f, 1.0f + octaves);   // 0–4 okt -> 1–5 px
        const float startX = from.getRight() + 4.0f;
        const float endX = to.getX() - 4.0f;
        const float y = from.getCentreY();

        const bool dimmed = oscLeds[i + 1].getAlpha() < 1.0f;   // kohde ei kuulu
        const auto colour = UiTheme::accent.withAlpha ((dimmed ? 0.35f : 1.0f) * chainPulse[i]);

        juce::Path arrow;
        arrow.addArrow ({ startX, y, endX, y }, thickness, thickness + 6.0f, 6.0f);
        g.setColour (colour);
        g.fillPath (arrow);
    }
}

// =============================================================================
// Modulaatiopaikat MOD 1 / MOD 2 (v2, M-36)
// =============================================================================

void MainPanel::setupModSlot (std::size_t k)
{
    auto& ui = modUi[k];
    const auto& slot = modSlotParams[k];
    ui.panel = (k == 0) ? &mod1Panel : &mod2Panel;

    setupSmallLabel (ui.fromLabel, "FROM");
    setupSmallLabel (ui.toLabel, "TO");
    for (auto* label : { &ui.fromLabel, &ui.toLabel })
    {
        label->setJustificationType (juce::Justification::bottomLeft);
        label->setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::plain));
        ui.panel->addAndMakeVisible (*label);
    }

    // Valikoissa vain käytössä olevat vaihtoehdot ryhmiteltyinä (I-090); id = indeksi + 1.
    fillModSourceMenu (ui.from);
    fillModTargetMenu (ui.to);

    ui.from.setTooltip ("Modulation source. Oscillators in LO are ready-made LFOs (square: use Smooth to round them). "
                        "Velocity, mod wheel and aftertouch come from MIDI.");
    ui.to.setTooltip ("What the source moves. Amount is a share of that knob's full range.");

    // Valinta -> parametri (todellinen arvo = indeksi, DAW näkee 0–1).
    auto attachCombo = [this] (juce::ComboBox& box, Param param)
    {
        box.onChange = [this, &box, param]
        {
            if (auto* p = state.getParameter (spec (param).id))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (toNormalised (spec (param), static_cast<float> (box.getSelectedId() - 1)));
                p->endChangeGesture();
            }
        };
    };
    attachCombo (ui.from, slot.from);
    attachCombo (ui.to, slot.to);
    ui.panel->addAndMakeVisible (ui.from);
    ui.panel->addAndMakeVisible (ui.to);
    ui.fromStep = std::make_unique<StepButtons> (ui.from, "source");
    ui.toStep = std::make_unique<StepButtons> (ui.to, "target");
    ui.panel->addAndMakeVisible (*ui.fromStep);
    ui.panel->addAndMakeVisible (*ui.toStep);

    ui.amount = &addKnob (*ui.panel, slot.amount, "Amount", 28);
    ui.smooth = &addKnob (*ui.panel, slot.smooth, "Smooth", 26);

    ui.led.setTooltip ("Current value of the modulation source (after Smooth)");
    ui.panel->addAndMakeVisible (ui.led);
    // Valikot asettuvat parametrien mukaan ajastimessa (syncModSlots).
}

void MainPanel::layoutModSlot (std::size_t k)
{
    auto& ui = modUi[k];
    auto area = ui.panel->getContentArea();

    // LED otsikkorivin oikeaan reunaan.
    auto titleRow = ui.panel->getLocalBounds().reduced (Panel::innerPadding, 0)
                              .withTrimmedTop (10).withHeight (Panel::titleHeight);
    ui.led.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));

    // Vasemmalla FROM / TO -valikot, oikealla Amount ja Smooth.
    auto menus = area.removeFromLeft (92);
    // < > -napit nimirivin oikeaan reunaan (valikko pysyy täysleveänä).
    auto placeRow = [] (juce::Rectangle<int> row, juce::Label& label, StepButtons& steps)
    {
        steps.setBounds (row.removeFromRight (stepButtonsWidth).withTrimmedTop (-1));
        label.setBounds (row);
    };
    placeRow (menus.removeFromTop (11), ui.fromLabel, *ui.fromStep);
    ui.from.setBounds (menus.removeFromTop (19));
    menus.removeFromTop (3);
    placeRow (menus.removeFromTop (11), ui.toLabel, *ui.toStep);
    ui.to.setBounds (menus.removeFromTop (19));

    area.removeFromLeft (6);
    layoutRow (area, { ui.amount, ui.smooth });
}

void MainPanel::setupEnvelope (std::size_t e)
{
    auto& ui = envUi[e];
    const auto& params = envelopeParams[e];
    ui.panel = &envPanels[e];
    const juce::String number (static_cast<int> (e) + 1);

    setupSmallLabel (ui.toLabel, "TO");
    ui.toLabel.setJustificationType (juce::Justification::bottomLeft);
    ui.toLabel.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::plain));
    ui.panel->addAndMakeVisible (ui.toLabel);

    fillModTargetMenu (ui.to);
    ui.to.setTooltip ("What ENV " + number + " moves. Amount is a share of that knob's full range. "
                      "The envelope is also a MOD source (ENV " + number + ").");
    const Param targetParam = params.target;
    ui.to.onChange = [this, &ui, targetParam]
    {
        if (auto* p = state.getParameter (spec (targetParam).id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (toNormalised (spec (targetParam), static_cast<float> (ui.to.getSelectedId() - 1)));
            p->endChangeGesture();
        }
    };
    ui.panel->addAndMakeVisible (ui.to);
    ui.toStep = std::make_unique<StepButtons> (ui.to, "target");
    ui.panel->addAndMakeVisible (*ui.toStep);

    // Kaikki neljä aikanuppia luodaan; moodi päättää, mitkä näkyvät ja millä nimellä.
    const std::array<Param, 4> timeParams { params.attack, params.hold, params.decay, params.random };
    for (std::size_t k = 0; k < timeParams.size(); ++k)
        ui.timeKnobs[k] = &addKnob (*ui.panel, timeParams[k], "-", 24);
    ui.amount = &addKnob (*ui.panel, params.amount, "Amount", 26);
    ui.shSource = &addKnob (*ui.panel, params.shSource, "Source", 24);   // v4: vain S&H-moodissa
    ui.shSource->setVisible (false);

    ui.mode = cycleButtons.add (new ChoiceCycleButton (state, params.mode, { "DECAY", "AHD", "LOOP", "BOUNCE", "S&H" }));
    ui.mode->setTooltip ("ENV " + number + " mode (click = next). DECAY: hit and fall. AHD: attack, hold, decay. "
                         "LOOP: rises and falls by itself, again and again (a trigger restarts it). "
                         "BOUNCE: a bouncing ball - repeated hits that get lower and closer. "
                         "S&H: every trigger samples the Source and holds it (Slew glides, Keep = chance to keep the old value).");
    ui.panel->addAndMakeVisible (ui.mode);

    ui.trig.setTooltip ("Trigger ENV " + number + " by hand. MIDI note " + juce::String (params.noteName)
                        + " (trigger octave) triggers it too.");
    ui.trig.onClick = [this, e] { processorRef.triggerEnvelope (static_cast<int> (e)); };
    ui.panel->addAndMakeVisible (ui.trig);

    ui.mute.setClickingTogglesState (true);
    ui.mute.setTooltip ("Mute ENV " + number + ": its effect (target and MOD source) is switched off, "
                        "the settings stay. Not saved.");
    ui.mute.onClick = [this, e, &ui] { processorRef.envMute[e].store (ui.mute.getToggleState()); };
    ui.panel->addAndMakeVisible (ui.mute);

    ui.led.setTooltip ("ENV " + number + " level");
    ui.panel->addAndMakeVisible (ui.led);
}

void MainPanel::showEnvelope (std::size_t e)
{
    // Kontin valittu välilehti näkyviin (toinen envelope toimii piilossakin).
    const std::size_t c = e / 2;
    shownEnv[c] = e;
    for (std::size_t i = c * 2; i < c * 2 + 2; ++i)
    {
        envPanels[i].setVisible (i == e);
        envTabButtons[i].setToggleState (i == e, juce::dontSendNotification);
    }
}

juce::Component* MainPanel::visibleTarget (juce::Component* c)
{
    // Piilossa olevan envelopen korostus näytetään sen kontin välilehtipainikkeella.
    for (std::size_t e = 0; e < envPanels.size(); ++e)
        if (c == &envPanels[e] && ! envPanels[e].isVisible())
            return &envTabButtons[e];
    return c;
}

void MainPanel::layoutEnvelope (std::size_t e)
{
    auto& ui = envUi[e];
    auto area = ui.panel->getContentArea();

    // Otsikkorivin oikeaan reunaan LED, TRIG, M ja Mode (kontin "ENV 1 | 2" jää vasemmalle).
    auto titleRow = ui.panel->getLocalBounds().reduced (Panel::innerPadding, 0)
                              .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    ui.led.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));
    titleRow.removeFromRight (6);
    ui.trig.setBounds (titleRow.removeFromRight (40));
    titleRow.removeFromRight (4);
    ui.mute.setBounds (titleRow.removeFromRight (22));
    titleRow.removeFromRight (8);
    ui.mode->setBounds (titleRow.removeFromRight (64));

    // Vasemmalla TO-valikko, oikealla nupit (moodin mukaan näkyvät, ks. updateEnvelopeKnobs).
    auto menu = area.removeFromLeft (envMenuWidth);
    menu = menu.withSizeKeepingCentre (menu.getWidth(), 30);
    auto labelRow = menu.removeFromTop (11);
    ui.toStep->setBounds (labelRow.removeFromRight (stepButtonsWidth).withTrimmedTop (-1));
    ui.toLabel.setBounds (labelRow);
    ui.to.setBounds (menu.removeFromTop (19));

    area.removeFromLeft (4);
    std::vector<Knob*> visible;
    if (ui.shSource != nullptr && ui.shSource->isVisible())
        visible.push_back (ui.shSource);   // v4: S&H-lähde ensimmäiseksi
    for (auto* knob : ui.timeKnobs)
        if (knob->isVisible())
            visible.push_back (knob);
    visible.push_back (ui.amount);

    // Nupit tasavälein koko leveydelle, Amount aina oikeassa reunassa. Enintään 64 px
    // välein, jotta kahden nupin moodi ei hajoa (loput tilasta valikon ja nuppien väliin).
    const int slot = juce::jmin (64, area.getWidth() / static_cast<int> (visible.size()));
    layoutRow (area.removeFromRight (slot * static_cast<int> (visible.size())), visible);
}

// =============================================================================
// LFO 1 / LFO 2 (v3, I-103, I-105)
// =============================================================================

void MainPanel::setupLfo (std::size_t l)
{
    auto& ui = lfoUi[l];
    const auto& p = lfoParams[l];
    ui.panel = &lfoPanels[l];
    const juce::String name = "LFO " + juce::String (static_cast<int> (l) + 1);

    ui.mode = cycleButtons.add (new ChoiceCycleButton (state, p.mode, { "CLASSIC", "BEZIER", "SWELL", "STEPS", "PENDULUM", "LORENZ" }));
    ui.mode->setTooltip (name + " mode (click = next). CLASSIC: sine > triangle > saw > square. "
                         "BEZIER: smooth random curves. SWELL: overlapping waves like a sea swell. "
                         "STEPS: a small step sequencer.");
    ui.sync = cycleButtons.add (new ChoiceCycleButton (state, p.sync, { "FREE", "SYNC" }));
    ui.sync->setTooltip ("FREE: Rate in Hz. SYNC: the cycle follows the DAW tempo (Division); "
                         "while the DAW plays, the LFO locks to the bar.");
    ui.clock = cycleButtons.add (new ChoiceCycleButton (state, p.clock, { "RATE", "AUTOMATA", "MIDI", "GATE A", "GATE B" }));
    ui.clock->setTooltip ("STEPS clock: RATE (the Rate / Division knob), AUTOMATA (every generation), "
                          "MIDI (every played note) or a logic gate (every rising edge).");
    ui.trig = cycleButtons.add (new ChoiceCycleButton (state, p.trig, { "TRIG OFF", "> ENV 1", "> ENV 2", "> ENV 3", "> ENV 4" }));
    ui.trig->setTooltip ("Trig: fires an envelope at the start of every cycle (STEPS: every step).");
    for (auto* c : { static_cast<juce::Component*> (ui.mode), static_cast<juce::Component*> (ui.sync),
                     static_cast<juce::Component*> (ui.clock), static_cast<juce::Component*> (ui.trig) })
        ui.panel->addAndMakeVisible (c);

    setupSmallLabel (ui.toLabel, "TO");
    ui.toLabel.setJustificationType (juce::Justification::bottomLeft);
    ui.toLabel.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::plain));
    ui.panel->addAndMakeVisible (ui.toLabel);
    fillModTargetMenu (ui.to);
    ui.to.setTooltip ("What " + name + " (X output) moves. Amount is a share of that knob's range. "
                      "Both outputs X and Y are also MOD sources.");
    const Param targetParam = p.target;
    ui.to.onChange = [this, &ui, targetParam]
    {
        if (auto* param = state.getParameter (spec (targetParam).id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (toNormalised (spec (targetParam), static_cast<float> (ui.to.getSelectedId() - 1)));
            param->endChangeGesture();
        }
    };
    ui.panel->addAndMakeVisible (ui.to);
    ui.toStep = std::make_unique<StepButtons> (ui.to, "target");
    ui.panel->addAndMakeVisible (*ui.toStep);

    ui.rate   = &addKnob (*ui.panel, p.rate, "Rate", 26);
    ui.div    = &addKnob (*ui.panel, p.div, "Division", 26);
    ui.shape  = &addKnob (*ui.panel, p.shape, "Shape", 24);
    ui.morph  = &addKnob (*ui.panel, p.morph, "Y Phase", 24);
    ui.length = &addKnob (*ui.panel, p.length, "Length", 22);
    ui.amount = &addKnob (*ui.panel, p.amount, "Amount", 26);

    ui.steps = std::make_unique<StepSliders> (state, p.steps);
    ui.panel->addAndMakeVisible (*ui.steps);

    for (auto* label : { &ui.xLabel, &ui.yLabel })
    {
        setupSmallLabel (*label, label == &ui.xLabel ? "X" : "Y");
        label->setBorderSize ({});
        ui.panel->addAndMakeVisible (*label);
    }
    ui.ledX.setTooltip (name + " X output (MOD source " + name + " X)");
    ui.ledY.setTooltip (name + " Y output (MOD source " + name + " Y)");
    ui.panel->addAndMakeVisible (ui.ledX);
    ui.panel->addAndMakeVisible (ui.ledY);

    updateLfoPanel (l);
}

void MainPanel::layoutLfo (std::size_t l)
{
    auto& ui = lfoUi[l];
    auto area = ui.panel->getContentArea();

    // Otsikkorivi: nimen perään Mode, oikealta X/Y-LEDit, Trig, Clock (STEPS) ja Sync.
    auto titleRow = ui.panel->getLocalBounds().reduced (Panel::innerPadding, 0)
                              .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    titleRow.removeFromLeft (44);
    ui.mode->setBounds (titleRow.removeFromLeft (70));   // v4: "PENDULUM"
    for (auto* pair : { &ui.yLabel, &ui.xLabel })
    {
        auto& led = (pair == &ui.yLabel) ? ui.ledY : ui.ledX;
        led.setBounds (titleRow.removeFromRight (11).withSizeKeepingCentre (10, 10));
        pair->setBounds (titleRow.removeFromRight (11));
        titleRow.removeFromRight (1);
    }
    titleRow.removeFromRight (4);
    ui.trig->setBounds (titleRow.removeFromRight (58));
    titleRow.removeFromRight (4);
    ui.sync->setBounds (titleRow.removeFromRight (42));
    titleRow.removeFromRight (4);
    ui.clock->setBounds (titleRow.removeFromRight (62));

    // Vasemmalla TO-valikko.
    auto menu = area.removeFromLeft (envMenuWidth);
    menu = menu.withSizeKeepingCentre (menu.getWidth(), 30);
    auto labelRow = menu.removeFromTop (11);
    ui.toStep->setBounds (labelRow.removeFromRight (stepButtonsWidth).withTrimmedTop (-1));
    ui.toLabel.setBounds (labelRow);
    ui.to.setBounds (menu.removeFromTop (19));
    area.removeFromLeft (4);

    // Nupit: Rate/Division, Shape, Morph tai Length, (askeleet), Amount oikeassa reunassa.
    // STEPS-moodissa nupit ovat tiiviimmin, jotta askelpalkeille jää tilaa.
    const bool steps = ui.lastMode == lfoSteps;
    const int slot = steps ? 42 : 62;
    auto knobsArea = area;
    if (steps)
    {
        auto amountCell = knobsArea.removeFromRight (slot);
        auto left = knobsArea.removeFromLeft (slot * 3);
        layoutRow (left, { ui.rate, ui.shape, ui.length });
        layoutRow (amountCell, { ui.amount });
        ui.steps->setBounds (knobsArea.reduced (4, 2));
    }
    else
    {
        layoutRow (knobsArea.removeFromRight (slot * 4), { ui.rate, ui.shape, ui.morph, ui.amount });
    }
    ui.div->setBounds (ui.rate->getBounds());
}

void MainPanel::updateLfoPanel (std::size_t l)
{
    auto& ui = lfoUi[l];
    const auto& p = lfoParams[l];
    auto real = [this] (Param param) { return toRealValue (spec (param), state.getRawParameterValue (spec (param).id)->load()); };

    const int mode = juce::jlimit (0, static_cast<int> (lfoLorenz), juce::roundToInt (real (p.mode)));
    const int sync = juce::roundToInt (real (p.sync));
    if (mode != ui.lastMode || sync != ui.lastSync)
    {
        ui.lastMode = mode;
        ui.lastSync = sync;
        const bool steps = mode == lfoSteps;
        ui.shape->setDisplayName (lfoKnobNames[mode][0]);
        if (lfoKnobNames[mode][1] != nullptr)
            ui.morph->setDisplayName (lfoKnobNames[mode][1]);
        ui.morph->setVisible (! steps);
        ui.length->setVisible (steps);
        ui.steps->setVisible (steps);
        ui.clock->setVisible (steps);
        ui.rate->setVisible (sync == 0);
        ui.div->setVisible (sync != 0);
        layoutLfo (l);   // v4.1: nuppien paikat riippuvat moodista
    }

    // STEPS ulkoisella kellolla: Rate/Division ei vaikuta -> himmeänä.
    const bool external = mode == lfoSteps && juce::roundToInt (real (p.clock)) != lfoClockRate;
    ui.rate->setInactive (external, "Not used: STEPS is clocked by " + ui.clock->getButtonText() + ".");
    ui.div->setInactive (external, "Not used: STEPS is clocked by " + ui.clock->getButtonText() + ".");

    auto& meters = processorRef.uiMeters;
    ui.ledX.setBrightness (0.5f + 0.5f * meters.lfoX[l].load());
    ui.ledY.setBrightness (mode == lfoSteps ? meters.lfoY[l].load() : 0.5f + 0.5f * meters.lfoY[l].load());
    if (mode == lfoSteps)
        ui.steps->setState (meters.lfoStep[l].load(), juce::jlimit (1, numLfoSteps, juce::roundToInt (real (p.length))));

    // Himmeä, jos LFO ei ohjaa mitään (ei kohdetta, ei Trigiä, ei MOD-lähteenä).
    const bool hasTarget = juce::roundToInt (real (p.target)) != 0 && std::abs (real (p.amount)) > 0.0f;
    const bool hasTrig = juce::roundToInt (real (p.trig)) != 0;
    bool usedAsSource = false;
    const int sx = l == 0 ? modLfo1X : modLfo2X;
    for (const auto& slot : modSlotParams)
    {
        const int from = juce::roundToInt (real (slot.from));
        usedAsSource = usedAsSource || from == sx || from == sx + 1;
    }
    ui.panel->setInactive (! hasTarget && ! hasTrig && ! usedAsSource,
                           "LFO " + juce::String (static_cast<int> (l) + 1)
                           + " does nothing yet: pick a target (TO), set Trig, or use it as a MOD source (X / Y).");
}

void MainPanel::showFeedback (std::size_t k)
{
    // Valittu polku näkyviin (molemmat toimivat aina; vain näkymä vaihtuu, I-097).
    shownFeedback = k;
    for (std::size_t i = 0; i < feedbackUi.size(); ++i)
    {
        const bool visible = i == k;
        auto& ui = feedbackUi[i];
        for (auto* led : ui.sourceLeds) if (led != nullptr) led->setVisible (visible);
        for (auto* led : ui.destLeds)   if (led != nullptr) led->setVisible (visible);
        for (juce::Component* c : { static_cast<juce::Component*> (&ui.sourceLabel), static_cast<juce::Component*> (&ui.destLabel),
                                    static_cast<juce::Component*> (ui.source), static_cast<juce::Component*> (ui.dest),
                                    static_cast<juce::Component*> (ui.amount), static_cast<juce::Component*> (ui.logic),
                                    static_cast<juce::Component*> (&feedbackLiveButtons[i]),
                                    static_cast<juce::Component*> (&feedbackSoloButtons[i]),
                                    static_cast<juce::Component*> (&feedbackMuteButtons[i]) })
            if (c != nullptr)
                c->setVisible (visible);
        feedbackSelectButtons[i].setToggleState (visible, juce::dontSendNotification);
    }
}

void MainPanel::syncModSlots()
{
    auto real = [this] (Param p)
    {
        return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
    };

    // Envelopet: valikko parametrin mukaan, LED tason mukaan, moodin nupit ja nimet.
    for (std::size_t e = 0; e < envUi.size(); ++e)
    {
        auto& ui = envUi[e];
        const auto& params = envelopeParams[e];
        const int to = juce::roundToInt (real (params.target));
        const int toId = (to >= 0 && to < numModTargets) ? to + 1 : 1;
        if (ui.to.getSelectedId() != toId)
            ui.to.setSelectedId (toId, juce::dontSendNotification);
        const float level = processorRef.uiMeters.envValue[e].load();
        ui.led.setBrightness (level);
        envTabLeds[e].setBrightness (level);

        const int mode = juce::jlimit (0, static_cast<int> (envSampleHold), juce::roundToInt (real (params.mode)));
        if (mode != ui.lastMode && ui.timeKnobs[0] != nullptr)
        {
            ui.lastMode = mode;
            ui.shSource->setVisible (mode == envSampleHold);
            for (std::size_t k = 0; k < ui.timeKnobs.size(); ++k)
            {
                const char* knobName = envKnobNames[mode][k];
                ui.timeKnobs[k]->setVisible (knobName != nullptr);
                if (knobName != nullptr)
                    ui.timeKnobs[k]->setDisplayName (knobName);
            }
            layoutEnvelope (e);
        }

        if (ui.mute.getToggleState() != processorRef.envMute[e].load())
            ui.mute.setToggleState (processorRef.envMute[e].load(), juce::dontSendNotification);

        // Himmeä, jos envelope ei ohjaa mitään (ei kohdetta eikä MOD-lähteenä).
        bool usedAsSource = false;
        for (const auto& slot : modSlotParams)
            usedAsSource = usedAsSource || juce::roundToInt (real (slot.from)) == envModSource (static_cast<int> (e));
        ui.panel->setInactive (to == 0 && ! usedAsSource,
                               "ENV " + juce::String (static_cast<int> (e) + 1)
                               + " does nothing yet: pick a target (TO) or use it as a MOD source.");
        if (! ui.panel->isVisible())
            envTabButtons[e].setAlpha (to == 0 && ! usedAsSource ? Hints::dimAlpha (0.5f) : 1.0f);
    }

    for (std::size_t l = 0; l < lfoUi.size(); ++l)
    {
        auto& ui = lfoUi[l];
        const int to = juce::roundToInt (real (lfoParams[l].target));
        const int toId = (to >= 0 && to < numModTargets) ? to + 1 : 1;
        if (ui.to.getSelectedId() != toId)
            ui.to.setSelectedId (toId, juce::dontSendNotification);
        updateLfoPanel (l);
    }

    for (std::size_t k = 0; k < modUi.size(); ++k)
    {
        auto& ui = modUi[k];
        const auto& slot = modSlotParams[k];

        // Varattu ("-") tai tuntematon arvo näytetään NONE:na.
        const int from = juce::roundToInt (real (slot.from));
        const int to = juce::roundToInt (real (slot.to));
        const int fromId = (from >= 0 && from < numModSources) ? from + 1 : 1;
        const int toId = (to >= 0 && to < numModTargets) ? to + 1 : 1;
        if (ui.from.getSelectedId() != fromId)
            ui.from.setSelectedId (fromId, juce::dontSendNotification);
        if (ui.to.getSelectedId() != toId)
            ui.to.setSelectedId (toId, juce::dontSendNotification);

        // LED: lähteen arvo -1..1 -> kirkkaus 0..1 (keskikohta puolikirkas).
        const bool active = from != modNone && to != 0;
        const float v = processorRef.uiMeters.modValue[k].load();
        ui.led.setBrightness (active ? juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * v) : 0.0f);
    }

    // v4.1: piste välilehdessä = siellä on jotain päällä (näkyy myös piilossa olevasta).
    for (std::size_t k = 0; k < feedbackSelectButtons.size(); ++k)
        setTabDot (feedbackSelectButtons[k], real (k == 0 ? Param::fbAAmount : Param::fbBAmount) > 0.0f
                                             && processorRef.isFeedbackActive (k));
    setTabDot (outputTabs[1], real (Param::stereoSpread) > 0.0f || real (Param::stereoMono) >= 0.5f);
    bool registerSetupUsed = false;
    for (auto p : { Param::regClockSrc, Param::regDataSrc, Param::regLoopMode, Param::regMode, Param::regBitTrig })
        registerSetupUsed = registerSetupUsed || real (p) >= 0.5f;
    setTabDot (registerTabs[1], registerSetupUsed);

    // Moduloitujen nuppien renkaat: sama laskenta kuin äänisäikeessä
    // (perusasento + Amount × pehmennetty lähde), rajattuna 0–1.
    std::array<float, static_cast<std::size_t> (Param::count)> offsets {};
    std::array<bool, static_cast<std::size_t> (Param::count)> modulated {};
    for (std::size_t k = 0; k < modSlotParams.size(); ++k)
    {
        const auto& slot = modSlotParams[k];
        const int source = juce::roundToInt (real (slot.from));
        const Param target = modTargetParam (juce::roundToInt (real (slot.to)));
        if (source == modNone || target == Param::count)
            continue;

        const auto t = static_cast<std::size_t> (target);
        offsets[t] += real (slot.amount) / 100.0f * processorRef.uiMeters.modValue[k].load();
        modulated[t] = true;
    }

    // Morph (build 2): morphattu perusarvo näkyy renkaana (nuppi ei liiku).
    if (processorRef.uiMeters.morphActive.load())
        for (std::size_t p = 0; p < offsets.size(); ++p)
        {
            const float diff = processorRef.uiMeters.morphed[p].load() - state.getRawParameterValue (paramTable[p].id)->load();
            if (std::abs (diff) > 1.0e-4f)
            {
                offsets[p] += diff;
                modulated[p] = true;
            }
        }

    // Envelopejen ja LFO:jen suorat kohteet samalla tavalla.
    auto addDirect = [&] (Param targetParam, Param amountParam, float value)
    {
        const Param target = modTargetParam (juce::roundToInt (real (targetParam)));
        if (target == Param::count)
            return;
        const auto t = static_cast<std::size_t> (target);
        offsets[t] += real (amountParam) / 100.0f * value;
        modulated[t] = true;
    };
    for (std::size_t e = 0; e < envelopeParams.size(); ++e)
        addDirect (envelopeParams[e].target, envelopeParams[e].amount, processorRef.uiMeters.envValue[e].load());
    for (std::size_t l = 0; l < lfoParams.size(); ++l)
        addDirect (lfoParams[l].target, lfoParams[l].amount, processorRef.uiMeters.lfoX[l].load());

    for (std::size_t p = 0; p < knobForParam.size(); ++p)
    {
        auto* knob = knobForParam[p];
        if (knob == nullptr || (! modulated[p] && ! modulatedLastFrame[p]))
            continue;

        const float base = state.getRawParameterValue (paramTable[p].id)->load();
        knob->setModulation (modulated[p] ? juce::jlimit (0.0f, 1.0f, base + offsets[p]) : -1.0f);
        modulatedLastFrame[p] = modulated[p];
    }

    // FM MODE porrastettuna kohteena (I-100): hetkellinen tyyppi vihreällä kehyksellä.
    {
        const auto fm = static_cast<std::size_t> (Param::fmMode);
        const float base = state.getRawParameterValue (paramTable[fm].id)->load();
        fmModeSwitch->setLiveIndex (modulated[fm]
            ? juce::roundToInt (toRealValue (spec (Param::fmMode), juce::jlimit (0.0f, 1.0f, base + offsets[fm]))) : -1);
    }

    updateWaveDisplays (offsets);
    updateWaveUsage();
    updateMorphPanel();
}

// =============================================================================
// MORPH (v3 build 2, M-49) ja sweet spot -kirjanmerkit (I-020)
// =============================================================================

void MainPanel::setupMorph()
{
    static_assert (std::tuple_size_v<decltype (bookmarkButtons)> == AvaruusradioProcessor::numBookmarks);
    addAndMakeVisible (morphPanel);
    morphPad = std::make_unique<MorphPad> (state);
    morphPad->isStored = [this] (int c) { return processorRef.isSnapshotStored (c); };
    morphPanel.addAndMakeVisible (*morphPad);

    static constexpr const char* names[] { "A", "B", "C", "D" };
    for (int c = 0; c < numMorphSnapshots; ++c)
    {
        auto& button = cornerButtons[static_cast<std::size_t> (c)];
        button.setButtonText (names[c]);
        button.onClick = [this, c]
        {
            // Tyhjä kulma: tallenna nykyinen soundi. Tallennettu: siirry kulmaan (Glide).
            // Shift- tai oikea klikkaus = valikko.
            if (juce::ModifierKeys::currentModifiers.isPopupMenu())
                return;   // oikea klikkaus: valikko mouseDownissa
            else if (juce::ModifierKeys::currentModifiers.isShiftDown())
                showCornerMenu (c);
            else if (processorRef.isSnapshotStored (c))
                processorRef.moveMorphToCorner (c);
            else
                processorRef.storeSnapshot (c);
        };
        button.addMouseListener (this, false);
        morphPanel.addAndMakeVisible (button);
    }

    markButton.setTooltip ("Bookmark the current sound (sweet spot). Saved with the project, not as a preset. "
                           "When all 8 are used, the oldest is replaced.");
    markButton.onClick = [this] { processorRef.storeBookmark(); };
    morphPanel.addAndMakeVisible (markButton);

    for (int b = 0; b < AvaruusradioProcessor::numBookmarks; ++b)
    {
        auto& button = bookmarkButtons[static_cast<std::size_t> (b)];
        button.setButtonText (juce::String (b + 1));
        button.onClick = [this, b]
        {
            if (juce::ModifierKeys::currentModifiers.isPopupMenu())
                return;   // oikea klikkaus: valikko mouseDownissa
            else if (juce::ModifierKeys::currentModifiers.isShiftDown())
                showBookmarkMenu (b);
            else
                processorRef.recallBookmark (b);
        };
        button.addMouseListener (this, false);
        morphPanel.addAndMakeVisible (button);
    }

    morphXKnob = &addKnob (morphPanel, Param::morphX, "X", 26);
    morphYKnob = &addKnob (morphPanel, Param::morphY, "Y", 26);
    morphGlideKnob = &addKnob (morphPanel, Param::morphGlide, "Glide", 22);
}

void MainPanel::layoutMorph()
{
    // v4.1: korkea paneeli. Otsikkorivillä MARK, sitten iso alusta kulmineen,
    // kirjanmerkit koko leveydellä ja alimpana X, Y ja Glide.
    auto titleRow = morphPanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                              .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    markButton.setBounds (titleRow.removeFromRight (50));

    auto area = morphPanel.getContentArea();
    auto knobRow = area.removeFromBottom (morphXKnob->getPreferredHeight());
    area.removeFromBottom (4);
    auto marks = area.removeFromBottom (18);
    area.removeFromBottom (8);

    constexpr int corner = 26, space = 5;
    const int padSize = area.getHeight();
    const int padWidth = area.getWidth() - 2 * (corner + space);
    auto padRow = area.withSizeKeepingCentre (padWidth + 2 * (corner + space), padSize);
    auto left = padRow.removeFromLeft (corner);
    auto right = padRow.removeFromRight (corner);
    morphPad->setBounds (padRow.reduced (space, 0));
    cornerButtons[2].setBounds (left.removeFromTop (22));
    cornerButtons[0].setBounds (left.removeFromBottom (22));
    cornerButtons[3].setBounds (right.removeFromTop (22));
    cornerButtons[1].setBounds (right.removeFromBottom (22));

    const int count = static_cast<int> (bookmarkButtons.size());
    for (int b = 0; b < count; ++b)
    {
        const int x0 = marks.getWidth() * b / count, x1 = marks.getWidth() * (b + 1) / count;
        bookmarkButtons[static_cast<std::size_t> (b)].setBounds (marks.getX() + x0, marks.getY(), x1 - x0 - 2, marks.getHeight());
    }
    layoutRow (knobRow, { morphXKnob, morphYKnob, morphGlideKnob });
}

void MainPanel::updateMorphPanel()
{
    auto& meters = processorRef.uiMeters;
    morphPad->setLive (meters.morphActive.load(), meters.morphX.load(), meters.morphY.load());

    static constexpr const char* names[] { "A", "B", "C", "D" };
    bool any = false;
    for (int c = 0; c < numMorphSnapshots; ++c)
    {
        const bool stored = processorRef.isSnapshotStored (c);
        any = any || stored;
        auto& button = cornerButtons[static_cast<std::size_t> (c)];
        if (button.getToggleState() != stored)
        {
            button.setToggleState (stored, juce::dontSendNotification);
            button.setTooltip (juce::String ("Corner ") + names[c] + (stored
                ? ": stored. Click = morph here. Right-click = store again, load a bookmark, clear."
                : ": empty (follows the knobs). Click = store the current sound here. Right-click = more."));
        }
    }

    for (int b = 0; b < AvaruusradioProcessor::numBookmarks; ++b)
    {
        auto& button = bookmarkButtons[static_cast<std::size_t> (b)];
        const bool used = processorRef.isBookmarkUsed (b);
        if (button.getToggleState() != used || (used && ! button.getTooltip().contains (processorRef.getBookmarkLabel (b))))
        {
            button.setToggleState (used, juce::dontSendNotification);
            button.setTooltip (used ? "Bookmark " + juce::String (b + 1) + " (" + processorRef.getBookmarkLabel (b)
                                          + "). Click = go back to it. Right-click = send to a Morph corner, clear."
                                    : "Empty bookmark. Press MARK to save the current sound.");
            button.setAlpha (used ? 1.0f : 0.45f);
        }
    }

    // Morph X/Y/Glide himmeinä, kun yhtään kulmaa ei ole tallennettu.
    for (auto* k : { morphXKnob, morphYKnob, morphGlideKnob })
        k->setInactive (! any, "No snapshot stored yet: click a corner button (A-D) to store the current sound.");
}

void MainPanel::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        return;
    for (int c = 0; c < numMorphSnapshots; ++c)
        if (e.eventComponent == &cornerButtons[static_cast<std::size_t> (c)])
            showCornerMenu (c);
    for (int b = 0; b < AvaruusradioProcessor::numBookmarks; ++b)
        if (e.eventComponent == &bookmarkButtons[static_cast<std::size_t> (b)])
            showBookmarkMenu (b);
}

void MainPanel::showCornerMenu (int corner)
{
    static constexpr const char* names[] { "A", "B", "C", "D" };
    juce::PopupMenu menu;
    menu.addSectionHeader (juce::String ("Morph corner ") + names[corner]);
    menu.addItem ("Store the current sound here", [this, corner] { processorRef.storeSnapshot (corner); });
    menu.addItem ("Morph here", processorRef.isSnapshotStored (corner), false, [this, corner] { processorRef.moveMorphToCorner (corner); });
    juce::PopupMenu marks;
    for (int b = 0; b < AvaruusradioProcessor::numBookmarks; ++b)
        if (processorRef.isBookmarkUsed (b))
            marks.addItem ("Bookmark " + juce::String (b + 1) + "  " + processorRef.getBookmarkLabel (b),
                           [this, b, corner] { processorRef.bookmarkToCorner (b, corner); });
    menu.addSubMenu ("Store a bookmark here", marks, marks.getNumItems() > 0);
    menu.addSeparator();
    menu.addItem ("Clear (follow the knobs)", processorRef.isSnapshotStored (corner), false,
                  [this, corner] { processorRef.clearSnapshot (corner); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&cornerButtons[static_cast<std::size_t> (corner)]));
}

void MainPanel::showBookmarkMenu (int slot)
{
    if (! processorRef.isBookmarkUsed (slot))
        return;
    static constexpr const char* names[] { "A", "B", "C", "D" };
    juce::PopupMenu menu;
    menu.addSectionHeader ("Bookmark " + juce::String (slot + 1) + "  " + processorRef.getBookmarkLabel (slot));
    menu.addItem ("Go back to it", [this, slot] { processorRef.recallBookmark (slot); });
    for (int c = 0; c < numMorphSnapshots; ++c)
        menu.addItem (juce::String ("Send to Morph corner ") + names[c], [this, slot, c] { processorRef.bookmarkToCorner (slot, c); });
    menu.addSeparator();
    menu.addItem ("Clear", [this, slot] { processorRef.clearBookmark (slot); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bookmarkButtons[static_cast<std::size_t> (slot)]));
}

void MainPanel::updateWaveDisplays (const std::array<float, static_cast<std::size_t> (Param::count)>& offsets)
{
    // Asetettu arvo nupista; LIVE lisää modulaation (sama laskenta kuin renkaissa).
    auto values = [this, &offsets] (Param p, bool live)
    {
        const float base = state.getRawParameterValue (spec (p).id)->load();
        const float normalised = live ? juce::jlimit (0.0f, 1.0f, base + offsets[static_cast<std::size_t> (p)]) : base;
        return toRealValue (spec (p), normalised) / 100.0f;
    };

    for (std::size_t w = 0; w < waveUi.size(); ++w)
    {
        auto& ui = waveUi[w];
        const auto& params = waveBlockParams[w];
        const bool live = ui.liveButton.getToggleState();
        ui.display.setShapes (values (params.shape, false), values (params.skew, false),
                              values (params.shape, live), values (params.skew, live));
    }
}
