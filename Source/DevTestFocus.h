#pragma once

#include <array>

#include "Parameters.h"

// -----------------------------------------------------------------------------
// Kehitystyökalu: testattavaksi pyydettyjen parametrien korostus.
//
// Claude päivittää tämän listan aina, kun se antaa kehittäjälle testiohjeen.
// Listan parametrien nimen eteen tulee editorissa "» ", jolloin ne erottuu
// pitkästä parametrilistasta. Vain Debug-käännöksessä (JUCE_DEBUG):
// julkaisuversiossa nimet ovat aina normaalit.
//
// Vain NÄYTTÖNIMI muuttuu – ID:t, tallennettu tila ja automaatio eivät.
// -----------------------------------------------------------------------------

inline constexpr std::array testFocusParams {
    // Testi: aaltomuotonäyttö SET/LIVE ja Shape/Skew modulaatiokohteina (I-075 askeleet 3–4)
    Param::wave1Shape, Param::wave1Skew, Param::mod1From, Param::mod1To, Param::mod1Amount, Param::osc6Wave,
};

inline constexpr const char* testFocusMarker = "\xc2\xbb ";   // "» " (UTF-8)

// [[maybe_unused]] = kääntäjälle: p saa jäädä käyttämättä (Release-käännös).
constexpr bool isTestFocus ([[maybe_unused]] Param p)
{
   #if JUCE_DEBUG
    for (const auto focus : testFocusParams)
        if (focus == p)
            return true;
   #endif
    return false;
}
