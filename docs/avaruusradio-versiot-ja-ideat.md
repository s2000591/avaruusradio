# Avaruusradio – versiot ja ideat (lyhyt kirjanpito)

Lyhyet kuvaukset. Tarkemmat tiedot: avaruusradio-suunnitelma.md ja avaruusradio-v4-ideat.md. Päivitetty 19.11.2026; ideakirjanpito muutettu 20.11.2026 (ks. `IDEAT.md`).

## Versio 1 (lukittu)
Vain tähän mennessä v1:ksi määritellyt ominaisuudet: 6 kanttioskillaattoria + FM-ketju, kaaos-makro, logiikka (portit A/B, 8-bit rekisteri + DAC), Feedback A/B valittavilla skannausjoukoilla, Drift (Sloth), Tuner (SVF), TAP-skannaus, MIDI-gate (GATE/DRONE), turvaketju, CLEAN/RAW-aliasointi, INIT-tila, TUNE-kehitystyökalu. Mahdollisesti Spread + Coupling (stereo) lopussa.

## Versio 2 – modulaatio ja MIDI-ohjaus
- **LFO 1 (CLASSIC):** Rate + Sync, Shape, Delay, Reset, Y-lähtö 90°.
- **Envelopet DECAY ja AHD:** kummassakin Shape; DECAYssa lisäksi Random (decay-ajan vaihtelu per laukaisu).
- **MOD 1 / MOD 2:** From, To, Amount, Smooth; lähteinä myös velocity, modulaatiopyörä, aftertouch; useampi lähde samaan kohteeseen.
- **Laukaisuoktaavit (2 kpl):** envelopet, osc-resetit, täysi reset, modulaattorien resetit; alueen paikka valittavissa.
- **Oskillaattorien reset nuoteista:** toistettavat iskut kaaoksessa.
- **MUTE / FREEZE oskillaattoreille** (ehdotus).
- **Morph:** XY-alusta, snapshotit A–D, osiolukitus.
- **Logiikan morph:** Type 2 + Morph, PROB / FUZZY; rekisterin Mutate.
- **Stereo-panneri modulaatiolle** (Width).
- **Randomize** TUNE-työkalun hyvillä alueilla.
- **Oskillaattori Morph X/Y:n lähteenä.**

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
