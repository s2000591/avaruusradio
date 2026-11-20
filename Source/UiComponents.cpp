#include "UiComponents.h"

// =============================================================================
// AvaruusLookAndFeel
// =============================================================================

AvaruusLookAndFeel::AvaruusLookAndFeel()
{
    using namespace UiTheme;

    // Vakiokomponenttien värit teemasta (ComboBox, Label, PopupMenu, ...).
    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::textColourId, title);
    setColour (juce::ComboBox::outlineColourId, headerLine);
    setColour (juce::ComboBox::arrowColourId, muted);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, title);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, knob);
    setColour (juce::PopupMenu::highlightedTextColourId, buttonOnText);
    setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonOnColourId, knob);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, buttonOnText);
}

void AvaruusLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle,
                                           juce::Slider& slider)
{
    using namespace UiTheme;

    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto centre = bounds.getCentre();

    // Arvorengas: ohut kaari nupin ympärillä (tausta + täytetty osuus).
    const float ringRadius = diameter * 0.5f - 1.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    juce::Path ringBack;
    ringBack.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (innerBorder);
    g.strokePath (ringBack, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path ringValue;
    ringValue.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.0f, startAngle, angle, true);
    g.setColour (accent.withAlpha (slider.isEnabled() ? 0.85f : 0.3f));
    g.strokePath (ringValue, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Nuppi: musta kiekko tummalla reunalla.
    const float knobRadius = diameter * 0.5f - 5.0f;
    g.setColour (knob);
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    g.setColour (knobEdge);
    g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

    // Osoitin: vaalea viiva keskeltä kohti reunaa.
    juce::Path pointerPath;
    const float pointerLength = knobRadius * 0.8f;
    pointerPath.addRoundedRectangle (-1.0f, -pointerLength, 2.0f, pointerLength, 1.0f);
    g.setColour (pointer);
    g.fillPath (pointerPath, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void AvaruusLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&, bool isMouseOver, bool isDown)
{
    using namespace UiTheme;

    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    g.setColour (on ? knob : (isMouseOver ? innerBorder.withAlpha (0.5f) : juce::Colours::transparentBlack));
    g.fillRoundedRectangle (bounds, 3.0f);

    g.setColour (isDown ? accent : headerLine);
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
}

// =============================================================================
// Panel
// =============================================================================

Panel::Panel (juce::String titleText, juce::String subtitleText)
    : title (std::move (titleText)), subtitle (std::move (subtitleText))
{
}

void Panel::paint (juce::Graphics& g)
{
    using namespace UiTheme;

    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (bounds, panelRadius);
    g.setColour (panelBorder);
    g.drawRoundedRectangle (bounds, panelRadius, 1.0f);

    // Otsikko: isot kirjaimet, harva kirjainväli (mockupissa Michroma-fontti).
    auto titleArea = getLocalBounds().reduced (innerPadding, 0).withTrimmedTop (10).withHeight (titleHeight);
    g.setColour (UiTheme::title);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold).withKerningFactor (0.16f));
    g.drawText (title, titleArea, juce::Justification::centredLeft, false);

    if (subtitle.isNotEmpty())
    {
        g.setColour (muted);
        g.setFont (juce::FontOptions (11.0f).withKerningFactor (0.08f));
        g.drawText (subtitle, titleArea, juce::Justification::centredRight, false);
    }
}

juce::Rectangle<int> Panel::getContentArea() const
{
    return getLocalBounds().reduced (innerPadding).withTrimmedTop (titleHeight);
}

// =============================================================================
// Led
// =============================================================================

void Led::setBrightness (float newBrightness)
{
    newBrightness = juce::jlimit (0.0f, 1.0f, newBrightness);
    if (std::abs (newBrightness - brightness) > 0.01f)
    {
        brightness = newBrightness;
        repaint();
    }
}

void Led::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float d = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto circle = juce::Rectangle<float> (d, d).withCentre (bounds.getCentre());

    // Mockupissa sammunut LED on 18 % kirkkaudella, palava 100 %.
    g.setColour (UiTheme::led.withAlpha (0.18f + 0.82f * brightness));
    g.fillEllipse (circle);
}
