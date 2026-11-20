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
