#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <juce_core/juce_core.h>

// -----------------------------------------------------------------------------
// LFO (v3, I-103, I-105): ajetaan modulaation ohjausnopeudella (n. 1,4 kHz).
// Kaksi lähtöä X ja Y (X/Y-sääntö: X = päälähtö, Y = moodin toinen lähtö).
//
//   CLASSIC – Shape liukuu sini > kolmio > saha > kantti. Y = sama aalto
//             Y Phase -verran edellä (25 % = 90°).
//   BEZIER  – satunnaiset pehmeät kaaret pisteestä toiseen (ADDAC507-henkinen).
//             Curve: 0 = suora, 50 % = pehmeä S, 100 % = tasanteet. Chaos vaihtelee
//             kaarien pituutta. Y = toinen, itsenäinen kaarisarja samalla tahdilla.
//   SWELL   – kolme päällekkäistä, keskenään epäsuhtaista aaltoa kuin mainingit
//             (ADDAC508-henkinen). Swell = sivuaaltojen määrä, Tide = hidas
//             voimakkuuden vaihtelu. Y = sama 90° siirrettynä.
//   STEPS   – 4–8 askeleen sekvensseri. Kello: Rate (FREE/SYNC) tai ulkoinen
//             (AUTOMATA, MIDI-nuotti, portti). X = askeleen arvo (Glide), Y = pulssi
//             askeleen alkupuoliskolla (0..1).
//   PENDULUM – (v4) kaksoisheiluri. Energy: pienellä säännöllinen keinunta, suurella
//             kaaos ja ympäri pyörähdykset; energiansäädin pitää liikkeen elossa
//             (ei sammu eikä karkaa). Ratio = heilurien massasuhde. X/Y = heilurien
//             kulmat (sini), normalisoitu hitaalla huippuseurannalla. Trig = heiluri 1
//             ohittaa alimman kohdan oikealle.
//   LORENZ  – (v4) Lorenzin attraktori. Chaos = rho 26…46; View kääntää Y:n
//             y-projektiosta z-projektioon. Trig = rata vaihtaa siipeä.
//
// Jokaisen kierroksen (STEPS: askeleen) alussa trigger = true (LFO:n Trig-kohde).
// Moodin vaihto ristihäivyttää 50 ms. Ei muistinvarauksia: turvallinen äänisäikeessä.
// -----------------------------------------------------------------------------
class Lfo
{
public:
    struct Settings
    {
        int mode = 0;                // LfoMode
        double rateHz = 1.0;         // kierroksia (STEPS: askelia) sekunnissa
        double syncCycles = -1.0;    // >= 0: hostin tahtiin lukittu paikka kierroksina (SYNC + toisto)
        float shape = 0.0f;          // 0..1
        float morph = 0.25f;         // 0..1
        int length = 8;              // STEPS 1..8
        bool externalClock = false;  // STEPS: askel vain ulkoisesta tikistä
        std::array<float, 8> steps {};   // -1..1
    };

    struct Output
    {
        float x = 0.0f, y = 0.0f;
        bool trigger = false;
        int step = 0;
    };

    explicit Lfo (juce::int64 seed) : random (seed), randomSeed (seed) {}

    void reset() noexcept
    {
        cycles = 0.0;
        random.setSeed (randomSeed);
        segFrom = segTo = segFromY = segToY = 0.0f;
        segPos = 0.0;
        segLength = 1.0;
        step = 0;
        glideFrom = glideTo = 0.0f;
        glidePos = 0.0;
        stepSeconds = 0.5;
        secondsSinceTick = 0.0;
        currentMode = -1;
        fadeRemaining = 0.0;
        out = {};
        th1 = 0.6; th2 = -0.3; w1 = w2 = 0.0;
        peakX = peakY = 0.3f;
        lx = -8.0; ly = 8.0; lz = 27.0;
    }

    // Uudelleenkäynnistys (esim. Reset-nuotti): kierros alkuun.
    void restart() noexcept { cycles = std::floor (cycles); segPos = 0.0; step = 0; }

    // dt = ohjausaskeleen kesto, externalTick = ulkoinen kellopulssi tällä askeleella.
    Output process (double dt, const Settings& s, bool externalTick) noexcept
    {
        Output o;

        if (s.mode != currentMode)
        {
            if (currentMode >= 0)
            {
                fadeFromX = out.x;
                fadeFromY = out.y;
                fadeRemaining = modeFadeSeconds;
            }
            currentMode = s.mode;
        }

        // --- Kierrosten kulku -------------------------------------------------------
        const double previous = cycles;
        const bool synced = s.syncCycles >= 0.0;
        if (synced)
            cycles = s.syncCycles;
        else
            cycles += std::max (0.0, s.rateHz) * dt;
        const bool wrapped = std::floor (cycles) != std::floor (previous);
        const double phase = cycles - std::floor (cycles);

        switch (s.mode)
        {
            case 0:   // CLASSIC
            {
                o.x = classicWave (phase, s.shape);
                const double yPhase = phase + static_cast<double> (s.morph);
                o.y = classicWave (yPhase - std::floor (yPhase), s.shape);
                o.trigger = wrapped;
                break;
            }

            case 1:   // BEZIER
            {
                bool newSegment = false;
                if (synced)
                {
                    newSegment = wrapped;
                    segPos = phase;
                }
                else
                {
                    segPos += std::max (0.0, s.rateHz) * dt / segLength;
                    newSegment = segPos >= 1.0;
                }

                if (newSegment)
                {
                    segFrom = segTo;
                    segFromY = segToY;
                    segTo = random.nextFloat() * 2.0f - 1.0f;
                    segToY = random.nextFloat() * 2.0f - 1.0f;
                    // Chaos: kaaren pituus vaihtelee enintään ±2 oktaavia (vain FREE-tilassa).
                    const double r = static_cast<double> (random.nextFloat()) * 2.0 - 1.0;
                    segLength = std::exp2 (2.0 * static_cast<double> (s.morph) * r);
                    if (! synced)
                        segPos = std::min (std::max (0.0, segPos - 1.0), 0.999);
                    o.trigger = true;
                }

                const float u = bezierEase (static_cast<float> (std::clamp (segPos, 0.0, 1.0)), s.shape);
                o.x = segFrom + (segTo - segFrom) * u;
                o.y = segFromY + (segToY - segFromY) * u;
                break;
            }

            case 2:   // SWELL
            {
                const double a = static_cast<double> (s.shape);
                const double t = cycles;
                const double twoPi = juce::MathConstants<double>::twoPi;
                const double norm = 1.0 + a + a * a;
                const double x = (std::sin (twoPi * t) + a * std::sin (twoPi * 1.618 * t + 1.3)
                                  + a * a * std::sin (twoPi * 2.414 * t + 2.1)) / norm;
                const double y = (std::cos (twoPi * t) + a * std::cos (twoPi * 1.618 * t + 1.3)
                                  + a * a * std::cos (twoPi * 2.414 * t + 2.1)) / norm;
                // Tide: n. 6,7 kierroksen välein hengittävä voimakkuus.
                const double tide = 1.0 - static_cast<double> (s.morph) * (0.5 - 0.5 * std::cos (twoPi * t / 6.7));
                o.x = static_cast<float> (x * tide);
                o.y = static_cast<float> (y * tide);
                o.trigger = wrapped;
                break;
            }

            case 4:   // PENDULUM
            {
                o = processPendulum (dt, s);
                break;
            }

            case 5:   // LORENZ
            {
                o = processLorenz (dt, s);
                break;
            }

            default:  // STEPS (3)
            {
                const int length = std::clamp (s.length, 1, 8);
                secondsSinceTick += dt;
                bool advance = false;

                if (s.externalClock)
                {
                    if (externalTick)
                    {
                        advance = true;
                        stepSeconds = std::clamp (secondsSinceTick, 0.002, 10.0);
                        step = (step + 1) % length;
                    }
                }
                else if (wrapped)
                {
                    advance = true;
                    stepSeconds = s.rateHz > 0.0 ? 1.0 / s.rateHz : 1.0;
                    step = synced ? static_cast<int> (static_cast<long long> (std::floor (cycles)) % length)
                                  : (step + 1) % length;
                }
                step = std::clamp (step, 0, length - 1);

                if (advance)
                {
                    secondsSinceTick = 0.0;
                    glideFrom = out.x;
                    glidePos = 0.0;
                    o.trigger = true;
                }
                glideTo = s.steps[static_cast<std::size_t> (step)];

                // Glide: liuku kestää Glide × askeleen pituus.
                const double glideTime = static_cast<double> (s.shape) * stepSeconds;
                glidePos += dt;
                const float g = glideTime <= 0.0 ? 1.0f : static_cast<float> (std::min (1.0, glidePos / glideTime));
                o.x = glideFrom + (glideTo - glideFrom) * g;
                o.y = secondsSinceTick < 0.5 * stepSeconds ? 1.0f : 0.0f;
                o.step = step;
                break;
            }
        }

        if (fadeRemaining > 0.0)
        {
            const float t = static_cast<float> (fadeRemaining / modeFadeSeconds);
            o.x += t * (fadeFromX - o.x);
            o.y += t * (fadeFromY - o.y);
            fadeRemaining -= dt;
        }

        o.step = step;
        out = o;
        return o;
    }

    const Output& getOutput() const noexcept { return out; }

private:
    // Sini > kolmio > saha > kantti (Shape 0..1), kaikki alkavat nollasta ylöspäin.
    static float classicWave (double p, float shape) noexcept
    {
        const double twoPi = juce::MathConstants<double>::twoPi;
        auto sine   = [twoPi] (double q) { return std::sin (twoPi * q); };
        auto tri    = [] (double q) { return q < 0.25 ? 4.0 * q : (q < 0.75 ? 2.0 - 4.0 * q : 4.0 * q - 4.0); };
        auto saw    = [] (double q) { const double r = q + 0.5; return 2.0 * (r - std::floor (r)) - 1.0; };
        auto square = [] (double q) { return q < 0.5 ? 1.0 : -1.0; };

        const double s = std::clamp (static_cast<double> (shape), 0.0, 1.0) * 3.0;
        double a, b, t;
        if (s < 1.0)      { a = sine (p); b = tri (p);    t = s; }
        else if (s < 2.0) { a = tri (p);  b = saw (p);    t = s - 1.0; }
        else              { a = saw (p);  b = square (p); t = s - 2.0; }
        return static_cast<float> (a + t * (b - a));
    }

    // Curve 0 = suora, 0,5 = smoothstep (S-käyrä), 1 = tuplattu smoothstep (tasanteet).
    static float bezierEase (float u, float curve) noexcept
    {
        auto smooth = [] (float v) { return v * v * (3.0f - 2.0f * v); };
        const float c = std::clamp (curve, 0.0f, 1.0f);
        if (c < 0.5f)
            return u + (smooth (u) - u) * (c * 2.0f);
        const float s1 = smooth (u);
        return s1 + (smooth (s1) - s1) * ((c - 0.5f) * 2.0f);
    }

    // --- PENDULUM (v4) --------------------------------------------------------
    Output processPendulum (double dt, const Settings& s) noexcept
    {
        Output o;
        constexpr double g = 1.0, l1 = 1.0, l2 = 1.0, m1 = 1.0;
        const double m2 = std::pow (4.0, (static_cast<double> (s.morph) - 0.5) * 2.0);   // 0,25…4
        const double flipEnergy = 2.0 * (m1 + m2) * g * l1 + 2.0 * m2 * g * l2;
        const double energy01 = std::clamp (static_cast<double> (s.shape), 0.0, 1.0);
        const double targetEnergy = flipEnergy * (0.02 + 1.3 * energy01 * energy01);

        // Simuloitu aika: luonnollinen jakso n. 2π yksikköä -> Rate = keinahduksia sekunnissa.
        const double simTime = juce::MathConstants<double>::twoPi * std::max (0.0, s.rateHz) * dt;
        const int n = std::clamp (static_cast<int> (std::ceil (simTime / 0.02)), 1, 200);
        const double h = simTime / n;

        auto deriv = [&] (const double* q, double* d)
        {
            const double delta = q[0] - q[1];
            const double den = 2.0 * m1 + m2 - m2 * std::cos (2.0 * delta);
            d[0] = q[2];
            d[1] = q[3];
            d[2] = (-g * (2.0 * m1 + m2) * std::sin (q[0]) - m2 * g * std::sin (q[0] - 2.0 * q[1])
                    - 2.0 * std::sin (delta) * m2 * (q[3] * q[3] * l2 + q[2] * q[2] * l1 * std::cos (delta))) / (l1 * den);
            d[3] = (2.0 * std::sin (delta) * (q[2] * q[2] * l1 * (m1 + m2) + g * (m1 + m2) * std::cos (q[0])
                    + q[3] * q[3] * l2 * m2 * std::cos (delta))) / (l2 * den);
        };

        const double previousTh1 = th1;
        for (int i = 0; i < n; ++i)
        {
            double q[4] { th1, th2, w1, w2 }, k1[4], k2[4], k3[4], k4[4], t[4];
            deriv (q, k1);
            for (int j = 0; j < 4; ++j) t[j] = q[j] + 0.5 * h * k1[j];
            deriv (t, k2);
            for (int j = 0; j < 4; ++j) t[j] = q[j] + 0.5 * h * k2[j];
            deriv (t, k3);
            for (int j = 0; j < 4; ++j) t[j] = q[j] + h * k3[j];
            deriv (t, k4);
            for (int j = 0; j < 4; ++j) q[j] += h / 6.0 * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]);
            th1 = q[0]; th2 = q[1]; w1 = q[2]; w2 = q[3];

            // Energiansäädin: nopeuksia skaalataan hieman kohti tavoite-energiaa
            // (korvaa vaimennuksen ja käyttövoiman: liike ei sammu eikä karkaa).
            const double delta = th1 - th2;
            const double kinetic = 0.5 * (m1 + m2) * l1 * l1 * w1 * w1 + 0.5 * m2 * l2 * l2 * w2 * w2
                                   + m2 * l1 * l2 * w1 * w2 * std::cos (delta);
            const double potential = (m1 + m2) * g * l1 * (1.0 - std::cos (th1)) + m2 * g * l2 * (1.0 - std::cos (th2));
            if (kinetic < 1.0e-6 && potential < 1.0e-6)
                w1 = 0.2;   // levossa: pieni tönäisy
            else if (kinetic > 1.0e-9)
            {
                const double f = std::clamp (1.0 + 0.5 * h * (targetEnergy - kinetic - potential) / std::max (kinetic, 0.05), 0.95, 1.05);
                w1 *= f;
                w2 *= f;
            }
        }

        // Kulmat pidetään välillä -π..π (pyörähdykset), NaN-vahti.
        auto wrap = [] (double v) { return std::remainder (v, juce::MathConstants<double>::twoPi); };
        th1 = wrap (th1);
        th2 = wrap (th2);
        if (! std::isfinite (th1) || ! std::isfinite (th2) || ! std::isfinite (w1) || ! std::isfinite (w2)
            || std::abs (w1) > 100.0 || std::abs (w2) > 100.0)
        {
            th1 = 0.6; th2 = -0.3; w1 = w2 = 0.0;
        }

        // Normalisointi hitaalla huippuseurannalla: pienelläkin energialla lähtö käyttää koko alueen.
        const float rawX = static_cast<float> (std::sin (th1));
        const float rawY = static_cast<float> (std::sin (th2));
        const float release = static_cast<float> (std::exp (-dt / 8.0));
        peakX = std::max (std::abs (rawX), peakX * release);
        peakY = std::max (std::abs (rawY), peakY * release);
        o.x = std::clamp (rawX / std::max (peakX, 0.05f), -1.0f, 1.0f);
        o.y = std::clamp (rawY / std::max (peakY, 0.05f), -1.0f, 1.0f);
        o.trigger = previousTh1 < 0.0 && th1 >= 0.0 && w1 > 0.0;
        return o;
    }

    // --- LORENZ (v4) ----------------------------------------------------------
    Output processLorenz (double dt, const Settings& s) noexcept
    {
        Output o;
        constexpr double sigma = 10.0, beta = 8.0 / 3.0;
        const double rho = 26.0 + 20.0 * std::clamp (static_cast<double> (s.shape), 0.0, 1.0);
        const double simTime = 0.7 * std::max (0.0, s.rateHz) * dt;   // Rate ≈ kierroksia siiven ympäri sekunnissa
        const int n = std::clamp (static_cast<int> (std::ceil (simTime / 0.004)), 1, 400);
        const double h = simTime / n;
        const double previousX = lx;

        auto deriv = [&] (const double* q, double* d)
        {
            d[0] = sigma * (q[1] - q[0]);
            d[1] = q[0] * (rho - q[2]) - q[1];
            d[2] = q[0] * q[1] - beta * q[2];
        };
        for (int i = 0; i < n; ++i)
        {
            double q[3] { lx, ly, lz }, k1[3], k2[3], k3[3], k4[3], t[3];
            deriv (q, k1);
            for (int j = 0; j < 3; ++j) t[j] = q[j] + 0.5 * h * k1[j];
            deriv (t, k2);
            for (int j = 0; j < 3; ++j) t[j] = q[j] + 0.5 * h * k2[j];
            deriv (t, k3);
            for (int j = 0; j < 3; ++j) t[j] = q[j] + h * k3[j];
            deriv (t, k4);
            for (int j = 0; j < 3; ++j) q[j] += h / 6.0 * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]);
            lx = q[0]; ly = q[1]; lz = q[2];
        }
        if (! std::isfinite (lx) || ! std::isfinite (ly) || ! std::isfinite (lz) || std::abs (lx) > 200.0 || std::abs (lz) > 300.0)
        {
            lx = -8.0; ly = 8.0; lz = 27.0;
        }

        const float view = std::clamp (s.morph, 0.0f, 1.0f);
        o.x = static_cast<float> (std::clamp (lx / 20.0, -1.0, 1.0));
        const float yProj = static_cast<float> (std::clamp (ly / 27.0, -1.0, 1.0));
        const float zProj = static_cast<float> (std::clamp ((lz - rho) / 20.0, -1.0, 1.0));
        o.y = yProj + view * (zProj - yProj);
        o.trigger = (previousX < 0.0) != (lx < 0.0);
        return o;
    }

    // PENDULUM ja LORENZ -tila
    double th1 = 0.6, th2 = -0.3, w1 = 0.0, w2 = 0.0;
    float peakX = 0.3f, peakY = 0.3f;
    double lx = -8.0, ly = 8.0, lz = 27.0;

    static constexpr double modeFadeSeconds = 0.05;

    juce::Random random;
    juce::int64 randomSeed;
    double cycles = 0.0;

    // BEZIER
    float segFrom = 0.0f, segTo = 0.0f, segFromY = 0.0f, segToY = 0.0f;
    double segPos = 0.0, segLength = 1.0;

    // STEPS
    int step = 0;
    float glideFrom = 0.0f, glideTo = 0.0f;
    double glidePos = 0.0, stepSeconds = 0.5, secondsSinceTick = 0.0;

    int currentMode = -1;
    float fadeFromX = 0.0f, fadeFromY = 0.0f;
    double fadeRemaining = 0.0;
    Output out;
};
