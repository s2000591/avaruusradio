# Avaruusradio – How It Works

Short explanations of the algorithms inside Avaruusradio, written for people who know modular synths. No programming knowledge needed. Sections are added as features are built.

## Scanning

**Used by:** Feedback A/B *Source* and *Dest*, *Tap*.

A scan knob selects an input (or a destination) from a list and crossfades between neighbouring ones as you turn it. Each item has an on/off switch; only the items that are on are scanned, spread evenly over the knob's travel. The display shows the position, e.g. "O2>DAC 40%".

- *Source* and *Tap* **mix** two inputs; *Dest* **splits** one signal between two destinations (like a panner).
- One item selected = fixed route; none = the path is silent.
- Knob moves and switch changes glide over about 50 ms, so there are no clicks.

**What you hear:** in between two points you hear a mix of both, not a waveform morph. In feedback paths the in-between positions are often the most chaotic.

## Tap

The six oscillators form a chain (1 → 2 → … → 6), each modulating the next. *Tap* chooses **where in the chain you listen**: any single oscillator, or ALL (the sum of all six). The start of the chain sounds simpler, the end more complex, because the modulation builds up along the way. Tap is a scan knob, so you can sweep, automate or sequence it.

*Implementation: `Source/AudioEngine.cpp`.*

## Chaos

There is no separate chaos generator. The chaos comes from the oscillators driving each other.

- **FM chain.** Each oscillator's square wave pushes the next one's pitch up or down by a set number of octaves (exponential FM, like a VCO's 1 V/oct input). With a square wave as modulator, the next oscillator jumps between two pitches. Down the chain these jumps multiply into complex, noisy patterns. On its own the chain only runs forward, so the result is complex but repeatable.
- **Feedback.** Feedback A/B route signals back into earlier FM inputs and close the loop. This is where real chaos begins: small differences grow, and the sound never quite repeats even when nothing is touched.
- **Logic and register.** Gates and the shift register make hard on/off decisions, so the patterns jump instead of drift.

**The Chaos knob** is a master multiplier for all FM depths and feedback amounts. At 100 % the depth knobs work as set, at 0 % all modulation is off (you hear plain oscillators), and at 200 % everything is doubled. It is the quickest way from calm to wild.

**What you hear:** low Chaos gives clear two-tone trills and ring-mod-like tones; above 100 % the sound turns into dense, radio-like noise. If a knob seems to do nothing, a weak link earlier in the chain may be blocking it (a low depth between two oscillators).

*Coming later: Drift, a slow chaotic system that makes the sound wander on its own.*

*Implementation: `Source/AudioEngine.cpp`.*
