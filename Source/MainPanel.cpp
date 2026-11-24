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
        static const juce::Colour tints[] { juce::Colour (0xffece6da), juce::Colour (0xffe4eae2),
                                            juce::Colour (0xffe3e8ee), juce::Colour (0xffefe4dc) };
        const auto names = juce::StringArray::fromTokens (choices, "|", "");
        auto* menu = box.getRootMenu();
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
    // 12 VELOCITY, 13 MOD WHEEL, 14 AFTERTOUCH, 15–16 ENV 1/2, 17 AUTOMATA.
    void fillModSourceMenu (juce::ComboBox& box)
    {
        fillGroupedMenu (box, modSourceChoices, numModSources, {
            { nullptr,           { 0 } },
            { "Oscillators",     { 1, 2, 3, 4, 5, 6 }, true },
            { "Logic",           { 7, 8, 9 } },
            { "Drift",           { 10, 11 }, true },
            { "MIDI",            { 12, 13, 14 } },
            { "Env / Automata",  { 15, 16, 17 } },
        });
    }

    // Kohteet: 0 NONE, 1–6 OSC FREQ, 7–11 FM, 12 GLOBAL FM, 13 TUNE, 14–19 FB A/B,
    // 20 TAP, 21–23 tasot, 24 LOOP, 25 SLEW, 26–29 TUNER, 30 DRIFT AMOUNT,
    // 31–34 WAVE 1/2, 35–36 ENV 1/2 AMOUNT.
    void fillModTargetMenu (juce::ComboBox& box)
    {
        fillGroupedMenu (box, modTargetChoices, numModTargets, {
            { nullptr,           { 0 } },
            { "Oscillators",     { 1, 2, 3, 4, 5, 6, 13 } },
            { "Modulation",      { 30, 35, 36 }, true },
            { "FM",              { 7, 8, 9, 10, 11, 12 } },
            { "Register",        { 24, 25 }, true },
            { "Feedback",        { 14, 15, 16, 17, 18, 19 } },
            { "Waves",           { 31, 32, 33, 34 }, true },
            { "Output",          { 20, 21, 22, 23 } },
            { "Tuner",           { 26, 27, 28, 29 } },
        });
    }
}

MainPanel::MainPanel (AvaruusradioProcessor& p)
    : processorRef (p),
      state (p.apvts)
{
    for (auto* panel : { &tunerPanel, &drift, &control, &oscillators, &midi, &output,
                         &gateA, &gateB, &shiftRegister, &feedbackA, &feedbackB,
                         &mod1Panel, &mod2Panel, &wavesPanel, &env1Panel, &env2Panel, &flexPanel })
        addAndMakeVisible (panel);
    addChildComponent (helpOverlay);   // help-tila: piilossa, kunnes ?-painike avaa

    for (std::size_t k = 0; k < modUi.size(); ++k)
        setupModSlot (k);
    for (std::size_t e = 0; e < envUi.size(); ++e)
        setupEnvelope (e);

    // --- DRIFT ------------------------------------------------------------------
    drift.addAndMakeVisible (driftScope);
    driftScope.setTooltip ("Drift orbit: the slow chaotic X/Y motion that moves the tuning and the feedback scan knobs.");
    driftAmount = &addKnob (drift, Param::driftAmount, "Amount", 28);
    driftCycle  = &addKnob (drift, Param::driftRate, "Cycle", 28);

    // --- CONTROL ----------------------------------------------------------------
    tune     = &addKnob (control, Param::tune, "Tune", 44);
    chaos    = &addKnob (control, Param::chaos, "Global FM", 44);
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
        select.setButtonText (juce::String (static_cast<int> (w) + 1));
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
        auto& panel = (k == 0) ? feedbackA : feedbackB;
        const juce::String name = (k == 0) ? "Feedback A" : "Feedback B";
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
                  &addKnob (flexPanel, Param::flexTrigTarget, "Trig", 20) };
    flexCells.setTooltip ("Cellular automaton: 16 cells, a new generation on every clock step (Rule). "
                          "Left-click a cell to choose Tap 1 (orange): when it is alive, Trig fires. "
                          "With Trig = ENV 1+2, right-click a cell to give ENV 2 its own Tap 2 (blue); "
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

    // --- RND (I-109, M-52): arpoo oskillaattoriosion. Versiossa 2 sellaisenaan. ----
    randomOscButton.setTooltip ("Randomise the oscillator section: frequencies, LO/HI, waveforms and FM depths "
                                "(depths kept moderate). Feedback, register and filter are left as they are.");
    randomOscButton.onClick = [this] { randomiseOscillators(); };
    oscillators.addAndMakeVisible (randomOscButton);

    // --- MIDI -------------------------------------------------------------------
    gateMode = &addSwitch (midi, Param::gateMode, { "GATE", "DRONE" });
    attack   = &addKnob (midi, Param::attack, "Attack", 26);
    release  = &addKnob (midi, Param::release, "Release", 26);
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

    // --- GATE A / GATE B ----------------------------------------------------------
    gateAKnobs = { &addKnob (gateA, Param::gateAIn1, "In 1", 26),
                   &addKnob (gateA, Param::gateAIn2, "In 2", 26),
                   &addKnob (gateA, Param::gateAType, "Type", 26) };
    gateBKnobs = { &addKnob (gateB, Param::gateBIn1, "In 1", 26),
                   &addKnob (gateB, Param::gateBIn2, "In 2", 26),
                   &addKnob (gateB, Param::gateBType, "Type", 26) };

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
        ui.panel = (k == 0) ? &feedbackA : &feedbackB;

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
    }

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
    for (int r = 0; r < 5; ++r)
        routePanelAt (r)->addMouseListener (this, true);
    for (auto* knob : knobs)
        knob->addMouseListener (this, true);

    // 30 Hz: hitaiden oskillaattorien LEDit vilkkuvat sulavasti.
    startTimerHz (30);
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

void MainPanel::layoutRow (juce::Rectangle<int> area, std::initializer_list<Knob*> rowKnobs)
{
    // Jaetaan alue tasan nuppien kesken; jokainen nuppi keskelle omaa osaansa.
    const int count = static_cast<int> (rowKnobs.size());
    const int slot = area.getWidth() / juce::jmax (1, count);
    for (auto* knob : rowKnobs)
    {
        auto cell = area.removeFromLeft (slot);
        knob->setBounds (cell.withSizeKeepingCentre (juce::jmin (slot, knob->getPreferredWidth()),
                                                     knob->getPreferredHeight()));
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
             { &feedbackA, PanelHelp::feedback }, { &feedbackB, PanelHelp::feedback },
             { &mod1Panel, PanelHelp::mod }, { &mod2Panel, PanelHelp::mod },
             { &wavesPanel, PanelHelp::waves },
             { &env1Panel, PanelHelp::envelope }, { &env2Panel, PanelHelp::envelope },
             { &flexPanel, PanelHelp::automata } };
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

    // --- Ylärivi: leveydet mockupin mukaan; Oscillators saa loput tilasta. ------
    auto top = area.removeFromTop (topRowHeight);
    drift.setBounds (top.removeFromLeft (150));   // leveämpi X/Y-näytön vuoksi (I-031)
    top.removeFromLeft (gap);
    control.setBounds (top.removeFromLeft (140));
    top.removeFromLeft (gap);
    output.setBounds (top.removeFromRight (236));
    top.removeFromRight (gap);
    oscillators.setBounds (top);   // 21.11.2026: MIDI siirretty alariville -> väljempi oskillaattoriosio

    area.removeFromTop (rowGap);

    // --- Logiikkarivi -------------------------------------------------------------
    auto logic = area.removeFromTop (logicRowHeight);
    // Tuner oikealle Outputin alle (signaalissa miksauksen ja voimakkuuden välissä).
    // Portit kapeammiksi (I-084), jotta rekisteriin mahtuu DAC → Pitch.
    gateA.setBounds (logic.removeFromLeft (218));
    logic.removeFromLeft (gap);
    gateB.setBounds (logic.removeFromLeft (218));
    logic.removeFromLeft (gap);
    tunerPanel.setBounds (logic.removeFromRight (236));
    logic.removeFromRight (gap);
    shiftRegister.setBounds (logic);
    layoutRow (tunerPanel.getContentArea(), { tunerFreq, tunerReso, tunerMode, tunerDrift });
    tunerCutLabel.setBounds (tunerPanel.getLocalBounds().reduced (Panel::innerPadding, 0)
                                       .withTrimmedTop (10).withHeight (Panel::titleHeight)
                                       .removeFromRight (110));

    area.removeFromTop (rowGap);

    // --- Takaisinkytkennät + MIDI ----------------------------------------------------
    auto fbRow = area.removeFromTop (feedbackRowHeight);
    midi.setBounds (fbRow.removeFromRight (220));
    fbRow.removeFromRight (gap);
    // WAVES Feedbackien ja MIDIn väliin (Feedback-paneelit tiivistetty).
    wavesPanel.setBounds (fbRow.removeFromRight (220));
    fbRow.removeFromRight (gap);
    const int half = (fbRow.getWidth() - gap) / 2;
    feedbackA.setBounds (fbRow.removeFromLeft (half));
    fbRow.removeFromLeft (gap);
    feedbackB.setBounds (fbRow);

    area.removeFromTop (rowGap);

    // --- Modulaatiorivi (v2): MOD 1 / MOD 2 / (ENV 1 / ENV 2 myöhemmin) -------------
    modulationRow = area;
    {
        auto row = modulationRow;
        // MOD-paneelit kapeammiksi, envelopeille enemmän tilaa (ENV 2:ssa 4 nuppia).
        // MOD 1 · MOD 2 · ENV 1 · ENV 2 · FLEX (varaus).
        const int modWidth = 214;
        mod1Panel.setBounds (row.removeFromLeft (modWidth));
        row.removeFromLeft (gap);
        mod2Panel.setBounds (row.removeFromLeft (modWidth));
        row.removeFromLeft (gap);
        flexPanel.setBounds (row.removeFromRight (208));
        row.removeFromRight (gap);
        // ENV 1 (3 nuppia) ja ENV 2 (4 nuppia): sama nuppipaikan leveys molemmissa.
        const int envFixed = 2 * Panel::innerPadding + envMenuWidth + 4;
        const int envSlot = (row.getWidth() - gap - 2 * envFixed) / 7;
        env1Panel.setBounds (row.removeFromLeft (envFixed + 3 * envSlot));
        row.removeFromLeft (gap);
        env2Panel.setBounds (row);
        layoutFlex();
        for (std::size_t e = 0; e < envUi.size(); ++e)
            layoutEnvelope (e);
        for (std::size_t k = 0; k < modUi.size(); ++k)
            layoutModSlot (k);
        for (std::size_t w = 0; w < waveUi.size(); ++w)
            layoutWaveBlock (w);
    }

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
    layoutSoloButton (3, shiftRegister, 8 * 17 + 12 + 100 + 8);   // bittien ja kellomittarin vasemmalle puolelle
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
    outputRow.removeFromLeft (64);
    // Välilehdet kiinni toisissaan (segmenttiryhmä), jotta ne erottuvat SUM- ja S-painikkeista.
    outputTabs[0].setBounds (outputRow.removeFromLeft (34));
    outputTabs[1].setBounds (outputRow.removeFromLeft (52));
    outputTabs[0].setConnectedEdges (juce::Button::ConnectedOnRight);
    outputTabs[1].setConnectedEdges (juce::Button::ConnectedOnLeft);

    // Feedback: oikealta S, M, LIVE.
    for (std::size_t k = 0; k < 2; ++k)
    {
        auto row = titleRowOf (k == 0 ? feedbackA : feedbackB);
        feedbackSoloButtons[k].setBounds (row.removeFromRight (22));
        row.removeFromRight (4);
        feedbackMuteButtons[k].setBounds (row.removeFromRight (22));
        row.removeFromRight (6);
        feedbackLiveButtons[k].setBounds (row.removeFromRight (40));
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

void MainPanel::layoutGate (Panel& panel, std::array<Knob*, 3>& gateKnobs)
{
    auto area = panel.getContentArea();
    layoutRow (area, { gateKnobs[0], gateKnobs[1], gateKnobs[2] });
}

void MainPanel::layoutRegister()
{
    // Bittien LEDit otsikkorivin oikeaan reunaan (kuten mockupissa).
    auto titleRow = shiftRegister.getLocalBounds().reduced (Panel::innerPadding, 0)
                                  .withTrimmedTop (10).withHeight (Panel::titleHeight);
    auto bitsArea = titleRow.removeFromRight (8 * 17);
    for (auto& bitLed : registerBitLeds)
        bitLed.setBounds (bitsArea.removeFromLeft (17).withSizeKeepingCentre (11, 11));
    titleRow.removeFromRight (12);
    clockRateLabel.setBounds (titleRow.removeFromRight (100));

    auto area = shiftRegister.getContentArea();
    // Clock | Div | Data | Div | Loop | Length | Slew – jakajat tulonsa vieressä.
    layoutRow (area, { registerKnobs[0], clockDivKnob, registerKnobs[1], dataDivKnob,
                       registerKnobs[2], lengthKnob, registerKnobs[3],
                       dacPitchKnobs[0], dacPitchKnobs[1], dacPitchKnobs[2] });
}

void MainPanel::layoutFeedback (int index)
{
    auto& ui = feedbackUi[static_cast<std::size_t> (index)];
    auto area = ui.panel->getContentArea();

    // Vasemmalla LED-rivit (SRC: 9 lähdettä, DST: 6 kohdetta), oikealla nupit.
    // Tiivistetty 22.11.2026 (WAVES-paneelille tilaa).
    auto knobsArea = area.removeFromRight (192);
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

    layoutRow (knobsArea.withHeight (ui.source->getPreferredHeight()), { ui.source, ui.dest, ui.amount });
}

void MainPanel::layoutDrift()
{
    auto area = drift.getContentArea();

    // Ylhäällä X/Y-näyttö (kiertorata), alla nupit vierekkäin.
    driftScope.setBounds (area.removeFromTop (70).withSizeKeepingCentre (juce::jmin (area.getWidth(), 116), 70));
    area.removeFromTop (4);
    layoutRow (area.removeFromTop (driftAmount->getPreferredHeight()), { driftAmount, driftCycle });
}

void MainPanel::layoutControl()
{
    auto area = control.getContentArea();
    cleanRaw->setBounds (area.removeFromBottom (20).reduced (6, 0));
    area.removeFromBottom (4);
    fmModeSwitch->setBounds (area.removeFromBottom (20).reduced (6, 0));
    area.removeFromBottom (2);
    layoutRow (area, { tune, chaos });
}

// I-109 (M-52): arpoo oskillaattoriosion uusiksi. Taajuudet tasaisesti nupin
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
        setNormalised (oscFreqParams[i], oscRandom.nextFloat());
        if (oscHasRangeSwitch (i))
            setReal (oscRangeParams[i], static_cast<float> (oscRandom.nextInt (2)));
        setReal (oscWaveParams[i], static_cast<float> (oscRandom.nextInt (3)));
        if (i + 1 < static_cast<std::size_t> (numOscillators))
            setReal (fmDepthParams[i], oscRandom.nextFloat() * 3.0f);
    }
}

void MainPanel::layoutOscillators()
{
    // RESET otsikon oikealle puolelle.
    resetAllButton.setBounds (oscillators.getLocalBounds().reduced (Panel::innerPadding, 0)
                                         .withTrimmedTop (9).withHeight (Panel::titleHeight + 2)
                                         .withTrimmedLeft (110).withWidth (50));
    randomOscButton.setBounds (resetAllButton.getBounds().translated (54, 0).withWidth (40));

    // Sarakkeet: Osc 1 | 1>2 | Osc 2 | 2>3 | ... | Osc 6.
    // Syvyysnupit ovat pienempiä ja hieman alempana (kuten mockupissa),
    // jolloin ketju 1 -> 6 näkyy suoraan.
    auto area = oscillators.getContentArea().withTrimmedTop (6);

    constexpr int oscColumn = 74;
    constexpr int depthColumn = 40;
    const int totalWidth = numOscillators * oscColumn + (numOscillators - 1) * depthColumn;
    auto row = area.withSizeKeepingCentre (totalWidth, area.getHeight());

    for (int i = 0; i < numOscillators; ++i)
    {
        const auto index = static_cast<std::size_t> (i);
        auto column = row.removeFromLeft (oscColumn);

        // Aktiivisuus-LED nupin yläpuolella (I-036).
        oscLeds[index].setBounds (column.removeFromTop (12).withSizeKeepingCentre (11, 11));
        column.removeFromTop (2);

        auto* knob = oscKnobs[index];
        knob->setBounds (column.removeFromTop (knob->getPreferredHeight())
                               .withSizeKeepingCentre (oscColumn, knob->getPreferredHeight()));
        column.removeFromTop (3);
        // LO|HI ja aaltomuotopainike samalla rivillä (Osc 6: vain aaltomuoto, keskellä).
        auto switchRow = column.removeFromTop (16).withSizeKeepingCentre (oscColumn, 16);
        if (oscHasRangeSwitch (index))
        {
            rangeSwitches[index]->setBounds (switchRow.removeFromLeft (42));
            switchRow.removeFromLeft (2);
            waveButtons[index]->setBounds (switchRow.removeFromLeft (30));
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
                                       .withSizeKeepingCentre (depthColumn + 8, depth->getPreferredHeight()));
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
    titleRow.removeFromRight (8);
    for (auto i = waveSelectButtons.size(); i-- > 0;)
    {
        waveSelectButtons[i].setBounds (titleRow.removeFromRight (22));
        titleRow.removeFromRight (2);
    }

    // Vasemmalla Shape ja Skew, oikealla aaltomuotonäyttö.
    auto knobsArea = area.removeFromLeft (juce::jmin (area.getWidth() / 2, 120));
    layoutRow (knobsArea.withSizeKeepingCentre (knobsArea.getWidth(), ui.shape->getPreferredHeight()),
               { ui.shape, ui.skew });
    area.removeFromLeft (6);
    ui.display.setBounds (area.withSizeKeepingCentre (area.getWidth(), juce::jmin (area.getHeight(), 64)));
}

void MainPanel::layoutMidi()
{
    auto area = midi.getContentArea();

    // NOTE-LED otsikkorivin oikeaan reunaan.
    auto titleRow = midi.getLocalBounds().reduced (Panel::innerPadding, 0).withTrimmedTop (10).withHeight (Panel::titleHeight);
    noteLed.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));
    noteLabel.setBounds (titleRow.removeFromRight (40));

    // Vasemmalla GATE/DRONE allekkain, oikealla Attack ja Release.
    gateMode->setVertical (true);
    gateMode->setBounds (area.removeFromLeft (62).withSizeKeepingCentre (62, 40));
    area.removeFromLeft (8);
    layoutRow (area.withSizeKeepingCentre (area.getWidth(), attack->getPreferredHeight()), { attack, release });
}

void MainPanel::layoutOutput()
{
    auto area = output.getContentArea();

    // Ylhäällä Tap ja sen valinta-LEDit, alhaalla tasot ja Volume.
    auto tapRow = area.removeFromTop (tap->getPreferredHeight());
    const auto fullTapRow = tapRow;   // STEREO-välilehti käyttää koko rivin
    tap->setBounds (tapRow.removeFromLeft (tap->getPreferredWidth()));
    tapRow.removeFromLeft (4);
    // STEREO-välilehti: Spread ja Couple koko rivillä, MONO oikealla (päällekkäin
    // TAP-välilehden kanssa; näkyvyys showOutputTab).
    {
        auto stereoRow = fullTapRow;
        monoButton->setBounds (stereoRow.removeFromRight (48).withSizeKeepingCentre (48, 20));
        layoutRow (stereoRow, { stereoSpread, stereoCoupling });
    }

    // TAP-välilehti: LEDit ja niiden LIVE samalla rivillä, rivi Tap-nupin
    // kiekon korkeudella (ei enää yksinäistä LIVEä LEDien alla).
    auto ledRow = tapRow.withSizeKeepingCentre (tapRow.getWidth(), 24)
                        .withY (tap->getY() + 10);
    outputLiveButton.setBounds (ledRow.removeFromRight (38).withSizeKeepingCentre (38, 20));
    ledRow.removeFromRight (2);
    // ALL tarvitsee leveämmän paikan tekstilleen, muut jakavat loput tasan.
    tapLeds.back()->setBounds (ledRow.removeFromRight (26));
    const int ledWidth = ledRow.getWidth() / static_cast<int> (tapLeds.size() - 1);
    for (std::size_t i = 0; i + 1 < tapLeds.size(); ++i)
        tapLeds[i]->setBounds (ledRow.removeFromLeft (ledWidth));

    area.removeFromTop (2);
    layoutRow (area, { oscLevel, logicLevel, dacLevel, volume });

    // VU-mittarit tasonuppien alle (I-038).
    const std::array<Knob*, 3> levelKnobs { oscLevel, logicLevel, dacLevel };
    for (std::size_t m = 0; m < sourceMeters.size(); ++m)
    {
        const auto knobBounds = levelKnobs[m]->getBounds();
        sourceMeters[m].setBounds (knobBounds.getCentreX() - 20, knobBounds.getBottom() + 4, 40, 4);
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
        auto add = [this] (juce::Component* c, float w) { if (c != nullptr && w > 0.01f) scanGlowTargets.emplace_back (c, w); };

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
                     || param == Param::env1Target || param == Param::env2Target)
            {
                // Kohteen nuppi (jos sillä on nuppi pääsivulla).
                const Param target = modTargetParam (choice);
                if (target != Param::count)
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

    // Ylhäällä solurivi, alla nupit.
    auto area = flexPanel.getContentArea();
    flexCells.setBounds (area.removeFromTop (12));
    area.removeFromTop (2);
    layoutRow (area, { flexKnobs[0], flexKnobs[1], flexKnobs[2], flexKnobs[3] });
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
    // Tap 2 näytetään vain ENV 1+2 -tilassa ja kun sillä on oma solu (ei LINK).
    const int trigTarget = juce::roundToInt (toRealValue (spec (Param::flexTrigTarget),
                                                       state.getRawParameterValue (spec (Param::flexTrigTarget).id)->load()));
    const int tap2Value = juce::roundToInt (toRealValue (spec (Param::flexTap2),
                                                      state.getRawParameterValue (spec (Param::flexTap2).id)->load()));
    const int tap2Cell = (trigTarget == 3 && tap2Value > 0) ? tap2Value - 1 : -1;
    flexCells.setState (processorRef.uiMeters.flexCells.load(), tapCell, tap2Cell, flexFlashFrames > 0);
    flexLed.setBrightness (flexFlashFrames > 0 ? 1.0f : 0.0f);

    // Himmeä, jos triggeri ei ohjaa mitään eikä FLEX ole MOD-lähteenä.
    bool usedAsSource = false;
    for (const auto& slot : modSlotParams)
        usedAsSource = usedAsSource || juce::roundToInt (toRealValue (spec (slot.from),
                                           state.getRawParameterValue (spec (slot.from).id)->load())) == modFlex;
    const bool trigOff = trigTarget == 0;
    flexPanel.setInactive (trigOff && ! usedAsSource,
                           "AUTOMATA does nothing yet: set Trig (envelopes or RESET) or use AUTOMATA as a MOD source (live cell density).");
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
    std::array<bool, 2> gate { (anySolo ? soloed (AvaruusradioProcessor::soloGateA) : logicOn) && gateChanging[0],
                               (anySolo ? soloed (AvaruusradioProcessor::soloGateB) : logicOn) && gateChanging[1] };
    bool dac = anySolo ? soloed (AvaruusradioProcessor::soloDac) : value (Param::dacLevel) > tiny;
    gate[0] = gate[0] && ! processorRef.mute[AvaruusradioProcessor::soloGateA].load();
    gate[1] = gate[1] && ! processorRef.mute[AvaruusradioProcessor::soloGateB].load();
    dac = dac && ! processorRef.mute[AvaruusradioProcessor::soloDac].load();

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
        if (dac)
        {
            mark (osc[static_cast<std::size_t> (index (Param::regClock))]);
            mark (osc[static_cast<std::size_t> (index (Param::regData))]);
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
            : name + " is not heard: Logic level is 0 and " + name + " is not used by a feedback path that reaches the output.");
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

    if (! dac && ! dacPitch)
        shiftRegister.setInactive (true, "The DAC is not heard: DAC level is 0, DAC Pitch is OFF and the DAC is not used by a feedback path that reaches the output.");
    else if (registerSlow && ! dacPitch)
        shiftRegister.setInactive (true, "The register steps slower than 50 Hz, so the DAC is not sent to the mix (it would only click). "
                                         "Use DAC Pitch or MOD, or make the clock faster.");
    else if (registerStuck)
        shiftRegister.setInactive (true, index (Param::regClock) == index (Param::regData)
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

        if (index (Param::regClock) == osc) { roles.add ("CLK");  targets.push_back (registerKnobs[0]); }
        if (index (Param::regData) == osc)  { roles.add ("DATA"); targets.push_back (registerKnobs[1]); }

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
    return false;
}

Panel* MainPanel::routePanelAt (int index)
{
    switch (index)
    {
        case 0:  return &mod1Panel;
        case 1:  return &mod2Panel;
        case 2:  return &env1Panel;
        case 3:  return &env2Panel;
        default: return &flexPanel;
    }
}

void MainPanel::addRouteGlowTargets (const std::function<void (juce::Component*)>& add)
{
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
        return target != Param::count ? knobForParam[static_cast<std::size_t> (target)] : nullptr;
    };

    // MOD-lähteen paikka pääsivulla (oskillaattori, paneeli; MIDI-lähteillä ei paikkaa).
    auto sourceComponent = [this] (int source) -> juce::Component*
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
            case modEnv1:   return &env1Panel;
            case modEnv2:   return &env2Panel;
            case modFlex:   return &flexPanel;
            default:        return nullptr;
        }
    };

    const int flexTrig = real (Param::flexTrigTarget);   // 0 OFF, 1 ENV 1, 2 ENV 2, 3 ENV 1+2, 4 RESET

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
                add (routePanelAt (2 + static_cast<int> (e)));
        return;
    }

    const int panel = activeScanGlow - routeGlowBase;
    if (panel <= 1)
    {
        // MOD 1/2: lähde ja kohde.
        const auto& slot = modSlotParams[static_cast<std::size_t> (panel)];
        add (sourceComponent (real (slot.from)));
        add (targetKnob (real (slot.to)));
    }
    else if (panel <= 3)
    {
        // ENV 1/2: kohde, laukaisijana AUTOMATA (jos Trig ohjaa tätä envelopea)
        // ja MOD-paikat, jotka käyttävät envelopea lähteenä.
        const int e = panel - 2;
        add (targetKnob (real (envelopeParams[static_cast<std::size_t> (e)].target)));
        if (flexTrig == e + 1 || flexTrig == 3)
            add (&flexPanel);
        for (std::size_t k = 0; k < modSlotParams.size(); ++k)
            if (real (modSlotParams[k].from) == (e == 0 ? modEnv1 : modEnv2))
                add (routePanelAt (static_cast<int> (k)));
    }
    else
    {
        // AUTOMATA: kello-oskillaattori, laukaistavat envelopet / oskillaattorit (RESET)
        // ja MOD-paikat, jotka käyttävät sitä lähteenä.
        const int clock = real (Param::flexClock);
        if (clock >= 0 && clock < numOscillators)
            add (oscKnobs[static_cast<std::size_t> (clock)]);
        if (flexTrig == 1 || flexTrig == 3) add (&env1Panel);
        if (flexTrig == 2 || flexTrig == 3) add (&env2Panel);
        if (flexTrig == 4)                  add (&oscillators);
        for (std::size_t k = 0; k < modSlotParams.size(); ++k)
            if (real (modSlotParams[k].from) == modFlex)
                add (routePanelAt (static_cast<int> (k)));
    }
}

void MainPanel::mouseEnter (const juce::MouseEvent& e)
{
    // Hints OFF: ei hiiren alla syttyviä korostuksia (säätämisen aikainen hehku jää).
    if (! Hints::highlightsOn())
        return;

    // Reitityksen korostus: modulaattoripaneeli tai moduloitu nuppi (ei poissulje alla olevia).
    for (int r = 0; r < 5; ++r)
        if (auto* panel = routePanelAt (r); panel == e.eventComponent || panel->isParentOf (e.eventComponent))
            hoveredRoutePanel = r;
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

    syncModSlots();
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
    auto menus = area.removeFromLeft (84);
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
    layoutRow (area.withSizeKeepingCentre (area.getWidth(), ui.amount->getPreferredHeight()), { ui.amount, ui.smooth });
}

void MainPanel::setupEnvelope (std::size_t e)
{
    auto& ui = envUi[e];
    const auto& params = envelopeParams[e];
    ui.panel = (e == 0) ? &env1Panel : &env2Panel;

    setupSmallLabel (ui.toLabel, "TO");
    ui.toLabel.setJustificationType (juce::Justification::bottomLeft);
    ui.toLabel.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::plain));
    ui.panel->addAndMakeVisible (ui.toLabel);

    fillModTargetMenu (ui.to);
    ui.to.setTooltip ("What the envelope moves. Amount is a share of that knob's full range. "
                      "The envelope is also a MOD source (ENV " + juce::String (static_cast<int> (e) + 1) + ").");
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

    if (params.attack != Param::count) ui.knobs.push_back (&addKnob (*ui.panel, params.attack, "Att", 24));
    if (params.hold != Param::count)   ui.knobs.push_back (&addKnob (*ui.panel, params.hold, "Hold", 24));
    ui.knobs.push_back (&addKnob (*ui.panel, params.decay, "Decay", 24));
    if (params.random != Param::count) ui.knobs.push_back (&addKnob (*ui.panel, params.random, "Random", 24));
    ui.knobs.push_back (&addKnob (*ui.panel, params.amount, "Amount", 26));

    const auto noteName = juce::String (params.triggerNote == 0 ? "C0" : "D0");
    ui.trig.setTooltip ("Trigger the envelope by hand. MIDI note " + noteName + " (trigger octave) triggers it too.");
    ui.trig.onClick = [this, e] { processorRef.triggerEnvelope (static_cast<int> (e)); };
    ui.panel->addAndMakeVisible (ui.trig);

    ui.led.setTooltip ("Envelope level");
    ui.panel->addAndMakeVisible (ui.led);
}

void MainPanel::layoutEnvelope (std::size_t e)
{
    auto& ui = envUi[e];
    auto area = ui.panel->getContentArea();

    // Otsikkorivin oikeaan reunaan LED ja sen vasemmalle TRIG.
    auto titleRow = ui.panel->getLocalBounds().reduced (Panel::innerPadding, 0)
                              .withTrimmedTop (9).withHeight (Panel::titleHeight + 2);
    ui.led.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));
    titleRow.removeFromRight (6);
    ui.trig.setBounds (titleRow.removeFromRight (40));

    // Vasemmalla TO-valikko, oikealla nupit.
    auto menu = area.removeFromLeft (envMenuWidth);
    menu = menu.withSizeKeepingCentre (menu.getWidth(), 30);
    auto labelRow = menu.removeFromTop (11);
    ui.toStep->setBounds (labelRow.removeFromRight (stepButtonsWidth).withTrimmedTop (-1));
    ui.toLabel.setBounds (labelRow);
    ui.to.setBounds (menu.removeFromTop (19));

    area.removeFromLeft (4);
    const int slot = area.getWidth() / juce::jmax (1, static_cast<int> (ui.knobs.size()));
    for (auto* knob : ui.knobs)
    {
        auto cell = area.removeFromLeft (slot);
        knob->setBounds (cell.withSizeKeepingCentre (juce::jmin (slot, knob->getPreferredWidth()), knob->getPreferredHeight()));
    }
}

void MainPanel::syncModSlots()
{
    // Envelopet: valikko parametrin mukaan ja LED tason mukaan.
    for (std::size_t e = 0; e < envUi.size(); ++e)
    {
        auto& ui = envUi[e];
        const int to = juce::roundToInt (toRealValue (spec (envelopeParams[e].target),
                                                      state.getRawParameterValue (spec (envelopeParams[e].target).id)->load()));
        const int toId = (to >= 0 && to < numModTargets) ? to + 1 : 1;
        if (ui.to.getSelectedId() != toId)
            ui.to.setSelectedId (toId, juce::dontSendNotification);
        ui.led.setBrightness (processorRef.uiMeters.envValue[e].load());
    }

    for (std::size_t k = 0; k < modUi.size(); ++k)
    {
        auto& ui = modUi[k];
        const auto& slot = modSlotParams[k];

        auto index = [this] (Param p)
        {
            return juce::roundToInt (toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load()));
        };

        // Varattu ("-") tai tuntematon arvo näytetään NONE:na.
        const int from = index (slot.from);
        const int to = index (slot.to);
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

    // Moduloitujen nuppien renkaat: sama laskenta kuin äänisäikeessä
    // (perusasento + Amount × pehmennetty lähde), rajattuna 0–1.
    std::array<float, static_cast<std::size_t> (Param::count)> offsets {};
    std::array<bool, static_cast<std::size_t> (Param::count)> modulated {};
    for (std::size_t k = 0; k < modSlotParams.size(); ++k)
    {
        const auto& slot = modSlotParams[k];
        auto real = [this] (Param p)
        {
            return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
        };
        const int source = juce::roundToInt (real (slot.from));
        const Param target = modTargetParam (juce::roundToInt (real (slot.to)));
        if (source == modNone || target == Param::count)
            continue;

        const auto t = static_cast<std::size_t> (target);
        offsets[t] += real (slot.amount) / 100.0f * processorRef.uiMeters.modValue[k].load();
        modulated[t] = true;
    }

    // Envelopejen suorat kohteet samalla tavalla.
    for (std::size_t e = 0; e < envelopeParams.size(); ++e)
    {
        const auto& params = envelopeParams[e];
        auto real = [this] (Param p)
        {
            return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load());
        };
        const Param target = modTargetParam (juce::roundToInt (real (params.target)));
        if (target == Param::count)
            continue;

        const auto t = static_cast<std::size_t> (target);
        offsets[t] += real (params.amount) / 100.0f * processorRef.uiMeters.envValue[e].load();
        modulated[t] = true;
    }

    for (std::size_t p = 0; p < knobForParam.size(); ++p)
    {
        auto* knob = knobForParam[p];
        if (knob == nullptr || (! modulated[p] && ! modulatedLastFrame[p]))
            continue;

        const float base = state.getRawParameterValue (paramTable[p].id)->load();
        knob->setModulation (modulated[p] ? juce::jlimit (0.0f, 1.0f, base + offsets[p]) : -1.0f);
        modulatedLastFrame[p] = modulated[p];
    }

    updateWaveDisplays (offsets);
    updateWaveUsage();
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
