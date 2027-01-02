#pragma once

#include <juce_graphics/juce_graphics.h>

#include <algorithm>
#include <array>

#include "ui/Teemat.h"

// -----------------------------------------------------------------------------
// Käyttöliittymän värit ja perusmitat – v3-mockupin (docs/ui-mockups/V3.dc.html)
// vaalea teema. Kaikki värit yhdessä paikassa, jotta teeman vaihto (esim. v1:n
// tumma) on myöhemmin helppo.
//
// v4.1 (I-012): teeman voi vaihtaa (setTheme). Alla olevat arvot ovat oletusteema RADIO;
// muut lasketaan kirjaston Pum-teemoista (ui/Teemat.h). Värit ovat yhteiset kaikille
// avoinna oleville ikkunoille; generation kertoo ikkunoille, että väri on vaihtunut.
// -----------------------------------------------------------------------------
namespace UiTheme
{
    // juce::Colour (0xAARRGGBB): AA = läpinäkymättömyys (ff = täysin näkyvä).
    inline juce::Colour background   { 0xffdcd7cc };   // ikkunan tausta
    inline juce::Colour panel        { 0xfff4f1ea };   // paneelien tausta
    inline juce::Colour panelBorder  { 0xffc9c3b6 };
    inline juce::Colour innerBorder  { 0xffd3cdc0 };   // erotinviivat, nupin rengas
    inline juce::Colour headerLine   { 0xffbdb6a8 };
    inline juce::Colour text         { 0xff4a4740 };   // tarrat
    inline juce::Colour title        { 0xff1f1f1d };   // otsikot
    inline juce::Colour muted        { 0xff6b675e };   // toissijainen teksti
    inline juce::Colour value        { 0xffa3520a };   // arvot (meripihka)
    inline juce::Colour accent       { 0xffc8641b };   // korostus, renkaat
    inline juce::Colour lfo          { 0xff3a7ca5 };
    inline juce::Colour modulation   { 0xff2f8f5b };   // v2: modulaation rengas (MOD 1/2)   // LO-alueen (LFO) oskillaattorin rengas (I-034)
    inline juce::Colour led          { 0xffd9480f };   // LEDit
    // v3 build 2: Morph-alustan näyttö (kuten Driftin X/Y-näyttö).
    inline juce::Colour displayBackground { 0xff1d2321 };
    inline juce::Colour displayGrid       { 0xff36403c };
    inline juce::Colour displayTrace      { 0xff6fd39a };
    inline juce::Colour ledOffBorder { 0xffa8a196 };
    inline juce::Colour knob         { 0xff262626 };
    inline juce::Colour knobEdge     { 0xff111111 };
    inline juce::Colour pointer      { 0xfff4f1ea };
    inline juce::Colour buttonOnText { 0xfff4f1ea };

    // v4.1: valittu painike ja paneeliryhmien tunnusvärit (pieni palkki otsikon edessä).
    inline juce::Colour buttonOn       { 0xff262626 };
    inline juce::Colour screen         { 0xff0e1411 };   // pienet näytöt (X/Y, aaltomuoto)
    inline juce::Colour screenEdge     { 0xff23302a };
    inline juce::Colour trace          { 0xff7fe0a0 };
    inline juce::Colour zoneSound      { 0xffc8641b };   // oskillaattorit ja äänen muokkaus
    inline juce::Colour zoneLogic      { 0xff3a7ca5 };   // portit ja rekisteri
    inline juce::Colour zoneModulation { 0xff2f8f5b };   // kaikki, mikä liikuttaa muita
    inline juce::Colour zoneOutput     { 0xff4a4740 };   // ulostulo ja soittaminen

    // Kaikki vaihtuvat värit samassa järjestyksessä (snapshot / setTheme).
    inline const std::array<juce::Colour*, 31> slots {
        &background, &panel, &panelBorder, &innerBorder, &headerLine, &text, &title, &muted, &value, &accent,
        &lfo, &modulation, &led, &displayBackground, &displayGrid, &displayTrace, &ledOffBorder, &knob, &knobEdge,
        &pointer, &buttonOnText, &buttonOn, &screen, &screenEdge, &trace,
        &zoneSound, &zoneLogic, &zoneModulation, &zoneOutput, nullptr, nullptr };
    using Snapshot = std::array<juce::Colour, 31>;
    inline Snapshot snapshot()
    {
        Snapshot s;
        for (std::size_t i = 0; i < slots.size(); ++i)
            if (slots[i] != nullptr)
                s[i] = *slots[i];
        return s;
    }
    inline const Snapshot radioTheme = snapshot();   // oletusvärit talteen ennen ensimmäistä vaihtoa
    inline int generation = 0;
    inline juce::String themeName { "RADIO" };

    inline juce::StringArray themeNames()
    {
        juce::StringArray names { "RADIO" };
        for (int i = 0; i < kh::ui::numThemes(); ++i)
            names.add (kh::ui::themeNames()[i]);
        return names;
    }

    inline float contrast (juce::Colour a, juce::Colour b)
    {
        auto luminance = [] (juce::Colour c)
        {
            auto lin = [] (float v) { return v <= 0.03928f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); };
            return 0.2126f * lin (c.getFloatRed()) + 0.7152f * lin (c.getFloatGreen()) + 0.0722f * lin (c.getFloatBlue());
        };
        const float x = luminance (a) + 0.05f, y = luminance (b) + 0.05f;
        return juce::jmax (x, y) / juce::jmin (x, y);
    }
    // Siirtää väriä kohti mustaa tai valkoista, kunnes se erottuu taustasta.
    inline juce::Colour readable (juce::Colour c, juce::Colour on, float ratio)
    {
        const auto target = contrast (juce::Colours::white, on) > contrast (juce::Colours::black, on) ? juce::Colours::white
                                                                                                       : juce::Colours::black;
        for (int i = 0; i < 20 && contrast (c, on) < ratio; ++i)
            c = c.interpolatedWith (target, 0.12f);
        return c;
    }

    inline void setTheme (const juce::String& name)
    {
        for (std::size_t i = 0; i < slots.size(); ++i)
            if (slots[i] != nullptr)
                *slots[i] = radioTheme[i];
        themeName = "RADIO";
        ++generation;

        const int index = themeNames().indexOf (name) - 1;
        if (index < 0)
            return;
        themeName = name;

        const auto& p = kh::ui::themes()[index];
        const auto acc = [&p] (int i) { return p.colored ? p.acc[static_cast<std::size_t> (i)] : p.mid; };
        background  = p.bg;
        panel       = p.bg.interpolatedWith (p.mid, 0.07f);
        panelBorder = p.bg.interpolatedWith (p.dim, 0.75f);
        innerBorder = p.bg.interpolatedWith (p.dim, 0.85f);
        headerLine  = p.dim.interpolatedWith (p.mid, 0.12f);
        ledOffBorder = headerLine;
        text        = readable (p.mid.interpolatedWith (p.bright, 0.25f), panel, 4.5f);
        title       = readable (p.bright, panel, 7.0f);
        muted       = readable (p.mid.interpolatedWith (p.bg, 0.2f), panel, 4.5f);
        value       = readable (p.colored ? acc (0).interpolatedWith (p.bright, 0.25f) : p.bright, panel, 4.5f);
        accent      = readable (acc (0), panel, 3.0f);
        led         = accent;
        lfo         = readable (p.colored ? acc (1) : p.bright, panel, 3.0f);
        modulation  = readable (p.colored ? acc (4) : p.bright, panel, 3.0f);
        knob        = p.bg.interpolatedWith (p.mid, 0.20f);
        knobEdge    = headerLine;
        pointer     = title;
        buttonOn    = accent;
        buttonOnText = readable (p.bg, accent, 4.5f);
        displayBackground = screen = p.bg.darker (0.5f);
        displayGrid = screenEdge = p.dim.interpolatedWith (p.bg, 0.3f);
        displayTrace = trace = readable (p.colored ? acc (1) : p.mid, screen, 4.5f);
        zoneSound      = accent;
        zoneLogic      = readable (acc (1), panel, 3.0f);
        zoneModulation = modulation;
        zoneOutput     = text;
    }

    // Perusmitat (pikseleinä 100 %:n skaalauksella).
    inline constexpr int baseWidth  = 1280;
    inline constexpr int baseHeight = 720;   // v3: +1 modulaatiorivi (600 -> 720, kehittäjä: "saa kasvaa vähän")
    inline constexpr int padding    = 20;
    inline constexpr int gap        = 10;
    inline constexpr int headerHeight = 30;
    inline constexpr float panelRadius = 6.0f;
}
