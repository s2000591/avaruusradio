#pragma once

#include <algorithm>
#include <cmath>

// -----------------------------------------------------------------------------
// Muotoiltava aaltomuoto (v2, I-075): WAVE 1 / WAVE 2 -lohkojen laskenta.
//
// Shape 0..1: 0 = sini, 0,5 = kolmio, 1 = kantti (välissä trapetsi).
// Skew -1..1: symmetria.
//   - sini ja kolmio: huipun paikka jakson sisällä; -1 = laskeva saha,
//     0 = symmetrinen, +1 = nouseva saha.
//   - kantti: pulssinleveys (-1 = kapea, +1 = leveä, 5–95 %).
//
// Kaikki muodot lasketaan samasta "vinoutetusta" vaiheesta, joten Shape ja
// Skew liukuvat portaattomasti ilman hyppyjä.
//
// Aliasoinnin esto (CLEAN): jyrkimmätkin reunat (sahan paluu, kantin reunat)
// venytetään vähintään kahden näytteen mittaisiksi oskillaattorin todellisen
// taajuuden mukaan. Tämä vastaa suunnilleen kanttiaallon PolyBLEP-pyöristystä.
// RAW: reunat saavat olla äärettömän jyrkkiä (laskostuu, karheampi).
//
// Puhdas funktio: ei tilaa, ei muistinvarauksia -> turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------
namespace WaveShape
{
    // phase = oskillaattorin vaihe 0..1 (sama kuin kanttiaallolla),
    // increment = vaiheen kasvu per näyte.
    inline float render (double phase, double increment, float shape, float skew, bool bandLimited) noexcept
    {
        constexpr double twoPi = 6.283185307179586;

        // Vaihesiirto 1/4: kantti-asennossa (Skew 0) muoto on samassa
        // vaiheessa kuin alkuperäinen kantti (+1 jakson alkupuoliskolla).
        double p = phase + 0.25;
        if (p >= 1.0)
            p -= 1.0;

        // Lyhin sallittu reunan pituus vaiheena (CLEAN: kaksi näytettä).
        const double minWidth = bandLimited ? std::min (0.5, 2.0 * increment) : 1.0e-6;

        // Huipun paikka b: Skew -1 -> 0 (laskeva saha), +1 -> 1 (nouseva saha).
        const double b = std::clamp (0.5 + 0.5 * static_cast<double> (skew), minWidth, 1.0 - minWidth);

        // Vinoutettu vaihe: nouseva osa [0, b) ja laskeva osa [b, 1)
        // kuvataan kumpikin puoleen jaksoon.
        const double warped = p < b ? 0.5 * p / b
                                    : 0.5 + 0.5 * (p - b) / (1.0 - b);

        // Kolmio (-1 alussa, +1 huipussa) ja sini samalla huipulla.
        const double triangle = warped < 0.5 ? -1.0 + 4.0 * warped : 3.0 - 4.0 * warped;

        const double k = std::clamp (static_cast<double> (shape), 0.0, 1.0);

        if (k <= 0.5)
        {
            const double sine = -std::cos (twoPi * warped);
            return static_cast<float> (sine + (triangle - sine) * (k * 2.0));
        }

        // Kolmio -> kantti: kolmiota vahvistetaan ja leikataan (trapetsi).
        // Kynnys c siirtää leikkauskohtaa -> pulssinleveys Skew'n mukaan.
        // Kolmion kohdalla (k = 0,5) kynnys on 0, joten liukuma on saumaton.
        const double t = (k - 0.5) * 2.0;
        const double threshold = -0.9 * static_cast<double> (skew) * t;

        // Vahvistus: rampin pituus vaiheena = (osan pituus) / vahvistus.
        // CLEAN rajaa vahvistuksen niin, ettei ramppi ole alle minWidth.
        const double maxGain = std::min (b, 1.0 - b) / minWidth;
        const double gain = std::min (1.0 / std::max (1.0 - t, 1.0e-6), std::max (1.0, maxGain));

        return static_cast<float> (std::clamp ((triangle - threshold) * gain, -1.0, 1.0));
    }

    // Kuuluvuuden tasaus miksaukseen (ei FM:ään eikä takaisinkytkentään):
    // sini ja kolmio ovat kanttia hiljaisempia (tehollisarvo 0,71 / 0,58 vs 1).
    // Puolittainen tasaus (neliöjuuri) -> muodon vaihto ei hyppää hiljaiseksi,
    // mutta huiput eivät kasva liikaa.
    inline float loudnessGain (float shape) noexcept
    {
        const float k = std::clamp (shape, 0.0f, 1.0f);
        const float rms = k <= 0.5f ? 0.7071f + (0.5774f - 0.7071f) * (k * 2.0f)
                                    : 0.5774f + (1.0f - 0.5774f) * ((k - 0.5f) * 2.0f);
        return std::sqrt (1.0f / rms);
    }
}
