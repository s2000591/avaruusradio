# Avaruusradio – projektin periaatteet

VST3-instrumentti Windowsille: C++20, JUCE 8 (FetchContent, lukittu tagiin `8.0.15`), CMake, Visual Studio 2026.
Kehittäjä on edistynyt aloittelija (Python-tausta, C++ uutta): Claude kirjoittaa koodin, kehittäjä oppii sivussa.

## 1. Kuulon turvallisuus ensin (ehdoton)
- Lähtöketjun loppuun tulee aina tässä järjestyksessä: **NaN/Inf-vahti → DC-esto → limitteri → kova leikkuri ±1.0**.
- Turvaketjua **ei koskaan** saa ohittaa: ei parametria, bypass-kytkintä, debug-lippua eikä `#ifdef`iä, joka poistaisi sen.
- Nykytila: koko ketju on toteutettu luokassa `SafetyChain` (`Source/SafetyChain.*`), jota `processBlock` kutsuu viimeisenä.
- Oletustasot ovat matalia. Uusi äänilähde testataan ensin hiljaisella tasolla.
- Äänisäikeessä (`processBlock`) ei varata muistia, ei lukita mutexeja, ei tehdä tiedosto- eikä I/O-operaatioita.

## 2. Parametri-ID:t ovat pysyviä
- ID-merkkijonot (`ParamIDs`-nimiavaruus, `Parameters.h`) tallentuvat DAW-projekteihin ja preseteihin.
- **ID:tä ei koskaan muuteta, poisteta eikä käytetä uudelleen.** Uusia saa lisätä.
- Näyttönimen ("Volume") saa vaihtaa, ID:tä ei.
- Kaikki parametrit kuvataan yhdessä paikassa: `paramTable` (`Parameters.h`). Uudet lisätään taulukon loppuun.
- Samoin `PLUGIN_MANUFACTURER_CODE` (`Avru`) ja `PLUGIN_CODE` (`Avr1`) CMakeLists.txt:ssä ovat pysyviä.

## 3. Työtapa
- Pienet askeleet: yksi muutos kerrallaan, käännä ja testaa ennen seuraavaa.
- Kysy ennen isoja päätöksiä (arkkitehtuuri, uudet riippuvuudet, JUCE-version vaihto, pysyvät tunnisteet).
- Selitykset kehittäjälle **suomeksi**, lyhyesti: mitä tehdään ja miksi.
- Koodikommentit englanniksi tai suomeksi, kunhan ne ovat selkeitä.
- Käyttöliittymän tekstit (parametrien nimet, painikkeet) **englanniksi**.

## 4. Kirjanpito (docs/)
- Kun kehittäjä sanoo **"lopetetaan"** tai **"kirjaa sessio"**:
  1. Kysy session alku- ja loppuaika, tai tarkista nykyinen kellonaika itse (`date`) ja ehdota sitä loppuajaksi.
  2. Lisää rivi tiedostoon `docs/TYOAIKA.md` ja päivitä sen alla oleva rivi "Yhteensä: X h". Tunnit kirjataan yhden desimaalin tarkkuudella ja desimaalipilkulla.
  3. Kirjoita lyhyt merkintä tiedostoon `docs/devlog/DEVLOG.md`, uusin ylimpänä: päivämäärä, otsikko, 3–6 riviä selkokielellä siitä, mitä saatiin aikaan ja mitä opittiin. Viittaa mediaan (`docs/devlog/media/`), jos sellaista on.
  4. Tee commit.
- Kun kehittäjä mainitsee kulun, lisää se tiedostoon `docs/KULUT.md` ja päivitä yhteissumma.

## Käännös
```
cmake -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Debug --target Avaruusradio_VST3 Avaruusradio_Standalone
cmake --build build --config Debug --target AudioPluginHost
```
Git Bashissa MSBuild-liput annetaan muodossa `-v:minimal`, ei `/v:minimal` (Git Bash muuttaa `/`-alkuiset argumentit poluiksi).

## Tuotokset (Debug)
- VST3: `build/Avaruusradio_artefacts/Debug/VST3/Avaruusradio.vst3`
- Standalone: `build/Avaruusradio_artefacts/Debug/Standalone/Avaruusradio.exe`
- AudioPluginHost: `build/AudioPluginHost/AudioPluginHost_artefacts/Debug/AudioPluginHost.exe`
