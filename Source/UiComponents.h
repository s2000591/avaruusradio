#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "UiTheme.h"

// -----------------------------------------------------------------------------
// Käyttöliittymän palikat (v3-mockupin tyyli).
//
// C++/JUCE-huomio: LookAndFeel on JUCEn "teema-olio": se päättää, miten
// vakiokomponentit (Slider, Button, ComboBox) piirretään. Perimällä
// LookAndFeel_V4:n ja ylikirjoittamalla piirtofunktiot saadaan oma ulkoasu
// ilman, että jokaista komponenttia tarvitsee kirjoittaa itse.
// -----------------------------------------------------------------------------
class AvaruusLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AvaruusLookAndFeel();

    // Pyöröpotentiometri: musta nuppi, vaalea osoitin, arvorengas.
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    // Painikkeet (välilehdet, kytkimet): ohut reunus, valittuna tumma tausta.
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;
};

// -----------------------------------------------------------------------------
// Paneeli: pyöristetty laatikko, otsikko vasemmassa yläkulmassa.
// -----------------------------------------------------------------------------
class Panel : public juce::Component
{
public:
    explicit Panel (juce::String titleText, juce::String subtitleText = {});

    void paint (juce::Graphics&) override;

    // Alue otsikon alapuolella, johon sisältö asetellaan.
    juce::Rectangle<int> getContentArea() const;

    static constexpr int titleHeight = 18;
    static constexpr int innerPadding = 12;

private:
    juce::String title, subtitle;
};

// -----------------------------------------------------------------------------
// LED: pieni pyöreä valo. Kirkkaus 0..1 asetetaan ulkopuolelta (esim.
// skannauskohta tai äänisäikeen tila).
// -----------------------------------------------------------------------------
class Led : public juce::Component
{
public:
    void setBrightness (float newBrightness);
    void paint (juce::Graphics&) override;

private:
    float brightness = 0.0f;
};
