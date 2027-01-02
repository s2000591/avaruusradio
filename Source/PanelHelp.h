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
        "at once: the main \"chaos\" knob. Width = pulse width of every SQR oscillator (the gates and the register follow it). EXP / LIN / TZ = FM type, CLEAN / RAW = smoothed or raw digital edges.";

    inline constexpr const char* oscillators =
        "Six oscillators in an FM chain: each one modulates the next (1 > 2 > ... > 6), small knobs = FM depth. "
        "LO turns an oscillator into a slow LFO. The small lock keeps an oscillator out of Tune (FM, Drift and MOD still "
        "work) and out of RND / NUDGE. RND rolls everything here anew, NUDGE moves it only a little. Hover an oscillator to see where it goes.";

    inline constexpr const char* midi =
        "GATE: sound only while a note is held. DRONE: always on. KEYS overrides both. Notes 24-127 play four tuned "
        "receivers with independent attack and release. CC64 sustains, CC1 adds radio noise. Notes 0-23 are triggers: "
        "C0 / D0 / F#0 / G0 fire ENV 1 / 2 / 3 / 4, E0 steps AUTOMATA, F0 resets the oscillators.";

    inline constexpr const char* gate =
        "A logic gate reads two oscillators as on/off and outputs a square: XOR, AND, OR... "
        "Gates turn pitches into rhythms and harsh, ring-mod-like tones. Level sets this gate alone, Logic (OUTPUT) both.";

    inline constexpr const char* shiftRegister =
        "An 8-bit shift register clocked by one oscillator, fed by another. The DAC turns the bits into a stepped "
        "wave: fast clock = bitcrushed tone, slow clock = a chaotic step sequencer. Loop repeats the pattern, "
        "DAC Pitch turns it into a melody.";

    inline constexpr const char* feedback =
        "Closes the loop: a source (oscillator, gate or DAC) bends the oscillators' FM inputs. Source and Dest scan "
        "only the lit LEDs - the LEDs are switches: click one to turn it on or off. "
        "Amount sets the depth. Small amounts add life, large amounts add chaos. A | B switches between the two "
        "paths (both always work; a dot = the path is on).";

    inline constexpr const char* mod =
        "Two modulation slots (MOD 1, MOD 2). Pick a source (FROM) and a knob to move (TO). Amount is a share of "
        "that knob's range, Smooth rounds square or stepped sources. A green ring shows the movement on the target knob.";

    inline constexpr const char* waves =
        "W1 / W2: two shapeable waveforms (set an oscillator's SQR button to W1 or W2). Shape morphs "
        "sine > triangle > square, Skew bends it towards a saw or changes the pulse width.";

    inline constexpr const char* envelope =
        "Four envelopes, two per panel (tabs 1 | 2 and 3 | 4; the small LEDs show the hidden one). "
        "Mode: DECAY, AHD, LOOP (cycles by itself) or BOUNCE (a bouncing ball). Trigger with TRIG, MIDI notes "
        "C0 / D0 / F#0 / G0, AUTOMATA or an LFO. TO picks the knob to move, Amount the depth (negative = downwards). "
        "M mutes. Also MOD sources.";

    inline constexpr const char* automata =
        "TRIGGER: a 16-cell automaton that steps on an oscillator's clock and makes rhythms. Left-click a cell = "
        "Tap 1: when it is alive, Trig fires. With Trig = ENV 1+2 or ENV 3+4, right-click a cell = Tap 2 for the "
        "second envelope (two rhythms); right-click again to link back. Cell density is also a MOD source, "
        "and it can clock an LFO in STEPS mode.";

    inline constexpr const char* lfo =
        "Two outputs, X and Y (both MOD sources). CLASSIC: sine > triangle > saw > square, Y runs ahead by Y Phase. "
        "BEZIER: smooth random curves. SWELL: overlapping waves like a sea swell. STEPS: a 1-8 step sequencer "
        "(Y = a pulse on every step). FREE = Hz, SYNC = DAW tempo. TO + Amount move a knob directly; "
        "Trig fires an envelope on every cycle or step.";

    inline constexpr const char* morph =
        "Four snapshots A-D in the corners of the pad. Click an empty corner to store the current sound; "
        "click a stored one to morph there (Glide). Drag the pad or move X / Y - also from MOD, envelopes and LFOs. "
        "Empty corners follow the knobs. MIDI notes F1 / G1 / A1 / B1 jump to A / B / C / D. "
        "MARK saves a bookmark (1-8) of the whole sound; click a number to go back, right-click to send it "
        "to a corner. Bookmarks stay with the project, not in presets.";

    inline constexpr const char* tuner =
        "A resonant filter that sweeps LP > BP > HP, like tuning a radio. Drift can move it.";

    inline constexpr const char* output =
        "Tap picks which oscillators you hear. It scans only the lit LEDs - click an LED to turn it on or off. "
        "OSC / LOGIC / DAC mix the three sound sources, SUM / DIFF selects "
        "plain sum or difference rectifier. STEREO tab: Spread and Couple. The limiter always keeps the output safe.";
}
