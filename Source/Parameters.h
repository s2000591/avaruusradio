#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cstddef>
#include <span>
#include <string_view>

// -----------------------------------------------------------------------------
// Parametri-ID:t.
// Nämä merkkijonot tallentuvat DAW-projekteihin ja preseteihin. Ne ovat
// PYSYVIÄ: niitä ei koskaan muuteta, poisteta eikä käytetä uudelleen.
// Uusia saa lisätä.
// -----------------------------------------------------------------------------
namespace ParamIDs
{
    inline constexpr const char* volume    = "volume";
    inline constexpr const char* frequency = "frequency";
    inline constexpr const char* gateMode  = "gateMode";
    inline constexpr const char* attack    = "attack";
    inline constexpr const char* release   = "release";
    inline constexpr const char* osc2Freq  = "osc2Freq";
    inline constexpr const char* osc3Freq  = "osc3Freq";
    inline constexpr const char* osc4Freq  = "osc4Freq";
    inline constexpr const char* osc5Freq  = "osc5Freq";
    inline constexpr const char* osc6Freq  = "osc6Freq";
    inline constexpr const char* oscRange  = "oscRange";
    inline constexpr const char* fmDepth12 = "fmDepth12";
    inline constexpr const char* fmDepth23 = "fmDepth23";
    inline constexpr const char* fmDepth34 = "fmDepth34";
    inline constexpr const char* fmDepth45 = "fmDepth45";
    inline constexpr const char* fmDepth56 = "fmDepth56";
    inline constexpr const char* chaos     = "chaos";
    inline constexpr const char* tune      = "tune";
    inline constexpr const char* gateAIn1  = "gateAIn1";
    inline constexpr const char* gateAIn2  = "gateAIn2";
    inline constexpr const char* gateAType = "gateAType";
    inline constexpr const char* gateBIn1  = "gateBIn1";
    inline constexpr const char* gateBIn2  = "gateBIn2";
    inline constexpr const char* gateBType = "gateBType";
    inline constexpr const char* oscLevel  = "oscLevel";
    inline constexpr const char* logicLevel = "logicLevel";
    inline constexpr const char* regClock  = "regClock";
    inline constexpr const char* regData   = "regData";
    inline constexpr const char* regLoop   = "regLoop";
    inline constexpr const char* regSlew   = "regSlew";
    inline constexpr const char* dacLevel  = "dacLevel";
    inline constexpr const char* osc2Range = "osc2Range";
    inline constexpr const char* osc3Range = "osc3Range";
    inline constexpr const char* osc4Range = "osc4Range";
    inline constexpr const char* osc5Range = "osc5Range";
    inline constexpr const char* osc6Range = "osc6Range";
    inline constexpr const char* fbASource = "fbASource";
    inline constexpr const char* fbADest   = "fbADest";
    inline constexpr const char* fbAAmount = "fbAAmount";
    inline constexpr const char* fbBSource = "fbBSource";
    inline constexpr const char* fbBDest   = "fbBDest";
    inline constexpr const char* fbBAmount = "fbBAmount";
    inline constexpr const char* fbASrcOsc1    = "fbASrcOsc1";
    inline constexpr const char* fbASrcOsc2    = "fbASrcOsc2";
    inline constexpr const char* fbASrcOsc3    = "fbASrcOsc3";
    inline constexpr const char* fbASrcOsc4    = "fbASrcOsc4";
    inline constexpr const char* fbASrcOsc5    = "fbASrcOsc5";
    inline constexpr const char* fbASrcOsc6    = "fbASrcOsc6";
    inline constexpr const char* fbASrcGateA   = "fbASrcGateA";
    inline constexpr const char* fbASrcGateB   = "fbASrcGateB";
    inline constexpr const char* fbASrcDac     = "fbASrcDac";
    inline constexpr const char* fbADstOsc1    = "fbADstOsc1";
    inline constexpr const char* fbADstOsc2    = "fbADstOsc2";
    inline constexpr const char* fbADstOsc3    = "fbADstOsc3";
    inline constexpr const char* fbADstOsc4    = "fbADstOsc4";
    inline constexpr const char* fbADstOsc5    = "fbADstOsc5";
    inline constexpr const char* fbADstOsc6    = "fbADstOsc6";
    inline constexpr const char* fbBSrcOsc1    = "fbBSrcOsc1";
    inline constexpr const char* fbBSrcOsc2    = "fbBSrcOsc2";
    inline constexpr const char* fbBSrcOsc3    = "fbBSrcOsc3";
    inline constexpr const char* fbBSrcOsc4    = "fbBSrcOsc4";
    inline constexpr const char* fbBSrcOsc5    = "fbBSrcOsc5";
    inline constexpr const char* fbBSrcOsc6    = "fbBSrcOsc6";
    inline constexpr const char* fbBSrcGateA   = "fbBSrcGateA";
    inline constexpr const char* fbBSrcGateB   = "fbBSrcGateB";
    inline constexpr const char* fbBSrcDac     = "fbBSrcDac";
    inline constexpr const char* fbBDstOsc1    = "fbBDstOsc1";
    inline constexpr const char* fbBDstOsc2    = "fbBDstOsc2";
    inline constexpr const char* fbBDstOsc3    = "fbBDstOsc3";
    inline constexpr const char* fbBDstOsc4    = "fbBDstOsc4";
    inline constexpr const char* fbBDstOsc5    = "fbBDstOsc5";
    inline constexpr const char* fbBDstOsc6    = "fbBDstOsc6";
    inline constexpr const char* tap           = "tap";
    inline constexpr const char* tapOsc1       = "tapOsc1";
    inline constexpr const char* tapOsc2       = "tapOsc2";
    inline constexpr const char* tapOsc3       = "tapOsc3";
    inline constexpr const char* tapOsc4       = "tapOsc4";
    inline constexpr const char* tapOsc5       = "tapOsc5";
    inline constexpr const char* tapOsc6       = "tapOsc6";
    inline constexpr const char* tapAll        = "tapAll";
    inline constexpr const char* driftAmount   = "driftAmount";
    inline constexpr const char* driftRate     = "driftRate";
    inline constexpr const char* aliasMode     = "aliasMode";
    inline constexpr const char* tunerFreq     = "tunerFreq";
    inline constexpr const char* tunerReso     = "tunerReso";
    inline constexpr const char* tunerMode     = "tunerMode";
    inline constexpr const char* tunerDrift    = "tunerDrift";

    // Versio 2: modulaatiopaikat MOD 1 / MOD 2 (21.11.2026, M-36; kehittäjä hyväksyi ID:t).
    inline constexpr const char* mod1From   = "mod1From";
    inline constexpr const char* mod1To     = "mod1To";
    inline constexpr const char* mod1Amount = "mod1Amount";
    inline constexpr const char* mod1Smooth = "mod1Smooth";
    inline constexpr const char* mod2From   = "mod2From";
    inline constexpr const char* mod2To     = "mod2To";
    inline constexpr const char* mod2Amount = "mod2Amount";
    inline constexpr const char* mod2Smooth = "mod2Smooth";

    // Versio 2: aaltomuodot (22.11.2026, I-075). Oskillaattorikohtainen valinta
    // SQR / W1 / W2 ja kaksi yhteistä aaltomuotolohkoa WAVE 1 ja WAVE 2.
    inline constexpr const char* osc1Wave   = "osc1Wave";
    inline constexpr const char* osc2Wave   = "osc2Wave";
    inline constexpr const char* osc3Wave   = "osc3Wave";
    inline constexpr const char* osc4Wave   = "osc4Wave";
    inline constexpr const char* osc5Wave   = "osc5Wave";
    inline constexpr const char* osc6Wave   = "osc6Wave";
    inline constexpr const char* wave1Shape = "wave1Shape";
    inline constexpr const char* wave1Skew  = "wave1Skew";
    inline constexpr const char* wave2Shape = "wave2Shape";
    inline constexpr const char* wave2Skew  = "wave2Skew";

    // Versio 2: FM-tyyppi EXP / LIN / TZ (22.11.2026, I-079).
    inline constexpr const char* fmMode     = "fmMode";

    // Versio 2: rekisterin parannukset (22.11.2026, I-081, I-083).
    inline constexpr const char* regClockDiv = "regClockDiv";
    inline constexpr const char* regDataDiv  = "regDataDiv";
    inline constexpr const char* regLength   = "regLength";

    // Versio 2: DAC → viritys kvantisoituna (22.11.2026, I-084).
    inline constexpr const char* dacPitchTarget = "dacPitchTarget";
    inline constexpr const char* dacPitchRange  = "dacPitchRange";
    inline constexpr const char* dacPitchScale  = "dacPitchScale";

    // Versio 2: envelopet ENV 1 DECAY ja ENV 2 AHD (22.11.2026, v2 askel 2).
    inline constexpr const char* env1Decay  = "env1Decay";
    inline constexpr const char* env1Random = "env1Random";
    inline constexpr const char* env1Target = "env1Target";
    inline constexpr const char* env1Amount = "env1Amount";
    inline constexpr const char* env2Attack = "env2Attack";
    inline constexpr const char* env2Hold   = "env2Hold";
    inline constexpr const char* env2Decay  = "env2Decay";
    inline constexpr const char* env2Target = "env2Target";
    inline constexpr const char* env2Amount = "env2Amount";

    // Versio 2: stereo (22.11.2026, v2 askel 4 / M-34): kaksi moottoria L ja R.
    inline constexpr const char* stereoSpread   = "stereoSpread";
    inline constexpr const char* stereoCoupling = "stereoCoupling";
    inline constexpr const char* stereoMono     = "stereoMono";

    // Versio 2: lähtömiksauksen tila SUM / DIFF (difference rectifier, M-44).
    inline constexpr const char* mixMode        = "mixMode";

    // Versio 2: FLEX = AUTOMATA-soluautomaatti (22.11.2026, M-44).
    inline constexpr const char* flexRule       = "flexRule";
    inline constexpr const char* flexClock      = "flexClock";
    inline constexpr const char* flexClockDiv   = "flexClockDiv";
    inline constexpr const char* flexTap        = "flexTap";
    inline constexpr const char* flexTrigTarget = "flexTrigTarget";

    // Versio 2 viimeistely: ENV 2:n oma Tap-solu (I-098, 23.11.2026).
    inline constexpr const char* flexTap2       = "flexTap2";

    // --- Versio 3 (29.11.2026, M-50, M-56) ------------------------------------------
    // Envelopet: jokaisella Mode (DECAY / AHD / LOOP / BOUNCE) ja kaikki aikanupit.
    // ENV 1:ltä puuttuivat Attack ja Hold, ENV 2:lta Random; ENV 3 ja 4 ovat uusia (I-102).
    inline constexpr const char* env1Mode   = "env1Mode";
    inline constexpr const char* env1Attack = "env1Attack";
    inline constexpr const char* env1Hold   = "env1Hold";
    inline constexpr const char* env2Mode   = "env2Mode";
    inline constexpr const char* env2Random = "env2Random";
    inline constexpr const char* env3Mode   = "env3Mode";
    inline constexpr const char* env3Attack = "env3Attack";
    inline constexpr const char* env3Hold   = "env3Hold";
    inline constexpr const char* env3Decay  = "env3Decay";
    inline constexpr const char* env3Random = "env3Random";
    inline constexpr const char* env3Target = "env3Target";
    inline constexpr const char* env3Amount = "env3Amount";
    inline constexpr const char* env4Mode   = "env4Mode";
    inline constexpr const char* env4Attack = "env4Attack";
    inline constexpr const char* env4Hold   = "env4Hold";
    inline constexpr const char* env4Decay  = "env4Decay";
    inline constexpr const char* env4Random = "env4Random";
    inline constexpr const char* env4Target = "env4Target";
    inline constexpr const char* env4Amount = "env4Amount";

    // LFO 1 ja LFO 2 (I-103, I-105): Mode CLASSIC / BEZIER / SWELL / STEPS.
    // Shape ja Morph ovat moodikohtaisia (nimi vaihtuu moodin mukaan).
    inline constexpr const char* lfo1Mode   = "lfo1Mode";
    inline constexpr const char* lfo1Rate   = "lfo1Rate";
    inline constexpr const char* lfo1Sync   = "lfo1Sync";
    inline constexpr const char* lfo1Div    = "lfo1Div";
    inline constexpr const char* lfo1Shape  = "lfo1Shape";
    inline constexpr const char* lfo1Morph  = "lfo1Morph";
    inline constexpr const char* lfo1Target = "lfo1Target";
    inline constexpr const char* lfo1Amount = "lfo1Amount";
    inline constexpr const char* lfo1Trig   = "lfo1Trig";
    inline constexpr const char* lfo1Clock  = "lfo1Clock";
    inline constexpr const char* lfo1Length = "lfo1Length";
    inline constexpr const char* lfo1Step1  = "lfo1Step1";
    inline constexpr const char* lfo1Step2  = "lfo1Step2";
    inline constexpr const char* lfo1Step3  = "lfo1Step3";
    inline constexpr const char* lfo1Step4  = "lfo1Step4";
    inline constexpr const char* lfo1Step5  = "lfo1Step5";
    inline constexpr const char* lfo1Step6  = "lfo1Step6";
    inline constexpr const char* lfo1Step7  = "lfo1Step7";
    inline constexpr const char* lfo1Step8  = "lfo1Step8";
    inline constexpr const char* lfo2Mode   = "lfo2Mode";
    inline constexpr const char* lfo2Rate   = "lfo2Rate";
    inline constexpr const char* lfo2Sync   = "lfo2Sync";
    inline constexpr const char* lfo2Div    = "lfo2Div";
    inline constexpr const char* lfo2Shape  = "lfo2Shape";
    inline constexpr const char* lfo2Morph  = "lfo2Morph";
    inline constexpr const char* lfo2Target = "lfo2Target";
    inline constexpr const char* lfo2Amount = "lfo2Amount";
    inline constexpr const char* lfo2Trig   = "lfo2Trig";
    inline constexpr const char* lfo2Clock  = "lfo2Clock";
    inline constexpr const char* lfo2Length = "lfo2Length";
    inline constexpr const char* lfo2Step1  = "lfo2Step1";
    inline constexpr const char* lfo2Step2  = "lfo2Step2";
    inline constexpr const char* lfo2Step3  = "lfo2Step3";
    inline constexpr const char* lfo2Step4  = "lfo2Step4";
    inline constexpr const char* lfo2Step5  = "lfo2Step5";
    inline constexpr const char* lfo2Step6  = "lfo2Step6";
    inline constexpr const char* lfo2Step7  = "lfo2Step7";
    inline constexpr const char* lfo2Step8  = "lfo2Step8";

    // TRIGGER-paneelin kohde (I-104): korvaa flexTrigTargetin, jonka listaan ei voinut
    // lisätä ENV 3/4:ää (valintalistan pidentäminen siirtäisi tallennetut 0–1-arvot).
    // Vanha tila muunnetaan latauksessa (stateVersion 2).
    inline constexpr const char* trigDest   = "trigDest";

    // Globaali pulssinleveys SQR-oskillaattoreille (I-117).
    inline constexpr const char* pulseWidth = "pulseWidth";

    // Oskillaattorin virityslukko (I-091): lukittu ei seuraa Tunea.
    inline constexpr const char* osc1Lock   = "osc1Lock";
    inline constexpr const char* osc2Lock   = "osc2Lock";
    inline constexpr const char* osc3Lock   = "osc3Lock";
    inline constexpr const char* osc4Lock   = "osc4Lock";
    inline constexpr const char* osc5Lock   = "osc5Lock";
    inline constexpr const char* osc6Lock   = "osc6Lock";

    // MIXER-sivu (I-099): oskillaattorikohtaiset tasot (eivät MOD-kohteita).
    inline constexpr const char* osc1Level  = "osc1Level";
    inline constexpr const char* osc2Level  = "osc2Level";
    inline constexpr const char* osc3Level  = "osc3Level";
    inline constexpr const char* osc4Level  = "osc4Level";
    inline constexpr const char* osc5Level  = "osc5Level";
    inline constexpr const char* osc6Level  = "osc6Level";

    // Morph (v3 build 2, M-49): XY-asento neljän snapshotin (A–D) välillä ja Glide.
    inline constexpr const char* morphX     = "morphX";
    inline constexpr const char* morphY     = "morphY";
    inline constexpr const char* morphGlide = "morphGlide";

    // --- Versio 4, build 1: logiikka ja rekisteri -------------------------------
    // Porttien jakaja (Dichotomy Paradox -henkinen): jakaa In 2 -tulon ÷1…÷16.
    inline constexpr const char* gateADiv    = "gateADiv";
    inline constexpr const char* gateBDiv    = "gateBDiv";
    // Rekisterin kello- ja datalähde (I-005, I-085). OSC = vanhat Clock/Data-nupit.
    inline constexpr const char* regClockSrc = "regClockSrc";
    inline constexpr const char* regDataSrc  = "regDataSrc";
    inline constexpr const char* regSyncDiv  = "regSyncDiv";   // SYNC-kellon tahtijako
    inline constexpr const char* regLoopMode = "regLoopMode";  // LOCK / XOR (I-028)
    inline constexpr const char* regMode     = "regMode";      // DIGITAL / ANALOG (I-003)
    // Rekisterin bitti lähdöksi (I-086): MOD-lähde REG BIT ja laukaisu.
    inline constexpr const char* regBitOut   = "regBitOut";
    inline constexpr const char* regBitTrig  = "regBitTrig";
    // Takaisinkytkentä logiikkaan (I-004): häiritsee porttien ja rekisterin tuloja.
    inline constexpr const char* fbALogic    = "fbALogic";
    inline constexpr const char* fbBLogic    = "fbBLogic";

    // --- Versio 4, build 2: modulaattorit ------------------------------------------
    // LFO- ja envelope-moodien listat pitenivät (PENDULUM, LORENZ, S&H). Valintalistan
    // pidentäminen siirtäisi tallennetut 0–1-arvot, joten moodit ovat uusia parametreja;
    // vanhat (lfo1Mode…, env1Mode…) jäävät taulukkoon ja muunnetaan latauksessa (stateVersion 3).
    inline constexpr const char* lfo1ModeV4  = "lfo1ModeV4";
    inline constexpr const char* lfo2ModeV4  = "lfo2ModeV4";
    inline constexpr const char* env1ModeV4  = "env1ModeV4";
    inline constexpr const char* env2ModeV4  = "env2ModeV4";
    inline constexpr const char* env3ModeV4  = "env3ModeV4";
    inline constexpr const char* env4ModeV4  = "env4ModeV4";
    // S&H-lähde envelopeille.
    inline constexpr const char* env1ShSource = "env1ShSource";
    inline constexpr const char* env2ShSource = "env2ShSource";
    inline constexpr const char* env3ShSource = "env3ShSource";
    inline constexpr const char* env4ShSource = "env4ShSource";
    // TRIGGER-paneelin moodit (AUTOMATA / COMPARE / LIFE / EUCLID / CHANCE) ja kello.
    inline constexpr const char* trigMode      = "trigMode";
    inline constexpr const char* trigClockSrc  = "trigClockSrc";
    inline constexpr const char* trigSyncDiv   = "trigSyncDiv";
    inline constexpr const char* trigCmpSource = "trigCmpSource";
    inline constexpr const char* trigThreshold = "trigThreshold";
    inline constexpr const char* trigHyst      = "trigHyst";
    inline constexpr const char* trigWindow    = "trigWindow";
    inline constexpr const char* trigSteps     = "trigSteps";
    inline constexpr const char* trigHits      = "trigHits";
    inline constexpr const char* trigRotate    = "trigRotate";
    inline constexpr const char* trigChance    = "trigChance";
    // Drift: kaaostyyppi, Character ja Spread.
    inline constexpr const char* driftType      = "driftType";
    inline constexpr const char* driftCharacter = "driftCharacter";
    inline constexpr const char* driftSpread    = "driftSpread";

    // --- Versio 4, build 3: mikseri ja efektit ------------------------------------
    // Oskillaattorikohtainen panorointi (MIXER-sivu).
    inline constexpr const char* osc1Pan = "osc1Pan";
    inline constexpr const char* osc2Pan = "osc2Pan";
    inline constexpr const char* osc3Pan = "osc3Pan";
    inline constexpr const char* osc4Pan = "osc4Pan";
    inline constexpr const char* osc5Pan = "osc5Pan";
    inline constexpr const char* osc6Pan = "osc6Pan";
    // Kaksi RX-efektipaikkaa (efektit kirjastosta s2000591/kirjasto, RadioFx.h).
    inline constexpr const char* rx1Type = "rx1Type";
    inline constexpr const char* rx1Mix  = "rx1Mix";
    inline constexpr const char* rx1A    = "rx1A";
    inline constexpr const char* rx1B    = "rx1B";
    inline constexpr const char* rx2Type = "rx2Type";
    inline constexpr const char* rx2Mix  = "rx2Mix";
    inline constexpr const char* rx2A    = "rx2A";
    inline constexpr const char* rx2B    = "rx2B";

    // --- Versio 4, build 4: PLL-radiovirittin Tunerin tilana -------------------------
    inline constexpr const char* tunerType = "tunerType";   // SVF / PLL
    inline constexpr const char* receiverMode = "receiverMode";

    // --- Versio 4.1: porttien omat tasot (I-107) ---------------------------------------
    inline constexpr const char* gateALevel = "gateALevel";
    inline constexpr const char* gateBLevel = "gateBLevel";
}

// Pluginin tilan versionumero. Tallentuu projektiin; nostetaan, jos tilan
// rakenne muuttuu niin, että vanhaa tilaa pitää muuntaa latauksessa.
// 2 (v3, 29.11.2026): flexTrigTarget -> trigDest (muunnos applyStateXml:ssä).
// 3 (v4, 30.11.2026): LFO- ja envelope-moodit uusiin parametreihin (…ModeV4).
inline constexpr int stateVersion = 3;

// -----------------------------------------------------------------------------
// Parametritaulukko: AINOA paikka, jossa parametrit kuvataan.
//
// DAW näkee jokaisen parametrin 0–1-arvona ja tallentaa projektiin vain sen.
// Muunnos todelliseksi arvoksi (Hz, s, %) tehdään omassa koodissa tämän
// taulukon perusteella (toRealValue / toNormalised). Siksi alueita voi
// myöhemmin TUNE-työkalulla muuttaa ilman, että DAW sekoaa. Alueet lukitaan
// ennen julkaisua, koska automaatio tallentuu 0–1-asentoina.
//
// Käyrän muoto tulee keskiarvosta (arvo nupin keskiasennossa, 0,5):
//   - keskiarvo min:n ja max:n puolivälissä  -> lineaarinen
//   - keskiarvo = sqrt(min * max)            -> täsmälleen logaritminen
//   - muut                                   -> eksponenttikäyrä, joka kulkee
//                                               min:n, keskiarvon ja max:n kautta
//
// Valintaparametri (esim. GATE/DRONE): choices = "GATE|DRONE", min = 0,
// max = vaihtoehtojen määrä - 1, step = 1. Todellinen arvo on valinnan
// indeksi (0, 1, ...). DAW näkee senkin 0–1-arvona, porrastettuna.
// -----------------------------------------------------------------------------
struct ParamSpec
{
    const char* id;
    int versionHint;          // JUCE/VST3:n versiovihje, asetetaan kerran kun parametri lisätään
    const char* name;         // näyttönimi (saa muuttaa; ID:tä ei)
    float minValue;
    float maxValue;
    float centreValue;        // käyrän muoto, ks. yllä
    float step;               // arvon askel todellisissa yksiköissä; 0 = portaaton
    float defaultValue;       // todellisissa yksiköissä
    const char* unit;         // näytetään arvon perässä, esim. "Hz"
    float smoothingSeconds;   // SmoothedValue-pehmennyksen kesto äänikoodissa
    const char* choices = nullptr; // valintaparametrin vaihtoehdot "A|B|C"; nullptr = jatkuva

    // Vaihtoehtoinen alue, jota käytetään, kun oskillaattorien Range = LO.
    // nullptr = parametrilla on vain yksi alue. (Nupin 0–1-asento säilyy,
    // vain sen tulkinta vaihtuu.)
    const ParamSpec* lowRange = nullptr;

    // Skannausnuppi (takaisinkytkennän Source/Dest): arvo 0–100 % on paikka
    // nimettyjen kohtien "A|B|C" välillä; teksti näyttää nimet, esim.
    // "OSC 5 > OSC 6 40%". nullptr = tavallinen nuppi.
    const char* scanNames = nullptr;
};

// Oskillaattorien LO-alue (LFO-alue): 0,05–50 Hz, logaritminen
// (keskiarvo = sqrt(0,05 * 50) ≈ 1,58 Hz). Ei oma parametrinsa, vaan
// taajuusnuppien vaihtoehtoinen tulkinta.
inline constexpr ParamSpec oscFreqLowRange {
    "", 0, "", 0.05f, 50.0f, 1.5811388f, 0.0f, 1.0f, "Hz", 0.05f
};

// Valintalistat, joita useampi parametri käyttää.
inline constexpr const char* oscChoices      = "OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6";
inline constexpr const char* gateTypeChoices = "XOR|XNOR|AND|NAND|OR|NOR";   // järjestys = GateType
inline constexpr const char* offOnChoices    = "OFF|ON";                     // 0 = OFF, 1 = ON
inline constexpr const char* rangeChoices    = "LO|HI";                      // 0 = LO, 1 = HI
inline constexpr const char* waveChoices     = "SQR|W1|W2";                  // 0 = kantti (v1), 1 = WAVE 1, 2 = WAVE 2

// Rekisterin tulojen jakajat (I-081): näyttönimi ja jakaja samassa järjestyksessä.
inline constexpr const char* divChoices      = "1:1|/2|/3|/4|/5|/6|/8|/12|/16";
inline constexpr int divValues[] { 1, 2, 3, 4, 5, 6, 8, 12, 16 };
inline constexpr int numDivChoices = 9;
// Rekisterin pituus (I-083): 2–8 bittiä, indeksi 0 = 2 bittiä.
inline constexpr const char* lengthChoices   = "2|3|4|5|6|7|8";
// DAC → viritys (I-084): kohde (0 = pois, 1–6 = oskillaattori, 7 = kaikki) ja asteikko.
inline constexpr const char* dacPitchTargetChoices = "OFF|OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6|ALL";
inline constexpr const char* dacPitchScaleChoices  = "CHROM|MAJOR|MINOR|PENTA|5TH|OCT";

// Takaisinkytkennän lähteet (Trace) ja kohteet (Path) skannausjärjestyksessä.
inline constexpr const char* fbSourceNames   = "OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6|GATE A|GATE B|DAC";
inline constexpr const char* fbDestNames     = "OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6";
inline constexpr int numFeedbackSources = 9;
inline constexpr int numFeedbackDests = 6;

// Modulaatiopaikkojen (MOD 1/2) lähteet ja kohteet. JÄRJESTYS ON PYSYVÄ:
// DAW tallentaa valinnan 0–1-arvona, joten listan koko on varattu valmiiksi
// (lähteet 32, kohteet 64; "-" = vapaa paikka). Uudet vaihtoehdot korvaavat
// ensimmäisen "-":n, jolloin vanhat tallennukset osoittavat yhä oikeaan kohtaan.
inline constexpr int numModSourceSlots = 32;
inline constexpr int numModTargetSlots = 64;
// v3 (29.11.2026): lähteet 18–23 (ENV 3/4, LFO X/Y) ja kohteet 37–46 lisätty varattuihin paikkoihin.
inline constexpr int numModSources = 25;   // käytössä olevat (0 = NONE); v4: 24 REG BIT
inline constexpr int numModTargets = 63;   // build 2: 47–48 MORPH X / Y; v4 build 1: 49–54; v4 build 2: 55–59; v4 build 3: 60–61
inline constexpr const char* modSourceChoices = "NONE|OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6|GATE A|GATE B|DAC|DRIFT X|DRIFT Y|VELOCITY|MOD WHEEL|AFTERTOUCH|ENV 1|ENV 2|AUTOMATA|ENV 3|ENV 4|LFO 1 X|LFO 1 Y|LFO 2 X|LFO 2 Y|REG BIT|-|-|-|-|-|-|-";
inline constexpr const char* modTargetChoices = "NONE|OSC 1 FREQ|OSC 2 FREQ|OSC 3 FREQ|OSC 4 FREQ|OSC 5 FREQ|OSC 6 FREQ|FM 1>2|FM 2>3|FM 3>4|FM 4>5|FM 5>6|GLOBAL FM|TUNE|FB A SOURCE|FB A DEST|FB A AMOUNT|FB B SOURCE|FB B DEST|FB B AMOUNT|TAP|OSC LEVEL|LOGIC LEVEL|DAC LEVEL|LOOP|SLEW|TUNER FREQ|TUNER RESO|TUNER MODE|TUNER DRIFT|DRIFT AMOUNT|WAVE 1 SHAPE|WAVE 1 SKEW|WAVE 2 SHAPE|WAVE 2 SKEW|ENV 1 AMOUNT|ENV 2 AMOUNT|ENV 3 AMOUNT|ENV 4 AMOUNT|LFO 1 RATE|LFO 1 SHAPE|LFO 1 AMOUNT|LFO 2 RATE|LFO 2 SHAPE|LFO 2 AMOUNT|PULSE WIDTH|FM MODE|MORPH X|MORPH Y|GATE A TYPE|GATE B TYPE|GATE A DIV|GATE B DIV|FB A LOGIC|FB B LOGIC|DRIFT CHARACTER|DRIFT SPREAD|CMP THRESHOLD|CHANCE|EUCLID HITS|RX 1 A|RX 2 A|TUNER TYPE|-";

// v3: envelopejen ja LFO:jen valinnat.
inline constexpr const char* envModeChoices  = "DECAY|AHD|LOOP|BOUNCE";
inline constexpr const char* lfoModeChoices  = "CLASSIC|BEZIER|SWELL|STEPS";
inline constexpr const char* lfoDivChoices   = "8 BAR|4 BAR|2 BAR|1 BAR|1/2|1/4|1/8|1/16|1/4T|1/8T|1/16T";
inline constexpr double lfoDivBeats[] { 32.0, 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };   // neljäsosina
inline constexpr const char* lfoTrigChoices  = "OFF|ENV 1|ENV 2|ENV 3|ENV 4";
inline constexpr const char* lfoClockChoices = "RATE|AUTOMATA|MIDI|GATE A|GATE B";
inline constexpr const char* trigDestChoices = "OFF|ENV 1|ENV 2|ENV 3|ENV 4|ENV 1+2|ENV 3+4|RESET";
enum TrigDest : int { trigOff = 0, trigEnv1, trigEnv2, trigEnv3, trigEnv4, trigEnv12, trigEnv34, trigReset };

// v4 build 1: logiikka ja rekisteri.
inline constexpr const char* gateDivChoices    = "1:1|/2|/4|/8|/16";
inline constexpr int gateDivValues[] { 1, 2, 4, 8, 16 };
inline constexpr const char* regClockSrcChoices = "OSC|GATE A|GATE B|MIDI|SYNC";
enum RegClockSource : int { regClockOsc = 0, regClockGateA, regClockGateB, regClockMidi, regClockSync };
inline constexpr const char* regDataSrcChoices  = "OSC|GATE A|GATE B";
inline constexpr const char* regLoopModeChoices = "LOCK|XOR";
inline constexpr const char* regModeChoices     = "DIGITAL|ANALOG";
inline constexpr const char* regBitTrigChoices  = "OFF|ENV 1|ENV 2|ENV 3|ENV 4|RESET|AUTOMATA";
enum RegBitTrig : int { bitTrigOff = 0, bitTrigEnv1, bitTrigEnv2, bitTrigEnv3, bitTrigEnv4, bitTrigReset, bitTrigAutomata };

// v4 build 2: modulaattorit.
inline constexpr const char* lfoModeChoicesV4 = "CLASSIC|BEZIER|SWELL|STEPS|PENDULUM|LORENZ";
inline constexpr const char* envModeChoicesV4 = "DECAY|AHD|LOOP|BOUNCE|S&H";
inline constexpr const char* shSourceChoices  = "NOISE|OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6|GATE A|GATE B|DAC|DRIFT X|DRIFT Y|LFO 1 X|LFO 1 Y|LFO 2 X|LFO 2 Y|REG BIT";
enum ShSource : int { shNoise = 0, shOsc1, shOsc6 = 6, shGateA, shGateB, shDac, shDriftX, shDriftY,
                      shLfo1X, shLfo1Y, shLfo2X, shLfo2Y, shRegBit };
inline constexpr const char* trigModeChoices  = "AUTOMATA|COMPARE|LIFE|EUCLID|CHANCE";
enum TrigMode : int { trigModeAutomata = 0, trigModeCompare, trigModeLife, trigModeEuclid, trigModeChance };
inline constexpr const char* trigClockSrcChoices = "OSC|SYNC|MIDI|GATE A|GATE B";
enum TrigClockSource : int { trigClockOsc = 0, trigClockSync, trigClockMidi, trigClockGateA, trigClockGateB };
inline constexpr const char* trigCmpSourceChoices = "OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6|GATE A|GATE B|DAC|DRIFT X|DRIFT Y|LFO 1 X|LFO 1 Y|LFO 2 X|LFO 2 Y|ENV 1|ENV 2|ENV 3|ENV 4";
enum CmpSource : int { cmpOsc1 = 0, cmpOsc6 = 5, cmpGateA, cmpGateB, cmpDac, cmpDriftX, cmpDriftY,
                       cmpLfo1X, cmpLfo1Y, cmpLfo2X, cmpLfo2Y, cmpEnv1, cmpEnv2, cmpEnv3, cmpEnv4 };
inline constexpr const char* driftTypeChoices = "SLOTH|TRIPLE|HYPER|JERK|WELL";
// v4 build 3: RX-efektipaikkojen tyypit. JÄRJESTYS = kfx::RxType (kirjasto, RadioFx.h).
inline constexpr const char* rxTypeChoices = "OFF|EME|WHISTLER|SSB|AGC|LINK|SFERICS|JAMMER|DFS|DEMUX";

// TAP (kuuntelukohta ketjussa): OSC 1–6 ja ALL (kaikki summattuna).
inline constexpr const char* tapScanNames    = "OSC 1|OSC 2|OSC 3|OSC 4|OSC 5|OSC 6|ALL";
inline constexpr int numTapPositions = 7;

// Indeksi paramTable-taulukkoon. Järjestyksen PITÄÄ vastata taulukkoa.
// Uudet parametrit lisätään loppuun (jotkin hostit nojaavat järjestykseen).
enum class Param : std::size_t
{
    volume,
    frequency,      // = Osc 1:n taajuus (ID säilyy vanhana)
    gateMode,
    attack,
    release,
    osc2Freq,
    osc3Freq,
    osc4Freq,
    osc5Freq,
    osc6Freq,
    oscRange,
    fmDepth12,
    fmDepth23,
    fmDepth34,
    fmDepth45,
    fmDepth56,
    chaos,
    tune,
    gateAIn1,
    gateAIn2,
    gateAType,
    gateBIn1,
    gateBIn2,
    gateBType,
    oscLevel,
    logicLevel,
    regClock,
    regData,
    regLoop,
    regSlew,
    dacLevel,
    osc2Range,
    osc3Range,
    osc4Range,
    osc5Range,
    osc6Range,
    fbASource,
    fbADest,
    fbAAmount,
    fbBSource,
    fbBDest,
    fbBAmount,
    fbASrcOsc1,
    fbASrcOsc2,
    fbASrcOsc3,
    fbASrcOsc4,
    fbASrcOsc5,
    fbASrcOsc6,
    fbASrcGateA,
    fbASrcGateB,
    fbASrcDac,
    fbADstOsc1,
    fbADstOsc2,
    fbADstOsc3,
    fbADstOsc4,
    fbADstOsc5,
    fbADstOsc6,
    fbBSrcOsc1,
    fbBSrcOsc2,
    fbBSrcOsc3,
    fbBSrcOsc4,
    fbBSrcOsc5,
    fbBSrcOsc6,
    fbBSrcGateA,
    fbBSrcGateB,
    fbBSrcDac,
    fbBDstOsc1,
    fbBDstOsc2,
    fbBDstOsc3,
    fbBDstOsc4,
    fbBDstOsc5,
    fbBDstOsc6,
    tap,
    tapOsc1,
    tapOsc2,
    tapOsc3,
    tapOsc4,
    tapOsc5,
    tapOsc6,
    tapAll,
    driftAmount,
    driftRate,
    aliasMode,
    tunerFreq,
    tunerReso,
    tunerMode,
    tunerDrift,
    mod1From,
    mod1To,
    mod1Amount,
    mod1Smooth,
    mod2From,
    mod2To,
    mod2Amount,
    mod2Smooth,
    osc1Wave,
    osc2Wave,
    osc3Wave,
    osc4Wave,
    osc5Wave,
    osc6Wave,
    wave1Shape,
    wave1Skew,
    wave2Shape,
    wave2Skew,
    fmMode,
    regClockDiv,
    regDataDiv,
    regLength,
    dacPitchTarget,
    dacPitchRange,
    dacPitchScale,
    env1Decay,
    env1Random,
    env1Target,
    env1Amount,
    env2Attack,
    env2Hold,
    env2Decay,
    env2Target,
    env2Amount,
    stereoSpread,
    stereoCoupling,
    stereoMono,
    mixMode,
    flexRule,
    flexClock,
    flexClockDiv,
    flexTap,
    flexTrigTarget,
    flexTap2,
    // Versio 3
    env1Mode, env1Attack, env1Hold,
    env2Mode, env2Random,
    env3Mode, env3Attack, env3Hold, env3Decay, env3Random, env3Target, env3Amount,
    env4Mode, env4Attack, env4Hold, env4Decay, env4Random, env4Target, env4Amount,
    lfo1Mode, lfo1Rate, lfo1Sync, lfo1Div, lfo1Shape, lfo1Morph, lfo1Target, lfo1Amount,
    lfo1Trig, lfo1Clock, lfo1Length,
    lfo1Step1, lfo1Step2, lfo1Step3, lfo1Step4, lfo1Step5, lfo1Step6, lfo1Step7, lfo1Step8,
    lfo2Mode, lfo2Rate, lfo2Sync, lfo2Div, lfo2Shape, lfo2Morph, lfo2Target, lfo2Amount,
    lfo2Trig, lfo2Clock, lfo2Length,
    lfo2Step1, lfo2Step2, lfo2Step3, lfo2Step4, lfo2Step5, lfo2Step6, lfo2Step7, lfo2Step8,
    trigDest,
    pulseWidth,
    osc1Lock, osc2Lock, osc3Lock, osc4Lock, osc5Lock, osc6Lock,
    osc1Level, osc2Level, osc3Level, osc4Level, osc5Level, osc6Level,
    morphX, morphY, morphGlide,
    // Versio 4
    gateADiv, gateBDiv,
    regClockSrc, regDataSrc, regSyncDiv, regLoopMode, regMode, regBitOut, regBitTrig,
    fbALogic, fbBLogic,
    // Versio 4, build 2
    lfo1ModeV4, lfo2ModeV4, env1ModeV4, env2ModeV4, env3ModeV4, env4ModeV4,
    env1ShSource, env2ShSource, env3ShSource, env4ShSource,
    trigMode, trigClockSrc, trigSyncDiv, trigCmpSource, trigThreshold, trigHyst, trigWindow,
    trigSteps, trigHits, trigRotate, trigChance,
    driftType, driftCharacter, driftSpread,
    // Versio 4, build 3
    osc1Pan, osc2Pan, osc3Pan, osc4Pan, osc5Pan, osc6Pan,
    rx1Type, rx1Mix, rx1A, rx1B, rx2Type, rx2Mix, rx2A, rx2B,
    // Versio 4, build 4
    tunerType,
    receiverMode,
    // Versio 4.1
    gateALevel, gateBLevel,
    count
};

// HI-alue 50–5000 Hz, logaritminen: keskiarvo = sqrt(50 * 5000) = 500 Hz.
// (20.11.2026: alaraja 20 -> 50 Hz, jotta LO 0,05–50 Hz ja HI kohtaavat; Muutosloki M-19.)
inline constexpr std::array<ParamSpec, static_cast<std::size_t> (Param::count)> paramTable {{
    //  id                    ver  name          min     max       centre    step  default  unit  smoothing  choices       lowRange
    { ParamIDs::volume,       1,   "Volume",     0.0f,   1.0f,     0.5f,     0.0f, 0.25f,   "",   0.02f },
    { ParamIDs::frequency,    1,   "Osc 1 Freq", 50.0f,  5000.0f,  500.0f,   0.0f, 110.0f,  "Hz", 0.05f,      nullptr,      &oscFreqLowRange },
    { ParamIDs::gateMode,     1,   "Gate Mode",  0.0f,   1.0f,     0.5f,     1.0f, 0.0f,    "",   0.0f,       "GATE|DRONE" },
    { ParamIDs::attack,       1,   "Attack",     1.0f,   10000.0f, 100.0f,   0.0f, 10.0f,   "ms", 0.0f },
    { ParamIDs::release,      1,   "Release",    10.0f,  30000.0f, 500.0f,   0.0f, 200.0f,  "ms", 0.0f },
    { ParamIDs::osc2Freq,     1,   "Osc 2 Freq", 50.0f,  5000.0f,  500.0f,   0.0f, 147.0f,  "Hz", 0.05f,      nullptr,      &oscFreqLowRange },
    { ParamIDs::osc3Freq,     1,   "Osc 3 Freq", 50.0f,  5000.0f,  500.0f,   0.0f, 196.0f,  "Hz", 0.05f,      nullptr,      &oscFreqLowRange },
    { ParamIDs::osc4Freq,     1,   "Osc 4 Freq", 50.0f,  5000.0f,  500.0f,   0.0f, 262.0f,  "Hz", 0.05f,      nullptr,      &oscFreqLowRange },
    { ParamIDs::osc5Freq,     1,   "Osc 5 Freq", 50.0f,  5000.0f,  500.0f,   0.0f, 330.0f,  "Hz", 0.05f,      nullptr,      &oscFreqLowRange },
    { ParamIDs::osc6Freq,     1,   "Osc 6 Freq", 50.0f,  5000.0f,  500.0f,   0.0f, 220.0f,  "Hz", 0.05f,      nullptr,      &oscFreqLowRange },
    // Osc 1:n alue. (ID "oscRange" on historiallinen: alun perin yhteinen
    // kaikille; 20.11.2026 alkaen jokaisella oskillaattorilla oma Range.)
    { ParamIDs::oscRange,     1,   "Osc 1 Range", 0.0f,  1.0f,     0.5f,     1.0f, 1.0f,    "",   0.0f,       rangeChoices },

    // FM-syvyys oktaaveina: kuinka monta oktaavia edellinen oskillaattori
    // heiluttaa seuraavan taajuutta ylös ja alas. Keskiasento = 1 oktaavi
    // (tarkempi säätö pienillä syvyyksillä). Oletus 0 = ei modulaatiota.
    { ParamIDs::fmDepth12,    1,   "Depth 1>2",  0.0f,   4.0f,     1.0f,     0.0f, 0.0f,    "oct", 0.05f },
    { ParamIDs::fmDepth23,    1,   "Depth 2>3",  0.0f,   4.0f,     1.0f,     0.0f, 0.0f,    "oct", 0.05f },
    { ParamIDs::fmDepth34,    1,   "Depth 3>4",  0.0f,   4.0f,     1.0f,     0.0f, 0.0f,    "oct", 0.05f },
    { ParamIDs::fmDepth45,    1,   "Depth 4>5",  0.0f,   4.0f,     1.0f,     0.0f, 0.0f,    "oct", 0.05f },
    { ParamIDs::fmDepth56,    1,   "Depth 5>6",  0.0f,   4.0f,     1.0f,     0.0f, 0.0f,    "oct", 0.05f },

    // Kaaos-makro: kerroin kaikille modulaatiosyvyyksille (myöhemmin myös
    // takaisinkytkentöjen määrille). 100 % = nupit sellaisinaan, 0 % = ei
    // modulaatiota, 200 % = kaksinkertainen. Lineaarinen.
    { ParamIDs::chaos,        1,   "Global FM (Chaos)", 0.0f,   200.0f,   100.0f,   0.0f, 100.0f,  "%",  0.05f },

    // Yleisviritys puolisävelaskelina (st): siirtää kaikkia kuutta oskillaattoria
    // yhtä paljon, joten niiden keskinäiset suhteet (= soundin luonne) säilyvät.
    // Portaaton, jotta myös hienovarainen "radion viritys" onnistuu.
    { ParamIDs::tune,         1,   "Tune",       -24.0f, 24.0f,    0.0f,     0.0f, 0.0f,    "st", 0.05f },

    // Logiikkaportit A ja B: kaksi oskillaattoria (indeksi 0–5 = OSC 1–6) ja
    // porttityyppi. Todellinen arvo on valinnan indeksi.
    { ParamIDs::gateAIn1,     1,   "Gate A In 1", 0.0f,  5.0f,     2.5f,     1.0f, 4.0f,    "",   0.0f,       oscChoices },
    { ParamIDs::gateAIn2,     1,   "Gate A In 2", 0.0f,  5.0f,     2.5f,     1.0f, 5.0f,    "",   0.0f,       oscChoices },
    { ParamIDs::gateAType,    1,   "Gate A Type", 0.0f,  5.0f,     2.5f,     1.0f, 0.0f,    "",   0.0f,       gateTypeChoices },
    { ParamIDs::gateBIn1,     1,   "Gate B In 1", 0.0f,  5.0f,     2.5f,     1.0f, 2.0f,    "",   0.0f,       oscChoices },
    { ParamIDs::gateBIn2,     1,   "Gate B In 2", 0.0f,  5.0f,     2.5f,     1.0f, 3.0f,    "",   0.0f,       oscChoices },
    { ParamIDs::gateBType,    1,   "Gate B Type", 0.0f,  5.0f,     2.5f,     1.0f, 2.0f,    "",   0.0f,       gateTypeChoices },

    // Lähtömiksaus: oskillaattorin (kuuntelukohta) ja logiikan tasot.
    // Logic Level oletus 0 % -> vanhat presetit ja projektit kuulostavat samalta.
    { ParamIDs::oscLevel,     1,   "Osc Level",   0.0f,  100.0f,   50.0f,    0.0f, 100.0f,  "%",  0.02f },
    { ParamIDs::logicLevel,   1,   "Logic Level", 0.0f,  100.0f,   50.0f,    0.0f, 0.0f,    "%",  0.02f },

    // 8-bittinen siirtorekisteri + DAC. Clock: minkä oskillaattorin nouseva
    // reuna siirtää bittejä. Data: mistä uusi bitti luetaan.
    // Loop: todennäköisyys, että uusi bitti on rekisterin oma viimeinen bitti
    // datan sijaan (100 % = kuvio lukittuu ja toistuu).
    // Slew: DAC-portaiden liukuma suhteessa yhden rekisteriaskeleen pituuteen
    // (0 % = terävät portaat, 100 % = porras ehtii juuri liukua seuraavaan).
    // 21.11.2026: aiemmin kiinteä aika 0–500 ms (I-044, Muutosloki M-22).
    { ParamIDs::regClock,     1,   "Register Clock", 0.0f, 5.0f,   2.5f,     1.0f, 0.0f,    "",   0.0f,       oscChoices },
    { ParamIDs::regData,      1,   "Register Data",  0.0f, 5.0f,   2.5f,     1.0f, 1.0f,    "",   0.0f,       oscChoices },
    { ParamIDs::regLoop,      1,   "Register Loop",  0.0f, 100.0f, 50.0f,    0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::regSlew,      1,   "Register Slew",  0.0f, 100.0f, 50.0f,    0.0f, 0.0f,    "%",  0.0f },

    // DAC:n oma taso lähtömiksauksessa (oletus 0 % -> vanhat soundit säilyvät).
    { ParamIDs::dacLevel,     1,   "DAC Level",   0.0f,  100.0f,   50.0f,    0.0f, 0.0f,    "%",  0.02f },

    // Oskillaattorikohtaiset alueet Osc 2–6 (Osc 1 = oscRange yllä).
    // LO = LFO-alue 0,05–50 Hz, HI = audioalue 20–5000 Hz.
    { ParamIDs::osc2Range,    1,   "Osc 2 Range", 0.0f,  1.0f,     0.5f,     1.0f, 1.0f,    "",   0.0f,       rangeChoices },
    { ParamIDs::osc3Range,    1,   "Osc 3 Range", 0.0f,  1.0f,     0.5f,     1.0f, 1.0f,    "",   0.0f,       rangeChoices },
    { ParamIDs::osc4Range,    1,   "Osc 4 Range", 0.0f,  1.0f,     0.5f,     1.0f, 1.0f,    "",   0.0f,       rangeChoices },
    { ParamIDs::osc5Range,    1,   "Osc 5 Range", 0.0f,  1.0f,     0.5f,     1.0f, 1.0f,    "",   0.0f,       rangeChoices },
    { ParamIDs::osc6Range,    1,   "Osc 6 Range (unused)", 0.0f,  1.0f,     0.5f,     1.0f, 1.0f,    "",   0.0f,       rangeChoices },

    // Takaisinkytkennät A ja B (Trace/Path).
    // Source: skannauspaikka 0–100 % lähteiden OSC 1–6, GATE A, GATE B, DAC yli
    //   (kaikki 9 mukana: OSC 6 = 62,5 %, DAC = 100 %).
    // Dest: skannauspaikka 0–100 % oskillaattorien 1–6 FM-tulojen yli
    //   (OSC 1 = 0 %, OSC 6 = 100 %).
    // Amount: syvyys oktaaveina kuten FM-ketjussa; Chaos-makro kertoo tämänkin.
    // Amount-oletus 0 -> vanhat soundit eivät muutu.
    //  id                    ver  name             min   max    centre step  default unit  smoothing choices  lowRange scanNames
    { ParamIDs::fbASource,    1,   "FB A Source",   0.0f, 100.0f, 50.0f, 0.0f, 62.5f,  "",   0.05f,    nullptr, nullptr, fbSourceNames },
    { ParamIDs::fbADest,      1,   "FB A Dest",     0.0f, 100.0f, 50.0f, 0.0f, 0.0f,   "",   0.05f,    nullptr, nullptr, fbDestNames },
    { ParamIDs::fbAAmount,    1,   "FB A Amount",   0.0f, 4.0f,   1.0f,  0.0f, 0.0f,   "oct", 0.05f },
    { ParamIDs::fbBSource,    1,   "FB B Source",   0.0f, 100.0f, 50.0f, 0.0f, 100.0f, "",   0.05f,    nullptr, nullptr, fbSourceNames },
    { ParamIDs::fbBDest,      1,   "FB B Dest",     0.0f, 100.0f, 50.0f, 0.0f, 100.0f, "",   0.05f,    nullptr, nullptr, fbDestNames },
    { ParamIDs::fbBAmount,    1,   "FB B Amount",   0.0f, 4.0f,   1.0f,  0.0f, 0.0f,   "oct", 0.05f },

    // Skannausjoukot (vaihe 6b): mitkä lähteet/kohteet kuuluvat skannaukseen.
    // OFF/ON, oletus ON (kaikki mukana). Nuppi liukuu vain valittujen yli.
    { ParamIDs::fbASrcOsc1,      1,   "FB A Src OSC 1",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcOsc2,      1,   "FB A Src OSC 2",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcOsc3,      1,   "FB A Src OSC 3",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcOsc4,      1,   "FB A Src OSC 4",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcOsc5,      1,   "FB A Src OSC 5",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcOsc6,      1,   "FB A Src OSC 6",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcGateA,     1,   "FB A Src Gate A",     0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcGateB,     1,   "FB A Src Gate B",     0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbASrcDac,       1,   "FB A Src DAC",        0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbADstOsc1,      1,   "FB A Dst OSC 1",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbADstOsc2,      1,   "FB A Dst OSC 2",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbADstOsc3,      1,   "FB A Dst OSC 3",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbADstOsc4,      1,   "FB A Dst OSC 4",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbADstOsc5,      1,   "FB A Dst OSC 5",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbADstOsc6,      1,   "FB A Dst OSC 6",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcOsc1,      1,   "FB B Src OSC 1",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcOsc2,      1,   "FB B Src OSC 2",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcOsc3,      1,   "FB B Src OSC 3",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcOsc4,      1,   "FB B Src OSC 4",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcOsc5,      1,   "FB B Src OSC 5",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcOsc6,      1,   "FB B Src OSC 6",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcGateA,     1,   "FB B Src Gate A",     0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcGateB,     1,   "FB B Src Gate B",     0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBSrcDac,       1,   "FB B Src DAC",        0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBDstOsc1,      1,   "FB B Dst OSC 1",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBDstOsc2,      1,   "FB B Dst OSC 2",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBDstOsc3,      1,   "FB B Dst OSC 3",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBDstOsc4,      1,   "FB B Dst OSC 4",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBDstOsc5,      1,   "FB B Dst OSC 5",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },
    { ParamIDs::fbBDstOsc6,      1,   "FB B Dst OSC 6",      0.0f, 1.0f, 0.5f, 1.0f, 1.0f, "", 0.0f, offOnChoices },

    // TAP: mistä kohtaa ketjua oskillaattoriääntä kuunnellaan. Skannausnuppi
    // kohtien OSC 1–6 ja ALL yli (ristihäivytys). Oletus OSC 6 = 5/6 ≈ 83,33 %
    // (kaikki 7 valittuina) -> vanhat soundit eivät muutu.
    //  id                    ver  name          min   max     centre step  default  unit smoothing choices  lowRange scanNames
    { ParamIDs::tap,          1,   "Tap",        0.0f, 100.0f, 50.0f, 0.0f, 83.333f, "",  0.05f,    nullptr, nullptr, tapScanNames },
    { ParamIDs::tapOsc1,      1,   "Tap OSC 1",  0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },
    { ParamIDs::tapOsc2,      1,   "Tap OSC 2",  0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },
    { ParamIDs::tapOsc3,      1,   "Tap OSC 3",  0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },
    { ParamIDs::tapOsc4,      1,   "Tap OSC 4",  0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },
    { ParamIDs::tapOsc5,      1,   "Tap OSC 5",  0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },
    { ParamIDs::tapOsc6,      1,   "Tap OSC 6",  0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },
    { ParamIDs::tapAll,       1,   "Tap ALL",    0.0f, 1.0f,   0.5f,  1.0f, 1.0f,    "",  0.0f,     offOnChoices },

    // Drift: hidas kaaosmoottori. Amount = kuinka paljon se liikuttaa viritystä
    // ja takaisinkytkentöjen skannausnuppeja (oletus 0 -> vanhat soundit ennallaan).
    // driftRate = yhden kierroksen kesto sekunteina (suurempi = hitaampi),
    // siksi näyttönimi "Drift Cycle". 1–15 s, logaritminen
    // (keskiarvo sqrt(1 * 15) ≈ 3,87 s). 21.11.2026: maksimi 20 min -> 15 s
    // kehittäjän päätöksellä "tässä vaiheessa" (Muutosloki M-23).
    { ParamIDs::driftAmount,  1,   "Drift Amount", 0.0f, 100.0f,  50.0f,     0.0f, 0.0f,   "%",  0.05f },
    { ParamIDs::driftRate,    1,   "Drift Cycle",  1.0f, 15.0f,   3.873f,    0.0f, 15.0f,  "s",  0.0f },

    // CLEAN / RAW: CLEAN = PolyBLEP-kantit + FM-hyppyjen pehmennys (vaimentaa
    // harvaa rätinää), RAW = naiivit kantit ja raa'at hypyt (laskostuu, lo-fi).
    { ParamIDs::aliasMode,    1,   "Clean / Raw",  0.0f, 1.0f,    0.5f,      1.0f, 0.0f,   "",   0.0f,      "CLEAN|RAW" },

    // Tuner-filtteri (vaihe 10): SVF, LP -> BP -> HP portaattomasti. Oletukset
    // läpinäkyvät (LP auki 20 kHz, matala resonanssi, ei driftiä), jotta vanhat
    // soundit kuulostavat samalta. Freq logaritminen: keskiarvo sqrt(20 * 20000) ≈ 632 Hz.
    // Mode on "skannausnuppi" nimillä LP|BP|HP -> näyttö esim. "LP>BP 30%".
    { ParamIDs::tunerFreq,    2,   "Tuner Freq",   20.0f, 20000.0f, 632.456f, 0.0f, 20000.0f, "Hz", 0.05f },
    { ParamIDs::tunerReso,    2,   "Tuner Reso",   0.0f, 100.0f,  50.0f,     0.0f, 10.0f,  "%",  0.05f },
    { ParamIDs::tunerMode,    2,   "Tuner Mode",   0.0f, 100.0f,  50.0f,     0.0f, 0.0f,   "",   0.05f,   nullptr, nullptr, "LP|BP|HP" },
    { ParamIDs::tunerDrift,   2,   "Tuner Drift",  0.0f, 100.0f,  50.0f,     0.0f, 0.0f,   "%",  0.05f },

    // Versio 2: modulaatiopaikat (M-36). From/To = valinnat (indeksi), Amount =
    // ±100 % kohdenupin koko alueesta, Smooth = lähteen pehmennys (0 = raaka;
    // keskiasento 100 ms). Oletukset: ei modulaatiota -> vanhat soundit ennallaan.
    { ParamIDs::mod1From,     3,   "Mod 1 From",   0.0f, 31.0f,   15.5f,  1.0f, 0.0f,   "",   0.0f,    modSourceChoices },
    { ParamIDs::mod1To,       3,   "Mod 1 To",     0.0f, 63.0f,   31.5f,  1.0f, 0.0f,   "",   0.0f,    modTargetChoices },
    { ParamIDs::mod1Amount,   3,   "Mod 1 Amount", -100.0f, 100.0f, 0.0f,    0.0f, 0.0f,   "%",  0.02f },
    { ParamIDs::mod1Smooth,   3,   "Mod 1 Smooth", 0.0f, 1000.0f, 100.0f,   0.0f, 10.0f,  "ms", 0.0f },
    { ParamIDs::mod2From,     3,   "Mod 2 From",   0.0f, 31.0f,   15.5f,  1.0f, 0.0f,   "",   0.0f,    modSourceChoices },
    { ParamIDs::mod2To,       3,   "Mod 2 To",     0.0f, 63.0f,   31.5f,  1.0f, 0.0f,   "",   0.0f,    modTargetChoices },
    { ParamIDs::mod2Amount,   3,   "Mod 2 Amount", -100.0f, 100.0f, 0.0f,    0.0f, 0.0f,   "%",  0.02f },
    { ParamIDs::mod2Smooth,   3,   "Mod 2 Smooth", 0.0f, 1000.0f, 100.0f,   0.0f, 10.0f,  "ms", 0.0f },

    // Versio 2: aaltomuodot (I-075). Oletus SQR -> vanhat soundit ennallaan.
    // Shape: 0 % = sini, 50 % = kolmio, 100 % = kantti (välissä trapetsi).
    // Skew: symmetria; -100 % = laskeva saha / kapea pulssi, 0 = symmetrinen,
    // +100 % = nouseva saha / leveä pulssi.
    { ParamIDs::osc1Wave,     4,   "Osc 1 Wave",   0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    waveChoices },
    { ParamIDs::osc2Wave,     4,   "Osc 2 Wave",   0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    waveChoices },
    { ParamIDs::osc3Wave,     4,   "Osc 3 Wave",   0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    waveChoices },
    { ParamIDs::osc4Wave,     4,   "Osc 4 Wave",   0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    waveChoices },
    { ParamIDs::osc5Wave,     4,   "Osc 5 Wave",   0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    waveChoices },
    { ParamIDs::osc6Wave,     4,   "Osc 6 Wave",   0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    waveChoices },
    { ParamIDs::wave1Shape,   4,   "Wave 1 Shape", 0.0f, 100.0f,  50.0f,    0.0f, 50.0f,  "%",  0.05f },
    { ParamIDs::wave1Skew,    4,   "Wave 1 Skew",  -100.0f, 100.0f, 0.0f,   0.0f, 0.0f,   "%",  0.05f },
    { ParamIDs::wave2Shape,   4,   "Wave 2 Shape", 0.0f, 100.0f,  50.0f,    0.0f, 50.0f,  "%",  0.05f },
    { ParamIDs::wave2Skew,    4,   "Wave 2 Skew",  -100.0f, 100.0f, 0.0f,   0.0f, -100.0f, "%", 0.05f },

    // FM-tyyppi (I-079): EXP = eksponentiaalinen (v1, oktaaveina), LIN = lineaarinen
    // (syvyys = indeksi, taajuus = perus × (1 + syvyys × modulaattori)),
    // TZ = lineaarinen through-zero (taajuus saa mennä negatiiviseksi).
    // Oletus EXP -> vanhat soundit ennallaan.
    { ParamIDs::fmMode,       4,   "FM Mode",      0.0f, 2.0f,    1.0f,     1.0f, 0.0f,   "",   0.0f,    "EXP|LIN|TZ" },

    // Rekisteri (I-081, I-083). Oletukset 1:1 ja 8 bittiä -> vanhat soundit ennallaan.
    // Clock Div: rekisteri siirtyy vain joka N:nnellä kellon reunalla.
    // Data Div: datasignaali jaetaan (N data-jaksoa = yksi hidas kantti).
    // Length: Loop kierrättää vain Length viimeistä bittiä, DAC lukee ne (täysi alue).
    { ParamIDs::regClockDiv,  4,   "Register Clock Div", 0.0f, 8.0f, 4.0f,  1.0f, 0.0f,   "",   0.0f,    divChoices },
    { ParamIDs::regDataDiv,   4,   "Register Data Div",  0.0f, 8.0f, 4.0f,  1.0f, 0.0f,   "",   0.0f,    divChoices },
    { ParamIDs::regLength,    4,   "Register Length",    0.0f, 6.0f, 3.0f,  1.0f, 6.0f,   "",   0.0f,    lengthChoices },

    // DAC → viritys (I-084): DAC:n tasot jaetaan asteikon sävelille välillä 0..Range
    // perusvirityksen yläpuolelle. Oletus OFF -> vanhat soundit ennallaan.
    { ParamIDs::dacPitchTarget, 4, "DAC Pitch Target",   0.0f, 7.0f, 3.5f,  1.0f, 0.0f,   "",   0.0f,    dacPitchTargetChoices },
    { ParamIDs::dacPitchRange,  4, "DAC Pitch Range",    1.0f, 36.0f, 12.0f, 1.0f, 12.0f, "st", 0.0f },
    { ParamIDs::dacPitchScale,  4, "DAC Pitch Scale",    0.0f, 5.0f, 2.5f,  1.0f, 3.0f,   "",   0.0f,    dacPitchScaleChoices },

    // Envelopet (v2 askel 2). Laukaisu: nuotti C0 = ENV 1, D0 = ENV 2 (laukaisuoktaavi)
    // tai TRIG-painike. Target = sama lista kuin MOD-paikoissa, Amount bipolaarinen.
    // Oletus Target NONE -> vanhat soundit ennallaan.
    { ParamIDs::env1Decay,    4,   "Env 1 Decay",  1.0f, 10000.0f, 300.0f, 0.0f, 400.0f, "ms", 0.0f },
    { ParamIDs::env1Random,   4,   "Env 1 Random", 0.0f, 100.0f,   50.0f,  0.0f, 0.0f,   "%",  0.0f },
    { ParamIDs::env1Target,   4,   "Env 1 Target", 0.0f, 63.0f,    31.5f,  1.0f, 0.0f,   "",   0.0f,    modTargetChoices },
    { ParamIDs::env1Amount,   4,   "Env 1 Amount", -100.0f, 100.0f, 0.0f,  0.0f, 50.0f,  "%",  0.0f },
    { ParamIDs::env2Attack,   4,   "Env 2 Attack", 0.0f, 5000.0f,  300.0f, 0.0f, 10.0f,  "ms", 0.0f },
    { ParamIDs::env2Hold,     4,   "Env 2 Hold",   0.0f, 5000.0f,  300.0f, 0.0f, 0.0f,   "ms", 0.0f },
    { ParamIDs::env2Decay,    4,   "Env 2 Decay",  1.0f, 10000.0f, 300.0f, 0.0f, 1000.0f, "ms", 0.0f },
    { ParamIDs::env2Target,   4,   "Env 2 Target", 0.0f, 63.0f,    31.5f,  1.0f, 0.0f,   "",   0.0f,    modTargetChoices },
    { ParamIDs::env2Amount,   4,   "Env 2 Amount", -100.0f, 100.0f, 0.0f,  0.0f, 50.0f,  "%",  0.0f },

    // Stereo: Spread = R-kanavan pieni virityserö ja Driftin vaihe-ero; Coupling = kuinka
    // paljon R:n modulaattorit seuraavat L:ää (100 % = R:n FM ja takaisinkytkennät L:stä).
    // Oletus Spread 0 -> kanavat identtiset (mono) -> vanhat soundit ennallaan.
    { ParamIDs::stereoSpread,   4, "Stereo Spread",   0.0f, 100.0f, 50.0f, 0.0f, 0.0f,  "%", 0.05f },
    { ParamIDs::stereoCoupling, 4, "Stereo Coupling", 0.0f, 100.0f, 50.0f, 0.0f, 50.0f, "%", 0.05f },
    // MONO: L ja R summataan molempiin kanaviin (monotarkistus, monokäyttö). Oletus STEREO.
    { ParamIDs::stereoMono,     4, "Stereo / Mono",   0.0f, 1.0f,   0.5f,  1.0f, 0.0f,  "",  0.0f, "STEREO|MONO" },
    // SUM = tavallinen summa (v1); DIFF = difference rectifier |osc - (portit + DAC)|.
    // Oletus SUM -> vanhat soundit ennallaan.
    { ParamIDs::mixMode,        4, "Mix Mode",        0.0f, 1.0f,   0.5f,  1.0f, 0.0f,  "",  0.0f, "SUM|DIFF" },

    // FLEX = AUTOMATA (M-44): 16 solun 1D-soluautomaatti (Wolframin säännöt 0–255).
    // Kellona oskillaattorin nouseva reuna (+ jakaja); Tap-solu elossa -> triggeri.
    // Oletus Trig OFF -> vanhat soundit ennallaan.
    { ParamIDs::flexRule,       4, "Automata Rule",       0.0f, 255.0f, 127.5f, 1.0f, 30.0f, "",  0.0f },
    { ParamIDs::flexClock,      4, "Automata Clock",      0.0f, 5.0f,   2.5f,  1.0f, 0.0f,  "",  0.0f, oscChoices },
    { ParamIDs::flexClockDiv,   4, "Automata Clock Div",  0.0f, 8.0f,   4.0f,  1.0f, 0.0f,  "",  0.0f, divChoices },
    { ParamIDs::flexTap,        4, "Automata Tap 1",   1.0f, 16.0f,  8.5f,  1.0f, 8.0f,  "",  0.0f },
    { ParamIDs::flexTrigTarget, 4, "Automata Trig",       0.0f, 4.0f,   2.0f,  1.0f, 0.0f,  "",  0.0f, "OFF|ENV 1|ENV 2|ENV 1+2|RESET" },
    // ENV 2:n oma Tap-solu (I-098): 0 = LINK (sama kuin Tap 1), 1–16 = solu. Käytössä
    // vain Trig = ENV 1+2 -tilassa. Oletus LINK -> vanhat soundit ennallaan.
    { ParamIDs::flexTap2,       4, "Automata Tap 2",      0.0f, 16.0f,  8.0f,  1.0f, 0.0f,  "",  0.0f,
      "LINK|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16" },

    // --- Versio 3 -----------------------------------------------------------------
    // Envelopejen Mode (I-102): oletukset ENV 1 DECAY ja ENV 2 AHD -> vanhat soundit ennallaan.
    // Uudet aikanupit samoilla alueilla kuin v2:n ENV 2. ENV 3/4: Target NONE -> ei vaikutusta.
    //  id                     ver name             min      max       centre  step  default unit smoothing choices
    { ParamIDs::env1Mode,      5, "Env 1 Mode (v3)", 0.0f,  3.0f,     1.5f,   1.0f, 0.0f,    "",   0.0f, envModeChoices },
    { ParamIDs::env1Attack,    5, "Env 1 Attack",   0.0f,    5000.0f,  300.0f, 0.0f, 10.0f,   "ms", 0.0f },
    { ParamIDs::env1Hold,      5, "Env 1 Hold",     0.0f,    5000.0f,  300.0f, 0.0f, 0.0f,    "ms", 0.0f },
    { ParamIDs::env2Mode,      5, "Env 2 Mode (v3)", 0.0f,  3.0f,     1.5f,   1.0f, 1.0f,    "",   0.0f, envModeChoices },
    { ParamIDs::env2Random,    5, "Env 2 Random",   0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::env3Mode,      5, "Env 3 Mode (v3)", 0.0f,  3.0f,     1.5f,   1.0f, 2.0f,    "",   0.0f, envModeChoices },
    { ParamIDs::env3Attack,    5, "Env 3 Attack",   0.0f,    5000.0f,  300.0f, 0.0f, 400.0f,  "ms", 0.0f },
    { ParamIDs::env3Hold,      5, "Env 3 Hold",     0.0f,    5000.0f,  300.0f, 0.0f, 0.0f,    "ms", 0.0f },
    { ParamIDs::env3Decay,     5, "Env 3 Decay",    1.0f,    10000.0f, 300.0f, 0.0f, 1200.0f, "ms", 0.0f },
    { ParamIDs::env3Random,    5, "Env 3 Random",   0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::env3Target,    5, "Env 3 Target",   0.0f,    63.0f,    31.5f,  1.0f, 0.0f,    "",   0.0f, modTargetChoices },
    { ParamIDs::env3Amount,    5, "Env 3 Amount",   -100.0f, 100.0f,   0.0f,   0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::env4Mode,      5, "Env 4 Mode (v3)", 0.0f,  3.0f,     1.5f,   1.0f, 3.0f,    "",   0.0f, envModeChoices },
    { ParamIDs::env4Attack,    5, "Env 4 Attack",   0.0f,    5000.0f,  300.0f, 0.0f, 10.0f,   "ms", 0.0f },
    { ParamIDs::env4Hold,      5, "Env 4 Hold",     0.0f,    5000.0f,  300.0f, 0.0f, 400.0f,  "ms", 0.0f },
    { ParamIDs::env4Decay,     5, "Env 4 Decay",    1.0f,    10000.0f, 300.0f, 0.0f, 250.0f,  "ms", 0.0f },
    { ParamIDs::env4Random,    5, "Env 4 Random",   0.0f,    100.0f,   50.0f,  0.0f, 30.0f,   "%",  0.0f },
    { ParamIDs::env4Target,    5, "Env 4 Target",   0.0f,    63.0f,    31.5f,  1.0f, 0.0f,    "",   0.0f, modTargetChoices },
    { ParamIDs::env4Amount,    5, "Env 4 Amount",   -100.0f, 100.0f,   0.0f,   0.0f, 50.0f,   "%",  0.0f },

    // LFO 1 / LFO 2 (I-103, I-105). Rate 0,01–40 Hz logaritminen (keskiarvo sqrt(0,01 × 40)).
    // Shape / Morph 0–100 %: merkitys moodin mukaan (CLASSIC Shape + Y Phase, BEZIER Curve + Chaos,
    // SWELL Swell + Tide, STEPS Glide). Target NONE -> ei vaikutusta.
    { ParamIDs::lfo1Mode,      5, "LFO 1 Mode (v3)", 0.0f,  3.0f,     1.5f,   1.0f, 0.0f,    "",   0.0f, lfoModeChoices },
    { ParamIDs::lfo1Rate,      5, "LFO 1 Rate",     0.01f,   40.0f,    0.6325f, 0.0f, 0.5f,   "Hz", 0.0f },
    { ParamIDs::lfo1Sync,      5, "LFO 1 Sync",     0.0f,    1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, "FREE|SYNC" },
    { ParamIDs::lfo1Div,       5, "LFO 1 Division", 0.0f,    10.0f,    5.0f,   1.0f, 3.0f,    "",   0.0f, lfoDivChoices },
    { ParamIDs::lfo1Shape,     5, "LFO 1 Shape",    0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::lfo1Morph,     5, "LFO 1 Morph",    0.0f,    100.0f,   50.0f,  0.0f, 25.0f,   "%",  0.0f },
    { ParamIDs::lfo1Target,    5, "LFO 1 Target",   0.0f,    63.0f,    31.5f,  1.0f, 0.0f,    "",   0.0f, modTargetChoices },
    { ParamIDs::lfo1Amount,    5, "LFO 1 Amount",   -100.0f, 100.0f,   0.0f,   0.0f, 25.0f,   "%",  0.0f },
    { ParamIDs::lfo1Trig,      5, "LFO 1 Trig",     0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, lfoTrigChoices },
    { ParamIDs::lfo1Clock,     5, "LFO 1 Clock",    0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, lfoClockChoices },
    { ParamIDs::lfo1Length,    5, "LFO 1 Length",   1.0f,    8.0f,     4.5f,   1.0f, 8.0f,    "",   0.0f },
    { ParamIDs::lfo1Step1,     5, "LFO 1 Step 1",   -100.0f, 100.0f,   0.0f,   0.0f, 100.0f,  "%",  0.0f },
    { ParamIDs::lfo1Step2,     5, "LFO 1 Step 2",   -100.0f, 100.0f,   0.0f,   0.0f, -50.0f,  "%",  0.0f },
    { ParamIDs::lfo1Step3,     5, "LFO 1 Step 3",   -100.0f, 100.0f,   0.0f,   0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::lfo1Step4,     5, "LFO 1 Step 4",   -100.0f, 100.0f,   0.0f,   0.0f, -100.0f, "%",  0.0f },
    { ParamIDs::lfo1Step5,     5, "LFO 1 Step 5",   -100.0f, 100.0f,   0.0f,   0.0f, 75.0f,   "%",  0.0f },
    { ParamIDs::lfo1Step6,     5, "LFO 1 Step 6",   -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::lfo1Step7,     5, "LFO 1 Step 7",   -100.0f, 100.0f,   0.0f,   0.0f, -25.0f,  "%",  0.0f },
    { ParamIDs::lfo1Step8,     5, "LFO 1 Step 8",   -100.0f, 100.0f,   0.0f,   0.0f, 25.0f,   "%",  0.0f },
    { ParamIDs::lfo2Mode,      5, "LFO 2 Mode (v3)", 0.0f,  3.0f,     1.5f,   1.0f, 1.0f,    "",   0.0f, lfoModeChoices },
    { ParamIDs::lfo2Rate,      5, "LFO 2 Rate",     0.01f,   40.0f,    0.6325f, 0.0f, 0.2f,   "Hz", 0.0f },
    { ParamIDs::lfo2Sync,      5, "LFO 2 Sync",     0.0f,    1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, "FREE|SYNC" },
    { ParamIDs::lfo2Div,       5, "LFO 2 Division", 0.0f,    10.0f,    5.0f,   1.0f, 2.0f,    "",   0.0f, lfoDivChoices },
    { ParamIDs::lfo2Shape,     5, "LFO 2 Shape",    0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::lfo2Morph,     5, "LFO 2 Morph",    0.0f,    100.0f,   50.0f,  0.0f, 25.0f,   "%",  0.0f },
    { ParamIDs::lfo2Target,    5, "LFO 2 Target",   0.0f,    63.0f,    31.5f,  1.0f, 0.0f,    "",   0.0f, modTargetChoices },
    { ParamIDs::lfo2Amount,    5, "LFO 2 Amount",   -100.0f, 100.0f,   0.0f,   0.0f, 25.0f,   "%",  0.0f },
    { ParamIDs::lfo2Trig,      5, "LFO 2 Trig",     0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, lfoTrigChoices },
    { ParamIDs::lfo2Clock,     5, "LFO 2 Clock",    0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, lfoClockChoices },
    { ParamIDs::lfo2Length,    5, "LFO 2 Length",   1.0f,    8.0f,     4.5f,   1.0f, 8.0f,    "",   0.0f },
    { ParamIDs::lfo2Step1,     5, "LFO 2 Step 1",   -100.0f, 100.0f,   0.0f,   0.0f, -100.0f, "%",  0.0f },
    { ParamIDs::lfo2Step2,     5, "LFO 2 Step 2",   -100.0f, 100.0f,   0.0f,   0.0f, -60.0f,  "%",  0.0f },
    { ParamIDs::lfo2Step3,     5, "LFO 2 Step 3",   -100.0f, 100.0f,   0.0f,   0.0f, -20.0f,  "%",  0.0f },
    { ParamIDs::lfo2Step4,     5, "LFO 2 Step 4",   -100.0f, 100.0f,   0.0f,   0.0f, 20.0f,   "%",  0.0f },
    { ParamIDs::lfo2Step5,     5, "LFO 2 Step 5",   -100.0f, 100.0f,   0.0f,   0.0f, 60.0f,   "%",  0.0f },
    { ParamIDs::lfo2Step6,     5, "LFO 2 Step 6",   -100.0f, 100.0f,   0.0f,   0.0f, 100.0f,  "%",  0.0f },
    { ParamIDs::lfo2Step7,     5, "LFO 2 Step 7",   -100.0f, 100.0f,   0.0f,   0.0f, 40.0f,   "%",  0.0f },
    { ParamIDs::lfo2Step8,     5, "LFO 2 Step 8",   -100.0f, 100.0f,   0.0f,   0.0f, -20.0f,  "%",  0.0f },

    // TRIGGER-paneelin kohde (korvaa flexTrigTargetin, ks. ParamIDs). Parikohteissa
    // (ENV 1+2, ENV 3+4) Tap 1 laukaisee ensimmäisen ja Tap 2 toisen (I-098).
    { ParamIDs::trigDest,      5, "Trigger Dest",   0.0f,    7.0f,     3.5f,   1.0f, 0.0f,    "",   0.0f, trigDestChoices },

    // Pulssinleveys (I-117): 50 % = alkuperäinen kantti -> vanhat soundit ennallaan.
    // Rajattu 5–95 %:iin, ettei ääni katoa ääripäissä.
    { ParamIDs::pulseWidth,    5, "Pulse Width",    5.0f,    95.0f,    50.0f,  0.0f, 50.0f,   "%",  0.05f },

    // Virityslukko (I-091). Oletus OFF -> vanhat soundit ennallaan.
    { ParamIDs::osc1Lock,      5, "Osc 1 Tune Lock", 0.0f,   1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, offOnChoices },
    { ParamIDs::osc2Lock,      5, "Osc 2 Tune Lock", 0.0f,   1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, offOnChoices },
    { ParamIDs::osc3Lock,      5, "Osc 3 Tune Lock", 0.0f,   1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, offOnChoices },
    { ParamIDs::osc4Lock,      5, "Osc 4 Tune Lock", 0.0f,   1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, offOnChoices },
    { ParamIDs::osc5Lock,      5, "Osc 5 Tune Lock", 0.0f,   1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, offOnChoices },
    { ParamIDs::osc6Lock,      5, "Osc 6 Tune Lock", 0.0f,   1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, offOnChoices },

    // Mikserin tasot (I-099): painottavat Tapin jälkeen. Oletus 100 % -> vanhat soundit ennallaan.
    { ParamIDs::osc1Level,     5, "Osc 1 Level",    0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.02f },
    { ParamIDs::osc2Level,     5, "Osc 2 Level",    0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.02f },
    { ParamIDs::osc3Level,     5, "Osc 3 Level",    0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.02f },
    { ParamIDs::osc4Level,     5, "Osc 4 Level",    0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.02f },
    { ParamIDs::osc5Level,     5, "Osc 5 Level",    0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.02f },
    { ParamIDs::osc6Level,     5, "Osc 6 Level",    0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.02f },

    // Morph (v3 build 2, M-49). X = 0 vasen (A, C), 1 oikea (B, D); Y = 0 ala (A, B), 1 ylä (C, D).
    // Oletus A-kulma; ilman tallennettuja snapshotteja Morph ei vaikuta mihinkään.
    { ParamIDs::morphX,        5, "Morph X",        0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::morphY,        5, "Morph Y",        0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::morphGlide,    5, "Morph Glide",    0.0f,    5000.0f,  300.0f, 0.0f, 150.0f,  "ms", 0.0f },

    // --- Versio 4, build 1. Kaikkien oletukset neutraaleja -> vanhat soundit ennallaan.
    // Porttien jakaja: 1:1 = In 2 sellaisenaan.
    { ParamIDs::gateADiv,      6, "Gate A Div",     0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, gateDivChoices },
    { ParamIDs::gateBDiv,      6, "Gate B Div",     0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, gateDivChoices },
    // Rekisterin lähteet: OSC = vanhat Clock- ja Data-nupit.
    { ParamIDs::regClockSrc,   6, "Register Clock Source", 0.0f, 4.0f, 2.0f,  1.0f, 0.0f,    "",   0.0f, regClockSrcChoices },
    { ParamIDs::regDataSrc,    6, "Register Data Source",  0.0f, 2.0f, 1.0f,  1.0f, 0.0f,    "",   0.0f, regDataSrcChoices },
    { ParamIDs::regSyncDiv,    6, "Register Sync Division", 0.0f, 10.0f, 5.0f, 1.0f, 7.0f,   "",   0.0f, lfoDivChoices },
    { ParamIDs::regLoopMode,   6, "Register Loop Mode", 0.0f,  1.0f,   0.5f,   1.0f, 0.0f,    "",   0.0f, regLoopModeChoices },
    { ParamIDs::regMode,       6, "Register Mode",  0.0f,    1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, regModeChoices },
    // Bitti 1 = uusin (juuri sisään tullut), 8 = vanhin.
    { ParamIDs::regBitOut,     6, "Register Bit Out", 1.0f,  8.0f,     4.5f,   1.0f, 8.0f,    "",   0.0f },
    { ParamIDs::regBitTrig,    6, "Register Bit Trig", 0.0f, 6.0f,     3.0f,   1.0f, 0.0f,    "",   0.0f, regBitTrigChoices },
    // Takaisinkytkentä logiikkaan: 0 % = ei vaikutusta.
    { ParamIDs::fbALogic,      6, "FB A Logic",     0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.05f },
    { ParamIDs::fbBLogic,      6, "FB B Logic",     0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.05f },

    // --- Versio 4, build 2. Moodit korvaavat vanhat (oletukset samat kuin vanhoilla).
    { ParamIDs::lfo1ModeV4,    7, "LFO 1 Mode",     0.0f,    5.0f,     2.5f,   1.0f, 0.0f,    "",   0.0f, lfoModeChoicesV4 },
    { ParamIDs::lfo2ModeV4,    7, "LFO 2 Mode",     0.0f,    5.0f,     2.5f,   1.0f, 1.0f,    "",   0.0f, lfoModeChoicesV4 },
    { ParamIDs::env1ModeV4,    7, "Env 1 Mode",     0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, envModeChoicesV4 },
    { ParamIDs::env2ModeV4,    7, "Env 2 Mode",     0.0f,    4.0f,     2.0f,   1.0f, 1.0f,    "",   0.0f, envModeChoicesV4 },
    { ParamIDs::env3ModeV4,    7, "Env 3 Mode",     0.0f,    4.0f,     2.0f,   1.0f, 2.0f,    "",   0.0f, envModeChoicesV4 },
    { ParamIDs::env4ModeV4,    7, "Env 4 Mode",     0.0f,    4.0f,     2.0f,   1.0f, 3.0f,    "",   0.0f, envModeChoicesV4 },
    { ParamIDs::env1ShSource,  7, "Env 1 S&H Source", 0.0f,  16.0f,    8.0f,   1.0f, 0.0f,    "",   0.0f, shSourceChoices },
    { ParamIDs::env2ShSource,  7, "Env 2 S&H Source", 0.0f,  16.0f,    8.0f,   1.0f, 0.0f,    "",   0.0f, shSourceChoices },
    { ParamIDs::env3ShSource,  7, "Env 3 S&H Source", 0.0f,  16.0f,    8.0f,   1.0f, 0.0f,    "",   0.0f, shSourceChoices },
    { ParamIDs::env4ShSource,  7, "Env 4 S&H Source", 0.0f,  16.0f,    8.0f,   1.0f, 0.0f,    "",   0.0f, shSourceChoices },
    // TRIGGER-paneeli. AUTOMATA + OSC-kello = v3:n toiminta.
    { ParamIDs::trigMode,      7, "Trigger Mode",   0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, trigModeChoices },
    { ParamIDs::trigClockSrc,  7, "Trigger Clock Source", 0.0f, 4.0f,  2.0f,   1.0f, 0.0f,    "",   0.0f, trigClockSrcChoices },
    { ParamIDs::trigSyncDiv,   7, "Trigger Sync Division", 0.0f, 10.0f, 5.0f,  1.0f, 7.0f,    "",   0.0f, lfoDivChoices },
    { ParamIDs::trigCmpSource, 7, "Compare Source", 0.0f,    18.0f,    9.0f,   1.0f, 9.0f,    "",   0.0f, trigCmpSourceChoices },
    { ParamIDs::trigThreshold, 7, "Compare Threshold", -100.0f, 100.0f, 0.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::trigHyst,      7, "Compare Hysteresis", 0.0f, 50.0f,   25.0f,  0.0f, 5.0f,    "%",  0.0f },
    { ParamIDs::trigWindow,    7, "Compare Window", 0.0f,    100.0f,   50.0f,  0.0f, 0.0f,    "%",  0.0f },
    { ParamIDs::trigSteps,     7, "Euclid Steps",   1.0f,    16.0f,    8.5f,   1.0f, 8.0f,    "",   0.0f },
    { ParamIDs::trigHits,      7, "Euclid Hits",    0.0f,    16.0f,    8.0f,   1.0f, 3.0f,    "",   0.0f },
    { ParamIDs::trigRotate,    7, "Euclid Rotate",  0.0f,    15.0f,    7.5f,   1.0f, 0.0f,    "",   0.0f },
    { ParamIDs::trigChance,    7, "Chance",         0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    // Drift: SLOTH, Character 50 %, Spread 50 % = v1–v3:n Drift bittitarkasti.
    { ParamIDs::driftType,     7, "Drift Type",     0.0f,    4.0f,     2.0f,   1.0f, 0.0f,    "",   0.0f, driftTypeChoices },
    { ParamIDs::driftCharacter, 7, "Drift Character", 0.0f,  100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::driftSpread,   7, "Drift Spread",   0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },

    // --- Versio 4, build 3. Pan keskellä ja efektit OFF -> vanhat soundit ennallaan.
    { ParamIDs::osc1Pan,       8, "Osc 1 Pan",      -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.02f },
    { ParamIDs::osc2Pan,       8, "Osc 2 Pan",      -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.02f },
    { ParamIDs::osc3Pan,       8, "Osc 3 Pan",      -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.02f },
    { ParamIDs::osc4Pan,       8, "Osc 4 Pan",      -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.02f },
    { ParamIDs::osc5Pan,       8, "Osc 5 Pan",      -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.02f },
    { ParamIDs::osc6Pan,       8, "Osc 6 Pan",      -100.0f, 100.0f,   0.0f,   0.0f, 0.0f,    "%",  0.02f },
    { ParamIDs::rx1Type,       8, "RX 1 Type",      0.0f,    9.0f,     4.5f,   1.0f, 0.0f,    "",   0.0f, rxTypeChoices },
    { ParamIDs::rx1Mix,        8, "RX 1 Mix",       0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::rx1A,          8, "RX 1 A",         0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::rx1B,          8, "RX 1 B",         0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::rx2Type,       8, "RX 2 Type",      0.0f,    9.0f,     4.5f,   1.0f, 0.0f,    "",   0.0f, rxTypeChoices },
    { ParamIDs::rx2Mix,        8, "RX 2 Mix",       0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::rx2A,          8, "RX 2 A",         0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },
    { ParamIDs::rx2B,          8, "RX 2 B",         0.0f,    100.0f,   50.0f,  0.0f, 50.0f,   "%",  0.0f },

    // --- Versio 4, build 4. SVF = v1–v3:n Tuner (vanhat soundit ennallaan).
    { ParamIDs::tunerType,     9, "Tuner Type",     0.0f,    1.0f,     0.5f,   1.0f, 0.0f,    "",   0.0f, "SVF|PLL" },
    { ParamIDs::receiverMode, 10, "Keyboard Receivers", 0.0f, 1.0f, 0.5f, 1.0f, 0.0f, "", 0.0f, "OFF|KEYS" },
    // Versio 4.1 (I-107): 100 % = vain yhteinen Logic-taso säätää (vanhat soundit ennallaan).
    { ParamIDs::gateALevel,   11, "Gate A Level",   0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.0f },
    { ParamIDs::gateBLevel,   11, "Gate B Level",   0.0f,    100.0f,   50.0f,  0.0f, 100.0f,  "%",  0.0f },
}};

constexpr const ParamSpec& spec (Param p)
{
    return paramTable[static_cast<std::size_t> (p)];
}

// Skannausjoukkojen kytkimet: [0] = Feedback A, [1] = Feedback B.
inline constexpr std::array<std::array<Param, numFeedbackSources>, 2> fbSourceSelectParams {{
    {{ Param::fbASrcOsc1, Param::fbASrcOsc2, Param::fbASrcOsc3, Param::fbASrcOsc4, Param::fbASrcOsc5, Param::fbASrcOsc6, Param::fbASrcGateA, Param::fbASrcGateB, Param::fbASrcDac }},
    {{ Param::fbBSrcOsc1, Param::fbBSrcOsc2, Param::fbBSrcOsc3, Param::fbBSrcOsc4, Param::fbBSrcOsc5, Param::fbBSrcOsc6, Param::fbBSrcGateA, Param::fbBSrcGateB, Param::fbBSrcDac }},
}};
inline constexpr std::array<std::array<Param, numFeedbackDests>, 2> fbDestSelectParams {{
    {{ Param::fbADstOsc1, Param::fbADstOsc2, Param::fbADstOsc3, Param::fbADstOsc4, Param::fbADstOsc5, Param::fbADstOsc6 }},
    {{ Param::fbBDstOsc1, Param::fbBDstOsc2, Param::fbBDstOsc3, Param::fbBDstOsc4, Param::fbBDstOsc5, Param::fbBDstOsc6 }},
}};

// Kuuden oskillaattorin taajuusparametrit järjestyksessä 1–6.
inline constexpr int numOscillators = 6;
inline constexpr std::array<Param, numOscillators> oscFreqParams {
    Param::frequency, Param::osc2Freq, Param::osc3Freq,
    Param::osc4Freq,  Param::osc5Freq, Param::osc6Freq
};

// Oskillaattorien aaltomuotovalinnat (SQR / W1 / W2) järjestyksessä 1–6.
inline constexpr std::array<Param, numOscillators> oscWaveParams {
    Param::osc1Wave, Param::osc2Wave, Param::osc3Wave,
    Param::osc4Wave, Param::osc5Wave, Param::osc6Wave
};

// Aaltomuotolohkot WAVE 1 ja WAVE 2.
inline constexpr int numWaveBlocks = 2;
struct WaveBlockParams { Param shape, skew; };
inline constexpr std::array<WaveBlockParams, numWaveBlocks> waveBlockParams {{
    { Param::wave1Shape, Param::wave1Skew },
    { Param::wave2Shape, Param::wave2Skew },
}};

// Oskillaattorien Range-kytkimet järjestyksessä 1–6.
inline constexpr std::array<Param, numOscillators> oscRangeParams {
    Param::oscRange,  Param::osc2Range, Param::osc3Range,
    Param::osc4Range, Param::osc5Range, Param::osc6Range
};

// v3: virityslukot (I-091) ja mikserin tasot (I-099) järjestyksessä 1–6.
inline constexpr std::array<Param, numOscillators> oscLockParams {
    Param::osc1Lock, Param::osc2Lock, Param::osc3Lock,
    Param::osc4Lock, Param::osc5Lock, Param::osc6Lock
};
inline constexpr std::array<Param, numOscillators> oscLevelParams {
    Param::osc1Level, Param::osc2Level, Param::osc3Level,
    Param::osc4Level, Param::osc5Level, Param::osc6Level
};
// v4 build 3: panorointi (MIXER) ja RX-efektipaikat.
inline constexpr std::array<Param, numOscillators> oscPanParams {
    Param::osc1Pan, Param::osc2Pan, Param::osc3Pan,
    Param::osc4Pan, Param::osc5Pan, Param::osc6Pan
};
inline constexpr int numRxSlots = 2;
struct RxSlotParams { Param type, mix, a, b; };
inline constexpr std::array<RxSlotParams, numRxSlots> rxSlotParams {{
    { Param::rx1Type, Param::rx1Mix, Param::rx1A, Param::rx1B },
    { Param::rx2Type, Param::rx2Mix, Param::rx2A, Param::rx2B },
}};

// TAP-nupin valintakytkimet järjestyksessä OSC 1–6, ALL.
inline constexpr std::array<Param, numTapPositions> tapSelectParams {
    Param::tapOsc1, Param::tapOsc2, Param::tapOsc3, Param::tapOsc4,
    Param::tapOsc5, Param::tapOsc6, Param::tapAll
};

// Skannausnupin (FB Source/Dest, Tap) valintakytkimet; tyhjä, jos nuppi ei ole skannausnuppi.
constexpr std::span<const Param> scanSelectionFor (Param p)
{
    switch (p)
    {
        case Param::fbASource: return fbSourceSelectParams[0];
        case Param::fbBSource: return fbSourceSelectParams[1];
        case Param::fbADest:   return fbDestSelectParams[0];
        case Param::fbBDest:   return fbDestSelectParams[1];
        case Param::tap:       return tapSelectParams;
        default:               return {};
    }
}

// Taajuusparametrin oma Range-kytkin; Param::count, jos parametrilla ei ole sellaista.
// Osc 6 on aina HI (päätetty 21.11.2026, M-30): se on pääääni, LO-tilaa ei
// käytetty. Parametri osc6Range jää taulukkoon (ID:tä ei poisteta), mutta sitä
// ei lueta eikä näytetä pääpaneelilla.
constexpr bool oscHasRangeSwitch (std::size_t oscIndex)
{
    return oscIndex + 1 < numOscillators;
}

constexpr Param rangeParamFor (Param p)
{
    for (std::size_t i = 0; i + 1 < oscFreqParams.size(); ++i)   // ei Osc 6:ta
        if (oscFreqParams[i] == p)
            return oscRangeParams[i];
    return Param::count;
}

// -----------------------------------------------------------------------------
// Parametriryhmät: geneerinen editori näyttää ne avattavina osioina, ja
// DAW (esim. FL Studio) ryhmittelee parametrilistansa niiden mukaan.
// Ryhmittely EI vaikuta ID:ihin eikä tallennettuun tilaan.
// Jokaisen parametrin pitää kuulua täsmälleen yhteen ryhmään (tarkistetaan
// käännösaikana alempana).
// -----------------------------------------------------------------------------
struct ParamGroup
{
    const char* id;
    const char* name;
    std::span<const Param> params;
};

namespace GroupData
{
    inline constexpr Param midi[] { Param::gateMode, Param::attack, Param::release };
    inline constexpr Param receivers[] { Param::receiverMode };
    inline constexpr Param gateLevels[] { Param::gateALevel, Param::gateBLevel };

    inline constexpr Param oscillators[] {
        Param::frequency, Param::oscRange,
        Param::osc2Freq,  Param::osc2Range,
        Param::osc3Freq,  Param::osc3Range,
        Param::osc4Freq,  Param::osc4Range,
        Param::osc5Freq,  Param::osc5Range,
        Param::osc6Freq,  Param::osc6Range,
        Param::tune, Param::aliasMode, Param::fmMode,
        Param::osc1Wave, Param::osc2Wave, Param::osc3Wave,
        Param::osc4Wave, Param::osc5Wave, Param::osc6Wave,
        Param::pulseWidth,
        Param::osc1Lock, Param::osc2Lock, Param::osc3Lock, Param::osc4Lock, Param::osc5Lock, Param::osc6Lock
    };

    inline constexpr Param waves[] { Param::wave1Shape, Param::wave1Skew, Param::wave2Shape, Param::wave2Skew };

    inline constexpr Param drift[] { Param::driftAmount, Param::driftRate,
                                     Param::driftType, Param::driftCharacter, Param::driftSpread };

    inline constexpr Param tuner[] { Param::tunerFreq, Param::tunerReso, Param::tunerMode, Param::tunerDrift, Param::tunerType };

    inline constexpr Param fm[] {
        Param::fmDepth12, Param::fmDepth23, Param::fmDepth34, Param::fmDepth45, Param::fmDepth56,
        Param::chaos
    };

    inline constexpr Param logic[] {
        Param::gateAIn1, Param::gateAIn2, Param::gateAType,
        Param::gateBIn1, Param::gateBIn2, Param::gateBType,
        Param::gateADiv, Param::gateBDiv
    };

    inline constexpr Param registerDac[] { Param::regClock, Param::regData, Param::regLoop, Param::regSlew,
                                           Param::regClockDiv, Param::regDataDiv, Param::regLength,
                                           Param::dacPitchTarget, Param::dacPitchRange, Param::dacPitchScale,
                                           Param::regClockSrc, Param::regDataSrc, Param::regSyncDiv, Param::regLoopMode,
                                           Param::regMode, Param::regBitOut, Param::regBitTrig };

    inline constexpr Param modulation[] {
        Param::mod1From, Param::mod1To, Param::mod1Amount, Param::mod1Smooth,
        Param::mod2From, Param::mod2To, Param::mod2Amount, Param::mod2Smooth
    };

    inline constexpr Param flex[] {
        Param::flexRule, Param::flexClock, Param::flexClockDiv, Param::flexTap, Param::flexTrigTarget,
        Param::flexTap2, Param::trigDest,
        Param::trigMode, Param::trigClockSrc, Param::trigSyncDiv, Param::trigCmpSource, Param::trigThreshold,
        Param::trigHyst, Param::trigWindow, Param::trigSteps, Param::trigHits, Param::trigRotate, Param::trigChance
    };

    inline constexpr Param envelopes[] {
        Param::env1Decay, Param::env1Random, Param::env1Target, Param::env1Amount,
        Param::env2Attack, Param::env2Hold, Param::env2Decay, Param::env2Target, Param::env2Amount,
        Param::env1Mode, Param::env1Attack, Param::env1Hold, Param::env2Mode, Param::env2Random,
        Param::env3Mode, Param::env3Attack, Param::env3Hold, Param::env3Decay, Param::env3Random, Param::env3Target, Param::env3Amount,
        Param::env4Mode, Param::env4Attack, Param::env4Hold, Param::env4Decay, Param::env4Random, Param::env4Target, Param::env4Amount,
        Param::env1ModeV4, Param::env2ModeV4, Param::env3ModeV4, Param::env4ModeV4,
        Param::env1ShSource, Param::env2ShSource, Param::env3ShSource, Param::env4ShSource
    };

    inline constexpr Param lfo1[] {
        Param::lfo1Mode, Param::lfo1Rate, Param::lfo1Sync, Param::lfo1Div, Param::lfo1Shape, Param::lfo1Morph,
        Param::lfo1Target, Param::lfo1Amount, Param::lfo1Trig, Param::lfo1Clock, Param::lfo1Length,
        Param::lfo1Step1, Param::lfo1Step2, Param::lfo1Step3, Param::lfo1Step4,
        Param::lfo1Step5, Param::lfo1Step6, Param::lfo1Step7, Param::lfo1Step8, Param::lfo1ModeV4
    };
    inline constexpr Param lfo2[] {
        Param::lfo2Mode, Param::lfo2Rate, Param::lfo2Sync, Param::lfo2Div, Param::lfo2Shape, Param::lfo2Morph,
        Param::lfo2Target, Param::lfo2Amount, Param::lfo2Trig, Param::lfo2Clock, Param::lfo2Length,
        Param::lfo2Step1, Param::lfo2Step2, Param::lfo2Step3, Param::lfo2Step4,
        Param::lfo2Step5, Param::lfo2Step6, Param::lfo2Step7, Param::lfo2Step8, Param::lfo2ModeV4
    };

    inline constexpr Param morph[] { Param::morphX, Param::morphY, Param::morphGlide };

    inline constexpr Param mixer[] {
        Param::osc1Level, Param::osc2Level, Param::osc3Level, Param::osc4Level, Param::osc5Level, Param::osc6Level,
        Param::osc1Pan, Param::osc2Pan, Param::osc3Pan, Param::osc4Pan, Param::osc5Pan, Param::osc6Pan
    };

    inline constexpr Param effects[] {
        Param::rx1Type, Param::rx1Mix, Param::rx1A, Param::rx1B, Param::rx2Type, Param::rx2Mix, Param::rx2A, Param::rx2B
    };

    inline constexpr Param output[] {
        Param::tap, Param::tapOsc1, Param::tapOsc2, Param::tapOsc3, Param::tapOsc4,
        Param::tapOsc5, Param::tapOsc6, Param::tapAll,
        Param::oscLevel, Param::logicLevel, Param::dacLevel, Param::volume,
        Param::stereoSpread, Param::stereoCoupling, Param::stereoMono, Param::mixMode
    };

    inline constexpr Param feedbackA[] {
        Param::fbASource, Param::fbADest, Param::fbAAmount, Param::fbASrcOsc1, Param::fbASrcOsc2, Param::fbASrcOsc3, Param::fbASrcOsc4, Param::fbASrcOsc5, Param::fbASrcOsc6, Param::fbASrcGateA, Param::fbASrcGateB, Param::fbASrcDac, Param::fbADstOsc1, Param::fbADstOsc2, Param::fbADstOsc3, Param::fbADstOsc4, Param::fbADstOsc5, Param::fbADstOsc6,
        Param::fbALogic
    };
    inline constexpr Param feedbackB[] {
        Param::fbBSource, Param::fbBDest, Param::fbBAmount, Param::fbBSrcOsc1, Param::fbBSrcOsc2, Param::fbBSrcOsc3, Param::fbBSrcOsc4, Param::fbBSrcOsc5, Param::fbBSrcOsc6, Param::fbBSrcGateA, Param::fbBSrcGateB, Param::fbBSrcDac, Param::fbBDstOsc1, Param::fbBDstOsc2, Param::fbBDstOsc3, Param::fbBDstOsc4, Param::fbBDstOsc5, Param::fbBDstOsc6,
        Param::fbBLogic
    };
}

inline constexpr std::array<ParamGroup, 21> paramGroups {{
    { "midi",        "MIDI / Gate",         GroupData::midi },
    { "oscillators", "Oscillators",         GroupData::oscillators },
    { "waves",       "Waveforms",           GroupData::waves },
    { "drift",       "Drift",               GroupData::drift },
    { "fm",          "FM Chain / Chaos",    GroupData::fm },
    { "logic",       "Logic Gates",         GroupData::logic },
    { "register",    "Register / DAC",      GroupData::registerDac },
    { "feedbackA",   "Feedback A",          GroupData::feedbackA },
    { "feedbackB",   "Feedback B",          GroupData::feedbackB },
    { "tuner",       "Tuner (Filter)",      GroupData::tuner },
    { "output",      "Output",              GroupData::output },
    { "modulation",  "Modulation",          GroupData::modulation },
    { "envelopes",   "Envelopes",           GroupData::envelopes },
    { "flex",        "Trigger (Automata)",  GroupData::flex },
    { "lfo1",        "LFO 1",               GroupData::lfo1 },
    { "lfo2",        "LFO 2",               GroupData::lfo2 },
    { "mixer",       "Mixer",               GroupData::mixer },
    { "morph",       "Morph",               GroupData::morph },
    { "effects",     "Effects (RX 1 / RX 2)", GroupData::effects },
    { "receivers",   "MIDI / Receivers",    GroupData::receivers },
    { "gateLevels",  "Logic Gate Levels",   GroupData::gateLevels },
}};

// -----------------------------------------------------------------------------
// Morph (v3 build 2, M-49): mitkä parametrit osallistuvat. Äänikone (oskillaattorit,
// aallot, Drift, FM, logiikka, rekisteri, feedback, Tuner, tasot, mikseri) – EI
// modulaattoreita (MOD-paikat, envelopet, LFO:t, TRIGGER): ne soittavat Morphin päällä
// ja voivat liikuttaa sitä itseään. Ei myöskään voimakkuutta eikä MIDI-gaten asetuksia.
// Porrastetut parametrit vaihtuvat puolivälissä (pyöristys).
// -----------------------------------------------------------------------------
inline constexpr int numMorphSnapshots = 4;
inline constexpr auto morphableTable = []
{
    std::array<bool, static_cast<std::size_t> (Param::count)> table {};
    table.fill (true);
    table[static_cast<std::size_t> (Param::volume)] = false;
    for (const auto& group : paramGroups)
    {
        const std::string_view key (group.id);
        if (key == "midi" || key == "modulation" || key == "envelopes" || key == "flex"
            || key == "lfo1" || key == "lfo2" || key == "morph")
            for (auto q : group.params)
                table[static_cast<std::size_t> (q)] = false;
    }
    return table;
}();
constexpr bool isMorphable (Param p) { return morphableTable[static_cast<std::size_t> (p)]; }

// -----------------------------------------------------------------------------
// Envelopet (v3, I-102): neljä samanlaista, jokaisella Mode DECAY / AHD / LOOP / BOUNCE.
// Laukaisunuotit (laukaisuoktaavi): C0, D0, F#0, G0 (MIDI 0, 2, 6, 7).
// -----------------------------------------------------------------------------
inline constexpr int numEnvelopes = 4;
enum EnvMode : int { envDecay = 0, envAhd, envLoop, envBounce, envSampleHold };
// v4: mode = uusi moodiparametri (…ModeV4); oldMode = v3:n parametri (vain latausmuunnokseen).
struct EnvelopeParams { Param mode, attack, hold, decay, random, target, amount; int triggerNote; const char* noteName;
                        Param oldMode, shSource; };
inline constexpr std::array<EnvelopeParams, numEnvelopes> envelopeParams {{
    { Param::env1ModeV4, Param::env1Attack, Param::env1Hold, Param::env1Decay, Param::env1Random, Param::env1Target, Param::env1Amount, 0, "C0",
      Param::env1Mode, Param::env1ShSource },
    { Param::env2ModeV4, Param::env2Attack, Param::env2Hold, Param::env2Decay, Param::env2Random, Param::env2Target, Param::env2Amount, 2, "D0",
      Param::env2Mode, Param::env2ShSource },
    { Param::env3ModeV4, Param::env3Attack, Param::env3Hold, Param::env3Decay, Param::env3Random, Param::env3Target, Param::env3Amount, 6, "F#0",
      Param::env3Mode, Param::env3ShSource },
    { Param::env4ModeV4, Param::env4Attack, Param::env4Hold, Param::env4Decay, Param::env4Random, Param::env4Target, Param::env4Amount, 7, "G0",
      Param::env4Mode, Param::env4ShSource },
}};

// Mitkä envelopen nupit ovat käytössä kussakin moodissa ja niiden nimet (UI).
// Järjestys: Attack, Hold, Decay, Random. nullptr = ei käytössä tässä moodissa.
inline constexpr const char* envKnobNames[5][4] {
    { nullptr,  nullptr, "Decay", "Random" },   // DECAY: huippu arvotaan (1 - Random)..1
    { "Att",    "Hold",  "Decay", nullptr  },   // AHD
    { "Rise",   "Hold",  "Fall",  "Random" },   // LOOP: kiertää itsestään, Random = huipun vaihtelu
    { nullptr,  "Gap",   "Decay", "Damp"   },   // BOUNCE: pomppiva pallo
    { nullptr,  nullptr, "Slew",  "Keep"   },   // S&H (v4): Slew = liukuma, Keep = todennäköisyys pitää vanha arvo
};

// -----------------------------------------------------------------------------
// LFO 1 / LFO 2 (v3, I-103, I-105)
// -----------------------------------------------------------------------------
inline constexpr int numLfos = 2;
inline constexpr int numLfoSteps = 8;
enum LfoMode : int { lfoClassic = 0, lfoBezier, lfoSwell, lfoSteps, lfoPendulum, lfoLorenz };
enum LfoClock : int { lfoClockRate = 0, lfoClockAutomata, lfoClockMidi, lfoClockGateA, lfoClockGateB };
struct LfoParams
{
    Param mode, rate, sync, div, shape, morph, target, amount, trig, clock, length;
    std::array<Param, numLfoSteps> steps;
    Param oldMode;   // v3:n moodiparametri (vain latausmuunnokseen)
};
inline constexpr std::array<LfoParams, numLfos> lfoParams {{
    { Param::lfo1ModeV4, Param::lfo1Rate, Param::lfo1Sync, Param::lfo1Div, Param::lfo1Shape, Param::lfo1Morph,
      Param::lfo1Target, Param::lfo1Amount, Param::lfo1Trig, Param::lfo1Clock, Param::lfo1Length,
      {{ Param::lfo1Step1, Param::lfo1Step2, Param::lfo1Step3, Param::lfo1Step4,
         Param::lfo1Step5, Param::lfo1Step6, Param::lfo1Step7, Param::lfo1Step8 }}, Param::lfo1Mode },
    { Param::lfo2ModeV4, Param::lfo2Rate, Param::lfo2Sync, Param::lfo2Div, Param::lfo2Shape, Param::lfo2Morph,
      Param::lfo2Target, Param::lfo2Amount, Param::lfo2Trig, Param::lfo2Clock, Param::lfo2Length,
      {{ Param::lfo2Step1, Param::lfo2Step2, Param::lfo2Step3, Param::lfo2Step4,
         Param::lfo2Step5, Param::lfo2Step6, Param::lfo2Step7, Param::lfo2Step8 }}, Param::lfo2Mode },
}};

// Shape- ja Morph-nuppien nimet moodin mukaan (UI). nullptr = ei käytössä.
inline constexpr const char* lfoKnobNames[6][2] {
    { "Shape", "Y Phase" },   // CLASSIC: sini > kolmio > saha > kantti; Y = sama aalto siirrettynä
    { "Curve", "Chaos" },     // BEZIER: satunnaiset kaaret; Chaos vaihtelee kaarien pituutta
    { "Swell", "Tide" },      // SWELL: päällekkäiset aallot; Tide = hidas voimakkuuden vaihtelu
    { "Glide", nullptr },     // STEPS: liuku askelten välillä
    { "Energy", "Ratio" },    // PENDULUM (v4): energia (säännöllinen ↔ kaaos), massasuhde
    { "Chaos", "View" },      // LORENZ (v4): rho, Y:n projektio (y ↔ z)
};

constexpr bool isEveryParamInExactlyOneGroup()
{
    for (std::size_t p = 0; p < static_cast<std::size_t> (Param::count); ++p)
    {
        int found = 0;
        for (const auto& group : paramGroups)
            for (const auto member : group.params)
                if (static_cast<std::size_t> (member) == p)
                    ++found;
        if (found != 1)
            return false;
    }
    return true;
}
static_assert (isEveryParamInExactlyOneGroup(), "paramGroups: jokainen parametri täsmälleen yhteen ryhmään");

// FM-ketjun syvyysparametrit: indeksi i = oskillaattori i+1 moduloi oskillaattoria i+2.
inline constexpr std::array<Param, numOscillators - 1> fmDepthParams {
    Param::fmDepth12, Param::fmDepth23, Param::fmDepth34, Param::fmDepth45, Param::fmDepth56
};

// Taulukkorivi, jota käytetään muunnokseen: LO-alueella vaihtoehtoinen alue,
// jos parametrilla sellainen on.
constexpr const ParamSpec& activeSpec (const ParamSpec& s, bool lowRangeSelected)
{
    return (lowRangeSelected && s.lowRange != nullptr) ? *s.lowRange : s;
}

// Vaihtoehtojen määrä merkkijonosta "A|B|C" (= erotinmerkkien määrä + 1).
constexpr int countChoices (const char* choices)
{
    if (choices == nullptr)
        return 0;

    int count = 1;
    for (const char* c = choices; *c != '\0'; ++c)
        if (*c == '|')
            ++count;
    return count;
}

// Tarkistus käännösaikana: virheellinen taulukkorivi on käännösvirhe,
// ei yllätys ajon aikana. (Vrt. Pythonin assert, mutta jo ennen ajoa.)
constexpr bool isSpecValid (const ParamSpec& s)
{
    if (! (s.minValue < s.centreValue && s.centreValue < s.maxValue)) return false;
    if (! (s.minValue <= s.defaultValue && s.defaultValue <= s.maxValue)) return false;
    if (s.step < 0.0f || s.smoothingSeconds < 0.0f) return false;

    // Valintaparametri: 0 .. (vaihtoehtoja - 1), askel 1.
    if (s.choices != nullptr
        && (s.minValue != 0.0f || s.step != 1.0f
            || s.maxValue != static_cast<float> (countChoices (s.choices) - 1)))
        return false;

    return true;
}

constexpr bool isTableValid()
{
    for (const auto& s : paramTable)
    {
        if (! isSpecValid (s)) return false;
        if (s.lowRange != nullptr && ! isSpecValid (*s.lowRange)) return false;
    }
    return true;
}
static_assert (isTableValid(), "paramTable: tarvitaan min < keskiarvo < max ja min <= oletus <= max");

// 0–1-asento -> todellinen arvo (pyöristetään askeleeseen). Turvallinen äänisäikeessä.
float toRealValue (const ParamSpec& s, float normalised) noexcept;

// Todellinen arvo -> 0–1-asento.
float toNormalised (const ParamSpec& s, float realValue) noexcept;

// Rakentaa DAW:lle näkyvät parametrit (kaikki 0–1) taulukon perusteella.
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Arvon teksti yksikön mukaan (kehittäjän toive 20.11.2026):
//   ms ja % ilman desimaaleja, Hz kolmella merkitsevällä numerolla
//   (esim. "4790", "207", "87.4", "0.271"), muut 2 desimaalia (< 100) / 1.
juce::String formatValue (float value, const juce::String& unit);

// Taajuus kolmella merkitsevällä numerolla yksikön kanssa (esim. "87.4 Hz").
juce::String formatFrequency (float hz);

// -----------------------------------------------------------------------------
// Modulaatiopaikat (v2, M-36)
// -----------------------------------------------------------------------------
inline constexpr int numModSlots = 2;

struct ModSlotParams { Param from, to, amount, smooth; };
inline constexpr std::array<ModSlotParams, numModSlots> modSlotParams {{
    { Param::mod1From, Param::mod1To, Param::mod1Amount, Param::mod1Smooth },
    { Param::mod2From, Param::mod2To, Param::mod2Amount, Param::mod2Smooth },
}};

// Lähteiden indeksit (modSourceChoices-järjestys).
enum ModSource : int { modNone = 0, modOsc1, modOsc2, modOsc3, modOsc4, modOsc5, modOsc6,
                       modGateA, modGateB, modDac, modDriftX, modDriftY,
                       modVelocity, modWheel, modAftertouch, modEnv1, modEnv2, modFlex,
                       modEnv3, modEnv4, modLfo1X, modLfo1Y, modLfo2X, modLfo2Y,
                       modRegBit };

// Envelopen MOD-lähdeindeksi (ENV 1–4).
constexpr int envModSource (int e) { return e < 2 ? modEnv1 + e : modEnv3 + (e - 2); }

// Kohdeindeksi -> parametri (modTargetChoices-järjestys). Param::count = ei kohdetta.
inline constexpr std::array<Param, numModTargets> modTargetParams {
    Param::count, Param::frequency, Param::osc2Freq, Param::osc3Freq, Param::osc4Freq, Param::osc5Freq, Param::osc6Freq, Param::fmDepth12, Param::fmDepth23, Param::fmDepth34, Param::fmDepth45, Param::fmDepth56, Param::chaos, Param::tune, Param::fbASource, Param::fbADest, Param::fbAAmount, Param::fbBSource, Param::fbBDest, Param::fbBAmount, Param::tap, Param::oscLevel, Param::logicLevel, Param::dacLevel, Param::regLoop, Param::regSlew, Param::tunerFreq, Param::tunerReso, Param::tunerMode, Param::tunerDrift, Param::driftAmount,
    Param::wave1Shape, Param::wave1Skew, Param::wave2Shape, Param::wave2Skew,
    Param::env1Amount, Param::env2Amount,
    Param::env3Amount, Param::env4Amount, Param::lfo1Rate, Param::lfo1Shape, Param::lfo1Amount,
    Param::lfo2Rate, Param::lfo2Shape, Param::lfo2Amount, Param::pulseWidth, Param::fmMode,
    Param::morphX, Param::morphY,
    Param::gateAType, Param::gateBType, Param::gateADiv, Param::gateBDiv, Param::fbALogic, Param::fbBLogic,
    Param::driftCharacter, Param::driftSpread, Param::trigThreshold, Param::trigChance, Param::trigHits,
    Param::rx1A, Param::rx2A, Param::tunerType
};

constexpr Param modTargetParam (int targetIndex)
{
    return targetIndex > 0 && targetIndex < numModTargets ? modTargetParams[static_cast<std::size_t> (targetIndex)]
                                                          : Param::count;
}
