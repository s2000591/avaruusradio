#pragma once

#include <juce_core/juce_core.h>
#include <vector>

#include "Parameters.h"

// -----------------------------------------------------------------------------
// Parametrien vihjetekstit (tooltipit) – englanniksi, kuten muukin käyttöliittymä.
// Kaikki tekstit yhdessä paikassa (suunnitelma: "tekstit yhdessä tiedostossa"),
// jotta niitä voi myöhemmin käyttää myös ohjeessa (GUIDE, HOW-IT-WORKS).
// -----------------------------------------------------------------------------
inline juce::String paramHelp (Param p)
{
    // Oskillaattorin numero taajuus-, alue- ja syvyysparametreille.
    for (int i = 0; i < numOscillators; ++i)
    {
        const juce::String n (i + 1);
        if (p == oscFreqParams[static_cast<std::size_t> (i)] && i == numOscillators - 1)
            return "OSC 6 base frequency (50 Hz - 5 kHz): the last carrier in the FM chain and the main voice. "
                   "Always in the audio range. FM, feedback and Drift move it from here.";
        if (p == oscFreqParams[static_cast<std::size_t> (i)])
            return "OSC " + n + " base frequency. LO = slow modulator range (0.05-50 Hz), "
                   "HI = audio range (50 Hz - 5 kHz). FM, feedback and Drift move it from here.";
        if (p == oscRangeParams[static_cast<std::size_t> (i)])
            return "OSC " + n + " range. LO: slow LFO range (0.05-50 Hz, blue ring). "
                   "HI: audio range (50 Hz - 5 kHz).";
        if (p == oscWaveParams[static_cast<std::size_t> (i)])
            return "OSC " + n + " waveform (click to cycle). SQR: the original square. "
                   "W1 / W2: the shape set in the WAVES panel (1 / 2). "
                   "The shape goes to the sound, FM and feedback; logic gates and the register still see the square.";
        if (i < numOscillators - 1 && p == fmDepthParams[static_cast<std::size_t> (i)])
            return "FM depth " + n + " > " + juce::String (i + 2) + ": how many octaves OSC " + n
                   + " pushes OSC " + juce::String (i + 2) + " up and down. 0 = no modulation. "
                   "Multiplied by Global FM.";
    }

    // Skannausjoukkojen kytkimet.
    for (std::size_t k = 0; k < 2; ++k)
    {
        const juce::String fb = (k == 0) ? "A" : "B";
        for (auto sp : fbSourceSelectParams[k])
            if (p == sp)
                return "Click to turn this source on or off for the Feedback " + fb + " scan. "
                       "Lit = scanned, unlit = skipped by the Source knob.";
        for (auto dp : fbDestSelectParams[k])
            if (p == dp)
                return "Click to turn this oscillator's FM input on or off for the Feedback " + fb + " scan. "
                       "Lit = scanned, unlit = skipped by the Dest knob.";
    }
    for (auto tp : tapSelectParams)
        if (p == tp)
            return "Click to turn this point on or off for the Tap scan. Lit = scanned, unlit = skipped by the Tap knob.";

    switch (p)
    {
        case Param::volume:
            return "Output volume. The safety limiter always keeps the output below -1 dBFS.";
        case Param::receiverMode:
            return "Play the station through four pitched receivers. Velocity controls level and colour. "
                   "CC64 holds notes, CC1 lets more interference through. Switch off to hear GATE / DRONE.";
        case Param::gateMode:
            return "GATE: sound only while a note is held. DRONE: always sounding. "
                   "The two lowest octaves (MIDI notes 0-23) never open the gate - they are reserved for triggers.";
        case Param::attack:
            return "Gate attack: how long the sound takes to rise when a note starts (or DRONE is switched on).";
        case Param::release:
            return "Gate release: how long the sound takes to fade after the last note is released (KEYS: per note).";
        case Param::chaos:
            return "Global FM (Chaos): master amount for all FM depths and feedback amounts. "
                   "100 % = knobs as set, 0 % = no modulation, 200 % = double. The quickest way from calm to wild.";
        case Param::tune:
            return "Transposes all six oscillators together (+/- 24 semitones), keeping their ratios.";
        case Param::gateAIn1: case Param::gateAIn2:
            return "Gate A input: the gate reads only the sign of this oscillator (above zero = 1).";
        case Param::gateBIn1: case Param::gateBIn2:
            return "Gate B input: the gate reads only the sign of this oscillator (above zero = 1).";
        case Param::gateAType: case Param::gateBType:
            return "Logic function of the gate: XOR, XNOR, AND, NAND, OR or NOR. The output is a +/-1 square.";
        case Param::oscLevel:
            return "Level of the oscillator sound chosen by Tap.";
        case Param::logicLevel:
            return "Common level of the logic gates (average of Gate A and Gate B). Each gate also has its own Level.";
        case Param::gateALevel:
            return "Level of Gate A alone, before the common Logic level. Turn it down to keep the gate working "
                   "(feedback, register, triggers) without hearing it as much.";
        case Param::gateBLevel:
            return "Level of Gate B alone, before the common Logic level. Turn it down to keep the gate working "
                   "(feedback, register, triggers) without hearing it as much.";
        case Param::dacLevel:
            return "Level of the register DAC (the 8 register bits as a stepped wave).";
        case Param::regClock:
            return "Register clock: every rising edge of this oscillator shifts the register by one step. "
                   "The real clock rate is shown in the Register title row.";
        case Param::regData:
            return "Register data: the sign of this oscillator becomes the new bit at each clock step.";
        case Param::regLoop:
            return "Loop: chance that the register repeats its own pattern instead of reading new Data. "
                   "0 % = always changing, 100 % = locked loop, in between = slowly mutating.";
        case Param::regClockDiv:
            return "Clock divider: the register steps only on every Nth clock edge. "
                   "Slows the register without changing the clock oscillator.";
        case Param::regDataDiv:
            return "Data divider: the Data signal is divided into a slower square (one cycle per N data cycles). "
                   "Higher = longer runs of equal bits, slower-changing patterns.";
        case Param::regLength:
            return "Register length (2-8 bits): Loop recycles only the last Length bits and the DAC reads them "
                   "(2 bits = 4 levels). Short lengths make short, recognisable repeating patterns.";
        case Param::dacPitchTarget:
            return "DAC Pitch: the register plays a melody. The DAC steps are quantised to scale notes and "
                   "transpose the chosen oscillator (or ALL) upwards from its own pitch. OFF = no effect. "
                   "Short Length + high Loop = a repeating melody; Clock Div slows it down.";
        case Param::dacPitchRange:
            return "DAC Pitch range in semitones: the highest DAC step plays the highest scale note within this range "
                   "(12 = one octave). The DAC levels are spread evenly over the scale notes.";
        case Param::dacPitchScale:
            return "Scale for DAC Pitch: CHROM (all semitones), MAJOR, MINOR, PENTA (minor pentatonic), "
                   "5TH (root + fifth), OCT (octaves only).";
        case Param::regSlew:
            return "Slew: smooths the DAC steps, relative to the clock: 0 % = sharp steps, "
                   "100 % = each step just glides into the next. Works the same at any clock rate.";
        case Param::fbASource: case Param::fbBSource:
            return "Feedback source: scans the selected sources (OSC 1-6, GATE A/B, DAC) and crossfades "
                   "between neighbours. Only lit SRC LEDs are scanned: click an LED to turn it on or off.";
        case Param::fbADest: case Param::fbBDest:
            return "Feedback destination: scans the selected oscillators' FM inputs and splits the signal "
                   "between neighbours. Only lit DST LEDs are scanned: click an LED to turn it on or off.";
        case Param::fbAAmount: case Param::fbBAmount:
            return "Feedback depth in octaves (multiplied by Global FM). Feedback closes the loop - "
                   "this is where real chaos starts.";
        case Param::tap:
            return "Where in the oscillator chain you listen: OSC 1-6 or ALL (sum). "
                   "Only lit LEDs are scanned: click an LED to turn it on or off.";
        case Param::driftAmount:
            return "How much the slow chaotic Drift moves the tuning (+/- 6 semitones at 100 %) "
                   "and the feedback scan knobs (+/- 25 %).";
        case Param::driftRate:
            return "Drift Cycle: length of one Drift orbit in seconds (1-15 s). Larger = slower.";
        case Param::aliasMode:
            return "CLEAN: band-limited squares, smoothed FM jumps and softened gate and DAC edges. "
                   "RAW: naive squares, raw jumps and hard edges (aliasing, harsher). "
                   "Hearing clicks or snapping? Try CLEAN first.";
        case Param::tunerFreq:
            return "Tuner frequency: the filter's cutoff / centre (20 Hz - 20 kHz). "
                   "Fully open in LP = no filtering. Turning it down in LP softens crackle and hiss.";
        case Param::tunerReso:
            return "Tuner resonance: emphasis at the tuned frequency (Q 0.5-10). "
                   "High values ring like a radio being tuned.";
        case Param::tunerMode:
            return "Tuner mode: morphs continuously LP > BP > HP "
                   "(low-pass keeps the lows, band-pass a narrow band, high-pass the highs).";
        case Param::tunerDrift:
            return "How much the Drift moves the Tuner frequency (+/- 2 octaves at 100 %). "
                   "Works even when Drift Amount is 0.";
        case Param::mod1Amount: case Param::mod2Amount:
            return "Modulation depth, +/- 100 % of the target knob's full range. "
                   "Negative = the source moves the target the other way.";
        case Param::mod1Smooth: case Param::mod2Smooth:
            return "Smooths the source (0 = raw). Rounds square LFOs and steps, "
                   "and tames fast audio-rate sources.";
        case Param::fmMode:
            return "FM type for the FM chain and feedback. EXP: depth in octaves, the pitch jumps and wanders (classic). "
                   "LIN: linear FM, depth = index; the pitch centre stays, metallic sidebands. "
                   "TZ: through-zero linear FM, the wave may run backwards; stays in tune even when deep. "
                   "LIN and TZ sound smoothest with sine / triangle waves (W1 / W2). Drift always moves the pitch in octaves.";
        case Param::wave1Shape: case Param::wave2Shape:
            return "Waveform shape: 0 % = sine, 50 % = triangle, 100 % = square (trapezoid in between). "
                   "Used by every oscillator set to this wave (W1 / W2).";
        case Param::wave1Skew: case Param::wave2Skew:
            return "Symmetry. Triangle / sine: -100 % = falling saw, 0 = symmetric, +100 % = rising saw. "
                   "Square: pulse width (narrow <-> wide).";
        case Param::mod1From: case Param::mod2From:
            return "Modulation source.";
        case Param::flexRule:
            return "Automaton rule (Wolfram 0-255): how each cell's next state follows from itself and its two neighbours. "
                   "30 = chaotic, 90 = fractal (Sierpinski), 110 = complex, 184 = traffic flow, 150 = symmetric.";
        case Param::flexClock:
            return "Which oscillator clocks the automaton (one generation per rising edge). LO oscillators make slow rhythms.";
        case Param::flexClockDiv:
            return "Clock divider: one generation per N clock edges.";
        case Param::flexTap:
            return "Tap 1 cell (left-click a cell in the AUTOMATA panel): when it is alive in a new generation, Trig fires. "
                   "With Trig = ENV 1+2 it fires ENV 1 only, if Tap 2 has its own cell.";
        case Param::flexTap2:
            return "Tap 2 cell for ENV 2 (right-click a cell in the AUTOMATA panel; right-click it again for LINK). "
                   "Used with Trig = ENV 1+2: two rhythms from the same automaton. LINK = same cell as Tap 1.";
        case Param::flexTrigTarget:
            return "What the automaton triggers: envelopes (ENV 1, ENV 2 or both) or RESET of all oscillators. "
                   "With ENV 1+2, Tap 2 (right-click a cell) can give ENV 2 its own rhythm. "
                   "The live cell density is also the MOD source AUTOMATA.";
        case Param::stereoSpread:
            return "Stereo width: the right channel is a second engine with a slightly different tuning "
                   "(a few cents, opposite on odd and even oscillators) and Drift at a different phase. 0 % = mono.";
        case Param::stereoCoupling:
            return "How closely the right channel follows the left: its FM chain and feedback partly listen to the "
                   "left channel's oscillators. 100 % = same chaos, only the Spread detune differs; "
                   "0 % = free channels that may drift into completely different chaos.";
        case Param::env1Decay: case Param::env2Decay:
            return "Decay time: the envelope falls exponentially and reaches -60 dB in this time.";
        case Param::env2Attack:
            return "Attack time: linear rise from the current level to the peak (a new trigger never jumps to zero).";
        case Param::env2Hold:
            return "Hold time: the envelope stays at its peak before the decay.";
        case Param::env1Random:
            return "Random peak height per trigger: 0 % = every hit full, 100 % = anything from zero to full. "
                   "Keeps repeated hits alive.";
        case Param::env1Target: case Param::env2Target:
            return "Envelope target (the same list as in MOD). The envelope is also a MOD source, so it can move a second target.";
        case Param::env1Amount: case Param::env2Amount:
            return "Envelope depth, +/- 100 % of the target knob's full range. Negative = the hit moves the target down. "
                   "The hit is added after the knob smoothing, so fast envelopes stay sharp.";
        case Param::mod1To: case Param::mod2To:
            return "Modulation target.";

        // --- v4 build 1: logiikka ja rekisteri
        case Param::gateADiv: case Param::gateBDiv:
            return "Divider for the gate's In 2 (1:1, /2, /4, /8, /16): the gate compares In 1 with a sub-octave of In 2. "
                   "Same oscillator in both inputs + /4 = the oscillator against itself two octaves down: deep, rhythmic pulses.";
        case Param::regClockSrc:
            return "Register clock source. OSC: the Clock oscillator (MAIN tab). GATE A / GATE B: rising edges of a gate. "
                   "MIDI: every played note steps the register (like the STEPS MIDI clock). "
                   "SYNC: DAW tempo with the Sync division (free-running at the host tempo when stopped).";
        case Param::regSyncDiv:
            return "Note division for the SYNC clock source (8 bars ... 1/16 triplets).";
        case Param::regDataSrc:
            return "Register data source. OSC: the Data oscillator (MAIN tab). GATE A / GATE B: the gate output becomes the new bit.";
        case Param::regLoopMode:
            return "Loop mode. LOCK: a bit that is not recycled comes from Data. "
                   "XOR: it is Data XOR the last bit, so the pattern evolves from its own history.";
        case Param::regMode:
            return "DIGITAL: the register stores bits. ANALOG: every stage stores the real value of the data "
                   "(W1 / W2 waveforms give smooth values; square waves behave like DIGITAL) - an analog shift register "
                   "whose DAC plays stepped, voltage-like melodies.";
        case Param::regBitOut:
            return "Bit output: which register stage (1 = newest, 8 = oldest) feeds the REG BIT mod source and Bit Trig.";
        case Param::regBitTrig:
            return "When the chosen bit rises 0 -> 1: trigger an envelope, RESET all oscillators, or step the AUTOMATA "
                   "(the register then clocks the Trigger panel and through it LFO STEPS).";
        case Param::fbALogic: case Param::fbBLogic:
            return "Feedback into logic: the path's Source signal is added to what the gates and the register see before "
                   "the 0/1 decision. Low = no effect, high = the feedback flips bits and breaks the logic patterns. "
                   "Works even with Amount at 0.";

        // --- v4 build 2: modulaattorit
        case Param::lfo1ModeV4: case Param::lfo2ModeV4:
            return "LFO mode. PENDULUM: a double pendulum - Energy from gentle swinging to wild chaos with flips, "
                   "Ratio = mass ratio, X / Y = the two arms. LORENZ: the Lorenz attractor - Chaos sets how wild, "
                   "View turns Y from the side view to the top view.";
        case Param::env1ModeV4: case Param::env2ModeV4: case Param::env3ModeV4: case Param::env4ModeV4:
            return "Envelope mode. S&H: every trigger samples the Source and holds it; Slew glides to the new value, "
                   "Keep = chance to keep the old value (slow mutation).";
        case Param::env1ShSource: case Param::env2ShSource: case Param::env3ShSource: case Param::env4ShSource:
            return "S&H source: what is sampled on each trigger. NOISE = random values; sampling chaos (DRIFT, LFO, OSC) "
                   "gives chaotic but stepped melodies.";
        case Param::trigMode:
            return "Trigger mode: AUTOMATA, COMPARE (threshold), LIFE (Game of Life), EUCLID (even rhythms), CHANCE (coin flip).";
        case Param::trigClockSrc:
            return "Clock for AUTOMATA, LIFE, EUCLID and CHANCE. OSC: the Clock oscillator. SYNC: DAW tempo (Sync division). "
                   "MIDI: every played note. GATE A / GATE B: gate rising edges. Div divides every source.";
        case Param::trigSyncDiv:
            return "Note division for the SYNC clock.";
        case Param::trigCmpSource:
            return "COMPARE source: any continuous signal. Slow chaos (DRIFT) gives rare, organically irregular hits.";
        case Param::trigThreshold:
            return "COMPARE threshold (-100 ... +100 %). SINGLE: A when the source rises above it, B when it falls below. "
                   "WINDOW: the centre of the window.";
        case Param::trigHyst:
            return "COMPARE hysteresis: a dead band around the threshold, so a trembling signal does not chatter.";
        case Param::trigWindow:
            return "COMPARE window width. 0 = SINGLE threshold. Above 0 = WINDOW: A when the source enters the window, "
                   "B when it leaves.";
        case Param::trigSteps:
            return "EUCLID steps in the pattern (1-16).";
        case Param::trigHits:
            return "EUCLID hits spread as evenly as possible over the steps.";
        case Param::trigRotate:
            return "EUCLID rotation: shifts where the pattern starts.";
        case Param::trigChance:
            return "CHANCE: probability that a clock pulse goes to A (otherwise to B).";
        case Param::driftType:
            return "Drift chaos type: SLOTH (original), TRIPLE (fast + medium + glacial), HYPER (two coupled orbits), "
                   "JERK (sharper turns), WELL (calm stretches and sudden jumps).";
        case Param::driftCharacter:
            return "Drift character: how wild the chosen chaos system is. 50 % = the classic setting.";
        case Param::osc1Pan: case Param::osc2Pan: case Param::osc3Pan:
        case Param::osc4Pan: case Param::osc5Pan: case Param::osc6Pan:
            return "Pan of this oscillator in the mix (after Tap). Centre = the sound as before. "
                   "Works with Spread: the left and right engines weight the oscillator differently.";
        case Param::tunerType:
            return "Tuner type. SVF: LP / BP / HP filter. PLL: radio tuner - Freq (Tune) picks the station, a PLL locks onto it; "
                   "Reso (Capture) = narrow and stable -> wide and slipping; Mode (Output) = station -> heterodyne -> locked oscillator.";
        case Param::rx1Type: case Param::rx2Type:
            return "Effect type for this RX slot (after the MIDI gate, before the safety chain). OFF = untouched.";
        case Param::rx1Mix: case Param::rx2Mix:
            return "Dry / effect balance of the RX slot.";
        case Param::rx1A: case Param::rx2A: case Param::rx1B: case Param::rx2B:
            return "Effect control; its name and meaning depend on the effect type (see the knob label).";
        case Param::driftSpread:
            return "Drift spread: 0 % = X and Y follow the same path, 50 % = the system's own X / Y (classic), "
                   "100 % = Y from a third, more independent variable.";
        default:
            return {};
    }
}

// -----------------------------------------------------------------------------
// GUIDE-välilehden teksti (M-34): yksi sivu vinkkejä, kehityksen aikana
// löydetyt ongelmakohdat ratkaisuineen. Englanniksi kuten muukin UI.
// -----------------------------------------------------------------------------
struct GuideSection
{
    const char* heading;
    std::vector<const char*> bullets;
};

inline const std::vector<GuideSection>& guideSections()
{
    static const std::vector<GuideSection> sections {
        { "GETTING STARTED", {
            "Play a note to open the sound, or switch MIDI to DRONE for a continuous sound. "
            "The two lowest octaves (MIDI notes 0-23) are reserved and don't open the gate.",
            "Start from a factory sound and change one knob at a time. OSC 6 is the main voice: "
            "its frequency changes the sound most.",
            "Global FM is the quickest way from calm to wild. At 0 % all FM and feedback stop.",
            "Tap chooses where in the oscillator chain you listen. Osc / Logic / DAC set the levels "
            "of the three sound sources.",
            "Feedback A/B closes the loop. Start with small Amounts." } },
        { "EASY TO MISS", {
            "The LEDs of Tap and Feedback (SRC / DST) are switches. Click an LED to turn it on or off: the scan "
            "knob sweeps only the lit ones. Turning most of them off is the quickest way to focus a scan on two "
            "or three points.",
            "AUTOMATA: with Trig = ENV 1+2, right-click a cell to give ENV 2 its own Tap 2 (blue) - two rhythms "
            "from one automaton. Right-click it again to link back.",
            "Trigger octave: MIDI notes C0 / D0 fire ENV 1 / 2, E0 steps AUTOMATA, F0 resets the oscillators.",
            "Hover an oscillator to see where its signal goes. Hover a MOD, ENV or AUTOMATA panel to see its "
            "source and target glow green; hover a modulated knob to see what moves it.",
            "The < > buttons next to the menus step through the choices while you listen.",
            "RND rolls a new oscillator section. There is no undo: save a sound you like first.",
            "S (solo) and M (mute) are listening tools and are not saved." } },
        { "READING THE PANEL", {
            "A dimmed panel or knob is not heard right now. Hover it to see why.",
            "Gate title: ... Hz shows how fast the gate output changes. STATIC means it never "
            "changes, so it makes no sound.",
            "Register title: CLOCK ... Hz and the 8 bit LEDs. Bits that don't move = no sound from the DAC.",
            "Tuner title: CUT -nn dB means the filter removes most of the sound.",
            "LIMIT lights when the safety limiter is working.",
            "The wide band around an oscillator knob shows how far FM, feedback and Drift are throwing its pitch right now.",
            "The four boxes on a gate are its live truth table: filled = output 1, and the bar shows how often that input pair occurs.",
            "FLOW shows which routes are in use right now, and what each modulator moves.",
            "S (solo) and M (mute) pulse while on." } },
        { "WHEN SOMETHING SOUNDS WRONG", {
            "Clicks or snapping -> switch to CLEAN. In RAW, slow gates and DAC steps click. "
            "On the register, Slew also helps.",
            "Only pops, or very quiet -> check the Tuner: is there a CUT reading? Raise Freq, "
            "move Mode towards LP or lower Tuner Drift.",
            "Booming bass with the Tuner in BP at a low Freq -> raise Freq or lower Reso.",
            "No FM arrows, nothing moves -> Global FM is at 0 %.",
            "Gate shows STATIC -> its inputs never combine into a change for this logic type. "
            "Try other inputs or another type.",
            "Register gives low bass bursts, then silence -> Data is much slower than Clock and Loop "
            "is high. Speed up Data or lower Loop.",
            "Register stuck -> Clock and Data are the same oscillator, or Data is a multiple of Clock. "
            "Pick another pair.",
            "A gate or the DAC only ticks -> its oscillators are in LO (LFO range). The ticks are "
            "rhythm, not tone. Use HI for a tone.",
            "Too wild, just noise -> lower Global FM or the Feedback Amounts, or turn Drift down.",
            "LIMIT is often lit -> lower Volume or the Osc / Logic / DAC levels." } },
        { "SAFETY", {
            "The output always passes a safety chain (DC blocker, limiter at -1 dBFS, hard clip) that "
            "cannot be switched off. Still, start at a low volume when exploring: this instrument can "
            "jump from quiet to loud." } },
    };
    return sections;
}
