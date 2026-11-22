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

## Versio 3 – modulaattorit 2 + 2 + 1
- **2 LFO-paikkaa (X/Y):** CLASSIC, BEZIER (ADDAC507-henkinen), SWELL (ADDAC508-aaltosimulaatio).
- **2 envelope-paikkaa (1D):** DECAY, AHD, LOOP, BOUNCE (+ ehdokkaat ADSR, SPRING, BURST, RANDOM, FOLLOW).
- **FLEX:** kaikki moodit; BOUNCE (Ladik-henkinen, KICK-jongleeraus) myös rytmigeneraattorina.
- **Moodikohtaiset parametrit:** perusmoodit numeroituina (DECAY1…), erikoismoodit uniikkeja.
- **Mode-valitsin ristiinhäivytyksellä, X/Y-sääntö, laukaisuketjujen silmukkasuoja.**

## Versio 4 – "jos jaksaa"
- **Porttien Div-nuppi (Dichotomy Paradox):** ÷1…÷16 toiseen tuloon → aliharmoniset, syvä pulssi.
- **PENDULUM:** kaksoisheiluri LFO-paikkoihin (X/Y); myöhemmin LORENZ/Rössler.
- **STEPS:** 4-askelinen sekvensseri envelope-paikkoihin. (Kohde-ideoita: ks. `IDEAT.md` I-021, I-022.)
- **S&H:** näytteistää valitun lähteen laukaisusta.
- **Triggerigeneraattori FLEXiin:** COMPARE (komparaattori), AUTOMATA (soluautomaatti), LIFE, EUCLID, CHANCE.
- **Drift-tyypit:** SLOTH, TRIPLE, HYPER, JERK, (DOUBLE WELL) + Character ja Spread.
- **WAVE-nuppi:** oskillaattorit kantti → kolmio → sini; logiikka näkee yhä kanttiaallon.
- **PLL-radiovirittin** (Giant B0n0 -henkinen), paikka auki.

## Muut ideat
Kaikki versioihin sijoittamattomat ideat ovat idealistassa **`docs/IDEAT.md`** (20.11.2026 alkaen: uudet ideat kirjataan aina ensin sinne, versioon vasta päätöksen jälkeen).
