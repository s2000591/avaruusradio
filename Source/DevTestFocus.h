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
    // Testi: FB A Dest kuuluu koko alueella, kun ketjun heikot lenkit
    // (Depth 3>4, 4>5) vahvistetaan (graphs/fb_test).
    Param::fmDepth34, Param::fmDepth45, Param::fbADest,
};

inline constexpr const char* testFocusMarker = "\xc2\xbb ";   // "» " (UTF-8)

constexpr bool isTestFocus (Param p)
{
   #if JUCE_DEBUG
    for (const auto focus : testFocusParams)
        if (focus == p)
            return true;
   #else
    juce::ignoreUnused (p);
   #endif
    return false;
}
