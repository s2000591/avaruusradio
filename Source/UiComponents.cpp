#include "UiComponents.h"
#include "DevTestFocus.h"
#include "ParamHelp.h"
#include "WaveShape.h"

// =============================================================================
// AvaruusLookAndFeel
// =============================================================================

AvaruusLookAndFeel::AvaruusLookAndFeel()
{
    applyTheme();
}

void AvaruusLookAndFeel::applyTheme()
{
    // Perusvärit myös niille vakiokomponenteille, joita ei alla luetella (ALL-sivu, tooltipit).
    using Ui = juce::LookAndFeel_V4::ColourScheme::UIColour;
    auto scheme = juce::LookAndFeel_V4::getDarkColourScheme();
    scheme.setUIColour (Ui::windowBackground, UiTheme::background);
    scheme.setUIColour (Ui::widgetBackground, UiTheme::panel);
    scheme.setUIColour (Ui::menuBackground, UiTheme::panel);
    scheme.setUIColour (Ui::outline, UiTheme::headerLine);
    scheme.setUIColour (Ui::defaultText, UiTheme::text);
    scheme.setUIColour (Ui::defaultFill, UiTheme::accent);
    scheme.setUIColour (Ui::highlightedText, UiTheme::buttonOnText);
    scheme.setUIColour (Ui::highlightedFill, UiTheme::buttonOn);
    scheme.setUIColour (Ui::menuText, UiTheme::title);
    setColourScheme (scheme);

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
    setColour (juce::PopupMenu::highlightedBackgroundColourId, buttonOn);
    setColour (juce::PopupMenu::highlightedTextColourId, buttonOnText);
    setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonOnColourId, buttonOn);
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
    // Renkaan väri: oletuksena meripihka; nupille voi antaa oman värin
    // (esim. LO-oskillaattori = sininen, I-034).
    const auto ringColour = slider.isColourSpecified (juce::Slider::rotarySliderFillColourId)
                                ? slider.findColour (juce::Slider::rotarySliderFillColourId) : accent;
    g.setColour (ringColour.withAlpha (slider.isEnabled() ? 0.85f : 0.3f));
    g.strokePath (ringValue, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Modulaatio (v2): vihreä kaari nupin asennosta moduloituun kohtaan ja
    // piste moduloidussa kohdassa. Arvo tulee Knob::setModulationista.
    const float modPos = static_cast<float> (static_cast<double> (slider.getProperties().getWithDefault ("modPos", -1.0)));
    if (modPos >= 0.0f)
    {
        const float modAngle = startAngle + modPos * (endAngle - startAngle);
        juce::Path modArc;
        modArc.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.0f,
                              juce::jmin (angle, modAngle), juce::jmax (angle, modAngle), true);
        g.setColour (modulation);
        g.strokePath (modArc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto dot = centre.getPointOnCircumference (ringRadius, modAngle);
        g.fillEllipse (dot.x - 3.0f, dot.y - 3.0f, 6.0f, 6.0f);
    }

    // Nuppi: musta kiekko tummalla reunalla.
    const float knobRadius = diameter * 0.5f - 5.0f;
    g.setColour (knob);
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    g.setColour (knobEdge);
    g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

    // I-024: taajuuskaista sektorina kiekon pinnalla. Näyttää, kuinka laajalla alueella
    // oskillaattorin taajuus parhaillaan liikkuu (FM, takaisinkytkentä, Drift).
    const float bandLow = static_cast<float> (static_cast<double> (slider.getProperties().getWithDefault ("bandLow", -1.0)));
    const float bandHigh = static_cast<float> (static_cast<double> (slider.getProperties().getWithDefault ("bandHigh", -1.0)));
    if (bandHigh > bandLow && bandLow >= 0.0f)
    {
        const float from = startAngle + bandLow * (endAngle - startAngle), to = startAngle + bandHigh * (endAngle - startAngle);
        juce::Path band;
        band.addPieSegment (centre.x - knobRadius + 1.5f, centre.y - knobRadius + 1.5f, 2.0f * knobRadius - 3.0f, 2.0f * knobRadius - 3.0f,
                            from, to, 0.5f);
        g.setColour (accent.withAlpha (slider.isEnabled() ? 0.55f : 0.25f));
        g.fillPath (band);
    }

    // Osoitin: vaalea viiva keskeltä kohti reunaa.
    juce::Path pointerPath;
    const float pointerLength = knobRadius * 0.8f;
    pointerPath.addRoundedRectangle (-1.0f, -pointerLength, 2.0f, pointerLength, 1.0f);
    g.setColour (pointer);
    g.fillPath (pointerPath, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

static bool isSmallBox (const juce::ComboBox& box) { return box.getHeight() <= 22; }

juce::Font AvaruusLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return isSmallBox (box) ? juce::Font (juce::FontOptions (11.5f)) : LookAndFeel_V4::getComboBoxFont (box);
}

void AvaruusLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    LookAndFeel_V4::positionComboBoxText (box, label);
    if (! isSmallBox (box))
        return;
    label.setBorderSize ({ 0, 5, 0, 0 });
    label.setMinimumHorizontalScale (0.65f);
    label.setBounds (1, 1, box.getWidth() - 15, box.getHeight() - 2);
}

void AvaruusLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    if (! isSmallBox (box))
    {
        LookAndFeel_V4::drawComboBox (g, width, height, isButtonDown, buttonX, buttonY, buttonW, buttonH, box);
        return;
    }
    const auto bounds = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f);
    g.setColour (UiTheme::panel);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (UiTheme::headerLine);
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    const float x = static_cast<float> (width) - 9.0f, y = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (x - 3.5f, y - 1.75f);
    arrow.lineTo (x, y + 1.75f);
    arrow.lineTo (x + 3.5f, y - 1.75f);
    g.setColour (UiTheme::muted.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
    g.strokePath (arrow, juce::PathStrokeType (1.5f));
}

void AvaruusLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                            bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                                            bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                                            const juce::Drawable* icon, const juce::Colour* textColour)
{
    // Ryhmän taustasävy (I-090): väri on taustaa varten, ei tekstiä.
    if (textColour != nullptr && ! isSeparator)
    {
        g.setColour (*textColour);
        g.fillRect (area);
    }
    LookAndFeel_V4::drawPopupMenuItem (g, area, isSeparator, isActive, isHighlighted, isTicked,
                                       hasSubMenu, text, shortcutKeyText, icon, nullptr);
}

void AvaruusLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area,
                                                     const juce::String& sectionName)
{
    // Ryhmän otsikko: pieni ja himmeä kuten paneelien otsikot.
    g.setColour (UiTheme::muted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawFittedText (sectionName.toUpperCase(), area.reduced (8, 0).withTrimmedTop (4),
                      juce::Justification::bottomLeft, 1);
}

void AvaruusLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&, bool isMouseOver, bool isDown)
{
    using namespace UiTheme;

    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();
    const auto kind = button.getProperties()["kind"].toString();

    if (kind == "tab")
    {
        // Välilehti: ei kehystä; valittu on kevyesti sävytetty ja alleviivattu.
        if (on || isMouseOver)
        {
            g.setColour (title.withAlpha (on ? 0.11f : 0.06f));
            g.fillRect (bounds);
        }
        g.setColour (on ? accent : headerLine);
        g.fillRect (bounds.withTop (bounds.getBottom() - (on ? 2.0f : 1.0f)));
        if (button.getProperties().getWithDefault ("dot", false))
        {
            g.setColour (led);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withPosition (bounds.getRight() - 6.5f, bounds.getY() + 1.5f));
        }
        return;
    }
    if (kind == "mode")
    {
        // Moodin valinta (klikkaus = seuraava): ei päälle/pois-tilaa, joten ei tummaa täyttöä.
        g.setColour (title.withAlpha (isMouseOver ? 0.13f : 0.07f));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (isDown ? accent : headerLine);
        g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
        return;
    }

    // Toisiinsa liitetyt painikkeet (esim. välilehtiryhmä): liitetyn reunan
    // kulmat suoriksi, jolloin painikkeet näyttävät yhdeltä segmenttiryhmältä.
    const bool left  = button.isConnectedOnLeft();
    const bool right = button.isConnectedOnRight();
    juce::Path shape;
    shape.addRoundedRectangle (bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), 3.0f, 3.0f,
                               ! left, ! right, ! left, ! right);

    const auto onColour = kind == "solo" ? accent : kind == "mute" ? lfo : buttonOn;
    g.setColour (on ? onColour : (isMouseOver ? innerBorder.withAlpha (0.5f) : juce::Colours::transparentBlack));
    g.fillPath (shape);

    g.setColour (isDown ? accent : headerLine);
    g.strokePath (shape, juce::PathStrokeType (1.0f));
    if (button.getProperties().getWithDefault ("dot", false))
    {
        g.setColour (on ? buttonOnText : led);
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withPosition (bounds.getRight() - 7.5f, bounds.getY() + 2.5f));
    }
}

void AvaruusLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    using namespace UiTheme;
    const auto kind = button.getProperties()["kind"].toString();
    const bool on = button.getToggleState();
    auto colour = on ? buttonOnText : text;
    if (kind == "tab")       colour = on ? title : muted;
    else if (kind == "mode") colour = title;
    else if (on && kind == "solo") colour = readable (buttonOnText, accent, 4.5f);
    else if (on && kind == "mute") colour = readable (buttonOnText, lfo, 4.5f);

    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (colour.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (3, 1),
                      juce::Justification::centred, 1, 0.7f);
}

void setButtonKind (juce::Button& button, const char* kind)
{
    button.getProperties().set ("kind", kind);
}

void setTabDot (juce::Button& button, bool on)
{
    if (static_cast<bool> (button.getProperties().getWithDefault ("dot", false)) != on)
    {
        button.getProperties().set ("dot", on);
        button.repaint();
    }
}

void recolourTree (juce::Component& root)
{
    // Ensimmäisellä kerralla komponentissa on vielä oletusteeman väri: siitä
    // tunnistetaan värin rooli, joka jää talteen. Sen jälkeen väri haetaan roolin mukaan.
    static constexpr int ids[] { juce::Label::textColourId };
    for (const int id : ids)
    {
        const juce::Identifier key ("themeRole" + juce::String (id));
        if (! root.getProperties().contains (key) && root.isColourSpecified (id))
        {
            const auto colour = root.findColour (id);
            for (std::size_t i = 0; i < UiTheme::slots.size(); ++i)
                if (UiTheme::slots[i] != nullptr && UiTheme::radioTheme[i] == colour)
                {
                    root.getProperties().set (key, static_cast<int> (i));
                    break;
                }
        }
        if (root.getProperties().contains (key))
            root.setColour (id, *UiTheme::slots[static_cast<std::size_t> (static_cast<int> (root.getProperties()[key]))]);
    }
    for (auto* child : root.getChildren())
        recolourTree (*child);
}

// =============================================================================
// Panel
// =============================================================================

Panel::Panel (juce::String titleText, juce::String subtitleText)
    : title (std::move (titleText)), subtitle (std::move (subtitleText))
{
}

void Panel::setFrameless (bool shouldBeFrameless)
{
    frameless = shouldBeFrameless;
    setInterceptsMouseClicks (! frameless, true);
    repaint();
}

void Panel::paint (juce::Graphics& g)
{
    using namespace UiTheme;

    if (frameless)
    {
        // Vain otsikko (alipaneeli isomman paneelin sisällä).
        auto titleArea = getLocalBounds().reduced (innerPadding, 0).withTrimmedTop (10).withHeight (titleHeight);
        g.setColour (UiTheme::title);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold).withKerningFactor (0.16f));
        g.drawText (title, titleArea, juce::Justification::centredLeft, false);
        return;
    }

    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (bounds, panelRadius);
    g.setColour (panelBorder);
    g.drawRoundedRectangle (bounds, panelRadius, 1.0f);

    // Ryhmän tunnusväri: pieni palkki otsikon edessä (v4.1).
    if (zone != nullptr)
    {
        g.setColour (*zone);
        g.fillRoundedRectangle (5.0f, 13.0f, 3.0f, 12.0f, 1.5f);
    }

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

// =============================================================================
// Knob
// =============================================================================

Knob::Knob (APVTS& state, Param param, juce::String displayName, int diameter, bool shouldShowUnit)
    : parameter (*state.getParameter (spec (param).id)),
      knobSize (diameter),
      isFocused (isTestFocus (param)),
      showUnit (shouldShowUnit)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);

    // Kytkentä parametriin: nuppi liikuttaa parametria ja päinvastoin
    // (esim. DAW-automaatio liikuttaa nuppia).
    attachment = std::make_unique<APVTS::SliderAttachment> (state, spec (param).id, slider);
    slider.setDoubleClickReturnValue (true, parameter.getDefaultValue());
    helpText = paramHelp (param);
    slider.setTooltip (helpText);
    slider.onValueChange = [this] { refreshValueText(); };

    valueLabel.setJustificationType (juce::Justification::centred);
    valueLabel.setColour (juce::Label::textColourId, UiTheme::value);
    valueLabel.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
    valueLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (valueLabel);

    nameLabel.setText (displayName.toUpperCase(), juce::dontSendNotification);
    nameLabel.setJustificationType (juce::Justification::centred);
    nameLabel.setColour (juce::Label::textColourId, UiTheme::text);
    nameLabel.setFont (juce::FontOptions (11.0f).withKerningFactor (0.06f));
    nameLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (nameLabel);

    refreshValueText();
}

void Knob::refreshValueText()
{
    juce::String text = parameter.getCurrentValueAsText();
    // Yli sekunnin ms-arvot sekunteina ("1.41 s"), jotta ne mahtuvat nupin alle.
    if (showUnit && parameter.getLabel() == "ms" && text.getFloatValue() >= 1000.0f)
        text = juce::String (text.getFloatValue() / 1000.0f, 2) + " s";
    else if (showUnit && parameter.getLabel().isNotEmpty())
        text << " " << parameter.getLabel();

    if (valueLabel.getText() != text)
        valueLabel.setText (text, juce::dontSendNotification);
}

void Knob::resized()
{
    auto area = getLocalBounds();
    slider.setBounds (area.removeFromTop (knobSize + 6).withSizeKeepingCentre (knobSize + 6, knobSize + 6));
    // v4.1: teksti pysyy oman nupin leveydessä ja tiivistyy tarvittaessa (ennen se leikkautui).
    for (auto* label : { &valueLabel, &nameLabel, &infoLabel })
    {
        label->setBorderSize ({});
        label->setMinimumHorizontalScale (0.7f);
    }
    valueLabel.setBounds (area.removeFromTop (12).reduced (getWidth() < 50 ? 2 : 0, 0));
    nameLabel.setBounds (valueLabel.isVisible() ? area.removeFromTop (12) : valueLabel.getBounds());
    infoLabel.setBounds (area.removeFromTop (12));
}

void Knob::paint (juce::Graphics& g)
{
    // Testikorostus: meripihkainen kehys nupin ympärillä.
    if (isFocused)
    {
        g.setColour (UiTheme::accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f, 1.5f);
    }
}

// =============================================================================
// ChoiceSwitch
// =============================================================================

ChoiceSwitch::ChoiceSwitch (APVTS& state, Param param, juce::StringArray optionNames)
    : numOptions (optionNames.size())
{
    auto& parameter = *state.getParameter (spec (param).id);

    for (int i = 0; i < numOptions; ++i)
    {
        auto* button = buttons.add (new juce::TextButton (optionNames[i]));
        button->setClickingTogglesState (false);
        button->setTooltip (paramHelp (param));
        button->onClick = [this, i]
        {
            // Valinta i -> 0–1-arvo (esim. 2 vaihtoehtoa: 0 tai 1).
            const float normalised = numOptions > 1 ? static_cast<float> (i) / static_cast<float> (numOptions - 1) : 0.0f;
            attachment->setValueAsCompleteGesture (normalised);
        };
        addAndMakeVisible (button);
    }

    // ParameterAttachment kutsuu update-funktiota aina, kun parametri muuttuu.
    attachment = std::make_unique<juce::ParameterAttachment> (parameter, [this] (float v) { update (v); });
    attachment->sendInitialUpdate();
}

void ChoiceSwitch::update (float normalisedValue)
{
    const int selected = juce::roundToInt (normalisedValue * static_cast<float> (numOptions - 1));
    selectedIndex = selected;
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == selected, juce::dontSendNotification);
}

void ChoiceSwitch::setLiveIndex (int index)
{
    if (index != liveIndex)
    {
        liveIndex = index;
        repaint();
    }
}

void ChoiceSwitch::paintOverChildren (juce::Graphics& g)
{
    // Modulaation hetkellinen valinta vihreällä kehyksellä (kuten nuppien modulaatiorengas).
    if (liveIndex < 0 || liveIndex >= buttons.size() || liveIndex == selectedIndex)
        return;
    g.setColour (UiTheme::modulation);
    g.drawRoundedRectangle (buttons[liveIndex]->getBounds().toFloat().reduced (1.0f), 3.0f, 2.0f);
}

// =============================================================================
// LockToggle (v3, I-091)
// =============================================================================

LockToggle::LockToggle (APVTS& state, Param param)
    : juce::Button ("Lock")
{
    setClickingTogglesState (true);
    attachment = std::make_unique<APVTS::ButtonAttachment> (state, spec (param).id, *this);
    setTooltip (paramHelp (param));
}

void LockToggle::paintButton (juce::Graphics& g, bool isMouseOver, bool)
{
    const bool locked = getToggleState();
    auto area = getLocalBounds().toFloat().withSizeKeepingCentre (9.0f, 11.0f);
    const auto colour = locked ? UiTheme::value : UiTheme::ledOffBorder.withAlpha (isMouseOver ? 1.0f : 0.7f);

    // Sanka: suljettuna molemmat jalat rungossa, auki oikea jalka irti.
    auto body = area.removeFromBottom (6.0f);
    juce::Path shackle;
    const float left = body.getX() + 1.5f, right = body.getRight() - 1.5f;
    const float top = area.getY() + 0.5f, bottom = body.getY();
    shackle.startNewSubPath (left, bottom);
    shackle.lineTo (left, top + 2.5f);
    shackle.quadraticTo (left, top, (left + right) * 0.5f, top);
    shackle.quadraticTo (right, top, right, top + 2.5f);
    shackle.lineTo (right, locked ? bottom : top + 3.5f);
    g.setColour (colour);
    g.strokePath (shackle, juce::PathStrokeType (1.3f));
    if (locked)
        g.fillRoundedRectangle (body, 1.0f);
    else
        g.drawRoundedRectangle (body.reduced (0.5f), 1.0f, 1.0f);
}

// =============================================================================
// StepSliders (v3, I-105)
// =============================================================================

StepSliders::StepSliders (APVTS& state, std::array<Param, 8> stepParams)
    : apvts (state)
{
    for (std::size_t i = 0; i < params.size(); ++i)
        params[i] = apvts.getParameter (spec (stepParams[i]).id);
    setTooltip ("STEPS: drag a bar to set the step value (up = +, down = -). Double-click = 0. "
                "The lit bar is the current step; Length dims the steps that are skipped.");
    setRepaintsOnMouseActivity (false);
}

StepSliders::~StepSliders() = default;

void StepSliders::setState (int currentStep, int newLength)
{
    bool changed = currentStep != current || newLength != length;
    current = currentStep;
    length = newLength;
    for (std::size_t i = 0; i < params.size(); ++i)
    {
        const float v = params[i]->getValue();
        changed = changed || std::abs (v - lastValues[i]) > 1.0e-4f;
        lastValues[i] = v;
    }
    if (changed)
        repaint();
}

int StepSliders::stepAt (float x) const
{
    return juce::jlimit (0, 7, static_cast<int> (x / (static_cast<float> (getWidth()) / 8.0f)));
}

void StepSliders::paint (juce::Graphics& g)
{
    const float w = static_cast<float> (getWidth()) / 8.0f;
    const float h = static_cast<float> (getHeight());
    const float mid = h * 0.5f;
    for (int i = 0; i < 8; ++i)
    {
        const auto cell = juce::Rectangle<float> (w * static_cast<float> (i), 0.0f, w, h).reduced (1.5f, 0.0f);
        const bool active = i < length;
        const float alpha = active ? 1.0f : 0.3f;

        g.setColour (UiTheme::panelBorder.withAlpha (alpha));
        g.drawRoundedRectangle (cell, 2.0f, 1.0f);
        g.drawHorizontalLine (juce::roundToInt (mid), cell.getX(), cell.getRight());

        // Arvo -1..1 -> palkki keskiviivasta ylös tai alas.
        const float value = params[static_cast<std::size_t> (i)]->getValue() * 2.0f - 1.0f;
        const float y = mid - value * (mid - 2.0f);
        auto bar = juce::Rectangle<float>::leftTopRightBottom (cell.getX() + 1.5f, juce::jmin (y, mid),
                                                               cell.getRight() - 1.5f, juce::jmax (y, mid));
        const bool isCurrent = active && i == current;
        g.setColour ((isCurrent ? UiTheme::led : UiTheme::value).withAlpha (alpha * (isCurrent ? 1.0f : 0.8f)));
        g.fillRect (bar.withHeight (juce::jmax (bar.getHeight(), 1.5f)));
    }
}

void StepSliders::setFromMouse (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;
    const float normalised = juce::jlimit (0.0f, 1.0f, 1.0f - static_cast<float> (e.y) / static_cast<float> (juce::jmax (1, getHeight())));
    params[static_cast<std::size_t> (dragging)]->setValueNotifyingHost (normalised);
    repaint();
}

void StepSliders::mouseDown (const juce::MouseEvent& e)
{
    dragging = stepAt (static_cast<float> (e.x));
    params[static_cast<std::size_t> (dragging)]->beginChangeGesture();
    setFromMouse (e);
}

void StepSliders::mouseDrag (const juce::MouseEvent& e)
{
    // Vaakasuunnassa vetäminen siirtyy viereisiin palkkeihin (piirretään käyrä).
    const int step = stepAt (static_cast<float> (e.x));
    if (step != dragging)
    {
        params[static_cast<std::size_t> (dragging)]->endChangeGesture();
        dragging = step;
        params[static_cast<std::size_t> (dragging)]->beginChangeGesture();
    }
    setFromMouse (e);
}

void StepSliders::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0)
        params[static_cast<std::size_t> (dragging)]->endChangeGesture();
    dragging = -1;
}

void StepSliders::mouseDoubleClick (const juce::MouseEvent& e)
{
    auto* p = params[static_cast<std::size_t> (stepAt (static_cast<float> (e.x)))];
    p->beginChangeGesture();
    p->setValueNotifyingHost (0.5f);
    p->endChangeGesture();
    repaint();
}

void ChoiceSwitch::resized()
{
    auto area = getLocalBounds();
    if (vertical)
    {
        // Allekkain: viimeinen vaihtoehto (esim. HI) ylimpänä, kuten kytkimessä.
        const int height = area.getHeight() / juce::jmax (1, numOptions);
        for (int i = buttons.size() - 1; i >= 0; --i)
            buttons[i]->setBounds (area.removeFromTop (height));
        return;
    }
    const int width = area.getWidth() / juce::jmax (1, numOptions);
    for (auto* button : buttons)
        button->setBounds (area.removeFromLeft (width));
}

// =============================================================================
// ChoiceCycleButton
// =============================================================================

StepButtons::StepButtons (juce::ComboBox& box, const juce::String& what)
    : comboBox (box)
{
    prevButton.setTooltip ("Previous " + what);
    nextButton.setTooltip ("Next " + what);
    prevButton.onClick = [this] { step (-1); };
    nextButton.onClick = [this] { step (+1); };
    for (auto* b : { &prevButton, &nextButton })
    {
        b->setConnectedEdges (b == &prevButton ? juce::Button::ConnectedOnRight : juce::Button::ConnectedOnLeft);
        addAndMakeVisible (*b);
    }
}

void StepButtons::resized()
{
    auto area = getLocalBounds();
    prevButton.setBounds (area.removeFromLeft (area.getWidth() / 2));
    nextButton.setBounds (area);
}

void StepButtons::step (int direction)
{
    const int n = comboBox.getNumItems();
    if (n <= 0)
        return;

    // Ei valintaa (esim. tiedostosta ladattu preset): eteenpäin = ensimmäinen, taaksepäin = viimeinen.
    const int current = comboBox.getSelectedItemIndex();
    const int next = current < 0 ? (direction > 0 ? 0 : n - 1)
                                 : (current + direction + n) % n;
    comboBox.setSelectedItemIndex (next, juce::sendNotificationSync);
}

ChoiceCycleButton::ChoiceCycleButton (APVTS& state, Param param, juce::StringArray optionNames)
    : names (std::move (optionNames))
{
    setClickingTogglesState (false);
    setTooltip (paramHelp (param));
    // Kaksi samaa nimeä = päälle/pois-painike (KEYS, MONO); muuten moodin valitsin.
    if (! (names.size() == 2 && names[0] == names[1]))
        setButtonKind (*this, "mode");
    onClick = [this]
    {
        // Seuraava valinta, viimeisen jälkeen takaisin ensimmäiseen.
        const int count = juce::jmax (1, names.size());
        const int next = (selected + 1) % count;
        attachment->setValueAsCompleteGesture (count > 1 ? static_cast<float> (next) / static_cast<float> (count - 1) : 0.0f);
    };

    attachment = std::make_unique<juce::ParameterAttachment> (*state.getParameter (spec (param).id),
                                                             [this] (float v) { update (v); });
    attachment->sendInitialUpdate();
}

void ChoiceCycleButton::update (float normalisedValue)
{
    selected = juce::jlimit (0, juce::jmax (0, names.size() - 1),
                             juce::roundToInt (normalisedValue * static_cast<float> (names.size() - 1)));
    setButtonText (names[selected]);
    setToggleState (selected != 0, juce::dontSendNotification);
}

// =============================================================================
// LedToggle
// =============================================================================

LedToggle::LedToggle (APVTS& state, Param param, juce::String shortName)
    : juce::Button (shortName)
{
    setClickingTogglesState (true);
    attachment = std::make_unique<APVTS::ButtonAttachment> (state, spec (param).id, *this);
    helpText = paramHelp (param);
    setTooltip (helpText);
}

void LedToggle::setScanBrightness (float newBrightness)
{
    newBrightness = juce::jlimit (0.0f, 1.0f, newBrightness);
    if (std::abs (newBrightness - scanBrightness) > 0.01f)
    {
        scanBrightness = newBrightness;
        repaint();
    }
}

void LedToggle::setUnavailable (bool shouldBeUnavailable, const juce::String& reason)
{
    if (unavailable != shouldBeUnavailable)
    {
        unavailable = shouldBeUnavailable;
        repaint();
    }
    setStatusText (shouldBeUnavailable ? reason : juce::String());
}

void LedToggle::setStatusText (const juce::String& status)
{
    const auto tooltipText = status.isNotEmpty() ? status + "\n\n" + helpText : helpText;
    if (getTooltip() != tooltipText)
        setTooltip (tooltipText);
}

void LedToggle::paintButton (juce::Graphics& g, bool isMouseOver, bool)
{
    using namespace UiTheme;

    auto area = getLocalBounds();
    const auto ledArea = area.removeFromTop (12).toFloat().withSizeKeepingCentre (10.0f, 10.0f);
    const bool on = getToggleState();

    if (on && unavailable)
    {
        // Valittu mutta ohitettu: katkoviivainen rengas, ei täyttöä.
        juce::Path ring;
        ring.addEllipse (ledArea.reduced (0.5f));
        juce::Path dashed;
        const float dashes[] { 2.0f, 2.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, ring, dashes, 2);
        g.setColour (accent.withAlpha (0.7f));
        g.fillPath (dashed);
    }
    else
    {
        if (on)
        {
            g.setColour (led.withAlpha (0.18f + 0.82f * scanBrightness));
            g.fillEllipse (ledArea);
        }
        g.setColour (on ? accent : (isMouseOver ? muted : ledOffBorder));
        g.drawEllipse (ledArea.reduced (0.5f), 1.0f);
    }

    g.setColour (on && ! unavailable ? title : muted);
    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
    g.drawText (getButtonText(), area, juce::Justification::centredTop, false);
}

// =============================================================================
// Skannauksen painot (sama sääntö kuin AudioEngine::scanWeights)
// =============================================================================

std::vector<float> computeScanWeights (float position, const std::vector<bool>& selected)
{
    std::vector<float> weights (selected.size(), 0.0f);
    std::vector<int> chosen;
    for (int i = 0; i < static_cast<int> (selected.size()); ++i)
        if (selected[static_cast<size_t> (i)])
            chosen.push_back (i);

    if (chosen.empty())
        return weights;
    if (chosen.size() == 1)
    {
        weights[static_cast<size_t> (chosen[0])] = 1.0f;
        return weights;
    }

    const float scaled = juce::jlimit (0.0f, 1.0f, position) * static_cast<float> (chosen.size() - 1);
    const int index = juce::jlimit (0, static_cast<int> (chosen.size()) - 2, static_cast<int> (scaled));
    const float fraction = scaled - static_cast<float> (index);

    weights[static_cast<size_t> (chosen[static_cast<size_t> (index)])]     = 1.0f - fraction;
    weights[static_cast<size_t> (chosen[static_cast<size_t> (index + 1)])] = fraction;
    return weights;
}

// =============================================================================
// Himmennys (I-023): ei vaikutusta kuuluvaan ääneen
// =============================================================================

namespace
{
    constexpr float inactiveAlpha = 0.45f;
}

void Panel::setInactive (bool shouldBeInactive, const juce::String& reason)
{
    setAlpha (shouldBeInactive ? Hints::dimAlpha (inactiveAlpha) : 1.0f);
    setTooltip (shouldBeInactive ? reason : juce::String());
}

void Knob::setDisplayName (const juce::String& name)
{
    if (nameLabel.getText() != name.toUpperCase())
        nameLabel.setText (name.toUpperCase(), juce::dontSendNotification);
}

void Knob::setInactive (bool shouldBeInactive, const juce::String& reason)
{
    setAlpha (shouldBeInactive ? Hints::dimAlpha (inactiveAlpha) : 1.0f);
    // Himmennettynä ensin syy, sitten selitys.
    slider.setTooltip (shouldBeInactive && reason.isNotEmpty() ? reason + "\n\n" + helpText : helpText);
}

// =============================================================================
// GateTable (I-047)
// =============================================================================

void GateTable::update (int newType, const std::array<std::atomic<std::uint32_t>, 4>& counters)
{
    std::array<std::uint32_t, 4> delta {};
    std::uint32_t total = 0;
    for (std::size_t i = 0; i < 4; ++i)
    {
        const auto now = counters[i].load();
        delta[i] = now - previous[i];
        previous[i] = now;
        total += delta[i];
    }
    bool changed = newType != type;
    type = newType;
    for (std::size_t i = 0; i < 4; ++i)
    {
        const float target = total > 0 ? static_cast<float> (delta[i]) / static_cast<float> (total) : 0.0f;
        const float next = share[i] + 0.35f * (target - share[i]);
        changed = changed || std::abs (next - share[i]) > 0.004f;
        share[i] = next;
    }
    if (changed)
        repaint();
}

void GateTable::paint (juce::Graphics& g)
{
    // Neljä ruutua = tulojen yhdistelmät 00, 01, 10, 11. Täysi väri = lähtö 1, kehys = lähtö 0.
    // Alla oleva palkki = kuinka suuren osan ajasta yhdistelmä on voimassa.
    static constexpr int truth[6] { 0b0110, 0b1001, 0b1000, 0b0111, 0b1110, 0b0001 };   // XOR XNOR AND NAND OR NOR
    const int bits = truth[static_cast<std::size_t> (juce::jlimit (0, 5, type))];
    const float cell = static_cast<float> (getWidth()) / 4.0f;
    for (int i = 0; i < 4; ++i)
    {
        const bool high = ((bits >> i) & 1) != 0;
        const float amount = share[static_cast<std::size_t> (i)];
        const auto box = juce::Rectangle<float> (cell * static_cast<float> (i) + 1.0f, 0.0f, cell - 2.0f, 11.0f);
        const float alpha = 0.18f + 0.82f * juce::jmin (1.0f, amount * 2.2f);
        g.setColour (UiTheme::led.withAlpha (alpha));
        if (high)
            g.fillRoundedRectangle (box, 2.0f);
        else
            g.drawRoundedRectangle (box.reduced (0.5f), 2.0f, 1.0f);
        g.setColour (UiTheme::innerBorder);
        g.fillRect (box.getX(), 13.5f, box.getWidth(), 2.0f);
        g.setColour (UiTheme::value);
        g.fillRect (box.getX(), 13.5f, box.getWidth() * juce::jlimit (0.0f, 1.0f, amount), 2.0f);
    }
}

// =============================================================================
// XyScope (I-031)
// =============================================================================

XyScope::XyScope()
{
    // Hiiri sallittu, jotta tooltip näkyy (näyttö ei reagoi klikkauksiin).
}

void XyScope::push (float x, float y)
{
    history[static_cast<std::size_t> (writeIndex)] = { juce::jlimit (-1.0f, 1.0f, x), juce::jlimit (-1.0f, 1.0f, y) };
    writeIndex = (writeIndex + 1) % historyLength;
    count = juce::jmin (count + 1, historyLength);
    repaint();
}

void CellRow::setState (int cells, int tapCell, int tap2Cell, bool flash)
{
    if (cells == cellBits && tapCell == tap && tap2Cell == tap2 && flash == tapFlash)
        return;
    cellBits = cells;
    tap = tapCell;
    tap2 = tap2Cell;
    tapFlash = flash;
    repaint();
}

void CellRow::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float cellWidth = bounds.getWidth() / static_cast<float> (numCells);
    for (int i = 0; i < numCells; ++i)
    {
        const auto cell = juce::Rectangle<float> (bounds.getX() + cellWidth * static_cast<float> (i), bounds.getY(),
                                                  cellWidth, bounds.getHeight()).reduced (1.0f, 1.0f);
        const bool alive = ((cellBits >> i) & 1) != 0;
        g.setColour (alive ? UiTheme::led : UiTheme::led.withAlpha (0.12f));
        g.fillRoundedRectangle (cell, 2.0f);
        if (i == tap)
        {
            g.setColour (tapFlash ? UiTheme::title : UiTheme::accent);
            g.drawRoundedRectangle (cell.expanded (0.5f), 2.0f, 1.5f);
        }
        if (i == tap2)
        {
            // Sama solu kuin Tap 1: sininen kehys oranssin ulkopuolelle, jotta molemmat näkyvät.
            g.setColour (tapFlash ? UiTheme::title : UiTheme::lfo);
            g.drawRoundedRectangle (cell.expanded (i == tap ? 2.0f : 0.5f), 2.0f, 1.5f);
        }
    }
}

void CellRow::mouseDown (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, numCells - 1, static_cast<int> (e.position.x / (static_cast<float> (getWidth()) / numCells)));
    if (e.mods.isPopupMenu())
    {
        if (onCellRightClicked != nullptr)
            onCellRightClicked (i);
    }
    else if (onCellClicked != nullptr)
    {
        onCellClicked (i);
    }
}

void WaveDisplay::setShapes (float setShape, float setSkew, float liveShape, float liveSkew)
{
    // Pienet erot eivät näy: ei turhia uudelleenpiirtoja 30 Hz:n ajastimessa.
    auto changed = [] (float a, float b) { return std::abs (a - b) > 0.002f; };
    if (! changed (setShape, shapeSet) && ! changed (setSkew, skewSet)
        && ! changed (liveShape, shapeLive) && ! changed (liveSkew, skewLive))
        return;

    shapeSet = setShape;  skewSet = setSkew;
    shapeLive = liveShape; skewLive = liveSkew;
    repaint();
}

void WaveDisplay::paint (juce::Graphics& g)
{
    // Samat näyttövärit kuin Driftin X/Y-näytössä.
    using UiTheme::screen; using UiTheme::screenEdge; using UiTheme::trace;

    const auto bounds = getLocalBounds().toFloat();
    g.setColour (screen);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (screenEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    const auto area = bounds.reduced (6.0f, 7.0f);
    g.setColour (trace.withAlpha (0.12f));
    g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());

    // Yksi jakso: x = vaihe 0..1, y = aalto -1..+1 (ihanteellinen muoto, ei
    // aliasoinnin estoa -> reunat näkyvät terävinä).
    auto makePath = [&area] (float shape, float skew)
    {
        juce::Path path;
        const int steps = juce::jmax (2, static_cast<int> (area.getWidth()) * 2);
        for (int n = 0; n <= steps; ++n)
        {
            const double phase = static_cast<double> (n) / steps;
            const float y = WaveShape::render (phase >= 1.0 ? 0.999999 : phase, 1.0e-5, shape, skew, false);
            const float px = area.getX() + area.getWidth() * static_cast<float> (phase);
            const float py = area.getCentreY() - y * area.getHeight() * 0.5f;
            if (n == 0) path.startNewSubPath (px, py);
            else        path.lineTo (px, py);
        }
        return path;
    };

    const bool differs = std::abs (shapeLive - shapeSet) > 0.002f || std::abs (skewLive - skewSet) > 0.002f;
    if (differs)
    {
        g.setColour (trace.withAlpha (0.25f));
        g.strokePath (makePath (shapeSet, skewSet), juce::PathStrokeType (1.0f));
    }
    g.setColour (trace);
    g.strokePath (makePath (shapeLive, skewLive), juce::PathStrokeType (1.5f));
}

void XyScope::paint (juce::Graphics& g)
{
    // Mockupin näyttöjen värit: tummanvihreä tausta, vihreä viiva.
    using UiTheme::screen; using UiTheme::screenEdge; using UiTheme::trace;

    const auto bounds = getLocalBounds().toFloat();
    g.setColour (screen);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (screenEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    // Keskiristikko himmeänä.
    g.setColour (trace.withAlpha (0.12f));
    g.drawHorizontalLine (juce::roundToInt (bounds.getCentreY()), bounds.getX() + 3, bounds.getRight() - 3);
    g.drawVerticalLine (juce::roundToInt (bounds.getCentreX()), bounds.getY() + 3, bounds.getBottom() - 3);

    if (count < 2)
        return;

    const auto area = bounds.reduced (6.0f);
    auto toScreen = [&area] (juce::Point<float> p)
    {
        return juce::Point<float> (area.getCentreX() + p.x * area.getWidth() * 0.5f,
                                   area.getCentreY() - p.y * area.getHeight() * 0.5f);
    };

    // Jälkiviiva vanhimmasta uusimpaan; vanhat osat haalistuvat.
    const int oldest = (writeIndex - count + historyLength) % historyLength;
    auto previous = toScreen (history[static_cast<std::size_t> (oldest)]);
    for (int n = 1; n < count; ++n)
    {
        const auto current = toScreen (history[static_cast<std::size_t> ((oldest + n) % historyLength)]);
        const float age = static_cast<float> (n) / static_cast<float> (count);   // 0 = vanha, 1 = uusi
        g.setColour (trace.withAlpha (0.08f + 0.8f * age * age));
        g.drawLine ({ previous, current }, 1.4f);
        previous = current;
    }

    // Nykyinen kohta kirkkaana pisteenä.
    g.setColour (trace);
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (previous));

    g.setColour (trace.withAlpha (0.45f));
    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
    g.drawText ("X/Y", bounds.reduced (5.0f, 3.0f), juce::Justification::topRight, false);
}

void Knob::setValueVisible (bool shouldShow)
{
    valueLabel.setVisible (shouldShow);
    resized();   // v4.1: ilman arvoa nimi nousee sen paikalle
}

void Knob::setRole (juce::Colour ringColour, const juce::String& name)
{
    if (slider.findColour (juce::Slider::rotarySliderFillColourId) != ringColour)
    {
        slider.setColour (juce::Slider::rotarySliderFillColourId, ringColour);
        slider.repaint();
    }
    if (nameLabel.getText() != name)
        nameLabel.setText (name, juce::dontSendNotification);
}

// =============================================================================
// LevelMeter (I-038)
// =============================================================================

void LevelMeter::update (float peak, float dtSeconds)
{
    const float db = juce::Decibels::gainToDecibels (peak, -100.0f);

    // Nousee heti, laskee rauhallisesti -> lyhyetkin piikit näkyvät.
    levelDb = db > levelDb ? db : juce::jmax (db, levelDb - 24.0f * dtSeconds);

    // Huipun pito 1 s, sitten se laskee tason mukana.
    holdTime += dtSeconds;
    if (db >= holdDb || holdTime > 1.0f)
    {
        holdDb = juce::jmax (db, levelDb);
        if (db >= holdDb)
            holdTime = 0.0f;
    }
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    using namespace UiTheme;

    constexpr float minDb = -48.0f;
    const auto bounds = getLocalBounds().toFloat();
    auto toX = [&bounds] (float db)
    {
        return bounds.getX() + bounds.getWidth() * juce::jlimit (0.0f, 1.0f, (db - minDb) / -minDb);
    };

    g.setColour (innerBorder);
    g.fillRoundedRectangle (bounds, 2.0f);

    if (levelDb > minDb)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (bounds.withRight (toX (levelDb)), 2.0f);
    }

    if (holdDb > minDb)
    {
        g.setColour (title);
        g.fillRect (juce::Rectangle<float> (toX (holdDb) - 1.0f, bounds.getY(), 2.0f, bounds.getHeight()));
    }
}

void Knob::setInfoText (const juce::String& text)
{
    if (! hasInfo)
    {
        hasInfo = true;
        infoLabel.setJustificationType (juce::Justification::centred);
        infoLabel.setColour (juce::Label::textColourId, UiTheme::muted);
        infoLabel.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        infoLabel.setMinimumHorizontalScale (0.7f);
        infoLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (infoLabel);
        resized();
    }
    if (infoLabel.getText() != text)
        infoLabel.setText (text, juce::dontSendNotification);
}

void Knob::setBand (float low, float high)
{
    // Vain näkyvä muutos piirretään (n. asteen tarkkuus).
    auto& props = slider.getProperties();
    const auto old = [&props] (const char* id) { return static_cast<double> (props.getWithDefault (id, -1.0)); };
    if (std::abs (old ("bandLow") - static_cast<double> (low)) < 0.003 && std::abs (old ("bandHigh") - static_cast<double> (high)) < 0.003)
        return;
    props.set ("bandLow", static_cast<double> (low));
    props.set ("bandHigh", static_cast<double> (high));
    slider.repaint();
}

void Knob::setModulation (float modulatedNormalised)
{
    const double current = slider.getProperties().getWithDefault ("modPos", -1.0);
    const double next = modulatedNormalised < 0.0f ? -1.0 : static_cast<double> (modulatedNormalised);
    if (std::abs (current - next) > 0.002)
    {
        slider.getProperties().set ("modPos", next);
        slider.repaint();
    }
}

// =============================================================================
// MorphPad (v3 build 2)
// =============================================================================

MorphPad::MorphPad (APVTS& state)
{
    paramX = state.getParameter (spec (Param::morphX).id);
    paramY = state.getParameter (spec (Param::morphY).id);
    setTooltip ("Drag to morph between the four snapshots. A stored corner replaces the knobs there; "
                "an empty corner follows the knobs. Ring = position set, dot = where the sound is now "
                "(Glide and modulation).");
}

void MorphPad::setLive (bool active, float x, float y)
{
    bool changed = active != liveActive || std::abs (x - liveX) > 0.002f || std::abs (y - liveY) > 0.002f
                   || std::abs (paramX->getValue() - lastX) > 0.001f || std::abs (paramY->getValue() - lastY) > 0.001f;
    for (int c = 0; c < 4; ++c)
    {
        const bool s = isStored != nullptr && isStored (c);
        changed = changed || s != lastStored[static_cast<std::size_t> (c)];
        lastStored[static_cast<std::size_t> (c)] = s;
    }
    liveActive = active;
    liveX = x;
    liveY = y;
    lastX = paramX->getValue();
    lastY = paramY->getValue();
    if (changed)
        repaint();
}

void MorphPad::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (UiTheme::displayBackground);
    g.fillRoundedRectangle (area, 3.0f);
    g.setColour (UiTheme::panelBorder);
    g.drawRoundedRectangle (area, 3.0f, 1.0f);

    // Ruudukko keskelle.
    g.setColour (UiTheme::displayGrid);
    g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());
    g.drawVerticalLine (juce::roundToInt (area.getCentreX()), area.getY(), area.getBottom());

    auto pointAt = [&area] (float x, float y)
    {
        return juce::Point<float> (area.getX() + 4.0f + x * (area.getWidth() - 8.0f),
                                   area.getBottom() - 4.0f - y * (area.getHeight() - 8.0f));
    };

    // Kulmat: tallennettu = täytetty neliö.
    for (int c = 0; c < 4; ++c)
    {
        const auto p = pointAt ((c == 1 || c == 3) ? 1.0f : 0.0f, c >= 2 ? 1.0f : 0.0f);
        const auto r = juce::Rectangle<float> (6.0f, 6.0f).withCentre (p);
        g.setColour (UiTheme::led);
        if (lastStored[static_cast<std::size_t> (c)])
            g.fillRect (r);
        else
            g.drawRect (r, 1.0f);
    }

    // Asetettu asento (rengas) ja todellinen (piste).
    const auto set = pointAt (paramX->getValue(), paramY->getValue());
    g.setColour (UiTheme::displayTrace.withAlpha (0.8f));
    g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (set), 1.2f);
    if (liveActive)
    {
        g.setColour (UiTheme::displayTrace);
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (pointAt (liveX, liveY)));
    }
}

void MorphPad::setFromMouse (const juce::MouseEvent& e)
{
    const auto area = getLocalBounds().toFloat().reduced (5.0f);
    const float x = juce::jlimit (0.0f, 1.0f, (static_cast<float> (e.x) - area.getX()) / area.getWidth());
    const float y = juce::jlimit (0.0f, 1.0f, (area.getBottom() - static_cast<float> (e.y)) / area.getHeight());
    paramX->setValueNotifyingHost (x);
    paramY->setValueNotifyingHost (y);
    repaint();
}

void MorphPad::mouseDown (const juce::MouseEvent& e)
{
    paramX->beginChangeGesture();
    paramY->beginChangeGesture();
    setFromMouse (e);
}

void MorphPad::mouseDrag (const juce::MouseEvent& e) { setFromMouse (e); }

void MorphPad::mouseUp (const juce::MouseEvent&)
{
    paramX->endChangeGesture();
    paramY->endChangeGesture();
}
