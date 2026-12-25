#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// I-126: vastaanottimet kuuntelevat samaa Tunerin jälkeistä stereolähetystä.
// Nuotti ei koske lähettimen viritykseen, takaisinkytkentöihin eikä kelloihin.
class KeyboardReceivers
{
    static constexpr double tau = 6.283185307179586;
    using Pair = std::array<float, 2>;

    struct Band
    {
        float c = 0, s = 0, feed = 0;
        Pair re {}, im {};

        // Vaimennettu kompleksinen resonanssi. Syöttö 1-r pitää vahvistuksen
        // rajattuna myös jatkuvalla kantoaallolla täsmälleen kaistan keskellä.
        void tune (double hz, double width, double rate) noexcept
        {
            const double r = std::exp (-tau * width / rate);
            c = static_cast<float> (r * std::cos (tau * hz / rate));
            s = static_cast<float> (r * std::sin (tau * hz / rate));
            feed = static_cast<float> (1.0 - r);
        }

        float run (std::size_t ch, float x) noexcept
        {
            const float next = c * re[ch] - s * im[ch] + feed * x;
            im[ch] = s * re[ch] + c * im[ch];
            re[ch] = next;
            return next;
        }
    };

    struct Voice
    {
        int channel = 0, note = -1;
        bool held = false, sustained = false;
        std::uint64_t serial = 0;
        float velocity = 0, envelope = 0;
        double c = 1, s = 0, stepC = 1, stepS = 0;
        int count = 0;
        std::array<Band, 3> bands {};
        Pair last {};

        bool open() const noexcept { return held || sustained; }

        void tune (double rate) noexcept
        {
            const double hz = 440.0 * std::exp2 ((note - 69) / 12.0);
            stepC = std::cos (tau * hz / rate);
            stepS = std::sin (tau * hz / rate);
            const double width = (0.008 + 0.016 * velocity) * hz + 1.5;
            for (int k = 1; k <= 3 && k * hz < rate * 0.46; ++k)
                bands[static_cast<std::size_t> (count++)].tune (k * hz, width * k, rate);
        }

        void render (const Pair& input, const Pair& strength, const Pair& treble) noexcept
        {
            const double next = c * stepC - s * stepS;
            s = s * stepC + c * stepS;
            c = next;
            const float fundamental = static_cast<float> (s);
            const float second = static_cast<float> (2 * s * c);
            const float third = fundamental * (3 - 4 * fundamental * fundamental);

            for (std::size_t ch = 0; ch < 2; ++ch)
            {
                // Kapea lähete ei aina osu kaistoihin. Sen AC-taso ohjaa siksi
                // myös paikallisoskillaattoria ja yläkaista sen sointiväriä.
                // Hiljainen asema ei syötä kumpaakaan reittiä.
                const float colour = velocity * (0.25f * strength[ch] + 0.65f * treble[ch]);
                float value = strength[ch] * fundamental + 0.68f * bands[0].run (ch, input[ch]);
                if (count > 1)
                    value += 0.46f * colour * second + 0.6f * bands[1].run (ch, input[ch]);
                if (count > 2)
                    value += 0.32f * colour * third + 0.48f * bands[2].run (ch, input[ch]);
                last[ch] = envelope * velocity * value;
            }
        }
    };

public:
    void prepare (double sampleRate, bool enabled) noexcept
    {
        *this = {};
        rate = sampleRate;
        blend = enabled ? 1.0f : 0.0f;
        fadeStep = static_cast<float> (1.0 / (0.016 * rate));
        auto coeff = [this] (double hz) { return static_cast<float> (1 - std::exp (-tau * hz / rate)); };
        dcCoeff = coeff (16);
        highCoeff = coeff (1300);
        attackCoeff = coeff (90);
        decayCoeff = coeff (7);
        stealCoeff = coeff (120);
    }

    void noteOn (int channel, int note, float velocity) noexcept
    {
        if (note < 24 || note > 127 || channel < 1 || channel > 16)
            return;
        // Sama kosketin uudelleen, vapaa paikka, hiljaisin häntä, pedaali,
        // lopuksi vanhin painettu. Vanhan näytteen lyhyt häivytys estää hypyn.
        auto priority = [=] (const Voice& v)
        {
            if (v.note == note && v.channel == channel) return 0;
            if (v.note < 0) return 1;
            return v.held ? 4 : (v.sustained ? 3 : 2);
        };
        auto& v = *std::min_element (voices.begin(), voices.end(), [&] (const Voice& a, const Voice& b)
        {
            if (priority (a) != priority (b)) return priority (a) < priority (b);
            if (priority (a) == 2) return a.envelope * a.velocity < b.envelope * b.velocity;
            return a.serial < b.serial;
        });
        for (std::size_t ch = 0; ch < 2; ++ch)
            residue[ch] += v.last[ch];
        v = {};
        v.channel = channel;
        v.note = note;
        v.velocity = velocity;
        v.held = true;
        v.serial = ++serial;
        v.tune (rate);
    }

    void noteOff (int channel, int note) noexcept
    {
        for (auto& v : voices)
            if (v.channel == channel && v.note == note && v.held)
            {
                v.held = false;
                v.sustained = pedal[static_cast<std::size_t> (channel)];
                if (! v.sustained && blend == 0) v = {};
            }
    }

    void sustain (int channel, bool down) noexcept
    {
        if (channel < 1 || channel > 16) return;
        pedal[static_cast<std::size_t> (channel)] = down;
        if (! down)
            for (auto& v : voices)
                if (v.channel == channel)
                {
                    v.sustained = false;
                    if (! v.held && blend == 0) v = {};
                }
    }

    void allOff (bool immediate) noexcept
    {
        pedal = {};
        for (auto& v : voices)
            v.held = v.sustained = false;
        if (immediate || blend == 0)
        {
            voices = {};
            residue = {};
            peak = 0;
        }
    }

    float level() const noexcept { return peak; }

    void mix (bool enabled, float left, float right, float gain, float attack, float release,
              float wheel, float& outL, float& outR) noexcept
    {
        // Ohituksessa pidetään kosketin- ja pedaalitieto, ei lasketa resonansseja.
        if (! enabled && blend == 0.0f)
            return;
        blend = enabled ? std::min (1.0f, blend + fadeStep) : std::max (0.0f, blend - fadeStep);
        if (blend == 0.0f)
        {
            residue = {};
            for (auto& v : voices)
            {
                if (! v.open()) v = {};
                v.last = {};
                v.envelope = 0;
                for (auto& b : v.bands) b.re = b.im = {};
            }
            dc = low = strength = treble = {};
            norm = 1;
            peak = interference = 0;
            return;
        }

        Pair input { left, right };
        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            dc[ch] += dcCoeff * (input[ch] - dc[ch]);
            input[ch] -= dc[ch];
            low[ch] += highCoeff * (input[ch] - low[ch]);
            const float amp = std::abs (input[ch]);
            strength[ch] += (amp > strength[ch] ? attackCoeff : decayCoeff) * (amp - strength[ch]);
            treble[ch] += attackCoeff * (std::abs (input[ch] - low[ch]) - treble[ch]);
        }
        interference += attackCoeff * (wheel - interference);
        Pair sum = residue;
        float power = 0, direct = 0;
        peak = 0;
        for (auto& v : voices)
        {
            if (v.note < 0) continue;
            v.envelope = v.open() ? std::min (1.0f, v.envelope + attack) : std::max (0.0f, v.envelope - release);
            if (v.envelope == 0.0f)
            {
                v = {};
                continue;
            }
            if (v.count == 0) continue;  // Näytetaajuus ei riitä perussäveleen.
            v.render (input, strength, treble);
            peak = std::max (peak, v.envelope);
            direct = std::max (direct, v.envelope * v.velocity);
            power += v.envelope * v.envelope;
            for (std::size_t ch = 0; ch < 2; ++ch) sum[ch] += v.last[ch];
        }
        // Suora lähetys mukaan vain kerran. Soinnun tasonsäätö seuraa häntiä
        // hitaasti, jotta uuden äänen aloitus tai varaus ei katkaise muita.
        norm += decayCoeff * (std::max (1.0f, power) - norm);
        const float scale = 0.85f / std::sqrt (norm);
        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            residue[ch] *= 1.0f - stealCoeff;
            if (std::abs (residue[ch]) < 1.0e-8f) residue[ch] = 0;
            sum[ch] = scale * sum[ch] + (0.095f + 0.55f * interference) * direct * input[ch];
        }
        outL = (1 - blend) * outL + blend * gain * sum[0];
        outR = (1 - blend) * outR + blend * gain * sum[1];
    }

private:
    double rate = 48000;
    float blend = 0, fadeStep = 0, peak = 0, interference = 0, norm = 1;
    float dcCoeff = 0, highCoeff = 0, attackCoeff = 0, decayCoeff = 0, stealCoeff = 0;
    Pair dc {}, low {}, strength {}, treble {}, residue {};
    std::array<Voice, 4> voices {};
    std::array<bool, 17> pedal {};
    std::uint64_t serial = 0;
};
