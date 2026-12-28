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

    // v4 build 2: valittava kaaostyyppi (järjestys = driftTypeChoices, Parameters.h).
    //   SLOTH  – alkuperäinen Rössler (yllä).
    //   TRIPLE – kolme Rössleriä eri nopeuksilla (1×, n. 4× ja n. 100× hitaampi):
    //            nopea, keskinopea ja "jäätikkö" yhtä aikaa.
    //   HYPER  – kaksi toisiinsa kytkettyä, eri tahtiin kiertävää Rössleriä
    //            (hyperkaoottinen käytös: levottomampi, vähemmän ennustettava).
    //   JERK   – Sprottin "jerk"-yhtälö (x:n kolmas derivaatta = -A x'' - x' + |x| - 1):
    //            yksinkertainen, terävämmät käänteet.
    //   WELL   – pakotettu Duffing-värähtelijä kahdella kuopalla: pitkiä vakaita
    //            jaksoja ja äkillisiä hyppyjä (kuin radioaseman vaihtuminen).
    // Character (0..1, 0,5 = perusasetus) säätää kunkin järjestelmän villiyttä;
    // Spread (0..1, 0,5 = alkuperäinen) säätää X:n ja Y:n eroa: 0 = sama reitti,
    // 0,5 = järjestelmän omat X ja Y, 1 = Y kolmannesta, riippumattomammasta muuttujasta.
    enum Type { sloth = 0, triple, hyper, jerk, well };

    void reset() noexcept
    {
        // Kiinteä alkutila -> sama liike joka käynnistyksen jälkeen (toistettavuus).
        // Piste valmiiksi attraktorin radalla: Drift liikkuu täydellä laajuudella
        // heti (alkutilasta 1, 1, 1 spiraali kasvoi täyteen kokoon vasta n.
        // kolmen kierroksen jälkeen).
        x = 0.0;
        y = -9.0;
        z = 0.03;
        resetExtra();
        fadeRemaining = 0;
    }

    // cycleSeconds = yhden kierroksen likimääräinen kesto sekunteina.
    void setCycleSeconds (double cycleSeconds, double sampleRate) noexcept
    {
        const double timeUnitsPerSecond = juce::MathConstants<double>::twoPi / juce::jmax (0.1, cycleSeconds);
        dt = timeUnitsPerSecond * static_cast<double> (stepSamples) / sampleRate;
    }

    // v4: tyyppi, Character ja Spread (0..1). Tyypin vaihto aloittaa uuden järjestelmän
    // radalta ja ristihäivyttää lähdöt n. 2 sekunnissa (viritys ei hyppää).
    void setShape (int newType, float newCharacter, float newSpread) noexcept
    {
        newType = juce::jlimit (0, static_cast<int> (well), newType);
        if (newType != type)
        {
            fadeFromX = getX();
            fadeFromY = getY();
            fadeRemaining = fadeSteps;
            type = newType;
            x = 0.0; y = -9.0; z = 0.03;
            resetExtra();
        }
        character = juce::jlimit (0.0f, 1.0f, newCharacter);
        spread = juce::jlimit (0.0f, 1.0f, newSpread);
    }

    // Edistää järjestelmää yhden askeleen.
    void step() noexcept
    {
        switch (type)
        {
            case triple:
                stepRossler (x, y, z, dt, rosslerC());
                stepRossler (x2, y2, z2, dt * 0.23, rosslerC());
                stepRossler (x3, y3, z3, dt * 0.01, rosslerC());
                break;
            case hyper:
            {
                // Kaksi Rössleriä (toinen 1,37× nopeampi), kytketty x-muuttujista.
                // Kytkentä Characterin mukaan: 0 = lähes erilliset, 1 = vahvasti kytketyt.
                const double k = 0.02 + 0.25 * static_cast<double> (character);
                const double cx = x, cx2 = x2;
                stepRossler (x, y, z, dt, c);
                stepRossler (x2, y2, z2, dt * 1.37, c);
                x  += dt * k * (cx2 - cx);
                x2 += dt * 1.37 * k * (cx - cx2);
                break;
            }
            case jerk:
            {
                // A 0,60…0,70 on kaoottinen alue (alle n. 0,55 rata karkaa).
                const double coeff = 0.6 + 0.1 * static_cast<double> (character);
                auto f = [coeff] (const double* s, double* d)
                {
                    d[0] = s[1];
                    d[1] = s[2];
                    d[2] = -coeff * s[2] - s[1] + std::abs (s[0]) - 1.0;
                };
                double st[3] { jx, jy, jz };
                rk4<3> (st, dt, f);
                jx = st[0]; jy = st[1]; jz = st[2];
                break;
            }
            case well:
            {
                // x'' = -0,25 x' + x - x^3 + g cos(t); g 0,25…0,42 (Character).
                const double g = 0.25 + 0.17 * static_cast<double> (character);
                auto f = [g] (const double* s, double* d)
                {
                    d[0] = s[1];
                    d[1] = -0.25 * s[1] + s[0] - s[0] * s[0] * s[0] + g * std::cos (s[2]);
                    d[2] = 1.0;
                };
                double st[3] { wx, wv, wt };
                rk4<3> (st, dt, f);
                wx = st[0]; wv = st[1];
                wt = std::fmod (st[2], juce::MathConstants<double>::twoPi);
                break;
            }
            default:   // SLOTH
                stepRossler (x, y, z, dt, rosslerC());
                break;
        }

        // NaN-vahti myös tänne (suunnitelma): jos laskenta karkaa, alkutilaan.
        auto bad = [] (double v, double limit) { return ! std::isfinite (v) || std::abs (v) > limit; };
        if (bad (x, 100.0) || bad (y, 100.0) || bad (z, 100.0) || bad (x2, 100.0) || bad (y2, 100.0) || bad (z2, 100.0)
            || bad (x3, 100.0) || bad (y3, 100.0) || bad (z3, 100.0) || bad (jx, 20.0) || bad (jy, 20.0) || bad (jz, 20.0)
            || bad (wx, 10.0) || bad (wv, 10.0))
        {
            x = 0.0; y = -9.0; z = 0.03;
            resetExtra();
        }

        if (fadeRemaining > 0)
            --fadeRemaining;
    }

    // Lähdöt n. -1..+1 (x ja y liikkuvat Rösslerin järjestelmässä n. -11..+12).
    float getX() const noexcept { return fade (rawX(), fadeFromX); }
    float getY() const noexcept { return fade (spreadY(), fadeFromY); }

private:
    static constexpr double a = 0.2;
    static constexpr double b = 0.2;
    static constexpr double c = 5.7;
    static constexpr int fadeSteps = 3000;   // n. 2 s (32 näytteen askelin 48 kHz:llä)

    // Character 0,5 -> täsmälleen c = 5,7 (vanhat soundit ennallaan); 0 = 4,8, 1 = 6,7.
    double rosslerC() const noexcept
    {
        return character == 0.5f ? c : c * std::pow (1.4, static_cast<double> (character) - 0.5);
    }

    static void stepRossler (double& px, double& py, double& pz, double h, double cc) noexcept
    {
        // RK4: lasketaan suunta neljässä kohdassa askeleen aikana ja otetaan
        // painotettu keskiarvo (vrt. "katso eteenpäin ennen kuin astut").
        auto derivative = [cc] (double qx, double qy, double qz, double& dx, double& dy, double& dz)
        {
            dx = -qy - qz;
            dy = qx + a * qy;
            dz = b + qz * (qx - cc);
        };

        double k1x, k1y, k1z, k2x, k2y, k2z, k3x, k3y, k3z, k4x, k4y, k4z;
        derivative (px, py, pz, k1x, k1y, k1z);
        derivative (px + 0.5 * h * k1x, py + 0.5 * h * k1y, pz + 0.5 * h * k1z, k2x, k2y, k2z);
        derivative (px + 0.5 * h * k2x, py + 0.5 * h * k2y, pz + 0.5 * h * k2z, k3x, k3y, k3z);
        derivative (px + h * k3x, py + h * k3y, pz + h * k3z, k4x, k4y, k4z);

        px += h / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        py += h / 6.0 * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
        pz += h / 6.0 * (k1z + 2.0 * k2z + 2.0 * k3z + k4z);
    }

    template <int N, typename F>
    static void rk4 (double* s, double h, F f) noexcept
    {
        double k1[N], k2[N], k3[N], k4[N], t[N];
        f (s, k1);
        for (int i = 0; i < N; ++i) t[i] = s[i] + 0.5 * h * k1[i];
        f (t, k2);
        for (int i = 0; i < N; ++i) t[i] = s[i] + 0.5 * h * k2[i];
        f (t, k3);
        for (int i = 0; i < N; ++i) t[i] = s[i] + h * k3[i];
        f (t, k4);
        for (int i = 0; i < N; ++i) s[i] += h / 6.0 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }

    void resetExtra() noexcept
    {
        x2 = 3.0; y2 = 5.0; z2 = 0.03;    // eri kohta radalla -> eri vaihe
        x3 = -6.0; y3 = 2.0; z3 = 0.03;
        jx = 0.0; jy = 0.5; jz = 0.0;
        wx = 1.0; wv = 0.0; wt = 0.0;
    }

    static float clampUnit (double v) noexcept { return static_cast<float> (juce::jlimit (-1.0, 1.0, v)); }

    // Järjestelmän omat X, Y ja "kolmas" (Spreadin yläpää), kaikki n. -1..+1.
    float rawX() const noexcept
    {
        switch (type)
        {
            case triple: return clampUnit (0.6 * x / 12.0 + 0.4 * x3 / 12.0);
            case hyper:  return clampUnit (x / 12.0);
            case jerk:   return clampUnit ((jx + 0.6) / 1.9);
            case well:   return clampUnit (wx / 1.5);
            default:     return clampUnit (x / 12.0);
        }
    }
    float rawY() const noexcept
    {
        switch (type)
        {
            case triple: return clampUnit (0.6 * y2 / 12.0 + 0.4 * y3 / 12.0);
            case hyper:  return clampUnit (y2 / 12.0);
            case jerk:   return clampUnit (jy / 1.9);
            case well:   return clampUnit (wv / 1.2);
            default:     return clampUnit (y / 12.0);
        }
    }
    float rawThird() const noexcept
    {
        switch (type)
        {
            case triple: return clampUnit (x2 / 12.0);
            case hyper:  return clampUnit (x2 / 12.0);
            case jerk:   return clampUnit (jz / 1.7);
            case well:   return clampUnit (std::cos (wt));
            default:     return clampUnit ((z - 6.0) / 6.0);
        }
    }

    // Spread 0,5 = täsmälleen järjestelmän oma Y (vanhat soundit ennallaan).
    float spreadY() const noexcept
    {
        const float yv = rawY();
        if (spread == 0.5f)
            return yv;
        if (spread < 0.5f)
        {
            const float angle = spread * 2.0f * juce::MathConstants<float>::halfPi;   // 0 = X, 90° = Y
            return rawX() * std::cos (angle) + yv * std::sin (angle);
        }
        const float angle = (spread - 0.5f) * 2.0f * juce::MathConstants<float>::halfPi;
        return yv * std::cos (angle) + rawThird() * std::sin (angle);
    }

    float fade (float value, float from) const noexcept
    {
        if (fadeRemaining <= 0)
            return value;
        const float t = static_cast<float> (fadeRemaining) / static_cast<float> (fadeSteps);
        return value + t * (from - value);
    }

    double x = 0.0, y = -9.0, z = 0.03;
    double x2 = 3.0, y2 = 5.0, z2 = 0.03, x3 = -6.0, y3 = 2.0, z3 = 0.03;
    double jx = 0.0, jy = 0.5, jz = 0.0;
    double wx = 1.0, wv = 0.0, wt = 0.0;
    double dt = 0.001;
    int type = sloth;
    float character = 0.5f, spread = 0.5f;
    float fadeFromX = 0.0f, fadeFromY = 0.0f;
    int fadeRemaining = 0;
};
