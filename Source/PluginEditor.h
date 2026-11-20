#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class AvaruusradioProcessor;

// -----------------------------------------------------------------------------
// Väliaikainen editori (ennen vaiheen 8 perus-käyttöliittymää):
// yläreunassa presettivalikko, sen alla JUCEn geneerinen parametrieditori.
//
// Presettivalikko toimii kaikkialla samoin (Standalone, AudioPluginHost, DAW);
// JUCEn Standalone-sovelluksessa ei muuten ole presettien valintaa lainkaan.
// -----------------------------------------------------------------------------
class AvaruusradioEditor final : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit AvaruusradioEditor (AvaruusradioProcessor& processor);
    ~AvaruusradioEditor() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    // Pitää valikon ajan tasalla, jos presetti vaihtuu muualta (esim. DAW:sta).
    void timerCallback() override;

    AvaruusradioProcessor& processorRef;

    juce::Label presetLabel;
    juce::ComboBox presetBox;
    juce::GenericAudioProcessorEditor genericEditor;

    static constexpr int presetBarHeight = 36;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AvaruusradioEditor)
};
