#pragma once

#include <juce_graphics/juce_graphics.h>

// -----------------------------------------------------------------------------
// Käyttöliittymän värit ja perusmitat – v3-mockupin (docs/ui-mockups/V3.dc.html)
// vaalea teema. Kaikki värit yhdessä paikassa, jotta teeman vaihto (esim. v1:n
// tumma) on myöhemmin helppo.
// -----------------------------------------------------------------------------
namespace UiTheme
{
    // juce::Colour (0xAARRGGBB): AA = läpinäkymättömyys (ff = täysin näkyvä).
    inline const juce::Colour background   { 0xffdcd7cc };   // ikkunan tausta
    inline const juce::Colour panel        { 0xfff4f1ea };   // paneelien tausta
    inline const juce::Colour panelBorder  { 0xffc9c3b6 };
    inline const juce::Colour innerBorder  { 0xffd3cdc0 };   // erotinviivat, nupin rengas
    inline const juce::Colour headerLine   { 0xffbdb6a8 };
    inline const juce::Colour text         { 0xff4a4740 };   // tarrat
    inline const juce::Colour title        { 0xff1f1f1d };   // otsikot
    inline const juce::Colour muted        { 0xff6b675e };   // toissijainen teksti
    inline const juce::Colour value        { 0xffa3520a };   // arvot (meripihka)
    inline const juce::Colour accent       { 0xffc8641b };   // korostus, renkaat
    inline const juce::Colour lfo          { 0xff3a7ca5 };
    inline const juce::Colour modulation   { 0xff2f8f5b };   // v2: modulaation rengas (MOD 1/2)   // LO-alueen (LFO) oskillaattorin rengas (I-034)
    inline const juce::Colour led          { 0xffd9480f };   // LEDit
    // v3 build 2: Morph-alustan näyttö (kuten Driftin X/Y-näyttö).
    inline const juce::Colour displayBackground { 0xff1d2321 };
    inline const juce::Colour displayGrid       { 0xff36403c };
    inline const juce::Colour displayTrace      { 0xff6fd39a };
    inline const juce::Colour ledOffBorder { 0xffa8a196 };
    inline const juce::Colour knob         { 0xff262626 };
    inline const juce::Colour knobEdge     { 0xff111111 };
    inline const juce::Colour pointer      { 0xfff4f1ea };
    inline const juce::Colour buttonOnText { 0xfff4f1ea };

    // Perusmitat (pikseleinä 100 %:n skaalauksella).
    inline constexpr int baseWidth  = 1280;
    inline constexpr int baseHeight = 720;   // v3: +1 modulaatiorivi (600 -> 720, kehittäjä: "saa kasvaa vähän")
    inline constexpr int padding    = 20;
    inline constexpr int gap        = 10;
    inline constexpr int headerHeight = 30;
    inline constexpr float panelRadius = 6.0f;
}
