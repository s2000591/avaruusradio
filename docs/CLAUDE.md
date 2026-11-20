# Avaruusradio VSTi – ohjeet Claude Codelle

Kokeellinen avaruusambient-drone/kohinainstrumentti (VST3 + Standalone). C++ + JUCE, Windows, CMake + Visual Studio Community. Kohde-DAW FL Studio.

**Suunnitelma:** `docs/avaruusradio-suunnitelma.md` (pääsuunnitelma), `docs/avaruusradio-versiot-ja-ideat.md` (versiot lyhyesti), `docs/avaruusradio-v4-ideat.md`. Lue suunnitelma ennen uuden vaiheen aloittamista. Toteutusjärjestys on suunnitelman kohdassa "Toteutusjärjestys".

**Laajuus:** v1 on lukittu. Toteuta vain v1:ksi määriteltyjä ominaisuuksia, ellei käyttäjä toisin sano. Uudet ideat kirjataan suunnitelmaan (v2–v4), ei koodiin.

## Työnjako ja työtapa
- Sinä kirjoitat koodin pääasiassa; käyttäjä oppii ja ymmärtää siinä sivussa.
- Käyttäjä osaa Pythonia (Helsingin yliopiston MOOC), ei C++:aa. Selitä C++- ja JUCE-käsitteet lyhyesti, kun ne tulevat ensimmäistä kertaa vastaan (esim. header/cpp-jako, viittaukset, RAII, äänisäie vs. UI-säie). Vertaa Pythoniin, kun se auttaa.
- Koodiin selittävät kommentit suomeksi: mitä tämä tekee ja miksi.
- Pienet askeleet: jokainen askel käännetään ja kuunnellaan ennen seuraavaa. Kerro jokaisen askeleen lopuksi, mitä käyttäjän pitää kokeilla ja mitä hänen pitäisi kuulla.
- Ennen isompaa muutosta: kerro lyhyesti suunnitelma ja odota hyväksyntä.

## Turvallisuus (kuulon suojaus) – ehdoton
- Lähtöketju on aina: äänimoottori → miksaus → filtteri → voimakkuus → MIDI-gate → **NaN/inf-vahti → DC-esto → limitteri (n. −1 dBFS) → kova leikkuri ±1.0** → ulos.
- Turvaketju on olemassa ensimmäisestä äänestä lähtien, eikä sitä voi ohittaa.
- Turvalliset oletukset: matala äänenvoimakkuus, lyhyt fade-in käynnistyksessä ja presettiä vaihdettaessa, maltillinen kaaos ja resonanssi, oletustila GATE.
- Muistuta käyttäjää kuuntelemaan kaiuttimista matalalla tasolla, kun uusi ääntä tuottava osa testataan ensimmäistä kertaa.

## Tekniset säännöt
- Parametrit: AudioProcessorValueTreeState, pehmennys SmoothedValue.
- **Parametri-ID:itä ei koskaan muuteta eikä poisteta.** Uudet parametrit saavat oletusarvon vanhaa tilaa ladattaessa. Tilaan tallennetaan versionumero.
- Parametrialueet ovat yhdessä parametritaulukossa (nimi, min, max, keskiarvo/käyrä, askel, oletus, yksikkö, pehmennysaika); DAW näkee arvot 0–1-asteikolla.
- Parametriketju rakennetaan kerroksina: perusarvo → (morph) → (modulaatio) → drift → kaaos-makro → (stereo-offset) → moottori.
- Vain soitettavat parametrit ovat automatisoitavia; asetukset tallennetaan tilaan (ks. suunnitelman "Automaatiojako").
- Äänisäikeessä ei saa varata muistia, lukita tai tehdä levy-/UI-operaatioita. Data UI:lle kulkee lukituksettomilla jonoilla.
- MIDI luetaan näytetarkasti MidiBufferista; nuotit käsitellään MIDI-numeroina (0–127).
- Äänimoottori on oma luokkansa (stereovalmius: kaksi moottoria rinnakkain myöhemmin).

## Dokumentointi ja Git (tärkeä: käyttäjä seuraa työtä myös Claude-chatissa repon kautta)
- **Kehityspäiväkirja `docs/devlog.md`:** jokaisen session lopuksi lyhyt merkintä uusimmaksi: päivämäärä, mitä tehtiin, mitä kokeiltiin ja hylättiin (ja miksi), mitä tehtiin päätöksiä, mikä jäi kesken ja seuraava askel.
- Kun toteutus poikkeaa suunnitelmasta tai syntyy uusi päätös, päivitä myös `docs/avaruusradio-suunnitelma.md`.
- Commit jokaisen toimivan askeleen jälkeen; selkeä commit-viesti (mitä ja miksi).
- **Session lopuksi: commit + push GitHubiin**, jotta muutokset näkyvät repossa.
- Älä commitoi build-kansioita tai IDE-tiedostoja (.gitignore).

## Testaus
- Aluksi Standalone ja JUCEn AudioPluginHost; FL Studio myöhemmin.
- Ennen julkaisua pluginval.
