#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ScopeBuffer.h"
#include "UiTheme.h"

// -----------------------------------------------------------------------------
// Skooppi: leijuva ikkuna pääsivun päällä.
// v1 (M-34): yksi käyrä, Source / Time / TRIG / AUTO.
// v2 (täysi skooppi, askel 1): neljä käyrää yhtä aikaa omilla väreillään
// (meripihka, vihreä, sininen, valkoinen); jokaisella oma lähde tai OFF.
// Käyrät ovat aikalinjassa keskenään (sama kirjoituslaskuri). TRIG lukittuu
// ensimmäiseen päällä olevaan käyrään; AUTO skaalaa jokaisen käyrän erikseen.
// Ikkunaa voi siirtää vetämällä otsikkoriviä.
// -----------------------------------------------------------------------------
class ScopeView final : public juce::Component,
                        private juce::Timer
{
public:
    static constexpr int numTraces = ScopeBuffer::numChannels;
    using Sources = std::array<int, numTraces>;

    // sampleRateFn: näytetaajuus (prosessorilta), luetaan joka ruudulla.
    ScopeView (ScopeBuffer& bufferToShow, std::function<double()> sampleRateFn)
        : buffer (bufferToShow), getSampleRate (std::move (sampleRateFn))
    {
        for (int t = 0; t < numTraces; ++t)
        {
            auto& box = sourceBoxes[static_cast<std::size_t> (t)];
            // Id = lähde + 2 (OFF = -1 -> 1). Valikon järjestys ryhmittäin.
            box.addItem ("OFF", ScopeBuffer::off + 2);
            box.addSeparator();
            for (const auto& [name, source] : sourceMenu)
            {
                if (name == nullptr) { box.addSeparator(); continue; }
                box.addItem (name, source + 2);
            }
            box.setColour (juce::ComboBox::textColourId, traceColour (t).darker (0.35f));
            box.setTooltip ("Source of trace " + juce::String (t + 1) + ". OUT L / OUT R = final output (after Tuner, "
                            "Volume, gate and limiter); the others are the raw internal signals of the left engine. "
                            "Drift, ENV, MOD and AUTOMATA move at control rate (small steps)."
                            + juce::String (t == 0 ? " TRIG locks to the first trace that is on." : ""));
            box.onChange = [this, t]
            {
                buffer.source[static_cast<std::size_t> (t)].store (getSource (t));
                notifyChanged();
            };
            addAndMakeVisible (box);
        }

        for (int i = 0; i < static_cast<int> (timeChoicesMs.size()); ++i)
            timeBox.addItem (juce::String (timeChoicesMs[static_cast<std::size_t> (i)]) + " ms", i + 1);
        timeBox.setTooltip ("Time window shown across the scope");
        timeBox.onChange = [this] { notifyChanged(); };
        addAndMakeVisible (timeBox);

        trigButton.setClickingTogglesState (true);
        trigButton.setTooltip ("Trigger: lock the picture to a rising zero crossing of the first trace that is on, "
                               "so repeating waves stand still");
        trigButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (trigButton);

        autoButton.setClickingTogglesState (true);
        autoButton.setTooltip ("Auto scale: each trace is zoomed vertically to its own visible peak. "
                               "Off = fixed scale (+/-1 = full scale)");
        autoButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (autoButton);

        closeButton.setTooltip ("Close the scope");
        closeButton.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (closeButton);

        // Ikkuna pysyy kokonaan vanhemman (pääsivun) sisällä vedettäessä.
        constrainer.setMinimumOnscreenAmounts (0xffffff, 0xffffff, 0xffffff, 0xffffff);

        setSettings ({ ScopeBuffer::out, ScopeBuffer::off, ScopeBuffer::off, ScopeBuffer::off }, 20, true, true);
    }

    ~ScopeView() override { buffer.enabled.store (false); }

    // Asetukset (editori tallentaa ne käyttäjän asetuksiin).
    void setSettings (const Sources& sources, int timeMs, bool trigger, bool autoScale)
    {
        for (int t = 0; t < numTraces; ++t)
        {
            int source = sources[static_cast<std::size_t> (t)];
            if (source < ScopeBuffer::off || source >= ScopeBuffer::numSources)
                source = ScopeBuffer::off;
            sourceBoxes[static_cast<std::size_t> (t)].setSelectedId (source + 2, juce::dontSendNotification);
            buffer.source[static_cast<std::size_t> (t)].store (source);
        }

        int timeIndex = 0;
        for (int i = 0; i < static_cast<int> (timeChoicesMs.size()); ++i)
            if (timeChoicesMs[static_cast<std::size_t> (i)] == timeMs)
                timeIndex = i;
        timeBox.setSelectedId (timeIndex + 1, juce::dontSendNotification);

        trigButton.setToggleState (trigger, juce::dontSendNotification);
        autoButton.setToggleState (autoScale, juce::dontSendNotification);
    }

    int getSource (int trace) const
    {
        const int id = sourceBoxes[static_cast<std::size_t> (trace)].getSelectedId();
        return id > 0 ? id - 2 : ScopeBuffer::off;
    }
    int getTimeMs() const    { return timeChoicesMs[static_cast<std::size_t> (juce::jmax (0, timeBox.getSelectedId() - 1))]; }
    bool getTrigger() const  { return trigButton.getToggleState(); }
    bool getAutoScale() const { return autoButton.getToggleState(); }

    std::function<void()> onClose;
    std::function<void()> onSettingsChanged;

    static constexpr int defaultWidth = 460, defaultHeight = 250;

    void visibilityChanged() override
    {
        buffer.enabled.store (isVisible());
        if (isVisible())
            startTimerHz (30);
        else
            stopTimer();
    }

    void resized() override
    {
        auto row = getLocalBounds().reduced (6, 0).withTrimmedTop (4).withHeight (titleHeight - 6);
        closeButton.setBounds (row.removeFromRight (20));
        row.removeFromRight (6);
        autoButton.setBounds (row.removeFromRight (44));
        row.removeFromRight (4);
        trigButton.setBounds (row.removeFromRight (44));
        row.removeFromRight (6);
        timeBox.setBounds (row.removeFromRight (74));

        // Toinen rivi: neljä lähdevalikkoa, värimerkki vasemmalla (piirretään paint-funktiossa).
        auto sources = getLocalBounds().reduced (8, 0).withY (titleHeight).withHeight (sourceRowHeight - 4);
        const int cell = sources.getWidth() / numTraces;
        for (int t = 0; t < numTraces; ++t)
        {
            auto area = sources.removeFromLeft (cell).withTrimmedRight (6);
            area.removeFromLeft (swatchWidth + 4);
            sourceBoxes[static_cast<std::size_t> (t)].setBounds (area);
        }
    }

    void paint (juce::Graphics& g) override
    {
        using namespace UiTheme;
        const auto bounds = getLocalBounds().toFloat();

        g.setColour (panel);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (panelBorder);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

        g.setColour (title);
        g.setFont (juce::FontOptions (11.0f).withKerningFactor (0.15f));
        g.drawText ("SCOPE", getLocalBounds().reduced (10, 0).withHeight (titleHeight), juce::Justification::centredLeft);

        // Lähdevalikoiden värimerkit (himmeä, kun käyrä on OFF).
        for (int t = 0; t < numTraces; ++t)
        {
            const auto box = sourceBoxes[static_cast<std::size_t> (t)].getBounds();
            const auto swatch = juce::Rectangle<int> (box.getX() - swatchWidth - 4, box.getY(), swatchWidth, box.getHeight())
                                    .toFloat().reduced (0.0f, 3.0f);
            g.setColour (traceColour (t).withAlpha (getSource (t) == ScopeBuffer::off ? 0.25f : 1.0f));
            g.fillRoundedRectangle (swatch, 2.0f);
        }

        // Näyttöalue: tumma pohja, ruudukko.
        const auto screen = getScreenArea().toFloat();
        g.setColour (knob);
        g.fillRoundedRectangle (screen, 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        for (int i = 1; i < 10; ++i)
            g.drawVerticalLine (juce::roundToInt (screen.getX() + screen.getWidth() * i / 10.0f), screen.getY(), screen.getBottom());
        for (int i = 1; i < 4; ++i)
            g.drawHorizontalLine (juce::roundToInt (screen.getY() + screen.getHeight() * i / 4.0f), screen.getX(), screen.getRight());
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.drawHorizontalLine (juce::roundToInt (screen.getCentreY()), screen.getX(), screen.getRight());

        const int width = juce::roundToInt (screen.getWidth());
        if (width <= 0)
            return;

        // Käyrät: jokaiselle pikselisarakkeelle näytteiden min ja max. Käyrä 1 piirretään
        // viimeisenä, jotta se on päällimmäisenä.
        const float midY = screen.getCentreY();
        const float halfH = screen.getHeight() * 0.5f - 2.0f;
        juce::String info;
        for (int t = numTraces - 1; t >= 0; --t)
        {
            const auto& trace = traces[static_cast<std::size_t> (t)];
            if (! trace.active || trace.columnsMin.size() != static_cast<std::size_t> (width))
                continue;

            float peak = 0.0f;
            for (int x = 0; x < width; ++x)
                peak = juce::jmax (peak, std::abs (trace.columnsMin[static_cast<std::size_t> (x)]),
                                   std::abs (trace.columnsMax[static_cast<std::size_t> (x)]));
            const float scale = autoButton.getToggleState() ? 1.0f / juce::jmax (peak * 1.1f, 0.001f) : 1.0f;

            g.setColour (traceColour (t).withAlpha (t == 0 ? 1.0f : 0.85f));
            for (int x = 0; x < width; ++x)
            {
                const float top = midY - juce::jlimit (-1.0f, 1.0f, trace.columnsMax[static_cast<std::size_t> (x)] * scale) * halfH;
                const float bottom = midY - juce::jlimit (-1.0f, 1.0f, trace.columnsMin[static_cast<std::size_t> (x)] * scale) * halfH;
                g.fillRect (screen.getX() + static_cast<float> (x), top, 1.0f, juce::jmax (1.0f, bottom - top));
            }
        }

        // Tieto: skaala ja trigger-tila.
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        info = autoButton.getToggleState() ? "auto" : "+/-1";
        if (trigButton.getToggleState() && ! triggered)
            info << "  no trigger";
        g.drawText (info, screen.reduced (6, 3), juce::Justification::topRight);
    }

    // Vetäminen otsikkorivistä siirtää ikkunaa (pysyy vanhemman sisällä).
    // Vetotila päätetään painalluksen hetkellä: JUCE laskee mouseDownPositionin
    // ikkunan nykyisestä paikasta, joten ylöspäin vedettäessä se "valui" pois
    // otsikkoriviltä ja veto pysähtyi (kehittäjän havainto 21.11.2026).
    void mouseDown (const juce::MouseEvent& e) override
    {
        draggingWindow = e.y < titleHeight;
        if (draggingWindow)
            dragger.startDraggingComponent (this, e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (draggingWindow)
            dragger.dragComponent (this, e, &constrainer);
    }
    void mouseUp (const juce::MouseEvent&) override { draggingWindow = false; }

private:
    static constexpr int titleHeight = 28;
    static constexpr int sourceRowHeight = 24;
    static constexpr int swatchWidth = 6;
    static constexpr std::array<int, 9> timeChoicesMs { 1, 2, 5, 10, 20, 50, 100, 200, 500 };

    // Lähdevalikko: nimi + lähde; nullptr = erotinviiva.
    static constexpr std::array<std::pair<const char*, int>, 22> sourceMenu {{
        { "OUT L", ScopeBuffer::out }, { "OUT R", ScopeBuffer::outRight }, { nullptr, 0 },
        { "OSC 1", ScopeBuffer::osc1 }, { "OSC 2", ScopeBuffer::osc2 }, { "OSC 3", ScopeBuffer::osc3 },
        { "OSC 4", ScopeBuffer::osc4 }, { "OSC 5", ScopeBuffer::osc5 }, { "OSC 6", ScopeBuffer::osc6 }, { nullptr, 0 },
        { "GATE A", ScopeBuffer::gateA }, { "GATE B", ScopeBuffer::gateB }, { "DAC", ScopeBuffer::dac }, { nullptr, 0 },
        { "DRIFT X", ScopeBuffer::driftX }, { "DRIFT Y", ScopeBuffer::driftY },
        { "ENV 1", ScopeBuffer::env1 }, { "ENV 2", ScopeBuffer::env2 },
        { "MOD 1", ScopeBuffer::mod1 }, { "MOD 2", ScopeBuffer::mod2 }, { "AUTOMATA", ScopeBuffer::automata },
        { nullptr, 0 },
    }};

    // Käyrien värit: meripihka, vihreä, sininen, valkoinen (suunnitelma).
    static juce::Colour traceColour (int trace)
    {
        static const juce::Colour colours[] { juce::Colour (0xffe8913a), juce::Colour (0xff6fd39a),
                                              juce::Colour (0xff6aaee8), juce::Colour (0xffe8e4da) };
        return colours[juce::jlimit (0, numTraces - 1, trace)];
    }

    juce::Rectangle<int> getScreenArea() const
    {
        return getLocalBounds().reduced (8).withTrimmedTop (titleHeight + sourceRowHeight - 4);
    }

    void notifyChanged()
    {
        if (onSettingsChanged)
            onSettingsChanged();
        repaint();
    }

    void timerCallback() override
    {
        const int width = getScreenArea().getWidth();
        if (width <= 0)
            return;

        const double rate = juce::jmax (1000.0, getSampleRate());
        const int window = juce::jlimit (8, ScopeBuffer::size / 3,
                                         juce::roundToInt (getTimeMs() * 0.001 * rate));
        const std::uint32_t written = buffer.writeCount.load (std::memory_order_acquire);
        if (written < static_cast<std::uint32_t> (window) + 2)
            return;

        // Ikkunan alku: oletuksena viimeisimmät näytteet. TRIG: etsitään ensimmäisestä
        // päällä olevasta käyrästä taaksepäin viimeisin nouseva nollakohta, jonka
        // jälkeen mahtuu koko ikkuna. Sama alku kaikille käyrille (aikalinja säilyy).
        std::uint32_t start = written - static_cast<std::uint32_t> (window);
        triggered = false;
        int trigTrace = -1;
        for (int t = 0; t < numTraces && trigTrace < 0; ++t)
            if (getSource (t) != ScopeBuffer::off)
                trigTrace = t;

        if (trigButton.getToggleState() && trigTrace >= 0)
        {
            const auto searchLength = static_cast<std::uint32_t> (juce::jmin (window * 2, ScopeBuffer::size / 3));
            const std::uint32_t oldest = written > searchLength + static_cast<std::uint32_t> (window) + 1
                                             ? written - searchLength - static_cast<std::uint32_t> (window) : 1u;
            for (std::uint32_t i = start; i > oldest; --i)
            {
                if (buffer.read (trigTrace, i - 1) <= 0.0f && buffer.read (trigTrace, i) > 0.0f)
                {
                    start = i;
                    triggered = true;
                    break;
                }
            }
        }

        for (int t = 0; t < numTraces; ++t)
        {
            auto& trace = traces[static_cast<std::size_t> (t)];
            trace.active = getSource (t) != ScopeBuffer::off;
            if (! trace.active)
                continue;

            trace.columnsMin.assign (static_cast<std::size_t> (width), 0.0f);
            trace.columnsMax.assign (static_cast<std::size_t> (width), 0.0f);
            for (int x = 0; x < width; ++x)
            {
                const auto from = start + static_cast<std::uint32_t> (static_cast<std::int64_t> (x) * window / width);
                const auto to = juce::jmax (from + 1, start + static_cast<std::uint32_t> (static_cast<std::int64_t> (x + 1) * window / width));
                float lo = buffer.read (t, from), hi = lo;
                for (auto i = from + 1; i < to; ++i)
                {
                    const float v = buffer.read (t, i);
                    lo = juce::jmin (lo, v);
                    hi = juce::jmax (hi, v);
                }
                trace.columnsMin[static_cast<std::size_t> (x)] = lo;
                trace.columnsMax[static_cast<std::size_t> (x)] = hi;
            }
        }
        repaint();
    }

    ScopeBuffer& buffer;
    std::function<double()> getSampleRate;

    std::array<juce::ComboBox, numTraces> sourceBoxes;
    juce::ComboBox timeBox;
    juce::TextButton trigButton { "TRIG" }, autoButton { "AUTO" }, closeButton { "X" };

    struct Trace
    {
        bool active = false;
        std::vector<float> columnsMin, columnsMax;   // UI-säie: varaus sallittu
    };
    std::array<Trace, numTraces> traces;
    bool triggered = false;
    bool draggingWindow = false;

    juce::ComponentDragger dragger;
    juce::ComponentBoundsConstrainer constrainer;
};
