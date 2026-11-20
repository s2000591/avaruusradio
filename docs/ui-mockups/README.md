# Käyttöliittymän mockupit

Kopio claude.ai:n Design-kankaan "Avaruusradio – UI mockup" tiedostoista (versio 1795184933-d410, tallennettu reposta 20.11.2026).
Alkuperäinen, katseltava kangas: https://claude.ai/artifact/Mq1DNfkWQGCeTSd6D9tYCA

| Tiedosto | Sisältö | Koko |
|---|---|---|
| `Main.dc.html` | v1-pääpaneeli, tumma teema (grafiitti + meripihka-LEDit) | 1360×840 |
| `V2.dc.html` | v2-paneeli, vaalea teema (morph, MOD 1/2, LFO, skooppi) – liian korkea | 1360×1100 |
| `V3.dc.html` | v3 tiivis versio: 5 modulaattoria + MIDI, interaktiivinen | 1280×820 |
| `Flow.dc.html` | Signaalinkulkukaavio (modulaatio, äänipolku, takaisinkytkentä, MIDI) | 1960×936 |
| `canvas.json` | Kankaan asettelu (taulujen paikat ja nimet) | |

**Huom:** tiedostot ovat Design-kankaan lähdemuotoa (`<x-dc>`, `sc-for`, `{{…}}`-paikkamerkit ja `DCLogic`-skripti). Ne eivät renderöidy oikein suoraan selaimessa avattuina, koska ne tarvitsevat kankaan ajoympäristön (`support.js`). Katso ne yllä olevasta linkistä. Reposta ne näkyvät selaimen Claudelle ja toimivat referenssinä JUCE-käyttöliittymää tehtäessä (värit, mitat, asettelu, tarrat).

Jos kangasta muutetaan claude.ai:ssa, nämä kopiot eivät päivity itsestään – ne pitää viedä repoon uudelleen.
