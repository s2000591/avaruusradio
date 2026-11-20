#include "Parameters.h"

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

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& s : paramTable)
    {
        // Valintaparametrin vaihtoehtojen nimet, esim. "GATE|DRONE" -> ["GATE", "DRONE"].
        // (Tämä varaa muistia, mutta vain kerran pluginin luonnissa, ei äänisäikeessä.)
        const auto choiceNames = juce::StringArray::fromTokens (s.choices != nullptr ? s.choices : "", "|", "");

        // Huom: lambda kaappaa viittauksen taulukkoriviin (&s). Se on turvallista,
        // koska taulukko elää koko ohjelman ajan. choiceNames kopioidaan lambdaan.
        auto attributes = juce::AudioParameterFloatAttributes()
                              .withLabel (s.unit)
                              .withStringFromValueFunction ([&s, choiceNames] (float normalised, int)
                              {
                                  // DAW antaa 0–1-arvon; näytetään todellinen arvo.
                                  const float value = toRealValue (s, normalised);

                                  if (! choiceNames.isEmpty())
                                      return choiceNames[juce::roundToInt (value)];

                                  // Pienille arvoille 2 desimaalia, isoille 1 ("0.25", "440.0").
                                  return juce::String (value, std::abs (value) < 100.0f ? 2 : 1);
                              })
                              .withValueFromStringFunction ([&s, choiceNames] (const juce::String& text)
                              {
                                  // Valinta nimellä ("DRONE") tai numerona.
                                  const int choiceIndex = choiceNames.indexOf (text.trim(), true);
                                  if (choiceIndex >= 0)
                                      return toNormalised (s, static_cast<float> (choiceIndex));

                                  // Käyttäjä kirjoittaa todellisen arvon (esim. "440") -> 0–1.
                                  return toNormalised (s, text.getFloatValue());
                              });

        // DAW:lle parametri on aina 0–1. Valintaparametrille annetaan askel
        // (esim. 2 vaihtoehtoa -> 0 tai 1), jolloin DAW näkee sen porrastettuna.
        const float interval = choiceNames.size() > 1 ? 1.0f / static_cast<float> (choiceNames.size() - 1) : 0.0f;

        // Oletus muunnetaan taulukon todellisesta arvosta 0–1-asennoksi.
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { s.id, s.versionHint },
            s.name,
            juce::NormalisableRange<float> (0.0f, 1.0f, interval),
            toNormalised (s, s.defaultValue),
            attributes));
    }

    return layout;
}
