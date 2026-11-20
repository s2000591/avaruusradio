#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "UiComponents.h"

class AvaruusradioProcessor;

// -----------------------------------------------------------------------------
// MAIN-välilehti: paneelit signaalivirran mukaan (v3-mockupin asettelu,
// ilman vielä toteuttamattomia v2/v3-osioita).
//
//   Ylärivi:     DRIFT · CONTROL · OSCILLATORS · MIDI · OUTPUT
//   Logiikka:    GATE A · GATE B · REGISTER
//   Alarivi:     FEEDBACK A · FEEDBACK B
// -----------------------------------------------------------------------------
class MainPanel final : public juce::Component,
                        private juce::Timer
{
public:
    explicit MainPanel (AvaruusradioProcessor& processor);

    void resized() override;

private:
    void timerCallback() override;

    // Apufunktiot: luovat palikan, lisäävät sen paneeliin ja listoihin.
    Knob& addKnob (Panel& panel, Param param, const juce::String& name, int diameter);
    ChoiceSwitch& addSwitch (Panel& panel, Param param, const juce::StringArray& names);

    // Asettelee nupit vierekkäin annetulle alueelle tasaisin välein.
    static void layoutRow (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs);

    // Paneelien sisällön asettelu.
    void layoutDrift();
    void layoutControl();
    void layoutOscillators();
    void layoutMidi();
    void layoutOutput();

    AvaruusradioProcessor& processorRef;
    APVTS& state;

    Panel drift      { "DRIFT" };
    Panel control    { "CONTROL" };
    Panel oscillators { "OSCILLATORS", "FM chain 1 > 6" };
    Panel midi       { "MIDI" };
    Panel output     { "OUTPUT" };
    Panel gateA      { "GATE A" };
    Panel gateB      { "GATE B" };
    Panel shiftRegister { "REGISTER  8 BIT" };
    Panel feedbackA  { "FEEDBACK A" };
    Panel feedbackB  { "FEEDBACK B" };

    // Kaikki palikat omistetaan täällä (OwnedArray tuhoaa ne lopuksi).
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ChoiceSwitch> switches;
    juce::OwnedArray<LedToggle> ledToggles;

    // --- Ylärivin palikat (osoittimet yllä olevien listojen sisältöön) -----
    Knob* driftAmount = nullptr;
    Knob* driftCycle = nullptr;
    Led driftLedX, driftLedY;
    juce::Label driftLedXLabel, driftLedYLabel;

    Knob* tune = nullptr;
    Knob* chaos = nullptr;
    ChoiceSwitch* cleanRaw = nullptr;

    std::array<Knob*, numOscillators> oscKnobs {};
    std::array<ChoiceSwitch*, numOscillators> rangeSwitches {};
    std::array<Knob*, numOscillators - 1> depthKnobs {};

    ChoiceSwitch* gateMode = nullptr;
    Knob* attack = nullptr;
    Knob* release = nullptr;
    Led noteLed;
    juce::Label noteLabel;

    Knob* tap = nullptr;
    std::array<LedToggle*, numTapPositions> tapLeds {};
    Knob* oscLevel = nullptr;
    Knob* logicLevel = nullptr;
    Knob* dacLevel = nullptr;
    Knob* volume = nullptr;

    // Rivien korkeudet (100 %:n skaalauksella).
    static constexpr int topRowHeight = 200;
    static constexpr int logicRowHeight = 124;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
