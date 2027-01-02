#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "MainPanel.h"
#include "MixerPage.h"
#include "UiComponents.h"
#include "ScopeView.h"
#include "FlowDiagram.h"
#include "GuidePage.h"

class AvaruusradioProcessor;

// -----------------------------------------------------------------------------
// Pluginin editori (perus-käyttöliittymä, vaihe 8).
//
//   Yläpalkki: AVARUUSRADIO · Preset-valikko · LIMIT-LED · välilehdet MAIN / ALL
//   MAIN: paneelit signaalivirran mukaan (MainPanel)
//   ALL:  JUCEn geneerinen parametrilista (varmistus ja vianetsintä)
//
// Skaalaus: kaikki piirretään perusmitoissa (UiTheme::baseWidth × baseHeight)
// "content"-komponenttiin, joka skaalataan ikkunan koon mukaan. Ikkunan
// kuvasuhde on lukittu.
// -----------------------------------------------------------------------------
class AvaruusradioEditor final : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit AvaruusradioEditor (AvaruusradioProcessor& processor);
    ~AvaruusradioEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    enum class Tab { main, mixer, flow, guide, all };
    void showTab (Tab tab);
    void savePresetFile();
    void loadPresetFile();
    static juce::File getPresetFolder();
    void setHintsLevel (int level);   // Hints::off / subtle / full
    void layoutContent();

    AvaruusradioProcessor& processorRef;

    // v4.1 (I-012): komponentit luodaan aina oletusteeman väreillä (recolourTree tunnistaa
    // niistä värien roolit); käyttäjän teema asetetaan rakentajan lopussa. Siksi ensimmäisenä.
    struct DefaultThemeFirst
    {
        juce::String previous { UiTheme::themeName };
        DefaultThemeFirst() { UiTheme::setTheme ("RADIO"); }
    } defaultThemeFirst;
    int shownThemeGeneration = -1;
    void refreshTheme();
    void showThemeMenu();
    juce::TextButton themeButton { "THEME" };
    juce::Label taglineLabel;   // I-109: satunnaiset alaotsikot

    AvaruusLookAndFeel lookAndFeel;

    // Kaikki sisältö tämän alla; skaalataan kokonaisuutena.
    juce::Component content;

    juce::Label titleLabel;
    juce::Label versionLabel;   // esim. "v2.0.0 dev": näkee heti, kumpi versio on auki
    juce::ComboBox presetBox;
    StepButtons presetStep { presetBox, "preset" };   // < > -selaus (I-094)
    juce::Label limitLabel;
    Led limitLed;
    float limitBrightness = 0.0f;
    juce::TextButton saveButton { "SAVE" };
    juce::TextButton loadButton { "LOAD" };
    std::unique_ptr<juce::FileChooser> fileChooser;   // pidettävä elossa dialogin ajan
    juce::TextButton mainTabButton { "MAIN" };
    juce::TextButton mixerTabButton { "MIXER" };   // v3 (I-099)
    juce::TextButton allTabButton { "ALL" };
    juce::TextButton flowTabButton { "FLOW" };
    FlowDiagram flowDiagram;   // signaalikaavio (M-34)
    juce::TextButton guideTabButton { "GUIDE" };
    GuidePage guidePage;       // vinkit (M-34)

    MainPanel mainPanel;
    MixerPage mixerPage;
    juce::GenericAudioProcessorEditor genericEditor;

    // Näyttää komponenttien vihjetekstit (tooltipit), kun hiiri pysähtyy päälle.
    // HINTS-painike (v2, korvasi TIPS-painikkeen): FULL -> SUBTLE -> OFF.
    // Kun ikkunaa ei ole, tooltipit eivät näy (JUCE tarvitsee sen).
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    juce::TextButton tipsButton { "HINTS FULL" };
    juce::TextButton helpButton { "?" };   // help-tila: selitysruudut paneelien päälle

    // Yksinkertainen skooppi (M-34): leijuu pääsivun päällä, SCOPE avaa/sulkee.
    juce::TextButton scopeButton { "SCOPE" };
    std::unique_ptr<ScopeView> scopeView;
    void setScopeVisible (bool visible);
    void saveScopeSettings();

    // Käyttäjäkohtaiset asetukset (ei tallennu presettiin/projektiin):
    // %APPDATA%\Avaruusradio\Avaruusradio.settings
    juce::ApplicationProperties settings;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AvaruusradioEditor)
};
