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
// kansio graphs/). Niiden perään tulevat kehittäjän SAVE-tallennuksista upotetut
// presetit (factory-presets/*.avr, M-47).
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

    // graphs/good_radio_squeal
    inline constexpr PresetValue radioSqueal[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 39.09f }, { Param::osc2Range, 0.0f }, { Param::osc3Freq, 74.12f }, { Param::osc4Freq, 520.8f },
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

    // graphs/radio3_dull_no_chaos_2_same_with_chaos80_comes_alive
    inline constexpr PresetValue wakingUp[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 161.0f }, { Param::osc3Freq, 95.60f }, { Param::osc4Freq, 29.80f }, { Param::osc4Range, 0.0f },
        { Param::osc5Freq, 769.7f }, { Param::osc6Freq, 199.6f },
        { Param::fmDepth12, 2.228f }, { Param::fmDepth23, 1.800f }, { Param::fmDepth34, 0.7956f },
        { Param::fmDepth45, 1.800f }, { Param::fmDepth56, 0.515f },
        { Param::chaos, 80.0f },
    };

    // graphs/dull_no_chaos_adding_chaos_brings_it_alive
    // Chaos 0 % = pelkkä osc 6. Demo: nosta Chaosia hitaasti.
    inline constexpr PresetValue deadAir[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 24.75f }, { Param::osc2Range, 0.0f }, { Param::osc3Freq, 2051.0f }, { Param::osc4Freq, 1467.0f },
        { Param::osc5Freq, 23.29f }, { Param::osc5Range, 0.0f }, { Param::osc6Freq, 71.89f },
        { Param::fmDepth12, 1.222f }, { Param::fmDepth23, 1.800f }, { Param::fmDepth34, 0.2736f },
        { Param::fmDepth45, 1.977f }, { Param::fmDepth56, 4.0f },
        { Param::chaos, 0.0f },
    };

    // LO-alueen testi: osc 5 LO-alueella (2 Hz) moduloi osc 6:tta (HI-alueella,
    // 220 Hz) yhden oktaavin verran -> sävel hyppii oktaavin kahdesti sekunnissa.
    // (Oskillaattorikohtaisen Rangen ansiosta hidas modulaattori + kuuluva kantoaalto.)
    inline constexpr PresetValue loRangeTrill[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::osc5Range, 0.0f }, { Param::osc5Freq, 2.0f },
        { Param::osc6Freq, 220.0f },
        { Param::fmDepth56, 1.0f },
    };

    // --- Logiikkaporttien testipresetit (vaihe 5a) -------------------------
    // Yhteistä: Logic Level n. 66 %, Osc Level n. 37 %, pitkä release (6 s),
    // Gate B = OSC 3 NAND OSC 5, Tune alaspäin (sweet spot n. -7 st).
    // Huom (20.11.2026): alle 50 Hz:n oskillaattorit ovat LO-alueella, koska HI-alue
    // alkaa 50 Hz:stä (Muutosloki M-19).
    // Valintojen arvot ovat indeksejä: OSC 1 = 0 ... OSC 6 = 5;
    // tyypit XOR = 0, XNOR = 1, AND = 2, NAND = 3, OR = 4, NOR = 5.

    // graphs/sweet_modulating_lofi_noise
    inline constexpr PresetValue lofiModulatingNoise[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 8.149f }, { Param::release, 6097.0f },
        { Param::osc2Freq, 70.34f }, { Param::osc3Freq, 1046.0f }, { Param::osc4Freq, 55.04f },
        { Param::osc5Freq, 336.2f }, { Param::osc6Freq, 126.0f },
        { Param::fmDepth12, 1.944f }, { Param::fmDepth23, 0.07888f }, { Param::fmDepth34, 1.114f },
        { Param::fmDepth45, 2.365f }, { Param::fmDepth56, 0.7956f },
        { Param::chaos, 101.1f }, { Param::tune, -6.667f },
        { Param::gateAIn1, 3.0f }, { Param::gateAIn2, 4.0f }, { Param::gateAType, 1.0f },   // OSC 4 XNOR OSC 5
        { Param::gateBIn1, 2.0f }, { Param::gateBIn2, 4.0f }, { Param::gateBType, 3.0f },   // OSC 3 NAND OSC 5
        { Param::oscLevel, 36.67f }, { Param::logicLevel, 66.11f },
    };

    // graphs/sweet_noise_with_overtones
    inline constexpr PresetValue noiseWithOvertones[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 8.149f }, { Param::release, 6097.0f },
        { Param::osc2Freq, 70.34f }, { Param::osc3Freq, 1046.0f }, { Param::osc4Freq, 55.04f },
        { Param::osc5Freq, 336.2f }, { Param::osc6Freq, 2054.0f },
        { Param::fmDepth12, 0.9112f }, { Param::fmDepth23, 0.07888f }, { Param::fmDepth34, 0.7189f },
        { Param::fmDepth45, 2.737f }, { Param::fmDepth56, 0.6895f },
        { Param::chaos, 88.89f }, { Param::tune, -8.0f },
        { Param::gateAIn1, 5.0f }, { Param::gateAIn2, 4.0f }, { Param::gateAType, 3.0f },   // OSC 6 NAND OSC 5
        { Param::gateBIn1, 2.0f }, { Param::gateBIn2, 4.0f }, { Param::gateBType, 3.0f },   // OSC 3 NAND OSC 5
        { Param::oscLevel, 36.67f }, { Param::logicLevel, 66.11f },
    };

    // graphs/bubbling_robot_with_rhytmic_overtones
    inline constexpr PresetValue bubblingRobot[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 8.149f }, { Param::release, 6097.0f },
        { Param::osc2Freq, 70.34f }, { Param::osc3Freq, 1046.0f }, { Param::osc4Freq, 55.04f },
        { Param::osc5Freq, 336.2f }, { Param::osc6Freq, 2054.0f },
        { Param::fmDepth12, 0.9112f }, { Param::fmDepth23, 0.07888f }, { Param::fmDepth34, 1.114f },
        { Param::fmDepth45, 2.365f }, { Param::fmDepth56, 0.7956f },
        { Param::chaos, 101.1f }, { Param::tune, -10.4f },
        { Param::gateAIn1, 5.0f }, { Param::gateAIn2, 4.0f }, { Param::gateAType, 1.0f },   // OSC 6 XNOR OSC 5
        { Param::gateBIn1, 2.0f }, { Param::gateBIn2, 4.0f }, { Param::gateBType, 3.0f },   // OSC 3 NAND OSC 5
        { Param::oscLevel, 36.67f }, { Param::logicLevel, 66.11f },
    };

    // graphs/nice_pwm_noise – ensimmäinen, jossa osc + portit + DAC soivat yhdessä.
    // Deep Space Static -pohja, Chaos 30 %. "PWM"-luonne: OSC 5 XOR OSC 6
    // (lähekkäiset taajuudet) = pulssi, jonka leveys vaihtelee jatkuvasti.
    inline constexpr PresetValue pwmNoise[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 2707.0f }, { Param::osc3Freq, 146.9f }, { Param::osc4Freq, 142.4f },
        { Param::osc5Freq, 114.9f }, { Param::osc6Freq, 79.53f },
        { Param::fmDepth12, 1.944f }, { Param::fmDepth23, 1.0f }, { Param::fmDepth34, 1.586f },
        { Param::fmDepth45, 2.940f }, { Param::fmDepth56, 1.717f },
        { Param::chaos, 30.0f },
        { Param::gateAIn1, 4.0f }, { Param::gateAIn2, 5.0f }, { Param::gateAType, 0.0f },   // OSC 5 XOR OSC 6
        { Param::gateBIn1, 2.0f }, { Param::gateBIn2, 3.0f }, { Param::gateBType, 2.0f },   // OSC 3 AND OSC 4
        { Param::regClock, 0.0f }, { Param::regData, 3.0f },                                // kello OSC 1, data OSC 4
        { Param::regLoop, 40.0f }, { Param::regSlew, 0.0f },
        { Param::oscLevel, 23.89f }, { Param::logicLevel, 63.89f }, { Param::dacLevel, 31.67f },
    };

    // Takaisinkytkennän demo (vaihe 6a): hitaasti kellotettu rekisteri soittaa
    // DAC:n kautta porrastettua melodiaa osc 6:lla. Kello OSC 1 LO 4 Hz,
    // data OSC 2, Loop 100 % (kuvio lukittuu -> 8 nuotin toistuva sekvenssi).
    // FB B: Source = DAC (100 %), Dest = OSC 6 (100 %), Amount 1 oktaavi.
    inline constexpr PresetValue dacSequencer[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::oscRange, 0.0f }, { Param::frequency, 4.0f },
        { Param::osc6Freq, 220.0f },
        { Param::regClock, 0.0f }, { Param::regData, 1.0f }, { Param::regLoop, 100.0f },
        { Param::fbBSource, 100.0f }, { Param::fbBDest, 100.0f }, { Param::fbBAmount, 1.0f },
    };

    // Driftin demo (vaihe 7): Radio Squeal, jossa Drift vaeltaa hitaasti
    // (Amount 40 %, kierros 15 s) ja pieni takaisinkytkentä, jonka
    // skannauskohtaa Drift liikuttaa. FB A Dest ketjun loppupäähän (OSC 5,
    // 80 %): Radio Squealin heikot lenkit (Depth 3>4, 4>5) vaimentaisivat
    // alkupäähän syötetyn takaisinkytkennän kuulumattomiin.
    inline constexpr PresetValue driftingSqueal[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::osc2Freq, 39.09f }, { Param::osc2Range, 0.0f }, { Param::osc3Freq, 74.12f }, { Param::osc4Freq, 520.8f },
        { Param::osc5Freq, 100.5f }, { Param::osc6Freq, 199.6f },
        { Param::fmDepth12, 1.222f }, { Param::fmDepth23, 1.800f }, { Param::fmDepth34, 0.2736f },
        { Param::fmDepth45, 0.1528f }, { Param::fmDepth56, 4.0f },
        { Param::chaos, 78.34f },
        { Param::fbAAmount, 0.5f }, { Param::fbADest, 80.0f },
        { Param::driftAmount, 40.0f }, { Param::driftRate, 15.0f },
    };

    // graphs/nice_cyclic_modem_sound – rekisterin sweet spot: "90-luvun modeemi".
    // Pelkkä DAC kuuluu (Osc/Logic 0 %). Kello OSC 4 (4,8 kHz), data OSC 3,
    // voimakas Feedback A ja Chaos 149 % pitävät kuvion vaihtuvana.
    inline constexpr PresetValue dialUpModem[] {
        { Param::gateMode, 1.0f }, { Param::volume, 1.0f },
        { Param::attack, 774.3f }, { Param::release, 154.3f },
        { Param::oscRange, 0.0f }, { Param::frequency, 0.2712f },   // osc 1 LO
        { Param::osc2Freq, 169.0f }, { Param::osc3Freq, 786.9f }, { Param::osc4Freq, 4793.0f },
        { Param::osc5Freq, 86.62f }, { Param::osc6Freq, 74.10f },
        { Param::fmDepth12, 1.944f }, { Param::fmDepth23, 1.0f }, { Param::fmDepth34, 1.586f },
        { Param::fmDepth45, 2.940f }, { Param::fmDepth56, 1.717f },
        { Param::chaos, 148.9f },
        { Param::regClock, 3.0f }, { Param::regData, 2.0f },      // kello OSC 4, data OSC 3
        { Param::regLoop, 0.0f }, { Param::regSlew, 0.0f },
        { Param::fbASource, 42.98f }, { Param::fbADest, 44.16f }, { Param::fbAAmount, 2.957f },
        { Param::fbBSource, 88.16f }, { Param::fbBDest, 84.64f }, { Param::fbBAmount, 0.6224f },
        { Param::tap, 5.44f },
        { Param::oscLevel, 0.0f }, { Param::logicLevel, 0.0f }, { Param::dacLevel, 100.0f },
    };

    // INIT: kaikki oletusarvoissa (turvallinen perustila: matala taso, GATE).
    inline constexpr std::array<PresetValue, 0> init {};
}

// Uudet presetit lisätään loppuun, jotta vanhojen numerot (tallentuvat
// projektiin) eivät muutu.
inline constexpr std::array<Preset, 13> factoryPresets {{
    { "INIT",                       PresetData::init },
    { "Radio Squeal",               PresetData::radioSqueal },
    { "Deep Space Static",          PresetData::deepSpaceStatic },
    { "Waking Up",                  PresetData::wakingUp },
    { "Dead Air (turn up Chaos)",   PresetData::deadAir },
    { "Test: LO Range Trill",       PresetData::loRangeTrill },
    { "Lo-Fi Modulating Noise",     PresetData::lofiModulatingNoise },
    { "Noise With Overtones",       PresetData::noiseWithOvertones },
    { "Bubbling Robot",             PresetData::bubblingRobot },
    { "PWM Noise",                  PresetData::pwmNoise },
    { "Test: DAC Sequencer (FB)",   PresetData::dacSequencer },
    { "Drifting Squeal",            PresetData::driftingSqueal },
    { "Dial-Up Modem",              PresetData::dialUpModem },
}};
