#pragma once

// -----------------------------------------------------------------------------
// Help-tilan paneelitekstit (v2 viimeistely, kehittäjä hyväksyi 23.11.2026).
// Näkyvät ?-painikkeella paneelien päällä. Englanniksi kuten muukin UI.
// Tekstit kootaan tänne, jotta niitä on helppo muokata ja käyttää myös
// käyttöohjeen pohjana.
// -----------------------------------------------------------------------------
namespace PanelHelp
{
    inline constexpr const char* drift =
        "A slow chaotic orbit that never repeats. It gently detunes the oscillators and moves the Tuner, "
        "so a static sound keeps breathing. Amount = how far, Cycle = how slow. Also a MOD source (DRIFT X / Y).";

    inline constexpr const char* control =
        "Global settings. Tune transposes all oscillators together. Global FM scales every FM depth and feedback "
        "at once: the main \"chaos\" knob. EXP / LIN / TZ = FM type, CLEAN / RAW = smoothed or raw digital edges.";

    inline constexpr const char* oscillators =
        "Six oscillators in an FM chain: each one modulates the next (1 > 2 > ... > 6), small knobs = FM depth. "
        "LO turns an oscillator into a slow LFO. RND rolls new frequencies, LO / HI, waveforms and FM depths. "
        "Hover an oscillator to see where it goes.";

    inline constexpr const char* midi =
        "GATE: sound only while a note is held. DRONE: always on. Notes in the trigger octave do not play pitches: "
        "C0 / D0 fire ENV 1 / 2, E0 steps AUTOMATA, F0 resets the oscillators.";

    inline constexpr const char* gate =
        "A logic gate reads two oscillators as on/off and outputs a square: XOR, AND, OR... "
        "Gates turn pitches into rhythms and harsh, ring-mod-like tones.";

    inline constexpr const char* shiftRegister =
        "An 8-bit shift register clocked by one oscillator, fed by another. The DAC turns the bits into a stepped "
        "wave: fast clock = bitcrushed tone, slow clock = a chaotic step sequencer. Loop repeats the pattern, "
        "DAC Pitch turns it into a melody.";

    inline constexpr const char* feedback =
        "Closes the loop: a source (oscillator, gate or DAC) bends the oscillators' FM inputs. Source and Dest scan "
        "only the lit LEDs - the LEDs are switches: click one to turn it on or off. "
        "Amount sets the depth. Small amounts add life, large amounts add chaos.";

    inline constexpr const char* mod =
        "Pick a source (FROM) and a knob to move (TO). Amount is a share of that knob's range, Smooth rounds "
        "square or stepped sources. A green ring shows the movement on the target knob.";

    inline constexpr const char* waves =
        "Two shapeable waveforms. Set an oscillator's SQR button to W1 or W2 to use them. Shape morphs "
        "sine > triangle > square, Skew bends it towards a saw or changes the pulse width.";

    inline constexpr const char* envelope =
        "Envelopes for hits and swells. Trigger them with TRIG, MIDI notes C0 / D0 or AUTOMATA. TO picks the knob "
        "to move, Amount the depth (negative = downwards). Also MOD sources.";

    inline constexpr const char* automata =
        "A 16-cell automaton that steps on an oscillator's clock and makes rhythms. Left-click a cell = Tap 1: "
        "when it is alive, Trig fires. With Trig = ENV 1+2, right-click a cell = Tap 2 for ENV 2 (two rhythms); "
        "right-click again to link back. Cell density is also a MOD source.";

    inline constexpr const char* tuner =
        "A resonant filter that sweeps LP > BP > HP, like tuning a radio. Drift can move it.";

    inline constexpr const char* output =
        "Tap picks which oscillators you hear. It scans only the lit LEDs - click an LED to turn it on or off. "
        "OSC / LOGIC / DAC mix the three sound sources, SUM / DIFF selects "
        "plain sum or difference rectifier. STEREO tab: Spread and Couple. The limiter always keeps the output safe.";
}
