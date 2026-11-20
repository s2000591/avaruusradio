# Avaruusradio – idealista

**Kaikki uudet ideat kirjataan ensin tänne** – ei suoraan mihinkään versioon (v1–v4). Idea siirretään versioon vasta, kun siitä päätetään; silloin merkitään tähän tila *siirretty* (päivämäärä, versio, perustelu) ja kirjataan päätös myös suunnitelmaan (`avaruusradio-suunnitelma.md`, Päätökset / Muutosloki).

**Tilat:** *uusi* (kirjattu, ei käsitelty) · *harkinnassa* (keskusteltu, päätös auki) · *siirretty vX* (päätetty versioon) · *toteutettu* · *hylätty* (perustelu aina mukaan) · *linjaus* (voimassa oleva periaatepäätös, joka ohjaa muita ideoita).

**Järjestys:** osiot ovat tiloja; kun tila muuttuu, merkintä siirretään oikeaan osioon. Osion sisällä tunnisteen mukaan. Seuraava vapaa tunniste: **I-031**.

**Merkintä:** tunniste (I-nnn), nimi, päivämäärä ja lähde (kehittäjä / selain-Claude / Claude Code / alkuperäinen suunnitelma), kuvaus, liittyy-viittaus, tila.

Versioihin jo aiemmin hyväksytyt kokonaisuudet (v1 lukittu 19.11.2026; v2–v4 kuvaukset) ovat edelleen tiedostoissa `avaruusradio-versiot-ja-ideat.md`, `avaruusradio-suunnitelma.md` ja `avaruusradio-v4-ideat.md`.

---

## Uudet

- **I-001 Gate-nuottien korkeus → kokonaisviritys** (19.11.2026, alkuperäinen suunnitelma) (päälle/pois; perusnuotti, puolisävelaskeleet vai vapaampi skaala, glide?). **Tila: uusi.**
- **I-003 Squid Axon -tyylinen analogitila rekisteriin;** (19.11.2026, alkuperäinen suunnitelma) rekisterin yksittäiset bitit lähdöiksi. **Tila: uusi.**
- **I-004 Path ohjaamaan myös logiikkaa** (19.11.2026, alkuperäinen suunnitelma) (esim. rekisterin kello). **Tila: uusi.**
- **I-005 Rekisterin kellotus DAW-tempoon tai MIDI-nuoteista** (19.11.2026, alkuperäinen suunnitelma) (vaihtoehtona oskillaattorikellolle). **Tila: uusi.**
- **I-006 Hypster-tyyppinen hyperkaos** (19.11.2026, alkuperäinen suunnitelma) vaihtoehtoiseksi drift-moottoriksi (ks. myös v4 Drift-tyypit). **Tila: uusi.**
- **I-007 Filtterin ladder-tila.** (19.11.2026, alkuperäinen suunnitelma) **Tila: uusi.**
- **I-009 IONO-efekti (ionosfäärihäipyminen)** (19.11.2026, alkuperäinen suunnitelma): 2–3 lyhyttä vaeltavaa viivettä → liikkuva kampasuodin + hidas häipyminen + valinnainen värinä; säätimet Depth, Weather, Flutter; liike Driftistä. **Tila: uusi.**
- **I-010 Satunnaiset "lähetykset"** (19.11.2026, alkuperäinen suunnitelma): piippaukset, numeroasema-kuviot; freeze-painike. **Tila: uusi.**
- **I-011 Snapshotin valinta MIDI-nuotista** (19.11.2026, alkuperäinen suunnitelma) (hyppy tai liuku A–D). **Tila: uusi.**
- **I-012 Tumma/vaalea teema;** (19.11.2026, alkuperäinen suunnitelma) oma preset-selain myöhemmin. **Tila: uusi** (perus-UI käyttää v3:n vaaleaa teemaa; värit yhdessä paikassa `UiTheme.h`).
- **I-013 Pluginin oma MIDI learn** (19.11.2026, alkuperäinen suunnitelma) ohjaimille. **Tila: uusi.**
- **I-014 Undo/redo** (19.11.2026, alkuperäinen suunnitelma) pluginin sisällä (ks. myös I-020 kevyt paluu). **Tila: uusi.**
- **I-015 Leikillisyys** (19.11.2026, alkuperäinen suunnitelma): "signaalin haku" käynnistyksessä, konekilpi, teletype-tilarivi, tähtikenttä joutokäynnillä, avaruusaiheiset presettinimet, kuiva huumori tooltipeissä. **Tila: uusi.**
- **I-016 Easter egg -ehdokkaat** (19.11.2026, alkuperäinen suunnitelma): salainen taajuus (Sputnik-piippaus), salakoodi laukaisuoktaavissa, skoopin X/Y-kuva, logo 7 klikkausta → About-ruutu. **Tila: uusi.**
- **I-017 Elävä FLOW-välilehti** (19.11.2026, alkuperäinen suunnitelma): aktiiviset reitit hehkuvat. **Tila: uusi.**
- **I-018 "Pidä pohjassa = mute"** (19.11.2026, alkuperäinen suunnitelma) vapaille laukaisunuoteille. **Tila: uusi.**
- **I-019 Avaruusefektit** (19.11.2026, alkuperäinen suunnitelma): pitkä kaiku/reverb, Doppler (ks. I-008, I-009). **Tila: uusi.**
- **I-025 Visualisoinnit käyttöohjeeseen** (20.11.2026, kehittäjä; ei top priority) – ymmärrettävät kuvat/kaaviot: signaalivirta, FM-ketju, skannaus ja ristihäivytys, rekisterin bittien kulku, **kaaoksen synty** (HOW-IT-WORKS.md:n Chaos-osio tarvitsee kuvan). Voi hyödyntää FLOW-välilehden vuokaaviota ja Design-kankaan mockupeja. *Liittyy:* `docs/HOW-IT-WORKS.md`, GUIDE-välilehti, I-024. **Tila: uusi.**
- **I-028 Rekisterin Loopin XOR-tila** (20.11.2026, Claude Code) – alkuperäinen XOR-kierrätys korvattiin Turing Machine -tyylisellä Loopilla; XOR voisi palata SETUP-valintana (LOCK / XOR). **Tila: uusi.**

## Harkinnassa

- **I-020 Sweet spot -kirjanmerkit** (20.11.2026, kehittäjä) – yksi klikkaus/pikanäppäin (esim. S) tallentaa koko tilan kevyeen listaan (esim. 8 paikkaa, numero + kellonaika, nimi valinnainen), projektin mukana, ei presettikirjastoon ("työmuistiinpanot"). Käyttö: (1) paluu hyvään tilaan umpikujasta (kevyt undo), (2) A/B-vertailu, (3) kirjanmerkki Morph-kulmaan A–D, (4) Randomize "mutate" omien sweet spottien ympäriltä, (5) ylennys presetiksi DAW:n kautta, (6) käyttäjän merkinnöistä opitaan Randomizen järkevät alueet (vrt. TUNE-analyysi). Sama mekanismi kuin TUNE-työkalun globaalit merkinnät ja Morph-snapshotit. *Liittyy:* Morph, Randomize, TUNE, I-023. **Tila: harkinnassa** – kehittäjä päättää myöhemmin, kun käyttökokemusta on enemmän (myös paluutoiminnon mahdollinen siirto v1:een).
- **I-021 Porttityyppien sekvensointi = wavesequencing** (20.11.2026, kehittäjä) – porttityypin vaihto lennosta toimii hyvin (testattu vaiheessa 5a) → sekvensseri (esim. STEPS) vaihtaa Gate A/B Typeä iskuittain (XOR → AND → NOR → XNOR). Laukaisu laukaisuoktaavista, DAW-tahdista tai rekisterin bitistä ("kaaos sekvensoi itseään"). Vaatii porrastettujen valintojen hyväksymisen mod-kohteiksi (kvantisoituna). Kokeiltavissa jo nyt FL:n automaatiolla. *Liittyy:* v2 mod-paikat, v4 STEPS. **Tila: harkinnassa.**
- **I-022 Tap-sekvensointi** (20.11.2026, kehittäjä) – Tapilla on iso vaikutus ääneen → rytminen sekvensointi = "kuuntelukohta hyppii ketjussa". Tap on jatkuva → käy suoraan mod-kohteeksi. Kokeiltavissa jo nyt FL:n automaatiolla. *Liittyy:* v2 mod-paikat, v4 STEPS, I-021. **Tila: harkinnassa.**
- **I-024 Elävä taajuuskaista oskillaattorinupeissa** (20.11.2026, kehittäjä + Claude Code) – kehittäjän toive: käyttäjän pitäisi *nähdä*, miksi esim. Chaosin nosto Dead Air -presetissä muuttaa soundin kuolleesta eläväksi. Ehdotus: jokaisen oskillaattorinupin ympärillä kaista, joka näyttää, kuinka laajalla alueella FM + takaisinkytkentä + Drift oskillaattorin taajuutta parhaillaan heittelee; Chaosin noustessa kaistat leviävät ketjua pitkin 1 → 6. Sama periaate muille parametreille. *Liittyy:* I-023, skooppi, vaihe 11. **Tila: harkinnassa – v1-ehdokas** (20.11.2026): kuuluu käyttöliittymän informatiivisuuteen, jonka kehittäjä siirsi v1:een; päätetään vaiheen 9 aikana, toteutetaanko jo v1:ssä.
- **I-026 Aliasoinnin kolmas asento CLASSIC** (20.11.2026, Claude Code) – CLEAN ja RAW muuttavat soundia yllättävän paljon; aiemmat presetit tehtiin välimuodossa (PolyBLEP, ei FM-pehmennystä). Vaihtoehdot: kolmas asento CLEAN / CLASSIC / RAW tai kevyempi CLEAN-pehmennys. *Liittyy:* CLEAN/RAW, rätinäpäätös. **Tila: harkinnassa** (TUNE-vaiheessa).
- **I-027 "Pelkkää naksuntaa" -tilojen välttäminen** (20.11.2026, kehittäjä) – keinoja: (1) taajuuden alaraja – *toteutettu osittain 20.11.2026* (HI ≥ 20 Hz, LO ≥ 0,05 Hz); (2) DAC:lle pieni minimislew tai kellon nopeuteen sidottu pehmennys; (3) TUNE bad-merkinnät → alueet/turvarajat; (4) presetit ja Randomize eivät ohjaa tällaisiin tiloihin; (5) tooltip: hidas DAC on ohjaussignaali. *Liittyy:* julkaisumuistutus suunnitelmassa, I-023. **Tila: harkinnassa.**

## Siirretty versioon
- **I-023 "Miksi tämä nuppi ei tee mitään?" – vaikutusten näkyväksi tekeminen** (20.11.2026, kehittäjän havainto + Claude Coden ehdotus) – havainto: syntikka joutuu helposti tilaan, jossa iso osa nupeista ei kuulu (katkenneet reitit, kyllästyminen, peittoefekti; esimerkki `graphs/fb_test`). Periaate-ehdotus: ei rajoiteta tutkimista, vaan tehdään syy näkyväksi. Keinot: (1) vaikutuksettomat nupit himmenevät, tooltip kertoo syyn ("Osc 2 not heard: Depth 2>3 = 0"); (2) aktiivisuus-LEDit oskillaattoreille ja lähteille; (3) TUNE: kyllästyneet alueet bad-merkinnöiksi; (4) INIT, jossa kaikki on kytketty (pienet oletussyvyydet); (5) help-tila. Kehittäjän näkemys: tutkittavuus kuuluu luonteeseen, mutta käyttöliittymän pitää kertoa selkeästi, mitä tapahtuu → keskitie **"tieto aina näkyvissä, opastus valinnaista"**: SETUP-asetus *Hints: OFF / SUBTLE / FULL*. **Konkreettinen esimerkki (kehittäjä 20.11.2026):** kun Output-osion Logic- tai DAC-taso on 0, vastaavat paneelit (Gate A/B, Register) tummuvat hieman pääsivulla → käyttäjä näkee, ettei niiden nuppeja kannata nyt säätää. Tarkennus (Claude Code): himmennys vain, jos lähteellä ei ole *mitään* reittiä kuuluvaan ääneen – portit ja DAC voivat vaikuttaa myös Feedback A/B:n lähteinä (Amount > 0 ja lähde valittuna/skannauksen kohdalla), ja oskillaattorit portti- ja rekisteritulojen kautta. Laskenta UI-säikeessä parametreista (ei äänidataa) → kevyt, toteutettavissa perus-UI:n päälle. *Liittyy:* vaihe 11 (viimeistelty UI), I-024, I-025. **Tila: siirretty v1** (20.11.2026, kehittäjän päätös) – käyttöliittymän informatiivisuuden hienosäätö on v1-tehtävä, koska käyttäjäkokemus halutaan mahdollisimman hyväksi jo v1:ssä (uusia moduuleja ei lisätä). Toteutetaan vaiheessa 9 (suunnitelman Muutosloki M-16). Hints-asetuksen laajuus ja oletus päätetään toteutuksen yhteydessä.


## Linjaukset

- **I-008 Efektit** (19.11.2026, alkuperäinen suunnitelma): ei sisäänrakennettuja yleisefektejä – käytetään ilmaisia ulkoisia (esim. Valhalla Supermassive; granulaarisiin Emergence, Argotlunar, GRN Lite). Sisään korkeintaan yksi teemaan kuuluva erikoisefekti (ionosfäärihäipyminen tai Doppler). **Tila: linjaus** (voimassa 19.11.2026 alkaen).

## Toteutettu

- **I-029 FM-hyppyjen pehmennys CLEAN-tilassa** (20.11.2026, Claude Code) – tehty osana CLEAN/RAW-kytkintä (n. 0,2 ms). Ks. suunnitelman Muutosloki M-07. **Tila: toteutettu** (20.11.2026).
- **I-030 Infraääni-oskillaattorit pois Tapista automaattisesti** (20.11.2026, kehittäjä) – ehdotus: LO-tilassa oleva oskillaattori jätetään automaattisesti pois Tap-skannauksesta (ja ALL-summasta), koska hitaana se kuuluu vain naksuina. Huomio (Claude Code): LO-alue ulottuu 50 Hz:iin asti → yläpää on kuultavaa bassoa. Vaihtoehdot: (1) **taajuuden mukaan** – ohitetaan oskillaattori, jonka taajuus < n. 20 Hz (suositus); (2) alueen mukaan (LO aina pois). Kummassakin moottori ohittaa kohdan, mutta käyttäjän Tap-kytkimiä ei muuteta (tallennetut asetukset ja automaatio säilyvät); LED näytetään himmeänä/katkoviivaisena. *Liittyy:* TAP, I-023, I-027. **Tila: toteutettu** (20.11.2026) – siirretty v1:een kehittäjän päätöksellä ("hyvin tärkeä"); toteutettu vaihtoehdolla (1) taajuuden mukaan (< 20 Hz), jotta LO-alueen kuultava basso (20–50 Hz) säilyy. Suunnitelman Muutosloki M-17.

## Hylätty

- **I-002 Rengaslenkki 6 → 1** (19.11.2026, alkuperäinen suunnitelma): ketjun viimeinen moduloi ensimmäistä (huom. Feedback A/B tekee jo tämän valittaessa). **Tila: hylätty** (20.11.2026, kehittäjä): katettu jo Feedback A/B:llä – lähteeksi Osc 6 ja kohteeksi Osc 1 tekee saman rengaslenkin, eikä erillistä toimintoa tarvita.
