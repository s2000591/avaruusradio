# Presettien työkalut

- `make_presets.py` – v4-presettien lähde (oikeat arvot: Hz, ms, oktaavit, %).
- `preset_levels.json` – mitattuihin tasoihin perustuvat Volume-arvot.

Uudelleenluonti:

```
python3 tools/make_presets.py > spec.txt
AvaruusradioTests --make spec.txt factory-presets/v4
AvaruusradioTests --render kansio 16 66    # raaka stereo-float 48 kHz mittausta varten
```

Presetin poisto julkaisusta: poista sen `.avr` (ja rivi `make_presets.py`:stä, jos se on v4-preset).
Cubase ja muut tallentavat ohjelman numeron, joten ennen julkaisua poistaminen on vaaratonta, sen jälkeen ei.
