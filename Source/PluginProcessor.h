#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

#include "Parameters.h"
#include "SafetyChain.h"
#include "AudioEngine.h"
#include "KeyboardReceivers.h"
#include "Presets.h"
#include "Envelope.h"
#include "Lfo.h"
#include "RadioFx.h"   // kirjasto (s2000591/kirjasto): RX-efektit (v4 build 3)

// -----------------------------------------------------------------------------
// AvaruusradioProcessor
//
// Yhteinen stereolähetys tulee äänimoottorista (AudioEngine);
// prosessori lukee parametrit, hoitaa MIDI-gaten ja turvaketjun.
// GATE ja DRONE kuuntelevat sitä suoraan. KEYS avaa viritetyt vastaanottimet.
// Kaksi alinta oktaavia (MIDI 0–23) on varattu laukaisunuoteille, eivätkä ne
// avaa gatea.
// Hiljainen suunnitellusti: Volume = 1,0 antaa huipuksi -12 dBFS (M-33).
// SafetyChain on aina processBlockin viimeinen vaihe.
// -----------------------------------------------------------------------------
class AvaruusradioProcessor final : public juce::AudioProcessor,
                                    private juce::Timer
{
public:
    AvaruusradioProcessor();
    ~AvaruusradioProcessor() override { stopTimer(); }

    // --- Ääni -------------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock; // pidetään double-version ylikuormitus näkyvissä

    // --- Editori ------------------------------------------------------------
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // --- Tiedot -------------------------------------------------------------
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override
    {
        // Host voi kysyä tätä toiselta säikeeltä. Luetaan vain atomiset arvot.
        if (normalisedValues[static_cast<std::size_t> (Param::receiverMode)]->load() < 0.5f)
            return 0.0;
        const float release = normalisedValues[static_cast<std::size_t> (Param::release)]->load();
        return 0.001 * toRealValue (spec (Param::release), release);
    }

    // --- Ohjelmat = tehdaspresetit -------------------------------------------
    // Ensin Presets.h:n kiinteät presetit (indeksit pysyvät), sitten kehittäjän
    // tallennuksista upotetut factory-presets/*.avr aakkosjärjestyksessä.
    int getNumPrograms() override { return static_cast<int> (factoryPresets.size() + embeddedPresets.size()); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    juce::String getProgramCategory (int index) const;
    void changeProgramName (int, const juce::String&) override {}

    // --- Tila (parametrit tallentuvat DAW-projektiin) -----------------------
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Tila XML-muodossa: samaa käyttävät DAW-projekti ja SAVE/LOAD-tiedostot.
    // v3: Morph-snapshotit kuuluvat soundiin (mukana aina); sweet spot -kirjanmerkit
    // kuuluvat projektiin, eivät presettikirjastoon (SAVE jättää ne pois, I-020).
    std::unique_ptr<juce::XmlElement> createStateXml (bool includeBookmarks = true);
    bool applyStateXml (const juce::XmlElement& xml);   // false = ei Avaruusradion tila

    // Tehdaspresetin lataus käyttöliittymästä: latautuu aina, myös jos sama
    // presetti on jo valittuna (toisin kuin hostin setCurrentProgram).
    void loadFactoryPreset (int index);

    // --- Morph (v3 build 2, M-49) ----------------------------------------------------
    // Neljä snapshotia A–D (kulmat). Tallennettu kulma korvaa nuppien arvot siinä kulmassa;
    // tyhjä kulma = nupit sellaisinaan. Ilman snapshotteja Morph ei vaikuta mitään.
    // Kutsutaan viestisäikeestä (UI).
    void storeSnapshot (int corner);                    // nykyiset nupit -> kulma
    void clearSnapshot (int corner);
    bool isSnapshotStored (int corner) const noexcept { return morphStored[static_cast<std::size_t> (corner)].load(); }
    void moveMorphToCorner (int corner);                // X/Y-parametrit kulmaan (Glide liu'uttaa)

    // --- Sweet spot -kirjanmerkit (I-020) ---------------------------------------------
    // 8 paikkaa koko tilalle (kaikki parametrit). Projektin mukana, ei presettikirjastoon.
    static constexpr int numBookmarks = 8;
    int storeBookmark();                                 // palauttaa paikan (vanhin korvataan)
    void recallBookmark (int slot);                      // fade-in kuten presetissä
    void clearBookmark (int slot);
    void bookmarkToCorner (int slot, int corner);        // kirjanmerkki snapshot-kulmaan
    bool isBookmarkUsed (int slot) const;
    juce::String getBookmarkLabel (int slot) const;

    // Solo (kuuntelutyökalu): ei parametri, ei tallennu, ei automaatiota.
    // Soolattu lähde kuuluu vähintään 50 %:n tasolla, muut mykistetään.
    enum SoloSource { soloTap = 0, soloGateA, soloGateB, soloDac, numSoloSources };

    // Feedback A/B: solo ja mute (I-088). Kuuntelutyökalu: ei parametri, ei tallennu.
    // Mute = polku pois; Solo = vain soolatut polut päällä. Mute voittaa Solon.
    std::array<std::atomic<bool>, 2> feedbackSolo {}, feedbackMute {};
    // v4 build 3: MIXER-sivun oskillaattorikohtaiset mute / solo (eivät tallennu, kuten muutkin M/S).
    std::array<std::atomic<bool>, 6> oscMute {}, oscSolo {};
    bool isFeedbackActive (std::size_t k) const noexcept
    {
        const bool anySolo = feedbackSolo[0].load() || feedbackSolo[1].load();
        return ! feedbackMute[k].load() && (! anySolo || feedbackSolo[k].load());
    }

    // FLEX-automaatin STEP- ja SEED-painikkeet: UI asettaa, äänisäie kuittaa.
    void requestFlexStep() noexcept { flexStepRequest.store (true); }
    void requestFlexSeed() noexcept { flexSeedRequest.store (true); }

    // Oskillaattorien RESET-painike (v2 askel 3): UI asettaa, äänisäie kuittaa.
    void requestOscillatorReset() noexcept { oscResetRequest.store (true); }
    std::atomic<bool> oscResetRequest { false };

    // Envelopen käsilaukaisu (TRIG-painike, I-076): UI asettaa, äänisäie kuittaa.
    void triggerEnvelope (int index) noexcept
    {
        if (index >= 0 && index < numEnvelopes)
            envTriggerRequest[static_cast<std::size_t> (index)].store (true);
    }
    std::array<std::atomic<bool>, numSoloSources> solo {};

    // Envelopejen mute (I-108): hiljentää envelopen vaikutuksen (kohde ja MOD-lähde)
    // ilman että asetukset katoavat. Kuuntelutyökalu kuten feedbackin M: ei tallennu.
    std::array<std::atomic<bool>, numEnvelopes> envMute {};

    // Mute (kuuntelutyökalu kuten solo, ei tallennu). Indeksit = SoloSource;
    // Tapille ei ole mute-painiketta (Osc Level hoitaa). Mute voittaa solon.
    std::array<std::atomic<bool>, numSoloSources> mute {};
    bool isAnySolo() const noexcept
    {
        for (const auto& s : solo)
            if (s.load())
                return true;
        return false;
    }

    // Käyttäjän soundin nimi (tallennettu/ladattu tiedosto); tyhjä = tehdaspresetti.
    // Käsitellään viestisäikeessä (UI). Tallentuu myös tilaan.
    juce::String userPresetName;

    // I-109: kaksi arvottua alaotsikkoa otsikkoriville. Arvotaan kerran pluginin latauksessa;
    // ei vaikuta ääneen eikä tallennu.
    const juce::String tagline { randomTagline() };
    static juce::String randomTagline();

    // Upotettu tehdaspreset (.avr BinaryDatana): nimi = tiedostonimi ilman päätettä.
    struct EmbeddedPreset
    {
        juce::String name;
        const char* data = nullptr;
        int size = 0;
        juce::String category;   // ryhmä presettivalikossa (v4.1)
    };
    std::vector<EmbeddedPreset> embeddedPresets;   // täytetään konstruktorissa (ei äänisäikeessä)

    // Kaikki parametrit; geneerinen editori rakentaa käyttöliittymän tästä.
    juce::AudioProcessorValueTreeState apvts;

    // -------------------------------------------------------------------------
    // Äänisäikeen tila käyttöliittymän LEDeille. Äänisäie kirjoittaa kerran
    // lohkossa, UI-säie lukee ajastimella. std::atomic = turvallinen kahden
    // säikeen välillä ilman lukkoa (ei koskaan pysäytä äänisäiettä).
    // -------------------------------------------------------------------------
    struct UiMeters
    {
        std::atomic<float> gate { 0.0f };          // 0..1 (NOTE-LED)
        std::atomic<float> driftX { 0.0f };        // -1..+1
        std::atomic<float> driftY { 0.0f };
        std::atomic<int> registerBits { 0 };       // 8 bittiä
        std::atomic<float> limiterMinGain { 1.0f }; // pienin vahvistus edellisen UI-luvun jälkeen

        // Oskillaattorit: todellinen taajuus (FM:n jälkeen) ja kantin tila (bitti i = osc i+1 ylhäällä).
        std::array<std::atomic<float>, numOscillators> oscFrequency {};
        std::atomic<int> oscHighBits { 0 };

        // v4.1: taajuuden vaihteluväli edellisen UI-luvun jälkeen (I-024) ja porttien
        // tuloyhdistelmien laskurit 00, 01, 10, 11 (I-047).
        static constexpr float noLow = 1.0e9f;
        std::array<std::atomic<float>, numOscillators> oscBandLow { noLow, noLow, noLow, noLow, noLow, noLow };
        std::array<std::atomic<float>, numOscillators> oscBandHigh {};
        std::array<std::array<std::atomic<std::uint32_t>, 4>, 2> gateCombos {};

        // Rekisterin kellon reunojen kokonaismäärä (UI laskee taajuuden, I-039).
        std::atomic<std::uint32_t> registerClockEdges { 0 };

        // Porttien A/B lähdön nousevien reunojen kokonaismäärä (UI laskee taajuuden).
        std::array<std::atomic<std::uint32_t>, 2> gateEdges {};

        // Tuner-filtterin vaikutus tasoon dB:nä (< 0 = leikkaa).
        std::atomic<float> tunerGainDb { 0.0f };

        // Modulaatiopaikkojen (MOD 1/2) pehmennetty lähdearvo (-1..1) paneelien LEDeille
        // ja moduloitujen nuppien renkaille.
        std::array<std::atomic<float>, numModSlots> modValue {};

        // Skannauskohtien todelliset paikat (I-089): Tap, FB A Src/Dst, FB B Src/Dst.
        std::array<std::atomic<float>, 5> scanPosition {};

        // FLEX-automaatti: solut (bitti i = solu i+1) ja triggerien kokonaismäärä (LED).
        std::atomic<int> flexCells { 0 };
        std::atomic<std::uint32_t> flexTriggers { 0 };
        std::atomic<int> trigStep { -1 };   // v4: EUCLIDin nykyinen askel (UI-korostus), -1 = ei

        // Envelopejen taso 0..1 (paneelien LEDit ja moduloitujen nuppien renkaat).
        std::array<std::atomic<float>, numEnvelopes> envValue {};

        // LFO:t (v3): X/Y-lähdöt, STEPS-askel ja kierrosten/askelten laskuri (LED-välähdys).
        std::array<std::atomic<float>, numLfos> lfoX {}, lfoY {};
        std::array<std::atomic<int>, numLfos> lfoStep {};
        std::array<std::atomic<std::uint32_t>, numLfos> lfoTriggers {};

        // Morph (build 2): onko aktiivinen, asento (pehmennetty) ja morphatut perusarvot.
        std::atomic<bool> morphActive { false };
        std::atomic<float> morphX { 0.0f }, morphY { 0.0f };
        std::array<std::atomic<float>, static_cast<std::size_t> (Param::count)> morphed {};

        // VU-mittarit (I-038): Osc, Logic, DAC – suurin huippu edellisen UI-luvun jälkeen.
        std::array<std::atomic<float>, 3> sourcePeak {};
        float takeSourcePeak (int i) noexcept { return sourcePeak[static_cast<std::size_t> (i)].exchange (0.0f); }

        // UI lukee ja nollaa: näin lyhytkin limitterin toiminta ehtii näkyä.
        float takeLimiterMinGain() noexcept { return limiterMinGain.exchange (1.0f); }
    };
    UiMeters uiMeters;

private:
    // Piirtää oskillaattorin puskurin näytteisiin [startSample, endSample).
    void renderVoice (juce::AudioBuffer<float>& buffer, int startSample, int endSample);
    void handleMidi (const juce::MidiMessage& msg);
    void resetVoiceState();

    // Asettaa presetin arvot parametreihin (viestisäikeessä, ei äänisäikeessä).
    void applyPreset (const Preset& preset);

    // Kokoaa moottorin parametrit (todelliset arvot) DAW:n 0–1-arvoista.
    EngineParams readEngineParams() const noexcept;

    // Parametrin todellinen arvo (Hz, jne.): DAW:n 0–1-arvo muunnettuna taulukolla.
    // Parametrikerrokset: perusarvo (DAW) + modulaatio (MOD 1/2, v2) -> rajaus 0–1.
    float paramValue (Param p) const noexcept
    {
        return toRealValue (paramTable[static_cast<std::size_t> (p)], modulatedNormalised (p));
    }

    float modulatedNormalised (Param p) const noexcept
    {
        const auto i = static_cast<std::size_t> (p);
        const float offset = applyModulation ? modOffset[i] : 0.0f;
        return juce::jlimit (0.0f, 1.0f, baseNormalised (i) + offset);
    }

    // Perusarvo 0–1 Morph-kerroksen jälkeen (kerrokset: perusarvo -> morph -> modulaatio).
    float baseNormalised (std::size_t i) const noexcept
    {
        return morphActive ? morphedBase[i] : normalisedValues[i]->load();
    }

    // --- Morph (äänisäie) ---
    void updateMorph (double controlSeconds) noexcept;
    std::array<std::array<std::atomic<float>, static_cast<std::size_t> (Param::count)>, numMorphSnapshots> morphSnapshots {};
    std::array<std::atomic<bool>, numMorphSnapshots> morphStored {};
    std::array<float, static_cast<std::size_t> (Param::count)> morphedBase {};
    bool morphActive = false, morphPrimed = false;
    float morphSmoothX = 0.0f, morphSmoothY = 0.0f;
    std::atomic<int> morphCornerRequest { -1 };   // nuotit F1–B1 -> kulma (viestisäie asettaa X/Y)
    void timerCallback() override;

    // --- Kirjanmerkit (viestisäie; lukko, koska DAW voi tallentaa muusta säikeestä) ---
    struct Bookmark { bool used = false; juce::String label; std::vector<float> values; };
    std::array<Bookmark, numBookmarks> bookmarks;
    juce::CriticalSection bookmarkLock;
    std::vector<float> captureParameterValues() const;
    void writeMorphXml (juce::XmlElement& xml, bool includeBookmarks);
    void readMorphXml (const juce::XmlElement& xml);

    // Lähettää moottorille perusarvot ja moduloidut arvot (ks. AudioEngine::setTargets).
    void pushEngineTargets() noexcept;
    bool applyModulation = true;   // false = readEngineParams ilman modulaatiota

    // --- Modulaatio (v2, M-36) -------------------------------------------------
    // Lasketaan äänisäikeessä controlInterval näytteen välein: lähteen arvo ->
    // Smooth -> Amount -> lisäys kohdeparametrin 0–1-arvoon (modOffset).
    void updateModulation() noexcept;
    float modSourceValue (int source) const noexcept;
    static constexpr int controlInterval = 32;            // n. 1,5 kHz:n ohjausnopeus
    int controlCounter = 0;
    std::array<float, static_cast<std::size_t> (Param::count)> modOffset {};
    std::array<float, numModSlots> modSmoothed {};
    float midiVelocity = 0.0f, midiModWheel = 0.0f, midiAftertouch = 0.0f;   // 0..1

    // Envelopet (v2 askel 2, v3: neljä moodeineen): ajetaan ohjausnopeudella updateModulationissa.
    std::array<Envelope, numEnvelopes> envelopes;
    float envelopeOutput (std::size_t e) const noexcept { return envMute[e].load() ? 0.0f : envelopes[e].getLevel(); }

    // LFO:t (v3, I-103): ajetaan ohjausnopeudella. Kello- ja tahtitiedot alla.
    std::array<Lfo, numLfos> lfos { Lfo (20261129), Lfo (20261130) };
    std::array<Lfo::Output, numLfos> lfoOut {};
    void updateLfos (double controlSeconds) noexcept;
    bool automataTicked = false, midiNoteTicked = false;   // ulkoiset STEPS-kellot (nollataan askeleella)
    std::array<std::uint32_t, 2> lastGateEdgeCounts {};
    // v4 build 1: rekisterin SYNC-kello, MIDI-kello ja bittilähtö.
    void updateRegisterClockAndBit (double controlSeconds) noexcept;
    // v4 build 2: S&H-lähde (envelopet) ja TRIGGER-paneelin moodit.
    float sampleHoldSourceValue (int source) noexcept;
    // v4 build 3: kaksi RX-efektipaikkaa (miksauksen, voimakkuuden ja gaten jälkeen, ennen turvaketjua).
    std::array<kfx::RxSlot, numRxSlots> rxSlots;
    void updateRxSlots() noexcept;
    int regClockSourceCached = 0;           // luetaan ohjausnopeudella (MIDI-kello handleMidissa)
    double regSyncFreePosition = 0.0;       // SYNC ilman toistoa: oma tahti hostBpm:llä
    long long regSyncLastStep = -1;
    bool regBitPrevious = false;
    float regBitValue = 0.0f;               // MOD-lähde REG BIT
    // Hostin tahti (SYNC): luetaan lohkon alussa; ohjausaskel lisää lohkon sisäisen ajan.
    double hostBpm = 120.0, hostPpqAtBlockStart = 0.0;
    bool hostPlaying = false;
    int sampleInBlock = 0;
    // Edellisen ohjausaskeleen modulaatiolisäykset: LFO:n Rate/Shape luetaan niistä (ei silmukoita).
    std::array<float, static_cast<std::size_t> (Param::count)> previousModOffset {};
    std::array<std::atomic<bool>, numEnvelopes> envTriggerRequest {};
    juce::Random envelopeRandom { 20261122 };   // DECAY-envelopen Random (huipun arvonta)
    void triggerEnvelopeNow (std::size_t index) noexcept;

    // Suurin amplitudi Volume 100 %:lla: -12 dBFS = 0,25 (21.11.2026, M-33;
    // aiemmin -24 dBFS, liian hiljainen: lähes kaikki presetit Volume 100 %:ssa).
    // Oletus Volume 25 % = -24 dBFS -> käynnistys yhä matalalla tasolla.
    // Limitteri (-1 dBFS) ja leikkuri suojaavat aina, jos miksaus summautuu yli.
    static constexpr float maxAmplitude = 0.25f;

    // Ensimmäinen gaten avaava nuotti. Tätä alemmat (0–23, FL:ssä C0–B1) ovat
    // laukaisuoktaaveja (v2: envelopet, resetit). Myöhemmin SETUP-asetus.
    static constexpr int firstGateNote = 24;
    static constexpr int resetAllNote = 5;   // F0: kaikkien oskillaattorien reset
    static constexpr int flexStepNote = 4;   // E0: FLEX-automaatti yksi sukupolvi eteenpäin
    static constexpr std::array<int, numMorphSnapshots> morphCornerNotes { 17, 19, 21, 23 };   // F1 G1 A1 B1 -> A–D

    // --- FLEX = AUTOMATA (M-44) ----------------------------------------------
    // 16 solun rivi, reunat yhdessä. Uusi solu = säännön bitti (vasen, itse, oikea).
    static constexpr int flexNumCells = 16;
    static constexpr std::uint16_t flexSeedPattern = 1u << 7;   // yksi solu keskellä
    std::uint16_t flexCells = flexSeedPattern;
    int flexRuleValue = 30, flexClockOsc = 0, flexDivision = 1, flexTapCell = 7, flexTarget = 0;   // flexTarget = TrigDest
    int flexTap2Cell = -1;   // ENV 2:n oma Tap-solu (I-098); -1 = LINK (sama kuin Tap 1)
    int flexDivCounter = 0;
    bool flexPreviousClockHigh = false;
    float flexDensity = 1.0f / 16.0f;   // elävien solujen osuus (MOD-lähde FLEX)
    std::atomic<bool> flexStepRequest { false }, flexSeedRequest { false };
    void readFlexParams() noexcept;
    void stepAutomaton() noexcept;
    void seedAutomaton() noexcept;

    // --- v4 build 2: TRIGGER-paneelin moodit -------------------------------------
    // Kellolähteet (OSC / SYNC / MIDI / GATE A / GATE B) jaetaan Div-nupilla; jokainen
    // kellopulssi edistää valittua moodia (AUTOMATA, LIFE, EUCLID, CHANCE). COMPARE
    // ei käytä kelloa: se seuraa lähdettään ohjausnopeudella.
    void clockTriggerPanel() noexcept;            // kellopulssi Div-jakajan kautta
    void stepTriggerMode() noexcept;              // yksi askel valitussa moodissa (ilman jakajaa)
    void updateTriggerPanel (double controlSeconds) noexcept;   // COMPARE ja SYNC-kello
    void fireTriggers (bool a, bool b, int guardEnvelope = -1) noexcept;
    void stepLife() noexcept;
    void seedLife() noexcept;
    float compareSourceValue (int source) const noexcept;
    int trigModeValue = 0, trigClockSourceValue = 0;
    int trigStepsValue = 8, trigHitsValue = 3, trigRotateValue = 0;
    float trigChanceValue = 0.5f;
    bool trigGatePreviousHigh = false;
    double trigSyncFreePosition = 0.0;
    long long trigSyncLastStep = -1;
    bool compareHigh = false;
    std::uint64_t lifeCells = 0, lifePrevious = 0, lifePrevious2 = 0;
    int lifePopulation = 0;
    int euclidStep = 0;
    std::uint16_t chanceHistory = 0;
    juce::Random trigRandom { 20261130 };

    double sampleRate = 44100.0;
    std::array<int, 4> gateInputs {};   // A In 1, A In 2, B In 1, B In 2 (näyttöä varten)
    void updateUiStatistics() noexcept;

    AudioEngine engine;        // L (ja mono); mittarit ja modulaatiolähteet luetaan tästä
    AudioEngine engineRight;   // R (stereo, v2): samat parametrit, Spread + Coupling

    // Gate-envelope 0..1. Lineaarinen: Attack nostaa nollasta täyteen
    // Attack-ajassa, Release laskee täydestä nollaan Release-ajassa.
    KeyboardReceivers receivers;
    bool keysMode = false;
    float gate = 0.0f;
    float attackStep = 1.0f;     // nousu per näyte (lasketaan joka lohkossa)
    float releaseStep = 1.0f;    // lasku per näyte

    // DRONE-tilan pehmeä alku (I-080): kun DRONE avaa äänen ilman nuottia
    // (käynnistys, GATE -> DRONE), ääni nousee vähintään näin kauan.
    // Pidempi Attack voittaa.
    static constexpr double droneFadeInSeconds = 4.0;
    float droneFadeStep = 1.0f;
    bool droneMode = false;      // true = gate aina auki

    // Osoittimet parametrien 0–1-arvoihin (atomic = lukitukseton luku
    // äänisäikeestä). Indeksinä Param.
    std::array<std::atomic<float>*, static_cast<std::size_t> (Param::count)> normalisedValues {};

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedVolume;

    // Mitkä MIDI-nuotit ovat pohjassa. Kiinteä koko: ei muistinvarausta äänisäikeessä.
    std::array<bool, 128> noteHeld {};
    int numHeldNotes = 0;

    SafetyChain safetyChain;

    int currentProgram = 0;

    // Viestisäie pyytää presetin vaihdon fadea; äänisäie lukee lipun.
    // atomic = turvallinen kahden säikeen välillä ilman lukkoa.
    std::atomic<bool> presetFadeRequested { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AvaruusradioProcessor)
};
