# Devlog

Uusin merkintä ylimpänä. Kuvakaappaukset ja äänitiedostot ovat kansiossa `media/`.

---

## 20.11.2026 (ilta) – KESKEN: täydennetään, kun sessio kirjataan

Muistiinpanoja session aikana:
- Kehittäjä heräsi n. klo 14, nukkui pitkästä aikaa oikein hyvin ja oli täynnä energiaa – pitkä ja tuottoisa sessio.

---

## 20.11.2026 – Työkaluketju toimii: ensimmäinen ääni

- Projekti pystyyn: CMake hakee JUCE 8.0.15:n automaattisesti, ja Visual Studio 2026 kääntää sen.
- Ensimmäinen plugin: hiljainen siniaalto (enintään −24 dBFS), joka soi vain, kun nuotti on pohjassa. Lopussa on kova leikkuri ±1,0.
- Käännettiin VST3, Standalone-versio ja JUCEn AudioPluginHost, jolla pluginia voi testata ilman DAWia.
- Opittua: pluginin ydin on `processBlock`, jota host kutsuu jatkuvasti. Äänisäikeessä ei saa varata muistia, ja parametrien ID:t ovat pysyviä.
- Opittua: Git Bash muuttaa `/`-alkuiset komentoriviliput poluiksi, joten MSBuildille annetaan `-v:minimal`.

Media: –
