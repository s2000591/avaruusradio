# Avaruusradio – versiot ja ideat (lyhyt kirjanpito)

Lyhyet kuvaukset. Tarkemmat tiedot: avaruusradio-suunnitelma.md ja avaruusradio-v4-ideat.md. Päivitetty 19.11.2026.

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
- **Sweet spot -kirjanmerkit (käyttäjän idea 20.11.2026):** yksi klikkaus/pikanäppäin tallentaa koko tilan kevyeen listaan (esim. 8 paikkaa, projektin mukana, ei presettikirjastoon). Käyttö: paluu hyvään tilaan umpikujasta ("kevyt undo"), A/B-vertailu, Morph-kulmiin A–D, Randomize "mutate" omien sweet spottien ympäriltä, ylennys presetiksi. Paluutoimintoa harkittava jo v1:n loppuun.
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
- **STEPS:** 4-askelinen sekvensseri envelope-paikkoihin; kohteena myös porttityypit → wavesequencing-tyyppinen soundi (käyttäjän idea).
- **S&H:** näytteistää valitun lähteen laukaisusta.
- **Triggerigeneraattori FLEXiin:** COMPARE (komparaattori), AUTOMATA (soluautomaatti), LIFE, EUCLID, CHANCE.
- **Drift-tyypit:** SLOTH, TRIPLE, HYPER, JERK, (DOUBLE WELL) + Character ja Spread.
- **WAVE-nuppi:** oskillaattorit kantti → kolmio → sini; logiikka näkee yhä kanttiaallon.
- **PLL-radiovirittin** (Giant B0n0 -henkinen), paikka auki.

## Muut ideat (ei versiota)
- **Gate-nuottien korkeus → kokonaisviritys** (päälle/pois).
- **Rengaslenkki 6→1:** ketjun viimeinen moduloi ensimmäistä.
- **Squid Axon -tyylinen analogitila rekisteriin;** yksittäiset bitit lähdöiksi.
- **Path ohjaamaan myös logiikkaa** (esim. rekisterin kello).
- **Rekisterin kellotus DAW-tempoon tai MIDI-nuoteista.**
- **Filtterin ladder-tila.**
- **Efektit (linjaus 19.11.2026):** ei sisäänrakennettuja yleisefektejä – käytetään ilmaisia ulkoisia (esim. Valhalla Supermassive kaikuun/viiveeseen; granulaarisiin Emergence, Argotlunar, GRN Lite). Sisään korkeintaan joskus yksi teemaan kuuluva erikoisefekti (ionosfäärihäipyminen tai Doppler).
- **IONO-efekti (ionosfäärihäipyminen):** 2–3 lyhyttä vaeltavaa viivettä → liikkuva kampasuodin + hidas voimakkuuden häipyminen + valinnainen napa-alueen värinä; säätimet Depth, Weather, Flutter; liike voisi tulla Driftistä.
- **Satunnaiset "lähetykset":** piippaukset, numeroasema-kuviot; freeze-painike.
- **Snapshotin valinta MIDI-nuotista** (hyppy tai liuku A–D).
- **Presetit ja tumma/vaalea teema;** oma preset-selain myöhemmin.
- **Pluginin oma MIDI learn** ohjaimille.
- **Automaatiojako:** vain soitettavat parametrit automatisoitavia, asetukset tilaan (päätetty).
- **Undo/redo** pluginin sisällä.
- **Leikillisyys:** "signaalin haku" käynnistyksessä, konekilpi, teletype-tilarivi, tähtikenttä joutokäynnillä, avaruusaiheiset presettinimet, kuiva huumori tooltipeissä.
- **Easter egg -ehdokkaat:** salainen taajuus (Sputnik-piippaus), salakoodi laukaisuoktaavissa, skoopin X/Y-kuva, logo 7 klikkausta → About-ruutu.
- **Elävä FLOW-välilehti:** aktiiviset reitit hehkuvat.
- **"Pidä pohjassa = mute"** vapaille laukaisunuoteille.
