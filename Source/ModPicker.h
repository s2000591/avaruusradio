#pragma once

#include "Parameters.h"
#include "UiComponents.h"

#include <vector>

// =============================================================================
// Modulaation lähteen ja kohteen valitsin (v4.1, I-101).
//
// Kohteita on 63, joten tavallinen pudotusvalikko oli tekstiseinä. Valitsin näyttää ne
// ruudukkona: rivi = paneeli tai säädinryhmä, napit = sen säätimet ("OSC FREQ  1 2 3 4 5 6").
// Osiot ja niiden tunnusvärit ovat samat kuin pääsivulla.
//
// ModBox on edelleen ComboBox (valinta, < > -napit ja tallennus toimivat kuten ennen);
// vain avautuva lista on korvattu. Sama taulukko (sections) täyttää myös ComboBoxin,
// joten < > selaa samassa järjestyksessä kuin ruudukko.
// Ruudukko on pääsivun oma kerros eikä erillinen ikkuna, joten se ei riipu hostista.
// =============================================================================
namespace ModPickerData
{
    struct Cell { int index; const char* label; };
    struct Row  { const char* name; std::vector<Cell> cells; };
    struct Section
    {
        const char* name;
        const juce::Colour* zone;
        int column;              // 0 = vasen, 1 = oikea
        std::vector<Row> rows;
    };

    // Lähteiden ja kohteiden numerot: modSourceChoices / modTargetChoices (Parameters.h).
    inline const std::vector<Section>& sources()
    {
        static const std::vector<Section> s {
            { "Sound", &UiTheme::zoneSound, 0, {
                { "OSC",      { { 1, "1" }, { 2, "2" }, { 3, "3" }, { 4, "4" }, { 5, "5" }, { 6, "6" } } } } },
            { "Logic", &UiTheme::zoneLogic, 0, {
                { "GATE",     { { 7, "A" }, { 8, "B" } } },
                { "REGISTER", { { 9, "DAC" }, { 24, "REG BIT" } } } } },
            { "Modulation", &UiTheme::zoneModulation, 1, {
                { "DRIFT",    { { 10, "X" }, { 11, "Y" } } },
                { "LFO 1",    { { 20, "X" }, { 21, "Y" } } },
                { "LFO 2",    { { 22, "X" }, { 23, "Y" } } },
                { "ENV",      { { 15, "1" }, { 16, "2" }, { 18, "3" }, { 19, "4" } } },
                { "TRIGGER",  { { 17, "AUTOMATA" } } } } },
            { "Play", &UiTheme::zoneOutput, 0, {
                { "MIDI",     { { 12, "VELOCITY" }, { 13, "WHEEL" }, { 14, "AFTERTOUCH" } } } } },
        };
        return s;
    }

    inline const std::vector<Section>& targets()
    {
        static const std::vector<Section> s {
            { "Sound", &UiTheme::zoneSound, 0, {
                { "OSC FREQ",   { { 1, "1" }, { 2, "2" }, { 3, "3" }, { 4, "4" }, { 5, "5" }, { 6, "6" }, { 13, "TUNE" }, { 45, "WIDTH" } } },
                { "FM",         { { 7, "1>2" }, { 8, "2>3" }, { 9, "3>4" }, { 10, "4>5" }, { 11, "5>6" }, { 12, "GLOBAL" }, { 46, "MODE" } } },
                { "WAVES",      { { 31, "W1 SHAPE" }, { 32, "W1 SKEW" }, { 33, "W2 SHAPE" }, { 34, "W2 SKEW" } } },
                { "FEEDBACK A", { { 14, "SOURCE" }, { 15, "DEST" }, { 16, "AMOUNT" }, { 53, "LOGIC" } } },
                { "FEEDBACK B", { { 17, "SOURCE" }, { 18, "DEST" }, { 19, "AMOUNT" }, { 54, "LOGIC" } } } } },
            { "Logic", &UiTheme::zoneLogic, 0, {
                { "GATE A",     { { 49, "TYPE" }, { 51, "DIV" } } },
                { "GATE B",     { { 50, "TYPE" }, { 52, "DIV" } } },
                { "REGISTER",   { { 24, "LOOP" }, { 25, "SLEW" } } } } },
            { "Modulation", &UiTheme::zoneModulation, 1, {
                { "DRIFT",      { { 30, "AMOUNT" }, { 55, "CHAR" }, { 56, "SPREAD" } } },
                { "TRIGGER",    { { 57, "THRESHOLD" }, { 58, "CHANCE" }, { 59, "HITS" } } },
                { "LFO 1",      { { 39, "RATE" }, { 40, "SHAPE" }, { 41, "AMOUNT" } } },
                { "LFO 2",      { { 42, "RATE" }, { 43, "SHAPE" }, { 44, "AMOUNT" } } },
                { "ENV AMOUNT", { { 35, "1" }, { 36, "2" }, { 37, "3" }, { 38, "4" } } } } },
            { "Output", &UiTheme::zoneOutput, 1, {
                { "OUTPUT",     { { 20, "TAP" }, { 21, "OSC" }, { 22, "LOGIC" }, { 23, "DAC" } } },
                { "TUNER",      { { 26, "FREQ" }, { 27, "RESO" }, { 28, "MODE" }, { 29, "DRIFT" }, { 62, "TYPE" } } },
                { "MORPH / RX", { { 47, "X" }, { 48, "Y" }, { 60, "RX 1 A" }, { 61, "RX 2 A" } } } } },
        };
        return s;
    }
}

// Valikkolaatikko, joka avaa ruudukon listan sijaan.
class ModBox : public juce::ComboBox
{
public:
    void setChoices (bool isTarget, const char* choices)
    {
        target = isTarget;
        names = juce::StringArray::fromTokens (choices, "|", "");
        clear (juce::dontSendNotification);
        addItem (names[0], 1);
        for (const auto& section : getSections())
            for (const auto& row : section.rows)
                for (const auto& cell : row.cells)
                    addItem (names[cell.index], cell.index + 1);
    }

    const std::vector<ModPickerData::Section>& getSections() const
    {
        return target ? ModPickerData::targets() : ModPickerData::sources();
    }
    bool isTarget() const                       { return target; }
    const juce::String& getFullName (int i) const { return names[i]; }

    void showPopup() override                   { if (onOpen) onOpen (*this); }

    juce::String title;                         // "MOD 1", "LFO 2"...
    std::function<void (ModBox&)> onOpen;

private:
    bool target = false;
    juce::StringArray names;
};

// Pääsivun päälle avautuva kerros, jossa ruudukko on.
class ModPicker : public juce::Component
{
public:
    // usedBy (kohteen numero) = muut modulaattorit, jotka jo ohjaavat samaa kohdetta.
    void open (ModBox& boxToEdit, const std::function<juce::String (int)>& usedBy)
    {
        close();
        box = &boxToEdit;
        cells.clear();
        labels.clear();

        const int selected = boxToEdit.getSelectedId() - 1;
        std::array<int, 2> y { headerHeight, headerHeight };
        int widestUnits = 0;
        for (const auto& section : boxToEdit.getSections())
            for (const auto& row : section.rows)
            {
                int units = 0;
                for (const auto& cell : row.cells)
                    units += unitsFor (cell.label);
                widestUnits = juce::jmax (widestUnits, units);
            }
        const int columnWidth = nameWidth + widestUnits * (unit + space);

        for (const auto& section : boxToEdit.getSections())
        {
            const auto c = static_cast<std::size_t> (section.column);
            const int x = padding + section.column * (columnWidth + columnGap);
            labels.push_back ({ section.name, { x, y[c], columnWidth, sectionHeight }, section.zone });
            y[c] += sectionHeight;
            for (const auto& row : section.rows)
            {
                labels.push_back ({ row.name, { x, y[c], nameWidth, cellHeight }, nullptr });
                int cellX = x + nameWidth;
                for (const auto& cell : row.cells)
                {
                    const int width = unitsFor (cell.label) * (unit + space) - space;
                    const auto others = usedBy (cell.index);
                    addCell (cell.index, cell.label, { cellX, y[c], width, cellHeight }, selected,
                             boxToEdit.getFullName (cell.index) + (others.isEmpty() ? juce::String() : "\nAlso driven by " + others),
                             others.isNotEmpty());
                    cellX += width + space;
                }
                y[c] += cellHeight + space;
            }
            y[c] += sectionGap;
        }

        const int width = 2 * padding + 2 * columnWidth + columnGap;
        const int height = juce::jmax (y[0], y[1]) - sectionGap - space + padding;
        heading = boxToEdit.title + (boxToEdit.isTarget() ? "  >  TO" : "  >  FROM");
        addCell (0, "NONE", { width - padding - 64, 10, 64, cellHeight }, selected,
                 boxToEdit.isTarget() ? "No target" : "No source", false);

        // Kortti valikon viereen: alle, jos mahtuu, muuten ylle; aina kokonaan näkyviin.
        const auto anchor = getLocalArea (&boxToEdit, boxToEdit.getLocalBounds());
        const bool below = anchor.getBottom() + 4 + height <= getHeight();
        card = juce::Rectangle<int> (anchor.getX(), below ? anchor.getBottom() + 4 : anchor.getY() - 4 - height, width, height)
                   .constrainedWithin (getLocalBounds());
        for (auto& cell : cells)
            cell->setTopLeftPosition (cell->getPosition() + card.getPosition());

        setVisible (true);
        toFront (false);
        setWantsKeyboardFocus (true);
        grabKeyboardFocus();
        repaint();
    }

    void close()
    {
        setVisible (false);
        if (auto* b = box.getComponent())
            b->hidePopup();   // ComboBox vapautuu avattavaksi uudelleen
        box = nullptr;
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (UiTheme::background.withAlpha (0.45f));

        const auto frame = card.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.fillRoundedRectangle (frame.translated (0.0f, 3.0f).expanded (1.0f), 8.0f);
        g.setColour (UiTheme::panel);
        g.fillRoundedRectangle (frame, 7.0f);
        g.setColour (UiTheme::headerLine);
        g.drawRoundedRectangle (frame.reduced (0.5f), 7.0f, 1.0f);

        const auto titleFont = juce::FontOptions (11.5f, juce::Font::bold).withKerningFactor (0.14f);
        g.setFont (titleFont);
        g.setColour (UiTheme::title);
        g.drawText (heading, card.getX() + padding, card.getY() + 10, 220, cellHeight, juce::Justification::centredLeft);

        for (const auto& label : labels)
        {
            const auto area = label.area + card.getPosition();
            if (label.zone != nullptr)
            {
                // Osion otsikko: tunnusväri ja ohut viiva.
                g.setColour (*label.zone);
                g.fillRoundedRectangle (static_cast<float> (area.getX()), static_cast<float> (area.getY()) + 3.0f, 3.0f, 11.0f, 1.5f);
                g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withKerningFactor (0.12f));
                g.setColour (UiTheme::muted);
                g.drawText (juce::String (label.text).toUpperCase(), area.withTrimmedLeft (9).withHeight (17), juce::Justification::centredLeft);
                g.setColour (UiTheme::innerBorder);
                g.fillRect (area.getX() + nameWidth + 8, area.getY() + 8, area.getWidth() - nameWidth - 8 - space, 1);
            }
            else
            {
                g.setFont (juce::FontOptions (11.5f).withKerningFactor (0.04f));
                g.setColour (UiTheme::text);
                g.drawFittedText (label.text, area.withTrimmedLeft (9).withTrimmedRight (4), juce::Justification::centredLeft, 1, 0.8f);
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! card.contains (e.getPosition()))
            close();
    }
    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key != juce::KeyPress::escapeKey)
            return false;
        close();
        return true;
    }

private:
    static constexpr int unit = 31, space = 3, cellHeight = 22, nameWidth = 88, padding = 14, columnGap = 18;
    static constexpr int headerHeight = 42, sectionHeight = 20, sectionGap = 6;

    struct LabelSpec
    {
        const char* text;
        juce::Rectangle<int> area;
        const juce::Colour* zone;
    };

    // Napin leveys ruutuina, jotta sarakkeet osuvat kohdalleen rivistä toiseen.
    static int unitsFor (const juce::String& label)
    {
        return label.length() <= 3 && label != "TAP" && label != "OSC" && label != "DAC" && label != "DIV" ? 1
             : label.length() <= 8 ? 2 : 3;
    }

    void addCell (int index, const juce::String& text, juce::Rectangle<int> area, int selected,
                  const juce::String& tooltip, bool dot)
    {
        auto cell = std::make_unique<juce::TextButton> (text);
        cell->setBounds (area);
        cell->setToggleState (index == selected, juce::dontSendNotification);
        cell->setTooltip (tooltip);
        cell->setWantsKeyboardFocus (false);
        cell->getProperties().set ("dot", dot);
        cell->onClick = [this, index]
        {
            juce::Component::SafePointer<ModBox> edited (box);
            close();
            if (edited != nullptr)
                edited->setSelectedId (index + 1, juce::sendNotificationSync);
        };
        addAndMakeVisible (*cell);
        cells.push_back (std::move (cell));
    }

    juce::Component::SafePointer<ModBox> box;
    std::vector<std::unique_ptr<juce::TextButton>> cells;
    std::vector<LabelSpec> labels;
    juce::Rectangle<int> card;
    juce::String heading;
};
