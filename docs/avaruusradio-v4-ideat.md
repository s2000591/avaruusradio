# Avaruusradio – versio 4 / "jos jaksaa" -ideat

Lisätään vasta, kun kaikki muu (v1–v3) on valmista. Täydentää pääsuunnitelmaa (avaruusradio-suunnitelma.md). Päivitetty 19.11.2026; siivottu v3-päätösten mukaiseksi 23.11.2026 (M-50, M-51).

**Periaate (päivitetty 23.11.2026, M-50):** modulaattorit ovat v3:sta alkaen 4 envelopea (2 paneelia × 2 välilehteä), 2 LFO-paneelia ja TRIGGER-paneeli; FLEX-paikkaa ei enää ole. Uudet modulaattori-ideat tulevat **uusina moodeina** näihin paneeleihin, eivät uusina moduuleina. Parametrit ovat moodikohtaisia; erikoismoodit ovat uniikkeja (yksi kerrallaan käytössä), perusmoodit (CLASSIC, DECAY, AHD) monistettavissa numeroituina (DECAY1, DECAY2…). v4:ssä lisäksi MIXER-sivun loppuosa ja efektit (I-099, I-106) sekä rekisteri- ja logiikkaideat (`IDEAT.md`, siirretty v4).

## 1. Dichotomy Paradox -inspiraatio (Nonlinear Circuits) → logiikkalohkon laajennus
- Alkuperäinen: ristitulogeneraattori. Kahden VCO:n taajuudet jaetaan /2, /4, /8 ja /16, vastaavat jaetut signaalit AND-/XOR-portitetaan keskenään, ja tulokset miksataan attenuverter-nupeilla (keskellä nolla). Lähes samoille taajuuksille viritetyt signaalit antavat parhaat tulokset.
- **Päätetty (19.11.2026): toteutetaan v4:ssä, vaihtoehto 1 = näkyvä Div-nuppi kumpaankin porttiin** (6. nuppi Gate A:han ja Gate B:hen; asennot ÷1 · ÷2 · ÷4 · ÷8 · ÷16; jakaa portin In 2 -tulon). Automatisoitava ja mod-kohde. Paneelin porttiriviin ahdetaan tilaa (tiivistys).
  - Esimerkki: In 1 = osc 3, In 2 = osc 3, Div ÷4 → osc 3 vs. sen kahden oktaavin alisävel → syvä rytmikäs pulssi.
- Sopii Avaruusradioon erinomaisesti: ydin on jo kanttiaaltoja ja logiikkaa. Ei uusi modulaattori, vaan **logiikkalohkon lisä**:
  - Porttien tuloihin **jakaja** (÷1, ÷2, ÷4, ÷8, ÷16) → portit vertaavat aliharmonisia → syviä, pulssivia aliääniä ja hitaita rytmisiä kuvioita.
  - Mahdollinen "Subharmonic"-miksaus lähtöön: jaetut signaalit + ristitulot, bipolaariset tasonupit.
  - Kevyt toteuttaa (binäärilaskuri per oskillaattori: lasketaan nousevia reunoja).
  - Jakajat voivat toimia myös **rytmilähteenä** laukaisuille (÷16 hitaalla oskillaattorilla = harva, kaoottisesti huojuva pulssi).

## 2. LFO-paikkojen uudet moodit (2D: X- ja Y-lähtö)
- **PENDULUM (kaksoisheiluri):** kaksi toisiinsa kytkettyä heiluria; pienellä energialla säännöllinen keinunta, suurella täysin kaoottinen.
  - Nupit: Energy (säännöllinen ↔ kaaos), Ratio (heilurien pituus-/massasuhde), Damping (vaimennus + pieni käyttövoima, ettei liike sammu eikä karkaa), Speed.
  - Lähdöt: heilurien kulmat = X ja Y → luonteva L/R-pari stereo-pannerille ja upea skoopin X/Y-kuvio.
  - Ero driftiin (Sloth): drift on hidas ja "liukuva", heiluri on rytmisempi ja energialtaan säädettävä.
  - Toteutus: 4 tilamuuttujan differentiaaliyhtälö, RK4-integrointi kontrollinopeudella; NaN-vahti myös tähän.
  - Visualisointi: heiluri piirrettynä vihreään näyttöön.
- **LORENZ / Rössler** (myöhemmin): kaaosattraktori, X/Y-projektio lähtöinä.

## 3. Envelope-paikkojen uudet moodit (1D, laukaistavat)
- ~~**STEPS (4-askelinen sekvensseri)**~~ → **siirretty v3:een LFO-paikan moodiksi (I-105, 23.11.2026).** Alla oleva kuvaus jää viitteeksi: jokainen laukaisu siirtää seuraavaan askeleeseen.
  - Kohde-ideoita (porttityypit, Tap): ks. `IDEAT.md` I-021, I-022.
  - **Neljä nuppia = neljä askelarvoa** → sopii suoraan 4 nupin asetteluun.
  - Laukaisu: laukaisuoktaavin nuotti, DAW-tahti, portti, Bézier-piste, FLEXin triggerimoodit…; mahdollinen reset-nuotti alkuun.
  - SETUP: Glide, suunta (eteen/taakse/heiluri/satunnainen), pituus 1–4.
  - Visualisointi: 4 LEDiä, aktiivinen askel palaa.
- **S&H (sample & hold):** laukaisu näytteistää valitun lähteen (osc 1–6, DAC, drift, kohina).
  - Nupit: Source, Slew (porras ↔ liukuva), Prob (todennäköisyys, että uusi arvo otetaan = "hidas mutaatio"), (Clock, jos ei ulkoista laukaisua).
  - Kaaoksen näytteistys → kaoottinen mutta portaittainen "melodia" ohjausjännitteeksi.
- Muut ehdokkaat (pääsuunnitelmassa): ADSR, SPRING, BURST, RANDOM, FOLLOW.

## 4. Triggerigeneraattori → TRIGGER-paneelin moodit (päivitetty 23.11.2026: oma paneeli v3:sta alkaen, I-104)
Laukaisulähde, joka tuottaa rytmejä envelopeille, oskillaattorien resetille, S&H:lle ja STEPSille. Elää **TRIGGER-paneelissa** (v3: AUTOMATA; v4: muut moodit). Näkyy kaikissa laukaisulähteen valitsimissa ja reitityksen korostuksessa. *(Vanha linjaus "vain FLEX-paikassa, ei omaa paneelia" kumottu 23.11.2026.)*

**Rakenne:** kello/tulo → algoritmi → 2 triggerilähtöä (TRIG A, TRIG B) + arvo (esim. elävien solujen määrä) + LEDit, jotka näyttävät tilan.

**Kello:** DAW-tahti (1/16 … 4 tahtia), oskillaattori (hidas osc → kaoottisesti huojuva kello), rekisterin bitti, laukaisuoktaavin nuotti. (COMPARE ei tarvitse kelloa.)

**Moodit:**
- **COMPARE (komparaattori, käyttäjän idea) – tekee kaaoksesta rytmiä.**
  - Lähde: mikä tahansa jatkuva signaali (osc, DAC, drift, LFO, envelope, heiluri).
  - Nupit: Source, Threshold (kynnys), Hysteresis (estää rätinän, kun signaali värisee kynnyksen kohdalla), Mode (SINGLE / WINDOW).
  - SINGLE: TRIG A kun signaali ylittää kynnyksen, TRIG B kun alittaa.
  - WINDOW: kaksi kynnystä (keskikohta + leveys); TRIG A kun signaali tulee ikkunaan, TRIG B kun lähtee.
  - Esimerkki: drift sisään + sopiva kynnys → harvoja, orgaanisesti epäsäännöllisiä iskuja → oskillaattorien reset.
  - Visualisointi: signaali + kynnysviiva(t) vihreässä näytössä, LED välähtää ylityksessä.
- **AUTOMATA (1D-soluautomaatti)** *(siirretty v2:n FLEX-paikkaan 22.11.2026, M-44)*: 8–16 solun rivi; jokaisella kellolla uusi sukupolvi säännön mukaan (Wolframin säännöt 0–255; esim. 30 = kaoottinen, 90 = Sierpinski-fraktaali, 110 = monimutkainen rajalla, 184 = "liikennevirta").
  - Nupit: Rule (0–255, suosikit merkitty), Length (8/12/16), Seed/Reset (alkurivi: yksi solu keskellä / satunnainen / rekisterin tila), Tap (mistä solusta TRIG A otetaan; TRIG B = esim. elävien solujen määrä yli kynnyksen tai toinen tap).
  - Visualisointi: LED-rivi näyttää nykyisen sukupolven; vierivä historia vihreässä näytössä → fraktaalikuviot näkyviin.
- **LIFE (Game of Life, pieni ruudukko):** esim. 8×8; triggeri kun tietty solu syntyy, tai kun populaatio ylittää kynnyksen. Kuolleen ruudukon automaattinen uudelleensiemennys.
- **EUCLID:** Steps, Hits, Rotate → tasaisesti jaetut iskut (varma rytmi kaaoksen vastapainoksi). TRIG B = komplementti.
- **CHANCE (Bernoulli):** jokainen kellopulssi menee todennäköisyydellä A:lle tai B:lle (Branches-henkinen).
- Mahdollisesti myöhemmin: MARKOV, CHAOS CLOCK (logistinen kuvaus / heilurin nollakohdat triggereiksi).

**Huomioita:**
- Toistettavuus: siemen (seed) + reset laukaisuoktaavin nuotista → sama kuvio joka kerta.
- Silmukkasuoja: FLEXiä ei voi kellottaa omasta lähdöstään, eikä COMPARE voi kuunnella signaalia, jonka se itse laukaisee (suora kehä).
- Triggerimoodit ovat uniikkeja kuten muutkin erikoismoodit.

## 5. Drift: lisäkontrollit ja valittava kaaostyyppi (käyttäjän idea)
- Drift-paneeliin Mode-näyttö kuten muissa vaihdettavissa moduuleissa (ei uutta paneelia). Drift on edelleen hyvin hidas taustakaaos kiinteillä kohteilla (viritys, Trace/Path, Tuner) – ero LFO-paikkojen kaaosmoodeihin.
- Nonlinear Circuits -inspiraatio (omat toteutukset, ei nimiä tarroissa):
  - **SLOTH** (nykyinen): hidas, ei koskaan toistuva; alkuperäisessä kierron pituus noin 12–16 s (regular) tai 12–16 min ("super").
  - **TRIPLE:** kolme eri nopeudella kulkevaa kaaospiiriä (vrt. Triple Sloth: ~15–30 s, ~60–90 s ja ~30–40 min) → nopea, keskinopea ja jäätikön hidas kerros yhtä aikaa; X/Y valitaan niistä, kolmas viritykselle.
  - **HYPER:** 4. kertaluvun hyperkaos (vrt. Hypster) – levottomampi, vähemmän ennustettava.
  - **JERK:** ns. "jerk"-kaosyhtälö (vrt. NLC Jerk-moduulit) – yksinkertainen, terävämpiä käänteitä.
  - (**DOUBLE WELL:** kaksi "kuoppaa", joiden välillä tila hyppii satunnaisesti → pitkiä vakaita jaksoja ja äkillisiä siirtymiä – sopii radion "aseman vaihtumiseen".)
- **Lisänupit (ehdotus):** Amount · Rate · **Character** (järjestelmän epälineaarisuus/kerroin: säännöllisempi ↔ villimpi) · **Spread** (X ja Y lähes samaa reittiä ↔ täysin eri suuntiin). SETUP: Bias/offset.
- Visualisointi: drift-LEDien lisäksi attraktorin muoto skoopin X/Y-tilassa (Drift X vs. Drift Y).

## 6. ~~Oskillaattorien aaltomuoto: kantti → sini~~ – **hoidettu v2:ssa** (SQR / W1 / W2 -aaltomuodot, I-075, M-37; merkitty hoidetuksi 23.11.2026). Alla oleva teksti jää viitteeksi.
- Riski: laite on kanttiaaltojen, logiikan ja aliasoinnin varaan rakennettu – pelkkä sinikytkin voisi muuttaa sen tavalliseksi FM-syntikaksi.
- **Ehdotus: globaali jatkuva WAVE-nuppi** (kantti → kolmio → sini), oletus kantti. Control-osioon tai SETUPiin.
  - **Logiikka käyttää aina oskillaattorin merkkiä** (komparaattori: > 0 = 1) → portit ja rekisteri saavat edelleen kanttiaallon, joten logiikan henki säilyy.
  - Vaikuttaa vain siihen, mitä kuullaan ja mikä menee FM-tuloihin → pehmeämpi, "laulavampi" kaaos sini-asennossa, raaka ja säröinen kantti-asennossa.
  - Sinillä vähemmän aliasointia → CLEAN/RAW-kytkimen kanssa uusi ulottuvuus.
  - Automatisoitava → kappaleen aikana voi liukua sileästä raakaan.
- Kokeillaan; jos rikkoo luonteen, rajataan alue (esim. vain kantti ↔ kolmio).

## 7. PLL-pohjainen "radiovirittin" (Giant B0n0 -inspiraatio)
- Lukittuu kaaokseen, ulisee ja liukuu. Ei vielä sijoitettu; mahdollisesti filtterin (Tuner) vaihtoehtoinen tila tai oma ääniosio.

## Moodilistat tämän jälkeen
- LFO-paneelit (2D): CLASSIC · BEZIER · SWELL · STEPS (v3) · PENDULUM (· LORENZ)
- Envelope-paneelit (1D): DECAY · AHD · LOOP · BOUNCE · (ADSR · SPRING · BURST · RANDOM · FOLLOW) · S&H
- TRIGGER-paneeli: AUTOMATA (v2/v3) · COMPARE · LIFE · EUCLID · CHANCE
