#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cstddef>

// -----------------------------------------------------------------------------
// Parameter IDs.
// These strings are saved into DAW projects and presets. They are PERMANENT:
// never rename, remove or reuse them, only add new ones.
// -----------------------------------------------------------------------------
namespace ParamIDs
{
    inline constexpr const char* volume    = "volume";
    inline constexpr const char* frequency = "frequency";
}

// -----------------------------------------------------------------------------
// Parameter table: the ONE place where every parameter is described.
//
// The host always sees parameters as 0..1 values. The mapping between 0..1
// and the real value is built from min / centre / max:
//   - centre = value shown at the middle (0.5) of the slider.
//   - centre halfway between min and max  -> linear curve.
//   - centre = sqrt(min * max)            -> exactly logarithmic curve.
//   - anything else in between            -> exponential curve through all three.
// -----------------------------------------------------------------------------
struct ParamSpec
{
    const char* id;
    int versionHint;          // JUCE/VST3 version hint, set once when the parameter is added
    const char* name;         // display name (may change; the ID may not)
    float minValue;
    float maxValue;
    float centreValue;        // curve shape, see above
    float defaultValue;
    const char* unit;         // shown after the value, e.g. "Hz"
    float smoothingSeconds;   // SmoothedValue ramp time in the audio code
};

// Index into paramTable. Order MUST match the table below.
// New parameters are appended at the end (hosts may rely on the order).
enum class Param : std::size_t
{
    volume,
    frequency,
    count
};

inline constexpr std::array<ParamSpec, static_cast<std::size_t> (Param::count)> paramTable {{
    //  id                    ver  name         min     max      centre   default  unit  smoothing
    { ParamIDs::volume,       1,   "Volume",    0.0f,   1.0f,    0.5f,    0.25f,   "",   0.02f },
    { ParamIDs::frequency,    1,   "Frequency", 20.0f,  2000.0f, 200.0f,  220.0f,  "Hz", 0.05f },
}};

constexpr const ParamSpec& spec (Param p)
{
    return paramTable[static_cast<std::size_t> (p)];
}

// Compile-time sanity check: a broken table entry is a build error, not a
// surprise at runtime.
constexpr bool isTableValid()
{
    for (const auto& s : paramTable)
    {
        if (! (s.minValue < s.centreValue && s.centreValue < s.maxValue)) return false;
        if (! (s.minValue <= s.defaultValue && s.defaultValue <= s.maxValue)) return false;
        if (s.smoothingSeconds < 0.0f) return false;
    }
    return true;
}
static_assert (isTableValid(), "paramTable: need min < centre < max and min <= default <= max");

// Builds the 0..1 <-> real value mapping for one table entry.
juce::NormalisableRange<float> makeRange (const ParamSpec& s);

// Builds all host-visible parameters from paramTable.
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
