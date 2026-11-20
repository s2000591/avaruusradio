# Devlog

Uusin merkintä ylimpänä. Kuvakaappaukset ja äänitiedostot ovat kansiossa `media/`.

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
