// -----------------------------------------------------------------------------
// Savutestit (v3, 30.11.2026): pluginia ajetaan ilman DAW:ia.
//  1. Jokainen tehdaspreset: 3 s ääntä MIDI-nuoteilla (myös laukaisunuotit) ->
//     ei NaN/inf-arvoja eikä yli ±1,0 (turvaketju).
//  2. Kaikki envelope- ja LFO-moodit kohteineen -> sama tarkistus.
//  3. Vanhan tilan muunnos: flexTrigTarget (ENV 1+2) -> trigDest ENV 1+2.
//  4. Valinnainen: editorin kuvakaappaus (argumentti = PNG-polku).
// Palauttaa 0, jos kaikki läpäisee.
// -----------------------------------------------------------------------------
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstring>
#include <set>
#include "../Source/PluginProcessor.h"
#include "../Source/UiTheme.h"
#include "../Source/MixerPage.h"
#include "../Source/ModPicker.h"
#include "../Source/PluginEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    if (! ok)
    {
        ++failures;
        std::cout << "FAIL: " << what << std::endl;
    }
}

void setReal (juce::AudioProcessor& p, Param param, float value)
{
    auto& proc = dynamic_cast<AvaruusradioProcessor&> (p);
    auto* parameter = proc.apvts.getParameter (spec (param).id);
    parameter->setValueNotifyingHost (toNormalised (spec (param), value));
}

// Ajaa sekunteja ääntä ja palauttaa huipun (tai -1, jos NaN/inf).
float run (juce::AudioProcessor& p, double seconds)
{
    constexpr int blockSize = 512;
    juce::AudioBuffer<float> buffer (2, blockSize);
    float peak = 0.0f;
    const int blocks = static_cast<int> (seconds * 48000.0 / blockSize);
    const int notes[] { 0, 2, 6, 7, 4, 48, 55 };
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (b % 20 == 0)
            for (int n : notes)
                midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), (n * 37) % blockSize);
        if (b % 20 == 15)
            for (int n : notes)
                midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        buffer.clear();
        p.processBlock (buffer, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < blockSize; ++i)
            {
                const float v = buffer.getSample (c, i);
                if (! std::isfinite (v))
                    return -1.0f;
                peak = std::max (peak, std::abs (v));
            }
    }
    return peak;
}

// I-126: mitataan kaistat suoraan ennen RX-efektejä. Kapea 997 Hz:n
// testisignaali ei sisällä yhtäkään tavoitetaajuutta.
void checkReceivers()
{
    constexpr double tau = juce::MathConstants<double>::twoPi;
    for (const int rate : { 44100, 48000, 96000 })
    {
        KeyboardReceivers bank;
        bank.prepare (rate, true);
        int tick = 0;
        auto sample = [&] (float x)
        {
            float l = 0, r = 0;
            bank.mix (true, x, 0, 1, 0.01f, 0.001f, 0, l, r);
            if (r != 0 || ! std::isfinite (l)) return -100.0f;
            return l;
        };
        auto measure = [&] (double hz)
        {
            double re = 0, im = 0;
            for (int i = 0; i < rate / 2; ++i)
            {
                const double t = tau * tick++ / rate;
                const float y = sample (static_cast<float> (std::sin (997 * t)));
                re += y * std::cos (hz * t);
                im += y * std::sin (hz * t);
            }
            return 4.0 * std::hypot (re, im) / rate;
        };
        bank.noteOn (1, 69, 1);
        check (sample (0) == 0, "KEYS silent station");
        const double loud = measure (440);
        check (loud > 0.4 && measure (436) < 0.02 && measure (444) < 0.02, "KEYS narrow station pitch");
        bank.noteOn (1, 69, 0.25f);
        const double soft = measure (440);
        check (soft > 0.05 && soft < 0.4 * loud, "KEYS velocity");
        bank.noteOn (1, 69, 1);
        bank.noteOn (2, 58, 1);
        bank.noteOn (1, 81, 1);
        // Neljäs kaista osasävelineen erilleen 233 ja 440 Hz:stä.
        bank.noteOn (2, 47, 1);
        check (measure (123.470825) > 0.22 && measure (233.081881) > 0.22
            && measure (440) > 0.22 && measure (880) > 0.22, "KEYS four receivers");
        bank.sustain (2, true);
        bank.noteOff (1, 69);
        bank.noteOff (2, 58);
        measure (440);
        check (measure (440) < 0.07 && measure (233.081881) > 0.22, "KEYS independent release and pedal");
        bank.sustain (2, false);
        measure (233.081881);
        check (measure (233.081881) < 0.07 && measure (880) > 0.22, "KEYS pedal lift");
        bank.allOff (true);
        check (sample (1) == 0 && bank.level() == 0, "KEYS panic");
        for (int n = 24; n <= 127; ++n)
        {
            bank.noteOn (1, n, 1);
            for (int i = 0; i < 50; ++i)
                check (std::abs (sample (i % 2 ? 1.0f : -1.0f)) < 5, "KEYS stealing and stereo isolation");
        }
        bank.allOff (false);
        for (int i = 0; i < rate / 4; ++i) sample (0);
        check (bank.level() == 0 && sample (0) == 0, "KEYS no stuck voices");
    }
}

void checkKeysMidi (AvaruusradioProcessor& p)
{
    p.loadFactoryPreset (0);
    setReal (p, Param::receiverMode, 1);
    setReal (p, Param::gateMode, 1);
    setReal (p, Param::release, 20);
    const auto xml = p.createStateXml (true);
    setReal (p, Param::receiverMode, 0);
    check (p.applyStateXml (*xml) && std::abs (p.getTailLengthSeconds() - 0.020) < 0.001, "KEYS state");
    p.prepareToPlay (48000, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    auto step = [&]
    {
        buffer.clear();
        p.processBlock (buffer, midi);
        midi.clear();
    };
    midi.addEvent (juce::MidiMessage::noteOn (1, 23, 1.0f), 5);
    for (int i = 0; i < 60; ++i) step();
    check (buffer.getMagnitude (0, 512) == 0, "KEYS ignores DRONE and reserved notes");
    midi.addEvent (juce::MidiMessage::noteOn (1, 69, 1.0f), 233);
    step();
    check (buffer.getMagnitude (0, 233) == 0 && buffer.getMagnitude (233, 279) > 0, "KEYS MIDI offset");
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
    midi.addEvent (juce::MidiMessage::noteOff (1, 69), 1);
    for (int i = 0; i < 10; ++i) step();
    check (p.uiMeters.gate.load() > 0.9f, "KEYS CC64 hold");
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 0);
    step();
    check (p.uiMeters.gate.load() > 0 && p.uiMeters.gate.load() < 0.6f, "KEYS release tail");
    step();
    check (p.uiMeters.gate.load() == 0, "KEYS release end");
    if (auto* child = xml->getChildByAttribute ("id", ParamIDs::receiverMode))
        xml->removeChildElement (child, true);
    check (p.applyStateXml (*xml) && p.apvts.getRawParameterValue (ParamIDs::receiverMode)->load() == 0
            && p.apvts.getRawParameterValue (ParamIDs::gateMode)->load() == 1, "KEYS legacy DRONE state");
    p.loadFactoryPreset (0);
    p.prepareToPlay (48000, 512);
}
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    processor->setPlayConfigDetails (0, 2, 48000.0, 512);
    processor->prepareToPlay (48000.0, 512);

    // "--make spec.txt kansio": tekee .avr-presetit tools/make_presets.py:n kirjoittamasta
    // tekstistä (todelliset arvot, valinnat nimillä). "--render kansio sekunnit [alku]": raaka stereo-float 48 kHz jokaisesta.
    if (argc > 3 && juce::String (argv[1]) == "--make")
    {
        juce::File folder { juce::String (argv[3]) };
        folder.createDirectory();
        std::unique_ptr<juce::AudioProcessor> plugin;
        juce::String presetName;
        auto proc = [&]() -> AvaruusradioProcessor& { return dynamic_cast<AvaruusradioProcessor&> (*plugin); };
        int line = 0, made = 0;
        auto findParam = [] (const juce::String& id)
        {
            for (std::size_t i = 0; i < paramTable.size(); ++i)
                if (id == paramTable[i].id)
                    return static_cast<Param> (i);
            return Param::count;
        };
        for (const auto& raw : juce::StringArray::fromLines (juce::File (juce::String (argv[2])).loadFileAsString()))
        {
            ++line;
            const auto text = raw.trim();
            if (text.isEmpty())
                continue;
            if (text.startsWith ("@"))
            {
                plugin.reset (createPluginFilter());
                presetName = text.substring (1);
            }
            else if (text.startsWith ("corner "))
                proc().storeSnapshot (text.getTrailingIntValue());
            else if (text == "end")
            {
                proc().userPresetName = presetName.fromFirstOccurrenceOf (" - ", false, false);
                auto xml = proc().createStateXml (false);
                const auto file = folder.getChildFile (presetName + ".avr");
                check (xml != nullptr && xml->writeTo (file), "write " + presetName);
                ++made;
            }
            else
            {
                const Param param = findParam (text.upToFirstOccurrenceOf ("=", false, false).trim());
                const auto value = text.fromFirstOccurrenceOf ("=", false, false).trim();
                if (param == Param::count)
                {
                    check (false, "line " + juce::String (line) + " unknown " + text);
                    continue;
                }
                const auto& s = spec (param);
                float number = value.getFloatValue();
                if (s.choices != nullptr)   // valinta aina nimellä ("8" = pituus 8, ei järjestysnumero)
                {
                    const int index = juce::StringArray::fromTokens (s.choices, "|", "").indexOf (value);
                    check (index >= 0, "line " + juce::String (line) + " unknown choice " + text);
                    number = static_cast<float> (index);
                }
                const Param range = rangeParamFor (param);
                const bool low = range != Param::count && proc().apvts.getParameter (spec (range).id)->getValue() < 0.5f;
                const auto& active = activeSpec (s, low);
                check (number >= active.minValue - 0.001f && number <= active.maxValue + 0.001f, "line " + juce::String (line) + " range " + presetName + " " + text);
                proc().apvts.getParameter (s.id)->setValueNotifyingHost (toNormalised (active, number));
            }
        }
        std::cout << made << " presets" << std::endl;
        return failures == 0 ? 0 : 1;
    }
    if (argc > 3 && juce::String (argv[1]) == "--render")
    {
        juce::File folder { juce::String (argv[2]) };
        folder.createDirectory();
        const int blocks = static_cast<int> (juce::String (argv[3]).getDoubleValue() * 48000.0 / 512.0);
        for (int i = argc > 4 ? juce::String (argv[4]).getIntValue() : 0; i < processor->getNumPrograms(); ++i)
        {
            std::unique_ptr<juce::AudioProcessor> fresh (createPluginFilter());
            fresh->setPlayConfigDetails (0, 2, 48000.0, 512);
            fresh->prepareToPlay (48000.0, 512);
            fresh->setCurrentProgram (i);
            const auto name = fresh->getProgramName (i);
            auto file = folder.getChildFile (juce::String (i).paddedLeft ('0', 3) + " " + name.replaceCharacters ("/:?*", "----") + ".f32");
            file.deleteFile();
            std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
            juce::AudioBuffer<float> buffer (2, 512);
            static constexpr int notes[] { 45, 52, 57, 60, 64, 48, 55, 59 };
            for (int b = 0; b < blocks; ++b)
            {
                // Hidas sointukulku, jotta KEYS- ja GATE-presetit soivat.
                juce::MidiBuffer midi;
                const int phrase = b / 180, inPhrase = b % 180;
                for (int n = 0; n < 3; ++n)
                {
                    const int note = notes[(phrase * 3 + n) % 8];
                    if (inPhrase == 4 + 10 * n) midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 0);
                    if (inPhrase == 150)        midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
                }
                buffer.clear();
                fresh->processBlock (buffer, midi);
                for (int n = 0; n < 512; ++n)
                    for (int c = 0; c < 2; ++c)
                        stream->writeFloat (buffer.getSample (c, n));
            }
        }
        return 0;
    }

    // Vertailu versioiden välillä: "--hash" tulostaa jokaisen tehdaspresetin äänen
    // tarkistussumman. Sama luku kahdessa versiossa = ääni bitilleen sama.
    if (argc > 1 && juce::String (argv[1]) == "--hash")
    {
        for (int i = 0; i < processor->getNumPrograms(); ++i)
        {
            std::unique_ptr<juce::AudioProcessor> fresh (createPluginFilter());
            fresh->setPlayConfigDetails (0, 2, 48000.0, 512);
            fresh->prepareToPlay (48000.0, 512);
            fresh->setCurrentProgram (i);
            juce::AudioBuffer<float> buffer (2, 512);
            std::uint64_t hash = 1469598103934665603ull;
            double energy = 0.0;
            for (int b = 0; b < 300; ++b)
            {
                juce::MidiBuffer midi;
                if (b % 100 == 5)  midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 17);
                if (b % 100 == 80) midi.addEvent (juce::MidiMessage::noteOff (1, 48), 3);
                buffer.clear();
                fresh->processBlock (buffer, midi);
                for (int c = 0; c < 2; ++c)
                    for (int n = 0; n < 512; ++n)
                    {
                        const float v = buffer.getSample (c, n);
                        std::uint32_t bits;
                        std::memcpy (&bits, &v, 4);
                        hash = (hash ^ bits) * 1099511628211ull;
                        energy += std::abs (v);
                    }
            }
            std::cout << fresh->getProgramName (i) << " | " << hash << " | " << energy << std::endl;
        }
        return 0;
    }

    checkReceivers();
    checkKeysMidi (dynamic_cast<AvaruusradioProcessor&> (*processor));

    // 1. Tehdaspresetit
    for (int i = 0; i < processor->getNumPrograms(); ++i)
    {
        processor->setCurrentProgram (i);
        const float peak = run (*processor, 3.0);
        check (peak >= 0.0f && peak <= 1.0f, "preset " + processor->getProgramName (i) + " peak " + juce::String (peak));
        std::cout << "preset " << processor->getProgramName (i) << " peak " << peak << std::endl;
    }

    // 2. Envelope- ja LFO-moodit kohteineen (kohteet: FM 1>2, Tuner, PW, FM MODE)
    processor->setCurrentProgram (0);
    setReal (*processor, Param::gateMode, 1.0f);   // DRONE
    for (int mode = 0; mode < 4; ++mode)
    {
        for (std::size_t e = 0; e < envelopeParams.size(); ++e)
        {
            setReal (*processor, envelopeParams[e].mode, static_cast<float> (mode));
            setReal (*processor, envelopeParams[e].target, static_cast<float> (7 + e));
            setReal (*processor, envelopeParams[e].amount, 80.0f);
        }
        for (std::size_t l = 0; l < lfoParams.size(); ++l)
        {
            setReal (*processor, lfoParams[l].mode, static_cast<float> (mode));
            setReal (*processor, lfoParams[l].target, l == 0 ? 45.0f : 46.0f);   // PULSE WIDTH, FM MODE
            setReal (*processor, lfoParams[l].amount, 100.0f);
            setReal (*processor, lfoParams[l].rate, 7.0f);
            setReal (*processor, lfoParams[l].trig, static_cast<float> (l + 1));
            setReal (*processor, lfoParams[l].clock, static_cast<float> ((mode + static_cast<int> (l)) % 5));
            setReal (*processor, lfoParams[l].sync, static_cast<float> (l));
        }
        setReal (*processor, Param::mod1From, 20.0f);   // LFO 1 X
        setReal (*processor, Param::mod1To, 39.0f);     // LFO 1 RATE
        setReal (*processor, Param::mod2From, 19.0f);   // ENV 4
        setReal (*processor, Param::mod2To, 43.0f);     // LFO 2 SHAPE
        setReal (*processor, Param::trigDest, static_cast<float> (mode + 3));
        const float peak = run (*processor, 4.0);
        check (peak >= 0.0f && peak <= 1.0f, "modes " + juce::String (mode) + " peak " + juce::String (peak));
        std::cout << "modes " << mode << " peak " << peak << std::endl;
    }

    // 3. Vanhan tilan muunnos (stateVersion 1, flexTrigTarget = ENV 1+2)
    {
        juce::MemoryBlock block;
        processor->getStateInformation (block);
        auto xml = juce::AudioProcessor::getXmlFromBinary (block.getData(), static_cast<int> (block.getSize()));
        check (xml != nullptr, "state xml");
        if (xml != nullptr)
        {
            xml->setAttribute ("stateVersion", 1);
            for (auto* child : xml->getChildIterator())
            {
                if (child->getStringAttribute ("id") == ParamIDs::flexTrigTarget)
                    child->setAttribute ("value", toNormalised (spec (Param::flexTrigTarget), 3.0f));
            }
            if (auto* dest = xml->getChildByAttribute ("id", ParamIDs::trigDest))
                xml->removeChildElement (dest, true);
            juce::MemoryBlock oldState;
            juce::AudioProcessor::copyXmlToBinary (*xml, oldState);
            processor->setStateInformation (oldState.getData(), static_cast<int> (oldState.getSize()));
            auto& proc = dynamic_cast<AvaruusradioProcessor&> (*processor);
            const float value = toRealValue (spec (Param::trigDest), proc.apvts.getRawParameterValue (ParamIDs::trigDest)->load());
            check (juce::roundToInt (value) == trigEnv12, "migration trigDest = " + juce::String (value));
            std::cout << "migration trigDest " << value << std::endl;
        }
    }

    // 3b. Morph (build 2): snapshotit A ja D eri asetuksilla, X/Y liikkuu LFO:lla ja nuoteilla.
    {
        auto& proc = dynamic_cast<AvaruusradioProcessor&> (*processor);
        processor->setCurrentProgram (1);
        proc.storeSnapshot (0);
        setReal (*processor, Param::tunerFreq, 300.0f);
        setReal (*processor, Param::fmDepth12, 3.0f);
        setReal (*processor, Param::fmMode, 2.0f);
        proc.storeSnapshot (3);
        setReal (*processor, Param::lfo1ModeV4, 0.0f);
        setReal (*processor, Param::lfo1Target, 47.0f);   // MORPH X
        setReal (*processor, Param::lfo1Amount, 100.0f);
        setReal (*processor, Param::lfo1Rate, 2.0f);
        setReal (*processor, Param::morphY, 50.0f);
        const float peak = run (*processor, 4.12);
        check (peak >= 0.0f && peak <= 1.0f, "morph peak " + juce::String (peak));
        check (proc.uiMeters.morphActive.load() && proc.uiMeters.morphX.load() > 0.05f, "morph active and moving");
        std::cout << "morph peak " << peak << " x " << proc.uiMeters.morphX.load() << " active " << proc.uiMeters.morphActive.load() << " stored " << proc.isSnapshotStored (0) << " lfo " << proc.uiMeters.lfoX[0].load() << " tgt " << proc.apvts.getRawParameterValue (ParamIDs::lfo1Target)->load() << std::endl;

        // Kirjanmerkit: tallennus ja tilan kierto. SAVE-tiedostoon (false) ei kirjanmerkkejä.
        const int slot = proc.storeBookmark();
        check (slot == 0 && proc.isBookmarkUsed (0), "bookmark stored");
        auto withMarks = proc.createStateXml (true);
        auto withoutMarks = proc.createStateXml (false);
        check (withMarks->getChildByName ("BOOKMARKS") != nullptr, "bookmarks in project state");
        check (withoutMarks->getChildByName ("BOOKMARKS") == nullptr, "no bookmarks in preset file");
        proc.clearBookmark (0);
        proc.clearSnapshot (0);
        proc.clearSnapshot (3);
        proc.applyStateXml (*withMarks);
        check (proc.isBookmarkUsed (0), "bookmark restored");
        check (proc.isSnapshotStored (0) && proc.isSnapshotStored (3) && ! proc.isSnapshotStored (1), "snapshots restored");
        proc.applyStateXml (*withoutMarks);
        check (proc.isBookmarkUsed (0), "preset load keeps project bookmarks");
        proc.recallBookmark (0);
        const float peak2 = run (*processor, 1.0);
        check (peak2 >= 0.0f && peak2 <= 1.0f, "bookmark recall peak " + juce::String (peak2));
    }

    // 3b. v4 build 1: logiikka ja rekisteri
    {
        auto& proc = dynamic_cast<AvaruusradioProcessor&> (*processor);
        auto fresh = [&]
        {
            // Morph-snapshotit (osio 3) ohittaisivat nupit: tyhjennetään. Ohjelma 1 -> 0
            // palauttaa kaikki parametrit presetin arvoihin (sama ohjelma ei lataa uudelleen).
            for (int c = 0; c < numMorphSnapshots; ++c)
                proc.clearSnapshot (c);
            processor->setCurrentProgram (1);
            processor->setCurrentProgram (0);
            setReal (*processor, Param::gateMode, 1.0f);   // DRONE
            setReal (*processor, Param::dacLevel, 60.0f);
            setReal (*processor, Param::logicLevel, 60.0f);
            processor->reset();
            processor->prepareToPlay (48000.0, 512);
        };
        // Tulosteen "sormenjälki": itseisarvojen summa (eroaako ääni asetuksen myötä).
        auto energy = [&] (double seconds)
        {
            constexpr int blockSize = 512;
            juce::AudioBuffer<float> buffer (2, blockSize);
            double sum = 0.0;
            for (int b = 0; b < static_cast<int> (seconds * 48000.0 / blockSize); ++b)
            {
                juce::MidiBuffer midi;
                buffer.clear();
                processor->processBlock (buffer, midi);
                for (int i = 0; i < blockSize; ++i)
                {
                    const float v = buffer.getSample (0, i);
                    if (! std::isfinite (v)) return -1.0;
                    sum += std::abs (v);
                }
            }
            return sum;
        };

        fresh();
        const double base = energy (2.0);
        check (base > 0.0, "v4 base energy " + juce::String (base));

        // Jakaja: porttien lähtö muuttuu (reunojen määrä), ääni pysyy kunnossa.
        auto gateEdges = [&] { return proc.uiMeters.gateEdges[0].load() + proc.uiMeters.gateEdges[1].load(); };
        fresh();
        auto e0 = gateEdges();
        energy (2.0);
        const auto baseEdges = gateEdges() - e0;
        fresh();
        setReal (*processor, Param::gateADiv, 2.0f);   // /4
        setReal (*processor, Param::gateBDiv, 4.0f);   // /16
        e0 = gateEdges();
        const double divided = energy (2.0);
        const auto divEdges = gateEdges() - e0;
        check (divided > 0.0 && divEdges != baseEdges, "v4 gate div changes gates: edges " + juce::String (baseEdges) + " -> " + juce::String (divEdges));
        std::cout << "v4 base " << base << " gate div " << divided << " gate edges " << baseEdges << " -> " << divEdges << std::endl;

        // v4.1 (I-107): porttien tasot nollassa = sama kuin Logic 0; yksi portti puolittuu erikseen.
        {
            auto logicOnly = [&] (float logic, float a, float b)
            {
                fresh();
                setReal (*processor, Param::oscLevel, 0.0f);
                setReal (*processor, Param::dacLevel, 0.0f);
                setReal (*processor, Param::logicLevel, logic);
                setReal (*processor, Param::gateALevel, a);
                setReal (*processor, Param::gateBLevel, b);
                processor->reset();
                processor->prepareToPlay (48000.0, 512);
                return energy (2.0);
            };
            const double both = logicOnly (60.0f, 100.0f, 100.0f), none = logicOnly (60.0f, 0.0f, 0.0f);
            const double onlyA = logicOnly (60.0f, 100.0f, 0.0f), onlyB = logicOnly (60.0f, 0.0f, 100.0f);
            check (both > 10.0 && none < 0.01 * both && onlyA > 0.05 * both && onlyB > 0.05 * both && std::abs (onlyA - onlyB) > 1.0,
                   "v4.1 gate levels " + juce::String (both) + " " + juce::String (none) + " " + juce::String (onlyA) + " " + juce::String (onlyB));
            std::cout << "v4.1 gate levels both " << both << " none " << none << " A " << onlyA << " B " << onlyB << std::endl;
            setReal (*processor, Param::gateALevel, 100.0f);
            setReal (*processor, Param::gateBLevel, 100.0f);
        }

        // Kellolähteet: jokainen tuottaa siirtoja (MIDI-kello run()-funktion nuoteista).
        for (int src = 0; src < 5; ++src)
        {
            fresh();
            setReal (*processor, Param::regClockSrc, static_cast<float> (src));
            setReal (*processor, Param::regSyncDiv, 7.0f);   // 1/16 -> 8 siirtoa/s 120 BPM:llä
            const auto before = proc.uiMeters.registerClockEdges.load();
            const float peak = run (*processor, 2.0);
            const auto edges = proc.uiMeters.registerClockEdges.load() - before;
            check (peak >= 0.0f && peak <= 1.0f && edges > 0, "v4 clock source " + juce::String (src) + " edges " + juce::String (edges));
            if (src == regClockSync)
                check (edges >= 12 && edges <= 20, "v4 SYNC 1/16 at 120 BPM ~16 steps in 2 s: " + juce::String (edges));
            std::cout << "v4 clock source " << src << " edges " << edges << " peak " << peak << std::endl;
        }

        // Datalähteet, XOR, analogitila (data W1-aallolla), bittilähtö + laukaisu, logiikkahäiriö.
        fresh();
        const double digital = [&] { setReal (*processor, Param::osc2Wave, 1.0f); return energy (2.0); }();
        fresh();
        setReal (*processor, Param::osc2Wave, 1.0f);
        setReal (*processor, Param::regMode, 1.0f);    // ANALOG
        const double analog = energy (2.0);
        check (analog > 0.0 && std::abs (analog - digital) > 1.0e-4 * digital, "v4 analog differs from digital " + juce::String (analog));
        std::cout << "v4 digital " << digital << " analog " << analog << std::endl;

        for (int data = 0; data < 3; ++data)
        {
            fresh();
            setReal (*processor, Param::regDataSrc, static_cast<float> (data));
            setReal (*processor, Param::regLoopMode, 1.0f);   // XOR
            setReal (*processor, Param::regLoop, 30.0f);
            setReal (*processor, Param::regMode, static_cast<float> (data % 2));
            setReal (*processor, Param::regBitOut, 3.0f);
            setReal (*processor, Param::regBitTrig, static_cast<float> (data == 0 ? bitTrigEnv1 : data == 1 ? bitTrigAutomata : bitTrigReset));
            setReal (*processor, Param::mod1From, static_cast<float> (modRegBit));
            setReal (*processor, Param::mod1To, 13.0f);   // TUNE
            setReal (*processor, Param::mod1Amount, 40.0f);
            setReal (*processor, Param::fbALogic, 100.0f);
            setReal (*processor, Param::fbBLogic, 50.0f);
            const float peak = run (*processor, 2.0);
            check (peak >= 0.0f && peak <= 1.0f, "v4 data/xor/bit " + juce::String (data) + " peak " + juce::String (peak));
            std::cout << "v4 data source " << data << " peak " << peak << std::endl;
        }

        // --- v4 build 2: LFO-moodit PENDULUM ja LORENZ (Energy / Chaos ääripäät)
        for (int mode = lfoPendulum; mode <= lfoLorenz; ++mode)
            for (float shape : { 0.0f, 100.0f })
            {
                fresh();
                setReal (*processor, Param::lfo1ModeV4, static_cast<float> (mode));
                setReal (*processor, Param::lfo1Shape, shape);
                setReal (*processor, Param::lfo1Rate, 3.0f);
                setReal (*processor, Param::lfo1Target, 26.0f);   // TUNER FREQ
                setReal (*processor, Param::lfo1Amount, 60.0f);
                float lo = 1.0f, hi = -1.0f;
                for (int b = 0; b < 40; ++b)
                {
                    run (*processor, 0.05);
                    const float x = proc.uiMeters.lfoX[0].load();
                    lo = std::min (lo, x);
                    hi = std::max (hi, x);
                }
                const float peak = run (*processor, 1.0);
                check (peak >= 0.0f && peak <= 1.0f && hi - lo > 0.2f,
                       "v4 lfo mode " + juce::String (mode) + " shape " + juce::String (shape) + " range " + juce::String (hi - lo));
                std::cout << "v4 lfo mode " << mode << " shape " << shape << " x range " << (hi - lo) << " peak " << peak << std::endl;
            }

        // S&H: laukaisunuotit (run() soittaa C0, D0, F#0, G0) näytteistävät lähteen.
        fresh();
        for (std::size_t e = 0; e < envelopeParams.size(); ++e)
        {
            setReal (*processor, envelopeParams[e].mode, static_cast<float> (envSampleHold));
            setReal (*processor, envelopeParams[e].shSource, static_cast<float> (e == 0 ? shNoise : shDriftX + static_cast<int> (e)));
            setReal (*processor, envelopeParams[e].target, static_cast<float> (7 + e));
            setReal (*processor, envelopeParams[e].amount, 50.0f);
        }
        {
            std::set<int> seen;
            for (int b = 0; b < 30; ++b)
            {
                run (*processor, 0.25);
                seen.insert (juce::roundToInt (proc.uiMeters.envValue[0].load() * 1000.0f));
            }
            const float peak = run (*processor, 1.0);
            check (peak >= 0.0f && peak <= 1.0f && seen.size() > 2, "v4 S&H values " + juce::String (static_cast<int> (seen.size())));
            std::cout << "v4 S&H distinct values " << seen.size() << std::endl;
        }

        // TRIGGER-moodit kaikilla kellolähteillä (kohde ENV 1+2).
        for (int mode = 0; mode <= trigModeChance; ++mode)
            for (int src = 0; src <= trigClockGateB; ++src)
            {
                if (mode == trigModeCompare && src > 0)
                    continue;
                fresh();
                setReal (*processor, Param::trigMode, static_cast<float> (mode));
                setReal (*processor, Param::trigClockSrc, static_cast<float> (src));
                setReal (*processor, Param::trigDest, static_cast<float> (trigEnv12));
                setReal (*processor, Param::trigCmpSource, static_cast<float> (cmpLfo1X));
                setReal (*processor, Param::trigHyst, 2.0f);
                setReal (*processor, Param::lfo1Rate, 4.0f);
                setReal (*processor, Param::flexClock, 0.0f);
                const auto before = proc.uiMeters.flexTriggers.load();
                const float peak = run (*processor, 2.0);
                const auto fired = proc.uiMeters.flexTriggers.load() - before;
                check (peak >= 0.0f && peak <= 1.0f && fired > 0,
                       "v4 trigger mode " + juce::String (mode) + " clock " + juce::String (src) + " fired " + juce::String (fired));
                std::cout << "v4 trigger mode " << mode << " clock " << src << " fired " << fired << std::endl;
            }

        // COMPARE kuuntelee ENV 1:tä, joka on itse kohde -> ei kehää, ääni kunnossa.
        fresh();
        setReal (*processor, Param::trigMode, static_cast<float> (trigModeCompare));
        setReal (*processor, Param::trigCmpSource, static_cast<float> (cmpEnv1));
        setReal (*processor, Param::trigDest, static_cast<float> (trigEnv1));
        setReal (*processor, Param::trigThreshold, 10.0f);
        {
            const float peak = run (*processor, 2.0);
            check (peak >= 0.0f && peak <= 1.0f, "v4 compare self-loop guard peak " + juce::String (peak));
        }

        // Drift-tyypit Characterin ääripäillä: X liikkuu eikä mikään karkaa.
        for (int type = 0; type <= 4; ++type)
            for (float character : { 0.0f, 100.0f })
            {
                fresh();
                setReal (*processor, Param::driftType, static_cast<float> (type));
                setReal (*processor, Param::driftCharacter, character);
                setReal (*processor, Param::driftSpread, type * 25.0f);
                setReal (*processor, Param::driftAmount, 60.0f);
                setReal (*processor, Param::driftRate, 1.0f);
                float lo = 1.0f, hi = -1.0f;
                for (int b = 0; b < 30; ++b)
                {
                    run (*processor, 0.2);
                    const float x = proc.uiMeters.driftX.load();
                    lo = std::min (lo, x);
                    hi = std::max (hi, x);
                }
                const float peak = run (*processor, 0.5);
                check (peak >= 0.0f && peak <= 1.0f && hi - lo > 0.1f,
                       "v4 drift type " + juce::String (type) + " char " + juce::String (character) + " range " + juce::String (hi - lo));
                std::cout << "v4 drift type " << type << " char " << character << " x range " << (hi - lo) << std::endl;
            }

        // Vanhan tilan muunnos (stateVersion 2): v3:n LFO-/envelope-moodit -> uudet parametrit.
        {
            fresh();
            setReal (*processor, Param::lfo1Mode, 3.0f);   // STEPS v3-parametrissa
            setReal (*processor, Param::env2Mode, 3.0f);   // BOUNCE
            juce::MemoryBlock block;
            processor->getStateInformation (block);
            auto xml = juce::AudioProcessor::getXmlFromBinary (block.getData(), static_cast<int> (block.getSize()));
            xml->setAttribute ("stateVersion", 2);
            for (auto id : { ParamIDs::lfo1ModeV4, ParamIDs::lfo2ModeV4, ParamIDs::env1ModeV4, ParamIDs::env2ModeV4,
                             ParamIDs::env3ModeV4, ParamIDs::env4ModeV4 })
                if (auto* child = xml->getChildByAttribute ("id", id))
                    xml->removeChildElement (child, true);
            juce::MemoryBlock old;
            juce::AudioProcessor::copyXmlToBinary (*xml, old);
            processor->setStateInformation (old.getData(), static_cast<int> (old.getSize()));
            auto realOf = [&] (Param p) { return juce::roundToInt (toRealValue (spec (p), proc.apvts.getParameter (spec (p).id)->getValue())); };
            check (realOf (Param::lfo1ModeV4) == lfoSteps && realOf (Param::env2ModeV4) == envBounce,
                   "v4 migration lfo1 " + juce::String (realOf (Param::lfo1ModeV4)) + " env2 " + juce::String (realOf (Param::env2ModeV4)));
            std::cout << "v4 migration lfo1 " << realOf (Param::lfo1ModeV4) << " env2 " << realOf (Param::env2ModeV4) << std::endl;
        }

        // --- v4 build 3: pan ja RX-efektipaikat
        {
            fresh();
            setReal (*processor, Param::stereoMono, 0.0f);
            for (auto p : oscPanParams)
                setReal (*processor, p, -100.0f);   // kaikki vasemmalle
            run (*processor, 0.5);
            constexpr int blockSize = 512;
            juce::AudioBuffer<float> buffer (2, blockSize);
            double el = 0, er = 0;
            for (int b = 0; b < 100; ++b)
            {
                juce::MidiBuffer midi;
                buffer.clear();
                processor->processBlock (buffer, midi);
                for (int i = 0; i < blockSize; ++i) { el += std::abs (buffer.getSample (0, i)); er += std::abs (buffer.getSample (1, i)); }
            }
            check (el > 2.0 * er, "v4 pan left: L " + juce::String (el) + " R " + juce::String (er));
            std::cout << "v4 pan left L " << el << " R " << er << std::endl;
        }
        for (int t = 0; t < kfx::rxCount; ++t)
        {
            fresh();
            setReal (*processor, Param::rx1Type, static_cast<float> (t));
            setReal (*processor, Param::rx1Mix, 80.0f);
            setReal (*processor, Param::rx2Type, static_cast<float> ((t + 4) % kfx::rxCount));
            setReal (*processor, Param::rx2A, 80.0f);
            setReal (*processor, Param::lfo1Target, 60.0f);   // RX 1 A
            setReal (*processor, Param::lfo1Amount, 50.0f);
            const double withFx = energy (1.5);
            setReal (*processor, Param::rx1Type, 0.0f);       // vaihto kesken: ei naksua (ristihäivytys)
            const float peak = run (*processor, 1.0);
            check (withFx > 0.0 && peak >= 0.0f && peak <= 1.0f, "v4 rx type " + juce::String (t) + " energy " + juce::String (withFx));
            std::cout << "v4 rx type " << t << " (" << kfx::rxTypeName (t) << ") energy " << withFx << " peak " << peak << std::endl;
        }
        // --- v4 build 4: PLL-radiovirittin Tunerin tilana
        for (float mode : { 0.0f, 50.0f, 100.0f })
            for (float reso : { 0.0f, 100.0f })
            {
                fresh();
                setReal (*processor, Param::tunerType, 1.0f);
                setReal (*processor, Param::tunerFreq, 400.0f);
                setReal (*processor, Param::tunerMode, mode);
                setReal (*processor, Param::tunerReso, reso);
                setReal (*processor, Param::tunerDrift, 50.0f);
                const double e = energy (1.5);
                setReal (*processor, Param::tunerType, 0.0f);
                const float peak = run (*processor, 0.5);
                check (e > 0.0 && peak >= 0.0f && peak <= 1.0f, "v4 PLL tuner mode " + juce::String (mode) + " reso " + juce::String (reso)
                                                                  + " energy " + juce::String (e));
                std::cout << "v4 PLL tuner mode " << mode << " reso " << reso << " energy " << e << std::endl;
            }

        fresh();
        for (auto& p : rxSlotParams)
            setReal (*processor, p.type, 0.0f);
        for (auto p : oscPanParams)
            setReal (*processor, p, 0.0f);

        // Uudet MOD-kohteet 49–62 LFO:lla.
        fresh();
        for (int t = 49; t <= 62; ++t)
        {
            setReal (*processor, Param::lfo1Target, static_cast<float> (t));
            setReal (*processor, Param::lfo1Amount, 100.0f);
            setReal (*processor, Param::lfo1Rate, 5.0f);
            const float peak = run (*processor, 1.0);
            check (peak >= 0.0f && peak <= 1.0f, "v4 mod target " + juce::String (t) + " peak " + juce::String (peak));
        }
        fresh();
    }

    // 4. Editorin kuvakaappaus
    if (argc > 1)
    {
        processor->setCurrentProgram (0);
        auto* editor = processor->createEditorIfNeeded();
        editor->setSize (UiTheme::baseWidth, UiTheme::baseHeight);
        for (int i = 0; i < 20; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.5f);
        juce::File file { juce::String (argv[1]) };
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat().writeImageToStream (image, out);
        std::cout << "snapshot " << file.getFullPathName() << std::endl;

        // v4.1: mikään näkyvä säädin ei saa mennä paneelinsa ulkopuolelle eikä toisen nupin päälle.
        std::function<void (juce::Component&)> audit = [&] (juce::Component& c)
        {
            for (int i = 0; i < c.getNumChildComponents(); ++i)
            {
                auto* child = c.getChildComponent (i);
                if (! child->isVisible())
                    continue;
                if (dynamic_cast<Panel*> (&c) != nullptr)
                {
                    const auto name = dynamic_cast<Panel&> (c).getTitle() + " #" + juce::String (i) + " " + child->getBounds().toString();
                    check (! child->getBounds().isEmpty() && c.getLocalBounds().contains (child->getBounds()), "UI bounds " + name);
                    for (int j = 0; j < i; ++j)
                        if (auto* other = c.getChildComponent (j); other->isVisible())
                        {
                            const auto overlap = child->getBounds().getIntersection (other->getBounds());
                            check (overlap.getWidth() <= 2 || overlap.getHeight() <= 2,
                                   "UI overlap " + name + " with #" + juce::String (j) + " " + other->getBounds().toString());
                        }
                }
                if (dynamic_cast<juce::GenericAudioProcessorEditor*> (child) == nullptr)
                    audit (*child);
            }
        };
        audit (*editor);

        // I-120: RND ja NUDGE jättävät lukitun oskillaattorin ja siihen tulevan FM:n rauhaan.
        for (const juce::String name : { "RND", "NUDGE" })
        {
            juce::TextButton* button = nullptr;
            std::function<void (juce::Component&)> find = [&] (juce::Component& c)
            {
                if (auto* b = dynamic_cast<juce::TextButton*> (&c); b != nullptr && b->getButtonText() == name)
                    button = b;
                for (auto* child : c.getChildren())
                    find (*child);
            };
            find (*editor);
            check (button != nullptr, name + " button found");
            if (button == nullptr)
                continue;
            setReal (*processor, Param::osc3Lock, 1.0f);
            setReal (*processor, Param::fmDepth23, 1.5f);
            setReal (*processor, Param::fmDepth45, 1.5f);
            setReal (*processor, Param::fmDepth34, 0.0f);
            auto& apvts = dynamic_cast<AvaruusradioProcessor&> (*processor).apvts;
            auto values = [&apvts]
            {
                std::vector<float> v;
                for (const auto& p : paramTable)
                    v.push_back (apvts.getParameter (p.id)->getValue());
                return v;
            };
            const auto before = values();
            button->onClick();
            const auto after = values();
            auto changed = [&] (Param p) { return std::abs (before[static_cast<std::size_t> (p)] - after[static_cast<std::size_t> (p)]) > 1.0e-6f; };
            check (! changed (Param::osc3Freq) && ! changed (Param::osc3Wave) && ! changed (Param::osc3Range) && ! changed (Param::fmDepth23),
                   name + " keeps the locked oscillator");
            check (changed (Param::osc2Freq) && changed (Param::osc5Freq) && changed (Param::fmDepth45), name + " moves the others");
            if (name == "NUDGE")
                check (std::abs (before[static_cast<std::size_t> (Param::osc2Freq)] - after[static_cast<std::size_t> (Param::osc2Freq)]) <= 0.051f
                       && ! changed (Param::fmDepth34), "NUDGE is small and keeps zero depths at zero");
        }
        setReal (*processor, Param::osc3Lock, 0.0f);

        // I-101: ruudukko avautuu, sisältää kaikki vaihtoehdot, mahtuu sivulle ja valinta menee perille.
        {
            std::vector<ModBox*> boxes;
            ModPicker* picker = nullptr;
            std::function<void (juce::Component&)> find = [&] (juce::Component& c)
            {
                if (auto* b = dynamic_cast<ModBox*> (&c)) boxes.push_back (b);
                if (auto* m = dynamic_cast<ModPicker*> (&c)) picker = m;
                for (auto* child : c.getChildren()) find (*child);
            };
            find (*editor);
            check (picker != nullptr && boxes.size() == static_cast<std::size_t> (2 * numModSlots + numEnvelopes + numLfos), "mod picker found");
            setReal (*processor, Param::lfo1Amount, 25.0f);
            int shot = 0;
            for (auto* box : boxes)
            {
                box->showPopup();
                check (picker->isVisible() && picker->getNumChildComponents() == (box->isTarget() ? numModTargets : numModSources),
                       "picker cells " + box->title);
                for (int i = 0; i < picker->getNumChildComponents(); ++i)
                {
                    const auto r = picker->getChildComponent (i)->getBounds();
                    check (picker->getLocalBounds().contains (r), "picker bounds " + r.toString());
                    for (int j = 0; j < i; ++j)
                        check (! r.intersects (picker->getChildComponent (j)->getBounds()), "picker overlap");
                }
                if (argc > 4 && (box->title == "MOD 1" || box->title == "LFO 1"))
                {
                    const auto pickerFile = juce::File (juce::String (argv[4])).getChildFile ("picker" + juce::String (++shot) + ".png");
                    pickerFile.deleteFile();
                    juce::FileOutputStream pickerOut (pickerFile);
                    juce::PNGImageFormat().writeImageToStream (editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.5f), pickerOut);
                }
                // Jokainen nappi valitsee juuri sen vaihtoehdon, jonka nimi on tooltipissä.
                const int count = picker->getNumChildComponents();
                std::set<int> ids;
                for (int i = 0; i < count; ++i)
                {
                    box->showPopup();
                    auto* cell = dynamic_cast<juce::TextButton*> (picker->getChildComponent (i));
                    const auto expected = cell->getTooltip().upToFirstOccurrenceOf ("\n", false, false);
                    cell->onClick();
                    ids.insert (box->getSelectedId());
                    check (! picker->isVisible() && (box->getText() == expected || box->getSelectedId() == 1), "picker selects " + expected);
                }
                check (static_cast<int> (ids.size()) == count, "picker reaches every choice " + box->title);
                box->setSelectedId (box->title == "MOD 2" && box->isTarget() ? 56 : 1, juce::sendNotificationSync);
            }
        }

        // Kaikki moottorin MOD-kohteet ja -lähteet löytyvät valikoista (puuttuivat v4.0:ssa).
        int fullMenus = 0;
        std::function<void (juce::Component&)> countMenus = [&] (juce::Component& c)
        {
            if (auto* box = dynamic_cast<juce::ComboBox*> (&c))
                if (dynamic_cast<Panel*> (box->getParentComponent()) != nullptr
                    && (box->getNumItems() == numModTargets || box->getNumItems() == numModSources))
                    ++fullMenus;
            for (auto* child : c.getChildren())
                if (dynamic_cast<juce::GenericAudioProcessorEditor*> (child) == nullptr)
                    countMenus (*child);
        };
        countMenus (*editor);
        check (fullMenus == 2 * numModSlots + numEnvelopes + numLfos, "MOD menus complete: " + juce::String (fullMenus));

        if (argc > 3)
        {
            // MIXER-sivu (v4 build 3) omana kuvanaan.
            setReal (*processor, Param::rx1Type, 1.0f);
            setReal (*processor, Param::rx2Type, 9.0f);
            MixerPage page (dynamic_cast<AvaruusradioProcessor&> (*processor));
            page.setSize (UiTheme::baseWidth - 20, UiTheme::baseHeight - 80);
            for (int i = 0; i < 10; ++i)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
            auto image3 = page.createComponentSnapshot (page.getLocalBounds(), true, 1.0f);
            juce::File file3 { juce::String (argv[3]) };
            file3.deleteFile();
            juce::FileOutputStream out3 (file3);
            juce::PNGImageFormat().writeImageToStream (image3, out3);
            setReal (*processor, Param::rx1Type, 0.0f);
            setReal (*processor, Param::rx2Type, 0.0f);
        }
        if (argc > 4)
        {
            // v4.1: pääsivu jokaisella teemalla (argv[4] = kansio).
            for (const auto& theme : UiTheme::themeNames())
            {
                UiTheme::setTheme (theme);
                for (int i = 0; i < 4; ++i)
                    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
                check (UiTheme::contrast (UiTheme::text, UiTheme::panel) >= 4.5f && UiTheme::contrast (UiTheme::value, UiTheme::panel) >= 4.4f
                       && UiTheme::contrast (UiTheme::muted, UiTheme::panel) >= 4.4f && UiTheme::contrast (UiTheme::buttonOnText, UiTheme::buttonOn) >= 4.5f,
                       "theme contrast " + theme);
                const auto themeFile = juce::File (juce::String (argv[4])).getChildFile (theme.replaceCharacter (' ', '_') + ".png");
                themeFile.deleteFile();
                juce::FileOutputStream themeOut (themeFile);
                juce::PNGImageFormat().writeImageToStream (editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f), themeOut);
            }
            UiTheme::setTheme ("RADIO");
            juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
        }
        // v4.1: elävät näytöt. Ääni ja ajastimet käyvät vuorotellen kuten DAWissa.
        // argv[6] = pilkuilla erotetut presettien numerot, joista otetaan MAIN- ja FLOW-kuvat.
        if (argc > 6)
        {
            auto press = [&] (const juce::String& name)
            {
                std::function<bool (juce::Component&)> find = [&] (juce::Component& c)
                {
                    if (auto* b = dynamic_cast<juce::TextButton*> (&c); b != nullptr && b->getButtonText() == name && b->onClick)
                    {
                        b->setToggleState (true, juce::dontSendNotification);
                        b->onClick();
                        return true;
                    }
                    for (auto* child : c.getChildren())
                        if (find (*child))
                            return true;
                    return false;
                };
                check (find (*editor), "button " + name);
            };
            for (const auto& number : juce::StringArray::fromTokens (juce::String (argv[6]), ",", ""))
            {
                processor->setCurrentProgram (number.getIntValue());
                for (const juce::String tab : { "MAIN", "FLOW" })
                {
                    press (tab);
                    for (int i = 0; i < 25; ++i)
                    {
                        run (*processor, 0.04);
                        juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
                    }
                    const auto file3 = juce::File (juce::String (argv[4])).getChildFile (tab + "_" + number + ".png");
                    file3.deleteFile();
                    juce::FileOutputStream out3 (file3);
                    juce::PNGImageFormat().writeImageToStream (editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.5f), out3);
                }
            }
           #if AVARUUSRADIO_DEV_TOOLS
            // DELETE: preset katoaa valikosta, seuraava latautuu, ohjelmien määrä ei muutu.
            press ("MAIN");
            processor->setCurrentProgram (20);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
            const int programs = processor->getNumPrograms();
            press ("DELETE");
            check (processor->getNumPrograms() == programs && processor->getCurrentProgram() != 20, "DELETE moves on, now "
                   + processor->getProgramName (processor->getCurrentProgram()));
            // Palautus: testi ei jätä jälkeä käyttäjän asetuksiin.
            if (auto* window = dynamic_cast<AvaruusradioEditor*> (editor))
                window->restorePreset (processor->getProgramName (20));
            check (processor->getCurrentProgram() == 20, "UNDO restores the deleted preset");
           #endif
            press ("MAIN");
        }
        if (argc > 2)
        {
            // Soiva preset, jossa modulaatio on käytössä, jotta paneelit eivät ole himmeinä.
            processor->setCurrentProgram (argc > 5 ? juce::String (argv[5]).getIntValue() : 0);
            run (*processor, 1.0);
            // Toinen kuva: STEPS + ENV-välilehdet 2/4 + MIXER ei (pääsivu riittää).
            setReal (*processor, Param::lfo1ModeV4, 3.0f);
            setReal (*processor, Param::lfo2ModeV4, 2.0f);
            setReal (*processor, Param::lfo2Sync, 1.0f);
            for (int i = 0; i < 10; ++i)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
            auto image2 = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.5f);
            juce::File file2 { juce::String (argv[2]) };
            file2.deleteFile();
            juce::FileOutputStream out2 (file2);
            juce::PNGImageFormat().writeImageToStream (image2, out2);
        }
    }

    if (auto* ed = processor->getActiveEditor())
        delete ed;
    processor->releaseResources();
    std::cout << (failures == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}
