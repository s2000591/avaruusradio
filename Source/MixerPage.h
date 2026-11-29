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
// ovat samoja parametreja kuin pääsivulla. Pan, mute/solo ja efektit tulevat v4:ssä (I-106).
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

        for (std::size_t i = 0; i < oscLevels.size(); ++i)
        {
            oscLevels[i] = knobs.add (new Knob (state, oscLevelParams[i], "Osc " + juce::String (static_cast<int> (i) + 1), 48));
            oscPanel.addAndMakeVisible (oscLevels[i]);
            oscPanel.addAndMakeVisible (leds[i]);
            leds[i].setTooltip ("Is OSC " + juce::String (static_cast<int> (i) + 1)
                                + " heard through Tap (directly or in ALL)? Level only matters when it is.");
        }

        logic  = knobs.add (new Knob (state, Param::logicLevel, "Logic", 40));
        dac    = knobs.add (new Knob (state, Param::dacLevel, "DAC", 40));
        volume = knobs.add (new Knob (state, Param::volume, "Volume", 48));
        for (auto* k : { logic, dac, volume })
            mixPanel.addAndMakeVisible (k);

        note.setText ("Tap picks where the FM chain is heard; these levels weight each oscillator after Tap "
                      "(also in ALL). 100 % = the sound as before. They do not change FM, feedback, gates or "
                      "the register. Logic, DAC and Volume are the same knobs as on the MAIN page. "
                      "Pan, mute / solo and effects: version 4.",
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
        auto top = area.removeFromTop (190);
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
            oscLevels[i]->setBounds (cell.withSizeKeepingCentre (oscLevels[i]->getPreferredWidth() + 10,
                                                                 oscLevels[i]->getPreferredHeight()));
        }

        auto mix = mixPanel.getContentArea().withTrimmedTop (26);
        const int third = mix.getWidth() / 3;
        for (auto* k : { logic, dac, volume })
            k->setBounds (mix.removeFromLeft (third).withSizeKeepingCentre (k->getPreferredWidth() + 10, k->getPreferredHeight()));

        area.removeFromTop (UiTheme::gap);
        note.setBounds (area.removeFromTop (60).reduced (4, 0));
    }

private:
    void timerCallback() override
    {
        for (auto* k : knobs)
            k->refreshValueText();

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
    Knob* logic = nullptr;
    Knob* dac = nullptr;
    Knob* volume = nullptr;
    juce::Label note;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixerPage)
};
