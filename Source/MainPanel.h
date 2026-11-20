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
class MainPanel final : public juce::Component
{
public:
    explicit MainPanel (AvaruusradioProcessor& processor);

    void resized() override;

private:
    AvaruusradioProcessor& processorRef;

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

    // Rivien korkeudet (100 %:n skaalauksella).
    static constexpr int topRowHeight = 200;
    static constexpr int logicRowHeight = 124;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
