#include "Parameters.h"

#include <cmath>

juce::NormalisableRange<float> makeRange (const ParamSpec& s)
{
    // Where the centre sits between min and max, as a fraction 0..1.
    const double c = (static_cast<double> (s.centreValue) - s.minValue)
                     / (static_cast<double> (s.maxValue) - s.minValue);

    // Linear when the centre is (almost) exactly in the middle.
    if (std::abs (c - 0.5) < 1.0e-6)
        return { s.minValue, s.maxValue };

    // Exponential curve:  value = min + (max - min) * (r^x - 1) / (r - 1)
    // At x = 0.5 this gives 1 / (sqrt(r) + 1) = c   ->   sqrt(r) = 1/c - 1.
    // Example: 20..2000 Hz with centre 200 Hz gives r = 100, i.e. value = 20 * 100^x,
    // which is a pure logarithmic (equal octaves per slider distance) scale.
    const double sqrtR = 1.0 / c - 1.0;
    const double r = sqrtR * sqrtR;
    const double logR = std::log (r);

    auto from0To1 = [r] (float start, float end, float x)
    {
        const double t = (std::pow (r, static_cast<double> (x)) - 1.0) / (r - 1.0);
        return static_cast<float> (start + (end - start) * t);
    };

    auto to0To1 = [r, logR] (float start, float end, float value)
    {
        const double t = (static_cast<double> (value) - start) / (static_cast<double> (end) - start);
        const double x = std::log (1.0 + t * (r - 1.0)) / logR;
        return static_cast<float> (juce::jlimit (0.0, 1.0, x));
    };

    return { s.minValue, s.maxValue, from0To1, to0To1 };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& s : paramTable)
    {
        auto attributes = juce::AudioParameterFloatAttributes()
                              .withLabel (s.unit)
                              .withStringFromValueFunction ([] (float value, int)
                              {
                                  // 2 decimals for small values, 1 for large (e.g. "0.25", "440.0").
                                  return juce::String (value, std::abs (value) < 100.0f ? 2 : 1);
                              });

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { s.id, s.versionHint },
            s.name,
            makeRange (s),
            s.defaultValue,
            attributes));
    }

    return layout;
}
