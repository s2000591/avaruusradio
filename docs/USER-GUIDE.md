# Avaruusradio – User Guide (DRAFT)

*Draft 23.11.2026 for version 2. To be reviewed by the developer; wording, order and length will change. Source material: the in-plugin help texts (`Source/PanelHelp.h`), tooltips and the GUIDE page (`Source/ParamHelp.h`), and `docs/HOW-IT-WORKS.md`.*

---

## What is Avaruusradio?

Avaruusradio ("space radio") is an experimental drone and noise instrument. Its sound comes from six square-wave oscillators that modulate each other in a chain, logic gates, a shift register and feedback paths. There are no samples and no ordinary filter envelope: the sound is a small chaotic machine that you tune like a radio.

It is closer to a patchable modular system (think Buchla-style complex oscillators and Nonlinearcircuits-style chaos modules) than to a keyboard synth. Expect squeals, chirps, modems, engines, alien alerts and radio static, and expect it to surprise you.

## Safety first

The output always passes a **safety chain** that cannot be switched off: NaN guard, DC blocker, limiter at −1 dBFS and a hard clip. Even so, **start at a low volume** when exploring: chaotic patches can jump from quiet to loud in an instant. The **LIMIT** light in the top bar shows when the limiter is working; if it is lit often, lower Volume or the OSC / LOGIC / DAC levels.

## Quick start

1. Pick a factory sound from the preset menu, or step through them with **<** and **>**.
2. Play a note (GATE mode) or switch the MIDI panel to **DRONE** for a continuous sound.
3. Turn **Global FM** in the CONTROL panel: it is the quickest way from calm to wild.
4. Change **OSC 6** (the main voice) and **Tap** (where in the chain you listen).
5. Add a little **Feedback** Amount and listen to the sound come alive.
6. Save what you like with **SAVE**.

Change one thing at a time. Many knobs only matter when something upstream lets them through – a dimmed knob or panel tells you it is not heard right now (hover it to see why).

## Easy to miss

A few important features are not visible on the panel itself:

- **The LEDs of Tap and Feedback (SRC / DST) are switches.** Click an LED to turn it on or off. The scan knob sweeps **only the lit LEDs** and skips the rest. Turning most of them off is the quickest way to focus a scan on two or three points – and it often changes the sound more than any knob.
- **AUTOMATA, right-click:** with Trig = ENV 1+2, right-click a cell to give ENV 2 its own Tap 2 – two rhythms from one automaton (see AUTOMATA below).
- **Trigger octave:** MIDI notes C0 / D0 fire the envelopes, E0 steps AUTOMATA, F0 resets the oscillators (see MIDI below).
- **Hover to see connections:** hover an oscillator to see where its signal goes, a MOD / ENV / AUTOMATA panel to see its source and target glow green, or a modulated knob to see what moves it.
- **< >** next to the preset, MOD and ENV menus step through the choices while you listen.

## How the sound is made

```
 DRIFT (slow chaos) ──────────────┐
                                  ▼
 OSC 1 → OSC 2 → OSC 3 → OSC 4 → OSC 5 → OSC 6     (FM chain)
    │        ▲       ▲        ▲       ▲       │
    │        └── FEEDBACK A / B ──────┘       │
    ├────────► GATE A / GATE B (logic) ───────┤
    └────────► REGISTER (8 bit) → DAC ────────┤
                                              ▼
            OUTPUT mix (Tap · OSC / LOGIC / DAC · SUM / DIFF)
                                              ▼
                     TUNER (LP > BP > HP) → Volume → safety chain → out
```

Modulators (MOD 1 / 2, ENV 1 / 2, AUTOMATA) can move almost any knob on top of this. The **FLOW** tab shows the same picture inside the plugin.

## The panels

### DRIFT
A slow chaotic orbit that never repeats. It gently detunes the oscillators and moves the Tuner, so a static sound keeps breathing. **Amount** = how far, **Cycle** = how slow (one orbit in 1–15 s). The X/Y display draws the orbit. Also a MOD source (DRIFT X / DRIFT Y).

### CONTROL
- **Tune** transposes all six oscillators together and keeps their ratios.
- **Global FM** scales every FM depth and feedback amount at once – the main "chaos" knob. 0 % = plain oscillators, 100 % = as set, 200 % = everything doubled.
- **EXP / LIN / TZ** – FM type. EXP: depth in octaves, the pitch jumps and wanders (classic). LIN: linear FM, more bell- and ring-mod-like. TZ: through-zero, the frequency may go negative.
- **CLEAN / RAW** – CLEAN smooths digital edges (band-limited squares, smoothed FM jumps, softened gate and DAC edges); RAW is harsher and clicks more.

### OSCILLATORS
Six oscillators in an FM chain: each one modulates the next (1 > 2 > … > 6); the small knobs between them are the FM depths. The line above the LEDs shows how strong each link is right now.
- **LO / HI** – LO turns an oscillator into a slow LFO (0.05–50 Hz, blue ring); its LED blinks at its own rate.
- **SQR / W1 / W2** – waveform: the original square, or one of the two shapeable waves (see WAVES).
- **RESET** restarts every oscillator from the same point (repeatable hits). MIDI note F0 does the same.
- **RND** rolls a new oscillator section: frequencies, LO / HI, waveforms and FM depths (depths stay moderate). Feedback, register, filter and levels are left alone, so the patch keeps its character. There is no undo – save a sound you like before rolling again.
- **NUDGE** moves frequencies and FM depths only a little from where they are. Press it again and again to wander.
- The small **lock** keeps an oscillator out of Tune, RND and NUDGE. The FM into a locked oscillator stays too.
- **Width** (CONTROL) is the pulse width of every oscillator set to SQR.
- Hover an oscillator to see where its signal goes.

### GATE A / GATE B
A logic gate reads two oscillators as on/off and outputs a square: XOR, XNOR, AND, NAND, OR or NOR. Gates turn pitches into rhythms and harsh, ring-mod-like tones. The title shows how fast the output changes (**OUT … Hz**); **STATIC** means it never changes and makes no sound – try other inputs or another logic type.

### REGISTER (8 bit)
An 8-bit shift register clocked by one oscillator and fed by another. The **DAC** turns the bits into a stepped wave.

**How it works:** at each rising edge of the **Clock** oscillator, all bits move one step and a new bit enters: the current state (on/off) of the **Data** oscillator. **Loop** is the chance that the register reuses its own oldest bit instead of reading new Data. The 8 LEDs show the bits; **CLOCK … Hz** shows the real clock rate.

**Why it is useful – and how to get the most out of it:**
- **Fast clock** (hundreds of Hz or more, or use **Clock Div** to tame it) = a bitcrushed, grainy tone.
- **Slow clock** = a chaotic step sequencer. Use the DAC as a Feedback source or MOD source to drive other parts.
- **Short Length + high Loop** = short, almost-repeating patterns. Loop 100 % freezes the pattern, lower values let it slowly mutate.
- **DAC Pitch** turns the register into a melody: the steps are quantised to a scale (**Scale**, **Range**) and retune an oscillator (or all).
- Set **Global FM to 0** for a moment to hear the register's pattern clearly, then bring the chaos back.
- Below about **50 Hz** the DAC is taken out of the mix (it would only click) and the panel shows **SLOW**; the register still works as a modulator.
- **Slew** smooths the DAC steps. If the register seems stuck, Clock and Data may be the same oscillator or simple multiples of each other – pick another pair.

### FEEDBACK A / FEEDBACK B
Close the loop: a source (an oscillator, a gate or the DAC) bends the oscillators' FM inputs. This is where real chaos begins – small differences grow and the sound never quite repeats.
- **Source** and **Dest** are *scan* knobs: they sweep across the lit LEDs and crossfade between neighbours. **Click an LED to turn it on or off** – unlit LEDs are skipped. The in-between positions are often the most chaotic.
- **Amount** is the depth in octaves (multiplied by Global FM). Small amounts add life, large amounts add chaos.
- **LIVE / SET** – the LEDs show the live scan position or only the set one. **S** solos and **M** mutes the path (not saved).

### MOD 1 / MOD 2
Pick a source (**FROM**) and a knob to move (**TO**); a click opens all choices as a grid, one row per module, where a dot marks a knob that another modulator already moves. **<** **>** step through the choices one by one so you can try them while listening.
- **Amount** is a share of the target knob's full range (±100 %).
- **Smooth** rounds square or stepped sources (oscillators in LO are ready-made square LFOs).
- A **green ring** on the target knob shows the movement. Hover a MOD panel to see its source and target glow green; hover a modulated knob to see which panel moves it.

### WAVES
Two shapeable waveforms, **W1** and **W2**. Set an oscillator's SQR button to W1 or W2 to use them. **Shape** morphs sine > triangle > square; **Skew** bends it towards a saw, or changes the pulse width of the square. The display shows the set shape (SET) or the live, modulated shape (LIVE).

### ENV 1 DECAY / ENV 2 AHD
Envelopes for hits and swells. ENV 1 is a decay with a **Random** peak height; ENV 2 has Attack, Hold and Decay.
- Trigger them with **TRIG**, MIDI notes **C0** (ENV 1) / **D0** (ENV 2), or **AUTOMATA**.
- **TO** picks the knob to move, **Amount** the depth (negative = the hit moves the target down).
- Both are also MOD sources, so one envelope can move two things.

### AUTOMATA
A 16-cell cellular automaton that makes rhythms. On each clock step (a rising edge of the **Clock** oscillator, divided by **Div**) a new generation is calculated by the **Rule** (Wolfram rules 0–255: 30 = chaotic, 90 = fractal, 110 = complex, 184 = traffic flow…).

**Taps and triggers – how to use them:**
- **Left-click a cell** to choose **Tap 1** (orange frame). Whenever Tap 1 is alive in a new generation, **Trig** fires: ENV 1, ENV 2, both, or RESET of all oscillators.
- **Two rhythms from one automaton:** set **Trig = ENV 1+2**, then **right-click a cell** to choose **Tap 2** (blue frame). Now Tap 1 fires ENV 1 and Tap 2 fires ENV 2. **Right-click the Tap 2 cell again** to link it back to Tap 1 (both envelopes fire together).
- **STEP** steps one generation by hand (MIDI note E0 does the same); **SEED** restarts from a single cell.
- The density of living cells is also a MOD source (AUTOMATA).

### TUNER
A resonant filter that sweeps continuously **LP > BP > HP**, like tuning a radio. **Freq**, **Reso** and **Mode**; **Drift** lets the Drift orbit move it. **CUT −nn dB** in the title means the filter is removing most of the sound.

### OUTPUT
- **TAP** tab: **Tap** picks where in the oscillator chain you listen (OSC 1–6 or ALL, a scan knob). **Click an LED to turn it on or off** – Tap scans only the lit ones. Oscillators below 20 Hz are skipped automatically (they would only click). **OSC / LOGIC / DAC** set the levels of the three sound sources. **SUM / DIFF** selects a plain sum or a difference rectifier (|oscillators − (gates + DAC)|): the two parts cancel when they move in step and reinforce when they don't – rougher, with doubled frequencies. With LOGIC and DAC at 0 it simply rectifies the oscillators. **Volume** is the final level.
- **STEREO** tab: **Spread** makes the right channel a second engine with a slightly different tuning and Drift phase; **Couple** sets how closely it follows the left channel. **MONO** sums both channels for a mono check.

### MIDI
**GATE**: sound only while a note is held (**Attack** / **Release**). **DRONE**: always on (fades in over 4 s). The **trigger octave** (the two lowest octaves) does not play pitches:

| Note | Action |
|---|---|
| C0 | trigger ENV 1 |
| D0 | trigger ENV 2 |
| E0 | step AUTOMATA one generation |
| F0 | RESET all oscillators |

Velocity, mod wheel and aftertouch are available as MOD sources.

## Modulation – a word of advice

**Start carefully – not everything needs to modulate everything.** The core of Avaruusradio already moves on its own (FM chain, feedback, Drift). One modulator with a clear purpose – an envelope opening the Tuner on each hit, a slow LO oscillator sweeping Tap – usually sounds better than every slot in use. Add one, listen, then add the next.

## The top bar

- **Preset menu, < >** – factory sounds; the arrows step through them.
- **SAVE / LOAD** – your own sounds as `.avr` files.
- **HINTS FULL / SUBTLE / OFF** – how much the plugin guides you. FULL = tooltips, dimmed parts and highlights; SUBTLE = no tooltips; OFF = a plain panel.
- **THEME** – colour theme. Remembered for you, not saved with the sound.
- **?** – help: a short explanation on top of every panel. Click anywhere to close.
- **SCOPE** – a floating oscilloscope (see below).
- **MAIN / FLOW / GUIDE / ALL** – the main panel, the signal-flow picture, quick tips, and a plain list of every parameter.

## The scope

- Up to **four traces** (amber, green, blue, white), each with its own source or OFF: OUT L / OUT R (final output), OSC 1–6, GATE A / B, DAC, DRIFT X / Y, ENV 1 / 2, MOD 1 / 2, AUTOMATA.
- **Time** sets the window, **TRIG** locks the picture to the first trace, **AUTO** zooms each trace to its own peak.
- **X/Y**: trace 1 moves the dot sideways, trace 2 up and down. Try two oscillators (Lissajous figures), DRIFT X / DRIFT Y (the chaotic attractor) or OUT L / OUT R (stereo image: a diagonal line = mono).
- **GLOW** (OFF / S / L): afterglow like a phosphor screen.
- Drag the title bar to move it, the lower-right corner to resize. Position, size and settings are remembered.

## When something sounds wrong

See the **GUIDE** tab inside the plugin for quick fixes (clicks → CLEAN, only pops → check the Tuner's CUT, gate STATIC, register stuck, too wild → lower Global FM or Feedback).

---

*Open points for the final version: screenshots, short audio examples per section, a "recipes" section (rhythmic hits with RESET, two-rhythm AUTOMATA, stereo width), and checking every value range against the plugin.*
