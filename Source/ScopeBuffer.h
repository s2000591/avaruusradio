#pragma once

#include <array>
#include <atomic>
#include <cstdint>

// -----------------------------------------------------------------------------
// Skoopin rengaspuskuri: äänisäie kirjoittaa, käyttöliittymä lukee.
// Lukitukseton: jokainen näyte on oma atomic-muuttujansa, ja kirjoituslaskuri
// kertoo, mihin asti puskuri on täynnä. Ei muistinvarauksia äänisäikeessä
// (koko varataan valmiiksi). UI lukee viimeisimmät näytteet; jos äänisäie
// ehtii samalla kirjoittaa vanhimpien päälle, se näkyy korkeintaan yhtenä
// virheellisenä ruutuna, ei koskaan kaatumisena.
// -----------------------------------------------------------------------------
struct ScopeBuffer
{
    static constexpr int size = 1 << 16;   // 65 536 näytettä (n. 1,4 s 48 kHz:llä)
    static constexpr std::uint32_t mask = size - 1;

    // Lähteet (UI valitsee, äänisäie lukee).
    enum Source { out = 0, osc1, osc2, osc3, osc4, osc5, osc6, gateA, gateB, dac, numSources };

    // Ei "{}"-alustusta: 65 536 alkion alustuslista kaatoi MSVC:n linkittäjän
    // (LNK1163). std::atomic<float> alustuu C++20:ssa joka tapauksessa nollaksi.
    std::array<std::atomic<float>, size> data;
    std::atomic<std::uint32_t> writeCount { 0 };
    std::atomic<int> source { out };
    std::atomic<bool> enabled { false };   // ei kirjoiteta turhaan, kun skooppi on kiinni

    void push (float value) noexcept
    {
        const auto w = writeCount.load (std::memory_order_relaxed);
        data[w & mask].store (value, std::memory_order_relaxed);
        writeCount.store (w + 1, std::memory_order_release);
    }

    float read (std::uint32_t index) const noexcept
    {
        return data[index & mask].load (std::memory_order_relaxed);
    }
};
