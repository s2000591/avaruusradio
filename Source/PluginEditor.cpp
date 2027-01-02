#include "PluginEditor.h"
#include "PluginProcessor.h"

AvaruusradioEditor::AvaruusradioEditor (AvaruusradioProcessor& p)
    : AudioProcessorEditor (p),
      processorRef (p),
      mainPanel (p),
      mixerPage (p),
      genericEditor (p)
{
    // Oma ulkoasu kaikille tämän editorin komponenteille.
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (content);

    // --- Alaotsikko (I-109): arvottu kerran pluginin latauksessa (prosessori muistaa). ------
    taglineLabel.setText (processorRef.tagline, juce::dontSendNotification);
    taglineLabel.setFont (juce::FontOptions (10.0f).withKerningFactor (0.04f));
    taglineLabel.setColour (juce::Label::textColourId, UiTheme::muted);
    taglineLabel.setBorderSize ({ 0, 5, 0, 0 });
    taglineLabel.setMinimumHorizontalScale (0.75f);
    taglineLabel.setInterceptsMouseClicks (false, false);
    content.addAndMakeVisible (taglineLabel);

    themeButton.setTooltip ("Colour theme. RADIO is the original; the others are the Attic Workshop terminal themes. "
                            "Your choice is remembered, and is not part of the sound.");
    themeButton.onClick = [this] { showThemeMenu(); };
    content.addAndMakeVisible (themeButton);

    // --- Yläpalkki ----------------------------------------------------------------
    titleLabel.setText ("AVARUUSRADIO", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (18.0f).withKerningFactor (0.22f));
    titleLabel.setColour (juce::Label::textColourId, UiTheme::title);
    content.addAndMakeVisible (titleLabel);

    // Versio otsikon perään (CMakeLists.txt:n project VERSION). Debug = "dev".
   #if AVARUUSRADIO_DEV_TOOLS
    #define AVARUUSRADIO_VERSION_TAIL " dev"
   #else
    #define AVARUUSRADIO_VERSION_TAIL ""
   #endif
   #if JUCE_DEBUG
    versionLabel.setText ("v" JucePlugin_VersionString " dev", juce::dontSendNotification);
   #else
    versionLabel.setText ("v" JucePlugin_VersionString AVARUUSRADIO_VERSION_TAIL, juce::dontSendNotification);
   #endif
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setColour (juce::Label::textColourId, UiTheme::muted);
    versionLabel.setJustificationType (juce::Justification::bottomLeft);
    versionLabel.setTooltip ("Version. 2.x = version 2 (development), 1.x = version 1");
    content.addAndMakeVisible (versionLabel);

    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedId() - 1;
        if (index >= 0)
            processorRef.loadFactoryPreset (index);   // latautuu aina, myös sama uudelleen
    };
    content.addAndMakeVisible (presetBox);
    content.addAndMakeVisible (presetStep);

   #if AVARUUSRADIO_DEV_TOOLS
    deleteButton.setTooltip ("Development build: drops this factory preset from the menu and loads the next one. "
                             "Nothing is lost: the small arrow undoes it, restores all or copies the list.");
    deleteButton.onClick = [this] { deleteCurrentPreset(); };
    deleteMenuButton.setTooltip ("Deleted presets: undo, restore all, copy the list");
    deleteMenuButton.onClick = [this] { showDeleteMenu(); };
    content.addAndMakeVisible (deleteButton);
    content.addAndMakeVisible (deleteMenuButton);
   #endif

    // Presetin tallennus ja lataus tiedostoon (I-032).
    saveButton.onClick = [this] { savePresetFile(); };
    loadButton.onClick = [this] { loadPresetFile(); };
    saveButton.setTooltip ("Save the current sound to a file");
    loadButton.setTooltip ("Load a sound from a file");
    content.addAndMakeVisible (saveButton);
    content.addAndMakeVisible (loadButton);

    // Tooltipit päälle/pois (M-34). Valinta on käyttäjän asetus, ei presetin osa.
    juce::PropertiesFile::Options options;
    options.applicationName     = "Avaruusradio";
    options.filenameSuffix      = ".settings";
    options.folderName          = "Avaruusradio";
    options.osxLibrarySubFolder = "Application Support";
    settings.setStorageParameters (options);
    deletedPresets.addLines (settings.getUserSettings()->getValue ("deletedPresets"));
    deletedPresets.removeEmptyStrings();
    fillPresetMenu();

    tipsButton.setTooltip ("How much the plugin guides you. FULL = tips like this one, dimmed parts and highlights. "
                           "SUBTLE = dimmed parts and highlights, no tips. OFF = a plain panel. Click to change.");
    tipsButton.onClick = [this] { setHintsLevel (Hints::level == Hints::full ? Hints::subtle
                                               : Hints::level == Hints::subtle ? Hints::off : Hints::full); };
    content.addAndMakeVisible (tipsButton);

    // Help-tila: ? avaa selitysruudut pääsivun paneelien päälle; klikkaus sulkee.
    helpButton.setClickingTogglesState (true);
    helpButton.setTooltip ("Help: a short explanation on top of every panel. Click anywhere to close.");
    helpButton.onClick = [this]
    {
        if (helpButton.getToggleState())
            mainTabButton.setToggleState (true, juce::sendNotificationSync);   // radioryhmä + showTab
        mainPanel.setHelpVisible (helpButton.getToggleState());
    };
    mainPanel.onHelpClosed = [this] { helpButton.setToggleState (false, juce::dontSendNotification); };
    content.addAndMakeVisible (helpButton);
    {
        // v1:n asetus showTooltips (pois -> SUBTLE) on uuden asetuksen oletus.
        auto* user = settings.getUserSettings();
        const int fallback = user->getBoolValue ("showTooltips", true) ? Hints::full : Hints::subtle;
        setHintsLevel (user->getIntValue ("hintsLevel", fallback));
    }


    limitLabel.setText ("LIMIT", juce::dontSendNotification);
    limitLabel.setFont (juce::FontOptions (11.0f).withKerningFactor (0.12f));
    limitLabel.setJustificationType (juce::Justification::centredRight);
    content.addAndMakeVisible (limitLabel);
    content.addAndMakeVisible (limitLed);
    const juce::String limitTip ("Lights when the safety limiter reduces the level (output is always kept below -1 dBFS). "
                                 "Often lit? Lower Volume or the Osc / Logic / DAC levels.");
    limitLabel.setTooltip (limitTip);
    limitLed.setTooltip (limitTip);
    presetBox.setTooltip ("Factory sounds. Loading one fades the sound out and back in.");
    mainTabButton.setTooltip ("The main panel");
    allTabButton.setTooltip ("All parameters as a plain list");

    // Välilehdet: radio-ryhmä = vain yksi kerrallaan valittuna.
    mixerTabButton.setTooltip ("Mixer: a level for each oscillator (after Tap)");
    for (auto* tab : { &mainTabButton, &mixerTabButton, &flowTabButton, &guideTabButton, &allTabButton })
    {
        tab->setClickingTogglesState (true);
        tab->setRadioGroupId (1);
        setButtonKind (*tab, "tab");
        content.addAndMakeVisible (tab);
    }
    mainTabButton.onClick = [this] { showTab (Tab::main); };
    mixerTabButton.onClick = [this] { showTab (Tab::mixer); };
    flowTabButton.onClick = [this] { showTab (Tab::flow); };
    allTabButton.onClick  = [this] { showTab (Tab::all); };
    flowTabButton.setTooltip ("Signal flow: how the parts connect");
    guideTabButton.onClick = [this] { showTab (Tab::guide); };
    guideTabButton.setTooltip ("Tips, and what to do when something sounds wrong");

    content.addAndMakeVisible (mainPanel);
    content.addChildComponent (genericEditor);   // piilossa, kunnes ALL valitaan
    content.addChildComponent (flowDiagram);
    content.addChildComponent (mixerPage);
    content.addChildComponent (guidePage);
    mainTabButton.setToggleState (true, juce::dontSendNotification);

    // --- Koko ja skaalaus -------------------------------------------------------------
    setResizable (true, true);
    if (auto* sizeLimits = getConstrainer())
    {
        sizeLimits->setFixedAspectRatio (static_cast<double> (UiTheme::baseWidth) / UiTheme::baseHeight);
        sizeLimits->setSizeLimits (UiTheme::baseWidth * 3 / 4, UiTheme::baseHeight * 3 / 4,
                                   UiTheme::baseWidth * 2, UiTheme::baseHeight * 2);
    }
    setSize (UiTheme::baseWidth, UiTheme::baseHeight);

    // Käyttäjän teema (asetus, ei presetti).
    UiTheme::setTheme (settings.getUserSettings()->getValue ("theme", "RADIO"));
    refreshTheme();

    startTimerHz (15);
}

void AvaruusradioEditor::refreshTheme()
{
    shownThemeGeneration = UiTheme::generation;
    lookAndFeel.applyTheme();
    recolourTree (content);
    guidePage.fill();
    sendLookAndFeelChange();
    repaint();
}

void AvaruusradioEditor::showThemeMenu()
{
    juce::PopupMenu menu;
    for (const auto& name : UiTheme::themeNames())
        menu.addItem (name, true, name == UiTheme::themeName, [this, name]
        {
            UiTheme::setTheme (name);
            if (auto* user = settings.getUserSettings())
                user->setValue ("theme", name);
            refreshTheme();
        });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&themeButton));
}

AvaruusradioEditor::~AvaruusradioEditor()
{
    // LookAndFeel pitää irrottaa ennen kuin se tuhoutuu (jäsenmuuttuja).
    setLookAndFeel (nullptr);
}

void AvaruusradioEditor::paint (juce::Graphics& g)
{
    g.fillAll (UiTheme::background);
}

void AvaruusradioEditor::resized()
{
    // Sisältö piirretään aina perusmitoissa ja skaalataan ikkunaan.
    const float scale = static_cast<float> (getWidth()) / static_cast<float> (UiTheme::baseWidth);
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, UiTheme::baseWidth, UiTheme::baseHeight);
    layoutContent();
}

void AvaruusradioEditor::layoutContent()
{
    using namespace UiTheme;

    auto area = content.getLocalBounds().reduced (padding);

    // Yläpalkki
    auto header = area.removeFromTop (headerHeight);
    // Nimi ja versio ylhäällä, satunnainen alaotsikko niiden alla (I-109).
    auto name = header.removeFromLeft (252);
    taglineLabel.setBounds (name.removeFromBottom (11));
    titleLabel.setBounds (name.removeFromLeft (168));
    versionLabel.setBounds (name.removeFromLeft (60).withTrimmedBottom (1));
    header.removeFromLeft (8);
   #if AVARUUSRADIO_DEV_TOOLS
    presetBox.setBounds (header.removeFromLeft (200).reduced (0, 3));
   #else
    presetBox.setBounds (header.removeFromLeft (270).reduced (0, 3));
   #endif
    header.removeFromLeft (4);
    presetStep.setBounds (header.removeFromLeft (40).reduced (0, 4));
   #if AVARUUSRADIO_DEV_TOOLS
    header.removeFromLeft (4);
    deleteButton.setBounds (header.removeFromLeft (52).reduced (0, 4));
    deleteMenuButton.setBounds (header.removeFromLeft (20).reduced (0, 4));
   #endif
    header.removeFromLeft (8);
    saveButton.setBounds (header.removeFromLeft (48).reduced (0, 4));
    header.removeFromLeft (4);
    loadButton.setBounds (header.removeFromLeft (48).reduced (0, 4));
    header.removeFromLeft (4);
    tipsButton.setBounds (header.removeFromLeft (88).reduced (0, 4));
    header.removeFromLeft (4);
    helpButton.setBounds (header.removeFromLeft (26).reduced (0, 4));
    header.removeFromLeft (4);
    themeButton.setBounds (header.removeFromLeft (52).reduced (0, 4));

    allTabButton.setBounds (header.removeFromRight (56).reduced (0, 4));
    guideTabButton.setBounds (header.removeFromRight (60).reduced (0, 4));
    flowTabButton.setBounds (header.removeFromRight (56).reduced (0, 4));
    mixerTabButton.setBounds (header.removeFromRight (60).reduced (0, 4));
    mainTabButton.setBounds (header.removeFromRight (56).reduced (0, 4));
    header.removeFromRight (12);
    limitLed.setBounds (header.removeFromRight (12).withSizeKeepingCentre (10, 10));
    header.removeFromRight (6);
    limitLabel.setBounds (header.removeFromRight (50));

    area.removeFromTop (gap);

    mainPanel.setBounds (area);
    mixerPage.setBounds (area);
    genericEditor.setBounds (area);
    flowDiagram.setBounds (area);
    guidePage.setBounds (area);
}

juce::File AvaruusradioEditor::getPresetFolder()
{
   #if JUCE_DEBUG
    // Kehitysvaiheessa repon presets/-kansio (tämän lähdetiedoston sijainnista
    // laskettuna): kehittäjän esimerkit päätyvät suoraan versionhallintaan.
    auto folder = juce::File (__FILE__).getParentDirectory().getParentDirectory().getChildFile ("presets");
   #else
    auto folder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                      .getChildFile ("Avaruusradio").getChildFile ("Presets");
   #endif
    folder.createDirectory();
    return folder;
}

void AvaruusradioEditor::savePresetFile()
{
    // Dialogi on asynkroninen: tulos tulee lambdaan, kun käyttäjä on valinnut.
    fileChooser = std::make_unique<juce::FileChooser> ("Save sound", getPresetFolder().getChildFile ("my_sound.avr"), "*.avr");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;   // peruttu

        file = file.withFileExtension ("avr");
        processorRef.userPresetName = file.getFileNameWithoutExtension();   // nimi valikkoon
        if (auto xml = processorRef.createStateXml (false))   // kirjanmerkit eivät kuulu presettiin (I-020)
            xml->writeTo (file);   // tavallista XML-tekstiä
    });
}

void AvaruusradioEditor::loadPresetFile()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Load sound", getPresetFolder(), "*.avr");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& chooser)
    {
        const auto file = chooser.getResult();
        if (! file.existsAsFile())
            return;

        if (auto xml = juce::XmlDocument::parse (file))
        {
            if (processorRef.applyStateXml (*xml))
                processorRef.userPresetName = file.getFileNameWithoutExtension();   // nimi valikkoon
            else
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Load sound",
                                                        "This file is not an Avaruusradio sound.");
        }
    });
}

void AvaruusradioEditor::showTab (Tab tab)
{
    mainPanel.setVisible (tab == Tab::main);
    mixerPage.setVisible (tab == Tab::mixer);
    flowDiagram.setVisible (tab == Tab::flow);
    guidePage.setVisible (tab == Tab::guide);
    genericEditor.setVisible (tab == Tab::all);
}

void AvaruusradioEditor::timerCallback()
{
    // Teema vaihdettu toisessa ikkunassa (värit ovat yhteiset): tämä mukaan.
    if (shownThemeGeneration != UiTheme::generation)
        refreshTheme();

    // LIMIT-LED: syttyy, kun limitteri on rajoittanut edellisen luvun jälkeen.
    // Kirkkaus kasvaa rajoituksen määrän mukaan (6 dB = täysi), ja LED
    // himmenee hitaasti, jotta lyhytkin rajoitus ehtii näkyä.
    const float minGain = processorRef.uiMeters.takeLimiterMinGain();
    const float reductionDb = -juce::Decibels::gainToDecibels (minGain, -60.0f);
    const float target = juce::jlimit (0.0f, 1.0f, reductionDb / 6.0f);
    limitBrightness = juce::jmax (target, limitBrightness * 0.8f);
    limitLed.setBrightness (limitBrightness);

    // Presettivalikko: käyttäjän soundin nimi (SAVE/LOAD), muuten tehdaspresetti.
    // Seuraa myös, jos presetti vaihtuu muualta (esim. DAW:sta).
    if (processorRef.userPresetName.isNotEmpty())
    {
        if (presetBox.getText() != processorRef.userPresetName)
            presetBox.setText (processorRef.userPresetName, juce::dontSendNotification);
    }
    else
    {
        const int id = processorRef.getCurrentProgram() + 1;
        if (presetBox.indexOfItemId (id) >= 0)
        {
            if (presetBox.getSelectedId() != id)
                presetBox.setSelectedId (id, juce::dontSendNotification);
        }
        else if (const auto name = processorRef.getProgramName (id - 1); presetBox.getText() != name)
            presetBox.setText (name, juce::dontSendNotification);   // poistettu valikosta, mutta soi vielä
    }
}

// Presettivalikko ryhmittäin (v4.1): INIT ylimpänä, sitten alavalikko jokaiselle ryhmälle.
// Kehitysversiossa poistetuiksi merkityt jäävät pois. ComboBoxin id = presetin numero + 1.
void AvaruusradioEditor::fillPresetMenu()
{
    const int selected = processorRef.getCurrentProgram() + 1;
    presetBox.clear (juce::dontSendNotification);
    auto* menu = presetBox.getRootMenu();
    menu->addItem (1, processorRef.getProgramName (0));
    menu->addSeparator();

    juce::StringArray categories;
    for (int i = 1; i < processorRef.getNumPrograms(); ++i)
        categories.addIfNotAlreadyThere (processorRef.getProgramCategory (i));
    for (const auto& category : categories)
    {
        juce::PopupMenu group;
        int count = 0;
        for (int i = 1; i < processorRef.getNumPrograms(); ++i)
        {
            if (processorRef.getProgramCategory (i) != category || deletedPresets.contains (processorRef.getProgramName (i)))
                continue;
            group.addItem (i + 1, processorRef.getProgramName (i));
            if (++count % 30 == 0)
                group.addColumnBreak();
        }
        if (count > 0)
            menu->addSubMenu (category + "  (" + juce::String (count) + ")", group);
    }
    presetBox.setSelectedId (selected, juce::dontSendNotification);
}

#if AVARUUSRADIO_DEV_TOOLS
// Kehitysversion karsinta: poistettu preset katoaa valikosta ja seuraava latautuu.
// Lista on käyttäjän asetuksissa ja tekstitiedostona, josta se viedään julkaisuun.
void AvaruusradioEditor::deleteCurrentPreset()
{
    const int index = processorRef.getCurrentProgram();
    if (index <= 0 || processorRef.userPresetName.isNotEmpty())
        return;   // INIT ja käyttäjän omat tiedostot eivät ole tehdaspresettejä

    const auto name = processorRef.getProgramName (index);
    const int position = presetBox.indexOfItemId (index + 1);
    if (position < 0 || deletedPresets.contains (name))
        return;
    deletedPresets.add (name);
    fillPresetMenu();
    storeDeletedPresets();
    // Samalla paikalla on nyt seuraava preset (viimeisen jälkeen edellinen).
    presetBox.setSelectedItemIndex (juce::jmin (position, presetBox.getNumItems() - 1), juce::sendNotificationSync);
}

void AvaruusradioEditor::restorePreset (const juce::String& name)
{
    deletedPresets.removeString (name);
    fillPresetMenu();
    storeDeletedPresets();
    for (int i = 0; i < processorRef.getNumPrograms(); ++i)
        if (processorRef.getProgramName (i) == name)
            presetBox.setSelectedId (i + 1, juce::sendNotificationSync);
}

void AvaruusradioEditor::showDeleteMenu()
{
    juce::PopupMenu menu;
    const bool any = ! deletedPresets.isEmpty();
    menu.addSectionHeader (juce::String (presetBox.getNumItems() - 1) + " kept, " + juce::String (deletedPresets.size()) + " deleted");
    menu.addItem (any ? "Undo: " + deletedPresets[deletedPresets.size() - 1] : juce::String ("Undo"), any, false,
                  [this] { restorePreset (deletedPresets[deletedPresets.size() - 1]); });
    juce::PopupMenu all;
    for (const auto& name : deletedPresets)
        all.addItem (name, [this, name] { restorePreset (name); });
    menu.addSubMenu ("Restore one", all, any);
    menu.addItem ("Restore all", any, false, [this]
    {
        deletedPresets.clear();
        fillPresetMenu();
        storeDeletedPresets();
    });
    menu.addSeparator();
    menu.addItem ("Copy the list of deleted presets", any, false,
                  [this] { juce::SystemClipboard::copyTextToClipboard (deletedPresets.joinIntoString ("\n")); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&deleteMenuButton));
}

void AvaruusradioEditor::storeDeletedPresets()
{
    if (auto* user = settings.getUserSettings())
    {
        user->setValue ("deletedPresets", deletedPresets.joinIntoString ("\n"));
        settings.saveIfNeeded();
    }
    const auto folder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Avaruusradio");
    if (folder.createDirectory().wasOk())
        folder.getChildFile ("deleted-presets.txt").replaceWithText (deletedPresets.joinIntoString ("\n") + "\n");
}
#endif

void AvaruusradioEditor::setHintsLevel (int level)
{
    Hints::level = juce::jlimit (0, 2, level);
    const bool tooltips = Hints::level == Hints::full;
    if (tooltips && tooltipWindow == nullptr)
        tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 600);
    else if (! tooltips)
        tooltipWindow.reset();

    tipsButton.setButtonText (Hints::level == Hints::full ? "HINTS FULL" : Hints::level == Hints::subtle ? "HINTS SUBTLE" : "HINTS OFF");
    tipsButton.setToggleState (Hints::level != Hints::off, juce::dontSendNotification);

    if (auto* user = settings.getUserSettings())
        user->setValue ("hintsLevel", Hints::level);
}
