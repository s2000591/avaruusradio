#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ParamHelp.h"
#include "UiTheme.h"

// -----------------------------------------------------------------------------
// GUIDE-välilehti (M-34): yksi vieritettävä sivu vinkkejä. Teksti tulee
// ParamHelp.h:sta (guideSections), jotta kaikki ohjetekstit ovat yhdessä paikassa.
// Toteutus: vain luku -tilainen TextEditor (vieritys ja rivitys valmiina).
// -----------------------------------------------------------------------------
class GuidePage final : public juce::Component
{
public:
    GuidePage()
    {
        text.setMultiLine (true, true);
        text.setReadOnly (true);
        text.setCaretVisible (false);
        text.setScrollbarsShown (true);
        text.setBorder ({ 16, 28, 16, 28 });
        fill();
        addAndMakeVisible (text);
    }

    // Teksti väreineen; kutsutaan uudelleen, kun teema vaihtuu (v4.1).
    void fill()
    {
        text.clear();
        text.setColour (juce::TextEditor::backgroundColourId, UiTheme::panel);
        text.setColour (juce::TextEditor::outlineColourId, UiTheme::panelBorder);
        text.setColour (juce::TextEditor::focusedOutlineColourId, UiTheme::panelBorder);
        text.setColour (juce::TextEditor::textColourId, UiTheme::text);

        const juce::FontOptions headingFont = juce::FontOptions (14.0f, juce::Font::bold).withKerningFactor (0.12f);
        const juce::FontOptions bodyFont (14.0f);

        bool first = true;
        for (const auto& section : guideSections())
        {
            text.setFont (headingFont);
            text.setColour (juce::TextEditor::textColourId, UiTheme::title);
            text.insertTextAtCaret (juce::String (first ? "" : "\n") + section.heading + "\n");
            first = false;

            text.setFont (bodyFont);
            text.setColour (juce::TextEditor::textColourId, UiTheme::text);
            for (const auto* bullet : section.bullets)
                text.insertTextAtCaret (juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xa2  ")) + bullet + "\n");
        }
        text.moveCaretToTop (false);
    }

    void resized() override { text.setBounds (getLocalBounds()); }

private:
    juce::TextEditor text;
};
