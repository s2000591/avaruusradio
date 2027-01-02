#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "UiTheme.h"

#include <map>

// -----------------------------------------------------------------------------
// FLOW-välilehti (I-017, v4.1): elävä signaalikaavio.
//
// Aiempi kaavio oli kiinteä kuva (M-34). Nyt jokainen reitti piirretään sen mukaan, mitä
// presetissä oikeasti tapahtuu: käytössä olevat reitit ovat kirkkaita ja niissä kulkee
// pisteitä, käyttämättömät ovat himmeitä. Modulaattorit ovat kortteina alhaalla, ja
// niistä kulkee viiva kohteeseen.
//
// Värit teemasta: ääni = zoneSound, ohjaus ja takaisinkytkentä = lfo, modulaatio = modulation.
// Kaavio lukee vain parametreja ja UiMetersin arvoja; ajastin käy vain näkyvissä.
// -----------------------------------------------------------------------------
class FlowDiagram final : public juce::Component, private juce::Timer
{
public:
    explicit FlowDiagram (AvaruusradioProcessor& p) : processor (p)
    {
        sourceNames = juce::StringArray::fromTokens (modSourceChoices, "|", "");
        targetNames = juce::StringArray::fromTokens (modTargetChoices, "|", "");
    }

    void visibilityChanged() override
    {
        if (isVisible())
            startTimerHz (30);
        else
            stopTimer();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace UiTheme;
        g.setColour (panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f);
        g.setColour (panelBorder);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 1.0f);

        time = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        auto& meters = processor.uiMeters;
        const float chaos = real (Param::chaos) / 100.0f;

        // --- Tasot ja käytössä olevat osat ------------------------------------------------
        const auto tapText = scanText (Param::tap);
        const float oscLevel = real (Param::oscLevel) / 100.0f, logicLevel = real (Param::logicLevel) / 100.0f,
                    dacLevel = real (Param::dacLevel) / 100.0f;
        const std::array<float, 2> gateLevel { logicLevel * real (Param::gateALevel) / 100.0f, logicLevel * real (Param::gateBLevel) / 100.0f };
        const std::array<float, 2> feedback { processor.isFeedbackActive (0) ? real (Param::fbAAmount) * chaos : 0.0f,
                                              processor.isFeedbackActive (1) ? real (Param::fbBAmount) * chaos : 0.0f };
        const std::array<juce::String, 2> fbSource { scanText (Param::fbASource), scanText (Param::fbBSource) };
        const std::array<juce::String, 2> fbDest { scanText (Param::fbADest), scanText (Param::fbBDest) };
        const float drift = real (Param::driftAmount) / 100.0f;
        auto uses = [] (const juce::String& list, int osc) { return list.contains ("ALL") || list.contains (juce::String (osc + 1)); };

        // --- Oskillaattorit ja FM-ketju -----------------------------------------------------
        heading (g, "OSCILLATORS + FM CHAIN", 24, 12);
        for (int i = 0; i < numOscillators; ++i)
            nodes["osc" + juce::String (i)] = { 40.0f + 118.0f * static_cast<float> (i), 34.0f, 92.0f, 56.0f };
        nodes["tap"]    = { 300.0f, 140.0f, 150.0f, 46.0f };
        nodes["gate0"]  = { 40.0f,  226.0f, 130.0f, 56.0f };
        nodes["gate1"]  = { 186.0f, 226.0f, 130.0f, 56.0f };
        nodes["reg"]    = { 346.0f, 226.0f, 150.0f, 56.0f };
        nodes["dac"]    = { 530.0f, 226.0f, 76.0f,  56.0f };
        nodes["fb0"]    = { 120.0f, 336.0f, 220.0f, 50.0f };
        nodes["fb1"]    = { 370.0f, 336.0f, 220.0f, 50.0f };
        nodes["mix"]    = { 664.0f, 230.0f, 48.0f,  48.0f };
        nodes["drift"]  = { 800.0f, 34.0f,  150.0f, 56.0f };
        nodes["global"] = { 980.0f, 34.0f,  150.0f, 56.0f };
        const float chainY = 226.0f;
        const std::array<std::pair<const char*, float>, 6> chain {{ { "tuner", 82.0f }, { "volume", 62.0f }, { "midi", 66.0f },
                                                                    { "rx1", 72.0f }, { "rx2", 72.0f }, { "safety", 60.0f } }};
        float chainX = 742.0f;
        for (const auto& c : chain)
        {
            nodes[c.first] = { chainX, chainY, c.second, 56.0f };
            chainX += c.second + 12.0f;
        }

        // Modulaattorikorttien paikat tarvitaan ennen viivoja.
        for (int i = 0; i < numCards; ++i)
            nodes["card" + juce::String (i)] = { 24.0f + 133.2f * static_cast<float> (i), 448.0f, 126.0f, 116.0f };

        for (int i = 0; i + 1 < numOscillators; ++i)
        {
            const float octaves = real (fmDepthOf (i)) * chaos;
            const auto a = nodes["osc" + juce::String (i)], b = nodes["osc" + juce::String (i + 1)];
            route (g, { { a.getRight(), a.getCentreY() }, { b.getX(), b.getCentreY() } }, lfo, octaves / 2.0f, speedOf (i));
        }

        // Kisko oskillaattoreilta alas: Tap (ääni), portit, rekisteri.
        constexpr float busY = 114.0f;
        for (int i = 0; i < numOscillators; ++i)
        {
            const auto o = nodes["osc" + juce::String (i)];
            const bool heard = oscLevel > 0.0f && uses (tapText, i);
            route (g, { { o.getCentreX(), o.getBottom() }, { o.getCentreX(), busY }, { nodes["tap"].getCentreX(), busY },
                        { nodes["tap"].getCentreX(), nodes["tap"].getY() } }, zoneSound, heard ? oscLevel : 0.0f, 1.0f);
        }
        const bool registerUsed = dacLevel > 0.0f || (feedback[0] > 0.0f && fbSource[0].contains ("DAC")) || (feedback[1] > 0.0f && fbSource[1].contains ("DAC"))
                                  || real (Param::dacPitchTarget) >= 0.5f || real (Param::regBitTrig) >= 0.5f
                                  || modSourceUsed (9) || modSourceUsed (24);
        std::array<bool, 2> gateUsed {};
        for (std::size_t g2 = 0; g2 < 2; ++g2)
        {
            const juce::String name = g2 == 0 ? "GATE A" : "GATE B";
            gateUsed[g2] = gateLevel[g2] > 0.0f || (feedback[0] > 0.0f && fbSource[0].contains (name))
                           || (feedback[1] > 0.0f && fbSource[1].contains (name)) || modSourceUsed (7 + static_cast<int> (g2))
                           || text (Param::regClockSrc) == name || text (Param::regDataSrc) == name;
            const auto gate = nodes["gate" + juce::String (static_cast<int> (g2))];
            for (int in = 0; in < 2; ++in)
            {
                static constexpr Param inputs[2][2] { { Param::gateAIn1, Param::gateAIn2 }, { Param::gateBIn1, Param::gateBIn2 } };
                const int osc = juce::jlimit (0, 5, juce::roundToInt (real (inputs[g2][in])));
                const auto o = nodes["osc" + juce::String (osc)];
                const float x = gate.getX() + gate.getWidth() * (in == 0 ? 0.3f : 0.7f);
                const float lane = 198.0f + 7.0f * static_cast<float> (2 * g2 + static_cast<std::size_t> (in));
                route (g, { { o.getCentreX() - 12.0f + 8.0f * static_cast<float> (in), o.getBottom() },
                            { o.getCentreX() - 12.0f + 8.0f * static_cast<float> (in), lane }, { x, lane }, { x, gate.getY() } },
                       zoneLogic, gateUsed[g2] ? 0.7f : 0.0f, speedOf (osc));
            }
        }
        for (const auto& [choice, x] : { std::pair<Param, float> { Param::regClock, 0.3f }, { Param::regData, 0.7f } })
        {
            const int osc = juce::jlimit (0, 5, juce::roundToInt (real (choice)));
            const auto o = nodes["osc" + juce::String (osc)], r = nodes["reg"];
            const float lane = choice == Param::regClock ? 198.0f : 205.0f, ox = o.getCentreX() + (choice == Param::regClock ? 8.0f : 16.0f);
            route (g, { { ox, o.getBottom() }, { ox, lane }, { r.getX() + r.getWidth() * x, lane }, { r.getX() + r.getWidth() * x, r.getY() } },
                   zoneLogic, registerUsed ? 0.7f : 0.0f, speedOf (osc));
        }
        route (g, { { nodes["reg"].getRight(), 254.0f }, { nodes["dac"].getX(), 254.0f } }, zoneLogic, registerUsed ? 0.8f : 0.0f, 1.0f);

        // --- Miksaus ------------------------------------------------------------------------
        const auto mix = nodes["mix"];
        route (g, { { nodes["tap"].getRight(), 163.0f }, { mix.getCentreX(), 163.0f }, { mix.getCentreX(), mix.getY() } }, zoneSound, oscLevel, 1.0f);
        route (g, { { nodes["dac"].getRight(), 254.0f }, { mix.getX(), 254.0f } }, zoneSound, dacLevel, 1.0f);
        for (std::size_t g2 = 0; g2 < 2; ++g2)
        {
            const auto gate = nodes["gate" + juce::String (static_cast<int> (g2))];
            route (g, { { gate.getCentreX(), gate.getBottom() }, { gate.getCentreX(), 304.0f }, { mix.getCentreX(), 304.0f },
                        { mix.getCentreX(), mix.getBottom() } }, zoneSound, gateLevel[g2], 1.0f);
        }

        // --- Ulostuloketju ---------------------------------------------------------------------
        const float out = 0.25f + 0.75f * meters.gate.load();
        float previousX = mix.getRight();
        for (const auto& c : chain)
        {
            const auto n = nodes[c.first];
            route (g, { { previousX, 254.0f }, { n.getX(), 254.0f } }, zoneSound, out, 1.0f);
            previousX = n.getRight();
        }
        route (g, { { previousX, 254.0f }, { 1228.0f, 254.0f } }, zoneSound, meters.gate.load(), 1.0f);

        // --- Takaisinkytkennät: lähteestä FB-laatikkoon ja takaisin oskillaattoreille ---------
        for (std::size_t k = 0; k < 2; ++k)
        {
            const auto box = nodes["fb" + juce::String (static_cast<int> (k))];
            const float railX = 12.0f + 8.0f * static_cast<float> (k), lowY = 406.0f + 8.0f * static_cast<float> (k);
            const float topY = 102.0f - 6.0f * static_cast<float> (k);
            const float level = feedback[k] / 1.5f;
            for (int i = 0; i < numOscillators; ++i)
                if (feedback[k] > 0.0f && fbDest[k].contains (juce::String (i + 1)))
                {
                    const auto o = nodes["osc" + juce::String (i)];
                    route (g, { { box.getCentreX(), box.getBottom() }, { box.getCentreX(), lowY }, { railX, lowY }, { railX, topY },
                                { o.getX() + 14.0f + 8.0f * static_cast<float> (k), topY }, { o.getX() + 14.0f + 8.0f * static_cast<float> (k), o.getBottom() } },
                           lfo, level, 1.0f);
                }
            if (feedback[k] <= 0.0f)
                route (g, { { box.getCentreX(), box.getBottom() }, { box.getCentreX(), lowY }, { railX, lowY }, { railX, topY } }, lfo, 0.0f, 1.0f);
            else
                for (const auto& [name, node] : { std::pair<const char*, const char*> { "GATE A", "gate0" }, { "GATE B", "gate1" }, { "DAC", "dac" } })
                    if (fbSource[k].contains (name))
                    {
                        const auto n = nodes[node];
                        const float x = n.getCentreX() + 10.0f + 8.0f * static_cast<float> (k);
                        route (g, { { x, n.getBottom() }, { x, 318.0f }, { box.getCentreX(), 318.0f }, { box.getCentreX(), box.getY() } }, lfo, level, 1.0f);
                    }
        }

        // --- Drift ja Global FM ------------------------------------------------------------------
        const auto last = nodes["osc5"], driftBox = nodes["drift"];
        route (g, { { driftBox.getX(), driftBox.getCentreY() }, { last.getRight(), last.getCentreY() } }, modulation, drift, 0.25f);
        route (g, { { driftBox.getCentreX() - 20.0f, driftBox.getBottom() }, { driftBox.getCentreX() - 20.0f, 190.0f },
                    { nodes["tuner"].getCentreX(), 190.0f }, { nodes["tuner"].getCentreX(), nodes["tuner"].getY() } },
               modulation, drift * real (Param::tunerDrift) / 100.0f, 0.25f);

        // --- Modulaattorien viivat korteista kohteisiin ---------------------------------------------
        const auto cards = readCards();
        for (std::size_t c = 0; c < cards.size(); ++c)
        {
            const auto key = nodeForTarget (cards[c].target);
            if (key.isEmpty() || ! cards[c].active || key == "card" + juce::String (static_cast<int> (c)))
                continue;
            const auto from = nodes["card" + juce::String (static_cast<int> (c))], to = nodes[key];
            const bool upwards = to.getBottom() < from.getY();
            const juce::Point<float> a { from.getCentreX(), from.getY() }, b { to.getCentreX(), upwards ? to.getBottom() : to.getY() };
            juce::Path curve;
            curve.startNewSubPath (a);
            const float bend = upwards ? juce::jmax (40.0f, (a.y - b.y) * 0.45f) : 26.0f;
            curve.cubicTo (a.translated (0.0f, -bend), b.translated (0.0f, upwards ? bend : -bend), b);
            const float strength = juce::jlimit (0.0f, 1.0f, std::abs (cards[c].value));
            g.setColour (modulation.withAlpha (0.30f + 0.55f * strength));
            g.strokePath (curve, juce::PathStrokeType (1.4f + 1.4f * strength));
            const auto dot = curve.getPointAlongPath (curve.getLength() * static_cast<float> (std::fmod (time * 0.45 + 0.13 * static_cast<double> (c), 1.0)));
            g.setColour (modulation);
            g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (dot));
            g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (b));
        }

        // --- Laatikot viivojen päälle -----------------------------------------------------------------
        for (int i = 0; i < numOscillators; ++i)
        {
            const float hz = meters.oscFrequency[static_cast<std::size_t> (i)].load();
            const bool high = ((meters.oscHighBits.load() >> i) & 1) != 0;
            const bool heard = oscLevel > 0.0f && uses (tapText, i);
            box (g, "osc" + juce::String (i), "OSC " + juce::String (i + 1), frequencyText (hz), heard ? 1.0f : 0.55f, zoneSound,
                 hz < 12.0f ? (high ? 1.0f : 0.15f) : 0.8f);
        }
        box (g, "tap", "TAP", "listening to " + tapText, oscLevel, zoneSound);
        static constexpr Param types[2] { Param::gateAType, Param::gateBType };
        static constexpr Param ins[2][2] { { Param::gateAIn1, Param::gateAIn2 }, { Param::gateBIn1, Param::gateBIn2 } };
        for (std::size_t g2 = 0; g2 < 2; ++g2)
            box (g, "gate" + juce::String (static_cast<int> (g2)), g2 == 0 ? "GATE A" : "GATE B",
                 text (ins[g2][0]).getTrailingIntValue() > 0 ? text (ins[g2][0]).getLastCharacters (1) + "  " + text (types[g2]) + "  " + text (ins[g2][1]).getLastCharacters (1)
                                                            : text (types[g2]), gateUsed[g2] ? 1.0f : 0.0f, zoneLogic);
        box (g, "reg", "REGISTER", {}, registerUsed ? 1.0f : 0.0f, zoneLogic);
        {
            const auto r = nodes["reg"];
            const int bits = meters.registerBits.load();
            for (int b = 0; b < 8; ++b)
            {
                g.setColour (led.withAlpha (((bits >> (7 - b)) & 1) != 0 ? (registerUsed ? 1.0f : 0.5f) : 0.15f));
                g.fillEllipse (r.getX() + 19.0f + 14.5f * static_cast<float> (b), r.getY() + 34.0f, 10.0f, 10.0f);
            }
        }
        box (g, "dac", "DAC", juce::String (juce::roundToInt (dacLevel * 100.0f)) + " %", registerUsed ? 1.0f : 0.0f, zoneLogic);
        for (std::size_t k = 0; k < 2; ++k)
            box (g, "fb" + juce::String (static_cast<int> (k)), k == 0 ? "FEEDBACK A" : "FEEDBACK B",
                 feedback[k] > 0.0f ? fbSource[k] + "  >  " + fbDest[k] + "   " + juce::String (feedback[k], 2) + " oct" : juce::String ("off"),
                 feedback[k] > 0.0f ? 1.0f : 0.0f, lfo);
        {
            g.setColour (panel);
            g.fillEllipse (mix);
            g.setColour (zoneSound);
            g.drawEllipse (mix.reduced (1.0f), 2.0f);
            g.setColour (title);
            g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawText (text (Param::mixMode), mix, juce::Justification::centred);
        }
        const float cut = meters.tunerGainDb.load();
        box (g, "tuner", "TUNER", real (Param::tunerType) >= 0.5f ? juce::String ("PLL") : cut < -3.0f ? juce::String (juce::roundToInt (cut)) + " dB"
                                                                                                : frequencyText (real (Param::tunerFreq)), 1.0f, zoneSound);
        box (g, "volume", "VOLUME", text (Param::volume), 1.0f, zoneSound);
        box (g, "midi", real (Param::receiverMode) >= 0.5f ? "KEYS" : "MIDI",
             real (Param::receiverMode) >= 0.5f ? juce::String ("4 voices") : text (Param::gateMode), 0.3f + 0.7f * meters.gate.load(), zoneSound);
        box (g, "rx1", "RX 1", text (Param::rx1Type), real (Param::rx1Type) >= 0.5f ? 1.0f : 0.0f, zoneSound);
        box (g, "rx2", "RX 2", text (Param::rx2Type), real (Param::rx2Type) >= 0.5f ? 1.0f : 0.0f, zoneSound);
        box (g, "safety", "OUT", "-1 dB", 1.0f, zoneOutput);
        box (g, "drift", "DRIFT  " + text (Param::driftType), drift > 0.0f ? text (Param::driftAmount) + ",  " + text (Param::driftRate) : juce::String ("off"),
             drift > 0.0f ? 1.0f : 0.0f, modulation);
        {
            // Driftin kiertoradan piste laatikon reunassa.
            const auto r = driftBox.withTrimmedLeft (driftBox.getWidth() - 34.0f).reduced (6.0f, 14.0f);
            g.setColour (modulation.withAlpha (drift > 0.0f ? 1.0f : 0.25f));
            g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ r.getCentreX() + meters.driftX.load() * r.getWidth() * 0.5f,
                                                                            r.getCentreY() - meters.driftY.load() * r.getHeight() * 0.5f }));
        }
        box (g, "global", "GLOBAL FM", text (Param::chaos) + "   " + text (Param::fmMode), chaos > 0.0f ? 1.0f : 0.0f, lfo);

        // --- Modulaattorikortit ---------------------------------------------------------------------------
        heading (g, "MODULATORS", 24, 426);
        for (std::size_t c = 0; c < cards.size(); ++c)
            drawCard (g, nodes["card" + juce::String (static_cast<int> (c))], cards[c]);

        g.setFont (juce::FontOptions (11.0f));
        struct Legend { const char* name; juce::Colour colour; };
        float x = 24.0f;
        for (const auto& l : { Legend { "sound", zoneSound }, { "FM, feedback, logic", lfo }, { "modulation", modulation } })
        {
            g.setColour (l.colour);
            g.fillRoundedRectangle (x, 590.0f, 22.0f, 3.0f, 1.5f);
            g.setColour (UiTheme::text);
            g.drawText (l.name, juce::Rectangle<float> (x + 28.0f, 583.0f, 110.0f, 16.0f), juce::Justification::centredLeft);
            x += 140.0f;
        }
        g.setColour (muted);
        g.drawText ("Bright routes with moving dots are in use right now. Faint routes are available but off.",
                    juce::Rectangle<float> (600.0f, 583.0f, 616.0f, 16.0f), juce::Justification::centredRight);
    }

private:
    static constexpr int numCards = 9;
    struct Card
    {
        juce::String name, mode, targetName;
        int target = 0;
        float value = 0.0f;      // -1..1, Amount mukana
        bool active = false;
    };

    void timerCallback() override { repaint(); }

    float real (Param p) const
    {
        const auto& s = paramTable[static_cast<std::size_t> (p)];
        return toRealValue (s, processor.apvts.getRawParameterValue (s.id)->load());
    }
    juce::String text (Param p) const
    {
        auto* parameter = processor.apvts.getParameter (paramTable[static_cast<std::size_t> (p)].id);
        return (parameter->getCurrentValueAsText() + " " + parameter->getLabel()).trim();
    }
    // Skannausnupin kohta täysinä niminä ilman prosenttia: "O2>O3 70%" -> "OSC 2 + OSC 3".
    juce::String scanText (Param p) const
    {
        juce::StringArray parts;
        const auto shown = text (p);
        parts.addTokens (shown.contains (">") ? shown.upToLastOccurrenceOf (" ", false, false) : shown, ">", "");
        for (auto& part : parts)
        {
            part = part.trim();
            if (part.length() == 2 && part[0] == 'O')  part = "OSC " + part.substring (1);
            if (part == "GA")                          part = "GATE A";
            if (part == "GB")                          part = "GATE B";
        }
        return parts.joinIntoString (" + ");
    }
    static Param fmDepthOf (int i) { return static_cast<Param> (static_cast<int> (Param::fmDepth12) + i); }
    float speedOf (int osc) const
    {
        // Pisteiden vauhti seuraa taajuutta loivasti: LO-oskillaattori matelee, nopea viuhuu.
        const float hz = juce::jmax (0.05f, processor.uiMeters.oscFrequency[static_cast<std::size_t> (osc)].load());
        return juce::jlimit (0.25f, 2.0f, 0.5f + 0.25f * std::log10 (hz));
    }
    static juce::String frequencyText (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " kHz" : hz >= 100.0f ? juce::String (juce::roundToInt (hz)) + " Hz"
             : juce::String (hz, hz >= 10.0f ? 1 : 2) + " Hz";
    }
    bool modSourceUsed (int source) const
    {
        for (const auto& slot : modSlotParams)
            if (juce::roundToInt (real (slot.from)) == source && real (slot.to) >= 0.5f && std::abs (real (slot.amount)) > 0.01f)
                return true;
        return false;
    }

    std::array<Card, numCards> readCards() const
    {
        std::array<Card, numCards> cards;
        auto& meters = processor.uiMeters;
        std::size_t c = 0;
        auto setTarget = [this] (Card& card, Param to, float amount)
        {
            card.target = juce::jlimit (0, targetNames.size() - 1, juce::roundToInt (real (to)));
            card.targetName = card.target > 0 ? targetNames[card.target] : juce::String();
            card.active = card.target > 0 && std::abs (amount) > 0.01f;
        };
        for (std::size_t k = 0; k < modSlotParams.size(); ++k)
        {
            auto& card = cards[c++];
            const int source = juce::roundToInt (real (modSlotParams[k].from));
            const float amount = real (modSlotParams[k].amount) / 100.0f;
            card.name = "MOD " + juce::String (static_cast<int> (k) + 1);
            card.mode = source > 0 ? sourceNames[source] : juce::String();
            setTarget (card, modSlotParams[k].to, amount);
            card.active = card.active && source > 0;
            card.value = meters.modValue[k].load() * amount;
        }
        for (std::size_t e = 0; e < envelopeParams.size(); ++e)
        {
            auto& card = cards[c++];
            const float amount = real (envelopeParams[e].amount) / 100.0f;
            card.name = "ENV " + juce::String (static_cast<int> (e) + 1);
            card.mode = text (envelopeParams[e].mode);
            setTarget (card, envelopeParams[e].target, amount);
            card.value = meters.envValue[e].load() * amount;
        }
        for (std::size_t l = 0; l < lfoParams.size(); ++l)
        {
            auto& card = cards[c++];
            const float amount = real (lfoParams[l].amount) / 100.0f;
            card.name = "LFO " + juce::String (static_cast<int> (l) + 1);
            card.mode = text (lfoParams[l].mode);
            setTarget (card, lfoParams[l].target, amount);
            card.value = meters.lfoX[l].load() * amount;
        }
        auto& trigger = cards[c];
        trigger.name = "TRIGGER";
        trigger.mode = text (Param::trigMode);
        trigger.targetName = text (Param::trigDest);
        trigger.active = real (Param::trigDest) >= 0.5f;
        if (! trigger.active)
            trigger.targetName = {};
        return cards;
    }

    // Kohteen numero (modTargetChoices) -> laatikko, johon viiva piirretään.
    static juce::String nodeForTarget (int t)
    {
        if (t >= 1 && t <= 6)                       return "osc" + juce::String (t - 1);
        if (t >= 7 && t <= 11)                      return "osc" + juce::String (t - 6);
        if (t == 12 || t == 46)                     return "global";
        if (t == 13 || t == 45 || (t >= 31 && t <= 34)) return "osc2";
        if ((t >= 14 && t <= 16) || t == 53)        return "fb0";
        if ((t >= 17 && t <= 19) || t == 54)        return "fb1";
        if (t == 20 || t == 21)                     return "tap";
        if (t == 22)                                return "mix";
        if (t == 23)                                return "dac";
        if (t == 24 || t == 25)                     return "reg";
        if ((t >= 26 && t <= 29) || t == 62)        return "tuner";
        if (t == 30 || t == 55 || t == 56)          return "drift";
        if (t >= 35 && t <= 38)                     return "card" + juce::String (t - 33);
        if (t >= 39 && t <= 44)                     return "card" + juce::String (t <= 41 ? 6 : 7);
        if (t == 49 || t == 51)                     return "gate0";
        if (t == 50 || t == 52)                     return "gate1";
        if (t >= 57 && t <= 59)                     return "card8";
        if (t == 60)                                return "rx1";
        if (t == 61)                                return "rx2";
        return {};
    }

    void heading (juce::Graphics& g, const juce::String& name, int x, int y) const
    {
        g.setColour (UiTheme::title);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold).withKerningFactor (0.14f));
        g.drawText (name, x, y, 320, 16, juce::Justification::centredLeft);
    }

    // Reitti: himmeä viiva aina, kirkas viiva ja kulkevat pisteet, kun level > 0.
    void route (juce::Graphics& g, const std::vector<juce::Point<float>>& points, juce::Colour colour, float level, float speed) const
    {
        juce::Path path;
        path.startNewSubPath (points.front());
        for (std::size_t i = 1; i < points.size(); ++i)
            path.lineTo (points[i]);
        const bool on = level > 0.001f;
        level = juce::jlimit (0.0f, 1.0f, level);
        g.setColour (on ? colour.withAlpha (0.40f + 0.45f * level) : UiTheme::innerBorder.withAlpha (0.55f));
        g.strokePath (path, juce::PathStrokeType (on ? 1.3f + 1.7f * level : 1.0f, juce::PathStrokeType::curved));

        // Nuolenkärki.
        const auto end = points.back(), before = points[points.size() - 2];
        const auto direction = (end - before) / juce::jmax (1.0f, end.getDistanceFrom (before));
        const juce::Point<float> side { -direction.y, direction.x };
        juce::Path head;
        head.addTriangle (end, end - direction * 7.0f + side * 3.8f, end - direction * 7.0f - side * 3.8f);
        g.fillPath (head);
        if (! on)
            return;
        const float length = path.getLength(), spacing = 46.0f;
        const float offset = static_cast<float> (std::fmod (time * 40.0 * static_cast<double> (speed), static_cast<double> (spacing)));
        g.setColour (colour);
        for (float d = offset; d < length - 6.0f; d += spacing)
            g.fillEllipse (juce::Rectangle<float> (4.6f, 4.6f).withCentre (path.getPointAlongPath (d)));
    }

    void box (juce::Graphics& g, const juce::String& key, const juce::String& name, const juce::String& detail,
              float activity, juce::Colour colour, float lamp = -1.0f)
    {
        const auto r = nodes[key];
        const float alpha = 0.38f + 0.62f * juce::jlimit (0.0f, 1.0f, activity);
        g.setColour (UiTheme::panel);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (colour.withAlpha (0.10f * alpha));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (activity > 0.0f ? colour.withAlpha (alpha) : UiTheme::headerLine);
        g.drawRoundedRectangle (r.reduced (0.75f), 5.0f, activity > 0.0f ? 1.6f : 1.0f);

        auto area = r.reduced (4.0f, 6.0f);
        g.setColour (UiTheme::title.withMultipliedAlpha (alpha));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawFittedText (name, area.removeFromTop (detail.isEmpty() && key != "reg" ? area.getHeight() : 20.0f).toNearestInt(),
                          juce::Justification::centred, 1, 0.75f);
        g.setColour (UiTheme::value.withMultipliedAlpha (alpha));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
        g.drawFittedText (detail, area.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        if (lamp >= 0.0f)
        {
            g.setColour (UiTheme::led.withAlpha (0.15f + 0.85f * lamp));
            g.fillEllipse (r.getRight() - 12.0f, r.getY() + 5.0f, 7.0f, 7.0f);
        }
    }

    void drawCard (juce::Graphics& g, juce::Rectangle<float> r, const Card& card) const
    {
        const float alpha = card.active ? 1.0f : 0.45f;
        g.setColour (UiTheme::panel);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (card.active ? UiTheme::modulation : UiTheme::headerLine.withAlpha (0.7f));
        g.drawRoundedRectangle (r.reduced (0.75f), 5.0f, card.active ? 1.6f : 1.0f);

        auto area = r.reduced (9.0f, 8.0f);
        g.setColour (UiTheme::title.withMultipliedAlpha (alpha));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (card.name, area.removeFromTop (17.0f), juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (11.0f));
        g.setColour (UiTheme::muted.withMultipliedAlpha (alpha));
        g.drawFittedText (card.mode, area.removeFromTop (16.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);

        // Elävä arvo keskeltä molempiin suuntiin; TRIGGERillä solut.
        auto meter = area.removeFromTop (24.0f).withSizeKeepingCentre (area.getWidth(), 8.0f);
        if (card.name == "TRIGGER")
        {
            const int cells = processor.uiMeters.flexCells.load();
            const float w = meter.getWidth() / 16.0f;
            for (int i = 0; i < 16; ++i)
            {
                g.setColour (UiTheme::led.withAlpha (((cells >> i) & 1) != 0 ? alpha : 0.15f));
                g.fillRect (meter.getX() + w * static_cast<float> (i), meter.getY(), w - 1.5f, meter.getHeight());
            }
        }
        else
        {
            g.setColour (UiTheme::innerBorder.withAlpha (0.6f));
            g.fillRoundedRectangle (meter, 2.0f);
            const float value = card.active ? juce::jlimit (-1.0f, 1.0f, card.value) : 0.0f;
            const float half = meter.getWidth() * 0.5f;
            g.setColour (UiTheme::modulation);
            g.fillRect (meter.getCentreX() + juce::jmin (0.0f, value) * half, meter.getY(), std::abs (value) * half, meter.getHeight());
            g.setColour (UiTheme::headerLine);
            g.fillRect (meter.getCentreX() - 0.5f, meter.getY() - 2.0f, 1.0f, meter.getHeight() + 4.0f);
        }
        g.setColour (UiTheme::muted.withMultipliedAlpha (alpha));
        g.drawText (card.name == "TRIGGER" ? "fires" : "moves", area.removeFromTop (14.0f), juce::Justification::centredLeft);
        g.setColour (UiTheme::value.withMultipliedAlpha (alpha));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawFittedText (card.targetName.isEmpty() ? juce::String ("nothing") : card.targetName, area.toNearestInt(), juce::Justification::topLeft, 1, 0.75f);
    }

    AvaruusradioProcessor& processor;
    juce::StringArray sourceNames, targetNames;
    std::map<juce::String, juce::Rectangle<float>> nodes;
    double time = 0.0;
};
