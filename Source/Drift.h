#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

// -----------------------------------------------------------------------------
// Drift: hidas, itsestään vaeltava kaaosmoottori (vrt. "Sloth"-tyyppiset
// kaaosmoduulit; oma toteutus, ei valmistajan piiriä).
//
// Pohjana klassinen Rösslerin järjestelmä – kolme toisiinsa kytkettyä
// muuttujaa, jotka kiertävät spiraalia, jonka koko vaihtelee kaoottisesti:
//     dx/dt = -y - z
//     dy/dt =  x + a*y
//     dz/dt =  b + z*(x - c)        (a = 0,2, b = 0,2, c = 5,7)
// x ja y kiertävät toisiaan (kuin hitaasti huojuva ympyrä), z "potkaisee"
// välillä kiertoa -> liike ei koskaan toista itseään täsmälleen.
//
// Lähdöt X ja Y ovat n. -1..+1. Yksi kierros kestää n. 2π aikayksikköä, joten
// kierroksen kesto sekunteina säädetään aikaskaalalla.
//
// Laskenta: RK4 (tarkka ja vakaa numeerinen integrointi) kerran
// stepSamples-näytteen välein – liike on hidasta, joten tämä riittää ja on
// kevyt. Ei muistinvarauksia: turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------
class DriftGenerator
{
public:
    static constexpr int stepSamples = 32;   // integrointiaskel näytteinä

    void reset() noexcept
    {
        // Kiinteä alkutila -> sama liike joka käynnistyksen jälkeen (toistettavuus).
        // Piste valmiiksi attraktorin radalla: Drift liikkuu täydellä laajuudella
        // heti (alkutilasta 1, 1, 1 spiraali kasvoi täyteen kokoon vasta n.
        // kolmen kierroksen jälkeen).
        x = 0.0;
        y = -9.0;
        z = 0.03;
    }

    // cycleSeconds = yhden kierroksen likimääräinen kesto sekunteina.
    void setCycleSeconds (double cycleSeconds, double sampleRate) noexcept
    {
        const double timeUnitsPerSecond = juce::MathConstants<double>::twoPi / juce::jmax (0.1, cycleSeconds);
        dt = timeUnitsPerSecond * static_cast<double> (stepSamples) / sampleRate;
    }

    // Edistää järjestelmää yhden askeleen.
    void step() noexcept
    {
        // RK4: lasketaan suunta neljässä kohdassa askeleen aikana ja otetaan
        // painotettu keskiarvo (vrt. "katso eteenpäin ennen kuin astut").
        auto derivative = [] (double px, double py, double pz, double& dx, double& dy, double& dz)
        {
            dx = -py - pz;
            dy = px + a * py;
            dz = b + pz * (px - c);
        };

        double k1x, k1y, k1z, k2x, k2y, k2z, k3x, k3y, k3z, k4x, k4y, k4z;
        derivative (x, y, z, k1x, k1y, k1z);
        derivative (x + 0.5 * dt * k1x, y + 0.5 * dt * k1y, z + 0.5 * dt * k1z, k2x, k2y, k2z);
        derivative (x + 0.5 * dt * k2x, y + 0.5 * dt * k2y, z + 0.5 * dt * k2z, k3x, k3y, k3z);
        derivative (x + dt * k3x, y + dt * k3y, z + dt * k3z, k4x, k4y, k4z);

        x += dt / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        y += dt / 6.0 * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
        z += dt / 6.0 * (k1z + 2.0 * k2z + 2.0 * k3z + k4z);

        // NaN-vahti myös tänne (suunnitelma): jos laskenta karkaa, alkutilaan.
        if (! std::isfinite (x) || ! std::isfinite (y) || ! std::isfinite (z)
            || std::abs (x) > 100.0 || std::abs (y) > 100.0 || std::abs (z) > 100.0)
            reset();
    }

    // Lähdöt n. -1..+1 (x ja y liikkuvat Rösslerin järjestelmässä n. -11..+12).
    float getX() const noexcept { return static_cast<float> (juce::jlimit (-1.0, 1.0, x / 12.0)); }
    float getY() const noexcept { return static_cast<float> (juce::jlimit (-1.0, 1.0, y / 12.0)); }

private:
    static constexpr double a = 0.2;
    static constexpr double b = 0.2;
    static constexpr double c = 5.7;

    double x = 0.0, y = -9.0, z = 0.03;
    double dt = 0.001;
};
