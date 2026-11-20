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
};

// Indeksi paramTable-taulukkoon. Järjestyksen PITÄÄ vastata taulukkoa.
// Uudet parametrit lisätään loppuun (jotkin hostit nojaavat järjestykseen).
enum class Param : std::size_t
{
    volume,
    frequency,
    count
};

inline constexpr std::array<ParamSpec, static_cast<std::size_t> (Param::count)> paramTable {{
    //  id                    ver  name         min     max      centre   step  default  unit  smoothing
    { ParamIDs::volume,       1,   "Volume",    0.0f,   1.0f,    0.5f,    0.0f, 0.25f,   "",   0.02f },
    { ParamIDs::frequency,    1,   "Frequency", 20.0f,  2000.0f, 200.0f,  0.0f, 220.0f,  "Hz", 0.05f },
}};

constexpr const ParamSpec& spec (Param p)
{
    return paramTable[static_cast<std::size_t> (p)];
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
