#pragma once

#include <array>
#include <span>

#include "Parameters.h"

// -----------------------------------------------------------------------------
// Tehdaspresetit (JUCEn "programs"). Näkyvät DAWin preset-valikossa
// (FL Studio) ja AudioPluginHostissa: plugin-laatikko hiiren oikealla ->
// "Show all programs".
//
// Arvot ovat TODELLISISSA yksiköissä (Hz, ms, oktaavia, %), kuten taulukossa.
// Parametri, jota presetissä ei mainita, saa taulukon oletusarvon.
//
// Nämä ovat kehitysvaiheen testipresetit (kehittäjän AudioPluginHost-graafeista,
// kansio graphs/). Julkaisua varten ne korvataan TUNE-työkalun sweet spoteilla.
// -----------------------------------------------------------------------------

struct PresetValue
{
    Param param;
    float value;   // todellinen arvo
};

struct Preset
{
    const char* name;
    std::span<const PresetValue> values;   // span = "näkymä" taulukkoon (vrt. Pythonin lista-viipale)
};

namespace PresetData
{
    // Yhteiset asetukset testipreseteille: DRONE, pehmeä alku.
    // (Kehittäjän graafeissa Volume 1,0 = oskillaattorin huippu -24 dBFS.)

    // graphs/hyvä_radio_kiljunta
    inline constexpr PresetValue radioSqueal[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 39.09f }, { Param::osc3Freq, 74.12f }, { Param::osc4Freq, 520.8f },
        { Param::osc5Freq, 100.5f }, { Param::osc6Freq, 199.6f },
        { Param::fmDepth12, 1.222f }, { Param::fmDepth23, 1.800f }, { Param::fmDepth34, 0.2736f },
        { Param::fmDepth45, 0.1528f }, { Param::fmDepth56, 4.0f },
        { Param::chaos, 78.34f },
    };

    // graphs/radio(2) – kohinaisin, Chaos 149 %
    inline constexpr PresetValue deepSpaceStatic[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 2707.0f }, { Param::osc3Freq, 146.9f }, { Param::osc4Freq, 142.4f },
        { Param::osc5Freq, 114.9f }, { Param::osc6Freq, 79.53f },
        { Param::fmDepth12, 1.944f }, { Param::fmDepth23, 1.0f }, { Param::fmDepth34, 1.586f },
        { Param::fmDepth45, 2.940f }, { Param::fmDepth56, 1.717f },
        { Param::chaos, 148.9f },
    };

    // graphs/radio(3)_tylsä..._kaaos80_alkaa_saamaan_eloa
    inline constexpr PresetValue wakingUp[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 161.0f }, { Param::osc3Freq, 95.60f }, { Param::osc4Freq, 29.80f },
        { Param::osc5Freq, 769.7f }, { Param::osc6Freq, 199.6f },
        { Param::fmDepth12, 2.228f }, { Param::fmDepth23, 1.800f }, { Param::fmDepth34, 0.7956f },
        { Param::fmDepth45, 1.800f }, { Param::fmDepth56, 0.515f },
        { Param::chaos, 80.0f },
    };

    // graphs/tylsä_preset_ilman_kaaosta_kaaosta_lisäämällä_herää_eloon
    // Chaos 0 % = pelkkä osc 6. Demo: nosta Chaosia hitaasti.
    inline constexpr PresetValue deadAir[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 24.75f }, { Param::osc3Freq, 2051.0f }, { Param::osc4Freq, 1467.0f },
        { Param::osc5Freq, 23.29f }, { Param::osc6Freq, 71.89f },
        { Param::fmDepth12, 1.222f }, { Param::fmDepth23, 1.800f }, { Param::fmDepth34, 0.2736f },
        { Param::fmDepth45, 1.977f }, { Param::fmDepth56, 4.0f },
        { Param::chaos, 0.0f },
    };

    // LO-alueen testi: osc 5 hitaana (2 Hz) moduloi osc 6:tta (LO-alueen yläpää,
    // 50 Hz bassosurina) yhden oktaavin verran -> sävel hyppii kahdesti sekunnissa.
    inline constexpr PresetValue loRangeTrill[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::oscRange, 0.0f },
        { Param::osc5Freq, 2.0f }, { Param::osc6Freq, 50.0f },
        { Param::fmDepth56, 1.0f },
    };

    // INIT: kaikki oletusarvoissa (turvallinen perustila: matala taso, GATE).
    inline constexpr std::array<PresetValue, 0> init {};
}

inline constexpr std::array<Preset, 6> factoryPresets {{
    { "INIT",                       PresetData::init },
    { "Radio Squeal",               PresetData::radioSqueal },
    { "Deep Space Static",          PresetData::deepSpaceStatic },
    { "Waking Up",                  PresetData::wakingUp },
    { "Dead Air (turn up Chaos)",   PresetData::deadAir },
    { "Test: LO Range Trill",       PresetData::loRangeTrill },
}};
