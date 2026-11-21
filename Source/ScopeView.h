#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ScopeBuffer.h"
#include "UiTheme.h"

// -----------------------------------------------------------------------------
// Yksinkertainen skooppi (v1, M-34): leijuva ikkuna pääsivun päällä.
// Säädöt: Source (mitä katsotaan), Time (ikkunan pituus), TRIG (kuva lukittuu
// nousevaan nollakohtaan) ja AUTO (pystyskaala näkyvän huipun mukaan).
// Ikkunaa voi siirtää vetämällä otsikkoriviä. Täysi skooppi (monikanava,
// X/Y, jälkihehku) on v2:ssa.
// -----------------------------------------------------------------------------
class ScopeView final : public juce::Component,
                        private juce::Timer
{
public:
    // sampleRateFn: näytetaajuus (prosessorilta), luetaan joka ruudulla.
    ScopeView (ScopeBuffer& bufferToShow, std::function<double()> sampleRateFn)
        : buffer (bufferToShow), getSampleRate (std::move (sampleRateFn))
    {
        sourceBox.addItemList ({ "OUT", "OSC 1", "OSC 2", "OSC 3", "OSC 4", "OSC 5", "OSC 6",
                                 "GATE A", "GATE B", "DAC" }, 1);
        sourceBox.setTooltip ("What the scope shows. OUT = final output (after Tuner, Volume, gate and limiter); "
                              "the others are the raw internal signals.");
        sourceBox.onChange = [this] { buffer.source.store (sourceBox.getSelectedId() - 1); notifyChanged(); };
        addAndMakeVisible (sourceBox);

        for (int i = 0; i < static_cast<int> (timeChoicesMs.size()); ++i)
            timeBox.addItem (juce::String (timeChoicesMs[static_cast<std::size_t> (i)]) + " ms", i + 1);
        timeBox.setTooltip ("Time window shown across the scope");
        timeBox.onChange = [this] { notifyChanged(); };
        addAndMakeVisible (timeBox);

        trigButton.setClickingTogglesState (true);
        trigButton.setTooltip ("Trigger: lock the picture to a rising zero crossing, so repeating waves stand still");
        trigButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (trigButton);

        autoButton.setClickingTogglesState (true);
        autoButton.setTooltip ("Auto scale: zoom vertically to the visible peak. Off = fixed scale (+/-1 = full scale)");
        autoButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (autoButton);

        closeButton.setTooltip ("Close the scope");
        closeButton.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (closeButton);

        // Ikkuna pysyy kokonaan vanhemman (pääsivun) sisällä vedettäessä.
        constrainer.setMinimumOnscreenAmounts (0xffffff, 0xffffff, 0xffffff, 0xffffff);

        setSettings (ScopeBuffer::out, 20, true, true);
    }

    ~ScopeView() override { buffer.enabled.store (false); }

    // Asetukset (editori tallentaa ne käyttäjän asetuksiin).
    void setSettings (int source, int timeMs, bool trigger, bool autoScale)
    {
        sourceBox.setSelectedId (juce::jlimit (0, ScopeBuffer::numSources - 1, source) + 1, juce::dontSendNotification);
        buffer.source.store (sourceBox.getSelectedId() - 1);

        int timeIndex = 0;
        for (int i = 0; i < static_cast<int> (timeChoicesMs.size()); ++i)
            if (timeChoicesMs[static_cast<std::size_t> (i)] == timeMs)
                timeIndex = i;
        timeBox.setSelectedId (timeIndex + 1, juce::dontSendNotification);

        trigButton.setToggleState (trigger, juce::dontSendNotification);
        autoButton.setToggleState (autoScale, juce::dontSendNotification);
    }

    int getSource() const    { return sourceBox.getSelectedId() - 1; }
    int getTimeMs() const    { return timeChoicesMs[static_cast<std::size_t> (juce::jmax (0, timeBox.getSelectedId() - 1))]; }
    bool getTrigger() const  { return trigButton.getToggleState(); }
    bool getAutoScale() const { return autoButton.getToggleState(); }

    std::function<void()> onClose;
    std::function<void()> onSettingsChanged;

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
        row.removeFromRight (4);
        sourceBox.setBounds (row.removeFromRight (82));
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

        // Aaltomuoto: jokaiselle pikselisarakkeelle näytteiden min ja max.
        const int width = juce::roundToInt (screen.getWidth());
        if (columnsMin.size() != static_cast<std::size_t> (width) || width <= 0)
            return;

        float peak = 0.0f;
        for (int x = 0; x < width; ++x)
            peak = juce::jmax (peak, std::abs (columnsMin[static_cast<std::size_t> (x)]), std::abs (columnsMax[static_cast<std::size_t> (x)]));
        const float scale = autoButton.getToggleState() ? 1.0f / juce::jmax (peak * 1.1f, 0.001f) : 1.0f;

        const float midY = screen.getCentreY();
        const float halfH = screen.getHeight() * 0.5f - 2.0f;
        g.setColour (accent.brighter (0.3f));
        for (int x = 0; x < width; ++x)
        {
            const float top = midY - juce::jlimit (-1.0f, 1.0f, columnsMax[static_cast<std::size_t> (x)] * scale) * halfH;
            const float bottom = midY - juce::jlimit (-1.0f, 1.0f, columnsMin[static_cast<std::size_t> (x)] * scale) * halfH;
            g.fillRect (screen.getX() + static_cast<float> (x), top, 1.0f, juce::jmax (1.0f, bottom - top));
        }

        // Tieto: skaala ja trigger-tila.
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        juce::String info = autoButton.getToggleState() ? "peak " + juce::String (peak, 2) : "+/-1";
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
    static constexpr std::array<int, 9> timeChoicesMs { 1, 2, 5, 10, 20, 50, 100, 200, 500 };

    juce::Rectangle<int> getScreenArea() const
    {
        return getLocalBounds().reduced (8).withTrimmedTop (titleHeight - 4);
    }

    void notifyChanged()
    {
        if (onSettingsChanged)
            onSettingsChanged();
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

        // Ikkunan alku: oletuksena viimeisimmät näytteet. TRIG: etsitään
        // taaksepäin viimeisin nouseva nollakohta, jonka jälkeen mahtuu koko ikkuna.
        std::uint32_t start = written - static_cast<std::uint32_t> (window);
        triggered = false;
        if (trigButton.getToggleState())
        {
            const auto searchLength = static_cast<std::uint32_t> (juce::jmin (window * 2, ScopeBuffer::size / 3));
            const std::uint32_t oldest = written > searchLength + static_cast<std::uint32_t> (window) + 1
                                             ? written - searchLength - static_cast<std::uint32_t> (window) : 1u;
            for (std::uint32_t i = start; i > oldest; --i)
            {
                if (buffer.read (i - 1) <= 0.0f && buffer.read (i) > 0.0f)
                {
                    start = i;
                    triggered = true;
                    break;
                }
            }
        }

        columnsMin.assign (static_cast<std::size_t> (width), 0.0f);
        columnsMax.assign (static_cast<std::size_t> (width), 0.0f);
        for (int x = 0; x < width; ++x)
        {
            const auto from = start + static_cast<std::uint32_t> (static_cast<std::int64_t> (x) * window / width);
            const auto to = juce::jmax (from + 1, start + static_cast<std::uint32_t> (static_cast<std::int64_t> (x + 1) * window / width));
            float lo = buffer.read (from), hi = lo;
            for (auto i = from + 1; i < to; ++i)
            {
                const float v = buffer.read (i);
                lo = juce::jmin (lo, v);
                hi = juce::jmax (hi, v);
            }
            columnsMin[static_cast<std::size_t> (x)] = lo;
            columnsMax[static_cast<std::size_t> (x)] = hi;
        }
        repaint();
    }

    ScopeBuffer& buffer;
    std::function<double()> getSampleRate;

    juce::ComboBox sourceBox, timeBox;
    juce::TextButton trigButton { "TRIG" }, autoButton { "AUTO" }, closeButton { "X" };

    std::vector<float> columnsMin, columnsMax;   // UI-säie: varaus sallittu
    bool triggered = false;
    bool draggingWindow = false;

    juce::ComponentDragger dragger;
    juce::ComponentBoundsConstrainer constrainer;
};
