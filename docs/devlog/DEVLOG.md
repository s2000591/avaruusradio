# Devlog

Uusin merkintä ylimpänä. Kuvakaappaukset ja äänitiedostot ovat kansiossa `media/`.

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
