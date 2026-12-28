# Avaruusradio

**Avaruusradio** ("space radio" in Finnish) is an experimental drone and noise instrument.
VST3 plugin + Standalone app, Windows 64-bit. Free.

## What is it?

There are no samples and no ordinary synth voice. The sound comes from a small chaotic machine:
six oscillators that frequency-modulate each other in a chain, logic gates, an 8-bit shift register
with a DAC, and feedback paths that close the loop. You don't so much play it as tune it, like a
radio drifting between stations somewhere far out in space.

It is mainly inspired by hardware noise and drone modules – above all the Hexinverter Jupiter Storm,
Paratek's Space Noise and Noises of Saturn, and the Sovage Oxymoron – with a pinch of Nonlinear
Circuits-style chaos and DivKid Trace / Path-style scanning. All of it is our own code; none of the
original circuits are copied.

If you love noise, drones and sounds from deep space, give it a try. If you were hoping for a normal
synthesizer, you may be mildly confused – that is part of the experience.

## ⚠ Protect your ears

Chaotic patches can jump from quiet to loud in an instant. **Start at a low volume** when exploring.
The output always passes a safety chain (DC blocker, limiter at −1 dBFS, hard clip) that cannot be
switched off, but it cannot make a loud sound quiet.

## Installation

- **VST3:** copy the `Avaruusradio.vst3` folder to `C:\Program Files\Common Files\VST3` and let your
  DAW rescan its plugins.
- **Standalone:** run `Avaruusradio.exe` directly.
- The files are not code-signed, so Windows SmartScreen may warn you. Choose **More info → Run anyway**.

## Quick start

1. Pick a factory sound from the preset menu (or step through them with **<** **>**).
2. Play a note – or switch the MIDI panel to **DRONE** for a continuous sound.
3. Turn **Global FM**: the quickest way from calm to wild.
4. Change **OSC 6** (the main voice) and **Tap** (where in the chain you listen).
5. Add a little **Feedback** Amount and listen to it come alive.

Inside the plugin: **?** shows a short explanation on top of every panel, the **GUIDE** tab has tips
and fixes, and **FLOW** shows the signal flow. The full manual is `Avaruusradio User Guide.pdf`.

## Features

- Six oscillators in an FM chain (1 > 2 > … > 6), each LO (LFO) or HI (audio), square or two shapeable waves
- FM types EXP / LIN / through-zero, CLEAN / RAW
- Two logic gates (XOR, AND, OR …) and an 8-bit shift register with DAC and DAC Pitch (melodies in a scale)
- Two scanning feedback paths – this is where the real chaos starts
- Drift: a slow chaotic orbit that keeps static sounds breathing
- Two modulation slots, two envelopes and a cellular automaton (AUTOMATA) for rhythms
- Resonant Tuner filter (LP > BP > HP), stereo with two engines, SUM / DIFF mix
- Oscillator randomiser (RND), oscilloscope with X/Y mode, factory presets
- Every playable parameter can be automated in your DAW

## MIDI

**Experimental KEYS mode** is available on this branch. Load a patch first, then turn on
**KEYS** in the MIDI panel. It takes over from GATE or DRONE until switched off. Up to four
notes (MIDI 24–127) listen to the same evolving station. Each has its own Attack and Release.
Play harder for a louder, brighter response. The sustain pedal holds notes and the mod wheel
lets more of the original broadcast through. Existing MIDI modulation routes still work.
A silent transmitter gives no sustained tone. Older presets open with KEYS off.

**GATE:** sound only while a note is held. **DRONE:** always on. Note pitch does not tune the
oscillators. The two lowest octaves (MIDI notes 0–23) are reserved for triggers:

| Note | Action |
|---|---|
| C0 | trigger ENV 1 |
| D0 | trigger ENV 2 |
| E0 | step AUTOMATA |
| F0 | reset all oscillators |

Velocity, mod wheel and aftertouch are available as modulation sources.

## Limitations

- Windows 64-bit only (no Mac version).
- No undo – save sounds you like.
- Version 2 is still being tested in different DAWs.

## Credits

Avaruusradio was designed by its developer and coded with the help of
[Claude Code](https://claude.com/claude-code) (Anthropic's AI coding assistant).

Built with [JUCE](https://juce.com) and the Steinberg VST3 SDK (MIT licence).
VST is a trademark of Steinberg Media Technologies GmbH.

Avaruusradio is not affiliated with or endorsed by any of the manufacturers mentioned above;
their names are used only to describe what inspired it.

## Licence

Free to use, also in commercial music. Provided as is, without warranty of any kind.
