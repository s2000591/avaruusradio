# Devlog

Uusin merkintä ylimpänä. Kuvakaappaukset ja äänitiedostot ovat kansiossa `media/`.

---

## 2.1.2027 – v4.2.0: sata uutta presettiä ja elävä FLOW

Kehittäjä pyysi noin sata presettiä, jotka käyttävät ominaisuuksia laajasti, DELETE-napin karsintaan ja visuaaliset parannukset. Oskilloskooppi poistettiin (M-69).

![Elävä FLOW](media/2027-01-02-flow-v4.2.png)

**Mitä ja miksi**

- Presetit kirjoitetaan oikeina arvoina tiedostoon `tools/make_presets.py`, ja testiohjelman `--make` tekee niistä `.avr`-tiedostot. Näin sata soundia on helppo muuttaa yhdellä kertaa.
- Kaikki MOD-kohteet, LFO-, ENV-, TRIGGER- ja DRIFT-moodit sekä RX-efektit ovat jossain presetissä käytössä.
- Ensimmäinen kierros oli liian tumma ja iskut jäivät pohjan alle. Suodinta avattiin, ylempiä oskillaattoreita nostettiin ja iskuille tehtiin tilaa.
- FLOW on nyt piirretty soittimen tilasta eikä kiinteä kuva.

**Miten tarkistettiin**

- Jokaisesta presetistä renderöitiin 16 s. Mitattiin A-painotettu taso, huippu, hiljaiset kohdat, liike ja samankaltaisuus (`--render`). Liian kovat vaimennettiin (`tools/preset_levels.json`).
- Vanhat 66 presettiä ovat edelleen bitilleen samat.

**Avoinna:** kukaan ei ole vielä kuunnellut uusia presettejä. Kehittäjä karsii ne DELETE-napilla.

## 2.1.2027 – v4.1.0: käyttöliittymän uusi asettelu

Kehittäjä halusi siivota käyttöliittymän ja järjestää paneelit uudelleen ("nyt se ei oikein ole kovin kaunis"). Työ on haarassa `kehitys/ui-v4.1` (M-68).

![Uusi asettelu](media/2027-01-02-ui-v4.1.png)

**Mitä ja miksi**

- Jokaisella rivillä oli eri paneelileveydet. Nyt kaikki asettuu viiteen sarakkeeseen. MORPH sai ison alustan, LFO- ja ENV-paneelien aukot poistuivat.
- Width piilotteli WAVES-paneelin SQR-välilehdellä. Se on nyt CONTROL-paneelissa.
- MOD-kohteita on 63, joten lista oli tekstiseinä. Ensin ryhmittely uusittiin, mutta auki katsottuna se ei riittänyt. Tilalle tuli ruudukko, jossa rivi on paneeli ja napit sen säätimet.
- Uutta: porttien Level, NUDGE, lukot RND:hen, THEME ja arvotut alaotsikot.
- Löytö: v4:n 14 uutta MOD-kohdetta ja REG BIT -lähde puuttuivat valikoista kokonaan (I-127).

**Miten tarkistettiin**

- Savutestin uusi valinta `--hash` laskee jokaisen tehdaspresetin äänestä tarkistussumman: 66/66 samat kuin v4.0.1:ssä (Linux, 48 kHz, GATE-nuotit).
- Uudet testit: säätimet pysyvät paneeleissaan eivätkä mene päällekkäin, valikoissa on kaikki kohteet, lukot pitävät, porttien tasot toimivat, teemojen tekstit erottuvat. Kuvat katsottiin läpi.

**Avoinna:** kokeilu Windowsissa ja DAWissa, julkaisun presettien karsinta (I-096).

## 25.12.2026 – KEYS, neljä vastaanotinta samalle asemalle

Kehittäjän kysymys oli, voisiko Avaruusradiota soittaa Suon tapaan. Tätä varten tehtiin v4:n päälle oma haara `kokeilu/keys-vastaanottimet` (I-126, M-65).

**Mitä ja miksi**

- Vanhan TUNE-säätimen kautta myös osa kelloista olisi vaihtanut nopeutta. Nyt kosketin virittää Tunerin jälkeisen vastaanottimen. Radio jatkaa omaa elämäänsä myös taukojen aikana.
- Kapealla asemalla haluttu taajuus voi puuttua. Vastaanotin yhdistää kolme resonoivaa kaistaa, lähetyksen voimakkuutta ja ylätaajuuksia seuraavan paikallisoskillaattorin sekä pienen määrän suoraa radiota. Pyörällä asema pääsee selvemmin läpi.
- MIDI-paneelin KEYS ottaa GATE/DRONEn paikan. Vanha asetus säilyy taustalla ja palautuu, kun KEYS sammutetaan. Vanha presetti ladataan aina KEYS pois päältä. Uuteen tallennukseen valinta jää muistiin. Hostin vanhat parametrit ovat samassa järjestyksessä.
- Jokaisella neljällä äänellä on omat nousu- ja laskuaikansa. Pedaali voi pitää osan äänistä soimassa. RX-efektit ja turvaketju käsittelevät yhteisen tuloksen.

**Miten tarkistettiin**

- [Savutestit](../../Tests/SmokeTests.cpp) läpäisivät paikallisesti Linuxissa JUCE 8.0.15:llä. Prosessori ja käyttöliittymä käännettiin C++20:llä. Testikäännöksessä 53 .avr-tiedostoa upotettiin paikallisella BinaryData-sovittimella 13 sisäänrakennetun presetin rinnalle. Windowsin VST3- ja Standalone-koonti on erillinen Actions-ajo.
- Kapeasta 997 Hz:n testilähetteestä mitattiin 440 Hz:n perussävel ja molemmat vertailutaajuudet 436 ja 444 Hz. Neljän vastaanottimen, stereoerottelun, velocityn, pedaalin ja äänten vaihdon testit läpäistiin 44,1, 48 ja 96 kHz:llä. Ensimmäisessä testissä viereisen äänen toinen osasävel osui vapautetun äänen kohdalle. Mittaus korjattiin valitsemalla erilliset taajuudet. Prosessorin tasolla tarkistettiin myös MIDI-tapahtuman näytekohta, laukaisualue, häntä ja tilan palautus.
- Erillisessä paikallisessa vertailussa v4:n ja kokeiluhaaran 66 presetin stereolähdöistä lasketut tarkistussummat täsmäsivät sekä GATE- että DRONE-ajossa. KEYS tuotti ääntä jokaisella presetillä, neljän äänen ajon korkein huippu oli 0,520. Mittaus 48 kHz, 100 × 512 näytettä/presetti, velocity 0,83. Huippu kuvaa vain tätä koetta.
- Editorin kuvasta tarkistettiin uuden kytkimen paikka. Varsinainen DAW-kuuntelu ja Windows-hostien testaus jäävät erikseen.

**Seuraava kuuntelukoe**

Lataa ensin tuttu asema ja kytke KEYS päälle. Aloita pienellä kaiutinvoimakkuudella. Kokeile, miten tunnistettavana asema säilyy pitkän sävelen alla ja kuinka paljon modulaatiopyörää kannattaa käyttää. Vertaa samalla koetulla äänenvoimakkuudella. Ääniraja on neljä, pedaalin pitämät äänet ja hännät mukaan lukien. I-126:n ehdotus yhteisten osasävelten korostamisesta jäi vielä avoimeksi.

---

## 23.11.2026 (17:15–19:40) – v2:n viimeistely: skooppi, opasteet, tehdaspresetit

Lyhyt mutta tehokas ilta: v2:n viimeistelylistasta valmistuivat lähes kaikki ominaisuudet. Jäljellä ovat asettelun hionta ja käyttöohjeen viimeistely. Kehittäjä arkkitehtuurista: "äänimaailma on juuri sellainen kuin kuvittelin ja toivoin".

**Mitä tehtiin**
- **PREV / NEXT -napit (I-094):** < > presettivalikon viereen sekä MOD FROM/TO- ja ENV TO -valikoiden nimiriville; selaus kiertää ympäri.
- **AUTOMATA (I-098, M-46):** FLEX-nimi vaihdettiin näkyviin kohtiin AUTOMATAksi (väliaikainen ratkaisu v2:een; ID:t ennallaan). ENV 2 sai oman Tap-solun (uusi parametri `flexTap2`, oletus LINK): Trig = ENV 1+2 → vasen klikkaus = Tap 1 (oranssi, ENV 1), oikea klikkaus = Tap 2 (sininen, ENV 2), sama solu uudelleen = LINK.
- **Ryhmitellyt MOD-valikot (I-090):** FROM kolmessa ja TO neljässä sarakkeessa, ryhmäotsikot ja taustasävyt. Kehittäjä: "kelpaa tähän versioon" → asettelun parannus myöhemmin (I-101).
- **Täysi skooppi (M-48):** 4 käyrää omilla väreillään ja uudet lähteet (OUT L/R, Drift, ENV, MOD, AUTOMATA), X/Y-tila (Lissajous, attraktori, stereokuva), GLOW-jälkihehku, koon muutos kulmasta; paikka, koko ja asetukset muistetaan.
- **Tehdaspresetit (M-47):** kehittäjän 48 tallennusta upotettiin pluginiin (`factory-presets/`, JUCE BinaryData). 10 ongelma- tai kysymysnimistä jätettiin pois. Uusi tehdaspreset = .avr-tiedoston kopiointi kansioon.
- **Bugikorjaus:** tilasta puuttuva parametri jäi JUCEssa edellisen presetin arvoon → nyt oletusarvo (LOAD, DAW-projektit, tehdaspresetit).
- **Reitityksen korostus:** hiiri MOD-, ENV- tai AUTOMATA-paneelin päällä → lähde ja kohde hehkuvat vihreinä; hiiri moduloidun nupin päällä → sitä moduloivat paneelit hehkuvat.
- **Hints FULL / SUBTLE / OFF** korvasi TIPS-painikkeen.
- **Help-tila:** ?-painike, selitysruudut kaikkien paneelien päälle (tekstit `Source/PanelHelp.h`, kehittäjä hyväksyi).
- **Käyttöohjeen luonnos** `docs/USER-GUIDE.md` (englanniksi): paneelit, rekisterin ohje, AUTOMATAn Tap 1 / Tap 2, modulaatiovinkki, laukaisuoktaavi, skooppi.

**Päätökset**
- FLEX → AUTOMATA väliaikaisena nimenä v2:een (M-46).
- Skoopin asetukset käyttäjän asetuksiin, ei projektiin; ei SETUP-välilehteä (M-48).
- Tehdaspresetit upotettuina .avr-tiedostoina eikä Presets.h:n arvotaulukoina (M-47).
- Käyttöohjeeseen selvä ohje AUTOMATAn Tap 2:n käytöstä (oikea klikkaus ei näy käyttöliittymästä itsestään).

**Kokeiltu ja hylätty / muutettu**
- Nupin päällä oleva hiiri käynnisti aluksi aina reitityksen korostuksen, mikä olisi peittänyt valintanuppien oman kohdehehkun (I-093) → korostus vain, kun nuppia oikeasti moduloidaan.

**Uudet ideat (IDEAT.md)**
I-101 MOD-valikoiden asettelun parannus myöhemmissä versioissa.

**Kesken / seuraava askel**
- Kehittäjä kokeilee syntikkaa ja tekee presettejä; parhaat siirretään `factory-presets/`-kansioon.
- Asettelun hionta lähipäivinä.
- Käyttöohjeen tarkistus (kehittäjä) ja GUIDE-sivun päivitys (Tap 2, Hints, ?, skooppi).
- Ennen julkista v2:ta: presettien karsinta (I-096: Mod, Feedback B, muunnelmat, "Test:"-presetit), Release-käännös ja prosessorikuorma, pluginval.
- HOW-IT-WORKS-osiot (aaltomuodot, FM-tyypit, rekisteri, envelopet, stereo, DIFF, AUTOMATA) ehdotetaan kehittäjälle ensin.

---

## 22.11.2026 (12:30–20:00) – versio 2 lähes valmiiksi, paneelit lukittu

Pitkä päivä, jonka aikana v2:n ominaisuudet valmistuivat ja paneelit lukittiin (M-45). Kehittäjä: "olen varma että modulaarisyntikoista pitävät rakastavat tätä" – v2:ta harkitaan tarjottavaksi julkisesti palautteen keräämiseksi (I-095).

**Mitä tehtiin**
- **Aaltomuodot (I-075, M-37):** jokaiseen oskillaattoriin SQR / W1 / W2; kaksi muotoiltavaa aaltoa (Shape: sini → kolmio → kantti/PWM, Skew: saha / pulssinleveys) ja aaltomuotonäyttö SET/LIVE. Myöhemmin WAVE 1 ja 2 yhdistettiin yhdeksi WAVES-paneeliksi (1/2-valitsin), joka himmenee, jos mikään oskillaattori ei käytä niitä.
- **DRONE-tilan 4 s fade-in** käynnistyksessä ja GATE → DRONE -vaihdossa (I-080).
- **FM-tyyppi EXP / LIN / TZ (I-079, M-38):** globaali kytkin CONTROL-paneelissa; through-zero sallii negatiivisen taajuuden. Vaihto muuttaa ääntä paljon mutta ei naksu.
- **Rekisteri (M-39):** Clock Div, Data Div, Length 2–8 (lyhyet toistuvat kuviot), **DAC Pitch** (kvantisoitu rekisterimelodia: kohde, Range, Scale; I-084), hidas rekisteri alle 50 Hz → DAC pois miksauksesta + SLOW-ilmoitus (I-087). Alkukuvio 0xB2 korjasi bugin, jossa Loop 100 % -preset (arpeggio) oli hiljaa latauksen jälkeen. Kehittäjä: "dac on nyt paljon parempi".
- **Envelopet ENV 1 DECAY (Decay, Random) ja ENV 2 AHD:** TO + bipolaarinen Amount, TRIG-painike (I-076), nuotit C0 / D0, myös MOD-lähteinä; myöhemmin ENV 1/2 AMOUNT MOD-kohteiksi. Kehittäjä: "envelopet ovat todella hyvä lisä".
- **RESET** (painike + F0) kaikille oskillaattoreille (M-41); oskillaattorikohtaiset resetit poistettu suunnitelmasta (M-42) – reset vaikuttaa monessa presetissä vain vähän.
- **Feedback A/B solo ja mute (I-088), skannaus-LEDien LIVE/SET (I-089), skannauksen hehku jo hiiren ollessa nupin päällä (I-074), kohteen korostus valintanuppia käännettäessä (I-093).**
- **Stereo (M-43):** kaksi moottoria L/R; Spread (virityserö + Driftin vaihe-ero) ja Couple (R kuulee L:n modulaattorit); MONO-kytkin; Output-paneelin välilehdet TAP / STEREO. Kehittäjä: "hieno efekti", monona ei ongelmia.
- **Difference rectifier (SUM / DIFF, M-44):** "kuulostaa oikein hyvältä".
- **FLEX = AUTOMATA (M-44):** 16 solun soluautomaatti (Rule, Clock + Div, Tap-solu klikkaamalla, Trig → ENV 1 / ENV 2 / molemmat / RESET, STEP/SEED, E0, MOD-lähde FLEX). "toimii hyvin".
- **Korjauksia:** UI:n FPS-pudotus Feedback-säädöissä (koko paneeli piirrettiin 30 krt/s → vain hehkujen alue), kaatuminen käynnistyksessä (WAVES-himmennys ennen nuppien luontia), Feedback-paneelien arvotekstien päällekkäisyys, ms-arvot yli sekunnin sekunteina.
- **Presetit:** kehittäjän uudet tallennukset; selvät kirjoitusvirheet tiedostonimissä korjattu (alerts, periodic, pwm) – `incoming_teletype_date` jätettiin tahallaan.

**Päätökset**
- v2:n loppulaajuus (M-44): stereo-panneri myöhempiin versioihin; FLEXin sisällöksi AUTOMATA (siirretty v4:stä); v2:een yksi FLEX-paikka, ei LFO-paikkoja (M-40).
- **v2:n paneelit lukittu (M-45).** Jäljellä viimeistely: täysi skooppi, help-tila, Hints, reitityksen korostus, ryhmitellyt valikot (I-090), PREV/NEXT-napit (I-094), FLEXiin oma Tap kummallekin envelopelle (I-098), asettelun hionta, käyttöohje (rekisteri + "kaiken ei tarvitse moduloida kaikkea").

**Kokeiltu ja hylätty / muutettu**
- Lineaarista FM:ää ei saatu rätisemään – ei ongelma.
- Couplingin alkuperäinen idea (vaiheiden vetäminen L:ää kohti) olisi lukinnut kanavat ja kumonnut Spreadin → toteutettiin modulaattorisignaalien sekoituksena.
- Hitaan DAC:n napsuntaa ei tehty valittavaksi: kehittäjän mukaan se on yleensä hyvin hiljaista.

**Uudet ideat (IDEAT.md)**
I-082 nuoteilla soitettavat toiminnot, I-085/I-086 rekisterin lisäideat (myöhemmin), I-090 ryhmitellyt MOD-valikot, I-091 oskillaattorin virityslukko (v3?), I-092 NLC-henkiset mikserin jälkeiset moduulit, I-094 PREV/NEXT-napit, I-095 v2 julkisesti palautteelle, I-096 sisäänrakennetut presetit (ehdokas: `multiple_alien_alerts3`, varsinkin ENV 2:n käsilaukaisulla), I-097 Feedback A/B yhdeksi paneeliksi, I-098 FLEXiin kaksi Tapia, I-099 laajennettu mikseri toiselle sivulle (v3?), I-100 FM-tyyppi MOD-kohteeksi (v3?).

**Kesken / seuraava askel**
- v2:n viimeistely, esim. I-094 PREV/NEXT-napit ja I-098 kaksi Tapia (pieniä), sitten I-090 ryhmitellyt valikot ja täysi skooppi.
- Ennen julkista v2:ta: tehdaspresetit (I-096), Release-käännös ja prosessorikuorma (kaksi moottoria), pluginval, käyttöohje.
- HOW-IT-WORKS-osiot (aaltomuodot, FM-tyypit, rekisteri, envelopet, stereo, DIFF, AUTOMATA) ehdotetaan kehittäjälle ensin.

---

## 21.11.2026 (17:30–21:55) – v1 valmiiksi, versio 2 alkuun: modulaatio

Ilta alkoi sängyltä läppärillä: AudioPluginHostin plugin-ikkuna jäi toiselle näytölle, ja se korjattiin nollaamalla ikkunan koordinaatit `radio.filtergraph`-tiedostosta. Kehittäjä teki kaksi linjausta: oppiminen ei ole enää päätavoite (I-051, CLAUDE.md kevennetty), ja plugin jaetaan ilmaiseksi itch.io:ssa (I-052, M-27).

**Mitä tehtiin (v1)**
- **Presettipalaute läpi:** kehittäjän presettien nimet olivat kuuntelumuistiinpanoja, ja niistä löytyi bugeja ja ideoita (I-063…I-073).
  - **Porttimittari:** `OUT … Hz` / `STATIC`, ja STATIC-portti himmenee.
  - **CLEAN-pehmennys porteille ja DAC:lle:** napsunta pois. Ensimmäinen kiinteä 1,5 ms:n versio hiljensi nopeat portit (`ufo_rock_crushing_plant`), joten se korvattiin mukautuvalla (10 % muutosten välisestä ajasta, enintään 1,5 ms).
  - **Tuner:** tasatehoinen LP → BP → HP -liukuma, BP:hen +6 dB, CUT-mittari.
  - **Muut:** lähtötaso +12 dB (M-33), Global FM -nimi Chaosille, Osc 6 aina HI, solo/mute sykkii.
- **Opasteet kevyesti (M-34):** TIPS-painike, yksinkertainen skooppi (lähde, aika, TRIG, AUTO), FLOW-signaalikaavio ja GUIDE-vinkkisivu.
- **TUNE-työkalu pois v1:stä (M-32):** sweet spotit tallentuvat SAVE-presetteinä.
- **Git:** tagi `v1-feature-complete` ja haara `release-v1` julkaisutöille. v2:ta kehitetään `main`-haarassa (M-35). Käynnistimet `start-host-V2.bat` / `start-standalone-V2.bat`, ja versio näkyy otsikossa (`v2.0.0 dev`).

**Mitä tehtiin (v2)**
- **Laajuus tarkistettiin v1:n oppien valossa (M-36), teema soitettavuus:** MOD-paikat, envelopet, oskillaattorien resetit ja v1:stä siirretyt. Morph, tahdistettu LFO ja Randomize jäivät pois. Aaltomuodot kirjattiin kokeiluksi (I-075).
- **Tiivis asettelu:** sama 1280×600, alariville tila modulaatiolle. Luonnos `docs/ui-mockups/v2-compact-layout-draft.png`.
- **MOD 1 / MOD 2:** From (OSC 1–6, portit, DAC, Drift X/Y, velocity, modulaatiopyörä, aftertouch), To (31 kohdetta), Amount ja Smooth. Listoille on varattu kiinteä koko. Moduloidussa nupissa näkyy vihreä kaari ja piste. Modulaatio lisätään vasta parametrien pehmennyksen jälkeen, joten nopea modulaatio ei laimene.
- **Kehittäjä:** "noista kahdesta mod source/dest valitsimesta on jo hyvin paljon iloa".

**Kokeiltu ja hylätty**
- Kiinteä 1,5 ms:n reunapehmennys (ks. yllä).
- Ensimmäinen skooppiversio kaatoi pluginin käynnistyksessä (lähde −1 luki oskillaattoria −2). Skoopin veto ylöspäin pysähtyi. Molemmat korjattiin.

**Kuvat**
- `media/2026-11-21-flow-diagram.png`
- `media/2026-11-21-ui-v2-compact.png`
- `media/2026-11-21-ui-v2-mod-panels.png`

**Jäi kesken / seuraavaksi**
- **v2 askel 2: envelopet DECAY ja AHD,** manuaaliset laukaisupainikkeet heti alusta (I-076).
- **v1:n julkaisutyöt `release-v1`-haarassa ensi viikolla:** INIT, tehdaspresetit, kaaostesti, pluginval, Release-käännös, alueiden lukitus.
- **Avoimia:** onko basso liian voimakas, kun Tuner on matalalla BP:ssä; Feedbackin korostus hiiren ollessa nupin päällä (I-074); aaltomuotokokeilu (I-075).

---

## 20.–21.11.2026 (16:00–00:50) – Ensimmäinen kokonainen soitin: moottori, käyttöliittymä ja Tuner

Pitkä ja tuottoisa sessio. Kehittäjä heräsi n. klo 14, nukkui pitkästä aikaa oikein hyvin ja oli täynnä energiaa.

**Mitä tehtiin**
- **Äänimoottori (vaiheet 1–7):** parametritaulukko (pysyvät ID:t), turvaketju (NaN-vahti → DC-esto → limitteri → leikkuri), kuusi kanttioskillaattoria eksponentiaalisessa FM-ketjussa, kaaos-makro, logiikkaportit A/B, 8-bittinen siirtorekisteri + DAC, takaisinkytkennät A/B valittavine skannausjoukkoineen, Tap-kuuntelukohta ja Drift (Rösslerin kaaos).
- **Perus-UI (vaihe 8):** v3-mockupin tyyli, skaalautuva, presettivalikko ja SAVE/LOAD (.avr).
- **Informatiivisuus (vaihe 9):** "kuuluuko tämä?" -himmennys, oskillaattorien aktiivisuus-LEDit, LO-värikoodaus, FM-ketjun nuolet, roolimerkit ja hover-korostus, VU-mittarit, rekisterin kellomittari, Drift X/Y -näyttö, tooltipit, oskillaattorien todelliset taajuudet, skannausnuppien hehku, solo/mute.
- **Tuner-filtteri (vaihe 10):** oma SVF, LP → BP → HP -liukuma, resonanssi, Tuner Drift.
- **Kirjanpito:** idealista `IDEAT.md` (I-001…I-050), Muutosloki M-01…M-26, `HOW-IT-WORKS.md` (Scanning, Tap, Chaos), kehittäjän presetit ja graafit.

**Kuulohavainnot**
- Ääni on parempi kuin uskallettiin odottaa: "kuulostaa juuri avaruudelta ja radiokohinalta", selviä huonoja alueita ei löytynyt. Siksi TUNE-työkalu ei ehkä ole tarpeen (päätös vaiheessa 11).
- Rekisterin sweet spot tuottaa 90-luvun modeemiääntä. Tune n. −7 on toistuva sweet spot DRONE-tilassa.
- Harva rakeinen rätinä syvällä FM:llä: syy on kantoaallon painuminen infraäänelle. Ratkaisuja ovat HI-alaraja 50 Hz, CLEAN/RAW ja nyt Tuner; lopullinen päätös vaiheessa 11.

**Kokeiltu ja muutettu**
- Slew kiinteänä aikana häivytti nopean kellon äänen → muutettiin suhteelliseksi kellon nopeuteen (I-044).
- Drift Cycle 20 min oli liian pitkä testaamiseen → 1–15 s.
- MIDI-paneeli siirrettiin alariville, koska oskillaattoriosio oli liian tiivis 125 %:n näyttöskaalauksella. Tuner sijoitettiin logiikkariville samasta syystä.

**Jäi kesken / seuraavaksi**
- Tunerin kuuntelutesti rätinätallennuksella (`presets/some_crackle_can_it_be_filtered.avr`) ja sen HOW-IT-WORKS-osio (näytetään ensin kehittäjälle).
- Visuaalisuuden lisäideat, myös Gate A/B:n visualisointi (I-047).
- Takaisinkytkentäkaaret (I-035:n loppuosa) ja vihjeasetus OFF/SUBTLE/FULL.
- Vaihe 11: äänen viimeistely (rätinäpäätös, CLEAN/RAW I-026, alueet).

Kuvakaappaukset: `media/2026-11-20-ui-9-*.png`, `media/2026-11-21-ui-midi-bottom-row.png`, `media/2026-11-21-ui-mute-lohi-stacked.png`, `media/2026-11-21-ui-tuner.png`.

---

## 20.11.2026 – Työkaluketju toimii: ensimmäinen ääni

- Projekti pystyyn: CMake hakee JUCE 8.0.15:n automaattisesti, ja Visual Studio 2026 kääntää sen.
- Ensimmäinen plugin: hiljainen siniaalto (enintään −24 dBFS), joka soi vain, kun nuotti on pohjassa. Lopussa on kova leikkuri ±1,0.
- Käännettiin VST3, Standalone-versio ja JUCEn AudioPluginHost, jolla pluginia voi testata ilman DAWia.
- Opittua: pluginin ydin on `processBlock`, jota host kutsuu jatkuvasti. Äänisäikeessä ei saa varata muistia, ja parametrien ID:t ovat pysyviä.
- Opittua: Git Bash muuttaa `/`-alkuiset komentoriviliput poluiksi, joten MSBuildille annetaan `-v:minimal`.

Media: –
