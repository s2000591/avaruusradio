#include "MainPanel.h"
#include "PluginProcessor.h"

MainPanel::MainPanel (AvaruusradioProcessor& p)
    : processorRef (p)
{
    for (auto* panel : { &drift, &control, &oscillators, &midi, &output,
                         &gateA, &gateB, &shiftRegister, &feedbackA, &feedbackB })
        addAndMakeVisible (panel);
}

void MainPanel::resized()
{
    using namespace UiTheme;

    auto area = getLocalBounds();

    // --- Ylärivi --------------------------------------------------------------
    // Leveydet mockupin mukaan; Oscillators saa loput tilasta.
    auto top = area.removeFromTop (topRowHeight);
    drift.setBounds (top.removeFromLeft (100));
    top.removeFromLeft (gap);
    control.setBounds (top.removeFromLeft (150));
    top.removeFromLeft (gap);
    output.setBounds (top.removeFromRight (250));
    top.removeFromRight (gap);
    midi.setBounds (top.removeFromRight (150));
    top.removeFromRight (gap);
    oscillators.setBounds (top);

    area.removeFromTop (gap);

    // --- Logiikkarivi -----------------------------------------------------------
    auto logic = area.removeFromTop (logicRowHeight);
    gateA.setBounds (logic.removeFromLeft (300));
    logic.removeFromLeft (gap);
    gateB.setBounds (logic.removeFromLeft (300));
    logic.removeFromLeft (gap);
    shiftRegister.setBounds (logic);

    area.removeFromTop (gap);

    // --- Alarivi: takaisinkytkennät jakavat leveyden ------------------------------
    const int half = (area.getWidth() - gap) / 2;
    feedbackA.setBounds (area.removeFromLeft (half));
    area.removeFromLeft (gap);
    feedbackB.setBounds (area);
}
