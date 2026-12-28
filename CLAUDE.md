# Avaruusradio VSTi – ohjeet Claude Codelle

Kokeellinen avaruusambient-drone/kohinainstrumentti (VST3 + Standalone). C++20, JUCE 8 (FetchContent, lukittu tagiin `8.0.15`), CMake, Visual Studio 2026, Windows. Kohde-DAWit Cubase Elements ja Renoise (kehittäjän päätös 25.11.2026, M-55; FL Studiota ei hankita).

**Suunnitelma:** `docs/avaruusradio-suunnitelma.md` (pääsuunnitelma), `docs/avaruusradio-versiot-ja-ideat.md` (versiot lyhyesti), `docs/avaruusradio-v4-ideat.md`. Lue suunnitelma ennen uuden vaiheen aloittamista. Toteutusjärjestys on suunnitelman kohdassa "Toteutusjärjestys".

**Laajuus:** v1 on lukittu. Toteuta vain v1:ksi määriteltyjä ominaisuuksia, ellei käyttäjä toisin sano.

**Ideakirjanpito (huolellisesti):**
- **Uusi idea kirjataan aina ensin idealistaan `docs/IDEAT.md`** – ei suoraan mihinkään versioon eikä koodiin. Merkintä: tunniste I-nnn, nimi, päivämäärä, lähde (kehittäjä / selain-Claude / Claude Code), kuvaus, liittyy-viittaus, tila (*uusi / harkinnassa / siirretty vX / toteutettu / hylätty / linjaus*, perustelu aina mukaan). Osiot ovat tiloja: kun tila muuttuu, merkintä siirretään oikeaan osioon; osion sisällä tunnisteen mukaan. Tiedoston alussa on "seuraava vapaa tunniste" – päivitä se.
- Idea siirretään versioon vasta, kun kehittäjä päättää: tila "siirretty vX (pvm, perustelu)" idealistaan + kirjaus suunnitelmaan.
- **Jokainen poikkeama alkuperäisestä suunnitelmasta kirjataan suunnitelman Muutoslokiin** (M-nn): mitä muuttui → miksi → vaikutus. Yksityiskohdat Päätökset-osioon.
- Kuunteluhavainnot kuuluvat suunnitelman Viritysmuistiinpanoihin, eivät idealistaan.

## 1. Työnjako ja työtapa
- Claude kirjoittaa koodin. Oppiminen ei ole enää päätavoite (linjaus I-051, 21.11.2026): tavoite on valmis, jaettava plugin.
- Kehittäjä osaa Pythonia, ei C++:aa. **C++- ja JUCE-käsitteitä selitetään vain pyydettäessä.**
- Selitykset kehittäjälle **suomeksi**, lyhyesti: mitä tehdään ja miksi (äänen ja käyttäjän kannalta, ei koodin opetusta).
- Koodiin selittävät kommentit **suomeksi**: mitä tämä tekee ja miksi.
- Käyttöliittymän tekstit (parametrien nimet, painikkeet, tooltipit) **englanniksi**.
- Pienet askeleet: yksi muutos kerrallaan, käännä ja kuuntele ennen seuraavaa. Kerro jokaisen askeleen lopuksi, mitä kehittäjän pitää kokeilla ja mitä hänen pitäisi kuulla.
- **Testikorostus:** kun annat testiohjeen, päivitä `Source/DevTestFocus.h`:n lista `testFocusParams` niillä parametreilla, joita ohjeessa pyydetään säätämään, ja käännä. Debug-käännöksessä niiden nimen eteen tulee "» ", jolloin ne erottuvat editorin pitkästä listasta. Vain näyttönimi muuttuu (ID ei).
- Commitoi vasta, kun käännös on onnistunut (tarkista exit-koodi; älä ketjuta commitia epäonnistuneen käännöksen perään).
- Ennen isompaa muutosta (arkkitehtuuri, uudet riippuvuudet, JUCE-version vaihto, pysyvät tunnisteet): kerro lyhyesti suunnitelma ja odota hyväksyntä.

## 2. Kuulon turvallisuus – ehdoton
- Lähtöketju on aina: äänimoottori → miksaus → filtteri → voimakkuus → MIDI-gate → **NaN/inf-vahti → DC-esto → limitteri (n. −1 dBFS) → kova leikkuri ±1.0** → ulos.
- Turvaketju on toteutettu luokassa `SafetyChain` (`Source/SafetyChain.*`), jota `processBlock` kutsuu viimeisenä. Sitä **ei koskaan** saa ohittaa: ei parametria, bypass-kytkintä, debug-lippua eikä `#ifdef`iä.
- Turvalliset oletukset: matala äänenvoimakkuus, lyhyt fade-in käynnistyksessä ja presettiä vaihdettaessa, maltillinen kaaos ja resonanssi, oletustila GATE.
- Muistuta kehittäjää kuuntelemaan kaiuttimista matalalla tasolla, kun uusi ääntä tuottava osa testataan ensimmäistä kertaa.

## 3. Tekniset säännöt
- Parametrit: AudioProcessorValueTreeState, pehmennys SmoothedValue.
- **Parametritaulukko** `paramTable` (`Source/Parameters.h`) on ainoa paikka, jossa parametrit kuvataan (ID, nimi, min, max, keskiarvo/käyrä, askel, oletus, yksikkö, pehmennysaika). DAW näkee ja tallentaa vain 0–1-arvot; muunnos todellisiksi arvoiksi tehdään omassa koodissa (`toRealValue` / `toNormalised`). Uudet parametrit lisätään taulukon loppuun.
- **Parametri-ID:itä (`ParamIDs`) ei koskaan muuteta, poisteta eikä käytetä uudelleen.** Uusia saa lisätä. Näyttönimen saa vaihtaa, ID:tä ei. Uudet parametrit saavat oletusarvon vanhaa tilaa ladattaessa.
- Tilaan tallennetaan versionumero (`stateVersion`, `Parameters.h`).
- Myös `PLUGIN_MANUFACTURER_CODE` (`Avru`) ja `PLUGIN_CODE` (`Avr1`) CMakeLists.txt:ssä ovat pysyviä.
- Parametriketju rakennetaan kerroksina: perusarvo → (morph) → (modulaatio) → drift → kaaos-makro → (stereo-offset) → moottori.
- Vain soitettavat parametrit ovat automatisoitavia; asetukset tallennetaan tilaan (ks. suunnitelman "Automaatiojako").
- Äänisäikeessä (`processBlock`) ei varata muistia, ei lukita mutexeja, ei tehdä levy-, I/O- eikä UI-operaatioita. Data UI:lle kulkee lukituksettomilla jonoilla.
- MIDI luetaan näytetarkasti MidiBufferista; nuotit käsitellään MIDI-numeroina (0–127).
- Äänimoottori on oma luokkansa (stereovalmius: kaksi moottoria rinnakkain myöhemmin).

## 4. Dokumentointi ja Git
Kehittäjä seuraa työtä myös selaimen Claude-chatissa: claude.ai-projekti lukee GitHub-repoa `s2000591/avaruusradio`. Siksi kaikki oleellinen kirjataan repoon ja pushataan.
- Commit jokaisen toimivan askeleen jälkeen; selkeä commit-viesti (mitä ja miksi).
- Kun toteutus poikkeaa suunnitelmasta tai syntyy uusi päätös, päivitä myös `docs/avaruusradio-suunnitelma.md` (poikkeama → Muutosloki perusteluineen; ideat → `docs/IDEAT.md`, ks. Ideakirjanpito yllä).
- **`docs/HOW-IT-WORKS.md`** = algoritmien kuvaukset pluginin käyttäjille, **englanniksi**, edistyneen modulaarikäyttäjän tasolla (ei ohjelmointia, ei perusasioita kuten tavallinen LFO tai decay-envelope). Lyhyesti ja tiiviisti. Kun algoritmi valmistuu tai muuttuu: ehdota osiota ja **näytä teksti kehittäjälle ensin**, lisää vasta hyväksynnän jälkeen. Yksi algoritmi kerrallaan.
- Suunnitelmadokumentteja päivitetään myös selaimen Claudessa; kehittäjä tuo uudet versiot `docs/`-kansioon, ja Claude Code commitoi ne.
- Älä commitoi build-kansioita tai IDE-tiedostoja (.gitignore).
- Kun kehittäjä sanoo **"lopetetaan"** tai **"kirjaa sessio"**:
  1. Kysy session alku- ja loppuaika, tai tarkista nykyinen kellonaika itse (`date`) ja ehdota sitä loppuajaksi.
  2. Lisää rivi tiedostoon `docs/TYOAIKA.md` ja päivitä sen alla oleva rivi "Yhteensä: X h". Tunnit yhden desimaalin tarkkuudella, desimaalipilkulla.
  3. Kirjoita merkintä kehityspäiväkirjaan `docs/devlog/DEVLOG.md`, uusin ylimpänä: päivämäärä, otsikko ja lyhyesti mitä tehtiin, mitä kokeiltiin ja hylättiin (ja miksi), mitä päätettiin, mikä jäi kesken ja seuraava askel. Viittaa mediaan (`docs/devlog/media/`), jos sellaista on.
  4. Commit + **push GitHubiin**, jotta muutokset näkyvät selaimen Claudelle (kehittäjä painaa siellä Sync).
- Kun kehittäjä mainitsee kulun, lisää se tiedostoon `docs/KULUT.md` ja päivitä yhteissumma.

## 5. Käännös ja testaus
```
cmake -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Debug --target Avaruusradio_VST3 Avaruusradio_Standalone
cmake --build build --config Debug --target AudioPluginHost
```
- `cmake` ei ole PATHissa: käytä Visual Studion mukana tulevaa `C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe`.
- Git Bashissa MSBuild-liput annetaan muodossa `-v:minimal`, ei `/v:minimal` (Git Bash muuttaa `/`-alkuiset argumentit poluiksi).
- Jos VST3:n linkitys epäonnistuu virheellä LNK1168, AudioPluginHost (tai DAW) pitää pluginia auki: pyydä kehittäjää sulkemaan se.
- Testaus aluksi Standalonella ja JUCEn AudioPluginHostilla (`start-standalone.bat`, `start-host.bat`); Cubase Elements ja Renoise myöhemmin. Ennen julkaisua pluginval.
- **Versiot (M-66):** `main` = versio 4 (kehitys ja julkaisu, CMake `VERSION 4.x`, mukana KEYS). Vanhat versiot omissa haaroissaan: `v3`, `v2`, `release-v1`. Version 2 testaus: **`start-host-V2.bat`** ja **`start-standalone-V2.bat`** (varoittavat, jos haara ei ole `v2`). Plugin näyttää versionsa otsikon vieressä (esim. `v2.0.0 dev`). Kun annat testiohjeen versiolle 2, viittaa näihin bat-tiedostoihin.
- **Versio 3 (M-56):** haarassa **`v3`** (CMake `VERSION 3.x`). Testaus: **`start-host-V3.bat`** ja **`start-standalone-V3.bat`** (varoittavat, jos haara ei ole `v3`). GitHub Actions kääntää myös `v3`-haaran.
- **Versio 4 (M-59):** kehitys haarassa **`main`** (28.12.2026 asti `v4`, CMake `VERSION 4.x`). Testaus: **`start-host-V4.bat`** ja **`start-standalone-V4.bat`**. GitHub Actions kääntää myös `v4`-haaran. v4 tehdään buildeina: 1 logiikka ja rekisteri, 2 modulaattorit, 3 mikseri + efektit (2 RX-paikkaa), 4 PLL Tunerin tilana. **v4 käyttää yhteistä kirjastoa alimoduulina** (`lib/kirjasto`, `s2000591/kirjasto`): kloonauksen jälkeen `git submodule update --init`; kirjaston päivitys `git submodule update --remote lib/kirjasto` + commit. Efektit kirjoitetaan kirjastoon (I-123).

Tuotokset (Debug):
- VST3: `build/Avaruusradio_artefacts/Debug/VST3/Avaruusradio.vst3`
- Standalone: `build/Avaruusradio_artefacts/Debug/Standalone/Avaruusradio.exe`
- AudioPluginHost: `build/AudioPluginHost/AudioPluginHost_artefacts/Debug/AudioPluginHost.exe`
