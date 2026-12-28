#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ScopeBuffer.h"
#include "UiTheme.h"

// -----------------------------------------------------------------------------
// Skooppi: leijuva ikkuna pääsivun päällä.
// v1 (M-34): yksi käyrä, Source / Time / TRIG / AUTO.
// v2 (täysi skooppi):
//   - neljä käyrää yhtä aikaa omilla väreillään (meripihka, vihreä, sininen,
//     valkoinen); jokaisella oma lähde tai OFF. Käyrät ovat aikalinjassa
//     keskenään (sama kirjoituslaskuri). TRIG lukittuu ensimmäiseen päällä
//     olevaan käyrään; AUTO skaalaa jokaisen käyrän erikseen.
//   - X/Y-tila: käyrä 1 = vaaka-akseli, käyrä 2 = pystyakseli (Lissajous,
//     Driftin attraktori, OUT L/R -stereokuva). Time = piirretyn jäljen pituus.
//   - GLOW: jälkihehku kuten fosforinäytössä. Kuva piirretään omaan kuvaansa,
//     jota haalistetaan joka ruudulla (OFF = tyhjennetään joka ruudulla).
// Ikkunaa voi siirtää vetämällä otsikkoriviä ja sen kokoa muuttaa oikean
// alakulman kahvasta; paikka ja koko muistetaan (onBoundsChanged -> editori).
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
            for (const auto& [name, source] : sourceMenu)
            {
                if (name == nullptr) { box.addSeparator(); continue; }
                box.addItem (name, source + 2);
            }
            box.setColour (juce::ComboBox::textColourId, traceColour (t).darker (0.35f));
            box.setTooltip ("Source of trace " + juce::String (t + 1) + ". OUT L / OUT R = final output (after Tuner, "
                            "Volume, gate and limiter); the others are the raw internal signals of the left engine. "
                            "Drift, ENV, MOD and AUTOMATA move at control rate (small steps)."
                            + juce::String (t == 0 ? " TRIG locks to the first trace that is on. In X/Y this is the horizontal axis."
                                          : t == 1 ? " In X/Y this is the vertical axis." : ""));
            box.onChange = [this, t]
            {
                buffer.source[static_cast<std::size_t> (t)].store (getSource (t));
                notifyChanged();
            };
            addAndMakeVisible (box);
        }

        for (int i = 0; i < static_cast<int> (timeChoicesMs.size()); ++i)
            timeBox.addItem (juce::String (timeChoicesMs[static_cast<std::size_t> (i)]) + " ms", i + 1);
        timeBox.setTooltip ("Time window shown across the scope. In X/Y: length of the drawn trail.");
        timeBox.onChange = [this] { notifyChanged(); };
        addAndMakeVisible (timeBox);

        xyButton.setClickingTogglesState (true);
        xyButton.setTooltip ("X/Y mode: trace 1 moves the dot sideways, trace 2 up and down. Try two oscillators "
                             "(Lissajous figures), DRIFT X / DRIFT Y (the chaotic attractor) or OUT L / OUT R "
                             "(stereo image: a diagonal line = mono).");
        xyButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (xyButton);

        glowButton.setTooltip ("Afterglow like a phosphor screen: old lines fade slowly. OFF / SHORT / LONG.");
        glowButton.onClick = [this] { setGlow ((glow + 1) % 3); notifyChanged(); };
        addAndMakeVisible (glowButton);

        trigButton.setClickingTogglesState (true);
        trigButton.setTooltip ("Trigger: lock the picture to a rising zero crossing of the first trace that is on, "
                               "so repeating waves stand still (not used in X/Y)");
        trigButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (trigButton);

        autoButton.setClickingTogglesState (true);
        autoButton.setTooltip ("Auto scale: each trace (in X/Y each axis) is zoomed to its own visible peak. "
                               "Off = fixed scale (+/-1 = full scale)");
        autoButton.onClick = [this] { notifyChanged(); };
        addAndMakeVisible (autoButton);

        closeButton.setTooltip ("Close the scope");
        closeButton.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (closeButton);

        // Ikkuna pysyy kokonaan vanhemman (pääsivun) sisällä vedettäessä.
        constrainer.setMinimumOnscreenAmounts (0xffffff, 0xffffff, 0xffffff, 0xffffff);

        // Koon muutos oikean alakulman kahvasta (pienin koko: säätimet mahtuvat).
        constrainer.setSizeLimits (minWidth, minHeight, 4000, 4000);
        addAndMakeVisible (resizer);

        setSettings ({ ScopeBuffer::out, ScopeBuffer::off, ScopeBuffer::off, ScopeBuffer::off }, 20, true, true);
        setGlow (0);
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

    void setDisplay (bool xyMode, int glowLevel)
    {
        xyButton.setToggleState (xyMode, juce::dontSendNotification);
        setGlow (glowLevel);
    }

    int getSource (int trace) const
    {
        const int id = sourceBoxes[static_cast<std::size_t> (trace)].getSelectedId();
        return id > 0 ? id - 2 : ScopeBuffer::off;
    }
    int getTimeMs() const    { return timeChoicesMs[static_cast<std::size_t> (juce::jmax (0, timeBox.getSelectedId() - 1))]; }
    bool getTrigger() const  { return trigButton.getToggleState(); }
    bool getAutoScale() const { return autoButton.getToggleState(); }
    bool getXyMode() const   { return xyButton.getToggleState(); }
    int getGlow() const      { return glow; }

    std::function<void()> onClose;
    std::function<void()> onSettingsChanged;
    std::function<void()> onBoundsChanged;   // siirto tai koon muutos valmis (tallennus)

    static constexpr int defaultWidth = 460, defaultHeight = 250;
    static constexpr int minWidth = 440, minHeight = 160;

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
        autoButton.setBounds (row.removeFromRight (42));
        row.removeFromRight (3);
        trigButton.setBounds (row.removeFromRight (42));
        row.removeFromRight (6);
        timeBox.setBounds (row.removeFromRight (70));
        row.removeFromRight (6);
        glowButton.setBounds (row.removeFromRight (78));
        row.removeFromRight (3);
        xyButton.setBounds (row.removeFromRight (36));

        // Toinen rivi: neljä lähdevalikkoa, värimerkki vasemmalla (piirretään paint-funktiossa).
        auto sources = getLocalBounds().reduced (8, 0).withY (titleHeight).withHeight (sourceRowHeight - 4);
        const int cell = sources.getWidth() / numTraces;
        for (int t = 0; t < numTraces; ++t)
        {
            auto area = sources.removeFromLeft (cell).withTrimmedRight (6);
            area.removeFromLeft (swatchWidth + 4);
            sourceBoxes[static_cast<std::size_t> (t)].setBounds (area);
        }
        resizer.setBounds (getLocalBounds().removeFromBottom (14).removeFromRight (14));
        phosphor = {};   // koko muuttui: uusi kuva seuraavalla ruudulla
        if (onBoundsChanged)
            onBoundsChanged();
    }

    void moved() override
    {
        if (onBoundsChanged)
            onBoundsChanged();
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

        // Lähdevalikoiden värimerkit (himmeä, kun käyrä on OFF tai ei käytössä X/Y-tilassa).
        const bool xy = xyButton.getToggleState();
        for (int t = 0; t < numTraces; ++t)
        {
            const auto box = sourceBoxes[static_cast<std::size_t> (t)].getBounds();
            const auto swatch = juce::Rectangle<int> (box.getX() - swatchWidth - 4, box.getY(), swatchWidth, box.getHeight())
                                    .toFloat().reduced (0.0f, 3.0f);
            const bool shown = getSource (t) != ScopeBuffer::off && ! (xy && t >= 2);
            g.setColour (traceColour (t).withAlpha (shown ? 1.0f : 0.25f));
            g.fillRoundedRectangle (swatch, 2.0f);
        }

        // Näyttöalue: tumma pohja, ruudukko (X/Y: hiusristikko).
        const auto screen = getScreenArea().toFloat();
        g.setColour (knob);
        g.fillRoundedRectangle (screen, 3.0f);
        if (xy)
        {
            const auto square = getXySquare().toFloat();
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.drawRect (square, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawHorizontalLine (juce::roundToInt (square.getCentreY()), square.getX(), square.getRight());
            g.drawVerticalLine (juce::roundToInt (square.getCentreX()), square.getY(), square.getBottom());
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            for (int i = 1; i < 10; ++i)
                g.drawVerticalLine (juce::roundToInt (screen.getX() + screen.getWidth() * i / 10.0f), screen.getY(), screen.getBottom());
            for (int i = 1; i < 4; ++i)
                g.drawHorizontalLine (juce::roundToInt (screen.getY() + screen.getHeight() * i / 4.0f), screen.getX(), screen.getRight());
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawHorizontalLine (juce::roundToInt (screen.getCentreY()), screen.getX(), screen.getRight());
        }

        // Käyrät (ja jälkihehku) on piirretty valmiiksi kuvaan ajastimessa.
        if (phosphor.isValid())
            g.drawImage (phosphor, screen);

        // Tieto: skaala, trigger-tila ja X/Y-ohje.
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
        juce::String info = autoButton.getToggleState() ? "auto" : "+/-1";
        if (xy)
            info = (getSource (0) == ScopeBuffer::off || getSource (1) == ScopeBuffer::off)
                       ? juce::String ("X/Y needs traces 1 and 2") : "X: trace 1  Y: trace 2  " + info;
        else if (trigButton.getToggleState() && ! triggered)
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
    static constexpr int imageScale = 2;           // jälkihehkukuva 2× tarkkuudella (terävä skaalattuna)
    static constexpr int maxXyPoints = 6000;       // X/Y-jäljen pisteitä enintään ruudulla
    static constexpr std::array<int, 9> timeChoicesMs { 1, 2, 5, 10, 20, 50, 100, 200, 500 };

    // Lähdevalikko: nimi + lähde; nullptr = erotinviiva.
    static constexpr std::array<std::pair<const char*, int>, 28> sourceMenu {{
        { nullptr, 0 },
        { "OUT L", ScopeBuffer::out }, { "OUT R", ScopeBuffer::outRight }, { nullptr, 0 },
        { "OSC 1", ScopeBuffer::osc1 }, { "OSC 2", ScopeBuffer::osc2 }, { "OSC 3", ScopeBuffer::osc3 },
        { "OSC 4", ScopeBuffer::osc4 }, { "OSC 5", ScopeBuffer::osc5 }, { "OSC 6", ScopeBuffer::osc6 }, { nullptr, 0 },
        { "GATE A", ScopeBuffer::gateA }, { "GATE B", ScopeBuffer::gateB }, { "DAC", ScopeBuffer::dac }, { nullptr, 0 },
        { "DRIFT X", ScopeBuffer::driftX }, { "DRIFT Y", ScopeBuffer::driftY },
        { "ENV 1", ScopeBuffer::env1 }, { "ENV 2", ScopeBuffer::env2 },
        { "ENV 3", ScopeBuffer::env3 }, { "ENV 4", ScopeBuffer::env4 },
        { "LFO 1 X", ScopeBuffer::lfo1X }, { "LFO 1 Y", ScopeBuffer::lfo1Y },
        { "LFO 2 X", ScopeBuffer::lfo2X }, { "LFO 2 Y", ScopeBuffer::lfo2Y },
        { "MOD 1", ScopeBuffer::mod1 }, { "MOD 2", ScopeBuffer::mod2 }, { "AUTOMATA", ScopeBuffer::automata },
    }};

    // Käyrien värit: meripihka, vihreä, sininen, valkoinen (suunnitelma).
    static juce::Colour traceColour (int trace)
    {
        static const juce::Colour colours[] { juce::Colour (0xffe8913a), juce::Colour (0xff6fd39a),
                                              juce::Colour (0xff6aaee8), juce::Colour (0xffe8e4da) };
        return colours[juce::jlimit (0, numTraces - 1, trace)];
    }

    void setGlow (int level)
    {
        glow = juce::jlimit (0, 2, level);
        glowButton.setButtonText (glow == 0 ? "GLOW OFF" : glow == 1 ? "GLOW S" : "GLOW L");
        glowButton.setToggleState (glow > 0, juce::dontSendNotification);
    }

    juce::Rectangle<int> getScreenArea() const
    {
        return getLocalBounds().reduced (8).withTrimmedTop (titleHeight + sourceRowHeight - 4);
    }

    // X/Y-kuva neliöön näyttöalueen keskelle (ympyrä pysyy ympyränä).
    juce::Rectangle<int> getXySquare() const
    {
        const auto screen = getScreenArea().reduced (4);
        const int side = juce::jmin (screen.getWidth(), screen.getHeight());
        return screen.withSizeKeepingCentre (side, side);
    }

    void notifyChanged()
    {
        if (onSettingsChanged)
            onSettingsChanged();
        if (phosphor.isValid())
            phosphor.clear (phosphor.getBounds());   // asetus vaihtui: ei vanhaa hehkua
        repaint();
    }

    void timerCallback() override
    {
        const auto screen = getScreenArea();
        if (screen.isEmpty())
            return;

        // Jälkihehkukuva: luodaan tarvittaessa, haalistetaan (GLOW) tai tyhjennetään.
        if (! phosphor.isValid() || phosphor.getWidth() != screen.getWidth() * imageScale
                                 || phosphor.getHeight() != screen.getHeight() * imageScale)
            phosphor = juce::Image (juce::Image::ARGB, screen.getWidth() * imageScale,
                                    screen.getHeight() * imageScale, true);
        else if (glow == 0)
            phosphor.clear (phosphor.getBounds());
        else
            phosphor.multiplyAllAlphas (glow == 1 ? 0.72f : 0.9f);   // n. 0,3 s / 1,3 s 30 fps:llä

        const double rate = juce::jmax (1000.0, getSampleRate());
        const int window = juce::jlimit (8, ScopeBuffer::size / 3,
                                         juce::roundToInt (getTimeMs() * 0.001 * rate));
        const std::uint32_t written = buffer.writeCount.load (std::memory_order_acquire);
        if (written >= static_cast<std::uint32_t> (window) + 2)
        {
            juce::Graphics g (phosphor);
            g.addTransform (juce::AffineTransform::scale (static_cast<float> (imageScale)));
            if (xyButton.getToggleState())
                drawXy (g, written, window);
            else
                drawTime (g, written, window, screen.getWidth(), screen.getHeight());
        }
        repaint();
    }

    void drawTime (juce::Graphics& g, std::uint32_t written, int window, int width, int height)
    {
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

        // Jokaiselle pikselisarakkeelle näytteiden min ja max. Käyrä 1 piirretään
        // viimeisenä, jotta se on päällimmäisenä.
        const float midY = static_cast<float> (height) * 0.5f;
        const float halfH = midY - 2.0f;
        columnsMin.resize (static_cast<std::size_t> (width));
        columnsMax.resize (static_cast<std::size_t> (width));
        for (int t = numTraces - 1; t >= 0; --t)
        {
            if (getSource (t) == ScopeBuffer::off)
                continue;

            float peak = 0.0f;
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
                columnsMin[static_cast<std::size_t> (x)] = lo;
                columnsMax[static_cast<std::size_t> (x)] = hi;
                peak = juce::jmax (peak, std::abs (lo), std::abs (hi));
            }
            const float scale = autoButton.getToggleState() ? 1.0f / juce::jmax (peak * 1.1f, 0.001f) : 1.0f;

            g.setColour (traceColour (t).withAlpha (t == 0 ? 1.0f : 0.85f));
            for (int x = 0; x < width; ++x)
            {
                const float top = midY - juce::jlimit (-1.0f, 1.0f, columnsMax[static_cast<std::size_t> (x)] * scale) * halfH;
                const float bottom = midY - juce::jlimit (-1.0f, 1.0f, columnsMin[static_cast<std::size_t> (x)] * scale) * halfH;
                g.fillRect (static_cast<float> (x), top, 1.0f, juce::jmax (1.0f, bottom - top));
            }
        }
    }

    void drawXy (juce::Graphics& g, std::uint32_t written, int window)
    {
        if (getSource (0) == ScopeBuffer::off || getSource (1) == ScopeBuffer::off)
            return;

        // Viimeisimmät window näytettä; pitkillä ajoilla harvennetaan (enintään maxXyPoints).
        const std::uint32_t start = written - static_cast<std::uint32_t> (window);
        const int stride = juce::jmax (1, window / maxXyPoints);

        float peakX = 0.0f, peakY = 0.0f;
        if (autoButton.getToggleState())
        {
            for (int i = 0; i < window; i += stride)
            {
                peakX = juce::jmax (peakX, std::abs (buffer.read (0, start + static_cast<std::uint32_t> (i))));
                peakY = juce::jmax (peakY, std::abs (buffer.read (1, start + static_cast<std::uint32_t> (i))));
            }
        }
        const float scaleX = autoButton.getToggleState() ? 1.0f / juce::jmax (peakX * 1.1f, 0.001f) : 1.0f;
        const float scaleY = autoButton.getToggleState() ? 1.0f / juce::jmax (peakY * 1.1f, 0.001f) : 1.0f;

        // Koordinaatit kuvan sisällä (kuva alkaa näyttöalueen vasemmasta yläkulmasta).
        const auto square = getXySquare().translated (-getScreenArea().getX(), -getScreenArea().getY()).toFloat();
        const float cx = square.getCentreX(), cy = square.getCentreY(), half = square.getWidth() * 0.5f;
        auto point = [&] (std::uint32_t index)
        {
            return juce::Point<float> (cx + juce::jlimit (-1.0f, 1.0f, buffer.read (0, index) * scaleX) * half,
                                       cy - juce::jlimit (-1.0f, 1.0f, buffer.read (1, index) * scaleY) * half);
        };

        juce::Path path;
        path.startNewSubPath (point (start));
        for (int i = stride; i < window; i += stride)
            path.lineTo (point (start + static_cast<std::uint32_t> (i)));

        // Väri: käyrän 1 ja 2 sekoitus (meripihka + vihreä).
        g.setColour (traceColour (0).interpolatedWith (traceColour (1), 0.5f).withAlpha (0.8f));
        g.strokePath (path, juce::PathStrokeType (1.0f));
    }

    ScopeBuffer& buffer;
    std::function<double()> getSampleRate;

    std::array<juce::ComboBox, numTraces> sourceBoxes;
    juce::ComboBox timeBox;
    juce::TextButton xyButton { "X/Y" }, glowButton { "GLOW OFF" };
    juce::TextButton trigButton { "TRIG" }, autoButton { "AUTO" }, closeButton { "X" };
    int glow = 0;   // 0 = OFF, 1 = SHORT, 2 = LONG

    juce::Image phosphor;                         // käyrät + jälkihehku (UI-säie)
    std::vector<float> columnsMin, columnsMax;    // UI-säie: varaus sallittu
    bool triggered = false;
    bool draggingWindow = false;

    juce::ComponentDragger dragger;
    juce::ComponentBoundsConstrainer constrainer;
    juce::ResizableCornerComponent resizer { this, &constrainer };
};
