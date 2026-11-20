#include "MainPanel.h"
#include "PluginProcessor.h"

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
}

MainPanel::MainPanel (AvaruusradioProcessor& p)
    : processorRef (p),
      state (p.apvts)
{
    for (auto* panel : { &drift, &control, &oscillators, &midi, &output,
                         &gateA, &gateB, &shiftRegister, &feedbackA, &feedbackB })
        addAndMakeVisible (panel);

    // --- DRIFT ------------------------------------------------------------------
    setupSmallLabel (driftLedXLabel, "X");
    setupSmallLabel (driftLedYLabel, "Y");
    for (auto* c : std::initializer_list<juce::Component*> { &driftLedX, &driftLedY, &driftLedXLabel, &driftLedYLabel })
        drift.addAndMakeVisible (c);
    driftAmount = &addKnob (drift, Param::driftAmount, "Amount", 30);
    driftCycle  = &addKnob (drift, Param::driftRate, "Cycle", 30);

    // --- CONTROL ----------------------------------------------------------------
    tune     = &addKnob (control, Param::tune, "Tune", 44);
    chaos    = &addKnob (control, Param::chaos, "Chaos", 44);
    cleanRaw = &addSwitch (control, Param::aliasMode, { "CLEAN", "RAW" });

    // --- OSCILLATORS: 6 taajuusnuppia, väleissä FM-syvyydet ----------------------
    for (int i = 0; i < numOscillators; ++i)
    {
        const auto index = static_cast<std::size_t> (i);
        oscKnobs[index] = &addKnob (oscillators, oscFreqParams[index], "Osc " + juce::String (i + 1), 40);
        rangeSwitches[index] = &addSwitch (oscillators, oscRangeParams[index], { "LO", "HI" });

        // Syvyys oktaaveina ilman yksikköä, jotta arvo mahtuu kapeaan väliin.
        if (i < numOscillators - 1)
        {
            depthKnobs[index] = knobs.add (new Knob (state, fmDepthParams[index],
                                                     juce::String (i + 1) + ">" + juce::String (i + 2), 24, false));
            oscillators.addAndMakeVisible (depthKnobs[index]);
        }
    }

    // --- MIDI -------------------------------------------------------------------
    gateMode = &addSwitch (midi, Param::gateMode, { "GATE", "DRONE" });
    attack   = &addKnob (midi, Param::attack, "Attack", 30);
    release  = &addKnob (midi, Param::release, "Release", 30);
    setupSmallLabel (noteLabel, "NOTE");
    midi.addAndMakeVisible (noteLabel);
    midi.addAndMakeVisible (noteLed);

    // --- OUTPUT -----------------------------------------------------------------
    tap = &addKnob (output, Param::tap, "Tap", 34);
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

    // --- GATE A / GATE B ----------------------------------------------------------
    gateAKnobs = { &addKnob (gateA, Param::gateAIn1, "In 1", 28),
                   &addKnob (gateA, Param::gateAIn2, "In 2", 28),
                   &addKnob (gateA, Param::gateAType, "Type", 28) };
    gateBKnobs = { &addKnob (gateB, Param::gateBIn1, "In 1", 28),
                   &addKnob (gateB, Param::gateBIn2, "In 2", 28),
                   &addKnob (gateB, Param::gateBType, "Type", 28) };

    // --- REGISTER -------------------------------------------------------------------
    registerKnobs = { &addKnob (shiftRegister, Param::regClock, "Clock", 28),
                      &addKnob (shiftRegister, Param::regData, "Data", 28),
                      &addKnob (shiftRegister, Param::regLoop, "Loop", 28),
                      &addKnob (shiftRegister, Param::regSlew, "Slew", 28) };
    for (auto& bitLed : registerBitLeds)
        shiftRegister.addAndMakeVisible (bitLed);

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
        ui.source = &addKnob (*ui.panel, a ? Param::fbASource : Param::fbBSource, "Source", 34);
        ui.dest   = &addKnob (*ui.panel, a ? Param::fbADest : Param::fbBDest, "Dest", 34);
        ui.amount = &addKnob (*ui.panel, a ? Param::fbAAmount : Param::fbBAmount, "Amount", 34);
    }

    startTimerHz (15);
}

Knob& MainPanel::addKnob (Panel& panel, Param param, const juce::String& name, int diameter)
{
    auto* knob = knobs.add (new Knob (state, param, name, diameter));
    panel.addAndMakeVisible (knob);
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

void MainPanel::resized()
{
    using namespace UiTheme;

    auto area = getLocalBounds();

    // --- Ylärivi: leveydet mockupin mukaan; Oscillators saa loput tilasta. ------
    auto top = area.removeFromTop (topRowHeight);
    drift.setBounds (top.removeFromLeft (100));
    top.removeFromLeft (gap);
    control.setBounds (top.removeFromLeft (150));
    top.removeFromLeft (gap);
    output.setBounds (top.removeFromRight (250));
    top.removeFromRight (gap);
    midi.setBounds (top.removeFromRight (150));
    top.removeFromRight (gap);
    oscillators.setBounds (top);

    area.removeFromTop (gap);

    // --- Logiikkarivi -------------------------------------------------------------
    auto logic = area.removeFromTop (logicRowHeight);
    gateA.setBounds (logic.removeFromLeft (300));
    logic.removeFromLeft (gap);
    gateB.setBounds (logic.removeFromLeft (300));
    logic.removeFromLeft (gap);
    shiftRegister.setBounds (logic);

    area.removeFromTop (gap);

    // --- Alarivi: takaisinkytkennät jakavat leveyden --------------------------------
    const int half = (area.getWidth() - gap) / 2;
    feedbackA.setBounds (area.removeFromLeft (half));
    area.removeFromLeft (gap);
    feedbackB.setBounds (area);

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

    auto area = shiftRegister.getContentArea();
    layoutRow (area, { registerKnobs[0], registerKnobs[1], registerKnobs[2], registerKnobs[3] });
}

void MainPanel::layoutFeedback (int index)
{
    auto& ui = feedbackUi[static_cast<std::size_t> (index)];
    auto area = ui.panel->getContentArea().withTrimmedTop (8);

    // Vasemmalla LED-rivit (SRC: 9 lähdettä, DST: 6 kohdetta), oikealla nupit.
    auto knobsArea = area.removeFromRight (240);
    area.removeFromRight (16);

    constexpr int ledWidth = 30;
    constexpr int labelWidth = 36;

    auto sourceRow = area.removeFromTop (30);
    ui.sourceLabel.setBounds (sourceRow.removeFromLeft (labelWidth).removeFromTop (14));
    for (auto* led : ui.sourceLeds)
        led->setBounds (sourceRow.removeFromLeft (ledWidth));

    area.removeFromTop (10);
    auto destRow = area.removeFromTop (30);
    ui.destLabel.setBounds (destRow.removeFromLeft (labelWidth).removeFromTop (14));
    for (auto* led : ui.destLeds)
        led->setBounds (destRow.removeFromLeft (ledWidth));

    layoutRow (knobsArea.withHeight (ui.source->getPreferredHeight()), { ui.source, ui.dest, ui.amount });
}

void MainPanel::layoutDrift()
{
    auto area = drift.getContentArea();

    // X/Y-LEDit rivissä ylhäällä, nupit allekkain.
    auto leds = area.removeFromTop (28);
    auto left = leds.removeFromLeft (leds.getWidth() / 2);
    driftLedX.setBounds (left.removeFromTop (12).withSizeKeepingCentre (11, 11));
    driftLedXLabel.setBounds (left);
    driftLedY.setBounds (leds.removeFromTop (12).withSizeKeepingCentre (11, 11));
    driftLedYLabel.setBounds (leds);

    const int h = area.getHeight() / 2;
    layoutRow (area.removeFromTop (h), { driftAmount });
    layoutRow (area, { driftCycle });
}

void MainPanel::layoutControl()
{
    auto area = control.getContentArea();
    cleanRaw->setBounds (area.removeFromBottom (22).reduced (6, 0));
    area.removeFromBottom (6);
    layoutRow (area, { tune, chaos });
}

void MainPanel::layoutOscillators()
{
    // Sarakkeet: Osc 1 | 1>2 | Osc 2 | 2>3 | ... | Osc 6.
    // Syvyysnupit ovat pienempiä ja hieman alempana (kuten mockupissa),
    // jolloin ketju 1 -> 6 näkyy suoraan.
    auto area = oscillators.getContentArea().withTrimmedTop (6);

    constexpr int oscColumn = 64;
    constexpr int depthColumn = 34;
    const int totalWidth = numOscillators * oscColumn + (numOscillators - 1) * depthColumn;
    auto row = area.withSizeKeepingCentre (totalWidth, area.getHeight());

    for (int i = 0; i < numOscillators; ++i)
    {
        const auto index = static_cast<std::size_t> (i);
        auto column = row.removeFromLeft (oscColumn);

        auto* knob = oscKnobs[index];
        knob->setBounds (column.removeFromTop (knob->getPreferredHeight())
                               .withSizeKeepingCentre (oscColumn, knob->getPreferredHeight()));
        column.removeFromTop (6);
        rangeSwitches[index]->setBounds (column.removeFromTop (20).reduced (6, 0));

        if (i < numOscillators - 1)
        {
            auto depthArea = row.removeFromLeft (depthColumn);
            auto* depth = depthKnobs[index];
            depth->setBounds (depthArea.withTrimmedTop (34).removeFromTop (depth->getPreferredHeight())
                                       .withSizeKeepingCentre (depthColumn + 8, depth->getPreferredHeight()));
        }
    }
}

void MainPanel::layoutMidi()
{
    auto area = midi.getContentArea();

    // NOTE-LED otsikkorivin oikeaan reunaan.
    auto titleRow = midi.getLocalBounds().reduced (Panel::innerPadding, 0).withTrimmedTop (10).withHeight (Panel::titleHeight);
    noteLed.setBounds (titleRow.removeFromRight (12).withSizeKeepingCentre (11, 11));
    noteLabel.setBounds (titleRow.removeFromRight (40));

    gateMode->setBounds (area.removeFromTop (24));
    area.removeFromTop (10);
    layoutRow (area.removeFromTop (attack->getPreferredHeight()), { attack, release });
}

void MainPanel::layoutOutput()
{
    auto area = output.getContentArea();

    // Ylhäällä Tap ja sen valinta-LEDit, alhaalla tasot ja Volume.
    auto tapRow = area.removeFromTop (tap->getPreferredHeight());
    tap->setBounds (tapRow.removeFromLeft (tap->getPreferredWidth()));
    tapRow.removeFromLeft (4);
    auto ledRow = tapRow.withSizeKeepingCentre (tapRow.getWidth(), 28);
    const int ledWidth = ledRow.getWidth() / static_cast<int> (tapLeds.size());
    for (auto* led : tapLeds)
        led->setBounds (ledRow.removeFromLeft (ledWidth));

    area.removeFromTop (6);
    layoutRow (area, { oscLevel, logicLevel, dacLevel, volume });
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
    noteLed.setBrightness (meters.gate.load());
    driftLedX.setBrightness (0.5f + 0.5f * meters.driftX.load());   // -1..+1 -> 0..1
    driftLedY.setBrightness (0.5f + 0.5f * meters.driftY.load());

    // Rekisterin bitit: vasemmalla vanhin (bitti 7), oikealla uusin (bitti 0)
    // -> uudet bitit tulevat oikealta ja liukuvat vasemmalle.
    const int bits = meters.registerBits.load();
    for (int i = 0; i < 8; ++i)
        registerBitLeds[static_cast<std::size_t> (i)].setBrightness (((bits >> (7 - i)) & 1) != 0 ? 1.0f : 0.0f);

    // Tap: infraääni-oskillaattorit (perustaajuus < 20 Hz) ohitetaan moottorissa
    // (I-030) -> LED katkoviivaisena ja painot lasketaan ilman niitä.
    const float tuneMultiplier = std::exp2 (toRealValue (spec (Param::tune),
                                            state.getRawParameterValue (spec (Param::tune).id)->load()) / 12.0f);
    std::vector<bool> tapSelected;
    for (std::size_t i = 0; i < tapSelectParams.size(); ++i)
    {
        bool selected = state.getRawParameterValue (spec (tapSelectParams[i]).id)->load() >= 0.5f;

        if (i < oscFreqParams.size())
        {
            const auto& freqSpec = spec (oscFreqParams[i]);
            const bool lowRange = toRealValue (spec (oscRangeParams[i]),
                                               state.getRawParameterValue (spec (oscRangeParams[i]).id)->load()) < 0.5f;
            const float hz = toRealValue (activeSpec (freqSpec, lowRange),
                                          state.getRawParameterValue (freqSpec.id)->load()) * tuneMultiplier;
            // Sama alaraja kuin moottorissa (HI >= 50 Hz, LO >= 0,05 Hz).
            const bool audible = juce::jmax (hz, lowRange ? 0.05f : 50.0f) >= 20.0f;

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
    for (std::size_t i = 0; i < tapLeds.size(); ++i)
        tapLeds[i]->setScanBrightness (tapWeights[i]);

    // Takaisinkytkentöjen LEDit: kirkkaus = skannauskohdan paino (kuten moottorissa).

    for (std::size_t k = 0; k < feedbackUi.size(); ++k)
    {
        auto& ui = feedbackUi[k];
        const bool a = (k == 0);
        updateScanLeds (a ? Param::fbASource : Param::fbBSource, fbSourceSelectParams[k], ui.sourceLeds);
        updateScanLeds (a ? Param::fbADest : Param::fbBDest, fbDestSelectParams[k], ui.destLeds);
    }
}

void MainPanel::updateScanLeds (Param positionParam, std::span<const Param> selectParams,
                                std::span<LedToggle* const> leds)
{
    std::vector<bool> selected;
    for (auto p : selectParams)
        selected.push_back (state.getRawParameterValue (spec (p).id)->load() >= 0.5f);

    const float normalised = state.getRawParameterValue (spec (positionParam).id)->load();
    const auto weights = computeScanWeights (toRealValue (spec (positionParam), normalised) / 100.0f, selected);

    for (std::size_t i = 0; i < leds.size(); ++i)
        leds[i]->setScanBrightness (weights[i]);
}
