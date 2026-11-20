#include "PluginEditor.h"
#include "PluginProcessor.h"

AvaruusradioEditor::AvaruusradioEditor (AvaruusradioProcessor& p)
    : AudioProcessorEditor (p),
      processorRef (p),
      genericEditor (p)
{
    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);

    // ComboBoxin id:t alkavat 1:stä (0 = "ei valintaa"), presettien indeksit 0:sta.
    for (int i = 0; i < processorRef.getNumPrograms(); ++i)
        presetBox.addItem (processorRef.getProgramName (i), i + 1);

    presetBox.setSelectedId (processorRef.getCurrentProgram() + 1, juce::dontSendNotification);

    // Lambda: kun käyttäjä valitsee presetin, vaihdetaan ohjelma.
    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedId() - 1;
        if (index >= 0)
            processorRef.setCurrentProgram (index);
    };
    addAndMakeVisible (presetBox);

    addAndMakeVisible (genericEditor);

    // Ikkunan koko: geneerisen editorin koko + presettirivi.
    setSize (juce::jmax (500, genericEditor.getWidth()),
             genericEditor.getHeight() + presetBarHeight);
    setResizable (true, false);

    startTimerHz (4);
}

void AvaruusradioEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void AvaruusradioEditor::resized()
{
    auto area = getLocalBounds();

    auto bar = area.removeFromTop (presetBarHeight).reduced (6, 5);
    presetLabel.setBounds (bar.removeFromLeft (60));
    bar.removeFromLeft (6);
    presetBox.setBounds (bar.removeFromLeft (280));

    genericEditor.setBounds (area);
}

void AvaruusradioEditor::timerCallback()
{
    const int id = processorRef.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != id)
        presetBox.setSelectedId (id, juce::dontSendNotification);
}
