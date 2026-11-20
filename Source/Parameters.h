#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cstddef>

// -----------------------------------------------------------------------------
// Parametri-ID:t.
// Nämä merkkijonot tallentuvat DAW-projekteihin ja preseteihin. Ne ovat
// PYSYVIÄ: niitä ei koskaan muuteta, poisteta eikä käytetä uudelleen.
// Uusia saa lisätä.
// -----------------------------------------------------------------------------
namespace ParamIDs
{
    inline constexpr const char* volume    = "volume";
    inline constexpr const char* frequency = "frequency";
    inline constexpr const char* gateMode  = "gateMode";
    inline constexpr const char* attack    = "attack";
    inline constexpr const char* release   = "release";
}

// Pluginin tilan versionumero. Tallentuu projektiin; nostetaan, jos tilan
// rakenne muuttuu niin, että vanhaa tilaa pitää muuntaa latauksessa.
inline constexpr int stateVersion = 1;

// -----------------------------------------------------------------------------
// Parametritaulukko: AINOA paikka, jossa parametrit kuvataan.
//
// DAW näkee jokaisen parametrin 0–1-arvona ja tallentaa projektiin vain sen.
// Muunnos todelliseksi arvoksi (Hz, s, %) tehdään omassa koodissa tämän
// taulukon perusteella (toRealValue / toNormalised). Siksi alueita voi
// myöhemmin TUNE-työkalulla muuttaa ilman, että DAW sekoaa. Alueet lukitaan
// ennen julkaisua, koska automaatio tallentuu 0–1-asentoina.
//
// Käyrän muoto tulee keskiarvosta (arvo nupin keskiasennossa, 0,5):
//   - keskiarvo min:n ja max:n puolivälissä  -> lineaarinen
//   - keskiarvo = sqrt(min * max)            -> täsmälleen logaritminen
//   - muut                                   -> eksponenttikäyrä, joka kulkee
//                                               min:n, keskiarvon ja max:n kautta
//
// Valintaparametri (esim. GATE/DRONE): choices = "GATE|DRONE", min = 0,
// max = vaihtoehtojen määrä - 1, step = 1. Todellinen arvo on valinnan
// indeksi (0, 1, ...). DAW näkee senkin 0–1-arvona, porrastettuna.
// -----------------------------------------------------------------------------
struct ParamSpec
{
    const char* id;
    int versionHint;          // JUCE/VST3:n versiovihje, asetetaan kerran kun parametri lisätään
    const char* name;         // näyttönimi (saa muuttaa; ID:tä ei)
    float minValue;
    float maxValue;
    float centreValue;        // käyrän muoto, ks. yllä
    float step;               // arvon askel todellisissa yksiköissä; 0 = portaaton
    float defaultValue;       // todellisissa yksiköissä
    const char* unit;         // näytetään arvon perässä, esim. "Hz"
    float smoothingSeconds;   // SmoothedValue-pehmennyksen kesto äänikoodissa
    const char* choices = nullptr; // valintaparametrin vaihtoehdot "A|B|C"; nullptr = jatkuva
};

// Indeksi paramTable-taulukkoon. Järjestyksen PITÄÄ vastata taulukkoa.
// Uudet parametrit lisätään loppuun (jotkin hostit nojaavat järjestykseen).
enum class Param : std::size_t
{
    volume,
    frequency,
    gateMode,
    attack,
    release,
    count
};

inline constexpr std::array<ParamSpec, static_cast<std::size_t> (Param::count)> paramTable {{
    //  id                    ver  name         min     max       centre   step  default  unit  smoothing  choices
    { ParamIDs::volume,       1,   "Volume",    0.0f,   1.0f,     0.5f,    0.0f, 0.25f,   "",   0.02f },
    { ParamIDs::frequency,    1,   "Frequency", 20.0f,  2000.0f,  200.0f,  0.0f, 220.0f,  "Hz", 0.05f },
    { ParamIDs::gateMode,     1,   "Gate Mode", 0.0f,   1.0f,     0.5f,    1.0f, 0.0f,    "",   0.0f,      "GATE|DRONE" },
    { ParamIDs::attack,       1,   "Attack",    1.0f,   10000.0f, 100.0f,  0.0f, 10.0f,   "ms", 0.0f },
    { ParamIDs::release,      1,   "Release",   10.0f,  30000.0f, 500.0f,  0.0f, 200.0f,  "ms", 0.0f },
}};

constexpr const ParamSpec& spec (Param p)
{
    return paramTable[static_cast<std::size_t> (p)];
}

// Vaihtoehtojen määrä merkkijonosta "A|B|C" (= erotinmerkkien määrä + 1).
constexpr int countChoices (const char* choices)
{
    if (choices == nullptr)
        return 0;

    int count = 1;
    for (const char* c = choices; *c != '\0'; ++c)
        if (*c == '|')
            ++count;
    return count;
}

// Tarkistus käännösaikana: virheellinen taulukkorivi on käännösvirhe,
// ei yllätys ajon aikana. (Vrt. Pythonin assert, mutta jo ennen ajoa.)
constexpr bool isTableValid()
{
    for (const auto& s : paramTable)
    {
        if (! (s.minValue < s.centreValue && s.centreValue < s.maxValue)) return false;
        if (! (s.minValue <= s.defaultValue && s.defaultValue <= s.maxValue)) return false;
        if (s.step < 0.0f || s.smoothingSeconds < 0.0f) return false;

        // Valintaparametri: 0 .. (vaihtoehtoja - 1), askel 1.
        if (s.choices != nullptr
            && (s.minValue != 0.0f || s.step != 1.0f
                || s.maxValue != static_cast<float> (countChoices (s.choices) - 1)))
            return false;
    }
    return true;
}
static_assert (isTableValid(), "paramTable: tarvitaan min < keskiarvo < max ja min <= oletus <= max");

// 0–1-asento -> todellinen arvo (pyöristetään askeleeseen). Turvallinen äänisäikeessä.
float toRealValue (const ParamSpec& s, float normalised) noexcept;

// Todellinen arvo -> 0–1-asento.
float toNormalised (const ParamSpec& s, float realValue) noexcept;

// Rakentaa DAW:lle näkyvät parametrit (kaikki 0–1) taulukon perusteella.
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
