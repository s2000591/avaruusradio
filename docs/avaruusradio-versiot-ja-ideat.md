# Avaruusradio – versiot ja ideat (lyhyt kirjanpito)

Lyhyet kuvaukset. Tarkemmat tiedot: avaruusradio-suunnitelma.md ja avaruusradio-v4-ideat.md. Päivitetty 19.11.2026; ideakirjanpito muutettu 20.11.2026 (ks. `IDEAT.md`).

## Versio 1 (lukittu)
Vain tähän mennessä v1:ksi määritellyt ominaisuudet: 6 kanttioskillaattoria + FM-ketju, kaaos-makro, logiikka (portit A/B, 8-bit rekisteri + DAC), Feedback A/B valittavilla skannausjoukoilla, Drift (Sloth), Tuner (SVF), TAP-skannaus, MIDI-gate (GATE/DRONE), turvaketju, CLEAN/RAW-aliasointi, INIT-tila, TUNE-kehitystyökalu. Mahdollisesti Spread + Coupling (stereo) lopussa.

## Versio 2 – soitettavuus (laajuus tarkistettu 21.11.2026, M-36)
- **MOD 1 / MOD 2:** From, To, Amount, Smooth; lähteinä oskillaattorit (LO = valmiit LFO:t), Drift X/Y, portit, DAC, velocity, modulaatiopyörä, aftertouch. Modulaatio näkyy moduloidun nupin ympärillä.
- **Envelopet DECAY ja AHD:** laukaisu laukaisuoktaavin nuoteista; DECAYssa Random.
- **FLEX-paikka** (M-40): yksi, sisältö päätetään myöhemmin. Erillisiä LFO-paikkoja ei v2:ssa (LO-oskillaattorit toimivat LFO:ina MOD-paikoissa).
- **Oskillaattorien reset nuoteista:** toistettavat iskut kaaoksessa.
- **v1:stä siirretyt:** stereo (Spread + Coupling), täysi skooppi, help-tila, Hints, reitityksen korostus, difference rectifier.
- **Oskillaattorien aaltomuodot** (I-075, M-37): SQR / W1 / W2, kaksi muotoiltavaa aaltoa (Shape, Skew).
- **FM-tyyppi** EXP / LIN / TZ (I-079, M-38) ja **rekisterin Clock Div, Data Div, Length** (I-081, I-083, M-39).
- **Difference rectifier** (lähtömiksaus SUM / DIFF) ja **FLEX = AUTOMATA-soluautomaatti** triggereille (M-44).
- **Paneelit lukittu 22.11.2026 (M-45)** – jäljellä viimeistely (skooppi, help-tila, Hints, reitityksen korostus, ryhmitellyt valikot, käyttöohje).
- **Pois v2:sta:** Morph, tahdistettu LFO, Randomize, logiikan morph, FREEZE (→ v3 / harkinta), stereo-panneri (→ myöhemmin, M-44); efekti-ideat eivät kuulu v2:een.
- Käyttöliittymä tiivistetään, ikkunaa ei kasvateta.

## Versio 3 – modulaatio ja morph (päivitetty 23.11.2026, M-49, M-50)
- **4 envelopea** kahdessa paneelissa (2 välilehteä kummassakin, välilehden LED näyttää piilossa olevan aktiivisuuden): DECAY, AHD, LOOP, BOUNCE (+ ehdokkaat ADSR, SPRING, BURST, RANDOM, FOLLOW). Laukaisunuotit esim. C0, D0, F#0, G0 (I-102).
- **2 LFO-paneelia (X/Y):** CLASSIC, BEZIER (ADDAC507-henkinen), SWELL (ADDAC508), **STEPS** 4/8 askelta (I-103, I-105).
- **MOD 1 + 2** yhteen paneeliin; **Feedback A + B** yhteen paneeliin (I-097).
- **TRIGGER-paneeli:** AUTOMATA (FLEXistä) + myöhemmin COMPARE, LIFE, EUCLID, CHANCE (I-104).
- **Morph:** XY + 4 snapshotia (A–D), Morph X/Y mod-kohteina, snapshotit nuoteista F1–B1; **sweet spot -kirjanmerkit** (I-020) (M-49).
- **MIXER-sivu:** oskillaattorikohtaiset tasot 1–6 (ei mod-kohteita), LOGIC/DAC-tasot myös siellä (I-099).
- Moodikohtaiset parametrit, Mode-valitsin ristiinhäivytyksellä, X/Y-sääntö, laukaisuketjujen silmukkasuoja.
- **Lisätty 29.11.2026 (M-56):** I-091 oskillaattorin virityslukko, I-100 FM-tyyppi MOD-kohteeksi (porrastettu), I-108 envelopejen mute-painikkeet, I-117 globaali PW-säädin.
- Kehitys haarassa `v3`; `main` = versio 2 julkaisuun asti.
- **Tila 30.11.2026:** build 1 (M-57) ja build 2 (Morph + sweet spot -kirjanmerkit, M-58) toteutettu haarassa `v3`, odottavat kuuntelutestiä. v3:n sisältö on nyt kokonaan koodissa.
- Paneelien asettelu päätetään toteutuksen yhteydessä.

## Versio 4 – "jos jaksaa"

**Tila 30.11.2026:** kehitys haarassa `v4` (M-59). **Build 1 (logiikka ja rekisteri) toteutettu** (M-60): Div-nupit, rekisterin SETUP-välilehti (kello- ja datalähteet, LOCK/XOR, DIGITAL/ANALOG, bittilähtö), Logic-nupit takaisinkytkennöille. **Build 2 (modulaattorit) toteutettu** (M-61): PENDULUM, LORENZ, S&H, TRIGGER-moodit COMPARE/LIFE/EUCLID/CHANCE kellolähteineen, Drift-tyypit. **Build 3 (mikseri + efektit) toteutettu** (M-62): Pan ja M / S, RX 1 ja RX 2 (EME, WHISTLER, SSB, AGC, LINK, SFERICS, JAMMER, DFS, DEMUX kirjastosta). **Build 4 (PLL Tunerin tilana) toteutettu** (M-63). Jäljellä v4:ssä: kanavakohtainen käsittely ennen miksausta (I-106) sekä PENDULUM- ja Lorenz-visualisoinnit.
- **MIXER-sivun loppuosa:** pan, mute/solo, signaaliketju ja efektit ennen/jälkeen miksauksen (I-099, I-106; vaatii linjauksen I-008 tarkistuksen).
- **Porttien Div-nuppi (Dichotomy Paradox):** ÷1…÷16 toiseen tuloon → aliharmoniset, syvä pulssi.
- **PENDULUM:** kaksoisheiluri LFO-paikkoihin (X/Y); myöhemmin LORENZ/Rössler.
- ~~STEPS envelope-paikkoihin~~ → siirretty v3:een LFO-paikan moodiksi (I-105).
- **S&H:** näytteistää valitun lähteen laukaisusta.
- **TRIGGER-paneelin lisämoodit:** COMPARE (komparaattori), LIFE, EUCLID, CHANCE (AUTOMATA jo v2/v3).
- **Drift-tyypit:** SLOTH, TRIPLE, HYPER, JERK, (DOUBLE WELL) + Character ja Spread.
- ~~WAVE-nuppi~~ – hoidettu v2:ssa (SQR / W1 / W2, I-075).
- **Rekisteri ja logiikka** (`IDEAT.md`, siirretty v4): I-003 analogitila, I-004 Path → logiikka, I-005 rekisterin kello DAW/MIDI, I-021 porttityyppien sekvensointi, I-022 Tap-sekvensointi, I-028 Loopin XOR-tila, I-085 Clock/Data porteista, I-086 bitit laukaisuiksi.
- **Efektit** mikserisivulle: useampi sallittu (linjaus I-008 päivitetty 23.11.2026).
- **PLL-radiovirittin** (Giant B0n0 -henkinen), paikka auki.

## Muut ideat
Kaikki versioihin sijoittamattomat ideat ovat idealistassa **`docs/IDEAT.md`** (20.11.2026 alkaen: uudet ideat kirjataan aina ensin sinne, versioon vasta päätöksen jälkeen).
