#include "Parameters.h"
#include "DevTestFocus.h"

#include <cmath>

namespace
{
    // Käyrän muoto taulukkorivistä.
    //
    // Eksponenttikäyrä:  arvo = min + (max - min) * (r^x - 1) / (r - 1)
    // Kun x = 0,5, tämä antaa 1 / (sqrt(r) + 1) = c, missä c on keskiarvon
    // suhteellinen paikka välillä min..max  ->  sqrt(r) = 1/c - 1.
    // Esimerkki: 20–2000 Hz, keskiarvo 200 Hz  ->  r = 100, eli arvo = 20 * 100^x,
    // mikä on puhdas logaritminen asteikko (jokainen oktaavi yhtä pitkä matka).
    struct Curve
    {
        bool linear = true;
        double r = 1.0;
    };

    Curve curveFor (const ParamSpec& s) noexcept
    {
        const double c = (static_cast<double> (s.centreValue) - s.minValue)
                         / (static_cast<double> (s.maxValue) - s.minValue);

        // Lineaarinen, kun keskiarvo on (lähes) täsmälleen puolivälissä.
        if (std::abs (c - 0.5) < 1.0e-6)
            return {};

        const double sqrtR = 1.0 / c - 1.0;
        return { false, sqrtR * sqrtR };
    }
}

float toRealValue (const ParamSpec& s, float normalised) noexcept
{
    const double x = juce::jlimit (0.0, 1.0, static_cast<double> (normalised));
    const auto curve = curveFor (s);

    // t = suhteellinen paikka välillä 0..1 todellisella asteikolla
    const double t = curve.linear ? x : (std::pow (curve.r, x) - 1.0) / (curve.r - 1.0);
    double value = s.minValue + (static_cast<double> (s.maxValue) - s.minValue) * t;

    // Askel: pyöristetään lähimpään sallittuun arvoon (min + k * step).
    if (s.step > 0.0f)
        value = s.minValue + std::round ((value - s.minValue) / s.step) * s.step;

    return static_cast<float> (juce::jlimit (static_cast<double> (s.minValue),
                                             static_cast<double> (s.maxValue), value));
}

float toNormalised (const ParamSpec& s, float realValue) noexcept
{
    const double t = (static_cast<double> (realValue) - s.minValue)
                     / (static_cast<double> (s.maxValue) - s.minValue);
    const auto curve = curveFor (s);

    const double x = curve.linear ? t : std::log (1.0 + t * (curve.r - 1.0)) / std::log (curve.r);
    return static_cast<float> (juce::jlimit (0.0, 1.0, x));
}

namespace
{
    // Valintaparametri (esim. OSC 1–6, XOR/AND...) on sisäisesti 0–1-float
    // askeleilla. isDiscrete() = true kertoo editorille ja DAW:lle, että sen
    // arvot ovat erillisiä valintoja -> geneerinen editori näyttää
    // pudotusvalikon liukusäätimen sijaan. (Periytyminen: uusi luokka, joka on
    // muuten sama kuin AudioParameterFloat, vrt. Pythonin class B(A).)
    class DiscreteFloatParameter final : public juce::AudioParameterFloat
    {
    public:
        using AudioParameterFloat::AudioParameterFloat;   // samat rakentajat
        bool isDiscrete() const override { return true; }
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Parametrit luodaan ensin taulukon järjestyksessä ja lisätään lopuksi
    // ryhmiinsä (paramGroups).
    std::array<std::unique_ptr<juce::AudioParameterFloat>, static_cast<std::size_t> (Param::count)> params;

    // Taajuusnupin teksti riippuu sen omasta Range-kytkimestä (LO/HI). Kytkimet
    // luodaan vasta myöhemmin silmukassa, joten tekstifunktiot saavat taulukon
    // "lokeroita", joihin jokaisen parametrin osoitin asetetaan, kun se on luotu.
    // shared_ptr = jaettu omistus (vrt. Pythonissa kaksi muuttujaa viittaa samaan olioon).
    using CreatedParams = std::array<juce::RangedAudioParameter*, static_cast<std::size_t> (Param::count)>;
    auto createdParams = std::make_shared<CreatedParams>();
    createdParams->fill (nullptr);

    for (const auto& s : paramTable)
    {
        // Tämän rivin oma Range-kytkin (vain taajuusnupeilla).
        const auto self = static_cast<Param> (&s - paramTable.data());
        const Param rangeParam = rangeParamFor (self);

        auto isLowRangeSelected = [createdParams, rangeParam]
        {
            if (rangeParam == Param::count)
                return false;

            const auto* range = (*createdParams)[static_cast<std::size_t> (rangeParam)];
            return range != nullptr
                && juce::roundToInt (toRealValue (spec (rangeParam), range->getValue())) == 0;
        };

        // Valintaparametrin vaihtoehtojen nimet, esim. "GATE|DRONE" -> ["GATE", "DRONE"].
        // (Tämä varaa muistia, mutta vain kerran pluginin luonnissa, ei äänisäikeessä.)
        const auto choiceNames = juce::StringArray::fromTokens (s.choices != nullptr ? s.choices : "", "|", "");
        const auto allScanNames = juce::StringArray::fromTokens (s.scanNames != nullptr ? s.scanNames : "", "|", "");

        // Skannausnupin nimet: vain ne kohdat, joiden valintakytkin on ON
        // (vaihe 6b). Kytkimet luetaan lokeroista, kuten Range yllä.
        const auto selectParams = scanSelectionFor (self);
        auto selectedScanNames = [createdParams, allScanNames, selectParams]
        {
            if (selectParams.empty())
                return allScanNames;

            juce::StringArray selected;
            for (std::size_t i = 0; i < selectParams.size(); ++i)
            {
                const auto* sw = (*createdParams)[static_cast<std::size_t> (selectParams[i])];
                if (sw == nullptr || sw->getValue() >= 0.5f)
                    selected.add (allScanNames[static_cast<int> (i)]);
            }
            return selected;
        };

        // Huom: lambda kaappaa viittauksen taulukkoriviin (&s). Se on turvallista,
        // koska taulukko elää koko ohjelman ajan. choiceNames kopioidaan lambdaan.
        auto attributes = juce::AudioParameterFloatAttributes()
                              .withLabel (s.unit)
                              .withStringFromValueFunction ([&s, choiceNames, selectedScanNames, isLowRangeSelected] (float normalised, int)
                              {
                                  // DAW antaa 0–1-arvon; näytetään todellinen arvo
                                  // (taajuusnupeilla LO- tai HI-alueen mukaan).
                                  const float value = toRealValue (activeSpec (s, isLowRangeSelected()), normalised);

                                  if (! choiceNames.isEmpty())
                                      return choiceNames[juce::roundToInt (value)];

                                  // Skannausnuppi: kahden vierekkäisen kohdan nimet ja
                                  // osuus jälkimmäisestä, esim. "OSC 5 > OSC 6 40%".
                                  // Mukana vain valitut kohdat.
                                  if (s.scanNames != nullptr)
                                  {
                                      const auto scanNames = selectedScanNames();

                                      if (scanNames.isEmpty())
                                          return juce::String ("(none selected)");
                                      if (scanNames.size() == 1)
                                          return scanNames[0];

                                      const float position = value / 100.0f * static_cast<float> (scanNames.size() - 1);
                                      const int index = juce::jlimit (0, scanNames.size() - 2, static_cast<int> (position));
                                      const int percent = juce::roundToInt ((position - static_cast<float> (index)) * 100.0f);

                                      if (percent <= 0)   return scanNames[index];
                                      if (percent >= 100) return scanNames[index + 1];

                                      // Välitila lyhyesti, jotta teksti mahtuu editorin
                                      // arvolaatikkoon (n. 10 merkkiä): "OSC 2" -> "O2",
                                      // "GATE A" -> "GA", "DAC" pysyy. Esim. "O2>DAC 40%".
                                      auto shortName = [] (const juce::String& name)
                                      {
                                          if (name.startsWith ("OSC "))  return "O" + name.fromLastOccurrenceOf (" ", false, false);
                                          if (name.startsWith ("GATE ")) return "G" + name.fromLastOccurrenceOf (" ", false, false);
                                          return name;
                                      };

                                      return shortName (scanNames[index]) + ">" + shortName (scanNames[index + 1])
                                             + " " + juce::String (percent) + "%";
                                  }

                                  // Kokonaislukuaskeleet ilman desimaaleja ("12 st").
                                  if (s.step >= 1.0f)
                                      return juce::String (juce::roundToInt (value));

                                  return formatValue (value, s.unit);
                              })
                              .withValueFromStringFunction ([&s, choiceNames, isLowRangeSelected] (const juce::String& text)
                              {
                                  // Valinta nimellä ("DRONE") tai numerona.
                                  const int choiceIndex = choiceNames.indexOf (text.trim(), true);
                                  if (choiceIndex >= 0)
                                      return toNormalised (s, static_cast<float> (choiceIndex));

                                  // Käyttäjä kirjoittaa todellisen arvon (esim. "440") -> 0–1.
                                  return toNormalised (activeSpec (s, isLowRangeSelected()), text.getFloatValue());
                              });

        // DAW:lle parametri on aina 0–1. Valintaparametrille annetaan askel
        // (esim. 2 vaihtoehtoa -> 0 tai 1), jolloin DAW näkee sen porrastettuna.
        const float interval = choiceNames.size() > 1 ? 1.0f / static_cast<float> (choiceNames.size() - 1) : 0.0f;

        // Oletus muunnetaan taulukon todellisesta arvosta 0–1-asennoksi.
        // (Taajuusnupeilla oletus on HI-alueen arvo, koska Range-oletus on HI.)
        const juce::ParameterID id { s.id, s.versionHint };
        const juce::NormalisableRange<float> range (0.0f, 1.0f, interval);
        const float defaultValue = toNormalised (s, s.defaultValue);

        // Kehitystyökalu (DevTestFocus.h): testattavaksi pyydetyt parametrit
        // saavat Debug-käännöksessä nimen eteen merkin "» ". ID ei muutu.
        const juce::String name = isTestFocus (self)
                                      ? juce::String::fromUTF8 (testFocusMarker) + s.name
                                      : juce::String (s.name);

        std::unique_ptr<juce::AudioParameterFloat> param;
        if (s.choices != nullptr)
            param = std::make_unique<DiscreteFloatParameter> (id, name, range, defaultValue, attributes);
        else
            param = std::make_unique<juce::AudioParameterFloat> (id, name, range, defaultValue, attributes);

        (*createdParams)[static_cast<std::size_t> (self)] = param.get();
        params[static_cast<std::size_t> (self)] = std::move (param);
    }

    // Ryhmät: jokainen parametri siirretään omaan ryhmäänsä.
    for (const auto& group : paramGroups)
    {
        auto groupObject = std::make_unique<juce::AudioProcessorParameterGroup> (group.id, group.name, "|");

        for (const auto p : group.params)
            groupObject->addChild (std::move (params[static_cast<std::size_t> (p)]));

        layout.add (std::move (groupObject));
    }

    return layout;
}

juce::String formatValue (float value, const juce::String& unit)
{
    if (unit == "ms" || unit == "%")
        return juce::String (juce::roundToInt (value));

    if (unit == "Hz")
    {
        // Kolme merkitsevää numeroa: desimaalien määrä suuruusluokan mukaan,
        // isoissa luvuissa pyöristys kymmeniin (4793 -> 4790).
        const double v = std::abs (static_cast<double> (value));
        if (v <= 0.0)
            return "0";

        // Yli 10 kHz kilohertseinä, jotta arvo mahtuu nupin alle: "20.0k" (Hz).
        if (v >= 9995.0)
            return juce::String (value / 1000.0f, 1) + "k";

        const int magnitude = static_cast<int> (std::floor (std::log10 (v)));
        const int decimals = juce::jmax (0, 2 - magnitude);
        const double scale = std::pow (10.0, magnitude - 2);
        const double rounded = std::round (static_cast<double> (value) / scale) * scale;
        return juce::String (rounded, decimals);
    }

    // Pienille arvoille 2 desimaalia, isoille 1 ("0.25", "440.0").
    return juce::String (value, std::abs (value) < 100.0f ? 2 : 1);
}

juce::String formatFrequency (float hz)
{
    return formatValue (hz, "Hz") + " Hz";
}
