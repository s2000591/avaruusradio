# Avaruusradio VSTi – suunnitelma

Tila: suunnitteluvaihe (päivitetty 19.11.2026: versio 3, MIDI-gate, laukaisuoktaavi, TUNE-työkalu ja merkintöjen analyysi, reitityksen korostus-UI, valittavat feedback-skannausjoukot, oskilloskooppi (leijuva, monikanavainen, X/Y), X/Y-lähtöjen sääntö, vuokaavio, jakelu ja lisenssit). Toteutus aloitettu 20.11.2026: vaiheet 1–7 tehty (Drift mukaan lukien; työkaluketju, turvaketju, parametritaulukko, MIDI-gate, 6 oskillaattoria + FM-ketju + kaaos-makro + yleisviritys, logiikkalohko: portit A/B + rekisteri + DAC, Trace/Path-takaisinkytkennät A/B valittavine skannausjoukkoineen) sekä kehitysvaiheen testipresetit (`Source/Presets.h`) ja parametriryhmät geneeriseen editoriin, perus-käyttöliittymä (vaihe 8); seuraavana vaihe 9 (käyttöliittymän informatiivisuus), sitten 10 (Tuner-filtteri) ja 11 (TUNE-työkalu + soundin hionta). Edistyminen: `docs/devlog/DEVLOG.md`.

**Tavoite: ilmainen plugin, joka jaetaan muille** itch.io:ssa hintaan 0 € (vapaaehtoinen tuki mahdollinen, ks. Jakelu; päätetty 21.11.2026, M-27).

**Käyttöliittymästä on jo alustavat suunnitelmat ja mockupit** (alla). Kehittäjä pyytää selaimen Claudea viemään mockupit Git-repoon – **tehty 20.11.2026: `docs/ui-mockups/`** (Main v1, V2, V3, Flow; Design-kankaan lähdemuoto, ks. kansion README).

UI-mockupit ja vuokaavio (Design-kangas): https://claude.ai/artifact/Mq1DNfkWQGCeTSd6D9tYCA – v1 tumma, v2 vaalea, **v3 tiivis 1280×820** (viisi modulaattoria, MIDI-osio, reitityksen korostus, feedbackin valittavat skannausjoukot; kaikki kokeiltavissa Play-tilassa) ja **signaalivirran vuokaavio** (modulaatio → parametrikerros → äänipolku → feedback/laukaisut/MIDI/skooppi).

Versio 4 / "jos jaksaa" -ideat (Dichotomy Paradox -jakajat, kaksoisheiluri, S&H, 4-askelinen sekvensseri, triggerigeneraattori: komparaattori/soluautomaatti ym., PLL): ks. avaruusradio-v4-ideat.md.

**Paneeleja ei lisätä enempää** (v3 on jo täynnä; tiivistys todennäköisesti tarpeen).

## Idea
Kokeellinen avaruusambient-drone/kohinainstrumentti. Esikuvat: Hexinverter Jupiter Storm / Paratek Космический шум (kanttiaaltoydin, XOR/rengasmodulaatio, "singularity"-ristimodulaatio), Paratek Шумы Сатурна (OR-logiikka, pitkät epälineaariset sekvenssit), Sovage Oxymoron (6 kaskadimodulaattoria). Inspiraatiota myös Nonlinear Circuits -moduuleista, DivKid Trace/Path -skannereista ja Mutable Instruments Branchesista. v3:ssa lisäksi ADDAC507 Random Bézier Waves, ADDAC508 Swell Physics ja Ladik B-160 Bouncer.

**Suunnitteluperiaate:** kiinteät moduulit, joista osan sisältöä voi vaihtaa (Mode-valitsin) – kompromissi, jolla ei rakenneta modulaarisyntikkaa uudelleen eikä käytetä mod-matriisia. Reititys tehdään "osoita ja klikkaa" -tavalla (ks. Käyttöliittymä → Reititys).

Ei MIDI-viritystä aluksi (sävelkorkeus ei viritä oskillaattoreita; kokonaisviritys gate-nuoteista myöhempi idea). **v1:ssä MIDI-gate:** instrumentti soi vain kun nuotti on pohjassa (GATE-tila), valinnaisesti jatkuvasti (DRONE-tila). **Alin oktaavi on varattu laukaisunuoteille**, jotka eivät avaa gatea (v2: envelopet, oskillaattorien reset) → rytmiä kaaokseen. **DAW-automaatio on erittäin tärkeä** → kaikki soitettavat parametrit automatisoitavia (asetukset eivät, ks. Automaatiojako), nupit kytkimien sijaan kun mahdollista, parametrien pehmennys (smoothing), pysyvät parametri-ID:t lukitaan aikaisin.

## Turvallisuus (kuulon suojaus) – mukana ensimmäisestä äänestä lähtien
Takaisinkytkennät ja kaaos voivat räjähtää hetkessä täysille, joten lähtöketjun viimeiset vaiheet ovat pakollisia alusta asti:
1. **NaN/inf-vahti:** jos laskenta tuottaa virheellisen luvun, tila nollataan ja lähtö vaimennetaan (muuten kaikki hajoaa kerralla).
2. **DC-esto:** loiva ylipäästö (~5–10 Hz) poistaa takaisinkytkennän synnyttämän tasajännitteen, joka syö headroomia ja voi rasittaa kaiuttimia.
3. **Limitteri:** nopea brickwall-limitteri n. −1 dBFS:ään + sen perään kova leikkuri ±1.0 viimeisenä varmistuksena. Limitteri aina päällä eikä sitä voi ohittaa (vähintään kehitysvaiheessa). **Toteutettu omana limitterinä (20.11.2026), ei juce::dsp::Limiterilla:** JUCEn limitteri lisää automaattisesti n. +8,5 dB make-up-vahvistusta ja sen katto on n. 0 dBFS. Oma limitteri: välitön attack (katto −1 dBFS ei ylity), 100 ms release, yhteinen vahvistus molemmille kanaville.
4. **Turvalliset oletukset:** äänenvoimakkuuden oletusarvo matala, lyhyt fade-in pluginin käynnistyessä ja presettiä vaihdettaessa, kaaos-makron oletus maltillinen, filtterin resonanssin oletus maltillinen. Oletustila GATE → plugin on hiljaa, kunnes nuotti soitetaan.
5. **Kehityskäytännöt:** FL:n masteriin oma limitteri varmuuden vuoksi, kuuntelu kaiuttimilla matalalla tasolla, kuulokkeita vasta kun soundi on todettu vakaaksi.

## Teknologia ja työnjako
- **C++ + JUCE** (päätetty). Ei Python-prototyyppiä. Rust/nih-plug ehkä joskus myöhemmin kokeiluna.
- **Käyttöjärjestelmä: Windows**, DAW: Cubase Elements ja Renoise (25.11.2026, M-55; alun perin FL Studio).
- **Työnjako: AI kirjoittaa koodin.** Oppiminen ei ole enää päätavoite (21.11.2026, M-28): C++/JUCE-selitykset vain pyydettäessä. Koodiin selittävät kommentit, pienet askeleet, jokainen askel käännetään ja kuunnellaan. Koodaus mieluiten Claude Codella omalla koneella.
- JUCE Starter -lisenssi (ilmainen; ks. Jakelu ja lisenssit). Vaihtoehto: avoin lähdekoodi AGPLv3-lisenssillä.
- VST3 SDK on MIT-lisenssillä (versiosta 3.8 alkaen) → ei erillistä sopimusta Steinbergin kanssa.
- Parametrit: AudioProcessorValueTreeState (pysyvät ID:t, DAW-automaatio, tilan tallennus); pehmennys: SmoothedValue.
- **Parametrialueet omassa taulukossa:** DAW näkee parametrit kiinteinä 0–1-arvoina; muunnos todellisiksi arvoiksi (Hz, s, %) tehdään omassa koodissa yhden parametritaulukon perusteella (nimi, min, max, keskiarvo/käyrä, askel, oletus, yksikkö, pehmennysaika). Taulukkoa voi muuttaa lennossa TUNE-välilehdeltä (ks. Kehitystyökalu) **ilman uudelleenkääntämistä** ja ilman että DAW sekoaa. Alueet lukitaan ennen julkaisua, koska automaatio ja presetit tallentuvat 0–1-asentoina.
- **Parametriketju suunnitellaan alusta asti kerroksiksi:** nupin perusarvo → (morph, myöhemmin) → (mod-paikat + envelopet, myöhemmin) → drift → kaaos-makro → (stereo-offset L/R) → äänimoottori. Silloin morph-, mod- ja stereo-ominaisuudet voi lisätä myöhemmin rikkomatta mitään.
- **Lähtöketju:** äänimoottori → miksaus → filtteri → voimakkuus → **MIDI-gate (VCA)** → NaN-vahti → DC-esto → limitteri → leikkuri → ulos.
- **Filtterin toteutus:** JUCEn valmis juce::dsp::StateVariableTPTFilter (LP/BP/HP). Filtterin ei tarvitse olla erityisen sävykäs – perus-SVF riittää. (juce::dsp::LadderFilter mahdollinen myöhemmin.)
- **DAW-tahdistus (v2):** JUCEn AudioPlayHead antaa tempon (BPM), soittopaikan (PPQ) ja transportin tilan → LFO:n tahdistus ja envelopejen laukaisu iskuista.
- **MIDI-tulo (v1 alkaen):** plugin on instrumentti, joten MIDI-tulo on käytössä joka tapauksessa (JUCE: NEEDS_MIDI_INPUT); nuotit luetaan processBlockin MidiBufferista näytetarkasti (gate ja laukaisut osuvat tarkalleen oikeaan näytteeseen, ei vain puskurin alkuun). Nuotit käsitellään MIDI-numeroina (0–127), koska DAWit nimeävät oktaavit eri tavoin.
- **Skoopin data:** äänisäikeestä käyttöliittymään lukituksettomalla jonolla (lock-free FIFO), yksi jono per käyrä (enintään 4), piirto n. 30–60 fps → ei häiritse äänenkäsittelyä.
- Build: CMake + Visual Studio Community. Kohteet: VST3 + Standalone.
- Aluksi geneerinen editori (GenericAudioProcessorEditor), oma GUI myöhemmin (JUCE LookAndFeel tai WebView/HTML-käyttöliittymä).
- Versionhallinta: Git (+ GitHub, jos julkaistaan avoimena).
- Testaus ennen jakelua: **pluginval** (ilmainen pluginien validointityökalu: kaatumiset, automaatio, tilan tallennus).

## Toteutusjärjestys ja karkea arvio (iltoina, AI kirjoittaa koodin)
1. Työkalut (JUCE, CMake, Visual Studio Community, Git) + JUCEn esimerkkiplugin kääntyy ja aukeaa FL Studiossa – 1–2 iltaa
   - **Aloitus onnistuu ilman DAWia/studiota:** Standalone-versio toimii omana ohjelmanaan koneen äänikortilla, ja JUCEn mukana tuleva ilmainen **AudioPluginHost** lataa VST3:n ja syöttää sille MIDIä (myös näppäimistöltä). FL-testaus vasta kun studio on valmis. Kuuntelu matalalla äänenvoimakkuudella kaiuttimista, kuulokkeet vasta turvaketjun jälkeen.
2. **Turvallinen lähtöketju (NaN-vahti, DC-esto, limitteri, leikkuri)** + yksi kanttioskillaattori + 2 parametria (taajuus, voimakkuus) + **parametritaulukko** (alueet yhdessä paikassa) – 1–2 iltaa
3. **MIDI-gate:** GATE/DRONE-tila, Attack + Release, nuottien laskenta (useampi nuotti pohjassa → gate auki kunnes viimeinen vapautuu), laukaisuoktaavin nuotit ohitetaan gatessa – 1 ilta
4. 6 oskillaattoria + FM-ketju + kaaos-makro – 1–2 iltaa
5. Logiikkalohko (portit A/B, rekisteri + DAC) – 2 iltaa
6. Trace/Path-takaisinkytkennät (+ valittavat skannausjoukot, TAP) – 2 iltaa *(tehty 20.11.2026)*
7. Drift (Sloth) – 1–2 iltaa *(tehty 20.11.2026)*
8. **Perus-käyttöliittymä (lisätty 20.11.2026, kehittäjän päätös):** soundia ei voi viimeistellä geneerisellä editorilla (~60 parametria pitkänä listana) → yksinkertainen oma käyttöliittymä mockupin (v3, `docs/ui-mockups/V3.dc.html`) asettelun pohjalta **ennen TUNE-työkalua ja soundin hiontaa**: paneelit signaalivirran mukaan, nupit/kytkimet/valikot, skannausjoukkojen LEDit klikattavina, selkeät arvot. Ei vielä viimeisteltyä grafiikkaa, animaatioita, täyttä skooppia, reitityksen korostusta eikä ohjeita. Rakennetaan niin, että vaiheen 11 viimeistelty käyttöliittymä jatkaa samaa koodia (ei heitetä pois).
9. **Käyttöliittymän informatiivisuus (lisätty 20.11.2026, kehittäjän päätös):** perus-UI:n hienosäätö niin, että käyttäjä näkee, mitä koneessa tapahtuu: vaikutuksettomien paneelien/nuppien himmennys (I-023), infraääni-oskillaattorit pois Tapista (I-030), mahdollisesti taajuuskaistat (I-024). Ei uusia moduuleja.
10. **Tuner-filtteri** (SVF: LP → BP → HP, taajuus, resonanssi, drift-määrä) – aikaistettu vanhasta vaiheesta 10; auttaa myös rätinään.
11. *(Ennen tätä käyttöliittymän hienosäätökierros, M-29.)* ~~TUNE-kehitystyökalu~~ (pois v1:stä, M-32) **Yksinkertainen skooppi** ja **soundin ja arvoalueiden hionta**: lähtömiksaus (difference rectifier), CLEAN/RAW-hienosäätö (I-026), rätinäpäätös, mahdollisesti Spread + Coupling (stereo) – useita iltoja (suurin epävarmuus). Aloitetaan, kun syntikka on siinä vaiheessa, että hienosäätöä voi alkaa tehdä.
12. Viimeistelty käyttöliittymä (perus-UI:n päälle: grafiikka, fontit, täysi skooppi: monikanava, X/Y, jälkihehku; reitityksen korostus) – noin yhtä paljon kuin äänimoottori yhteensä
13. Julkaisukunto: alueiden lukitus, presetit (kehittäjän tallentamista preseteistä harkiten, M-32), **ohjeet pluginin sisään** (tooltipit, help-tila, FLOW- ja GUIDE-välilehdet), testaus muissa DAWeissa + pluginval, jakelu – muutama ilta (+ ohjetekstien kirjoitus)

Kokonaisuus: äänimoottori ~1–2 kk iltoja, GUI + julkaisu toinen samanmoinen. Arvio karkea. (v2 ja v3 tämän jälkeen.)

## Muutosloki – poikkeamat alkuperäisestä suunnitelmasta
Jokainen muutos 19.11.2026 lukittuun suunnitelmaan kirjataan tähän: **mitä muuttui → miksi → vaikutus**. Uusia ideoita ei kirjata tänne (ne kuuluvat `IDEAT.md`:hen); tänne vain tehdyt päätökset ja toteutuksen poikkeamat. Yksityiskohdat: Päätökset-osio.

| # | Pvm | Mitä muuttui | Miksi | Vaikutus |
|---|---|---|---|---|
| M-01 | 20.11.2026 | Limitteri omana toteutuksena, ei `juce::dsp::Limiter` | JUCEn limitteri lisää n. +8,5 dB make-up-vahvistusta ja sen katto on n. 0 dBFS, ei −1 dBFS | Turvaketju toimii suunnitelman mukaan (katto −1 dBFS, välitön attack) |
| M-02 | 20.11.2026 | Kanttioskillaattori PolyBLEP-pyöristyksellä alusta asti | Naiivi kantti laskostuu voimakkaasti korkeilla taajuuksilla | Puhdas perussointi; raaka kantti RAW-tilaan (ks. M-07) |
| M-03 | 20.11.2026 | Parametritaulukko: kaikki JUCE-parametrit 0–1, muunnos omassa koodissa; käyrä keskiarvosta; valintaparametrit ja skannausnupit taulukossa | TUNE-työkalu vaatii alueiden muuttamisen ilman uudelleenkääntämistä | Tarkennus, ei suunnan muutos |
| M-04 | 20.11.2026 | Oskillaattorikohtainen Range (LO/HI), ei yksi yhteinen Alue-kytkin | Yhteisellä kytkimellä hidas kello/modulaattori ja kuuluva kantoaalto eivät onnistuneet yhtä aikaa (havaittu rekisterin testissä) | +5 parametria; `oscRange` = Osc 1 Range (ID ennallaan) |
| M-05 | 20.11.2026 | Rekisterin Loop Turing Machine -tyyliin (todennäköisyys, että uusi bitti = oma viimeinen bitti), ei XOR-kierrätys | XOR-kierrätys satunnaiseen dataan pysyi satunnaisena → Loop ei kuulunut | Loop kuuluu selvästi (100 % = kuvio lukittuu); XOR-tila idealistassa (I-028) |
| M-06 | 20.11.2026 | Lähtöön oma DAC Level (Osc / Logic / DAC); logiikkasignaali = (A + B) / 2 | DAC kuului 1/3-osuutena logiikkasignaalista huonosti | +1 parametri Output-osioon (suunnitelmassa vain Osc- ja Logic-taso) |
| M-07 | 20.11.2026 | CLEAN/RAW toteutettu jo nyt (suunniteltu vaiheeseen 10); CLEAN = PolyBLEP + FM-hyppyjen pehmennys (n. 0,2 ms) | Rätinä häiritsi Driftin myötä; haluttiin keino vaimentaa sitä ja samalla raaka soundi saataville | Kaikki vanhat soundit CLEAN-tilassa (hieman eri kuin aiempi välimuoto, I-026) |
| M-08 | 20.11.2026 | Taajuuden alaraja FM:n/takaisinkytkennän/Driftin jälkeen: HI ≥ 20 Hz, LO ≥ 0,05 Hz | Syvä FM painoi HI-oskillaattorin infraäänelle → reunat kuuluivat naksuina; LO-raja estää jäätymisen | Tune voi laskea HI-oskillaattorin enintään 20 Hz:iin; rätinäpäätös silti auki (TUNE-vaihe) |
| M-09 | 20.11.2026 | TAP (kuuntelukohta) toteutettu heti vaiheen 6 jälkeen | Ketjun alkupään (ja takaisinkytkentöjen) vaikutus ei kuulunut, kun kuunneltiin vain osc 6:ta → testaus vaikeaa | +8 parametria; oletus OSC 6 → vanhat soundit ennallaan |
| M-10 | 20.11.2026 | Toteutusjärjestykseen uusi vaihe 8 "perus-käyttöliittymä" ennen TUNE-työkalua ja soundin hiontaa (vaiheita nyt 12) | Soundia ei voi viimeistellä geneerisellä editorilla (~60 parametria listana) | Perus-UI rakennetaan niin, että viimeistelty UI (vaihe 11) jatkaa samaa koodia |
| M-11 | 20.11.2026 | Kehitysvaiheen apuvälineet: testipresetit (JUCE-ohjelmina), parametriryhmät, presettivalikko editorissa, testikorostus (DevTestFocus), Release-käynnistin | Testaamisen nopeuttaminen; JUCEn Standalonessa ei ole presettivalintaa | Testipresetit korvataan julkaisua varten; ryhmät ja järjestys lukitaan ennen julkaisua |
| M-12 | 20.11.2026 | Drift toteutettu Rösslerin kaaosjärjestelmänä (Sloth-*tyyppinen*, ei piirimalli); nuppi "Rate" näkyy nimellä "Drift Cycle" (kierroksen kesto) | Oma toteutus yleisestä matemaattisesta menetelmästä (suunnitelman linjaus: ei valmistajien firmwarea); sekunteina ilmaistu "Rate" olisi harhaanjohtava | Kohteet suunnitelman mukaan (viritys, Trace/Path); Drift-tyypit edelleen v4 |
| M-13 | 20.11.2026 | Pluginin tilaan tallennetaan aina jokaisen parametrin arvo + presetin numero | JUCE jättää koskemattomat parametrit pois → oletusarvon muutos muuttaisi vanhoja projekteja; jotkin hostit kutsuvat presetin valintaa projektia ladattaessa | Yhteensopivuussääntö toteutuu |
| M-14 | 20.11.2026 | Dokumentointi: `docs/CLAUDE.md` yhdistetty juuren `CLAUDE.md`:hen; devlog `docs/devlog/DEVLOG.md`; mockupit `docs/ui-mockups/`; algoritmikuvaukset käyttäjille `docs/HOW-IT-WORKS.md` (englanniksi) | Ristiriitaiset ohjeet kahdessa tiedostossa; käyttäjille suunnattu dokumentaatio tarvittiin | – |
| M-15 | 20.11.2026 | **Ideakirjanpito:** uudet ideat aina ensin idealistaan `docs/IDEAT.md` (tila: uusi / harkinnassa / siirretty / toteutettu / hylätty), versioon vasta päätöksen jälkeen; suunnitelman muutokset tähän lokiin perusteluineen | Kehittäjän ja selain-Clauden ehdotus: ideat oli alettu kirjata suoraan versioihin, ja muutokset olivat hajallaan | "Muut ideat" ja "Myöhemmät ideat" siirretty `IDEAT.md`:hen; tänään versioihin kirjatut ideat (I-020…I-022) siirretty takaisin harkintaan |
| M-16 | 20.11.2026 | Toteutusjärjestys: uusi vaihe 9 "käyttöliittymän informatiivisuus" (I-023, I-030, mahdollisesti I-024 siirretty v1:een); Tuner-filtteri vaiheeksi 10; TUNE-työkalu ja soundin hionta vaiheeksi 11; viimeistelty UI 12; julkaisu 13 | Kehittäjän päätös: käyttäjäkokemus halutaan mahdollisimman hyväksi jo v1:ssä (uusia moduuleja ei oteta); TUNE kannattaa vasta, kun syntikka on hienosäätövalmis (filtteri mukana) | v1:n laajuus kasvaa käyttöliittymän osalta, ei äänimoottorin osalta |
| M-17 | 20.11.2026 | Tap ja ALL-summa ohittavat oskillaattorin, jonka perustaajuus (alue + Tune, ennen FM:ää) on alle 20 Hz; käyttäjän Tap-kytkimet säilyvät, LED näytetään himmeänä | Hitaat (infraääni-)oskillaattorit kuuluvat Tapissa vain naksuina (I-030); LO-alueen kuultava basso 20–50 Hz säilyy | ALL-summan skaalaus mukautuu mukana olevien määrään |
| M-18 | 20.11.2026 | Presetin tallennus ja lataus käyttöliittymästä (SAVE / LOAD, `.avr` = tila XML-tekstinä); Debug-versiossa oletuskansio repon `presets/`, Release-versiossa Documents/Avaruusradio/Presets. DAW-tila ja tiedostot käyttävät samaa XML-muotoa (`createStateXml` / `applyStateXml`) | Kehittäjä tarvitsee tavan antaa tarkkoja esimerkkejä soundeista; graafien (base64) purku oli kömpelöä (I-032) | Suunnitelmassa v1:n käyttäjäpresetit hoidetaan DAW:lla – nyt kehitystyökalu; julkaisuun jättämisestä päätetään ennen julkaisua |
| M-19 | 20.11.2026 | HI-alueen alaraja 20 → **50 Hz** (lopullinen taajuus FM:n/takaisinkytkennän/Driftin jälkeen) ja HI-nupin alue 50 Hz – 5 kHz (log, keskikohta 500 Hz); LO 0,05–50 Hz ennallaan → alueet kohtaavat 50 Hz:ssä. Tap/ALL käyttää samaa rajattua taajuutta (HI-oskillaattori ei koskaan jää pois). Presettien alle 50 Hz:n HI-oskillaattorit siirretty LO-alueelle samalle taajuudelle | Kehittäjän päätös "ainakin toistaiseksi": rätinä (syvä FM painoi HI-oskillaattorin infraäänen lähelle) – 20 Hz:n raja ei riittänyt; ilman nupin alueen nostoa nupin alapää 20–50 Hz olisi ollut kuollut alue | Syvät FM-hypyt eivät enää vie HI-oskillaattoria alle 50 Hz:n → rätinä vähenee, matalimmat FM-hypyt katoavat; koodin presetit pysyvät lähes ennallaan, tallennetut graafit (0–1-asennot) muuttuvat hieman. Rätinäpäätös (TUNE-vaihe) edelleen auki, raja voidaan palauttaa |
| M-20 | 20.11.2026 | Vaiheeseen 9 (käyttöliittymän informatiivisuus) lisätty v1:een: aktiivisuus-LEDit (I-036), LO-oskillaattorien värikoodi (I-034), rekisterin kellotaajuusmittari (I-039), VU-mittarit (I-038), signaalin roolit ja kohteiden korostus (I-037), FM-ketjun nuolet (I-035); Driftin X/Y-näyttö (I-031) ja tallennus/lataus (I-032) jo tehty | Kehittäjän päätös: käyttöliittymän pitää kertoa selkeästi, mitä koneessa tapahtuu (linjaus I-033); FM-ketjun roolit (ääni vs. LFO) eivät näy nyt | Vaihe 9 kasvaa; rakenteen muutos (LFO:t erilleen) vältetään toistaiseksi |
| M-21 | 21.11.2026 | Tooltipit (parametrien selitykset) toteutettu jo vaiheessa 9 – suunnitelmassa ne olivat julkaisuvaiheessa (vaihe 13, "ohjeet pluginin sisään"). Tekstit `Source/ParamHelp.h` | Kehittäjä tippui itse kärryiltä joidenkin nuppien toiminnasta (esim. Loop) → selitykset tarvitaan jo kehityksen aikana | Help-tila, tooltipien päälle/pois-kytkin ja GUIDE-välilehti edelleen julkaisuvaiheessa; tekstit voi kirjoittaa uudelleen myöhemmin |
| M-22 | 21.11.2026 | Register Slew: kiinteä aika 0–500 ms → 0–100 % yhden rekisteriaskeleen pituudesta (kellon todellisesta taajuudesta, päivitys 32 näytteen välein). ID `regSlew` ennallaan | Kiinteä aika toimi vain hitaalla kellolla; nopealla kellolla muutama ms keskiarvoisti DAC:n lähes hiljaiseksi (kehittäjä: "lähinnä häivyttää koko äänen"), I-044 | Nuppi hyödyllinen kaikilla kellonopeuksilla. Tallennettujen soundien Slew-arvot tarkoittavat nyt eri asiaa (lähes kaikissa 0, ei muutosta) |
| M-23 | 21.11.2026 | Drift Cycle -alue 1 s – 20 min → 1–15 s (logaritminen, keskiarvo 3,87 s); oletus 15 s; Drifting Squeal 20 s → 15 s | Kehittäjän päätös "tässä vaiheessa": pitkät kierrokset eivät kuulu testatessa; voidaan muuttaa myöhemmin (TUNE-vaihe) | Nupin asento tallennetuissa soundeissa säilyy, sekuntiarvo muuttuu uuden alueen mukaiseksi |
| M-24 | 21.11.2026 | MIDI-paneeli ylärivistä alariville Feedback A/B:n viereen (mockupissa ylärivillä); oskillaattorisarakkeet 58 → 74 px, syvyyssarakkeet 32 → 40 px | Oscillators-osio oli liian tiivis kehittäjän läppärillä (Windowsin skaalaus 125 %); Feedback-paneeleissa oli tyhjää tilaa | Ikkunan koko ennallaan. "Katsotaan uudestaan miltä näyttää" – asettelu tarkistetaan vaiheessa 12 (viimeistelty UI) |
| M-25 | 21.11.2026 | Tuner-filtteri omana SVF-toteutuksena (`Source/TunerFilter.h`, Zavalishinin TPT-rakenne) JUCEn StateVariableTPTFilterin sijaan; BP normalisoitu (huippu 1); resonanssi Q 0,5–10 | Jatkuva LP → BP → HP -liukuma tarvitsee kaikki kolme lähtöä yhtä aikaa; JUCEn suodin antaa vain yhden tyypin kerrallaan | Sama ääni kuin perus-SVF:llä, ei uusia riippuvuuksia |
| M-26 | 21.11.2026 | Tuner-paneeli logiikkarivin oikeaan päähän Outputin alle (mockupissa ylärivillä Oscillatorsin ja MIDIn välissä); Gate A/B 300 → 250 px, rekisterin kellonäyttö kapeampi. Parametrit `tunerFreq`, `tunerReso`, `tunerMode`, `tunerDrift` (kehittäjä hyväksyi ID:t 21.11.2026) | Ylärivillä ei ole tilaa: oskillaattorisarakkeet levennettiin juuri (M-24). Paikka Outputin alla sopii signaalivirtaan (miksaus → filtteri → voimakkuus) | Asettelu tarkistetaan vaiheessa 12. Oletukset läpinäkyvät → vanhat soundit ennallaan |
| M-27 | 21.11.2026 | Jakelu: plugin **jaetaan ilmaiseksi** itch.io:ssa, hinta 0 €; vapaaehtoinen tuki mahdollinen ("maksa mitä haluat", min 0 €). Aiemmin malli oli "maksa mitä haluat" -myynti ja julkaisu epävarma ("v1:tä ei välttämättä julkaista") | Kehittäjän linjaus (I-052) | Jakelu-osio ja Päätökset (Julkaisu) päivitetty. Rahankeräyslain rajaus ja lisenssit ennallaan; JUCE Starter riittää |
| M-28 | 21.11.2026 | Työnjako: oppiminen ei ole enää päätavoite; C++/JUCE-käsitteet selitetään vain pyydettäessä (CLAUDE.md kohta 1 kevennetty) | Kehittäjän linjaus (I-051): tavoite on valmis plugin | Vähemmän opetusta vastauksissa; testiohjeet, testikorostus ja suomenkieliset selitykset ennallaan |
| M-29 | 21.11.2026 | Käyttöliittymän hienosäätökierros ennen TUNE-työkalua (vaihe 11): kehittäjän tallentamien presettien havainnot (bugit, visuaaliset vihjeet kuten solo/mute-tila ja porttien himmennys) käsitellään ensin | Kehittäjän päätös: UI:n pitää olla selkeä ennen soundin hiontaa | Vaihe 11 alkaa myöhemmin; vaihe 12 (viimeistelty UI) ennallaan |
| M-30 | 21.11.2026 | Osc 6:n LO-tila poistettu: Osc 6 aina HI, kytkin piilotettu, `osc6Range` jää taulukkoon käyttämättömänä (I-064) | Osc 6 on pääääni; LO-tilaa ei käytetty missään tallennetussa soundissa | Ei vaikutusta tallennettuihin soundeihin. Vanha projekti, jossa Osc 6 olisi LO, soisi nyt HI-alueella |
| M-31 | 21.11.2026 | Chaos-nupin näyttönimi "Global FM (Chaos)", paneelissa "Global FM" (I-063); ID `chaos` ennallaan | Nimi ei kertonut, että nuppi kertoo kaikki FM-syvyydet ja takaisinkytkennät (Chaos 0 % katkaisee FM-ketjun) | Vain näyttönimi ja tooltipit |
| M-32 | 21.11.2026 | TUNE-kehitystyökalu pois v1:stä (siirretty idealistaan, I-065). Vaihe 11 = yksinkertainen skooppi + soundin ja arvoalueiden hionta; tehdaspresetit (vaihe 13) kehittäjän tallentamista preseteistä harkiten | Kehittäjä ei näe tarvetta: alueet muutetaan taulukkoon ja käännetään, sweet spotit tallentuvat SAVE/LOAD-presetteinä | Vähemmän työtä vaiheessa 11. TUNE-osio jää suunnitelmaan viitteeksi, jos tarve ilmenee |
| M-33 | 21.11.2026 | Lähtötaso: Volume 100 % = −12 dBFS (aiemmin −24 dBFS, `maxAmplitude`). Oletus Volume 25 % = −24 dBFS | Kehittäjä joutui nostamaan koneen äänenvoimakkuutta liikaa; 28/33 tallennetusta presetistä Volume 100 %:ssa | Kaikki tallennetut soundit soivat 12 dB kovempaa. Käynnistys edelleen matalalla tasolla; limitteri −1 dBFS ennallaan |
| M-34 | 21.11.2026 | v1:n opasteet ja skooppi kevennetty: **yksinkertainen skooppi** (valittava lähde + muutama tärkeä säätö), **GUIDE = yksi sivu tekstivinkkejä** (ongelmakohtien ratkaisut tämän kehityksen havainnoista), **FLOW = staattinen, helppolukuinen signaalikaavio** (pelkkä kuva), tooltipien tarkistus + **tooltipit pois -kytkin**. **Täysi skooppi** (monikanava, X/Y, jälkihehku, FLOAT/SETUP) ja **stereo** (Spread + Coupling) → v2 | Kehittäjän päätös: opasteet yksinkertaisina ja suhteellisen vähällä työllä; v1 alkaa olla valmis | Vaiheet 11–13 kevenevät. Help-tila, Hints-asetus, reitityksen korostus ja difference rectifier → v2 (kehittäjä hyväksyi 21.11.2026); omat fontit lopuksi, jos aikaa jää |
| M-35 | 21.11.2026 | **v2:n kehitys aloitetaan ennen v1:n julkaisua.** Git: tagi `v1-feature-complete` (v1:n ominaisuudet valmiit), haara `release-v1` julkaisutöille (INIT, tehdaspresetit, kaaostesti, pluginval, Release-käännös, alueiden lukitus; suunniteltu viikolle 47–48), v2:n kehitys `main`-haarassa. Julkaisuhaaran korjaukset tuodaan myös mainiin. **v2:n käyttöliittymä: lähtökohtaisesti nykyistä tiivistetään** (ikkunaa ei kasvateta 1280×820:een kuten v3-mockupissa) | Kehittäjän päätös: julkaisutyöt ensi viikolla, v2:n suunnitelmat käydään läpi v1:stä opitun valossa. Kehittäjä: "käyttöliittymää voi tiivistää kyllä selvästi, siinä on nyt aika paljon varaa" | Selaimen Claude näkee mainin (v2). v1-projektit aukeavat v2:ssa (pysyvät ID:t). v2:n suunnitelma tarkistetaan ennen toteutusta |
| M-36 | 21.11.2026 | **v2:n laajuus tarkistettu v1:n oppien valossa, teema soitettavuus.** Ydin: (1) MOD 1 / MOD 2 + modulaation näkyminen nupeissa (lähteinä myös oskillaattorit, Drift X/Y, portit, DAC, velocity, modulaatiopyörä, aftertouch; ei erillistä LFO:ta heti), (2) envelopet DECAY ja AHD laukaisuoktaavista, (3) oskillaattorien reset nuoteista, (4) v1:stä siirretyt: stereo (Spread + Coupling), täysi skooppi, help-tila, Hints, reitityksen korostus, difference rectifier. **Pois v2:sta:** Morph (→ v3 / harkinta; kevyempi vaihtoehto I-020), LFO DAW-tahdistuksella (myöhemmin mod-lähteeksi tarvittaessa), Randomize → "Mutate" ilman TUNE-dataa (harkinta), logiikan morph ja FREEZE (→ v3 / harkinta), efekti-ideat (I-053–I-062) eivät kuulu v2:een. Kokeiluna: oskillaattorien aaltomuodot (I-075) | Kehittäjän päätös. v1:n opit: selkeys tärkeämpää kuin määrä (I-070), LO-oskillaattorit ja Drift toimivat jo LFO:ina, TUNE jäi pois (Randomize menetti pohjansa), parametreja jo n. 90 ja UI tiivis, audiotaajuiset lähteet tarvitsevat pehmennyksen (Smooth) | Versio 2 -osion vanha teksti jää viitteeksi; voimassa oleva laajuus ja järjestys osion alussa |
| M-37 | 22.11.2026 | **Oskillaattorien aaltomuodot pysyviksi v2:ssa (I-075), rajattuna kahteen vapaasti muotoiltavaan aaltoon.** Jokaisessa oskillaattorissa SQR / W1 / W2; WAVE 1 ja WAVE 2: Shape (sini → kolmio → kantti) ja Skew (saha / pulssinleveys) + aaltomuotonäyttö SET/LIVE. Muotoiltu aalto menee ääneen, FM:ään ja takaisinkytkentään; logiikka ja rekisteri näkevät toistaiseksi kantin (vaihtoehto kokeillaan myöhemmin). | Kokeilu (M-36) kuulosti hyvältä; kehittäjä: "ettei vie liikaa pois avaruusteemasta" → ei enempää aaltolohkoja | Uudet parametrit `osc1Wave`–`osc6Wave`, `wave1Shape`, `wave1Skew`, `wave2Shape`, `wave2Skew` (oletus SQR → vanhat soundit ennallaan) |
| M-38 | 22.11.2026 | **FM-tyyppi EXP / LIN / TZ v2:een (I-079), globaalina kytkimenä CONTROL-paneelissa.** LIN: taajuus = perus × (1 + indeksi × modulaattori); TZ: taajuus saa mennä negatiiviseksi (vaihe taaksepäin). Koskee FM-ketjua ja takaisinkytkentöjä, Drift pysyy oktaaveina. | Ei ollut v2:n laajuudessa; kokeilu kuulosti hyvältä, vaihto muuttaa ääntä paljon ilman naksuja. Kehittäjä: "jätetään tällä tavalla eli annetaan fm valitsimen olla globaali" | Uusi parametri `fmMode` (oletus EXP → vanhat soundit ennallaan). Ehdokas laukaisunuotilla valittavaksi (I-082) |
| M-39 | 22.11.2026 | **Rekisteriin Clock Div, Data Div (1:1 … /16) ja Length 2–8 (I-081, I-083).** Clock Div: siirto joka N:nnellä kellon reunalla; Data Div: data jaetaan hitaammaksi kantiksi; Length: Loop kierrättää Length viimeistä bittiä ja DAC lukee ne täydelle alueelle. | Rekisteri jäi usein hyödyttömäksi (kehittäjä); kokeilun jälkeen "dac on nyt paljon parempi". MULT jätettiin pois | Uudet parametrit `regClockDiv`, `regDataDiv`, `regLength` (oletukset 1:1 ja 8 → vanhat soundit ennallaan) |
| M-40 | 22.11.2026 | **v2:een yksi FLEX-paikka (sisältö päätetään myöhemmin); erillisiä LFO-paikkoja ei v2:ssa.** v3:n rakenne (2 LFO + 2 envelopea + 1 FLEX) säilyy; myöhemmissä versioissa keskitytään LFO-moodien lisäämiseen suunnitellusti. | Kehittäjä 22.11.2026: "mielestäni voitaisiin ottaa versioon 2 mukaan yksi flex paikka (sisältö päätetään myöhemmin) erillisiä lfo paikkoja ei versiossa 2" | v2:n modulaattorit: MOD 1 / MOD 2 + ENV 1 (DECAY) + ENV 2 (AHD) + FLEX. FLEXille varataan paikka, laukaisunuotti E0 ja mod-lähde; sisältö myöhemmin. LFO-tarve v2:ssa hoituu LO-oskillaattoreilla MOD-paikoissa |
| M-41 | 22.11.2026 | **Oskillaattorien reset v2:ssa: yksi yleinen RESET (kaikki oskillaattorit) – painike OSCILLATORS-paneelissa ja nuotti F0.** Oskillaattorikohtaiset / ryhmäresetit (F#0 = 1–3, G0 = 4–6) harkintaan. | Kehittäjä: "tehdään yksi geneerin reset all nappi ja harkitaan sitten tehdäänkö yksittäisille oskillaattoreille" | Laukaisukartan F#0 ja G0 jäävät varatuiksi. Reset nollaa vaiheet; FM-, rekisteri- ja Drift-tilat jatkavat |
| M-42 | 22.11.2026 | **Oskillaattorikohtaiset resetit poistettu suunnitelmasta kokonaan** (F#0, G0 ja oskillaattorikohtaiset painikkeet). Yleinen RESET + F0 säilyy. **FLEX-paikka varataan v2:n käyttöliittymään** (paneeli alarivillä, sisältö myöhemmin, nuotti E0). | Kehittäjä: "reset ei käytännössä tee paljoa mitään monessa presetissä, jätetään se kuitenkin ja poistetaan oskillaattorikohtaiset resetit kokonaan suunnitelmasta" | Laukaisukartan F#0 ja G0 vapautuvat |
| M-43 | 22.11.2026 | **Stereo toteutettu: kaksi moottoria L/R, Spread + Coupling (OUTPUT-paneelissa).** Spread = R:n Drift kiertää X/Y-tasossa (90° täydellä) + vastakkainen ±6 sentin virityserö parittomille/parillisille oskillaattoreille. **Coupling toteutettiin eri tavalla kuin suunnitelman luonnos:** tilan (vaiheiden) vetämisen sijaan R:n FM-ketjun modulaattorit ja takaisinkytkentöjen lähteet sekoitetaan L:n vastaaviin (100 % = R kuulee L:n kaaosta, vain Spreadin virityserö eroaa). | Vaiheiden vetäminen olisi lukinnut kanavat ja kumonnut Spreadin; signaalien sekoitus pitää kaaoksen samana mutta antaa leveyden. Avoin kysymys "Coupling-mekanismin tarkka toteutus" ratkaistu | Uudet parametrit `stereoSpread` (oletus 0 = mono → vanhat soundit ennallaan) ja `stereoCoupling` (oletus 50 %). Prosessorikuorma noin kaksinkertainen. Mittarit, skooppi ja MOD-lähteet lukevat L-kanavaa. Stereo-panneri (Pan-lähde, -kohde, Width) myöhemmin |
| M-44 | 22.11.2026 | **v2:n loppulaajuus:** (1) **stereo-panneri** (Pan-lähde, Pan-kohde, Width) **siirretään myöhempiin versioihin**; (2) **difference rectifier** tehdään (lähtömiksauksen tila SUM / DIFF); (3) **FLEX-paikan sisällöksi soluautomaatti (AUTOMATA, alun perin v4:n triggerigeneraattoriehdotus), josta saa triggereitä**; (4) **sen jälkeen v2:n paneelien ominaisuudet lukitaan.** | Kehittäjä: "siirretään stereopanneri myöhempiin versioihin ja tehdää difference rectifier ja sitten seuraavaksi tehdään flex paneeliin esim joku soluautomaatti josta saa triggereitä sen jälkeen v2:n paneelien ominaisuudet voisi olla ehkä lukittu" | AUTOMATA siirtyy v4:stä v2:n FLEXiin; muut triggerigeneraattorin moodit (COMPARE, LIFE, EUCLID, CHANCE) pysyvät v4:ssä. Lukituksen jälkeen v2:ssa vain viimeistely (täysi skooppi, help-tila, Hints, reitityksen korostus, I-090 valikot) |
| M-45 | 22.11.2026 | **v2:n paneelien ominaisuudet lukittu.** Mukana: MOD 1/2, ENV 1 DECAY / ENV 2 AHD, RESET (F0), aaltomuodot (WAVES), FM-tyyppi, rekisteri (Div, Length, DAC Pitch, hidas-DAC-raja), Feedback S/M, LIVE/SET, stereo (Spread, Couple, MONO; Output-välilehti STEREO), difference rectifier (SUM/DIFF), FLEX = AUTOMATA. Jäljellä v2:ssa vain viimeistely: täysi skooppi, help-tila, Hints, reitityksen korostus, I-090 (ryhmitellyt valikot), I-093 (kohteen korostus), asettelun hionta (esim. ENV-nuppien nimet), käyttöohje. | Kehittäjä: "spreadin ja couplen voisi laittaa outputissa omalle välilehdelleen ja lukitaan v2 paneelit" | Uudet ominaisuusideat kirjataan IDEAT.md:hen myöhempiin versioihin (esim. I-085, I-086, I-091, I-092). Kokeiluna tehdyt I-084, I-087, I-088, I-089 siirretty v2:een |
| M-46 | 23.11.2026 | **FLEX-paneelin näkyvä nimi AUTOMATA** (väliaikainen ratkaisu v2:een): paneelin otsikko, MOD-lähde (FLEX → AUTOMATA), parametrien näyttönimet (Automata Rule, Clock, Clock Div, Tap 1, Trig, Tap 2) ja tooltipit. Parametri-ID:t (`flex…`) ja MOD-lähteen indeksi pysyvät ennallaan. Samalla **I-098:** uusi parametri `flexTap2` (Automata Tap 2: LINK / solu 1–16, oletus LINK); Trig = ENV 1+2 -tilassa Tap 1 laukaisee ENV 1:n ja Tap 2 ENV 2:n; oikea klikkaus solussa valitsee Tap 2:n (sininen kehys), sama solu uudelleen → LINK. | Kehittäjä: "muutetaan samalla flexin nimi joksikin sopivaksi (väliaikainen ratkaisu versioon 2)"; I-098 hyväksytty suunnitelman mukaan | Vanhat presetit ja projektit ennallaan (Tap 2 = LINK). Lopullinen nimi / paikan sisältö voidaan päättää myöhemmissä versioissa |
| M-47 | 23.11.2026 | **Kehittäjän tallennukset tehdaspreseteiksi upotettuina .avr-tiedostoina.** `factory-presets/`-kansion .avr-tiedostot upotetaan pluginiin (JUCE BinaryData, CMake `juce_add_binary_data`); nimi valikossa = tiedostonimi (englanniksi). Ne tulevat Presets.h:n 13 kiinteän presetin perään aakkosjärjestyksessä (vanhat ohjelmanumerot ennallaan). Mukaan 48 tallennusta `presets/`-kansiosta; pois 10, joiden nimi kertoo ongelmasta tai kysymyksestä (esim. `dac_is_snapping`, `no_sound_really_just_pops`, `some_crackle_can_it_be_filtered`). **Samalla korjattu bugi:** tilasta puuttuva parametri sai JUCEssa edellisen tilan arvon (ei oletusarvoa) → nyt oletusarvo (koskee myös LOADia ja DAW-projekteja). | Kehittäjä: "laita tekemäni presetit tehdaspreseteiksi niin että niitä ei siis tarvitse erikseen ladata poislukien sellaiset missä on presetin nimessä esimerkiksi että joku ei toimi". Alkuperäinen suunnitelma: tehdaspresetit kirjoitetaan Presets.h:hon todellisina arvoina – .avr-upotus on yksinkertaisempi ja uuden presetin lisäys on pelkkä kopiointi | Ennen julkista v2:ta karsitaan vielä (I-096): muunnelmat ja testinimiset (esim. Mod, Feedback B, Presets.h:n "Test:"-presetit) |
| M-48 | 23.11.2026 | **Täysi skooppi toteutettu kevennettynä:** 4 käyrää (lähteet OUT L/R, OSC 1–6, GATE A/B, DAC, DRIFT X/Y, ENV 1/2, MOD 1/2, AUTOMATA), X/Y-tila (käyrä 1 = X, käyrä 2 = Y), GLOW OFF/S/L, koon muutos kulmasta. **Poikkeamat suunnitelmasta:** asetukset (lähteet, tila, paikka, koko) tallentuvat käyttäjän asetuksiin, eivät projektiin; ei SETUP-välilehden isoa näkymää (v2:ssa ei SETUP-välilehteä) – iso näkymä saadaan suurentamalla ikkunaa; lähteet valitaan valikosta, ei "osoita ja klikkaa" -korostuksella; ei pikanäppäintä. | Kehittäjä hyväksyi suunnitelman 23.11.2026 ("ok jatketaan"). Käyttäjän asetus on yksinkertaisempi eikä sotke presettejä | Skooppi pysyy samana kaikissa projekteissa; "osoita ja klikkaa" -valinta ja pikanäppäin voidaan lisätä myöhemmin |
| M-49 | 23.11.2026 | **Morph-makro vahvistetaan v3:een: XY + 4 snapshotia (A–D).** Morph kerroksena perusarvon päällä; Morph X/Y MOD- ja ENV-kohteina; hitaat (Drift, LO-osc, LFO) ja nopeat (envelope-iskut) liikkeet; porrastetut parametrit vaihtuvat kynnyksellä, morph-asento kontrollinopeudella + pehmennys; snapshotien valinta nuoteista F1–B1. Mukaan **I-020 sweet spot -kirjanmerkit** (kirjanmerkki → snapshot-kulma). | Kehittäjä: "Morph makro olisi kiva saada v3.. modulaatiot osoittautui tärkeämmäksi kuin oletin hitaat sekä nopeat"; "Xy ja 4snapshottia. Otetaan sweet spot kirjanmerkit. Mietitään paneelien asettelu toteutuksen yhteydessä" | M-36:n "Morph → v3 / harkinta" ratkaistu. Paneelin paikka päätetään toteutuksen yhteydessä |
| M-50 | 23.11.2026 | **v3:n modulaattorirakenne muuttuu (korvaa "2 LFO + 2 ENV + 1 FLEX, modulaattoreita 5, ei enempää"):** 4 envelopea kahdessa välilehtipaneelissa (I-102), 2 erillistä LFO-paneelia moodeineen CLASSIC / BEZIER / SWELL / **STEPS** (I-103, I-105), MOD 1 + 2 yhteen paneeliin, Feedback A + B yhteen paneeliin (I-097), triggerigeneraattorille oma TRIGGER-paneeli (AUTOMATA + myöhemmin muut; FLEX-käsite poistuu, ID:t `flex…` säilyvät) (I-104), **MIXER-sivu**: oskillaattorikohtaiset tasot v3:ssa, muu mikseri ja signaaliketju v4:ssä (I-099, I-106). | Kehittäjä 23.11.2026 (v2:n kokemukset: modulaatio tärkeämpää kuin oletettiin). Paneelit: ENV A, ENV B, MOD (1+2), LFO 1, LFO 2, TRIGGER, FEEDBACK = 7 kuten v2:ssa + Morph | Paneelien asettelu päätetään toteutuksen yhteydessä ("kyllä ne saadaan mahtumaan"). Laukaisunuotit ENV 3/4: F#0 / G0 (ehdotus). I-106 vaatii linjauksen I-008 (ei yleisefektejä) tarkistuksen ennen v4:ää. Versio 3 -osion vanha teksti jää viitteeksi |
| M-51 | 23.11.2026 | **Siivous ja v4-linjaukset:** (1) **linjaus I-008 päivitetty: sisäänrakennettuja efektejä saa olla useampi** (v4:n mikserisivulla, I-106); (2) **rekisteri- ja logiikkaideat siirretty v4:ään** (I-003, I-004, I-005, I-021, I-022, I-028, I-085, I-086); (3) WAVE-nuppi (v4 kohta 6) merkitty hoidetuksi (v2:n SQR/W1/W2, I-075); (4) siivous: I-006 Hypster → v4 Drift-tyyppeihin, I-011 snapshot nuotista → v3 (Morph, M-49), v4-dokumentin FLEX-oletukset päivitetty TRIGGER-paneeliksi, vanhat "5 modulaattoria" -kirjaukset merkitty korvatuiksi. | Kehittäjä: "voi tulla useampi efekti. joo wave hoidetuksi. rekisteri ja logiikka-ideat v4ään. muuten ei isoja muutoksia siivotaan vanhentuneet ja ristiriitaiset" | Muut versiottomat ideat jäävät ennalleen. Efektien kokonaisuus (I-009, I-053–I-061, I-059 RX-paikka) päätetään v4:n mikserisivun yhteydessä |
| M-52 | 24.11.2026 | **Randomize-painikkeen ensimmäinen versio: RND oskillaattoriosiossa** (I-116). Arpoo kuuden oskillaattorin taajuudet, LO/HI:n, aaltomuodot ja FM-syvyydet (0–3 oct, ei täyttä 4 oct); feedback, rekisteri, filtteri, tasot ja turva-asetukset jäävät ennalleen. Suunnitelman "Randomize-painike" oli koko pluginin satunnaistus TUNE-työkalun sweet/bad-alueilla ja osiolukituksilla; nyt yksi osio, kiinteät alueet. | Kehittäjä 24.11.2026: ensin kokeilu, sitten "randomisoija toimii tosi hyvin jätetään se versioon 2 sellaisenaan" | Ei uusia parametreja eikä tilan muutoksia. Ei undoa (I-014). Koko pluginin randomisointi ja lukitukset jäävät myöhemmäksi |
| M-53 | 25.11.2026 | **PWM-kielto poistettu:** alkuperäinen linjaus "vain FM (PWM ja sync jätetty pois)" kumottu PWM:n osalta. Ideana globaali PW-säädin SQR-oskillaattoreille (I-117), alue rajattu ääripäistä; logiikka ja rekisteri näkevät pulssinleveyden. Sync edelleen pois (idea I-121 auki). | Kehittäjä: "poistetaan vanha päätös"; PW laajentaa kanttioskillaattorien sävyä ja porttien/rekisterin rytmejä | Toteutettaessa uusi parametri taulukon loppuun, oletus 50 % (vanhat soundit ennallaan); PW myös MOD-kohteeksi |
| M-54 | 25.11.2026 | **Oskilloskooppi pois v2:n julkaisuversiosta.** Täysi skooppi (M-48) ei tule v2-releaseen. | Kehittäjän päätös 25.11.2026 | Toteutus Claude Codelle: skooppi pois release-käännöksestä; ohjeista (USER-GUIDE, GUIDE-sivu, help) poistetaan tai merkitään skoopin maininnat. Paluu myöhempään versioon auki. |
| M-55 | 25.11.2026 | **Kehittäjän DAWit: Cubase Elements ja Renoise, ei FL Studiota.** Ohjeet ja testiohjeet jatkossa Cubaselle. | Kehittäjän päätös 25.11.2026 | Nuottien nimet eroavat: Cubasessa MIDI-nuotti 0 = C-2 (FL:ssä C0) → laukaisuoktaavien nimet ohjeissa ja help-teksteissä tarkistettava. Plugin itsessään DAW-riippumaton (VST3). |
| M-56 | 29.11.2026 | **v3:n sisältö lukittu ja v3-kehitys omaan haaraan `v3`:** v3:een lisätään ehdotukset I-091 (oskillaattorin virityslukko), I-100 (FM-tyyppi porrastetuksi MOD-kohteeksi), I-108 (mute-painikkeet envelopeille) ja I-117 (globaali PW-säädin SQR-oskillaattoreille). Muut 25.11. jälkeen kirjatut (I-118–I-122) jäävät idealistaan. `main` pysyy versiona 2 julkaisuun asti. | Kehittäjä 29.11.2026: "ehdotukset tehdään versiossa 3… 25.11 jälkeen kirjatuista otetaan globaali pw" | v3:n toteutus alkaa haarassa `v3` (CMake `VERSION 3.0.0`). |
| M-57 | 30.11.2026 | **v3 build 1 toteutettu (kaikki paitsi Morph ja sweet spotit):** 4 envelopea Mode-valitsimella (DECAY/AHD/LOOP/BOUNCE) ja M-painikkeella (I-102, I-108); 2 LFO:ta (CLASSIC/BEZIER/SWELL/STEPS, FREE/SYNC, I-103, I-105); MOD 1+2 ja FEEDBACK A+B yhdistetyt paneelit (I-097); TRIGGER-paneeli (I-104); MIXER-välilehti (I-099); globaali PW (I-117); virityslukko (I-091); FM MODE porrastettuna MOD-kohteena (I-100). Toteutuksessa tehdyt ratkaisut: (1) TRIGGER-kohde uuteen parametriin `trigDest` (OFF/ENV 1–4/ENV 1+2/ENV 3+4/RESET), koska `flexTrigTarget`in valintalistan pidentäminen olisi siirtänyt tallennetut arvot; vanha tila muunnetaan latauksessa (stateVersion 2). (2) PW-säädin WAVES-paneelin uudelle SQR-välilehdelle (SQR \| 1 \| 2), koska CONTROL- ja oskillaattoripaneeleissa ei ollut tilaa. (3) Virityslukko pienenä lukkokuvakkeena oskillaattorin LEDin vieressä; lukittu ei seuraa Tunea eikä DAC Pitch ALL -kohdetta. (4) LOOP kiertää itsestään (Rise/Hold/Fall), laukaisu aloittaa alusta; BOUNCE = Gap (ensimmäinen väli), Decay, Damp. (5) LFO:lla oma Trig-valinta (ENV 1–4), joka laukaisee kierroksen/askeleen alussa; STEPS-kello RATE/AUTOMATA/MIDI/GATE A/GATE B; STEPS-Y = pulssi askeleen alkupuoliskolla. (6) Laukaisuketjujen silmukkasuoja on rakenteellinen: envelopet eivät laukaise mitään. (7) Envelopen M ei tallennu (kuten feedbackin M). (8) Ikkuna 600 → 720 px; rivit FEEDBACK·TRIGGER·WAVES·MIDI / MOD·ENV·ENV / LFO·LFO. (9) Savutestit `Tests/SmokeTests.cpp` (CMake-optio `AVARUUSRADIO_BUILD_TESTS`, oletus pois). | Kehittäjä 29.11.2026: v3 kahdessa buildissa, kaikille envelopeille Mode, STEPS 8 + Length, ikkuna saa kasvaa vähän | Vanhat soundit ennallaan (uusien parametrien oletukset neutraaleja). Build 2: Morph + sweet spot -kirjanmerkit. |
| M-58 | 30.11.2026 | **v3 build 2 toteutettu: Morph + sweet spot -kirjanmerkit (M-49, I-011, I-020).** MORPH-paneeli rivin 5 oikeaan reunaan: XY-alusta, kulmapainikkeet A–D (A vasen ala, B oikea ala, C vasen ylä, D oikea ylä), nupit X, Y, Glide; Morph X/Y MOD-kohteina (47–48). Toteutuksessa tehdyt ratkaisut: (1) **Morph koskee vain äänikonetta** (oskillaattorit, aallot, Drift, FM, logiikka, rekisteri, feedback, Tuner, tasot, mikseri) – ei modulaattoreita (MOD-paikat, envelopet, LFO:t, TRIGGER), ei voimakkuutta eikä MIDI-gaten asetuksia: muuten modulaattori, joka liikuttaa Morphia, muuttuisi itse Morphin mukana. Osiokohtainen lukitus (SETUP) myöhemmin. (2) Tyhjä kulma = nupit sellaisinaan; ilman snapshotteja Morph ei tee mitään. (3) Tyhjän kulman klikkaus tallentaa nykyisen soundin, tallennetun klikkaus siirtää sinne (Glide); oikea klikkaus = valikko (tallenna uudelleen, kirjanmerkki kulmaan, tyhjennä). (4) Nuotit F1/G1/A1/B1 asettavat X/Y-parametrit kulmaan (näkyy nupeissa ja DAW:ssa). (5) Snapshotit kuuluvat soundiin: tallentuvat presettiin; preset ilman Morphia tyhjentää kulmat. (6) Kirjanmerkit: MARK tallentaa koko tilan 8 paikkaan (täynnä → vanhin pois), klikkaus palaa (fade kuten presetissä), oikea klikkaus → kulmaan / tyhjennä; tallentuvat projektiin mutta eivät SAVE-presettitiedostoon, eikä presetin lataus pyyhi niitä. Nimeäminen jäi pois (kellonaika tooltipissä). | Kehittäjä 29.11.2026: build 2 = Morph + sweet spotit; 30.11.2026 "voit jatkaa koodausta" | Kerrosjärjestys perusarvo → morph → modulaatio toteutuu. |
| M-59 | 30.11.2026 | **v4-kehitys omaan haaraan `v4` (tehty `v3`:sta) ja v4 buildeina:** build 1 logiikka ja rekisteri, build 2 modulaattorit (PENDULUM, S&H, TRIGGER-moodit COMPARE/LIFE/EUCLID/CHANCE, Drift-tyypit), build 3 mikseri (pan, mute/solo, signaaliketju) + efektit, build 4 PLL. Kehittäjän päätökset: (1) **efektit = 2 RX-efektipaikkaa miksauksen jälkeen**, kummassakin valittava teemaefekti (I-059:n laajennus); (2) **efektit kirjoitetaan yhteiseen kirjastoon `s2000591/kirjasto`** uudelleenkäytettäviksi (I-123), Avaruusradio ottaa kirjaston alimoduuliksi buildissa 3; (3) **PLL-radiovirittin = Tunerin vaihtoehtoinen tila** (ei uutta paneelia). CMake `VERSION 4.0.0`, CI kääntää `v4`:n, käynnistimet `start-host-V4.bat` / `start-standalone-V4.bat`. | Kehittäjä 30.11.2026: "tee repoon uusi branchi ja toteuta v4 sinne" | v3 jatkuu omassa haarassaan; v3:n korjaukset voi yhdistää v4:ään. |
| M-60 | 30.11.2026 | **v4 build 1 toteutettu: logiikka ja rekisteri.** (1) **Div-nuppi** Gate A:lle ja B:lle (1:1, /2, /4, /8, /16) jakaa In 2:n binäärilaskurilla; GATE A/B DIV MOD-kohteina. (2) **GATE A/B TYPE MOD-kohteina** porrastettuina (I-021); Tap-sekvensointi (I-022) toimi jo TAP-kohteella. (3) Rekisterin **SETUP-välilehti** (MAIN / SETUP otsikkorivillä, koska paneelissa ei ollut tilaa): **Clk Src** OSC / GATE A / GATE B / MIDI / SYNC + Sync-jako (I-005, I-085), **Data Src** OSC / GATE A / GATE B (I-085), **Loop Mode** LOCK / XOR (I-028), **Mode** DIGITAL / ANALOG (I-003), **Bit** 1–8 ja **Bit Trig** OFF / ENV 1–4 / RESET / AUTOMATA (I-086). (4) MOD-lähde **REG BIT** (24). (5) **Logic-nuppi** Feedback A:lle ja B:lle (I-004), FB A/B LOGIC MOD-kohteina. Toteutuksessa tehdyt ratkaisut: (a) vanhoja Clock/Data-valintoja ei laajennettu (valintalistan pidentäminen siirtäisi tallennetut 0–1-arvot), vaan lähde on uusi parametri, jonka OSC-asento käyttää vanhoja nuppeja → vanhat presetit bittitarkasti ennallaan (savutestien tulosteet identtiset v3:n kanssa). (b) Path → logiikka toteutettiin häiriönä komparaattoreihin eikä uusina Dest-kohteina, koska Dest-kohteiden lisääminen olisi muuttanut skannausnuppien asentojen merkityksen. (c) ANALOG: XOR analogisesti = −(data × viimeinen vaihe); DAC painottaa vaiheet kuten digitaalisessa (±1-arvoilla täsmälleen sama tulos); bitti = vaiheen etumerkki (LEDit, REG BIT -laukaisu). (d) MIDI-kello kellottaa näytetarkasti nuotin kohdalla; SYNC ja bittilaukaisu ohjausnopeudella (n. 1,5 kHz). (e) Bit Trig voi laukaista RESETin tai AUTOMATAn enintään kerran ohjausaskeleella → ei hallitsematonta kehää. (f) Slew lasketaan edelleen kello-oskillaattorin taajuudesta myös ulkoisilla kelloilla. Savutestit laajennettu (kellolähteet, SYNC-tahti 1/16 @ 120 BPM, ANALOG, XOR, bittilähtö, logiikkahäiriö, uudet MOD-kohteet). | Kehittäjä 30.11.2026: suunnitelma hyväksytty; analogitila = analoginen siirtorekisteri; MIDI-kello kuten STEPSissä | Uudet parametrit lisätty taulukon loppuun (versionHint 6), oletukset neutraaleja; `stateVersion` ennallaan (ei muunnosta). |
| M-61 | 30.11.2026 | **v4 build 2 toteutettu: modulaattorit.** (1) **LFO-moodit PENDULUM** (kaksoisheiluri: Energy, Ratio, Rate = Speed; X/Y = heilurien kulmat) **ja LORENZ** (Chaos = rho 26–46, View = Y:n projektio y ↔ z). (2) **Envelope-moodi S&H**: laukaisu näytteistää valitun lähteen (NOISE, OSC 1–6, GATE A/B, DAC, DRIFT X/Y, LFO X/Y, REG BIT), Decay-nuppi = Slew, Random-nuppi = **Keep** (todennäköisyys pitää vanha arvo). (3) **TRIGGER-paneelin moodit** COMPARE (SINGLE / WINDOW, Threshold, Hysteresis), LIFE (8 × 8), EUCLID (Steps, Hits, Rotate) ja CHANCE; kaikille kellotetuille moodeille **kellolähde** OSC / SYNC / MIDI / GATE A / GATE B (Div jakaa kaikki). Paneelin nimi TRIGGER + moodipainike. (4) **Drift-tyypit** SLOTH / TRIPLE / HYPER / JERK / WELL + **Character** ja **Spread**. (5) Uudet MOD-kohteet DRIFT CHARACTER, DRIFT SPREAD, CMP THRESHOLD, CHANCE, EUCLID HITS. Toteutuksessa tehdyt ratkaisut: (a) LFO- ja envelope-moodien listat pitenivät, joten moodit siirtyivät **uusiin parametreihin** (`lfo1ModeV4`… `env4ModeV4`); vanhat jäävät taulukkoon nimellä "(v3)" ja muunnetaan latauksessa (`stateVersion` 3), kuten trigDest v3:ssa. (b) PENDULUMin vaimennus ja käyttövoima korvattiin **energiansäätimellä** (nopeuksia skaalataan kohti Energy-nupin tavoite-energiaa), jolloin liike ei sammu eikä karkaa ja nuppeja riittää kaksi; lähtö normalisoidaan hitaalla huippuseurannalla. (c) HYPER toteutettiin kahtena kytkettynä Rössler-järjestelmänä (alkuperäinen 4D-hyperkaos-Rössler karkasi helposti Characterin ääripäissä). (d) COMPARE ei laukaise envelopea, jota se itse kuuntelee (silmukkasuoja). (e) LIFE: A = populaatio kasvoi, B = väheni; kuollut, pysähtynyt tai vilkkuva ruudukko kylvetään uudelleen; solurivi näyttää ruudukon kaksi keskiriviä. (f) Drift-tyypin vaihto ristihäivyttää n. 2 s, ettei viritys hyppää. (g) Drift-paneelin nupit pienennettiin kahdelle riville, X/Y-näyttö matalammaksi. Visualisointeja (heiluri, Lorenz-kuvio) ei vielä tehty. | Kehittäjä 30.11.2026: "ei ongelmia jatka vaan" | Vanhat soundit bittitarkasti ennallaan (savutestit identtiset v3:n kanssa); v3-projektien LFO-/envelope-moodit muunnetaan. Morph-kirjanmerkit, jotka on tallennettu v3:ssa, palauttavat moodit oletukseen (kirjanmerkit tehty vasta 30.11.). |
| M-62 | 30.11.2026 | **v4 build 3 toteutettu: mikseri ja efektit.** (1) **Yhteinen kirjasto alimoduuliksi** `lib/kirjasto` (`s2000591/kirjasto`, header-only; CMake `target_include_directories`, CI `submodules: true`). Paikallisesti: `git submodule update --init`. (2) Kirjastoon uusi `RadioFx.h`: **EME, WHISTLER, SSB, AGC, LINK, SFERICS, JAMMER, DFS, DEMUX** ja efektipaikka `RxSlot` (I-123; testit ja näytteet kirjastossa). (3) **Kaksi RX-paikkaa** MIXER-sivulla: Type (OFF + 9 efektiä), Mix, A, B; A:n ja B:n nimet efektin mukaan; RX 1 A ja RX 2 A MOD-kohteina (60–61). DEMUXin osoite = Gate A, Gate B ja rekisterin bitti (REG BIT); SSB:n huojunta seuraa Driftiä. (4) **Pan ja M / S** jokaiselle oskillaattorille (MIXER). Toteutuksessa tehdyt ratkaisut: (a) **efektit gaten jälkeen** (moottori → miksaus → Tuner → voimakkuus → MIDI-gate → RX 1 → RX 2 → turvaketju), ei ennen voimakkuutta kuten I-106:ssa luonnosteltiin: muuten gate katkaisisi EME-kaiun ja muut hännät nuotin päättyessä. Turvaketju on edelleen viimeisenä. (b) Pan toteutettiin balanssina L- ja R-moottorin oskillaattoritasoissa (keskellä täsmälleen 1 → vanhat soundit ennallaan); logiikka ja DAC pysyvät keskellä. (c) Oskillaattorien M / S eivät tallennu (kuten muutkin M / S). (d) OFF-paikka ei koske signaaliin. (e) Kanavakohtainen käsittely ennen miksausta (I-106:n alkuosa) jäi tekemättä. | Kehittäjä 30.11.2026: 2 RX-paikkaa, efektit kirjastoon ("laita noita efektejä myös tonne kirjastoon"), "jatka vaan" | Vanhat soundit bittitarkasti ennallaan. MOD-kohdelistassa jäljellä 2 vapaata paikkaa (62–63). |
| M-63 | 30.11.2026 | **v4 build 4 toteutettu: PLL-radiovirittin Tunerin tilana** (v4-ideat kohta 7). Uusi parametri **Tuner Type** SVF / PLL (painike Tuner-paneelin otsikossa; MOD-kohde TUNER TYPE, 62). PLL-tilassa nupit: **Tune** (= Freq, virityskohta), **Capture** (= Reso: kapea ja vakaa → leveä, nopea ja luistava), **Output** (= Mode: asema → heterodyni → lukittu oskillaattori), Drift kuten ennen. Toteutus kirjastoon (`kfx::PllTuner`, `RadioFx.h`, kirjaston `pll::Pll`): esivalinta (kaistanpäästö) → komparaattori hystereesillä → PLL; ilman asemaa PLL palaa hitaasti virityskohtaan. Tilan vaihto ristihäivyttää n. 30 ms; SVF-tilassa PLL:ää ei lasketa (vanhat soundit bittitarkasti ennallaan). Lukittuna PLL:n taajuus huojuu muutaman hertsin (silmukan luonne, "ulisee"). | Kehittäjä 30.11.2026: PLL Tunerin tilaksi | MOD-kohdelistassa 1 vapaa paikka (63). v4:n buildit 1–4 tehty. |
| M-64 | 17.12.2026 | **Julkaistava versio on v4** (kehittäjä: "v4 julkaistaan"; IDEAT I-125). Julkinen ilmaisversio tehdään `v4`-haarasta; ennen julkaisua asettelun hionta (mm. I-124 global PW -nupin näkyvyys). Korvaa aiemmat julkaisusuunnitelmat v1:stä (M-35) ja v2-betasta (I-095). |
| M-65 | 25.12.2026 | **KEYS, valinnainen neljän äänen vastaanotin** (I-126). Kehittäjä pyysi selvittämään, miten radiosta saisi soitettavan instrumentin. Sävelen vaihtaminen säilyttää lähettimen nykyisen virityksen ja kellot. Kokeilu vain haarassa `kokeilu/keys-vastaanottimet`. GATE, DRONE ja v4:n julkaisuvalinta M-64 säilyvät. |
| M-66 | 28.12.2026 | **Uusin versio on päähaarassa.** Kehittäjä pyysi, että viimeisimmät versiot ovat päähaarassa. `main` = versio 4 ja sen päällä KEYS (M-65), joka on vanhoissa preseteissä pois päältä. Entinen `main` (versio 2) jäi haaraan `v2`. Haara `v4` jäi tilaan ennen KEYSiä. Julkaisu (M-64) tehdään jatkossa `main`-haarasta. Korvaa M-35:n ja M-59:n haarajaon. |
| M-67 | 1.1.2027 | **v4.0.1: uudempi, kevyempi kirjasto.** Kehittäjä pyysi viemään kirjaston optimoinnit kaikkiin plugineihin. Raskaimpien presettien kuorma laski noin kolmanneksen (esim. Waking Up 5,8 → 3,4 % yhdestä ytimestä, pilvikone). | 66 presettiä ja asetusta renderöityi bitilleen samana kuin v4.0.0. Ei kokeiltu DAWissa. Mittaukset: kirjaston `docs/Kuorma.md`. |
| M-68 | 2.1.2027 | **v4.1.0: käyttöliittymän uusi asettelu** (haara `kehitys/ui-v4.1`, ei vielä mainissa). Viisi yhtä leveää saraketta: kaikkien rivien reunat osuvat samoihin kohtiin, oikea sarake = ulostulo ja soitto, kaksi alinta riviä = modulaatio, MORPH korkeana. Nuppien arvot ja nimet samalla viivalla. Välilehdet alleviivattuina erotuksena kytkimistä; piste = piilossa olevalla välilehdellä on jotain päällä. Ryhmien tunnusvärit, teemat (I-012), Width CONTROLissa (I-124), porttien tasot (I-107), NUDGE ja lukot (I-120), alaotsikot (I-109), MOD-lähteet ja -kohteet ruudukkona (I-101, I-127). | Kehittäjä 2.1.2027: "Voit tehdä samalla käyttiksen paneelien uudelleenasettelu, nyt se ei oikein ole kovin kaunis" | 66 presetin ääni bitilleen sama kuin v4.0.1. Uudet parametrit lisätty loppuun omaan ryhmäänsä. Ei kokeiltu DAWissa. |
| M-69 | 2.1.2027 | **v4.2.0: 100 uutta presettiä, elävä FLOW, oskilloskooppi pois** (haara `kehitys/ui-v4.1`). Presetit ryhmissä (Originals 66 + Atmospheres, Drones, Engines and Noise, Keys, Melodic, Morph, Rhythms, Signals). Kehitysversiossa DELETE-nappi (I-128). FLOW (I-017), porttien totuustaulut (I-047), taajuuskaistat (I-024). Skooppi poistettu (I-129). | Kehittäjä 2.1.2027: "Tee noin 100 presettiä jotka käyttävät mahdollisimman paljon eri ominaisuuksia" | Vanhojen 66 presetin numerot ja ääni ennallaan. Uudet on tasattu mittaamalla, ei kuuntelemalla. |

## Kehitystyökalu: TUNE-välilehti (vain kehitysversiossa)
**Pois v1:stä (21.11.2026, M-32, I-065).** Osio jää viitteeksi, jos selkeä tarve ilmenee.

Reaaliaikainen työkalu parametrialueiden virittämiseen korvalla – ei uudelleenkääntämistä jokaisen alueen muutoksen jälkeen. Näkyy vain kehitysbuildissa (kääntäjäasetus), julkaisussa piilotettu. Toimii Standalonessa ja FL:n sisällä.

**Parametrilista**
- Jokaisella rivillä: parametrin nimi, nykyinen todellinen arvo yksikköineen, muokattavat min / max / keskiarvo (käyrä) / oletus.
- Alueen palkki, jossa merkinnät näkyvät: **vihreät = sweet**, **punaiset = bad**.
- **"Set min here" / "Set max here":** nuppia kierretään, kuunnellaan, ja raja asetetaan nykyiseen kohtaan.
- Muutokset kuuluvat heti (alueet omassa taulukossa, DAW näkee vain 0–1).

**Merkinnät – parametrikohtaiset ja globaalit (haarukointi)**
- **Parametrikohtainen Mark sweet / Mark bad:** tallentaa valitun parametrin arvon hyväksi tai huonoksi. Tallentaa samalla taustalle koko pluginin tilan (snapshot), koska kaaoksessa parametrin hyvä alue riippuu muista asetuksista.
- **Globaali Mark sweet / Mark bad:** tallentaa koko tilan (kaikki parametrit) hyväksi tai huonoksi kokonaisuudeksi + vapaaehtoinen lyhyt nimi/muistiinpano.
- **Haarukointi:** "Suggest range" ehdottaa parametrille aluetta: min/max sweet-merkintöjen ympärille ilman että raja ulottuu bad-merkintöihin; keskiarvo (käyrän keskikohta) sweet-merkintöjen mediaaniin → nupin keskialue osuu hyvään kohtaan.
- **Recall:** tallennetun tilan voi palauttaa → A/B-vertailu ja paluu hyvään kohtaan.
- Merkintä myös **pikanäppäimillä** (esim. S = sweet, B = bad, Shift = globaali), jotta merkitseminen onnistuu kesken soiton.

**Tallennus ja analyysi (Claude analysoi JSON-datan)**
- Kaikki tallentuu JSON-tiedostoon (alueet + merkinnät + snapshotit).
- Claude (Claude Code tai chat) analysoi merkinnät:
  - **Parametrikohtaiset alueet:** min/max sweet-merkintöjen ympäriltä bad-alueita välttäen, keskikohta sweet-mediaaniin, oletus tihentymään, käyrä merkintöjen jakauman mukaan.
  - **Ratkaisevat parametrit:** sweet- vs bad-tilojen vertailu parametreittain (esim. päätöspuu / logistinen regressio) → sääntöjä kuten "kaaos > 70 % JA syvyys 3→4 > 50 % → aina bad".
  - **Riippuvuudet:** parametrien yhteisvaikutukset globaaleista merkinnöistä → ehdotukset sisäisiksi turvarajoiksi (esim. syvyyden maksimin rajaus korkealla kaaoksella).
  - **Tuotos:** valmis parametritaulukko + luottamusarvio per rivi + lista parametreista, jotka tarvitsevat lisää merkintöjä. Claude kirjoittaa arvot koodin parametritaulukkoon.
- Käytäntö: muutama kymmenen globaalia merkintää riittää hyvään alkuun; bad-merkinnät yhtä arvokkaita kuin sweet. Iteroidaan: ehdotus → uusi kuuntelukierros → tarkennus (2–3 kierrosta).
- Globaalit sweet-tilat → **presettiehdokkaita**.
- Opitut hyvät alueet → **Randomize-painikkeen** (v2) "järkevät alueet" (arpoo vain sweet-alueilla, välttää bad-alueet).
- Julkaisua varten taulukko jäädytetään ja TUNE-välilehti jätetään pois.

**Viritysmuistiinpanot (korvakuuntelu ennen TUNE-työkalua)**
- 20.11.2026, pikatesti vaiheen 4b jälkeen (6 osc + FM-ketju): oskillaattorien taajuusalueilla (HI 20 Hz – 5 kHz, LO 0,05–50 Hz) ja FM-syvyyksillä (0–4 oktaavia, keskiasento 1 okt) **ei havaittu suurempia käyttökelvottomia alueita**. Soundi kuulosti jo tässä vaiheessa avaruudelta ja radiokohinalta. Tarkempi haarukointi TUNE-työkalulla myöhemmin.
- 20.11.2026, kaaos-makron jälkeen: soundi kuulostaa yllättävän **"hienostuneelta"** – todennäköisesti PolyBLEP-kanttien ansiosta (nykyinen tila = käytännössä CLEAN). **Sekä anti-aliasoitu (CLEAN) että raaka, laskostuva (RAW) soundi on syytä säilyttää** → CLEAN/RAW-kytkin (vaihe 9) tärkeä; RAW = naiivi kantti ilman PolyBLEPiä. Kokeillaan, kumpi on oletus.
- 20.11.2026, pikatesti kaaos-makron kanssa: **paras soundi, kun Osc 6 > 200 Hz** (kuuntelukohta = osc 6). **Chaos yli 100 %** tekee soundista selvästi kohinaisemman ja paremman. Selvästi käyttökelvottomia alueita ei edelleenkään löytynyt. → Testipreseteissä Osc 6 > 200 Hz ja Chaos n. 120–180 %. Harkittava: Chaos-alueen laajennus yli 200 %:n tai keskikohdan siirto (oletus pysyy maltillisena turvallisuussyistä).
- 20.11.2026: **Osc 6 Freq vaikuttaa soundiin eniten** (se on sekä ketjun viimeinen kantoaalto että ainoa kuuntelukohta → käytännössä soittimen viritysnuppi). Yleisviritys ja TAP (ALL) muuttavat tätä.
- 20.11.2026: **äänentaso pysyy hallinnassa kaikilla parametreilla** (kantti on aina ±1, FM muuttaa vain taajuutta). Tilanne muuttuu, kun tulevat ALL-summaus, logiikka ja takaisinkytkennät → limitteri todella töihin. Testattu lähinnä **Range = HI**; **LO-alue on vielä suurelta osin testaamatta**.
- 20.11.2026, **lievä, harva rakeinen rätinä – epävarma: sweet vai bad?** (`graphs/osc6_70-500hz_slight_crackle_unsure_if_good_or_bad.filtergraph`, Radio Squeal -pohja, Osc 6 n. 70–500 Hz, Depth 5>6 = 4 okt, Chaos 78 %). Todennäköinen syy: suurella FM-syvyydellä osc 6 hyppii n. 50 Hz ↔ 4 kHz osc 5:n tahdissa (~180 krt/s), ja matalassa tilassa reunat osuvat epäsäännöllisesti → harvaa rätinää. Ei katsota virheeksi. Limitteri ei vaikuta siihen (taso vain n. −24 dBFS; rätinä on ajoitusta, ei tasoa). Myöhemmin: vertailu CLEAN/RAW-tilassa (PolyBLEP voi jäädä vajaaksi, kun taajuus hyppää kesken korjauksen), Tuner-filtteri kesyttää tarvittaessa, TUNE-työkalulla Mark sweet / bad. **Idea, jos rätinä alkaa häiritä:** CLEAN-tilassa modulaattorin signaali pehmennetään hieman (n. 0,1–1 ms) ennen FM-tuloa → taajuus liukuu hyppyjen yli ja rätinä vaimenee jo lähteellä; RAW jättää hypyt raaoiksi (ks. vaihe 9 ja Päätökset → Aliasointi). Ensin kokeillaan Tuner-filtteriä. Sama lievä napsunta kuuluu myös **Radio Squeal** -presetissä (Depth 5>6 = 4 okt) – "normaalin rajoissa"; julkaisupresetissä harkitaan maltillisempaa syvyyttä (n. 2–3 okt).
- 20.11.2026: **Tune toimii hyvin** ja muuttaa ääntä hyvällä tavalla; **alue ±24 puolisävelaskelta alustavasti sopiva**.
- 20.11.2026: **Tunen yleinen sweet spot DRONE-tilassa n. −7 puolisävelaskelta** (toistui useissa kokeiluissa, esim. graafit sweet_modulating_lofi_noise −6,7 st, sweet_noise_with_overtones −8 st). Harkittava: Tune-nupin keskikohdan/oletuksen siirto lähemmäs −7:ää TUNE-vaiheessa (INIT pysyy kuitenkin neutraalina 0:ssa, ellei toisin päätetä).
- 20.11.2026, **yleishavainto vaiheen 5a jälkeen:** ääni on parempi kuin uskallettiin odottaa jo tässä vaiheessa, eikä hienosäätöä ole juurikaan tarvittu. Selvästi käyttökelvottomia alueita ei ole löytynyt millään tähänastisella parametrilla.
- 20.11.2026, **rekisteri/DAC (vaihe 5b):** DAC kuuluu, mutta vain tietyillä asetuksilla. (1) **Clock = Data samasta oskillaattorista** → uusi bitti aina 1 (rekisteri jumittuu). (2) **Slew** yli n. 5 ms tasoittaa nopealla kellolla kaiken → DC-esto poistaa → hiljaisuus (`graphs/dac_part_silent.filtergraph`); äänenä hyödyllinen alue n. 0–5 ms, 0–500 ms on mitoitettu modulaatiokäyttöön → tihennys alapäähän harkittava. (3) **Loop vaikuttaa liian vähän:** XOR-kierrätys satunnaiseen dataan pysyy satunnaisena → ehdotettu Turing Machine -tyylistä Loopia (100 % = kuvio lukittuu ja toistuu). (4) DAC on vain 1/3 logiikkasignaalista → oma DAC-taso harkittava. Testivinkki: portit hiljaiseksi asettamalla molemmat XNOR samalla tulolla (aina 1 → DC-esto poistaa).
- 20.11.2026, **DAC hitaalla kellolla = pelkkää rytmistä napsuntaa** (`graphs/dac_slow_clock_only_clicks.filtergraph`: kello OSC 1 LO 4,2 Hz, Loop 100 %, Slew 0). Odotettua: hitaasti kellotettu DAC on porrastettu tasajännite, josta kuuluu vain hyppyhetki (DC-esto poistaa tasot). Ääninä DAC toimii nopealla kellolla (HI, n. 200–800 Hz: lukittu kuvio = sävel, Loopin lasku → bittikohina). **Hidas DAC on ohjaussignaali** → todellinen käyttö vaiheessa 6 (Trace-lähteenä FM-tuloon = kaoottinen porrastettu "sekvensseri"). Graafi = vaiheen 6 testitilanne.
- 20.11.2026, **DAC nopealla kellolla (Osc 1 HI n. 300 Hz), Loop-kuuntelu:** 100 % = "pärisevä", piikikäs aaltomuoto (lukittu kuvio; esim. yksi 1-bitti kiertää → DAC 1, 2, 4 … 128 = eksponentiaalinen porrasnousu + romahdus, toistuu kellotaajuus/8 ≈ 37 Hz); 50 % = rytmistä kohinaa + vähän rengasmodulaatiota; 0 % = onttoa rengasmodulaatiomaista kujellusta. Loop toimii nyt selvästi kuultavasti.
- 20.11.2026, **rekisterin sweet spot = 90-luvun modeemiääni** (kehittäjä): sopivassa kohdassa rekisteri/DAC tuottaa hienoa, vaihtuvaa "90-luvun modeemin" ääntä (`graphs/nice_cyclic_modem_sound.filtergraph` → preset *Dial-Up Modem*): pelkkä DAC (Osc/Logic 0 %, DAC 100 %), kello OSC 4 (4,8 kHz), data OSC 3 (787 Hz), Loop 0 %, voimakas Feedback A (≈ 3 okt) ja Chaos 149 %. Hyvä esimerkki HOW-IT-WORKS:n rekisteriosioon ("mikä on rekisterin pointti").
- 20.11.2026, **yleishavainto vaiheen 9 alussa** (kehittäjä): "tällä syntikalla on jo todella kiva leikkiä" – siihen voisi uppoutua tunneiksi jo nyt. **Varsinaisia selviä bad spotteja ei ole** → todennäköisesti päästään huomattavasti oletettua vähemmällä virittämisellä (TUNE-vaiheen laajuus voi pienentyä).
- 20.11.2026, **rekisterin/DAC:n hiljaiset alueet** (kehittäjä): sopimattomilla Clock/Data-yhdistelmillä juuri mitään ei kuulu (selitys ja ehdotus: `IDEAT.md` I-023).
- 20.11.2026: **geneerinen editori alkaa käydä riittämättömäksi** (~37 parametria pitkänä listana); visuaalisempi ja selkeämpi käyttöliittymä alkaa olla tarpeen. Jatketaan geneerisellä vielä hetki; harkittava kevyttä väliaikaista ryhmiteltyä editoria ennen vaihetta 10.
- 21.11.2026, **rätinää, jota voisi suodattaa** (kehittäjä, `presets/some_crackle_can_it_be_filtered.avr`; tiedostonimi alun perin suomeksi "vähän rätinää, voiko filtteröidä"): DRONE, Chaos 124 %, Osc 0 %, Logic 48 %, DAC 100 %, FB B 3,0 okt, rekisteri Clock OSC 3 / Data OSC 1. Testitapaus vaiheen 10 Tuner-filtterille. Samasta tilanteesta muut tallennukset: `funny_chip_arpeggios.avr`, `broken_robot_arpeggio.avr`, `quiet_space_instrument_chirps.avr`.
- 21.11.2026, **porttien napsunta korjaantui CLEAN-tilalla kokonaan** (`gate_b_soloed_snapping_noise_how_to_get_rid_of.avr`, I-067) – kehittäjä: tooltipiin maininta, että CLEANia kannattaa kokeilla napsuntaan (I-069).
- 21.11.2026, **`no_sound_really_just_pops`: Tuner leikkaa → nyt erittäin voimakas basso** – kapea BP n. 58 Hz:ssä, Reso n. 50 %, BP-tasonkorjaus +6 dB (I-068 näyttää CUT-lukeman). Avoin: pitäisikö matalien taajuuksien BP-korostusta hillitä (esim. tasonkorjaus pienemmäksi matalilla Freq-arvoilla tai resonanssin mukaan)? Käsitellään filtterin jatkohienosäädössä.
- 21.11.2026, **`ufo_rock_crushing_plant`: iso tasoero CLEAN/RAW** – syy oli saman päivän CLEAN-pehmennys (kiinteä 1,5 ms ≈ 100 Hz:n alipäästö hiljensi audiotaajuiset portit ja DAC:n). Korjattu mukautuvaksi (10 % muutosten välisestä ajasta, enintään 1,5 ms); kuuntelu kesken.
- 21.11.2026, **`register_doesnt_contribute_anything_meaningful_here`: rekisteri tekee matalia bassopurskahduksia** (kehittäjä: "en tiedä onko ongelma"). Syy (Claude Code): Clock = OSC 2 (HI, satoja Hz), Data = OSC 3 (LO, n. 0,15 Hz), Loop 78 %. Data vaihtuu vain muutaman sekunnin välein; Loop kierrättää kuviota, joka toistuu 8 kellon välein (≈ kello / 8, kymmeniä Hz = basso) ja asettuu vähitellen kaikki-0/kaikki-1-tilaan (hiljaisuus) → purske aina datan vaihtuessa. Toimii suunnitellusti (Turing Machine -tyyli), ei vika. Rekisteri tuottaa enemmän, kun Data on nopeampi tai Loop pienempi.
- 22.11.2026, **rekisteri Clock/Data Div + Length (I-081, I-083): "dac on nyt paljon parempi"** (kehittäjä). Havainto: **käyttökelpoisempaa DAC-ääntä on helpompi saada, kun Tune on yli n. +10 st.** Todennäköinen syy (Claude Code): Tune nostaa myös kello-oskillaattoria → rekisteri askeltaa nopeammin ja lyhyt Length-kuvio toistuu kuultavalla sävelkorkeudella (kello / Length) bassopurskeiden sijaan; Clock Div antaa tässä varaa hidastaa takaisin. Harkittava presetteihin / TUNE-vaiheeseen.
- 22.11.2026, **rekisterin sävy tulee ehkä paremmin esille, kun Global FM (Chaos) on 0** (kehittäjä). Selitys (Claude Code): ilman FM:ää kello- ja dataoskillaattori pysyvät vakaalla taajuudella → rekisterin kuvio toistuu tasaisesti ja kuuluu sävelenä; FM:n kanssa kellon tahti heiluu ja kuvio sotkeutuu kohinaksi.
- 22.11.2026, **RESET ei käytännössä tee paljoa monessa presetissä** (kehittäjä). Todennäköinen syy (Claude Code): takaisinkytkentä ja FM-ketju hajottavat vaihesuhteet nopeasti, ja kun oskillaattorit ovat eri taajuuksilla, nollattu vaihe kuuluu vain hetken. Kuuluu parhaiten hitailla (LO) oskillaattoreilla ja vähäisellä kaaoksella.
- 22.11.2026, **stereo (Spread + Coupling, M-43): "hieno efekti"**; MONO-kytkimellä ei korvakuulolla havaittu selkeitä ongelmia (vaiheiden kumoutumista) (kehittäjä).
- 22.11.2026, **difference rectifier (DIFF, M-44): "kuulostaa oikein hyvältä"** (kehittäjä).
- 22.11.2026, **FLEX = AUTOMATA: "toimii hyvin"** (kehittäjä).
- 22.11.2026, **`presets/multiple_alien_alerts3.avr` "on kyllä hieno preset varsinkin jos triggeröi 2. envelopen manuaalisesti"** (kehittäjä) → vahva ehdokas sisäänrakennetuksi presetiksi (I-096); hyvä esimerkki ENV 2:n käsilaukaisusta (TRIG / D0) GUIDEen.

## Arkkitehtuuri (signaalivirta)
(Vuokaavio Design-kankaalla.)
1. **Drift** (Sloth-tyyppinen hidas kaaos) → liikuttaa viritystä, Trace/Path-skannausnuppeja ja filtterin taajuutta
2. **6 kanttioskillaattoria** kiinteässä ketjussa 1→2→3→4→5→6 (FM)
3. **Logiikkalohko**: portti A, portti B, 8-bittinen siirtorekisteri → DAC
4. **Lähtömiksaus** (osc + logiikka, difference rectifier -tyyppinen epälineaarinen miksaus) → **filtteri** → voimakkuus → **MIDI-gate** → turvaketju (NaN-vahti, DC-esto, limitteri, leikkuri) → ääni ulos
5. **Trace A / B** (lähde-skannaus, 9 asentoa: osc 1–6, A, B, DAC) → **Path A / B** (kohde-skannaus: osc 1–6 FM-tulot) → takaisinkytkentä oskillaattoreihin. Skannaus interpoloi vain **valittujen** lähteiden/kohteiden välillä (ks. alla).
6. Oskillaattorit syöttävät myös Tracea ja lähtömiksausta **TAP-skannauksen** kautta (ks. alla).

**TAP – mistä ketjua kuunnellaan (päätetty 19.11.2026):**
- Yksi skannausnuppi Output-osiossa (oskillaattoritason vieressä): asennot osc 1 … osc 6 + ALL (kaikki summattuna); asentojen välillä pehmeä interpolointi → kuuntelukohdan liikuttaminen on soittamista.
- Oletus osc 6 (ketjun loppu = klassinen FM-asetelma: osc 1–5 modulaattoreina).
- Kuten Trace/Path: LEDeistä voi valita, mitkä oskillaattorit kuuluvat skannaukseen.
- ALL-asennossa oskillaattorien MUTE ratkaisee, mitkä summataan.
- Mod-kohde (TAP-asentoa voi moduloida).
- Logiikan lähtö tulee miksaukseen aina erikseen (Logic-taso).

Modulaatiotyyppi: FM. **PWM sallittu** (25.11.2026, M-53, I-117: globaali PW-säädin); hard sync edelleen pois, oskillaattorikohtainen sync ideana I-121 (päätös auki).

## Automaatiojako – mitä automatisoidaan (päätetty 19.11.2026, käyttäjän huomio)
Kaikkea ei tarvitse automatisoida. Sääntö: **automatisoitava, jos sitä haluaisi muuttaa kesken kappaleen.** Muut ovat asetuksia, jotka tallennetaan pluginin tilaan (projekti + preset) mutta eivät näy DAWin automaatiolistassa → lista pysyy lyhyempänä ja selkeämpänä.
- **Automatisoitavat (soitettavat):** kaikki äänen nupit (oskillaattorit, syvyydet, kaaos, feedback, logiikan Morph, Tuner, TAP, tasot), modulaattorien nupit ja Amountit, mod-paikkojen Amount ja Smooth, Mode-valitsimet (ristiinhäivytyksellä), feedbackin skannaus-LEDit, MUTE/FREEZE, Morph X/Y, GATE/DRONE, Attack/Release.
- **Asetukset (tila, ei automaatiota):** laukaisualueen paikka, velocity on/off -valinnat, Bounce Retrig-tila, Trig width, Arc shape, Limit/Fold/Wrap, siemen, skoopin asetukset, tooltipit/help, käyttöliittymän skaalaus ja teema, CLEAN/RAW (mahdollisesti), reset-ryhmien valinnat.
- **Rajatapaukset, päätetään toteutuksessa:** mod-paikkojen From/To-valinnat ja porttien tulo-/tyyppivalinnat (porrastettuja; automaatio voi olla kiinnostavaa mutta tuottaa hyppyjä).
- Toteutus: asetukset tallennetaan omana osanaan pluginin tilaan (ei JUCE-parametreina) → eivät näy DAWin listassa lainkaan. Yhteensopivuussääntö koskee myös niitä (tilan versionumero).

## Takaisinkytkentä A/B – valittavat skannausjoukot (käyttäjän idea)
- Trace- ja Path-rivien LEDejä klikkaamalla valitaan, mitkä lähteet (osc 1–6, A, B, DAC) ja kohteet (osc 1–6) kuuluvat skannaukseen. Source/Dest-nuppi interpoloi **vain valittujen** välillä järjestyksessä.
- Visuaalisesti: mukana oleva LED = meripihkareunus + täyttö skannauksen mukaan; ohitettu LED = ontto harmaa rengas. (Mockupissa kokeiltavissa: Feedback B:ssä valmiina osajoukko.)
- Vähintään yksi lähde ja yksi kohde pysyy aina valittuna; yhdellä valinnalla nuppi ei liikuta mitään (kiinteä reititys).
- Tallennus ja automaatio: jokainen LED on oma on/off-parametri (automatisoitava, tallentuu presettiin). Valintoja vaihdettaessa skannauskohta siirtyy pehmeästi (ei hyppyä).
- Tämä tekee Trace/Pathista käytännössä "valitse omat pysäkit ja liu'u niiden välillä" -reitittimen ilman matriisia. **Päätetty: v1** (toteutus on kevyt).

## MIDI-gate ja nuottien jako (v1)
**Nuottien jako (päätetty; päivitetty: kaksi laukaisuoktaavia – resetit ovat käyttäjälle äärimmäisen tärkeitä):**
- **Laukaisuoktaavit = kaksi alinta oktaavia** (MIDI-nuotit 0–23, FL Studiossa C0–B1, Cubasessa oletuksena C-2–B-1). Nämä nuotit **eivät avaa gatea**; v1:ssä ne eivät vielä tee mitään (paitsi mahdollisesti osc reset), v2:sta alkaen kartta alla.
- **Kaikki muut nuotit (MIDI 24 →) avaavat gaten.** Sävelkorkeus ei aluksi vaikuta ääneen.

**Laukaisunuottien kartta (ehdotus, kiinteä; "learn" mahdollisesti myöhemmin)**
- **Oktaavi 0 (C0–B0) – laukaisut:** C0 = Env 1 · D0 = Env 2 · E0 = FLEX · F0 = osc reset kaikki · ~~F#0 = osc reset 1–3 · G0 = osc reset 4–6~~ (poistettu, M-42; F#0 ja G0 vapaita) · G#0 = rekisterin reset (tunnettu bittikuvio) · A0 = feedbackin tilan reset · B0 = **täysi reset** (oskillaattorit + rekisteri + LFOt + siemen → täsmälleen toistettava isku)
- **Oktaavi 1 (C1–B1) – modulaattorien resetit:** C1 = LFO 1 reset · C#1 = LFO 2 reset · D1 = FLEX reset · D#1 = drift reset · E1 = kaikki modulaattorit reset · F1–B1 varalla (esim. myöhemmin snapshotin valinta A–D: F1, G1, A1, B1)
- Mustat ja valkoiset koskettimet käytössä loogisesti: valkoiset = pääasiat, mustat = muunnelmat.
- GUIDE-välilehdellä kuva koskettimistosta, jossa kartta näkyy; LED välähtää paneelissa, kun nuotti osuu.
- Myöhemmin (ei heti): gate-nuottien korkeus voi siirtää **kokonaisviritystä** (vrt. yleisviritys-nuppi), esim. suhteessa johonkin perusnuottiin; päälle/pois-kytkin.
- **Laukaisualueen paikka käyttäjän valittavissa (päätetty 19.11.2026, käyttäjän toive; v2, kun laukaisut tulevat käyttöön):** SETUP-välilehdellä valitaan, mistä oktaavista kahden oktaavin laukaisualue alkaa (oletus C0; esim. C2 tai C3, jotta laukaisut ovat mukavasti tavallisen koskettimiston keskellä soittajan vasemman käden alla). Kartta siirtyy mukana (C = Env 1 jne. suhteessa alueen alkuun).
  - Kaikki laukaisualueen ulkopuoliset nuotit (sekä ala- että yläpuolella) avaavat gaten.
  - Asetus tallentuu projektiin ja presettiin; ei automatisoitava (ettei alue siirry kesken soiton).
  - Koskettimistokuva GUIDE-välilehdellä ja pieni merkintä MIDI-osiossa näyttävät valitun alueen (esim. "TRIG C2–B3").

**Gate:**
- **GATE** (oletus): ääni kuuluu vain gate-nuotin ollessa pohjassa.
- **DRONE:** ääni soi jatkuvasti (vanha käytös); laukaisuoktaavi toimii silti.
- Nupit: **Attack** (esim. 1 ms … 10 s) ja **Release** (esim. 10 ms … 30 s) → pitkä release antaa avaruusdronen häipyä luonnollisesti.
- Kaaosmoottori pyörii taustalla myös gaten ollessa kiinni → jokainen nuotti "virittyy" siihen kohtaan, missä kaaos sillä hetkellä on (kuin radion äänenvoimakkuus nostettaisiin). v2:ssa laukaisunuotilla voi lisäksi resetoida oskillaattorit → toistettava alku.
- Velocity → taso (päälle/pois, toiselle välilehdelle).
- Useampi nuotti pohjassa: gate pysyy auki kunnes viimeinen vapautuu (ei uudelleenlaukaisua legatossa).
- LED "NOTE" näyttää gaten tilan.

## Stereo (suunnittelussa, käyttäjä haluaa stereon)
**Perusajatus:** kaksi rinnakkaista äänimoottoria (L ja R), jotka jakavat kaikki parametrit; kanavien välinen ero syntyy pienistä L/R-offseteista. Moottori on kevyt, joten kaksinkertainen CPU-kuorma ei ole ongelma.

**Ongelma:** kaaos on herkkä pienille eroille ("perhosvaikutus") → kaksi lähes samanlaista kaaosmoottoria ajautuu ajan myötä täysin erilaisiksi → kanavat voivat kuulostaa kahdelta eri soittimelta, ja monosummassa voi tulla vaiheongelmia.

**Ratkaisuehdotus – "Coupling" (kytkentä):**
- Nuppi, joka vetää R-moottorin tilaa jatkuvasti kohti L:ää (esim. oskillaattorien vaiheet ja rekisterin tila sekoittuvat osittain). 100 % = käytännössä mono, 0 % = täysin vapaat kanavat. Keskiarvoilla kanavat pysyvät "saman soittimen" kahtena puolena mutta hengittävät eri tavoin.
- Sopii projektin henkeen (vrt. Paratekin "singularity", jossa yksikkö moduloi toista).
- MIDI-reset (v2) nollaa molemmat kanavat samaan tilaan → kanavat "synkronoituvat" joka resetissä.

**Stereo-panneri modulaatiolle (käyttäjän idea):**
- Yksi "stereo-panneri", joka ei pannaa ääntä vaan **modulaation määrää**: valittu parametri (esim. ketjun syvyys 3→4) saa L- ja R-kanavalla vastakkaiset offsetit: L = arvo × (1 + p × w), R = arvo × (1 − p × w).
- **p** = pannerin asento, lähteenä esim. LFO, drift, envelope tai DAC (valitsin) → modulaation painopiste liikkuu kanavalta toiselle. Modulaattorien **Y-lähdöt** (ks. X/Y-sääntö) ovat luontevia L/R-pareja: Bézier L/R, Swell-poijupari, Drift X/Y, heilurin kulmat.
- **w** = Width-nuppi, joka rajaa kuinka paljon kanavat saavat erota → pitää äänen "samana" kummallakin puolella (vastaa huoleen, ettei ääni mene liian erilaiseksi).
- Kohteen valinta: esim. ketjun syvyydet, takaisinkytkennän määrät, filtterin taajuus.
- Toimiiko käytännössä: todennäköisesti kyllä, kun Width pidetään maltillisena ja Coupling on päällä; parhaiten toimii parametreilla, jotka eivät kerrytä eroa takaisinkytkennän kautta (esim. filtterin taajuus, lähtömiksaus). Takaisinkytkentäsilmukan sisällä olevat kohteet (ketjun syvyydet) erkaannuttavat kanavia enemmän → Coupling tärkeä. Kokeillaan.
- Lisäksi tarkistettava monosumma (L+R) – kuuluuko vaiheiden kumoutumista (skoopin X/Y-tila L vs. R auttaa).

**Stereo-nupit (luonnos):** Spread (L/R-virityksen ja driftin pieni ero), Coupling, Pan-lähde, Pan-kohde, Width.

## Nuppikartta (luonnos, ~41 parametria + stereo)
**Oskillaattorit**
- 6 × taajuus
- Yleisviritys
- Alue (matala/LFO – korkea/audio)
- 5 × ketjun syvyys (1→2, 2→3, 3→4, 4→5, 5→6)
- Kaaos-makro (kerroin kaikille modulaatiosyvyyksille ja takaisinkytkentämäärille)

**Takaisinkytkentä A ja B** (kumpikin)
- Lähde (Trace-skannaus, jatkuva, interpoloi valittujen lähteiden välillä)
- Kohde (Path-skannaus, jatkuva, interpoloi valittujen kohteiden välillä)
- Määrä
- (9 + 6 on/off-valintaa skannausjoukoille, LEDeistä)

**Logiikka**
- Portti A: tulo 1 (osc 1–6), tulo 2 (osc 1–6), tyyppi (XOR, XNOR, AND, NAND, OR, NOR); (v2: Type 2 + Morph; v4: **Div** ÷1…÷16 tulolle 2)
- Portti B: sama
- Rekisteri (kiinteä 8 bittiä): kello (osc 1–6), data (osc 1–6), silmukka (oman viimeisen bitin XOR-takaisinkierrätys), slew (DAC-lähdön liukuma)

**Drift**
- Määrä
- Nopeus

**Filtteri** ("Tuner" – radion viritin) – ensimmäisessä versiossa
- Taajuus (iso nuppi, viritysasteikko)
- Resonanssi (oletus maltillinen)
- Tila: LP → BP → HP jatkuvana morphina (SVF)
- Drift-määrä filtterille (kuinka paljon drift vaeltaa viritystä)

**MIDI** (v1)
- Tila: GATE / DRONE
- Attack, Release
- (SETUP: velocity → taso, laukaisuoktaavin paikka)

**Stereo** (ks. oma osio)
- Spread, Coupling, Pan-lähde, Pan-kohde, Width

**Lähtö**
- **TAP** (kuuntelukohta ketjussa: osc 1–6 / ALL; valittavat LEDit)
- Oskillaattoritaso
- Logiikkataso
- Äänenvoimakkuus (oletus matala)
- (Limitteri ei ole säädettävä parametri; mahdollisesti LED, joka syttyy kun limitteri tekee töitä)

## Käyttöliittymä
**Tavoite: kaikki oleellinen yhdellä näytöllä.** Pikkuasiat voi siirtää toiselle välilehdelle (esim. "Setup"/"Advanced"). Kehitysversiossa lisäksi TUNE-välilehti. Paneeleja ei lisätä; v3 todennäköisesti tiivistettävä.
- Ikkunan koko: oletuskoko mahtuu 1080p-näytölle DAWin sisällä (n. 1280×800 tai pienempi); käyttöliittymä skaalattava (esim. 75 / 100 / 125 / 150 %). v2-mockup (1360×1100) oli liian korkea; **v3-mockup 1280×820** mahduttaa kaiken (myös 5 modulaattoria) kun skooppi ja morphin osiolukitukset eivät vie pääpaneelin tilaa.
- SETUP-välilehdelle: skoopin iso näkymä (ks. Oskilloskooppi), morphin osiolukitukset, LFO:n muodon hienosäätö, envelopejen laukaisun hienosäätö (laukaisunuottien kartta, velocity, käyrä), oskillaattorien reset-asetukset, limitteri-/turva-asetukset, satunnaisuuden siemen, presettien hallinta, käyttöliittymän skaalaus, v3: Limit/Fold/Wrap, Bounce-retrig, laukaisuketjujen asetukset, MIDI velocity ja laukaisuoktaavin paikka.

**Oskilloskooppi (tärkeä tälle syntikalle; päätetty)**
- **Näyttötilat:** FLOAT (leijuva ikkuna pääpaneelin päällä; siirrettävä, koon muutettava, hieman läpikuultava; sijainti ja koko muistetaan projektissa) · SETUP (iso näkymä SETUP-välilehdellä) · OFF.
- **Monikanava (käyttäjän toive):** 2–4 käyrää yhtä aikaa, kukin omalla värillään (esim. meripihka, vihreä, sininen, valkoinen); jokaiselle oma lähde, valitaan samalla "osoita ja klikkaa" -korostuksella kuin reititys. Laukaisu (trigger) käyrästä 1 → kuva pysyy paikallaan; käyrän voi piilottaa klikkaamalla sen värinappia.
- **X/Y-tila (käyttäjän toive):** valitaan lähde vaaka-akselille ja toinen pystyakselille. Esimerkkejä:
  - kaksi oskillaattoria vastakkain → Lissajous-kuviot, jotka elävät FM:n ja kaaoksen mukana
  - Drift X/Y, LFO X/Y, Swell-poijut tai (v4) heilurin kulmat → kaaosattraktorin / liikkeen "muoto" näkyviin
  - lähtö L vs. R → stereokuva ja nopea monotarkistus (vaiheen kumoutuminen näkyy).
- **Jälkihehku (phosphor):** vanhat viivat haalistuvat hitaasti kuten analogisessa fosforinäytössä → sopii teemaan ja tekee X/Y-kuvioista kauniita. Hehkun pituus säädettävissä.
- Lähteet: OUT L/R, oskillaattorit 1–6, portit A/B, DAC, drift X/Y, modulaattorit (X ja Y-lähdöt), envelopet.
- Toteutus pluginin ikkunan **sisäisenä kerroksena**, ei erillisenä Windows-ikkunana (erilliset ikkunat käyttäytyvät DAWeissa usein oudosti: jäävät taakse, katoavat).
- Skoopin asetukset eivät ole automatisoitavia parametreja (ei sotke DAWia); tallentuvat kuitenkin projektiin. Pikanäppäin avaa/sulkee.
- Data äänisäikeestä lukituksettomilla jonoilla (yksi per käyrä), piirto 30–60 fps.
- Yksinkertainen versio (yksi käyrä) jo TUNE-vaiheessa; monikanava, X/Y ja jälkihehku oman käyttöliittymän vaiheessa.

*(Vaikutusten näkyväksi tekeminen ja vihjeasetus Hints OFF/SUBTLE/FULL: idealistassa `IDEAT.md` I-023, I-024 – harkinnassa.)*

**Algoritmikuvaukset käyttäjille (`docs/HOW-IT-WORKS.md`, englanniksi, aloitettu 20.11.2026)** – pohja GUIDE-välilehdelle ja itch.io-sivulle. Osio kerrallaan, teksti näytetään kehittäjälle ennen lisäystä. Muistiinpanoja tuleviin osioihin:
- **Siirtorekisteri (kehittäjän huomio 20.11.2026):** selostettava tarkasti. Toiminta on helppo ymmärtää, mutta **pointti** ei ole itsestäänselvä – kerrottava, *miksi* rekisteri on hyödyllinen (pitkät, melkein toistuvat kuviot; Loop lukitsee/vapauttaa kuvion; hidas DAC = kaoottinen porrastettu "sekvensseri" takaisinkytkennän kautta; nopea DAC = bittimurskattu sävy/kohina). Palataan myöhemmin.
- Chaos-osio hyväksytty ja lisätty 20.11.2026 ("juuri hyvä kuvaus kaaoksesta") – **tarvitsee visuaalisen esityksen**, jotta kaikki ymmärtävät (ks. alla).
- Visualisoinnit käyttöohjeeseen: `IDEAT.md` I-025.

**Ohjeet pluginin sisällä (päätetty, käyttäjän idea) – ihmiset eivät lue readmeja eivätkä manuaaleja**
- **Pop-up-vihjeet (tooltipit):** hiiri nupin tai paneelin päällä → 1–2 rivin selitys + arvoalue. Kirjoitetaan vain ei-itsestäänselville parametreille (esim. Trace, Coupling, Chaos, Flex) ja jokaiselle paneelille. Kytkettävissä pois (yläpalkin "?"-nappi päälle/pois; tila muistetaan).
- **Help-tila:** "?"-napin pitkä painallus tai Shift → jokaisen paneelin päälle hillitty selitysruutu (miten paneeli toimii, mihin se vaikuttaa). Sama hillitty tyyli kuin reitityksen korostuksessa.
- **Ensimmäisen käynnistyksen pikaopas (valinnainen):** 3–4 askelta ("soita nuotti → kierrä Chaos → kokeile Feedbackia → tallenna snapshot"), "älä näytä uudelleen".
- **FLOW-välilehti:** signaalivirran kuva (Design-kankaan vuokaavion pohjalta). Myöhemmin mahdollisesti elävä: LEDit/viivat hehkuvat aktiivisten reittien mukaan ja laatikon klikkaus korostaa vastaavan paneelin pääsivulla.
- **GUIDE-välilehti:** lyhyt käyttöohje: pikaopas, paneelit yksi kerrallaan, MIDI-laukaisuoktaavin kartta, "reseptit" (esim. rytmiset iskut resetillä, stereoleveys Couplingilla, Bounce oskillaattorien resetiin), turvaketjun ja limitterin selitys.
- Välilehtien määrä pidetään pienenä: MAIN · SETUP · FLOW · GUIDE (+ TUNE kehitysversiossa). Vaihtoehto: FLOW ja GUIDE yhdeksi HELP-välilehdeksi alasivuineen.
- **Tekstit yhdessä tiedostossa** (esim. JSON): tooltipit, paneeliselitykset ja ohjeet → helppo muokata, ja samasta lähteestä voi tehdä itch.io-sivun ja mahdollisen PDF-ohjeen. **Ei suomennosta** (päätetty: kaikki tekstit englanniksi).
- Toteutus: tooltipit JUCEn valmiilla tooltip-tuella (kevyt); help-tila ja välilehdet oman käyttöliittymän vaiheessa.

**Nimi:** AVARUUSRADIO + pienellä perässä "(space radio)" – logossa ja itch.io-sivulla.

**Leikillisyys ja avaruusteema (selkeys ensin; ei teeskenteleviä tarroja, kaikki tarrat pysyvät selkeinä)** – ideoita, joista valitaan:
- **Käynnistys "signaalin haku":** fade-in-turvaominaisuus naamioituna radion virittymiseksi – Tuner-asteikon valo pyyhkäisee, pieni teksti "ACQUIRING SIGNAL…" → "LOCKED".
- **Konekilpi kuin vanhassa laitteessa:** "MODEL AR-1 · S/N 0001 · MADE IN FINLAND" pienellä nurkassa; versionumero kilvessä.
- **Tilarivi alalaidassa (teletype-tyyliin):** esim. "RX OK · 48.0 kHz · CHAOS 62 % · LIMIT 0.0 dB" – oikeaa tietoa, vain radiohenkisesti esitettynä.
- **Joutokäynti:** kun nuotteja ei ole soitettu hetkeen, skooppi piirtää himmeän tähtikentän tai hitaan kiertoradan; heti nuotin tullessa takaisin normaaliksi.
- **Presettien nimet:** avaruus/radio-aiheiset (esim. "Pulsar", "Ionosphere", "Dead Satellite", "Numbers at Dawn").
- **Tooltipien kuiva huumori säästeliäästi**, esim. limitterin LED: "Re-entry heat. The limiter is working; your ears are fine."
- **Harvinaiset "lähetykset"** (jo myöhemmissä ideoissa): satunnainen hiljainen piippaus tai numerosarja (päälle/pois).

**Easter egg julkaisuversioon (turhamaisuuden vuoksi ☺) – ehdokkaat:**
- **Salainen taajuus:** kun Tuner Freq säädetään tiettyyn arvoon ja Chaos nollaan, kuuluu hetkeksi "radioasema" (kohinaa + morse- tai piippauskuvio, esim. Sputnikin tyylinen piip-piip) ja tilarivi näyttää kutsumerkin.
- **Laukaisuoktaavin salakoodi:** tietty nuottisarja laukaisuoktaavissa (esim. SOS-rytmi) → piilotettu preset tai visuaalinen tervehdys skoopissa.
- **Skoopin X/Y-yllätys:** tietyillä oskillaattorisuhteilla X/Y-näkymään piirtyy pieni kuva (esim. satelliitti tai raketti) tai tekijän nimikirjaimet.
- **Logo klikattuna 7 kertaa:** About-ruutu teletype-tekstinä (tekijä, kiitokset, versio), ehkä pieni henkilökohtainen tervehdys.
- Ehdot: easter egg ei koskaan ohita turvaketjua (limitteri pysyy), ei häiritse normaalia käyttöä, eikä sitä voi laukaista vahingossa.

**Reititys: "osoita ja klikkaa" -korostus (päätetty, käyttäjän idea; mockupissa kokeiltavissa)**
- Klikataan mod-paikan (MOD 1/2) From- tai To-kenttää tai modulaattorin To-riviä → kenttä tummuu ja yläpalkkiin tulee ohje (esim. "MOD 1 · select source").
- **Lähdettä valitessa:** kelpaavat lähdemoduulit (Drift, Register/DAC, LFO 1–2, Env 1–3) saavat hillityn lämpimän sävyn, ohuen meripihkareunan ja pienen SELECT-napin; oskillaattoreista korostuvat taajuusnupit yksitellen. Modulaattoreilla, joilla on Y-lähtö, valittavana X tai Y (pieni merkintä, esim. "LFO 2 · Y").
- **Kohdetta valitessa:** kelpaavat nupit saavat himmeän meripihkarenkaan (Tuner Freq/Reso, ketjun syvyydet, feedbackin nupit, porttien Morph, rekisterin Loop/Mutate/Slew, Osc/Logic-tasot, Morph X/Y). Voimakkuus ja turva-asetukset eivät ole kohteita.
- Nykyinen valinta näkyy vahvempana renkaana/reunana; kelpaamattomat osat himmenevät hieman (ei räikeitä värejä).
- Klikkaus korostettuun tekee valinnan ja korostus poistuu; saman kentän uusi klikkaus tai Cancel peruu.
- Oikeassa pluginissa myös nupilla: From/To-nuppia kierrettäessä korostus siirtyy ehdokkaasta toiseen.
- Sama mekanismi skoopin lähteiden valintaan.
- Kun mitään ei valita, paneeli on täysin rauhallinen.
- Vastaavaa käytetään joissain plugineissa ja DAWeissa (esim. FabFilterin drag-and-drop-modulaatio himmentää käyttöliittymän ja korostaa kohteet; Abletonin MIDI Map -tila korostaa mapattavat säätimet). Klikkausvalinta ilman raahausta ja ilman matriisia on Avaruusradion oma muunnelma.

**Tyyli:** minimalistinen ja visuaalisesti selkeä. Teema: 70–80-luvun analoginen tietokone, radiohenkeä ja avaruusteemaa yksityiskohdissa. Ei teeskenteleviä tai tarkoituksella epäselviä merkintöjä.
- Tarrat **englanniksi** (ei kyrillisiä), selkeä mutta retrohenkinen fontti. Ehdokkaita (ilmaisia): Michroma (Microgramma-tyylinen, otsikoihin säästeliäästi), IBM Plex Sans / Plex Mono, Space Mono, Share Tech Mono. Ehdotus: Michroma otsikoihin + Plex Sans muuhun.
- LEDit ja muut toiminnalliset visualisoinnit. Periaate: kaikki mikä liikkuu itsestään, näkyy. Stereo: esim. L/R-LED-pari tai pieni "tasapaino"-mittari, joka näyttää pannerin asennon. MIDI: NOTE-LED sekä laukaisu-/reset-LEDit välähtävät.
- v3: jokaisella modulaattorilla pieni vihreä "skooppinäyttö", joka piirtää muodon (Bezier-käyrät L/R, Swell-aalto ja neljä poijua, Bounce-kaaret). Y-lähtö näkyy himmeämpänä toisena käyränä.
- Kaksi värivarianttia mockupeissa: tumma (grafiitti + meripihka-LEDit) ja vaalea (luonnonvalkoinen + mustat nupit + punaoranssit LEDit). Mahdollisesti molemmat teemoina.
- Porrastetuilla nupeilla oranssi/meripihkainen arvonäyttö (esim. "XOR", "OSC 3", "1/4", "2 BARS", "MIDI", "C0", v3: "BEZIER", "SWELL", "BOUNCE").
- v2: morph-/mod-vaikutus näytetään nupin ympärillä kaarena (todellinen arvo), nuppi ei itse liiku. Bipolaariset määrät (mod-määrät, envelopejen Amount): keskiasento = 0; v3-mockupissa pieni bipolaarinen palkki Target-rivillä.

**Asettelu (v3-mockup, 1280×820):**
- Ylärivi: Drift · Control · Oscillators · Tuner · MIDI (GATE/DRONE, Attack, Release, NOTE-LED) · Output
- Logiikkarivi: Gate A · Gate B · Register
- Modulaatiorivi: LFO 1 · LFO 2 (Mode) · Env 1 · Env 2 · Env 3 (Mode) – kussakin näyttö, 4 nuppia, Target + Amount
- Alarivi: Feedback A · Feedback B (klikattavat skannaus-LEDit) · Mod 1 · Mod 2 · Morph (XY + X/Y-kohteet + snapshotit + Drift→XY, Glide)
- Skooppi: leijuvana päällä tai SETUP-välilehdellä (ei vie paneelitilaa).
- Stereo-osio: paikka avoin. (Mahdollinen v4-triggerigeneraattori tarvitsee myös paikan → tiivistys.)
- Kokohierarkia: isot nupit kaaokselle, yleisviritykselle, filtterin taajuudelle ja voimakkuudelle, pienet hienosäädölle.

## Jakelu ja lisenssit
**Malli (päätetty 21.11.2026, M-27):** plugin **jaetaan ilmaiseksi** itch.io:ssa, **hinta 0 €**. Vapaaehtoinen tuki on mahdollinen: toteutetaan itch.io:n **"maksa mitä haluat" -ostona (minimihinta 0 €)**, ei "lahjoituksena".
- Tuen muodon syy: Suomen rahankeräyslain mukaan vastikkeeton rahan kerääminen yleisöltä on rahankeräystä, eikä yksityishenkilö voi saada rahankeräyslupaa. "Maksa mitä haluat" -osto on myyntiä, ei keräystä. (Ei juristin tarkistama; tarvittaessa varmistus Verohallinnolta/poliisilta.)
- Tulot ovat verotettavaa tuloa → ilmoitetaan veroilmoituksella; kulut (ohjelmistot tms.) voi vähentää.

**Alusta:**
- **itch.io (valittu):** hinta 0 €, tuki maksa mitä haluat -hintana (min 0 €), oma palvelumaksuosuus säädettävissä (myös 0 %). "Collected by itch" -tilassa itch lisää ja tilittää EU:n arvonlisäverot → ei omaa ALV-rekisteröintiä (OSS). Yhdysvaltain verolomake (W-8BEN) täytettävä.
- (Vertailu, ei käytössä) Gumroad toimisi myös (merchant of record 1.1.2025 alkaen, hoitaa verot), mutta maksu 10 % + 0,50 $ per osto syö pienistä summista paljon.
- Ko-fi-tyyppiset lahjoituspalvelut eivät sovi (rahankeräyslaki).
- **Näkyvyys:** KVR Audio -ilmoitus + linkki itch.io-sivulle; GitHub (jos avoin lähdekoodi) samalla linkillä.

**Lisenssit (sopivat maksulliseen/maksa mitä haluat -jakeluun):**
- **JUCE 8 Starter:** ilmainen, kun JUCE-tuotteiden tulot (myös lahjoitukset, sponsorointi ym.) ovat alle 20 000 $ / 12 kk. Henkilön palkkatulot eivät lasketa. Ei splash-ruutua JUCE 8:ssa. Suljettu lähdekoodi sallittu.
- **VST3 SDK:** MIT (3.8 alkaen).
- **Fontit** (Michroma, IBM Plex): OFL → saa upottaa, lisenssiteksti mukaan.
- **Moduuli-inspiraatiot:** omaa koodia, ei valmistajien nimiä tarroissa.

**Muuta:**
- Windows: allekirjoittamaton asennusohjelma laukaisee SmartScreen-varoituksen; zip-paketti, jossa .vst3-tiedosto, on yksinkertaisin. Koodin allekirjoitus maksaa, ei pakollinen.
- Ennen julkaisua: testaus muissakin DAWeissa (esim. Reaper, Bitwig demo) + pluginval, oletuspresetit, lyhyt ohje.
- Mac-versio vaatisi Macin (tai CI-palvelun) + notarisoinnin – myöhemmin, jos koskaan.

## Päätökset

### KEYS (M-65, 25.12.2026)

- Neljä kosketinta kuuntelee samaa Tunerin jälkeistä stereoparia ennen RX 1/2:ta. Lähetyksen ei tarvitse käynnistyä uudestaan koskettimesta. MIDI-kellotus ja aiemmat MOD-reitit voivat yhä muuttaa lähetystä.
- Kolme vaimennettua resonanssia seuraa perustaajuutta ja sen kahta seuraavaa osasäveltä. Pelkkä suodin voi jäädä vaille herätettä. Siksi myös vastaanottimen paikallisoskillaattori seuraa lähetyksen vaihtojännitetasoa ja kirkkautta kummassakin kanavassa. Jatkuva tasajännite vaimenee. Osasävel jätetään pois taajuudesta 0,46 × näytetaajuus alkaen.
- MIDI 24–127, tasavire, A4 = 440 Hz. Velocity säätää voimakkuutta, kaistanleveyttä ja yläsäveliä. CC64 pitää ääniä kanavittain. CC1 kasvattaa alkuperäisen lähetyksen osuutta. Nuotit 0–23 ohjaavat aiempia laukaisuja. Sama nuotti samalla kanavalla syttyy uudelleen. Täysi ryhmä luovuttaa ensin hiljaisimman vapautetun äänen, sitten vanhimman pedaalin pitämän ja lopuksi vanhimman painetun äänen. CC123 päästää kaikki äänet häntiin ja CC120 katkaisee vastaanottimet. Yhteiset RX-kaiut voivat jatkua.
- Attack ja Release ovat kosketinkohtaisia. Yhteinen voimakkuuskorjaus seuraa soivien äänten verhokäyriä, suora asema summataan vain kerran ja turvaketju pysyy viimeisenä. KEYS vaihtuu 16 ms ristihäivytyksellä. Hostille ilmoitettu häntä kattaa KEYSin Release-ajan, ei RX-kaikujen mahdollista lisäaikaa.
- Parametri `receiverMode` ja sen oma ryhmä lisätään viimeisiksi. Oletusarvo 0 palauttaa vanhan projektin alkuperäisen GATE/DRONE-valinnan, myös jos KEYS oli edellisessä presetissä päällä. Valinta tallentuu APVTS-tilaan. Tilarakenne ja pysyvät tunnisteet säilyvät.

### Aiemmat päätökset

- **Parametritaulukon toteutus (20.11.2026):** JUCE-parametrit ovat kaikki 0–1-arvoisia, ja DAW tallentaa vain 0–1-asennon. Muunnos todellisiksi arvoiksi tehdään omassa koodissa taulukon (`Source/Parameters.h`) perusteella. Käyrän muoto tulee keskiarvosta: keskiarvo puolivälissä = lineaarinen, keskiarvo = √(min·max) = täsmälleen logaritminen, muut = eksponenttikäyrä min/keskiarvo/max-pisteiden kautta. Näin TUNE-työkalu voi myöhemmin muuttaa alueita ilman uudelleenkääntämistä. Tilaan tallennetaan versionumero.
- **Parametriryhmät (20.11.2026, väliaikainen käyttöliittymäapu):** parametrit ryhmitelty (`paramGroups`, `Parameters.h`): MIDI / Gate · Oscillators · FM Chain / Chaos · Logic Gates · Register / DAC · Output. Geneerinen editori näyttää ryhmät avattavina osioina ja valintaparametrit pudotusvalikkoina; DAW (FL) ryhmittelee parametrilistan samoin. Ryhmittely ei vaikuta ID:ihin eikä tilaan, mutta muuttaa parametrien järjestystä hostin listassa → **ryhmät ja järjestys lukitaan ennen julkaisua** (kuten alueet).
- **Oskillaattorikohtainen Range (päätetty 20.11.2026):** yhteinen kytkin osoittautui rajoittavaksi (hidas kello/modulaattori ja kuuluva kantoaalto eivät onnistuneet yhtä aikaa) → jokaisella oskillaattorilla oma LO/HI-kytkin. ID `oscRange` = Osc 1 Range (historiallinen nimi), uudet `osc2Range`…`osc6Range`.
- **Vaiheen 4 toteutus (20.11.2026):** Range-kytkin aluksi yhteinen kaikille oskillaattoreille (HI 20 Hz – 5 kHz, LO 0,05–50 Hz, nupin asento säilyy; muutettu oskillaattorikohtaiseksi, ks. yllä); FM eksponentiaalinen (syvyys 0–4 oktaavia); Chaos 0–200 % (oletus 100 % = nupit sellaisinaan); Tune ±24 puolisävelaskelta; FM-syvyyksien oletus 0 (INIT = pelkkä kantti). Kuuntelukohta toistaiseksi kiinteästi osc 6 (TAP myöhemmin).
- **Vaiheen 5 toteutus (20.11.2026):** logiikka näkee oskillaattoreista etumerkin (> 0 = 1). Portit A/B: tulot OSC 1–6, tyypit XOR/XNOR/AND/NAND/OR/NOR, lähtö ±1. Rekisteri: kello-oskillaattorin nouseva reuna siirtää, uusi bitti data-oskillaattorista. **Loop = todennäköisyys** (0–100 %), että uusi bitti on rekisterin oma viimeinen bitti datan sijaan (**Turing Machine -tyyli**, muutettu 20.11.2026 alkuperäisestä XOR-kierrätyksestä, joka kuului huonosti; 100 % = kuvio lukittuu; XOR-tila mahdollinen myöhemmin SETUP-valintana; jatkuva → kelpaa mod-kohteeksi); satunnaisuus kiinteällä siemenellä (toistettava). Slew 0–500 ms (yksinapainen liukuma). Lähtö = osc 6 × Osc Level + (A + B) / 2 × Logic Level + DAC × **DAC Level** (oma taso lisätty 20.11.2026, koska DAC kuului 1/3-osuutena huonosti; Logic- ja DAC Level oletus 0 % → vanhat soundit säilyvät). Porttien reunoja ei pyöristetä (RAW-luonne; CLEAN myöhemmin).
- **Vaiheen 6 toteutus (20.11.2026):** Feedback A/B: Source (0–100 % valittujen lähteiden OSC 1–6, GATE A, GATE B, DAC yli, ristihäivytys), Dest (0–100 % valittujen oskillaattorien FM-tulojen yli, signaali jaetaan kahdelle vierekkäiselle), Amount 0–4 okt (Chaos kertoo). Takaisinkytkentä lukee edellisen näytteen lähdöt; FM-siirtymä yhteensä rajattu ±8 oktaaviin. Skannausjoukot: 9 + 6 OFF/ON-kytkintä per takaisinkytkentä (oletus kaikki ON); jokaisen lähteen ja kohteen paino pehmennetään erikseen (50 ms) → nupin liike ja valintojen muutos liukuvat ilman hyppyä. Yksi valinta = kiinteä reititys, ei valintoja = takaisinkytkentä hiljaa (oma käyttöliittymä estää myöhemmin viimeisen valinnan poiston). Nupin teksti näyttää valittujen nimet, esim. "OSC 5 > OSC 6 40%".
- **Vaihe 8, perus-käyttöliittymä tehty (20.11.2026):** v3-mockupin vaalea teema ja asettelu ilman v2/v3-osioita, 1280×600, skaalautuu 75–200 % (kuvasuhde lukittu). Yläpalkki: otsikko, presettivalikko, LIMIT-LED, välilehdet MAIN / ALL (ALL = geneerinen parametrilista). Rivit: DRIFT · CONTROL (Tune, Chaos, CLEAN/RAW) · OSCILLATORS (6 × taajuus + LO/HI, FM-syvyydet välissä) · MIDI · OUTPUT (Tap + 7 LEDiä, Osc/Logic/DAC, Volume) / GATE A · GATE B · REGISTER (+ 8 bitin LEDit) / FEEDBACK A · B (klikattavat SRC/DST-LEDit, kirkkaus = skannauskohta). Elävät LEDit äänisäikeestä lukituksettomilla atomic-muuttujilla (`UiMeters`): NOTE, Drift X/Y, rekisterin bitit, LIMIT. Testikorostus = meripihkainen kehys nupin ympärillä. Fontit vielä JUCEn oletukset (Michroma/Plex myöhemmin). Tuner-paneeli lisätään filtterin myötä. Koodi: `UiTheme.h`, `UiComponents.*`, `MainPanel.*`, `PluginEditor.*`. Kuvakaappaukset: `docs/devlog/media/2026-11-20-ui-*.png`.
- **Vaihe 9 aloitettu (20.11.2026): "kuuluuko tämä?" -himmennys (I-023).** Analyysi UI-säikeessä parametreista 15 krt/s: suoraan kuuluvat (Tap-painot × Osc Level, Logic Level → portit, DAC Level → DAC), sitten toistetaan kunnes ei muutoksia: FM-ketju (syvyys × Chaos > 0 → modulaattori vaikuttaa), kuuluvien porttien tulot, kuuluvan DAC:n Clock/Data, takaisinkytkennät (Amount × Chaos > 0 ja jokin kohde kuuluu → lähteet vaikuttavat; Driftin ulottuma ±25 % × Amount tutkitaan). Himmennys alpha 0,45 (ohjaimet toimivat), syy vihjetekstinä. Register himmenee myös, kun bitit eivät ole muuttuneet 2 s:iin (erillinen viesti, jos Clock = Data). Koodi: `MainPanel::updateAudibility`. **Driftin X/Y-näyttö (I-031):** Drift-paneeli 100 → 150 px (Control ja MIDI 140, Output 236, oskillaattorisarakkeet 58 + 32 px), X/Y-näyttö korvasi LEDit. **Driftin alkutila** siirretty attraktorin radalle (0, −9, 0,03), jotta Drift vaikuttaa täydellä laajuudella heti eikä vasta n. kolmen kierroksen jälkeen (toistettavuus säilyy).
- **Vaihe 9 jatkuu (20.11.2026): informatiivisuus.** Presettivalikko näyttää tallennetun/ladatun soundin nimen (myös tilassa, `presetName`); valikosta valittu tehdaspresetti latautuu aina. Oskillaattorien aktiivisuus-LEDit (I-036), LO-värikoodi (I-034), rekisterin kellomittari (I-039), VU-mittarit (I-038), roolimerkit + korostus osoittamalla (I-037), FM-ketjun nuolet (I-035, takaisinkytkentäkaaret vielä tekemättä). Äänisäie julkaisee `UiMeters`-rakenteessa lisäksi oskillaattorien taajuudet ja kantin tilat, rekisterin kellon reunat ja lähteiden huiput. Kuvakaappaukset `docs/devlog/media/2026-11-20-ui-9-*.png`.
- **Vaihe 9, informatiivisuuden toinen erä (21.11.2026):** arvojen muotoilu (I-042), oskillaattorien taajuudet Clock/Data- ja porttien tulonupeissa (I-040), Feedbackin DST-himmennys ja saapuvat roolimerkit (I-043), tooltipit (I-041, M-21). Slew-havainto → I-044.
- **Vaihe 9, kolmas erä (21.11.2026):** Slew suhteessa kelloon (I-044, M-22), Drift Cycle 1–15 s (M-23), MIDI-paneeli alariville (M-24), solo-painikkeet (I-045), skannausnuppien säädön aikainen korostus (I-046). Kuvakaappaus `docs/devlog/media/2026-11-21-ui-midi-bottom-row.png`.
- **Vaihe 9, neljäs erä (21.11.2026):** mute-painikkeet (I-049), oskillaattorien todellinen taajuus (I-048), LO/HI allekkain ja turhien tekstien poisto (I-050). Visuaalisuuden lisäideat (I-047) seuraavaan sessioon. Kuvakaappaus `docs/devlog/media/2026-11-21-ui-mute-lohi-stacked.png`.
- **Havainto: TUNE-työkalu tuskin tarpeen (21.11.2026, kehittäjä: "tune työkalua ei näillä näkymin varmaankaan tarvitse tehdä ollenkaan"):** parametrialueilla ei ole löytynyt juuri huonoja kohtia, joten järjestelmälliselle kartoitustyökalulle ei näytä olevan tarvetta. Lopullinen päätös vaiheessa 11 (silloin Muutoslokiin). Vaiheen 11 äänen viimeistely (rätinä, CLEAN/RAW I-026, alueet) tehdään joka tapauksessa korvakuuntelulla ja kehittäjän tallennuksilla.
- **Vaihe 10, Tuner-filtteri tehty (21.11.2026):** SVF (oma toteutus, M-25), Freq 20 Hz – 20 kHz, Reso (Q 0,5–10), Mode LP → BP → HP portaattomasti, Tuner Drift (Drift vaeltaa taajuutta ±2 oktaavia, oma määränuppi). Miksauksen jälkeen ennen voimakkuutta, gatea ja turvaketjua. Paneeli logiikkarivillä Outputin alla (M-26). Kuvakaappaus `docs/devlog/media/2026-11-21-ui-tuner.png`. Kuuntelutesti rätinätallennuksella (`some_crackle_can_it_be_filtered.avr`) vielä tekemättä. **Tarkennukset 21.11.2026:** Mode-liukuma tasatehoisena (cos/sin; lineaarinen notkahti n. 3 dB, koska SVF:n vierekkäiset lähdöt ovat 90° eri vaiheessa) ja BP-alueen tasonkorjaus +6 dB (liukuu 0 dB:iin LP:tä ja HP:tä kohti). **Filtterin jatkohienosäätö** (Freq-alue, resonanssin käyrä, korjauksen määrä) tehdään, kun filtteriä voi moduloida (v2:n mod-lähteet) – kehittäjän päätös.
- **CLEAN/RAW aikaistettu (20.11.2026, rätinän takia):** rätinä häiritsi Driftin myötä; Release-käännöksen vertailu osoitti, ettei syy ole Debug-käännöksen hitaus. Kytkin `aliasMode` (CLEAN | RAW, oletus CLEAN, Oscillators-ryhmä). CLEAN = PolyBLEP-kantit + jokaisen oskillaattorin FM-siirtymän (ketju + takaisinkytkentä) pehmennys yksinapaisella alipäästöllä n. 0,2 ms. RAW = naiivit kantit, raa'at hypyt. Ylinäytteistys ja porttien reunojen pyöristys edelleen myöhemmin. Jos CLEAN ei riitä → Tuner-filtteri aikaistetaan. **Kehittäjän havainto:** CLEAN ja RAW muuttavat soundia yllättävän paljon. Huom: ennen kytkintä soundi oli näiden välissä (PolyBLEP, ei FM-pehmennystä) – kaikki aiemmat presetit ja graafit tehtiin siinä tilassa. Vaihtoehdot: pienempi pehmennys CLEANiin tai kolmas asento (esim. CLEAN / CLASSIC / RAW).
- **Rätinän varsinainen syy löytyi (20.11.2026, kehittäjän havainto):** rätinän tiheys seurasi Osc 6 Freqiä (vaimea n. 45 Hz:stä, n. 800 Hz:stä alkaen sulautuu "säröiseksi ruskeaksi kohinaksi"). Syvä FM (Depth 5>6 = 4 okt × Chaos) painoi osc 6:n matalassa tilassa infraäänelle (esim. 200 Hz → ~23 Hz), jolloin sen reunat kuuluivat yksittäisinä naksuina. → **Taajuuden alaraja FM:n/takaisinkytkennän/Driftin jälkeen: HI-alue ≥ 20 Hz, LO-alue ≥ 0,05 Hz** (estää jäätymisen; vrt. julkaisumuistutus "pelkkää naksuntaa"). Sivuvaikutus: Tune voi laskea HI-oskillaattorin enintään 20 Hz:iin. Raja-arvoa voi hienosäätää korvalla tai siitä voi tehdä SETUP-asetuksen.
- **Rätinä 20 Hz:n alarajan jälkeen (20.11.2026):** muuttui mutta jäi; tiheys seuraa nyt modulaattorin (osc 5) taajuutta – vaimenee osc 5 n. 800 Hz:stä, lähes hiljaista 1200 Hz:ssä (Osc 6 = 184 Hz). **Depth 5>6 alle 2 oktaavia → rätinä katoaa täysin.** Johtopäätös: syvän eksponentiaalisen FM:n luontainen ilmiö kanttiaallolla (kantoaalto viettää puolet ajasta hyvin matalalla). **AVOIN, päätetään TUNE-vaiheessa ennen alueiden lukitusta** (kehittäjän päätös): vaihtoehdot (1) korkeampi alaraja 40–60 Hz, (2) epäsymmetrinen FM (alaspäin max n. 2 okt), (3) Tuner-LP pehmentää, (4) syvyyksien maksimi/käyrä niin, että rätisevä alue on nupin ääripäässä. Suositus 3 + 4. Ei teknistä kiirettä: kaikki ovat pieniä muutoksia, koodin presetit ovat todellisina arvoina. **Lisäesimerkki (20.11.2026): Dead Air** – rätinää jo Chaos > n. 20 %: osc 6 matalalla (72 Hz), modulaattori osc 5 hyvin hidas (23 Hz), Depth 5>6 = 4 okt → matala tila osuu 20 Hz:n alarajaan ja hidas modulaattori pitää sen siellä pitkään.
- **Väliaikainen editori (20.11.2026):** presettivalikko geneerisen editorin yläpuolella (`PluginEditor.*`) – JUCEn Standalonessa ei muuten voi valita presettejä. Release-käännös korjattu ja `start-standalone-release.bat` lisätty.
- **Vaiheen 7 toteutus, Drift (20.11.2026):** oma toteutus klassisesta Rösslerin kaaosjärjestelmästä (3 muuttujaa, RK4-integrointi 32 näytteen välein, NaN-/karkausvahti → alkutilaan, kiinteä alkutila = toistettava). Lähdöt X ja Y (−1…+1). Kohteet: viritys (X → osc 1/3/5, Y → osc 2/4/6 → keskinäiset suhteet vaeltavat) ja takaisinkytkentöjen skannausnupit (FB A Source ← X, FB A Dest ← Y, FB B Source ← Y, FB B Dest ← X); Tap ei liiku. Amount 100 % = ±6 puolisävelaskelta ja ±25 % skannausliikkeestä (alustavat, viritetään korvalla). Parametrit `driftAmount` (0–100 %, oletus 0) ja `driftRate` (näyttönimi "Drift Cycle": kierroksen kesto 1 s – 20 min, log, oletus 15 s). Filtteri liitetään vaiheessa 10; Drift X/Y modulaatiolähteiksi v2:ssa.
- **TAP toteutettu (20.11.2026, ennen vaihetta 7 kehittäjän pyynnöstä):** skannausnuppi `tap` (Output-ryhmä) kohtien OSC 1–6 ja ALL yli, ristihäivytys, oletus OSC 6; valintakytkimet `tapOsc1`…`tapOsc6`, `tapAll` (oletus ON); sama skannauskoodi ja painojen pehmennys kuin takaisinkytkennöissä. ALL = kaikkien kuuden summa × 1/√6 (MUTE-valinnat v2:ssa). Logiikka ja DAC tulevat miksaukseen aina erikseen omilla tasoillaan.
- **Kehitysvaiheen testipresetit (20.11.2026):** JUCE-ohjelmina (`Source/Presets.h`), osa kehittäjän AudioPluginHost-graafeista (`graphs/`). Presetin vaihto: 20 ms hiljennys + 100 ms fade-in. Tilaan tallennetaan aina kaikkien parametrien arvot (JUCE jättää muuten koskemattomat pois → oletusarvojen muutos muuttaisi vanhoja projekteja).
- **Kanttioskillaattori PolyBLEP-tekniikalla (20.11.2026):** vähentää laskostumista; raaka laskostuva kantti tulee myöhemmin CLEAN/RAW-kytkimen RAW-tilaan.
- **v1:n laajuus lukittu (19.11.2026):** v1 sisältää vain tähän mennessä v1:ksi määritellyt ominaisuudet, ellei esiinny välttämätöntä tarvetta. Uudet ideat kirjataan idealistaan (`IDEAT.md`, 20.11.2026 alkaen) ja siirretään versioon vasta päätöksen jälkeen.
- **Julkaisu:** plugin jaetaan ilmaiseksi itch.io:ssa (päätetty 21.11.2026, M-27; aiemmin "v1:tä ei välttämättä julkaista"). Keskeneräinen versio voidaan laittaa jakoon merkinnällä "early access / keskeneräinen, käytä omalla vastuulla" (itch.io:ssa tila "In development"). Turvaketju ja limitteri pysyvät silti aina päällä.
- **Automaatiojako:** vain soitettavat parametrit automatisoitavia; asetukset tallennetaan tilaan ilman automaatiota (ks. oma osio).
- **Projektien yhteensopivuus (tekninen sääntö, AI hoitaa):** pluginin tilaan tallennetaan versionumero; parametri-ID:tä ei koskaan muuteta eikä poisteta, uudet parametrit saavat oletusarvon vanhaa projektia ladattaessa → v1:llä tehdyt FL-projektit aukeavat ja kuulostavat samalta v2:ssa–v4:ssä.
- **Presetit (v1):** **INIT-perustila** (turvalliset oletukset: matala voimakkuus, maltillinen kaaos, GATE-tila) + INIT-painike (varmistuksella); tallennus hoidetaan DAWin omilla keinoilla (FL tallentaa tilan projektiin ja omaan preset-selaimeensa). Julkaisuun mahdollisesti 5–10 tehdaspresettiä JUCEn ohjelmalistana (näkyy FL:n preset-valikossa), TUNE-työkalun globaaleista sweet spoteista. Oma preset-selain kategorioineen myöhemmin, jos tarvetta.
- **Fyysiset ohjaimet (v1):** luotetaan DAWin mappaukseen (FL: säädä nuppia → Tools › Last tweaked › Link to controller → liikuta ohjaimen nuppia). Toimii kaikille automatisoitaville parametreille, joten selkeä parametrilista riittää. Pluginin oma MIDI learn harkitaan myöhemmin; modulaatiopyörä ja aftertouch ovat mod-lähteinä v2:ssa.
- Undo/redo pluginin sisällä: ei tärkeä (myöhemmin, jos tarvetta).
- C++ + JUCE, Windows; AI kirjoittaa koodin pääasiassa
- Tavoite: ilmainen plugin, jaetaan itch.io:ssa hintaan 0 €; vapaaehtoinen tuki mahdollinen ("maksa mitä haluat", min 0 €)
- Turvallinen lähtöketju (NaN-vahti, DC-esto, limitteri, leikkuri) ensimmäisestä äänestä lähtien
- **v1: MIDI-gate** – instrumentti ei soi koko ajan, vaan nuotti avaa äänen (GATE, oletus) Attack/Release-käyrällä; DRONE-tila jatkuvalle soitolle
- **Kaksi alinta oktaavia (C0–B1) = laukaisu- ja reset-nuotit**, jotka eivät avaa gatea; muut nuotit avaavat gaten. Kartta MIDI-osiossa.
- **CLASSIC-LFO:** Rate + Sync, Shape (perusmuodot), Delay (fade-in), Reset (sisäinen/ulkoinen), bipolaarinen Amount
- Gate-nuottien vaikutus kokonaisviritykseen myöhemmin (ei heti).
- **Parametrialueet yhdessä taulukossa** (DAW näkee 0–1); **TUNE-kehitystyökalu** alueiden virittämiseen korvalla ilman uudelleenkääntämistä: parametrikohtaiset ja globaalit Mark sweet / Mark bad -merkinnät, haarukointi, JSON-tallennus, **Claude analysoi datan** ja ehdottaa alueet. Alueet lukitaan ennen julkaisua.
- **Oskilloskooppi:** FLOAT (leijuva paneelin päällä) / SETUP-välilehti / OFF; **2–4 käyrää yhtä aikaa**, **X/Y-tila**, jälkihehku
- **Ohjeet pluginin sisällä:** pois kytkettävät tooltipit, help-tila paneeleille, FLOW-välilehti (signaalivirta) ja GUIDE-välilehti (käyttöohje); tekstit yhdessä tiedostossa
- **Kiinteät moduulit + vaihdettavat sisällöt** (Mode) – ei modulaarisyntikkaa, ei mod-matriisia; paneeleja ei lisätä
- **Reititys "osoita ja klikkaa" -korostuksella** (kelpaavat lähteet/kohteet korostuvat hillitysti valinnan ajaksi)
- **TAP-skannaus lähtöön:** kuuntelukohta ketjussa osc 1 … 6 / ALL (oletus osc 6), valittavat LEDit, mod-kohde
- **Feedback A/B: valittavat skannausjoukot** (LEDit klikkaamalla; skannaus interpoloi vain valittujen välillä)
- **X/Y-lähtöjen sääntö** (ks. v3 → Yhteiset periaatteet): Y vain kun se syntyy algoritmista luonnostaan, ei omia nuppeja, To-rivi käyttää X:ää, Y vain mod-paikoissa ja stereo-pannerissa (sekä skoopin lähteenä), envelopeilla ei Y:tä
- 5 ketjun syvyysnuppia (rengaslenkki 6→1 mahdollinen myöhemmin)
- Kaaos-makro = kerroin modulaatiosyvyyksille
- Drift = Sloth-tyyppinen kaaosmoottori, oma osio paneelissa
- 6 porttityyppiä
- Siirtorekisteri kiinteä 8 bittiä
- Vain FM-modulaatio
- Filtteri ensimmäiseen versioon: perus-SVF (LP/BP/HP), ei tarvitse olla erityisen sävykäs
- Käyttöliittymä: minimalistinen analogitietokonetyyli, englanninkieliset tarrat, selkeä retrofontti, asettelu signaalivirran mukaan; kaikki oleellinen yhdellä näytöllä, pikkuasiat toiselle välilehdelle
- Parametriketju kerroksina (valmius morphille, mod-paikoille ja stereolle)
- Ei erillisiä perinteisiä LFO/envelope-osioita ensimmäisessä versiossa
- v2: LFO tahdistettavissa DAWiin
- v2: **kaksi envelopea** – Env 1 = Decay, Env 2 = AHD; kummallakin oma kohde + bipolaarinen Amount; laukaistavissa **eri MIDI-nuoteilla** laukaisuoktaavista (+ muut laukaisulähteet)
- v2: **oskillaattorien resetointi MIDI-nuoteilla** (laukaisuoktaavista)
- ~~v3: **modulaattoreita 5, ei enempää** – rakenne 2 LFOa + 2 envelopea + 1 FLEX (ks. alla). LFO 2 ja FLEX (entinen Env 3) ovat valittavia (Mode-valitsin). LFO 2:n vaihtoehdot ADDAC507/508-pohjaisia, Env 3:n vaihtoehto Ladik B-160 Bouncer -pohjainen. Uudet modulaattori-ideat (v4) tulevat uusina moodeina, eivät uusina moduuleina.~~ **Korvattu 23.11.2026 (M-50).**
- **Stereo:** v1:n moottori rakennetaan stereovalmiiksi (äänimoottori omana luokkanaan → helppo ajaa kaksi rinnakkain). Spread + Coupling mahdollisesti jo v1:n loppuun, kun mono kuulostaa hyvältä; **stereo-panneri (stereomodulaatio) v2:ssa**.
- **Aliasointi:** pois kytkettävä – kytkin CLEAN (ylinäytteistys) / RAW (aliasointi osana soundia). CLEAN-tilan lisäideat (20.11.2026): FM-modulaattorin hyppyjen pehmennys (n. 0,1–1 ms) harvan rätinän vaimentamiseksi, porttien reunojen pyöristys (PolyBLEP tai ylinäytteistys) ja PolyBLEPin korjaus, kun taajuus hyppää kesken korjauksen. RAW = naiivit kantit ja raa'at hypyt.
- **Limitteriä ei voi ohittaa julkaistussa versiossa** (lähtökohta; käyttäjä ei halua kenenkään vahingoittavan kuuloaan). Harkitaan vain, jos instrumentti saadaan todistetusti kesytettyä.
- ~~**Modulaattorit (alustava): 5 kpl, rakenne 2 + 2 + 1:** 2 LFO-paikkaa (pyörivät itsekseen, X/Y-lähdöt; myös fysiikka- ja kaaossimulaatiot), 2 envelope-paikkaa (laukeavat triggeristä/gatesta, 1D) ja 1 FLEX (koko kirjo + vain FLEXissä triggerigeneraattorin moodit). Kaikilla oma Target + Amount.~~ **Korvattu 23.11.2026 (M-50).**
- **Mod-paikat (MOD 1, MOD 2):** From · To · Amount · Smooth; lähteinä kaikki signaalia tuottavat (myös oskillaattorit, portit, DAC, velocity, modulaatiopyörä, aftertouch), kohteina kaikki jatkuvat nupit paitsi turvaan liittyvät, myös modulaattorien parametrit ja toisen paikan Amount. **Useampi lähde samaan kohteeseen sallittu (summataan + rajataan).**
- **Parametrit moodikohtaisia:** perusmoodit (CLASSIC, DECAY, AHD) monistettavissa numeroituina instansseina (DECAY1, DECAY2…), erikoismoodit uniikkeja (yksi kerrallaan).

## Muistutukset (ennen julkaisua)
- **Käyttöohje (GUIDE / HOW-IT-WORKS), kehittäjän toive 22.11.2026:** rekisterin ohje päivitetään hyvin mutta lyhyesti – miten se toimii ja miten siitä saa eniten irti (nopea kello tai Clock Div, lyhyt Length + korkea Loop, DAC Pitch, Global FM 0 → sävy kuuluu, alle 50 Hz DAC pois miksauksesta). Lisäksi vinkki: **modulaation kanssa kannattaa lähteä liikkeelle varovaisesti – kaiken ei tarvitse moduloida kaikkea.**
- **Käyttöohje: AUTOMATAn Tap 2 (I-098, kehittäjän toive 23.11.2026)** – merkitään selvästi, miten toimintoa käytetään: Trig = ENV 1+2 → vasen klikkaus solussa = Tap 1 (oranssi, ENV 1), oikea klikkaus = Tap 2 (sininen, ENV 2), sama solu uudelleen oikealla = LINK (molemmat samasta solusta). Oikea klikkaus ei näy käyttöliittymästä itsestään, joten se mainitaan myös GUIDE-sivulla.
- **Nimen tarkistus:** onko "Avaruusradio" jo käytössä jonkin tuotteen/pluginin/yrityksen nimenä (haku: KVR, itch.io, Google, tavaramerkkirekisteri). *Tarkistettu 25.11.2026 (kehittäjä):* Mikseri.netissä on Avaruusradio-niminen artisti; muuta käyttöä ei löytynyt. Eri ala (artisti, ei ohjelmisto) → pieni riski. Tavaramerkkirekisterin (PRH / EUIPO) pikahaku vielä tekemättä.
- Prosessorikuorma CLEAN-tilassa (ylinäytteistys × 2 moottoria stereossa) – mitattava.
- **pluginval (v2.0.0-rc1, 24.11.2026): läpi tiukkuustasolla 10** (pluginval 1.0.4, Release-VST3; kaikki testit, mm. äänenkäsittely 44,1–96 kHz / 64–1024 näytteen lohkot, tilan tallennus ja palautus, parametrien säieturvallisuus ja fuzzaus). VST3 SDK:n oma validator jäi ajamatta (ei asennettuna).
- **Testaus eri DAWeissa: tehty** (kehittäjä 25.11.2026).
- Demoäänet ja lyhyt video itch.io-/KVR-sivulle.
- Automaattinen "kaaostesti": tuhansia satunnaisia asetuksia → ei NaN-arvoja, ei räjähdyksiä, turvaketju pitää aina.
- **"Pelkkää naksuntaa" -tilojen välttäminen (kehittäjän huomio 20.11.2026, ei kriittinen nyt):** syntikan saa tilaan, josta kuuluu vain rytmistä napsuntaa (esim. hitaasti kellotettu DAC suurella DAC Levelillä, tai FM/takaisinkytkentä painaa kello-oskillaattorin hyvin hitaaksi). Ideoita: (1) oskillaattoreille absoluuttinen alaraja (esim. 0,05 Hz), ettei FM/takaisinkytkentä jäädytä kelloa; (2) DAC:lle pieni minimislew (n. 1–2 ms) tai kellon nopeuteen sidottu automaattinen pehmennys → naksut pehmenevät tömähdyksiksi; (3) TUNE-työkalun bad-merkinnät → alueet ja sisäiset turvarajat (esim. DAC Levelin maksimi hitaalla kellolla); (4) presetit ja Randomize eivät ohjaa tällaisiin tiloihin; (5) help-tila/tooltip kertoo, että hidas DAC on ohjaussignaali (käytä Feedbackin lähteenä). Keinot ylläpidetään idealistassa (`IDEAT.md` I-027); keino (1) toteutettu osittain (M-08).

## Avoimet kysymykset
**Päätetään myöhemmin (käyttäjän päätös 19.11.2026):**
- Suljettu vai avoin lähdekoodi (JUCE Starter vs. AGPLv3)
- Toistettava satunnaisuus: driftille, mutaatiolle ja Bézier-LFO:lle "siemen" (seed), jotta sama projekti renderöityy aina samoin? (vai joka kerta erilainen). MIDI-reset voi nollata myös siemenen → toistettavat "iskut". Auttaa myös TUNE-merkintöjen palauttamisessa (recall).

**Ratkeaa kuuntelemalla toteutuksen aikana:**
- Lähtömiksauksen tarkka sisältö (difference rectifier)
- Näytetaajuuden vaikutus: kaaos ja takaisinkytkennät voivat käyttäytyä eri tavoin 44,1 / 48 / 96 kHz:llä → sama preset voi kuulostaa erilaiselta (ratkaisuna esim. sisäinen kiinteä näytetaajuus tai ylinäytteistys)
- Stereo: Coupling-mekanismin tarkka toteutus; mitkä parametrit stereo-pannerin kohteiksi (v2)

**Käyttöliittymä:**
- Fontin lopullinen valinta
- GUI-toteutustapa (LookAndFeel vs. WebView)
- Skooppi: 2 vai 4 käyrää; FLOAT-tilassa monikanavanäkymä ja X/Y vierekkäin vai vaihtokytkimellä
- Paneelin tiivistys: miten v3 + mahdollinen triggerigeneraattori + stereo-osio mahtuvat (mockup myöhemmin)

**MIDI:**
- Laukaisunuottien kartta: ehdotus kirjattu (MIDI-osio); kiinteä vai myöhemmin "learn"-painikkeella muokattava?
- Myöhemmin: miten gate-nuottien korkeus siirtää kokonaisviritystä (perusnuotti, puolisävelaskeleet vai vapaampi skaala, glide?)

**Logiikka:**
- FUZZY-tilan tulot: etumerkki vai raakasignaali (kokeillaan)
- (Ratkaistu: Dichotomy Paradox -jakaja = näkyvä Div-nuppi kumpaankin porttiin, toteutus v4:ssä – ks. v4-ideat.)

**Modulaattorit:**
- Mitkä envelope-moodiehdokkaista (ADSR, SPRING, BURST, RANDOM, FOLLOW) otetaan mukaan ja mihin versioon?

## Versio 2 – vaihtoehdot kokeiltavaksi

**Päivitetty laajuus ja toteutusjärjestys (21.11.2026, M-36) – teema: soitettavuus.** Tämä korvaa alla olevan vaihtoehtolistan siltä osin kuin ne ovat ristiriidassa; alla oleva teksti jää yksityiskohtien viitteeksi.
1. **MOD 1 / MOD 2** (From · To · Amount · Smooth) + **modulaation näkyminen nupeissa** (rengas/osoitin moduloidun nupin ympärillä – linjaus I-070). Lähteet: oskillaattorit 1–6 (LO-alueella valmiita LFO:ita), Drift X/Y, portit A/B, DAC, velocity, modulaatiopyörä, aftertouch. Kohteet: jatkuvat nupit (myös Tuner), ei turvaan liittyviä.
2. **Envelopet DECAY ja AHD + FLEX-paikka (M-40, sisältö myöhemmin)**, laukaisu laukaisuoktaavin nuoteista **ja manuaalisella painikkeella heti alusta (I-076)**; oma Target + bipolaarinen Amount, LED. Modulaatio lisätään pehmennyksen jälkeen (ratkaistu 21.11.2026), joten nopeat iskut säilyvät.
3. **Oskillaattorien reset (M-41, M-42):** RESET-painike + nuotti F0 kaikille oskillaattoreille. Oskillaattorikohtaisia resettejä ei tehdä.
4. **v1:stä siirretyt (M-34):** stereo (Spread + Coupling, tehty M-43; stereo-panneri myöhempiin versioihin M-44), difference rectifier, täysi skooppi, help-tila, Hints, reitityksen korostus.
7. **FLEX = AUTOMATA-soluautomaatti (M-44):** tehty 22.11.2026.

**v2:n paneelit lukittu 22.11.2026 (M-45).** Jäljellä viimeistely: help-tila, Hints, reitityksen korostus, asettelun hionta, käyttöohje (ks. Muistutukset). I-093 ja I-074 tehty 22.11.2026; I-094 (PREV/NEXT-napit) I-098 (AUTOMATAan oma Tap ENV 2:lle, M-46) I-090 (ryhmitellyt valikot; asettelun parannus myöhemmin, I-101), **täysi skooppi** (4 käyrää, uudet lähteet OUT L/R, Drift, ENV, MOD, AUTOMATA; X/Y; GLOW; koon muutos; asetukset käyttäjän asetuksiin eikä projektiin, ei SETUP-välilehteä) ja tehdaspresetit kehittäjän tallennuksista (M-47) tehty 23.11.2026. Kehittäjä harkitsee v2:n tarjoamista julkisesti palautteen keräämiseksi (I-095).
5. **Oskillaattorien aaltomuodot (I-075, M-37):** SQR / W1 / W2, kaksi muotoiltavaa aaltoa (Shape, Skew) ja aaltomuotonäyttö – otettu pysyvästi 22.11.2026.
6. **FM-tyyppi ja rekisterin parannukset (M-38, M-39):** FM-tyyppi EXP / LIN / TZ; rekisteriin Clock Div, Data Div ja Length. Kokeilussa: kvantisoitu DAC → viritys (I-084).

**Avoin (21.11.2026, MOD-askel 1):** parametrien oma pehmennys (n. 50 ms, `smoothingSeconds`) tasoittaa nopeaa modulaatiota → yli n. 10 Hz:n modulaatio jää laimeaksi. Kehittäjä: "muistuta tuosta parametrien pehmennyksestä sopivassa kohdassa niin katsotaan" → **Claude Code muistuttaa ennen envelopeja (askel 2)**. Ratkaisuvaihtoehto: modulaatio lisätään vasta pehmennyksen jälkeen (perusarvo pehmennetään, modulaatio ei). **Ratkaistu 21.11.2026 (kehittäjä hyväksyi):** moottori saa perusarvot (pehmennetään 50 ms kuten ennen) ja moduloidut arvot; erotus lisätään pehmennyksen jälkeen joka näytteellä (`AudioEngine::setTargets (base, modulated)`). Modulaation pehmennys = MOD-paikan Smooth. Skannauspaikat (Feedback Source/Dest, Tap) liukuvat yhä painojen 50 ms:n pehmennyksellä (napsahdusten esto).

**Pois v2:sta (M-36):** Morph (→ v3 / harkinta; kevyempi vaihtoehto Sweet spot -kirjanmerkit I-020) · LFO DAW-tahdistuksella (myöhemmin mod-lähteeksi, jos tarve) · Randomize (→ harkinta "Mutate"-muodossa ilman TUNE-dataa) · logiikan morph (PROB/FUZZY, rekisterin Mutate) ja oskillaattorien FREEZE (→ v3 / harkinta) · efekti-ideat I-053–I-062 (eivät v2:een). **Käyttöliittymä:** nykyistä tiivistetään, ikkunaa ei kasvateta (M-35).

Kaikki alla olevat ovat vaihtoehtoja, joita kokeillaan; ei vielä päätetty mitkä jäävät (paitsi erikseen merkityt).

**Mod-paikat (MOD 1 ja MOD 2)** – kevyt modulaatioreititys ilman matriisia (valinta "osoita ja klikkaa" -korostuksella)
- **Nupit per paikka:** From · To · Amount (bipolaarinen ±) · **Smooth** (liukuma/pehmennys – kesyttää nopeat ja portaittaiset lähteet).
- **Lähteet ("kaikki mikä tuottaa signaalin"):**
  - Modulaattorit: LFO-paikat (X/Y), envelope-paikat, FLEX (X/Y, envelope-arvo tai triggerimoodin arvo)
  - Moottorin sisäiset: drift X/Y, oskillaattorit 1–6, portit A/B, rekisterin DAC (myös yksittäiset bitit myöhemmin)
  - MIDI: velocity, modulaatiopyörä (CC1), aftertouch → soittimen elävä ohjaus koskettimistolta
  - Audiotaajuiset lähteet (nopeat oskillaattorit) luetaan kontrollinopeudella ja Smooth pehmentää → ei hallitsematonta rätinää.
- **Kohteet ("kaikki jatkuvat nupit paitsi turvaan liittyvät"):**
  - Oskillaattorien taajuudet, ketjun syvyydet, kaaos-makro
  - Feedback A/B: Source, Dest, Amount
  - Porttien Morph, rekisterin Loop / Mutate / Slew
  - Tuner: Freq, Reso, Mode; drift: Amount, Rate; lähtötasot (Osc, Logic); TAP
  - Morph X / Y
  - **Modulaattorien parametrit** (esim. LFO-nopeus, DECAY-aika) → "modulaation modulaatio"
  - **Toisen mod-paikan Amount** (esim. MOD 2 → MOD 1 Amount) → modulaatiosyvyyden ohjaus (VCA-tyyppinen kertova vaikutus) ilman erillistä moodia
  - (v2) stereo Width
  - **Ei kohteina:** äänenvoimakkuus, limitteri/turva-asetukset, gate. Porrastetut valinnat (porttityypit, oskillaattorivalinnat) eivät aluksi kohteina (mahdollisesti myöhemmin kvantisoituna). (Idea porttityyppien sekvensoinnista: `IDEAT.md` I-021.)
- **Useampi lähde samaan kohteeseen: sallittu.** Kaikki samaan kohteeseen osuvat modulaatiot (mod-paikat + modulaattorien omat Target-rivit) **summataan** ja tulos rajataan parametrin alueelle (0–1). Nupin rengas näyttää yhteisvaikutuksen; tooltip/help listaa kaikki kohdetta moduloivat lähteet.
- **Silmukkasuoja:** paikka ei voi moduloida omaa Amountiaan, eikä kahden paikan välille saa kehää (MOD 1 → MOD 2 Amount ja MOD 2 → MOD 1 Amount yhtä aikaa estetään).

**LFO** (yksi)
- **Tahdistus DAWiin** (päätetty): Sync-kytkin FREE / SYNC.
  - FREE: nopeus hertseinä, hyvin hitaista (esim. 0,01 Hz, ~100 s jakso) audioalueen alapuolelle.
  - SYNC: nopeus tahtijakoina, myös pitkät jaksot ambientia varten: 1/16 … 1/1 … 2, 4, 8, 16, 32 tahtia; lisäksi pisteelliset ja trioliarvot.
  - Vaihe lukittu DAWin soittopaikkaan (PPQ) → LFO on samassa kohdassa joka kerta kun kappale soitetaan samasta kohdasta (toistettavuus renderöidessä). Mahdollinen vaihe-offset-nuppi.
  - Transportin ollessa pysähdyksissä: LFO jatkaa viimeisellä tempolla (ei pysähdy kesken dronen).
  - Mahdollisesti LFO:n vaiheen reset MIDI-nuotista (sama reset-mekanismi kuin oskillaattoreilla).
- Muoto: perusmuodot – sini, kolmio, saha ylös/alas, kantti, sample & hold (+ mahdollisesti liukuva S&H).
- **CLASSIC-moodin nupit (käyttäjän toive):** Rate (FREE/SYNC-kytkin otsikkorivillä) · Shape · **Delay** (aika, jossa LFO:n taso nousee nollasta täyteen resetin/laukaisun jälkeen) · **Reset** (lähde: sisäinen tai ulkoinen – laukaisuoktaavin nuotti, gate-nuotti, DAW-tahti, portti, FLEXin trigger) + Target-rivillä **bipolaarinen Amount**. (Mockupissa päivitetty.)
- Resetissä vaihe nollautuu ja Delay alkaa alusta → toistettava, pehmeästi nouseva modulaatio jokaisen iskun jälkeen.
- **Y-lähtö:** sama aalto 90° jäljessä (kvadratuuri). X → Morph X ja Y → Morph Y saa morph-pisteen kiertämään ympyrää snapshotien välillä.
- Toimii myös stereo-pannerin lähteenä.

**Envelopet – kaksi kappaletta** (päätetty)
- **DECAY:** nupit Attack (pieni) · Decay (ms … ~20 s) · **Shape** (jatkuva: logaritminen ↔ lineaarinen ↔ eksponentiaalinen) · **Random** (käyttäjän idea: jokainen laukaisu arpoo decay-ajalle vaihtelun ±0…100 % → elävä, ei-koneellinen isku; siemen toistettavuutta varten). Velocity SETUP-välilehdellä. Nopeat "iskut" ja pudotukset.
  - Huom: Random-nuppi kattaa osan RANDOM-envelope-moodiehdokkaasta → RANDOM-moodi mahdollisesti tarpeeton (tai keskittyy huipun korkeuden arpomiseen).
- **AHD (Attack–Hold–Decay):** nupit Attack · Hold · Decay · **Shape** (sama käyrä nousuun ja laskuun; Velocity SETUP-välilehdellä). Hold pitää kohteen ylhäällä tietyn ajan → pidemmät "aallot" ja tilasiirtymät (esim. hidas nousu toiseen morph-tilaan, pito, paluu). Hold voi olla myös tahtisidonnainen (esim. 1 tahti).
- **Kummallakin:** oma **Target** (ei vie mod-paikkaa) + **Amount bipolaarinen** (−100 % … +100 %, keskellä 0). Positiivinen = kohde nousee ja palaa, negatiivinen = kohde putoaa ja palaa. Envelopet ovat lisäksi lähteinä mod-paikoissa. (Ei Y-lähtöä: käänteinen käyrä = negatiivinen Amount.)
- **Laukaisulähde** (valitsin, kummallakin oma): MIDI-nuotti (laukaisuoktaavista) · rekisterin bitti tai DAC-muutos · portti A / B · tahdistettu kello DAWin tempossa (esim. 1/4, 1 tahti, 4 tahtia) · manuaalinen painike (automatisoitava "Trigger"-parametri). (v3: + Bounce-pomppu, + Bézier-uusi piste; v4: + triggerigeneraattori.) Mahdollisesti myös "gate auki" (gate-nuotin painallus laukaisee).
- **MIDI-laukaisu eri nuoteilla** (päätetty): kummallekin envelopelle oma nuotti laukaisuoktaavissa (esim. Env 1 = C0, Env 2 = D0). Velocity voi skaalata huippua (päälle/pois). Uusi nuotti laukaisee aina uudelleen (retrigger). Nuottien valinta mahdollisesti "learn"-painikkeella (painetaan ja soitetaan nuotti).
- Käyttöesimerkkejä: Env 1 → filtterin taajuus (negatiivinen amount, lyhyt decay) → rytmiset pudotukset, melkein sidechain-pumppaus; Env 2 → Morph X (pitkä attack + hold) → koko kone liukuu toiseen tilaan ja palaa; Env 1 → ketjun syvyys → kaaospurkaukset.
- LED kummallekin, välähtää laukaisussa ja himmenee käyrän mukana.

**Oskillaattorien mute (käyttäjän kysymys; ehdotus v2)**
- **MUTE (oletus):** oskillaattori poistetaan vain kuuluvasta miksauksesta – se jatkaa FM-ketjussa, logiikassa ja Tracessa → rakenne säilyy, vain "ääni" katoaa (kuin mikserikanavan mykistys). Tärkeä huomio: koska ketju 1→6 on sarjassa, mykistetty osc voi silti hallita kaikkea sen jälkeen.
- **FREEZE (valinnainen tila):** oskillaattori pysähtyy (lähtö pysyy vakiona) → katkaisee myös modulaation eteenpäin: seuraava osc soi puhtaammin, portit, joissa se on tulona, jäätyvät, ja feedback-reitit sen kautta hiljenevät. Dramaattinen esitystehokeino; turvaketju hoitaa mahdolliset tasomuutokset.
- Käyttöliittymä: klikkaus oskillaattorin LEDiin = mute (LED himmenee); Shift+klikkaus = freeze. Jokainen on automatisoitava parametri (6 + 6).
- Mahdollisesti laukaisuoktaavin vapaille nuoteille (F1–B1) "pidä pohjassa = mute" -toiminto myöhemmin.

**Oskillaattorien resetointi MIDI-nuoteilla** (päätetty)
- Valitulla laukaisuoktaavin nuotilla oskillaattorien vaihe nollataan → kanttiaallot alkavat samasta kohdasta → kaaos "käynnistyy uudelleen" tunnetusta tilasta. Kaoottisessa järjestelmässä tämä tarkoittaa, että sama nuotti tuottaa joka kerta saman alun → **toistettavia rytmisiä iskuja kaaoksen sisällä**.
- Valinta, mitkä oskillaattorit resetoidaan (esim. 6 pientä kytkintä/LEDiä toisella välilehdellä, tai valmiit vaihtoehdot: kaikki / 1–3 / 4–6 / vain 1).
- Laajennukset (kokeiltavaksi): reset myös siirtorekisterille (tunnettu bittikuvio), takaisinkytkentöjen tilalle, LFO:n vaiheelle ja satunnaisuuden siemenelle → "täysi reset" = täsmälleen toistettava isku.
- Napsahdukset: kanttiaaltojen vaiheen nollaus on luonnostaan napsahtava (kuten kova sync) – usein haluttu efekti. Jos liian kova, valinnainen hyvin lyhyt (1–5 ms) häivytys resetin yli.
- Stereo: reset nollaa L- ja R-kanavat samaan tilaan → kanavat synkronoituvat jokaisessa resetissä.
- LED, joka välähtää resetissä.

**Oskillaattori moduloimassa morphia** (käyttäjän idea; hyvä idea):
- Toteutus ilman uutta UI:ta: Morph X ja Morph Y mod-paikkojen kohteiksi; oskillaattorit ovat jo lähteinä.
- Hitaalla (LFO-alueen) oskillaattorilla: koko kone kelluu tallennettujen tilojen välillä ja liike on sidoksissa oskillaattoriverkon omaan kaaokseen.
- Audiotaajuudella: morph-asento lasketaan kontrollinopeudella (esim. 32–64 näytteen välein) ja pehmennetään; porrastetut parametrit (porttityypit, valinnat) päivittyvät vain kontrollinopeudella, ettei synny hallitsematonta napsetta.
- Huom: syntyy uusi takaisinkytkentäsilmukka (osc → morph → osc-parametrit → osc) → lisää kaaosta, turvaketju hoitaa tason.

**Logiikan morphaus (Branches-inspiraatio)** – kolme vaihtoehtoa, kaikki kokeiluun:
1. **Todennäköisyysmorph porttityyppien välillä (Bernoulli):** portilla kaksi tyyppiä (esim. XOR ja AND); jokaisella tilamuutoksella valitaan kumpaa käytetään nupin todennäköisyyden mukaan. 0 % = puhdas tyyppi 1, 100 % = puhdas tyyppi 2.
2. **Sumea logiikka (fuzzy logic), jatkuva morph:** AND = min(a, b), OR = max(a, b), XOR = |a − b|; liukuminen näiden välillä portaattomasti. Sopii Trace-skannauksen tuottamiin välitason signaaleihin.
3. **Rekisterin mutaatio (Turing Machine -tyyli):** bitti kääntyy satunnaisesti säädettävällä todennäköisyydellä → kuvio pysyy melkein samana mutta muuttuu hitaasti.
- Mockupissa: portilla Type 1, Type 2, Morph + PROB/FUZZY-kytkin; rekisterissä Mutate-nuppi, mutatoitunut bitti näkyy eri värisenä LEDinä.
- **Huomio FUZZY-tilasta (selvitetään kokeilemalla myöhemmin):** logiikka näkee oskillaattoreista nyt vain etumerkin (0/1). Puhtailla 0/1-tuloilla FUZZY eroaa PROBista vain tyyppien välisen sekoituksen osalta. Täysi hyöty vasta ei-binäärisillä tuloilla (Trace-skannauksen välitasot, WAVE-nupin sini/kolmio, slew). Kokeiltava: saako FUZZY-tila poikkeuksellisesti oskillaattorien raakasignaalin (−1…1 → 0…1) etumerkin sijaan.

**Morph-makro:** tallennetaan 2–4 parametritilaa (snapshotia) ja liukuva morph niiden välillä.
- Vaihtoehdot: A–B-morph yhdellä nupilla, tai 4 kulman XY-morph (kaksi automatisoitavaa parametria X ja Y). Mockupissa XY-alusta + snapshot-painikkeet A–D.
- Morph toimii kerroksena nupin perusarvon päällä (nupit eivät liiku itsestään; todellinen arvo näytetään nupin renkaalla) → ei ristiriitaa DAW-automaation kanssa.
- Porrastetut parametrit (porttityypit, oskillaattorivalinnat) vaihtuvat morphin puolivälissä tai rajataan pois.
- Lukitus osioittain: valitaan mitkä osiot osallistuvat morphiin.
- Drift voisi liikuttaa myös morph-asentoa ("Drift → XY"); Glide pehmentää XY-liikettä.
- Snapshotit tallentuvat pluginin tilaan (DAW-projektiin ja presetteihin).

*(Sweet spot -kirjanmerkit: idealistassa `IDEAT.md` I-020, harkinnassa.)*

**Randomize-painike:** *(24.11.2026: ensimmäinen versio toteutettu oskillaattoriosion RND-painikkeena, M-52.)* Hallittu satunnaistus, joka arpoo vain järkevät alueet ja jättää äänenvoimakkuuden, turva-asetukset ja (valinnaisesti) lukitut osiot rauhaan. "Järkevät alueet" saadaan TUNE-työkalun sweet/bad-merkinnöistä. Hyvä tapa löytää soundeja.

## Versio 3 – lisämodulaattorit (suunnitelma)
**Päivitetty 23.11.2026 (M-49, M-50):** rakenne muuttui – 4 envelopea (2 paneelia × 2 välilehteä), 2 LFO-paneelia (CLASSIC, BEZIER, SWELL, STEPS), MOD 1+2 ja Feedback A+B yhdistetyt paneelit, oma TRIGGER-paneeli, Morph XY + 4 snapshotia + sweet spot -kirjanmerkit, MIXER-sivulla oskillaattorikohtaiset tasot. Alla oleva teksti on vanha suunnitelma; moodien kuvaukset pätevät edelleen.
**Rakenne (päivitetty 19.11.2026, alustava): 5 modulaattoria = 2 + 2 + 1.**
- **2 LFO-paikkaa** (pyörivät itsekseen, **kaksiulotteisia: X- ja Y-lähtö**). Molemmissa sama moodilista: CLASSIC (Y = 90°) · BEZIER (L/R) · SWELL (poijut 1/2) · (v4) PENDULUM (heilurien kulmat) · mahdollisesti myöhemmin LORENZ/Rössler-attraktori. Kaikki fysiikka- ja kaaossimulaatiot kuuluvat LFO-paikkoihin.
- **2 envelope-paikkaa** (laukeavat triggeristä/gatesta, **yksiulotteisia**). Molemmissa sama moodilista (ks. Envelope-moodit alla); oletukset Env 1 = DECAY, Env 2 = AHD.
- **1 FLEX** (entinen Env 3): ks. FLEX alla.
- Määrä ei kasva tästä.

**Envelope-moodit (1D, laukaistavat)** – nykyiset + ehdokkaat:
- DECAY, AHD, LOOP (syklaava AD), BOUNCE (pomppiva pallo) – päätetyt
- **ADSR** – Sustain pitää tason niin kauan kuin gate-nuotti on pohjassa (sopii MIDI-gateen)
- **SPRING** – isku käynnistää vaimenevan värähtelyn (jousi/kieli): Freq, Damping → "heiluva" pudotus
- **BURST** – yksi laukaisu → N nopeaa iskua tasaisin välein (Count, Rate, Decay) – säännöllinen sukulainen Bouncelle
- **RANDOM** – jokainen laukaisu arpoo huipun korkeuden ja/tai keston rajoissa (Chance/Spread) → elävä, ei-toistuva isku
- **STEPS** (v4) – 4-askelinen sekvensseri, laukaisu vaihtaa askelta (1D, laukaistava → kuuluu tänne)
- **S&H** – laukaisu näytteistää valitun lähteen (1D, laukaistava → kuuluu tänne)
- **FOLLOW** – envelope-seuraaja sisäiselle signaalille (esim. lähtötaso, DAC, oskillaattori) → kaaoksen "voimakkuus" modulaatioksi; Attack/Release

**Moodien määrärajoitus ja parametrit (päätetty 19.11.2026)**
- Parametrit sidotaan **moodiin (instanssiin), ei paikkaan** → parametrilista pysyy kohtuullisena (arvio ~70 modulaattoriparametria ~170:n sijaan) ja automaatio seuraa modulaattoria, jos se siirretään toiseen paikkaan.
- **Perusmoodit saa monistaa, numeroituina instansseina:** CLASSIC 1–3, DECAY 1–3, AHD 1–3 (enintään yhtä monta kuin paikkoja, joihin moodi sopii: 2 + FLEX). Parametrilistassa aina erikseen, esim. "DECAY1 Decay", "DECAY2 Decay". Paikka saa ensimmäisen vapaan instanssin.
- **Erikoismoodit ovat uniikkeja** (yksi kerrallaan käytössä): BEZIER, SWELL, PENDULUM, BOUNCE, LOOP, ADSR, SPRING, BURST, RANDOM, STEPS, S&H, FOLLOW sekä FLEXin triggerimoodit. Valikossa jo käytössä oleva moodi näkyy himmennettynä ("in use: FLEX").
- Perustelu käyttäjille: jokainen erikoismodulaattori on kuin fyysinen moduuli räkissä – sinulla on yksi Bounce, ja voit kytkeä sen mihin paikkaan haluat; automaatiolista pysyy selkeänä. Lisäinstansseja voi lisätä myöhemmin, jos tarve osoittautuu todeksi.
- Moottori on monofoninen (ei polyfoniaa) → modulaattorit ovat kevyitä; rajoitus on parametrien selkeyden, ei suorituskyvyn vuoksi.

**FLEX (päätetty): koko kirjo + omat erikoisuudet**
- Moodilistassa kaikki LFO- ja envelope-moodit (sama koodi, ei lisätyötä) → käyttäjä valitsee tarvitseeko kolmannen LFOn vai envelopen.
- **Lisäksi vain FLEXissä olevat moodit:** triggerigeneraattorin moodit (COMPARE-komparaattori, AUTOMATA-soluautomaatti, EUCLID, CHANCE). → **v4-triggerigeneraattori ei tarvitse omaa paneelia**, vaan asuu FLEXissä (ratkaisee tilaongelman).
- FLEXin lähdöt moodin mukaan: LFO-moodeissa X/Y, envelope-moodeissa 1D, triggerimoodeissa TRIG A/B (+ arvo, esim. elävien solujen määrä).
- Parametrit moodikohtaisia (ks. Moodien määrärajoitus) → nimissä moodin/instanssin etuliite, esim. "BOUNCE Time", "DECAY2 Decay".
- Alla oleva "Env 3" = FLEX-moduuli.

**Yhteiset periaatteet**
- **Automaatio ja Mode-valitsin:** jokaisella moodilla omat pysyvät parametri-ID:t taustalla; käyttöliittymä näyttää vain valitun moodin nupit. Syy: jos sama nuppi tarkoittaisi eri moodeissa eri asiaa, FL:n automaatiokäyrät vaihtaisivat merkitystään moodia vaihdettaessa. Parametreja tulee enemmän, mutta automaatio pysyy luotettavana.
- Mode on itse automatisoitava porrastettu parametri; vaihdossa lyhyt ristiinhäivytys vanhan ja uuden moodin lähtöjen välillä → kohde ei hyppää.
- Uudet modulaattorit ovat lähteinä mod-paikoissa ja stereo-pannerissa; Kaikilla viidellä (myös LFOilla, alustavasti päätetty) oma Target + bipolaarinen Amount.
- Ideat toteutetaan omalla koodilla moduulien kuvausten pohjalta (Bézier-interpolointi, Gerstner-aallot ja pomppivan pallon fysiikka ovat yleisiä matemaattisia menetelmiä) – ei kopioida valmistajien firmwarea, eikä käytetä niiden tuotenimiä pluginin tarroissa.

**X/Y-lähtöjen sääntö (päätetty)** – estää sen, että lähteiden määrä kasvaa salakavalasti:
1. **Y vain, jos se syntyy algoritmista luonnostaan** – ei omia nuppeja eikä uutta paneelitilaa.
2. **Modulaattorin oma To-rivi käyttää aina X:ää.** Y on käytössä vain mod-paikoissa ja stereo-pannerissa (sekä skoopin lähteenä).
3. **Y näkyy reitityksen korostuksessa pienenä merkintänä** (esim. "LFO 2 · Y") ja moduulin näytössä himmeämpänä toisena käyränä.
4. **Envelopeihin ei Y:tä** (käänteinen käyrä = negatiivinen Amount).
- Y-lähdöt: Drift X/Y · LFO 1: 90° jäljessä (kvadratuuri → Morph XY -ympyrä) · LFO 2 BEZIER: L/R-kanavat · LFO 2 SWELL: poijut 1/2 · LFO 2 CLASSIC: 90° jäljessä · (v4) PENDULUM: heilurien kulmat. Laukaisulähteissä vastaavasti kaksi lähtöä jo valmiina: Bounce (käyrä + pomppu-trigger), triggerigeneraattori (TRIG A/B).

**LFO 2 – Mode: CLASSIC / BEZIER / SWELL**
- **CLASSIC:** sama kuin LFO 1 (sini, kolmio, S&H; FREE/SYNC; Y = 90°).
- **BEZIER** (ADDAC507 Random Bézier Waves -inspiraatio): satunnaisia arvoja tasaisella tahdilla, ja niiden välillä interpoloidaan. Alkuperäisessä on kaksi samanlaista kanavaa, joilla Frequency, Level, Offset ja Curve + Limit/Fold/Wrap-kytkin, ja kanavien taajuus- ja tasotulot on oletuksena kytketty toisen kanavan lähtöön (itsestään paikattu, jatkuvasti muuttuva LFO).
  - Nupit: Rate (FREE/SYNC), Curve (porras ↔ lineaarinen ↔ pehmeä S-käyrä), Level, Offset, Cross (kuinka paljon kanavat moduloivat toistensa nopeutta ja tasoa), rajakäytös Limit / Fold / Wrap (toiselle välilehdelle).
  - Pluginissa kaksi sisäistä kanavaa = **X (L) ja Y (R)** → luonteva stereo-pannerin lähde; Cross pitää ne sukua toisilleen.
  - Trigger jokaisen uuden satunnaispisteen kohdalla → laukaisulähteeksi envelopeille.
  - Satunnaisuudelle siemen (seed) → toistettavat renderöinnit.
- **SWELL** (ADDAC508 Swell Physics -inspiraatio): Gerstner-aaltosimulaatio – neljä poijua meressä, kunkin korkeus on lähtö.
  - Nupit: Swell (aallokon korkeus = amplitudi), Agitation (tuuli + sekundaariset aallot → interferenssikuviot), Spread (poijujen etäisyys: pieni = lähdöt samankaltaisia, suuri = erilaisempia), Speed.
  - Pluginissa: poiju 1 = X, poiju 2 = Y → L/R-pari stereo-pannerille, jolloin Spread toimii samalla luontevana stereoleveytenä. (Poijuja 3–4 ei tuoda lähteiksi – X/Y-sääntö.)
  - Tahdistus: Speed vapaa oletuksena, mahdollisesti skaalattavissa tempoon (tarkka tahtilukitus ei ole tälle luonteva).
- Visualisointi: Bezier = kaksi piirtyvää käyrää (X kirkas, Y himmeä); Swell = aaltoviiva ja neljä poijua.

**Env 3 = FLEX – Mode: BOUNCE / LOOP (+ v4: STEPS, S&H, LFO-moodit)**
- **BOUNCE** (Ladik B-160 Bouncer -inspiraatio): pomppivan pallon simulaattori. Laukaisu joko pudottaa pallon korkeudelta (DROP: käyrä alkaa ylhäältä) tai ampuu sen maasta (FIRE: ensimmäinen kaari 0 → huippu → 0, kestää kaksi kertaa pidempään). Jokaisessa pompussa nopeus kerrotaan kimmoisuuskertoimella → pomput lyhenevät ja madaltuvat geometrisesti, rytmi kiihtyy kunnes pallo pysähtyy. Alkuperäisessä ensimmäinen pudotus kestää n. 0,1–1,8 s, ja suurella kimmoisuudella pomppiminen voi jatkua yli 2 minuuttia.
  - **Paneelin 4 nuppia:** **Time** (ensimmäisen kaaren kesto ≈ "pudotuskorkeus", esim. 0,1–2 s; FIRE kaksinkertaistaa) · **Flex** (kimmoisuus: matala = muutama pomppu, korkea = pomppii minuutteja) · **Stop** (korkeus, jonka alla pallo pysähtyy → pitkän hännän pituus) · **Launch** (DROP = pudotetaan ylhäältä / FIRE = ammutaan maasta) + Target-rivillä bipolaarinen Amount.
  - **SETUP:** **Retrig**-tila – RESTART (uusi laukaisu aloittaa alusta) / KICK (uusi laukaisu "lyö" palloa ilmassa ja lisää energiaa → jongleeraus, pomppiminen ei lopu niin kauan kuin iskuja tulee) / IGNORE (pallo pomppii loppuun) · **Velocity → korkeus** (on/off) · **Trig width** (pomppu-triggerin pituus) · **Arc shape** (paraabeli = fysikaalinen / pyöristetty = pehmeämpi modulaatio).
  - Lähdöt: pallon korkeus (jatkuva käyrä) **ja trigger jokaisessa pompussa** → kytkettävissä Env 1/2:n laukaisuun ja **oskillaattorien reset-lähteeksi** → kiihtyvä "pallo pomppii kaaoksen päällä" -rytmi. Env 3 on siis samalla rytmigeneraattori.
  - Laukaisu kuten muilla envelopeilla (laukaisuoktaavin nuotti, kello, portti, painike…).
  - Fysiikka on kevyt: kaaren kesto kerrotaan kertoimella joka pompussa, korkeus kertoimen neliöllä.
  - Visualisointi: pienenevät kaaret + merkki jokaisessa pompussa.
- **LOOP** (päätetty): itseään toistava Attack–Decay (Maths-tyylinen syklaava funktio) → hitaasti hengittävä muoto, joka voi toimia myös epäsymmetrisenä LFO:na.

**Laukaisuketjut ja silmukkasuoja**
- Uudet laukaisulähteet: Bounce-pomppu, Bézier-uusi piste (+ mahdollisesti LFO-jakson alku; v4: triggerigeneraattori).
- Envelope ei saa laukaista itseään suoraan tai kierroksen kautta (esim. Env 3 → Env 1 → Env 3) → hallitsematon laukaisutulva. Ratkaisu: laukaisut kulkevat vain "eteenpäin" (Env 3 → Env 1/2, ei takaisin), tai silmukkatarkistus, joka estää kehän valinnan.

**Käyttöliittymä v3** (mockup tehty, 1280×820)
- Modulaatiorivi: viisi 240 px levyistä moduulia (LFO 1, LFO 2, Env 1, Env 2, Env 3): otsikko + Mode-painike (valittavissa) + laukaisun arvo + LED, pieni skooppinäyttö, 4 nuppia, Target (klikattava, korostusvalinta) + bipolaarinen Amount-palkki. Env 3 Bouncessa lisärivi "Trig out".
- Mahtuu yhdelle näytölle, kun skooppi ja morphin osiolukitukset eivät vie pääpaneelin tilaa. Tiivistä mutta luettavaa; nupit pienempiä kuin v2:ssa.

## Myöhemmät ideat
Siirretty idealistaan **`docs/IDEAT.md`** (20.11.2026; ks. Muutosloki M-15).
