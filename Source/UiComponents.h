#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

#include "Parameters.h"
#include "UiTheme.h"

using APVTS = juce::AudioProcessorValueTreeState;

// -----------------------------------------------------------------------------
// Käyttöliittymän palikat (v3-mockupin tyyli).
//
// C++/JUCE-huomio: LookAndFeel on JUCEn "teema-olio": se päättää, miten
// vakiokomponentit (Slider, Button, ComboBox) piirretään. Perimällä
// LookAndFeel_V4:n ja ylikirjoittamalla piirtofunktiot saadaan oma ulkoasu
// ilman, että jokaista komponenttia tarvitsee kirjoittaa itse.
// -----------------------------------------------------------------------------
class AvaruusLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AvaruusLookAndFeel();

    // v4.1: vakiokomponenttien värit teemasta (kutsutaan uudelleen, kun teema vaihtuu).
    void applyTheme();

    // v4.1: välilehdet näyttävät välilehdiltä (alleviivaus, ei kehystä) ja erottuvat
    // kytkimistä. Painikkeen laji annetaan ominaisuutena "kind": "tab", "mode", "solo", "mute".
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool isMouseOverButton, bool isButtonDown) override;

    // Pyöröpotentiometri: musta nuppi, vaalea osoitin, arvorengas.
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    // Painikkeet (välilehdet, kytkimet): ohut reunus, valittuna tumma tausta.
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;

    // Ryhmitellyt valikot (I-090): kohteen väri (PopupMenu::Item::colour) tulkitaan
    // ryhmän taustasävyksi, teksti piirretään tavallisella värillä.
    // v4.1: matalissa laatikoissa (MOD FROM / TO) pienempi teksti ja nuoli, jotta pitkätkin
    // nimet ("DRIFT CHARACTER") mahtuvat.
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                            bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>& area,
                                     const juce::String& sectionName) override;
};

// -----------------------------------------------------------------------------
// Hints (v2, I-023): kuinka paljon käyttöliittymä opastaa. Käyttäjän asetus
// (editori tallentaa), yhteinen kaikille komponenteille; vain UI-säie käyttää.
//   OFF    = ei tooltipejä, ei himmennyksiä eikä hiiren alla syttyviä korostuksia
//   SUBTLE = himmennykset ja korostukset, ei tooltipejä
//   FULL   = kaikki (oletus)
// -----------------------------------------------------------------------------
namespace Hints
{
    enum Level { off = 0, subtle = 1, full = 2 };
    inline int level = full;

    // Himmennyksen läpinäkyvyys: OFF-tasolla ei himmennetä.
    inline float dimAlpha (float dimmed = 0.45f) { return level == off ? 1.0f : dimmed; }
    inline bool highlightsOn() { return level != off; }
}

// -----------------------------------------------------------------------------
// Paneeli: pyöristetty laatikko, otsikko vasemmassa yläkulmassa.
// -----------------------------------------------------------------------------
class Panel : public juce::Component,
              public juce::SettableTooltipClient
{
public:
    explicit Panel (juce::String titleText, juce::String subtitleText = {});
    const juce::String& getTitle() const { return title; }   // help-tila (paneelin nimi)
    void setTitleText (const juce::String& newTitle) { title = newTitle; repaint(); }   // v4
    // v4.1: ryhmän tunnusväri otsikon edessä (osoitin teeman väriin, jotta teema voi vaihtua).
    void setZone (const juce::Colour* zoneColour) { zone = zoneColour; repaint(); }

    void paint (juce::Graphics&) override;

    // Himmennys, kun paneelilla ei ole reittiä kuuluvaan ääneen (I-023).
    // Ohjaimet toimivat edelleen; reason näkyy vihjetekstinä.
    void setInactive (bool shouldBeInactive, const juce::String& reason = {});

    // Alue otsikon alapuolella, johon sisältö asetellaan.
    juce::Rectangle<int> getContentArea() const;

    // v3: kehyksetön alipaneeli (esim. MOD 1 / MOD 2 yhteisessä MOD-paneelissa, ENV 1–4
    // välilehtinä). Piirtää vain otsikon (jos sellainen on); sisältöalue kuten tavallisessa.
    // Hiiren klikkaukset menevät läpi tyhjistä kohdista (alla olevat painikkeet toimivat).
    void setFrameless (bool shouldBeFrameless);

    static constexpr int titleHeight = 18;
    static constexpr int innerPadding = 12;

private:
    juce::String title, subtitle;
    const juce::Colour* zone = nullptr;
    bool frameless = false;
};

// v4.1: painikkeen laji (ks. AvaruusLookAndFeel::drawButtonText) ja välilehden merkkipiste,
// joka kertoo, että piilossa olevalla välilehdellä on jotain päällä.
void setButtonKind (juce::Button& button, const char* kind);
void setTabDot (juce::Button& button, bool on);

// v4.1 (I-012): päivittää komponenttiin ja sen lapsiin asetetut värit uuteen teemaan.
void recolourTree (juce::Component& root);

// -----------------------------------------------------------------------------
// LED: pieni pyöreä valo. Kirkkaus 0..1 asetetaan ulkopuolelta (esim.
// skannauskohta tai äänisäikeen tila).
// -----------------------------------------------------------------------------
class Led : public juce::Component,
            public juce::SettableTooltipClient
{
public:
    void setBrightness (float newBrightness);
    void paint (juce::Graphics&) override;

private:
    float brightness = 0.0f;
};

// -----------------------------------------------------------------------------
// XyScope: pieni X/Y-näyttö (mockupin vihreät näytöt). Pisteet lisätään
// ajastimesta; vanhat pisteet haalistuvat jälkiviivaksi. Käyttö: Driftin
// kiertorata (I-031) – näyttää, mitä "kaaos" tarkoittaa.
// -----------------------------------------------------------------------------
class XyScope final : public juce::Component,
                      public juce::SettableTooltipClient
{
public:
    XyScope();

    // x, y = -1..+1. Lisää pisteen jälkiviivaan ja piirtää uudelleen.
    void push (float x, float y);
    void paint (juce::Graphics&) override;

private:
    static constexpr int historyLength = 180;   // n. 12 s 15 Hz:llä
    std::array<juce::Point<float>, historyLength> history {};
    int writeIndex = 0;
    int count = 0;
};

// -----------------------------------------------------------------------------
// WaveDisplay: yksi jakso WAVE 1/2 -lohkon aaltomuodosta (v2, I-075).
// Piirtää "live"-muodon kirkkaana; jos se poikkeaa asetetusta (modulaatio),
// asetettu muoto näkyy himmeänä taustalla.
// -----------------------------------------------------------------------------
class WaveDisplay final : public juce::Component,
                          public juce::SettableTooltipClient
{
public:
    // Shape 0..1, Skew -1..1. Piirtää uudelleen vain, jos jokin muuttui.
    void setShapes (float setShape, float setSkew, float liveShape, float liveSkew);
    void paint (juce::Graphics&) override;

private:
    float shapeSet = -1.0f, skewSet = 0.0f, shapeLive = -1.0f, skewLive = 0.0f;
};

// -----------------------------------------------------------------------------
// CellRow: AUTOMATA-solut (v2, M-44). Elävät solut palavat; Tap 1 on kehystetty
// oranssilla, Tap 2 (ENV 2:n oma solu, I-098) sinisellä. Vasen klikkaus valitsee
// Tap 1:n (onCellClicked), oikea Tap 2:n (onCellRightClicked).
// -----------------------------------------------------------------------------
class CellRow final : public juce::Component,
                      public juce::SettableTooltipClient
{
public:
    std::function<void (int)> onCellClicked;        // solun indeksi 0..numCells-1
    std::function<void (int)> onCellRightClicked;   // sama, oikea hiiren nappi
    // tap2Cell = -1: Tap 2:ta ei näytetä (LINK tai ei käytössä).
    void setState (int cells, int tapCell, int tap2Cell, bool flash);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    static constexpr int numCells = 16;

private:
    int cellBits = 0, tap = 7, tap2 = -1;
    bool tapFlash = false;
};

// -----------------------------------------------------------------------------
// LevelMeter: ohut vaakapalkki (VU-mittari, I-038). Taso dB-asteikolla
// -48…0 dB; nousee heti, laskee rauhallisesti (n. 24 dB/s) ja huipun pito.
// -----------------------------------------------------------------------------
class LevelMeter final : public juce::Component,
                         public juce::SettableTooltipClient
{
public:
    // peak = lineaarinen huippu (1.0 = täysi kantti); dt = aika edellisestä kutsusta.
    void update (float peak, float dtSeconds);
    void paint (juce::Graphics&) override;

private:
    float levelDb = -100.0f;
    float holdDb = -100.0f;
    float holdTime = 0.0f;
};

// -----------------------------------------------------------------------------
// Knob: nuppi + arvo (meripihka) + nimi, kytkettynä parametriin.
// Tuplaklikkaus palauttaa oletusarvon. Testikorostettu nuppi (DevTestFocus.h)
// saa meripihkaisen kehyksen.
// -----------------------------------------------------------------------------
// I-047: portin elävä totuustaulu. Toimii myös äänitaajuuksilla, joilla LEDit vain palaisivat.
class GateTable final : public juce::Component, public juce::SettableTooltipClient
{
public:
    void update (int newType, const std::array<std::atomic<std::uint32_t>, 4>& counters);
    void paint (juce::Graphics&) override;
private:
    std::array<std::uint32_t, 4> previous {};
    std::array<float, 4> share {};
    int type = 0;
};

class Knob final : public juce::Component
{
public:
    // showUnit = false: arvo ilman yksikköä (ahtaisiin paikkoihin, esim. "1.22").
    Knob (APVTS& state, Param param, juce::String displayName, int diameter, bool showUnit = true);

    void resized() override;
    void paint (juce::Graphics&) override;

    // Päivittää arvotekstin (kutsutaan ajastimesta: teksti voi riippua muista
    // parametreista, esim. taajuusnupin LO/HI-alueesta).
    void refreshValueText();

    // Himmennys, kun nupilla ei ole vaikutusta kuuluvaan ääneen (I-023).
    void setInactive (bool shouldBeInactive, const juce::String& reason = {});

    // Roolin näyttäminen (I-034): renkaan väri ja nimi (esim. "OSC 1 LFO").
    void setRole (juce::Colour ringColour, const juce::String& name);

    // false = arvoteksti piilossa (esim. Tap: LEDit näyttävät kohdan).
    void setValueVisible (bool shouldShow);

    // Modulaatio (v2): moduloitu asento 0–1 (vihreä kaari nupin asennosta
    // tähän + piste). Negatiivinen = ei modulaatiota.
    void setModulation (float modulatedNormalised);

    // I-024: taajuuskaista asentoina 0–1 (negatiivinen = ei kaistaa).
    void setBand (float low, float high);

    int getDialSize() const        { return knobSize; }
    bool hasInfoRow() const        { return hasInfo; }
    int getPreferredWidth() const  { return juce::jmax (knobSize + 8, 58); }
    int getPreferredHeight() const { return knobSize + 30 + (hasInfo ? 12 : 0); }

    // Lisätietorivi nimen alla (esim. valitun oskillaattorin taajuus).
    // Ensimmäinen kutsu varaa rivin asetteluun.
    void setInfoText (const juce::String& text);

    // v3: nimi voi vaihtua (moodikohtaiset nupit: envelopejen ja LFO:jen Mode).
    void setDisplayName (const juce::String& name);

private:
    juce::RangedAudioParameter& parameter;
    juce::Slider slider;
    juce::Label valueLabel, nameLabel, infoLabel;
    bool hasInfo = false;
    juce::String helpText;   // vihjeteksti (ParamHelp.h)
    std::unique_ptr<APVTS::SliderAttachment> attachment;
    int knobSize;
    bool isFocused;
    bool showUnit;
};

// -----------------------------------------------------------------------------
// ChoiceSwitch: painikerivi valintaparametrille (esim. GATE | DRONE).
// Valittu painike on tumma. Painikkeiden nimet tulevat annettuna listana.
// -----------------------------------------------------------------------------
class ChoiceSwitch final : public juce::Component
{
public:
    ChoiceSwitch (APVTS& state, Param param, juce::StringArray optionNames);

    void resized() override;

    // true = vaihtoehdot allekkain (esim. LO/HI oskillaattorissa).
    void setVertical (bool shouldBeVertical) { vertical = shouldBeVertical; resized(); }

    // v3 (I-100): modulaation hetkellinen valinta (vihreä kehys), -1 = ei modulaatiota.
    void setLiveIndex (int index);
    void paintOverChildren (juce::Graphics&) override;

private:
    void update (float normalisedValue);
    bool vertical = false;
    int liveIndex = -1, selectedIndex = 0;

    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    int numOptions;
};

// -----------------------------------------------------------------------------
// ChoiceCycleButton: yksi pieni painike, joka näyttää valinnan nimen ja
// klikkaus vaihtaa seuraavaan (esim. SQR -> W1 -> W2 -> SQR). Tiivis
// vaihtoehto ChoiceSwitchille, kun tilaa on vähän. Valinta 0 näytetään
// "pois"-asennossa, muut korostettuina.
// -----------------------------------------------------------------------------
class ChoiceCycleButton final : public juce::TextButton
{
public:
    ChoiceCycleButton (APVTS& state, Param param, juce::StringArray optionNames);

private:
    void update (float normalisedValue);

    juce::StringArray names;
    int selected = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// -----------------------------------------------------------------------------
// StepButtons: pienet < > -napit valikon viereen (I-094). Selaa valikon
// vaihtoehtoja yksi kerrallaan avaamatta listaa ja kiertää ympäri, jotta
// vaihtoehtoja voi kokeilla nopeasti kuunnellen. Valinta lähetetään kuten
// käyttäjä olisi valinnut sen listasta (onChange -> parametri / preset).
// -----------------------------------------------------------------------------
class StepButtons final : public juce::Component
{
public:
    explicit StepButtons (juce::ComboBox& box, const juce::String& what);

    void resized() override;

private:
    void step (int direction);

    juce::ComboBox& comboBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
};

// -----------------------------------------------------------------------------
// LedToggle: klikattava LED + pieni nimi alla (skannausjoukon valinta).
// ON = oranssi reuna, täyttö kirkkauden mukaan (skannauskohta);
// OFF = ontto harmaa rengas (mockupin mukaan).
// -----------------------------------------------------------------------------
class LedToggle final : public juce::Button
{
public:
    LedToggle (APVTS& state, Param param, juce::String shortName);

    void setScanBrightness (float newBrightness);

    // true = kohta on valittu, mutta moottori ohittaa sen (esim. infraääni-
    // oskillaattori Tapissa). Piirretään katkoviivaisena; tooltip kertoo syyn.
    void setUnavailable (bool shouldBeUnavailable, const juce::String& reason = {});

    // Tilaviesti vihjetekstin alkuun (tyhjä = pelkkä selitys).
    void setStatusText (const juce::String& status);

    void paintButton (juce::Graphics&, bool isMouseOver, bool isDown) override;

private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
    float scanBrightness = 0.0f;
    bool unavailable = false;
    juce::String helpText;
};

// -----------------------------------------------------------------------------
// LockToggle (v3, I-091): pieni lukkokuvake, kytketty OFF/ON-parametriin.
// Lukittuna kuvake on suljettu ja meripihkainen, auki ollessaan haalea.
// -----------------------------------------------------------------------------
class LockToggle final : public juce::Button
{
public:
    LockToggle (APVTS& state, Param param);
    void paintButton (juce::Graphics&, bool isMouseOver, bool isDown) override;

private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// -----------------------------------------------------------------------------
// StepSliders (v3, I-105): STEPS-sekvensserin 8 askelta pieninä pystypalkkeina.
// Vetäminen asettaa arvon (-100..100 %), tuplaklikkaus nollaa. Nykyinen askel
// korostetaan, Lengthin ulkopuoliset askeleet himmennetään.
// -----------------------------------------------------------------------------
class StepSliders final : public juce::Component,
                          public juce::SettableTooltipClient
{
public:
    StepSliders (APVTS& state, std::array<Param, 8> stepParams);
    ~StepSliders() override;

    void setState (int currentStep, int length);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    int stepAt (float x) const;
    void setFromMouse (const juce::MouseEvent&);

    APVTS& apvts;
    std::array<juce::RangedAudioParameter*, 8> params {};
    int current = 0, length = 8, dragging = -1;
    std::array<float, 8> lastValues {};
};

// -----------------------------------------------------------------------------
// MorphPad (v3 build 2, M-49): XY-alusta. Vetäminen asettaa Morph X / Y -parametrit.
// Kulmat A (vasen ala), B (oikea ala), C (vasen ylä), D (oikea ylä); tallennettu
// kulma täytettynä. Rengas = nuppien asento, täytetty piste = todellinen
// (Glide + modulaatio) asento.
// -----------------------------------------------------------------------------
class MorphPad final : public juce::Component,
                       public juce::SettableTooltipClient
{
public:
    explicit MorphPad (APVTS& state);
    std::function<bool (int)> isStored;
    void setLive (bool active, float x, float y);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void setFromMouse (const juce::MouseEvent&);
    juce::RangedAudioParameter* paramX = nullptr;
    juce::RangedAudioParameter* paramY = nullptr;
    bool liveActive = false;
    float liveX = 0.0f, liveY = 0.0f, lastX = -1.0f, lastY = -1.0f;
    std::array<bool, 4> lastStored {};
};

// -----------------------------------------------------------------------------
// Skannauksen painot käyttöliittymää varten (sama sääntö kuin moottorissa):
// paikka 0..1 valittujen kohtien yli -> paino jokaiselle kohdalle.
// -----------------------------------------------------------------------------
std::vector<float> computeScanWeights (float position, const std::vector<bool>& selected);
