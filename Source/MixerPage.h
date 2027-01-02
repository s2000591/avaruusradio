#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "UiComponents.h"

// -----------------------------------------------------------------------------
// MIXER-välilehti (v3, I-099): oskillaattorikohtaiset tasot.
//
// Tap valitsee, mistä kohtaa ketjua kuunnellaan; nämä tasot painottavat kunkin
// oskillaattorin osuutta sen jälkeen (myös ALL-summassa). Tasot eivät vaikuta
// FM-ketjuun, takaisinkytkentään, logiikkaan eivätkä rekisteriin. Automatisoitavissa,
// mutta eivät MOD-kohteita (kehittäjän päätös 23.11.2026). LOGIC-, DAC- ja Volume-nupit
// ovat samoja parametreja kuin pääsivulla.
// v4 build 3: oskillaattorikohtainen Pan ja M / S sekä kaksi RX-efektipaikkaa (kirjaston radioefektit).
// -----------------------------------------------------------------------------
class MixerPage final : public juce::Component,
                        private juce::Timer
{
public:
    explicit MixerPage (AvaruusradioProcessor& p)
        : processorRef (p)
    {
        auto& state = p.apvts;
        addAndMakeVisible (oscPanel);
        addAndMakeVisible (mixPanel);
        oscPanel.setZone (&UiTheme::zoneSound);
        mixPanel.setZone (&UiTheme::zoneOutput);

        for (std::size_t i = 0; i < oscLevels.size(); ++i)
        {
            oscLevels[i] = knobs.add (new Knob (state, oscLevelParams[i], "Osc " + juce::String (static_cast<int> (i) + 1), 48));
            oscPanel.addAndMakeVisible (oscLevels[i]);
            oscPanel.addAndMakeVisible (leds[i]);
            leds[i].setTooltip ("Is OSC " + juce::String (static_cast<int> (i) + 1)
                                + " heard through Tap (directly or in ALL)? Level only matters when it is.");
        }

        // v4: Pan ja mute / solo jokaiselle oskillaattorille.
        for (std::size_t i = 0; i < oscPans.size(); ++i)
        {
            const juce::String n (static_cast<int> (i) + 1);
            oscPans[i] = knobs.add (new Knob (state, oscPanParams[i], "Pan", 28));
            oscPanel.addAndMakeVisible (oscPans[i]);
            auto& m = muteButtons[i];
            auto& so = soloButtons[i];
            setButtonKind (m, "mute");
            setButtonKind (so, "solo");
            m.setButtonText ("M");
            so.setButtonText ("S");
            for (auto* b : { &m, &so })
            {
                b->setClickingTogglesState (true);
                oscPanel.addAndMakeVisible (b);
            }
            m.setTooltip ("Mute OSC " + n + " in the mix (FM, gates and the register still use it). Not saved.");
            so.setTooltip ("Solo OSC " + n + ": only soloed oscillators are heard in the mix. Not saved.");
            m.onClick  = [this, i] { processorRef.oscMute[i].store (muteButtons[i].getToggleState()); };
            so.onClick = [this, i] { processorRef.oscSolo[i].store (soloButtons[i].getToggleState()); };
        }

        // v4: RX 1 ja RX 2.
        for (std::size_t k = 0; k < rxUi.size(); ++k)
        {
            auto& ui = rxUi[k];
            const auto& p = rxSlotParams[k];
            addAndMakeVisible (ui.panel);
            ui.panel.setZone (&UiTheme::zoneOutput);
            ui.panel.setTitleText ("RX " + juce::String (static_cast<int> (k) + 1));
            ui.type = cycleButtons.add (new ChoiceCycleButton (state, p.type,
                { "OFF", "EME", "WHISTLER", "SSB", "AGC", "LINK", "SFERICS", "JAMMER", "DFS", "DEMUX" }));
            ui.type->setTooltip ("Effect type (click = next). EME: moon-bounce echo. WHISTLER: hits become falling whistles. "
                                 "SSB: mistuned frequency shift. AGC: receiver gain pumping, noise rises in quiet parts. "
                                 "LINK: weak deep-space link (dropouts, bit errors). SFERICS: atmospheric crackle. "
                                 "JAMMER: bubbling jammer tone. DFS: clocked digital filter. "
                                 "DEMUX: phaser whose setting jumps with Gate A, Gate B and the register bit.");
            ui.panel.addAndMakeVisible (ui.type);
            ui.mix = knobs.add (new Knob (state, p.mix, "Mix", 36));
            ui.a   = knobs.add (new Knob (state, p.a, "A", 36));
            ui.b   = knobs.add (new Knob (state, p.b, "B", 36));
            for (auto* knob : { ui.mix, ui.a, ui.b })
                ui.panel.addAndMakeVisible (knob);
        }

        logic  = knobs.add (new Knob (state, Param::logicLevel, "Logic", 40));
        dac    = knobs.add (new Knob (state, Param::dacLevel, "DAC", 40));
        volume = knobs.add (new Knob (state, Param::volume, "Volume", 48));
        // v4.1 (I-107): porttien omat tasot, samat nupit kuin GATE-paneeleissa.
        gateA = knobs.add (new Knob (state, Param::gateALevel, "Gate A", 32));
        gateB = knobs.add (new Knob (state, Param::gateBLevel, "Gate B", 32));
        for (auto* k : { gateA, gateB, logic, dac, volume })
            mixPanel.addAndMakeVisible (k);

        note.setText ("Signal chain: oscillators (Tap) -> level, pan, M / S -> + logic + DAC -> SUM / DIFF -> Tuner -> "
                      "Volume -> MIDI gate -> RX 1 -> RX 2 -> safety chain. Levels and pan weight each oscillator after Tap "
                      "(also in ALL); 100 % and centre = the sound as before. They do not change FM, feedback, gates or "
                      "the register. The effects come after the gate, so echoes ring out after the note. "
                      "Gate A, Gate B, Logic, DAC and Volume are the same knobs as on the MAIN page.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, UiTheme::muted);
        note.setFont (juce::FontOptions (12.0f));
        note.setJustificationType (juce::Justification::topLeft);
        addAndMakeVisible (note);

        startTimerHz (15);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        auto top = area.removeFromTop (290);   // v4: + Pan ja M / S
        mixPanel.setBounds (top.removeFromRight (330));
        top.removeFromRight (UiTheme::gap);
        oscPanel.setBounds (top);

        auto content = oscPanel.getContentArea().withTrimmedTop (8);
        const int column = content.getWidth() / static_cast<int> (oscLevels.size());
        for (std::size_t i = 0; i < oscLevels.size(); ++i)
        {
            auto cell = content.removeFromLeft (column);
            leds[i].setBounds (cell.removeFromTop (12).withSizeKeepingCentre (11, 11));
            cell.removeFromTop (6);
            oscLevels[i]->setBounds (cell.removeFromTop (oscLevels[i]->getPreferredHeight())
                                         .withSizeKeepingCentre (oscLevels[i]->getPreferredWidth() + 10,
                                                                 oscLevels[i]->getPreferredHeight()));
            cell.removeFromTop (4);
            oscPans[i]->setBounds (cell.removeFromTop (oscPans[i]->getPreferredHeight())
                                       .withSizeKeepingCentre (oscPans[i]->getPreferredWidth() + 6, oscPans[i]->getPreferredHeight()));
            cell.removeFromTop (4);
            auto buttons = cell.removeFromTop (22).withSizeKeepingCentre (48, 22);
            muteButtons[i].setBounds (buttons.removeFromLeft (22));
            buttons.removeFromLeft (4);
            soloButtons[i].setBounds (buttons.removeFromLeft (22));
        }

        auto mix = mixPanel.getContentArea().withTrimmedTop (26);
        // Ylhäällä Logic, DAC ja Volume, alhaalla porttien osuudet Logicista.
        auto levels = mix.removeFromTop (volume->getPreferredHeight() + 16);
        const int third = levels.getWidth() / 3;
        for (auto* k : { logic, dac, volume })
        {
            const auto cell = levels.removeFromLeft (third);
            k->setBounds (cell.getCentreX() - k->getPreferredWidth() / 2, levels.getY() + 48 - k->getDialSize(),
                          k->getPreferredWidth(), k->getPreferredHeight());
        }
        auto gates = mix.removeFromTop (gateA->getPreferredHeight());
        for (auto* k : { gateA, gateB })
            k->setBounds (gates.removeFromLeft (third).withSizeKeepingCentre (k->getPreferredWidth(), k->getPreferredHeight()));

        // v4: RX 1 | RX 2 rinnakkain.
        area.removeFromTop (UiTheme::gap);
        auto fxRow = area.removeFromTop (150);
        const int half = (fxRow.getWidth() - UiTheme::gap) / 2;
        for (std::size_t k = 0; k < rxUi.size(); ++k)
        {
            auto& ui = rxUi[k];
            ui.panel.setBounds (k == 0 ? fxRow.removeFromLeft (half) : fxRow.withTrimmedLeft (UiTheme::gap));
            auto titleRow = ui.panel.getLocalBounds().reduced (Panel::innerPadding, 0)
                                    .withTrimmedTop (9).withHeight (Panel::titleHeight + 2).withTrimmedLeft (52);
            ui.type->setBounds (titleRow.removeFromLeft (84));
            auto content = ui.panel.getContentArea().withTrimmedTop (6);
            const int third = content.getWidth() / 3;
            for (auto* knob : { ui.mix, ui.a, ui.b })
                knob->setBounds (content.removeFromLeft (third).withSizeKeepingCentre (knob->getPreferredWidth() + 10, knob->getPreferredHeight()));
        }

        area.removeFromTop (UiTheme::gap);
        note.setBounds (area.removeFromTop (60).reduced (4, 0));
    }

private:
    void timerCallback() override
    {
        for (auto* k : knobs)
            k->refreshValueText();

        // v4: RX-nuppien nimet efektityypin mukaan; OFF himmentää nupit.
        for (std::size_t k = 0; k < rxUi.size(); ++k)
        {
            auto& ui = rxUi[k];
            const int type = juce::roundToInt (toRealValue (spec (rxSlotParams[k].type),
                                 processorRef.apvts.getRawParameterValue (spec (rxSlotParams[k].type).id)->load()));
            if (type != ui.lastType)
            {
                ui.lastType = type;
                ui.a->setDisplayName (kfx::rxKnobName (type, 0));
                ui.b->setDisplayName (kfx::rxKnobName (type, 1));
                for (auto* knob : { ui.mix, ui.a, ui.b })
                    knob->setInactive (type == kfx::rxOff, "The effect slot is OFF: choose an effect type.");
            }
        }
        for (std::size_t i = 0; i < muteButtons.size(); ++i)
        {
            muteButtons[i].setToggleState (processorRef.oscMute[i].load(), juce::dontSendNotification);
            soloButtons[i].setToggleState (processorRef.oscSolo[i].load(), juce::dontSendNotification);
        }

        // Kuuluuko oskillaattori Tapin kautta (sama sääntö kuin pääsivun Tap-LEDeissä).
        auto& state = processorRef.apvts;
        auto real = [&state] (Param p) { return toRealValue (spec (p), state.getRawParameterValue (spec (p).id)->load()); };
        std::vector<bool> selected;
        for (auto p : tapSelectParams)
            selected.push_back (real (p) >= 0.5f);
        const auto weights = computeScanWeights (real (Param::tap) / 100.0f, selected);
        const float all = weights.back();
        for (std::size_t i = 0; i < leds.size(); ++i)
        {
            const float w = juce::jmax (weights[i], selected[i] ? all : 0.0f);
            leds[i].setBrightness (w);
            oscLevels[i]->setInactive (w < 0.001f, "Not heard through Tap: this level has no effect right now.");
        }
    }

    AvaruusradioProcessor& processorRef;
    Panel oscPanel { "MIXER  /  OSCILLATOR LEVELS", "after Tap" };
    Panel mixPanel { "LOGIC  /  DAC  /  VOLUME" };
    juce::OwnedArray<Knob> knobs;
    std::array<Knob*, numOscillators> oscLevels {};
    std::array<Led, numOscillators> leds;
    std::array<Knob*, numOscillators> oscPans {};
    std::array<juce::TextButton, numOscillators> muteButtons, soloButtons;
    struct RxUi
    {
        Panel panel { "RX" };
        ChoiceCycleButton* type = nullptr;
        Knob* mix = nullptr;
        Knob* a = nullptr;
        Knob* b = nullptr;
        int lastType = -1;
    };
    std::array<RxUi, numRxSlots> rxUi;
    juce::OwnedArray<ChoiceCycleButton> cycleButtons;
    Knob* gateA = nullptr;
    Knob* gateB = nullptr;
    Knob* logic = nullptr;
    Knob* dac = nullptr;
    Knob* volume = nullptr;
    juce::Label note;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixerPage)
};
