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
//
// v2 (täysi skooppi): neljä kanavaa samalla kirjoituslaskurilla, joten käyrät
// ovat aikalinjassa keskenään (tarpeen myös X/Y-tilassa). Äänisäie kirjoittaa
// lohkon näytteet paikkoihin base + i (write) ja julkaisee ne lopuksi
// (commit); UI ei lue julkaisemattomia paikkoja.
// -----------------------------------------------------------------------------
struct ScopeBuffer
{
    static constexpr int size = 1 << 16;   // 65 536 näytettä (n. 1,4 s 48 kHz:llä)
    static constexpr std::uint32_t mask = size - 1;
    static constexpr int numChannels = 4;

    // Lähteet. JÄRJESTYS ON PYSYVÄ (käyttäjän asetukset tallentavat numeron):
    // v1:n lähteet 0–9, v2:n uudet perään. off = kanava pois.
    enum Source
    {
        off = -1,
        out = 0, osc1, osc2, osc3, osc4, osc5, osc6, gateA, gateB, dac,
        outRight, driftX, driftY, env1, env2, mod1, mod2, automata,
        env3, env4, lfo1X, lfo1Y, lfo2X, lfo2Y,   // v3
        numSources
    };

    // Ei "{}"-alustusta: suuri alustuslista kaatoi MSVC:n linkittäjän
    // (LNK1163). std::atomic<float> alustuu C++20:ssa joka tapauksessa nollaksi.
    std::array<std::array<std::atomic<float>, size>, numChannels> data;
    std::atomic<std::uint32_t> writeCount { 0 };
    std::array<std::atomic<int>, numChannels> source { out, off, off, off };
    std::atomic<bool> enabled { false };   // ei kirjoiteta turhaan, kun skooppi on kiinni

    void write (int channel, std::uint32_t position, float value) noexcept
    {
        data[static_cast<std::size_t> (channel)][position & mask].store (value, std::memory_order_relaxed);
    }

    void commit (std::uint32_t numWritten) noexcept
    {
        writeCount.fetch_add (numWritten, std::memory_order_release);
    }

    float read (int channel, std::uint32_t index) const noexcept
    {
        return data[static_cast<std::size_t> (channel)][index & mask].load (std::memory_order_relaxed);
    }
};
