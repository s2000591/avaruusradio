#!/usr/bin/env python3
"""Avaruusradion v4-tehdaspresettien lähde.

Jokainen preset on kirjoitettu tähän oikeina arvoina (Hz, ms, oktaavia, %).
    python3 tools/make_presets.py > spec.txt
    AvaruusradioTests --make spec.txt factory-presets/v4
tekee niistä .avr-tiedostot. Tiedostonimi on "Ryhmä - Nimi.avr".
Volume tulee tiedostosta tools/preset_levels.json (mitattu taso), muuten 1.0.
"""
import json, os, sys

here = os.path.dirname(os.path.abspath(__file__))
try:
    LEVELS = json.load(open(os.path.join(here, "preset_levels.json"), encoding="utf-8"))
except FileNotFoundError:
    LEVELS = {}

PRESETS = []

# --- Apufunktiot: yksi panelista kerrallaan ------------------------------------------------
def osc(*six):
    """(taajuus, aalto) tai (taajuus, aalto, 'LO'). Alle 50 Hz menee LO-alueelle itsestään."""
    d = {}
    for i, o in enumerate(six, 1):
        f, wave = o[0], (o[1] if len(o) > 1 else "SQR")
        low = len(o) > 2 or f < 50
        assert not (i == 6 and low), "OSC 6 on aina HI"
        d["oscRange" if i == 1 else f"osc{i}Range"] = "LO" if low else "HI"
        d["frequency" if i == 1 else f"osc{i}Freq"] = f
        d[f"osc{i}Wave"] = wave
    return d

def fm(a=0, b=0, c=0, d=0, e=0, chaos=100, mode="EXP"):
    return {"fmDepth12": a, "fmDepth23": b, "fmDepth34": c, "fmDepth45": d, "fmDepth56": e, "chaos": chaos, "fmMode": mode}

def waves(s1=0, k1=0, s2=50, k2=0, width=50):
    return {"wave1Shape": s1, "wave1Skew": k1, "wave2Shape": s2, "wave2Skew": k2, "pulseWidth": width}

SRC = {"O1": 0, "O2": 12.5, "O3": 25, "O4": 37.5, "O5": 50, "O6": 62.5, "GA": 75, "GB": 87.5, "DAC": 100}
def _scan(v, table): return table[v] if isinstance(v, str) else v
def fb(k, src, dst, amount, logic=0):
    return {f"fb{k}Source": _scan(src, SRC), f"fb{k}Dest": (dst - 1) * 20, f"fb{k}Amount": amount, f"fb{k}Logic": logic}

def gate(k, a, kind, b, div="1:1", level=100):
    return {f"gate{k}In1": f"OSC {a}", f"gate{k}In2": f"OSC {b}", f"gate{k}Type": kind, f"gate{k}Div": div, f"gate{k}Level": level}

def reg(clock, data, loop=0, length=8, slew=0, pitch="OFF", rng=12, scale="PENTA", cdiv="1:1", ddiv="1:1",
        csrc="OSC", dsrc="OSC", sync="1/8", loopmode="LOCK", mode="DIGITAL", bit=8, trig="OFF"):
    return {"regClock": f"OSC {clock}", "regData": f"OSC {data}", "regLoop": loop, "regLength": str(length), "regSlew": slew,
            "dacPitchTarget": pitch, "dacPitchRange": rng, "dacPitchScale": scale, "regClockDiv": cdiv, "regDataDiv": ddiv,
            "regClockSrc": csrc, "regDataSrc": dsrc, "regSyncDiv": sync, "regLoopMode": loopmode, "regMode": mode,
            "regBitOut": bit, "regBitTrig": trig}

def mix(tap="ALL", o=100, l=0, d=0, mode="SUM", levels=None, pans=None):
    r = {"tap": 100 if tap == "ALL" else (tap - 1) * 16.6667, "oscLevel": o, "logicLevel": l, "dacLevel": d, "mixMode": mode}
    for i, v in enumerate(levels or [], 1): r[f"osc{i}Level"] = v
    for i, v in enumerate(pans or [], 1): r[f"osc{i}Pan"] = v
    return r

def drift(amount, cycle=8, kind="SLOTH", char=50, spread=50):
    return {"driftAmount": amount, "driftRate": cycle, "driftType": kind, "driftCharacter": char, "driftSpread": spread}

def tuner(freq, reso=15, mode=0, dr=0, pll=False):
    return {"tunerFreq": freq, "tunerReso": reso, "tunerMode": mode, "tunerDrift": dr, "tunerType": "PLL" if pll else "SVF"}

def mod(k, src, to, amount, smooth=20):
    return {f"mod{k}From": src, f"mod{k}To": to, f"mod{k}Amount": amount, f"mod{k}Smooth": smooth}

def env(k, mode, to, amount, att=5, hold=0, dec=400, rand=0, sh="NOISE"):
    return {f"env{k}ModeV4": mode, f"env{k}Target": to, f"env{k}Amount": amount, f"env{k}Attack": att, f"env{k}Hold": hold,
            f"env{k}Decay": dec, f"env{k}Random": rand, f"env{k}ShSource": sh}

def lfo(k, mode, to, amount, rate=0.2, div=None, shape=0, morph=25, trig="OFF", clock="RATE", steps=None):
    r = {f"lfo{k}ModeV4": mode, f"lfo{k}Target": to, f"lfo{k}Amount": amount, f"lfo{k}Rate": rate, f"lfo{k}Shape": shape,
         f"lfo{k}Morph": morph, f"lfo{k}Trig": trig, f"lfo{k}Clock": clock}
    if div: r.update({f"lfo{k}Sync": "SYNC", f"lfo{k}Div": div})
    if steps:
        r[f"lfo{k}Length"] = len(steps)
        for i, v in enumerate(steps, 1): r[f"lfo{k}Step{i}"] = v
    return r

def trig(mode, dest, src="SYNC", div="1/8", osc=1, cdiv="1:1", **more):
    """more: rule, tap, tap2, hits, steps, rotate, chance, source, threshold, hyst, window"""
    names = {"rule": "flexRule", "tap": "flexTap", "tap2": "flexTap2", "hits": "trigHits", "steps": "trigSteps",
             "rotate": "trigRotate", "chance": "trigChance", "source": "trigCmpSource", "threshold": "trigThreshold",
             "hyst": "trigHyst", "window": "trigWindow"}
    r = {"trigMode": mode, "trigDest": dest, "trigClockSrc": src, "trigSyncDiv": div, "flexClock": f"OSC {osc}", "flexClockDiv": cdiv}
    r.update({names[k]: v for k, v in more.items()})
    return r

def rx(k, kind, m=50, a=50, b=50):
    return {f"rx{k}Type": kind, f"rx{k}Mix": m, f"rx{k}A": a, f"rx{k}B": b}

def stereo(spread, couple=40): return {"stereoSpread": spread, "stereoCoupling": couple}
DRONE = {"gateMode": "DRONE", "attack": 400, "release": 1500}
KEYS = {"receiverMode": "KEYS", "attack": 60, "release": 900}
RAW = {"aliasMode": "RAW"}

def P(category, name, *parts, corners=None):
    d = dict(DRONE) if category != "Keys" else dict(KEYS)
    for p in parts: d.update(p)
    PRESETS.append((category, name, d, corners or []))

S, W, V = "SQR", "W1", "W2"

# ============================================================================================
# DRONES: pitkiä, soinnillisia pohjia
# ============================================================================================
P("Drones", "Lagrange Point", osc((55, W), (82.5, W), (110, W), (165, V), (220, W), (330, W)), fm(0.05, 0.05, 0.08, 0.05, 0.05, mode="LIN"), waves(58, 0, 50),
  mix("ALL", levels=[72, 95, 89, 71, 71, 59], pans=[0, -30, 30, -60, 60, 0]), drift(18, 12), tuner(2880, 20, 0, 25),
  lfo(1, "SWELL", "TUNER FREQ", 14, 0.07, shape=50, morph=60), rx(1, "EME", 35, 40, 50), stereo(25))
P("Drones", "Monolith Hum", osc((50, S), (50.4, S), (75, S), (100.3, S), (150, S), (201, S)), fm(chaos=0), waves(width=38),
  mix("ALL", levels=[100, 100, 70, 60, 40, 25]), tuner(1020, 35, 0, 20), drift(12, 15, "WELL"), lfo(2, "CLASSIC", "PULSE WIDTH", 25, 0.06), stereo(35, 20))
P("Drones", "Solar Sail", osc((110, V), (165, V), (220, V), (277.2, V), (330, V), (440, V)), fm(0, 0.03, 0.03, 0.03, 0.03, mode="TZ"), waves(38, 0, 50, 70),
  mix("ALL", levels=[68, 89, 84, 71, 77, 63], pans=[-20, 20, -50, 50, -80, 80]), tuner(2240, 30, 0, 40), drift(25, 10, "TRIPLE"),
  lfo(1, "BEZIER", "WAVE 2 SKEW", 35, 0.11, shape=60, morph=40), lfo(2, "SWELL", "TUNER FREQ", 18, 0.05, shape=40), rx(2, "WHISTLER", 30, 30, 60))
P("Drones", "Cryosleep", osc((65.4, W), (98, W), (130.8, W), (196, W), (261.6, W), (392, W)), fm(chaos=60, e=0.1, mode="LIN"), waves(48, 15, 65, 40),
  mix("ALL", levels=[72, 84, 84, 71, 63, 50]), env(3, "LOOP", "TUNER FREQ", 22, 4000, 300, 5000, 40), tuner(780, 12), drift(15, 14),
  rx(1, "EME", 45, 60, 70), stereo(40, 30))
P("Drones", "Cathedral of Dust", osc((73.4, V), (110, V), (146.8, V), (220, V), (293.7, W), (440, W)), fm(0.1, 0.1, 0.1, 0.15, 0.2, mode="LIN"), waves(38, 0, 60, -40),
  mix("ALL", levels=[64, 95, 84, 77, 71, 63], pans=[0, -40, 40, -70, 70, 0]), tuner(3840, 25, 15, 30), drift(20, 9, "WELL"),
  env(3, "LOOP", "GLOBAL FM", 20, 5000, 0, 4000, 50), rx(1, "WHISTLER", 40, 60, 40), rx(2, "EME", 35, 70, 40))
P("Drones", "Tidal Lock", osc((0.13, W), (55, V), (82.4, V), (110.3, V), (164.8, V), (220.6, V)), fm(0.25, 0.04, 0.04, 0.04, 0.04), waves(38, 0, 45, 50),
  mix("ALL", levels=[0, 100, 89, 84, 71, 63]), tuner(1600, 40, 0, 0), mod(1, "OSC 1", "TUNER FREQ", 18, 600), drift(10, 15), rx(1, "DEMUX", 35, 40, 50), stereo(30))
P("Drones", "Low Earth Choir", osc((130.8, W), (196, W), (261.6, W), (329.6, W), (392, W), (523.3, W)), fm(0.02, 0.02, 0.02, 0.02, 0.02), waves(73, 20, 65, 40),
  mix("ALL", levels=[68, 89, 84, 77, 71, 63], pans=[-60, 60, -30, 30, -90, 90]), lfo(1, "LORENZ", "TUNE", 1.0, 0.8, shape=60), tuner(4480, 45, 35, 30),
  drift(22, 7, "HYPER"), rx(1, "EME", 50, 30, 60), stereo(50, 20))
P("Drones", "Iron Nebula", osc((55, S), (82.7, S), (110.5, S), (55.2, V), (165, S), (110, V)), fm(0, 0.15, 0, 0.2, 0.3, mode="LIN"), waves(38, 0, 70, 30, 30),
  mix("ALL", 70, 30, levels=[72, 84, 77, 95, 63, 77]), gate("A", 1, "XOR", 2, level=70), gate("B", 3, "XNOR", 5, level=50), tuner(1340, 30, 0, 30),
  drift(18, 11, "JERK"), lfo(2, "PENDULUM", "TUNER FREQ", 12, 0.25, shape=55, morph=50), stereo(25))
P("Drones", "Helium Organ", osc((110, W), (220, W), (330, W), (440, W), (660, W), (880, W)), fm(chaos=0), waves(43, 15, 65, 40), stereo(35, 40),
  mix("ALL", levels=[64, 95, 77, 71, 55, 50], pans=[0, -25, 25, -50, 50, 0]), env(1, "S&H", "TAP", -18, dec=900, sh="LFO 1 X"), lfo(1, "BEZIER", "TUNER FREQ", 15, 0.15, shape=50, trig="ENV 1"),
  tuner(4800, 10), rx(1, "EME", 30, 20, 30), rx(2, "DEMUX", 30, 55, 30), drift(10, 13))
P("Drones", "Dark Side Relay", osc((0.4, S), (61.7, S), (92.5, S), (123.5, S), (185, S), (61.9, S)), fm(0, 0.3, 0.2, 0.2, 0.35), waves(width=25),
  mix(6, 80, 0, 35), reg(1, 3, 60, 6, 70), mod(1, "DAC", "PULSE WIDTH", 30, 300), tuner(1220, 45, 0, 20), drift(20, 10), rx(1, "AGC", 50, 30, 15), rx(2, "EME", 30, 50, 50))
P("Drones", "Saturnian Rings", osc((98, V), (147, V), (196.5, V), (294, V), (392.5, V), (588, V)), fm(0.05, 0.1, 0.05, 0.1, 0.1, mode="TZ"), waves(38, 0, 30, 0),
  mix("ALL", levels=[68, 89, 84, 77, 67, 59], pans=[-90, 90, -60, 60, -30, 30]), lfo(1, "CLASSIC", "WAVE 2 SHAPE", 30, 0.09, morph=25), lfo(2, "CLASSIC", "RX 1 A", 25, 0.05),
  rx(1, "DFS", 40, 75, 70), rx(2, "EME", 35, 45, 60), tuner(5760, 15, 0, 20), drift(15, 12, "TRIPLE"))
P("Drones", "Basalt", osc((51.9, S), (52.1, V), (77.8, S), (103.8, S), (155.6, V), (207.6, S)), fm(0.1, 0, 0.1, 0, 0.15, mode="LIN"), waves(0, 0, 100, 40, 45), RAW,
  mix("ALL", mode="DIFF", levels=[100, 90, 60, 50, 40, 20]), tuner(830, 40, 0, 15), drift(14, 14, "WELL", 70), env(4, "BOUNCE", "TUNER FREQ", 14, hold=700, dec=600, rand=30),
  lfo(1, "SWELL", "OSC LEVEL", -15, 0.1, trig="ENV 4"))
P("Drones", "Perigee", osc((82.4, W), (123.5, W), (164.8, W), (246.9, W), (329.6, W), (493.9, W)), fm(0, 0, 0.05, 0.05, 0.08, mode="TZ"), waves(53, 0, 65, 40),
  mix("ALL", levels=[72, 89, 84, 71, 63, 55]), fb("A", "O6", 3, 0.12), tuner(3520, 30, 50, 50), drift(35, 6, "SLOTH", 60), lfo(1, "PENDULUM", "TUNER MODE", 20, 0.2, shape=40), stereo(45, 25), rx(1, "EME", 40, 55, 40))
P("Drones", "Deep Field", osc((58.3, V), (87.3, W), (116.5, V), (174.6, W), (233.1, V), (349.2, W)), fm(0.08, 0.08, 0.08, 0.08, 0.08, mode="LIN"), waves(38, 0, 40, -60),
  mix("ALL", levels=[72, 89, 77, 77, 63, 59]), lfo(1, "LORENZ", "TUNER FREQ", 16, 0.6, shape=55), lfo(2, "BEZIER", "GLOBAL FM", 20, 0.08, shape=70, morph=60), tuner(1920, 25),
  drift(20, 9, "HYPER"), rx(1, "WHISTLER", 35, 80, 50), rx(2, "EME", 45, 80, 60), stereo(40))

# ============================================================================================
# ATMOSPHERES: muuttuvia maisemia
# ============================================================================================
P("Atmospheres", "Ganymede Wind", osc((0.3, W), (1.7, V), (900, V), (2400, W), (310, V), (1450, V)), fm(1.2, 1.4, 1.0, 1.2, 2.2), waves(0, 0, 50), mix(6),
  tuner(900, 55, 50, 60), drift(40, 7, "TRIPLE"), lfo(1, "SWELL", "TUNER FREQ", 22, 0.12, shape=70, morph=70), rx(1, "EME", 30, 30, 70), stereo(60, 10))
P("Atmospheres", "Methane Rain", osc((7.3, V), (0.21, W), (1800, W), (3100, W), (2300, W), (1200, W)), fm(0.4, 1.5, 1.2, 0.9, 1.4), waves(0), mix(6, 70),
  env(1, "S&H", "OSC 6 FREQ", 30, dec=30, rand=20), trig("CHANCE", "ENV 1+2", "SYNC", "1/16", chance=45), env(2, "AHD", "OSC LEVEL", 45, 1, 5, 120), rx(1, "EME", 55, 15, 60), rx(2, "SFERICS", 30, 40, 60),
  tuner(3000, 20, 30), stereo(70, 0), {"oscLevel": 25})
P("Atmospheres", "Aurora Over Titan", osc((0.08, W), (220, W), (330, W), (440, W), (554, W), (660, W)), fm(0.1, 0.05, 0.08, 0.1, 0.15, mode="TZ"), waves(10), mix("ALL", levels=[0, 80, 70, 60, 50, 50], pans=[0, -80, 80, -40, 40, 0]),
  lfo(1, "LORENZ", "TAP", 20, 1.2, shape=70), lfo(2, "LORENZ", "TUNER FREQ", 20, 0.7, shape=50), tuner(1600, 40, 40, 30), rx(1, "WHISTLER", 50, 90, 70), rx(2, "EME", 50, 65, 70), drift(30, 8), stereo(50))
P("Atmospheres", "Abandoned Observatory", osc((0.17, V), (74, S), (111, S), (0.9, W), (148, V), (222, V)), fm(0, 0.2, 0, 0.4, 0.3), waves(0, 0, 60, 30), mix("ALL", 80, 20, levels=[0, 80, 70, 0, 60, 50]),
  gate("A", 2, "AND", 3, "/4"), env(4, "BOUNCE", "TUNER FREQ", 35, hold=900, dec=900, rand=25), trig("COMPARE", "ENV 4", source="LFO 2 X", threshold=40), lfo(2, "BEZIER", "TUNER RESO", 25, 0.25, shape=40, morph=70),
  tuner(1200, 50, 10), rx(1, "EME", 50, 70, 60), rx(2, "AGC", 40, 25, 30), drift(25, 9, "WELL"))
P("Atmospheres", "Ocean Under Ice", osc((0.11, W), (0.43, W), (124, W), (186, W), (1700, V), (2600, V)), fm(0.8, 0.4, 0.2, 2.5, 2.0), waves(38, 0, 50), mix("ALL", levels=[0, 0, 100, 89, 45, 50]),
  tuner(840, 30, 0, 50), drift(35, 11), lfo(1, "SWELL", "TUNER FREQ", 25, 0.09, shape=60, morph=80), rx(1, "WHISTLER", 60, 100, 20), rx(2, "EME", 40, 90, 50), stereo(55, 10))
P("Atmospheres", "Starlight Interference", osc((1.1, W), (523, W), (784, W), (1046, W), (1568, W), (2093, W)), fm(0.03, 0.05, 0.05, 0.1, 0.1, mode="LIN"), waves(0), mix("ALL", 60, levels=[0, 60, 70, 60, 40, 30], pans=[0, -100, 100, -60, 60, 0]),
  env(1, "S&H", "TUNER FREQ", 25, dec=1400, sh="DRIFT X"), lfo(1, "CLASSIC", "GLOBAL FM", 30, 0.33, shape=10, trig="ENV 1"), tuner(1800, 60, 50), rx(1, "EME", 60, 50, 80), drift(30, 5, "HYPER"), stereo(60, 0))
P("Atmospheres", "Jungle Moon", osc((3.1, V), (0.7, W), (1300, W), (2.3, S), (2100, W), (3200, W)), fm(1.0, 2.0, 0.6, 1.2, 1.3), waves(0, 0, 60, 50), mix("ALL", 60, levels=[0, 0, 50, 0, 50, 45], pans=[0, 0, -70, 0, 70, 0]),
  trig("LIFE", "ENV 1+2", "OSC", osc=1, source="OSC 1", threshold=35), env(1, "DECAY", "OSC 5 FREQ", 25, dec=180, rand=60), env(2, "AHD", "FM 5>6", 35, 10, 40, 300), tuner(2500, 35, 45, 30),
  rx(1, "EME", 45, 10, 50), rx(2, "JAMMER", 12, 30, 80), drift(30, 6, "JERK"), stereo(70, 0))
P("Atmospheres", "Weightless", osc((0.05, W), (146.8, W), (220, W), (293.7, W), (370, W), (440, W)), fm(0.04, 0.03, 0.03, 0.05, 0.05), waves(43), mix("ALL", levels=[0, 95, 89, 77, 71, 67], pans=[0, -40, 40, -80, 80, 0]),
  lfo(1, "SWELL", "OSC LEVEL", -25, 0.1, shape=40, morph=50), lfo(2, "PENDULUM", "TUNER FREQ", 14, 0.15, shape=35, morph=40), tuner(1800, 20, 0, 20), rx(1, "EME", 55, 45, 45), rx(2, "SSB", 20, 51, 40), drift(18, 13), stereo(45))
P("Atmospheres", "Magnetic Storm", osc((0.6, S), (4.7, V), (130, S), (2900, V), (88, S), (740, V)), fm(1.5, 1.8, 2.4, 1.6, 2.1, 120), waves(0, 0, 70, 20), mix(6, 75, 20), fb("A", "O6", 2, 0.6), gate("A", 3, "XOR", 5),
  tuner(800, 45, 40, 70), drift(60, 4, "JERK", 70, 80), rx(1, "SFERICS", 45, 60, 40), rx(2, "AGC", 45, 60, 30), lfo(1, "BEZIER", "FB A AMOUNT", 25, 0.3, shape=60, morph=80), stereo(65, 0))
P("Atmospheres", "Night Shift on Ceres", osc((59.8, S), (120, V), (0.5, S), (180, V), (359, V), (1000, W)), fm(0, 0.1, 0, 0, 0.02, mode="LIN"), waves(38, 0, 80, 0, 20), mix("ALL", levels=[60, 71, 0, 55, 45, 35]),
  env(4, "BOUNCE", "OSC 6 FREQ", 20, hold=300, dec=150, rand=20), trig("CHANCE", "ENV 4", "SYNC", "1/2", chance=35), env(2, "AHD", "TUNER FREQ", 30, 2000, 1000, 3000), lfo(1, "BEZIER", "TUNE", 2, 0.1, shape=50, trig="ENV 2"),
  tuner(1400, 25, 0, 20), rx(1, "EME", 45, 35, 50), rx(2, "LINK", 30, 70, 20), drift(15, 12))
P("Atmospheres", "Chrysalis", osc((0.23, W), (0.61, W), (164.8, V), (247, V), (329.6, V), (494, V)), fm(0.6, 0.5, 0.15, 0.15, 0.2, 80, "TZ"), waves(0, 0, 20, 0), mix("ALL", levels=[0, 0, 90, 70, 60, 40]),
  lfo(1, "BEZIER", "WAVE 2 SHAPE", 45, 0.13, shape=60, morph=50), lfo(2, "SWELL", "GLOBAL FM", 30, 0.07, shape=50, morph=60), mod(1, "DRIFT X", "FM 5>6", 15, 200), tuner(2600, 25, 0, 35), drift(40, 9, "TRIPLE"), rx(2, "EME", 45, 60, 55), stereo(50, 20))
P("Atmospheres", "Derelict Ship", osc((0.27, S), (50.5, S), (67, V), (0.07, W), (101, S), (134, V)), fm(0, 0.5, 0, 0.6, 0.5), waves(38, 0, 90, 10, 15), mix("ALL", 75, 25, levels=[0, 100, 89, 0, 77, 71]), gate("B", 2, "NOR", 5, "/2"),
  env(1, "DECAY", "TUNER RESO", 45, dec=2500, rand=40), trig("CHANCE", "ENV 1+2", "SYNC", "1/4", chance=25), env(2, "AHD", "TUNER FREQ", -25, 30, 200, 1800), tuner(960, 40, 0, 40), rx(1, "EME", 50, 85, 70), rx(2, "DFS", 30, 50, 40), drift(30, 10, "WELL"), stereo(35))
P("Atmospheres", "Slow Supernova", osc((0.06, W), (65, V), (97.5, V), (130, V), (195, V), (260, V)), fm(0.1, 0.3, 0.3, 0.4, 0.5, 100, "LIN"), waves(38, 0, 50, 50), mix("ALL", levels=[0, 95, 89, 84, 77, 71]),
  env(3, "LOOP", "GLOBAL FM", 45, 5000, 1000, 8000, 30), env(2, "AHD", "TUNER FREQ", 30, 3000, 500, 5000), trig("COMPARE", "ENV 2", source="ENV 3", threshold=50), tuner(900, 20, 0, 20), rx(1, "EME", 45, 70, 60), drift(20, 14), stereo(45))
P("Atmospheres", "Particle Shower", osc((11, V), (1.9, W), (1500, W), (4000, W), (2700, W), (3600, W)), fm(0.8, 1.6, 1.4, 1.1, 1.0), waves(0), mix(6, 30), env(1, "DECAY", "OSC LEVEL", 60, dec=45, rand=70), env(2, "S&H", "OSC 6 FREQ", 45, dec=5),
  trig("AUTOMATA", "ENV 1+2", "SYNC", "1/16T", rule=30, tap=8, tap2=5), tuner(4000, 30, 70), rx(1, "EME", 50, 25, 50), rx(2, "WHISTLER", 40, 60, 90), stereo(80, 0), drift(20, 5))

# ============================================================================================
# RHYTHMS: TRIGGER, STEPS ja portit
# ============================================================================================
HIT = {"oscLevel": 8}
P("Rhythms", "Euclid Station", osc((110, S), (165, S), (220, V), (55, S), (82.5, S), (110.4, V)), fm(0, 0, 0, 0.2, 0.4), waves(38, 0, 80, 40, 35), mix("ALL", 20, levels=[56, 63, 55, 100, 77, 89]),
  trig("EUCLID", "ENV 1+2", hits=5, steps=8, div="1/16"), env(1, "DECAY", "OSC LEVEL", 93, dec=210.0), env(2, "AHD", "TUNER FREQ", 40, 1, 10, 260), tuner(1200, 45), rx(1, "EME", 22, 0, 30), stereo(25))
P("Rhythms", "Pulsar 1919", osc((51, S), (102, S), (1.337, S), (408, W), (51.2, S), (81.5, W)), fm(0.5, 0, 0, 0, 2.0), waves(38, 0, width=30), mix(6, 12), trig("EUCLID", "ENV 1", src="OSC", osc=3, hits=1, steps=1),
  env(1, "DECAY", "OSC LEVEL", 96, dec=140.0), mod(1, "ENV 1", "OSC 6 FREQ", 30, 0), rx(1, "EME", 45, 20, 50), rx(2, "AGC", 40, 50, 35), tuner(6000, 20))
P("Rhythms", "Automaton 110", osc((65, S), (130, S), (195, S), (97, S), (146, S), (65.5, S)), fm(0.6, 0.4, 0.3, 0.5, 0.8), waves(width=40), mix(6, 15, 15), gate("A", 1, "XOR", 4), trig("AUTOMATA", "ENV 1+2", div="1/16", rule=110, tap=8, tap2=12),
  env(1, "DECAY", "OSC LEVEL", 88, dec=160.0, rand=30), env(2, "AHD", "GLOBAL FM", 40, 1, 20, 150), tuner(2160, 40), rx(1, "DEMUX", 50, 50, 60), stereo(40, 30))
P("Rhythms", "Gravity Ball", osc((220, W), (331, W), (440, W), (110, W), (165, W), (220.5, W)), fm(0, 0, 0, 0.3, 0.6, mode="LIN"), waves(38), mix(6, 3), env(4, "BOUNCE", "OSC LEVEL", 80, hold=420, dec=90, rand=22), lfo(1, "CLASSIC", "OSC 6 FREQ", 20, 0.37, shape=100, trig="ENV 4"),
  mod(1, "ENV 4", "FM 5>6", 40, 0), rx(1, "EME", 40, 0, 40), tuner(7000, 15))
P("Rhythms", "Coin Flip Engine", osc((55, S), (73, S), (82, S), (110, S), (146, S), (55.3, S)), fm(0.8, 0.6, 0.4, 0.8, 1.2), waves(width=25), mix(6, 4, 10), trig("CHANCE", "ENV 1+2", div="1/16", chance=60), env(1, "DECAY", "OSC LEVEL", 88, dec=120.0),
  env(2, "AHD", "OSC 6 FREQ", 45, 1, 15, 60), gate("B", 2, "NAND", 5, "/2"), tuner(3360, 35, 0), RAW, rx(1, "DFS", 45, 65, 50))
P("Rhythms", "Conveyor Belt", osc((2, S), (4, S), (80, S), (120, S), (160, S), (80.5, S)), fm(0, 0.6, 0.3, 0.3, 0.6), waves(width=50), mix("ALL", 15, 30, levels=[0, 0, 89, 77, 63, 89]), gate("A", 1, "AND", 3), gate("B", 2, "XOR", 6, level=60),
  lfo(1, "STEPS", "TUNER FREQ", 30, div="1 BAR", shape=10, steps=[100, -60, 20, -100, 60, -20, 0, -80]), lfo(2, "STEPS", "OSC LEVEL", 45, div="1 BAR", shape=0, steps=[100, 0, 50, 0, 100, 30, 0, 70]), tuner(1920, 40), rx(1, "EME", 20, 5, 20))
P("Rhythms", "Two Moons Dancing", osc((98, V), (147, V), (196, V), (123, V), (185, V), (98.3, V)), fm(0.1, 0.1, 0.2, 0.3, 0.5), waves(38, 0, 70, 60), mix("ALL", 10, levels=[60, 77, 63, 84, 71, 89], pans=[-80, -60, -40, 80, 60, 40]),
  trig("AUTOMATA", "ENV 1+2", div="1/8T", rule=90, tap=6, tap2=11), env(1, "DECAY", "OSC LEVEL", 78, dec=330.0), env(2, "DECAY", "TUNER FREQ", 45, dec=300), tuner(1080, 55), rx(1, "EME", 35, 10, 30), stereo(40))
P("Rhythms", "Broken Turbine", osc((6.5, S), (0.31, W), (71, S), (9.1, S), (107, S), (143, S)), fm(0.4, 1.0, 0.8, 1.4, 1.0), waves(0, 0, width=30), mix("ALL", 50, 30, levels=[0, 0, 80, 0, 70, 60]), gate("A", 1, "AND", 3), gate("B", 4, "XNOR", 5, "/2"), RAW,
  lfo(1, "PENDULUM", "OSC 1 FREQ", 18, 0.3, shape=70, morph=60), tuner(2640, 30, 20, 20), drift(20, 6), rx(1, "AGC", 50, 70, 20), stereo(30))
P("Rhythms", "Sonar Grid", osc((880, W), (1320, W), (1760, W), (440, W), (660, W), (880.5, W)), fm(chaos=0), waves(38), mix("ALL", 4, levels=[63, 45, 32, 77, 63, 84], pans=[-60, 60, 0, -30, 30, 0]), trig("EUCLID", "ENV 1+2", div="1/8", hits=3, steps=13),
  env(1, "DECAY", "OSC LEVEL", 93, dec=570.0), env(2, "S&H", "TUNE", 20, dec=1, sh="REG BIT"), reg(4, 5, 90, 5, csrc="SYNC", sync="1/4"), rx(1, "EME", 55, 30, 40), rx(2, "WHISTLER", 25, 40, 80), tuner(5000, 10))
P("Rhythms", "Threshold Drummer", osc((1.9, W), (2.9, W), (62, S), (4.3, W), (93, V), (62.3, V)), fm(0, 0, 0, 0, 0.8), waves(38, 0, 90, 30), mix(6, 2), trig("COMPARE", "ENV 1+2", source="OSC 1", threshold=30, window=25, hyst=4), env(1, "DECAY", "OSC LEVEL", 96, dec=100.0),
  env(2, "DECAY", "OSC 6 FREQ", 35, dec=45), mod(1, "OSC 2", "TUNER FREQ", 25, 30), tuner(2160, 50), rx(1, "EME", 30, 0, 50), fb("A", "O5", 6, 0.3))
P("Rhythms", "Game of Life Support", osc((73, S), (110, V), (147, S), (220, V), (294, V), (147.5, S)), fm(0.2, 0.1, 0.2, 0.3, 0.3), waves(38, 0, 60, -30, 30), mix("ALL", 18, 0, levels=[64, 77, 77, 63, 55, 77]), trig("LIFE", "ENV 3+4", div="1/16", source="LFO 1 X", threshold=20),
  env(3, "AHD", "OSC LEVEL", 60, 2, 20, 120), env(4, "DECAY", "TUNER FREQ", 45, dec=180), lfo(1, "CLASSIC", "TUNER RESO", 20, 0.5), tuner(1440, 40), rx(1, "DFS", 40, 80, 30), rx(2, "EME", 25, 5, 30), stereo(35))
P("Rhythms", "Morse Machine", osc((3, S), (5, S), (7, S), (620, W), (930, W), (620.5, W)), fm(chaos=0), waves(0), mix(6, 0, 0), {"oscLevel": 0}, reg(1, 2, 70, 7, cdiv="1:1", bit=3), mod(1, "REG BIT", "OSC LEVEL", 70, 3), lfo(1, "STEPS", "OSC 6 FREQ", 12, 0.1, steps=[0, 30, 0, -40]),
  rx(1, "SSB", 60, 47, 60), rx(2, "LINK", 45, 60, 40), tuner(1400, 40, 50))
P("Rhythms", "Piston Nebula", osc((1.5, V), (55, V), (3, V), (82, V), (110, V), (55.2, V)), fm(1.5, 0.4, 0.8, 0.5, 1.2), waves(38, 0, 50, -100), mix("ALL", 45, levels=[0, 100, 0, 84, 71, 89]), lfo(2, "CLASSIC", "OSC LEVEL", -40, 3.0, shape=66),
  lfo(1, "CLASSIC", "TUNER FREQ", 25, 0.75, shape=66), tuner(1200, 35), rx(1, "EME", 30, 0, 20), rx(2, "AGC", 35, 80, 10), stereo(30))
P("Rhythms", "Register Breaks", osc((8, S), (5.3, S), (60, S), (90, S), (120, S), (60.4, S)), fm(0, 0.3, 0.3, 0.5, 0.9), waves(width=35), mix(6, 4, 0), reg(1, 2, 85, 8, csrc="SYNC", sync="1/16", trig="ENV 1", bit=5), env(1, "DECAY", "OSC LEVEL", 88, dec=140.0),
  mod(1, "DAC", "OSC 6 FREQ", 30, 0), mod(2, "REG BIT", "TUNER MODE", 60, 0), tuner(2880, 45), rx(1, "DEMUX", 45, 60, 50), RAW)

# ============================================================================================
# SIGNALS: lähetyksiä, telemetriaa, numeroasemia
# ============================================================================================
P("Signals", "Sputnik Redux", osc((1.6, S), (0.8, S), (1400, W), (1000, W), (1202, W), (1005, W)), fm(0, 0, 0, 0, 0), waves(0), mix(6, 0), {"oscLevel": 0}, mod(1, "OSC 1", "OSC LEVEL", 70, 4), mod(2, "OSC 2", "OSC 6 FREQ", 2.5, 2), rx(1, "LINK", 50, 65, 35), rx(2, "EME", 25, 20, 50), tuner(1500, 50, 50))
P("Signals", "Telemetry Burst", osc((45, S), (31, S), (18, S), (1200, W), (1800, W), (1500, W)), fm(0, 0, 0, 0, 0), waves(0), mix(6, 60), reg(1, 2, 30, 8), mod(1, "REG BIT", "OSC 6 FREQ", 11, 0), mod(2, "DAC", "OSC LEVEL", 30, 8), rx(1, "SSB", 50, 46, 50), rx(2, "LINK", 50, 50, 50), tuner(2400, 30, 50))
P("Signals", "Numbers Station", osc((0.5, S), (3.3, S), (2.1, S), (440, V), (660, V), (523, V)), fm(0, 0, 0, 0, 0.08), waves(0, 0, 55, 30), mix(6, 12), lfo(1, "STEPS", "TUNE", 30, div="1 BAR", shape=8, steps=[0, 15, 30, 15, -10, 40, 20, -20]), env(2, "AHD", "OSC LEVEL", 60, 20, 120, 120), lfo(2, "STEPS", "WAVE 2 SKEW", 40, div="1 BAR", trig="ENV 2", shape=0, steps=[50, -50, 100, 0, -100, 20, 80, -20]),
  tuner(1300, 45, 50), rx(1, "AGC", 50, 50, 60), rx(2, "SSB", 35, 48, 70))
P("Signals", "Interval Signal", osc((0.2, W), (392, W), (523, W), (659, W), (784, W), (523.6, W)), fm(0, 0, 0, 0, 0.05), waves(46), mix(6, 5), lfo(1, "STEPS", "OSC 6 FREQ", 22, div="2 BAR", steps=[0, 27, 47, 75, 47, 27, 0, -37], trig="ENV 1"), env(1, "DECAY", "OSC LEVEL", 65, dec=650), rx(1, "EME", 45, 40, 50), rx(2, "SFERICS", 25, 30, 50), tuner(2200, 20))
P("Signals", "Heterodyne Ghosts", osc((0.19, W), (310, W), (466, W), (623, W), (313, W), (470, W)), fm(0.2, 0.05, 0.05, 0.05, 0.05), waves(38), mix("ALL", mode="DIFF", levels=[0, 84, 77, 71, 84, 77]), tuner(420, 80, 75, 30, pll=True), lfo(1, "BEZIER", "TUNER FREQ", 15, 0.2, shape=50, morph=60), drift(25, 6), rx(1, "SSB", 60, 53, 80), rx(2, "EME", 35, 50, 60), stereo(40))
P("Signals", "Lost Probe", osc((0.9, S), (14, S), (2.7, W), (1750, W), (900, W), (1310, W)), fm(0.5, 0.3, 0.4, 0.1, 0.15), waves(0), mix(6, 0, 0), {"oscLevel": 0}, gate("A", 1, "AND", 2), mod(1, "GATE A", "OSC LEVEL", 65, 3), rx(1, "LINK", 70, 30, 60), rx(2, "EME", 50, 90, 70), tuner(1500, 55, 50, 20), drift(20, 8))
P("Signals", "Dial Between Stations", osc((0.14, W), (5.1, V), (1100, V), (2700, V), (560, V), (1900, V)), fm(0.7, 1.5, 1.8, 1.2, 1.4), waves(0, 0, 40, 20), mix("ALL", levels=[0, 0, 50, 50, 50, 60]), tuner(1200, 55, 50, 30, pll=True), lfo(2, "BEZIER", "TUNER FREQ", 30, 0.16, shape=30, morph=80), rx(1, "AGC", 60, 40, 60), rx(2, "JAMMER", 20, 40, 60), drift(30, 7, "TRIPLE"))
P("Signals", "Fax From Orion", osc((2, S), (120, S), (37, S), (1300, V), (2300, V), (1900, V)), fm(0.4, 0.8, 0.2, 0.1, 0.3), waves(0, 0, 80, 20), mix(6, 60, 0, 25), reg(2, 3, 88, 8, cdiv="/2"), mod(1, "DAC", "OSC 6 FREQ", 12, 0), mod(2, "OSC 1", "LOOP", -20, 0), tuner(2200, 35, 50), rx(1, "LINK", 40, 55, 40), rx(2, "SSB", 30, 52, 40))
P("Signals", "Wow! Signal", osc((0.05, W), (1420, W), (1421, W), (710, W), (2840, W), (1420.4, W)), fm(0, 0, 0, 0, 0.02), waves(0), mix("ALL", 15, levels=[0, 70, 70, 20, 10, 70]), env(3, "LOOP", "OSC LEVEL", 75, 5000, 300, 7000, 30), lfo(1, "CLASSIC", "RX 2 A", 6, 0.05), rx(1, "AGC", 60, 20, 70), rx(2, "SSB", 60, 50, 50), tuner(1700, 50, 50), drift(20, 10))
P("Signals", "Radar Sweep", osc((0.25, V), (0.5, V), (240, V), (480, V), (1900, V), (1400, W)), fm(0, 0, 0, 0, 0), waves(0, 0, 50, -100), mix(6, 8), lfo(1, "CLASSIC", "OSC 6 FREQ", 25, 0.5, shape=66, trig="ENV 1"), env(1, "DECAY", "OSC LEVEL", 70, dec=900), rx(1, "EME", 50, 25, 40), rx(2, "DEMUX", 30, 60, 50), gate("A", 1, "XOR", 2), tuner(3000, 25))
P("Signals", "Encrypted", osc((23, S), (17, S), (11, S), (700, S), (1050, S), (1400, S)), fm(0.5, 0.5, 0.5, 0.2, 0.3), waves(width=30), mix(6, 45, 25, 20), reg(1, 3, 50, 7, csrc="GATE A", dsrc="GATE B", loopmode="XOR"), gate("A", 1, "XOR", 2), gate("B", 2, "XNOR", 3), mod(1, "REG BIT", "TUNE", 15, 0), tuner(2000, 30, 40), rx(1, "DFS", 50, 60, 60), rx(2, "LINK", 30, 60, 50), RAW)
P("Signals", "Whistler Waveguide", osc((1.3, S), (0.37, S), (3000, W), (4200, W), (2500, W), (3400, W)), fm(0.6, 0.8, 1.4, 1.2, 1.5), waves(38), mix(6, 5), trig("CHANCE", "ENV 1+2", div="1/4", chance=40), env(1, "DECAY", "OSC LEVEL", 70, dec=35), env(2, "S&H", "RX 1 A", 30, dec=5), rx(1, "WHISTLER", 90, 90, 90), rx(2, "EME", 45, 60, 50), tuner(6000, 10, 30), stereo(50, 0))
P("Signals", "Alien Handshake", osc((6, S), (9, S), (420, V), (630, V), (840, V), (1100, V)), fm(0.5, 0.7, 0.5, 0.5, 0.7), waves(0, 0, 60, 40), mix(6, 55), lfo(1, "STEPS", "TAP", -50, 0.5, clock="GATE A", steps=[0, 100, 30, 60, 10]), gate("A", 1, "AND", 2, "/4"), fb("B", "DAC", 6, 0.8), reg(1, 2, 75, 5, slew=10), tuner(1800, 35, 45), rx(1, "JAMMER", 15, 50, 70), rx(2, "EME", 30, 20, 40))
P("Signals", "Carrier Lost", osc((0.1, W), (0.7, S), (900, W), (901, W), (1350, W), (900.5, W)), fm(0, 0, 0.02, 0, 0.1), waves(0), mix("ALL", 60, levels=[0, 0, 60, 60, 30, 60]), rx(1, "LINK", 85, 20, 70), rx(2, "AGC", 70, 60, 80), lfo(1, "BEZIER", "RX 1 A", 40, 0.25, shape=30, morph=70), tuner(1500, 30, 50), drift(15, 9))

# ============================================================================================
# ENGINES AND NOISE: kaaos, koneet, takaisinkytkentä
# ============================================================================================
P("Engines and Noise", "Warp Core", osc((0.8, W), (55, S), (82, S), (110, V), (55.5, S), (110.7, S)), fm(0.5, 0.4, 0.5, 0.6, 0.8), waves(0, 0, 70, 20, 35), mix("ALL", 75, 20, levels=[0, 100, 70, 60, 90, 60]), fb("A", "O6", 2, 0.25), gate("A", 2, "XOR", 5), lfo(1, "CLASSIC", "TUNER FREQ", 15, 0.8), tuner(650, 50), drift(12, 8), rx(1, "DEMUX", 70, 55, 75), rx(2, "JAMMER", 12, 15, 25), stereo(35))
P("Engines and Noise", "Feedback Monster", osc((61, S), (143, S), (87, V), (203, S), (119, V), (71, S)), fm(1.1, 1.0, 1.2, 0.9, 1.3, 130), waves(0, 0, 60, -50), mix(6), fb("A", "O6", 1, 1.6, 30), fb("B", "GA", 4, 1.2), gate("A", 2, "XOR", 4), tuner(1100, 40, 20, 40), drift(45, 5, "JERK"), lfo(1, "LORENZ", "FB A SOURCE", 30, 1.0, shape=70), stereo(50, 10))
P("Engines and Noise", "Static Cathedral", osc((3100, S), (1733, S), (2411, S), (977, S), (1607, S), (683, S)), fm(1.8, 2.0, 1.6, 2.0, 2.2, 120), waves(), mix("ALL", levels=[30, 50, 50, 60, 70, 80]), tuner(1200, 65, 50, 40), lfo(1, "BEZIER", "TUNER FREQ", 25, 0.2, shape=50, morph=50), rx(1, "EME", 50, 60, 50), drift(30, 6), stereo(80, 0))
P("Engines and Noise", "Ion Thruster", osc((130, S), (197, S), (3300, V), (59, S), (2100, V), (88, S)), fm(1.0, 2.4, 1.5, 2.2, 2.6), waves(0, 0, 50, 0, 20), mix(6, 90), tuner(300, 30, 0, 30), env(3, "LOOP", "TUNER FREQ", 35, 2500, 800, 3000, 40), lfo(2, "CLASSIC", "GLOBAL FM", 12, 6.0), drift(20, 7), stereo(60, 0), rx(2, "AGC", 30, 40, 20))
P("Engines and Noise", "Logic Meltdown", osc((72, S), (109, S), (163, S), (244, S), (367, S), (551, S)), fm(0.4, 0.3, 0.5, 0.4, 0.6), waves(width=42), mix("ALL", 20, 80, 25), gate("A", 1, "XNOR", 6, "/2"), gate("B", 3, "NAND", 5), reg(4, 2, 40, 6), fb("B", "GB", 3, 0.9, 50), mod(1, "LFO 1 X", "GATE A TYPE", 50, 0), lfo(1, "STEPS", "GATE B TYPE", 60, 1.0, steps=[0, 50, 100, -50, 20, -100]), RAW, tuner(2400, 20), drift(15, 6))
P("Engines and Noise", "Asteroid Mill", osc((4.1, S), (68, S), (2.7, S), (101, S), (1900, S), (76, S)), fm(1.2, 0.8, 1.6, 2.0, 1.8), waves(width=30), mix(6, 65, 30), gate("B", 2, "AND", 4), trig("CHANCE", "RESET", div="1/16", chance=35), tuner(1530, 35, 10, 30), rx(1, "DFS", 40, 45, 55), rx(2, "EME", 25, 5, 40), RAW, drift(25, 5))
P("Engines and Noise", "Plasma Leak", osc((1.1, W), (2600, W), (3900, W), (1700, W), (4400, W), (2900, W)), fm(1.5, 1.7, 1.9, 2.1, 1.9, 110, "TZ"), waves(0), mix(6, 65), env(4, "BOUNCE", "TUNER FREQ", -30, hold=250, dec=300, rand=15), trig("CHANCE", "ENV 4", div="1/2", chance=50), tuner(5000, 30, 60), rx(1, "WHISTLER", 40, 50, 80), rx(2, "AGC", 30, 60, 20), stereo(70, 0))
P("Engines and Noise", "Reactor Breathing", osc((53, S), (79.5, S), (0.35, W), (1200, V), (106, S), (53.3, S)), fm(0.2, 0, 1.0, 2.5, 1.4), waves(38, 0, 60, 0, 45), mix("ALL", 80, levels=[68, 84, 0, 28, 77, 84]), lfo(1, "SWELL", "FM 5>6", 35, 0.2, shape=60, morph=30), lfo(2, "CLASSIC", "TUNER FREQ", 22, 0.2, shape=20), tuner(760, 35), rx(1, "AGC", 60, 30, 40), stereo(40))
P("Engines and Noise", "Antimatter Saw", osc((110, V), (110.7, V), (164.6, V), (220.9, V), (329, V), (55, V)), fm(0.3, 0.2, 0.3, 0.2, 1.2, 100, "TZ"), waves(0, 0, 50, 100), mix("ALL", mode="DIFF", levels=[80, 80, 60, 50, 30, 100]), fb("A", "O4", 6, 0.5), tuner(2550, 30, 0, 20), lfo(1, "PENDULUM", "FB A AMOUNT", 20, 0.4, shape=60, morph=50), drift(20, 6), stereo(55, 20))
P("Engines and Noise", "Hull Breach", osc((0.5, W), (1900, S), (3500, S), (90, S), (2700, S), (140, S)), fm(1.0, 2.0, 2.4, 3.0, 2.4, 140), waves(0), mix(6), tuner(900, 50, 45), env(3, "LOOP", "TUNER FREQ", 40, 60, 100, 2800, 60), env(4, "BOUNCE", "OSC LEVEL", -60, hold=180, dec=80, rand=10), trig("CHANCE", "ENV 4", div="1 BAR", chance=70), rx(1, "EME", 30, 15, 40), drift(50, 4, "HYPER"), stereo(70, 0))
P("Engines and Noise", "Dark Matter Grinder", osc((57, S), (60, S), (63, S), (114, S), (120, S), (57.5, S)), fm(0.9, 0.9, 0.7, 0.9, 1.0), waves(width=20), mix("ALL", 50, 40), gate("A", 1, "XOR", 3), gate("B", 2, "OR", 6, "/4"), fb("A", "GB", 2, 0.8), RAW, tuner(1020, 55, 0, 30), lfo(2, "LORENZ", "TUNER RESO", 25, 1.5, shape=60), rx(1, "DEMUX", 50, 30, 70), drift(20, 8, "WELL"), stereo(25))
P("Engines and Noise", "Cosmic Ray Counter", osc((9, S), (13, S), (3500, W), (19, S), (2200, W), (4100, W)), fm(0.7, 1.5, 0.9, 1.5, 1.2), waves(38), mix(6, 0), {"oscLevel": 0}, trig("LIFE", "ENV 1+2", "OSC", osc=2, source="OSC 4", threshold=10), env(1, "DECAY", "OSC LEVEL", 75, dec=12, rand=60), env(2, "S&H", "OSC 6 FREQ", 30, dec=1), rx(1, "SFERICS", 55, 70, 80), rx(2, "EME", 35, 10, 30), tuner(7000, 15, 40), stereo(60, 0))

# ============================================================================================
# MELODIC: rekisterimelodiat, STEPS-kulut, virityslukot
# ============================================================================================
BELL = dict(waves(0, 0, 50))
P("Melodic", "Pentatonic Orbit", osc((7, S), (4.3, S), (220, W), (110, W), (440, W), (220.3, W)), fm(0, 0, 0, 0, 0.15, mode="LIN"), waves(38), mix("ALL", 4, levels=[0, 0, 55, 77, 45, 95]), reg(1, 2, 80, 8, pitch="OSC 6", rng=24, scale="PENTA", csrc="SYNC", sync="1/8", trig="ENV 1"), env(1, "DECAY", "OSC LEVEL", 83, dec=750.0), rx(1, "EME", 40, 10, 40), tuner(5000, 15), stereo(20))
P("Melodic", "Minor Planet Lullaby", osc((1.1, S), (0.7, S), (130.8, W), (196, W), (261.6, W), (523.3, W)), fm(0, 0, 0, 0, 0.1), waves(48), mix("ALL", 8, levels=[0, 0, 63, 55, 55, 95]), reg(1, 2, 90, 8, pitch="OSC 6", rng=18, scale="MINOR", csrc="SYNC", sync="1/4", trig="ENV 2", slew=8), env(2, "AHD", "OSC LEVEL", 45, 30, 60, 900), rx(1, "EME", 50, 35, 50), tuner(1800, 20), drift(8, 12), stereo(35))
P("Melodic", "Octave Ladder", osc((3, S), (2, S), (110, V), (165, V), (220, V), (110.2, V)), fm(0, 0, 0, 0, 0.2), waves(38, 0, 60, 60), mix(6, 25), reg(1, 2, 75, 6, pitch="OSC 6", rng=36, scale="OCT", csrc="SYNC", sync="1/16", trig="ENV 1"), env(1, "DECAY", "TUNER FREQ", 40, dec=180), tuner(1000, 50), rx(1, "EME", 30, 5, 30), rx(2, "DEMUX", 30, 60, 40), lfo(1, "SWELL", "WAVE 2 SKEW", 30, 0.1, shape=40))
P("Melodic", "Acid on Mars", osc((5, S), (3.7, S), (55, V), (82, V), (110, S), (65.4, V)), fm(0, 0, 0, 0, 0), waves(0, 0, 50, 100), mix(6, 80), lfo(1, "STEPS", "OSC 6 FREQ", 30, div="1/2", shape=25, steps=[0, 0, 50, 0, 15, 0, 75, 25], trig="ENV 1"), env(1, "DECAY", "TUNER FREQ", 45, dec=160, rand=30), tuner(280, 78), lfo(2, "CLASSIC", "TUNER RESO", 12, 0.06), rx(1, "EME", 20, 0, 20), rx(2, "AGC", 25, 70, 0))
P("Melodic", "Music Box in Vacuum", osc((2.2, S), (1.7, S), (880, W), (1320, W), (1760, W), (1046.5, W)), fm(0, 0, 0, 0, 0.25, mode="LIN"), waves(38), mix(6, 1), reg(1, 2, 92, 7, pitch="OSC 6", rng=24, scale="MAJOR", csrc="SYNC", sync="1/8", trig="ENV 1"), env(1, "DECAY", "OSC LEVEL", 88, dec=630.0, rand=35), rx(1, "EME", 50, 15, 30), rx(2, "WHISTLER", 20, 20, 90), tuner(6000, 5), stereo(25))
P("Melodic", "Fifths in Formation", osc((1.3, S), (0.9, S), (73.4, V), (110, V), (146.8, V), (220, V)), fm(0, 0, 0.05, 0.05, 0.05), waves(38, 0, 70, 30), mix("ALL", 55, levels=[0, 0, 95, 84, 77, 71], pans=[0, 0, -40, 40, -70, 70]), reg(1, 2, 88, 8, pitch="ALL", rng=12, scale="5TH", csrc="SYNC", sync="1/2", slew=5), env(3, "LOOP", "TUNER FREQ", 30, 900, 0, 1100, 20), tuner(1200, 35), rx(1, "EME", 35, 20, 40), stereo(30))
P("Melodic", "Chromatic Comet", osc((9, S), (6.1, S), (330, W), (0.5, W), (660, W), (440, W)), fm(0, 0, 0, 0.1, 0.5), waves(0), mix(6, 30), reg(1, 2, 60, 8, pitch="OSC 6", rng=14, scale="CHROM", csrc="SYNC", sync="1/16T"), mod(1, "DAC", "FM 5>6", 20, 10), lfo(1, "SWELL", "OSC LEVEL", 30, 0.3, shape=60), rx(1, "EME", 45, 20, 50), rx(2, "SSB", 15, 52, 30), tuner(3000, 20, 10, 20), drift(15, 7))
P("Melodic", "Bass Transmission", osc((2.5, S), (1.9, S), (82.4, S), (82.8, V), (165, S), (82.5, V)), fm(0, 0, 0, 0.1, 0.1), waves(38, 0, 60, 70, 30), mix("ALL", 35, levels=[0, 0, 89, 89, 45, 95]), lfo(1, "STEPS", "TUNE", 25, div="1 BAR", steps=[0, 0, 25, 0, -42, 0, 58, 25], trig="ENV 2"), env(2, "AHD", "TUNER FREQ", 38, 2, 40, 220), mod(1, "ENV 2", "OSC LEVEL", 50, 0), fb("A", "O6", 4, 0.2), tuner(360, 40), stereo(15))
P("Melodic", "Locked Chord Voyager", osc((110, W), (130.8, W), (164.8, W), (196, W), (246.9, W), (440, W)), {f"osc{i}Lock": "ON" for i in range(1, 6)}, fm(0, 0, 0, 0, 0.05), waves(50), mix("ALL", 60, levels=[64, 77, 77, 71, 63, 77]), lfo(1, "STEPS", "TUNE", 29, div="2 BAR", shape=15, steps=[0, 21, 50, 36, 86, 50, 21, -14]), rx(1, "EME", 45, 40, 45), tuner(3400, 20, 0, 25), drift(12, 11), stereo(40))
P("Melodic", "Satellite Arpeggio", osc((12, S), (7, S), (261.6, V), (329.6, V), (392, V), (523, V)), fm(0, 0, 0, 0, 0), waves(0, 0, 40, 30), mix("ALL", 60, levels=[0, 0, 80, 80, 80, 80]), lfo(1, "STEPS", "TAP", -50, div="1/2", shape=0, steps=[100, 67, 33, 0, 33, 67]), {"tapAll": "OFF", "tapOsc1": "OFF", "tapOsc2": "OFF", "tap": 83.333}, env(1, "DECAY", "TUNER FREQ", 35, dec=200), trig("EUCLID", "ENV 1", div="1/16", hits=7, steps=16), tuner(900, 35), rx(1, "EME", 35, 8, 30), stereo(25))
P("Melodic", "Glass Equations", osc((0.9, S), (1.4, S), (523, W), (1318, W), (784, W), (659.3, W)), fm(0, 0, 0.1, 0.4, 0.8, 100, "TZ"), waves(0), mix(6, 2), trig("EUCLID", "ENV 1+2", div="1/8T", hits=4, steps=9), env(1, "DECAY", "OSC LEVEL", 83, dec=1050.0), env(2, "DECAY", "FM 5>6", 30, dec=180), lfo(1, "STEPS", "OSC 6 FREQ", 20, clock="AUTOMATA", steps=[0, 37, 62, -25, 87]), rx(1, "EME", 50, 25, 40), tuner(5000, 10), stereo(30))
P("Melodic", "Slow Register Hymn", osc((0.33, S), (0.21, S), (98, W), (147, W), (196, W), (294, W)), fm(0, 0, 0.02, 0.02, 0.02), waves(63), mix("ALL", levels=[0, 0, 95, 84, 77, 71], pans=[0, 0, -30, 30, -60, 60]), reg(1, 2, 70, 5, pitch="ALL", rng=12, scale="MINOR", csrc="SYNC", sync="1 BAR", slew=30), lfo(2, "SWELL", "TUNER FREQ", 20, 0.1, shape=40), tuner(1600, 15), rx(1, "EME", 55, 70, 50), rx(2, "WHISTLER", 20, 50, 50), stereo(45), drift(8, 14))

# ============================================================================================
# KEYS: neljä vastaanotinta, soita nuotteja
# ============================================================================================
P("Keys", "Receiver Choir", osc((55, S), (82.5, S), (110.3, S), (146, S), (220, S), (330.5, S)), fm(0.8, 0.8, 0.6, 0.8, 0.9), waves(width=40), mix("ALL"), drift(25, 9), rx(1, "EME", 35, 40, 50), stereo(50, 10), {"attack": 250, "release": 2500})
P("Keys", "Plucked Static", osc((1900, S), (1270, S), (2700, S), (730, S), (3300, S), (1100, S)), fm(1.5, 1.8, 1.6, 2.0, 1.8), waves(), mix("ALL"), rx(1, "EME", 25, 10, 30), stereo(40, 0), {"attack": 2, "release": 350}, drift(15, 6))
P("Keys", "Shortwave Strings", osc((65, V), (97, V), (131, V), (197, V), (262, V), (392, V)), fm(0.5, 0.4, 0.5, 0.6, 0.7), waves(0, 0, 50, 80), mix("ALL"), lfo(1, "BEZIER", "GLOBAL FM", 20, 0.3, shape=40), rx(1, "AGC", 30, 30, 20), rx(2, "EME", 30, 30, 40), {"attack": 400, "release": 1800}, stereo(60, 10), drift(20, 7))
P("Keys", "Breathing Antenna", osc((0.7, W), (110, S), (173, S), (251, S), (389, S), (523, S)), fm(0.5, 0.9, 1.1, 0.9, 1.2), waves(0, 0, width=30), mix("ALL", levels=[0, 100, 90, 80, 70, 60]), lfo(1, "CLASSIC", "TUNER FREQ", 20, 0.4), tuner(1800, 40, 30), mod(1, "MOD WHEEL", "GLOBAL FM", 40, 60), rx(1, "JAMMER", 25, 20, 50), rx(2, "EME", 35, 20, 50), stereo(40))
P("Keys", "Bells From Nowhere", osc((700, S), (1100, S), (1900, S), (2600, S), (410, S), (890, S)), fm(1.3, 1.6, 1.2, 1.5, 1.9, 100, "LIN"), waves(), mix("ALL"), env(1, "DECAY", "GLOBAL FM", 35, dec=500), rx(1, "WHISTLER", 30, 40, 80), rx(2, "EME", 40, 25, 30), {"attack": 1, "release": 1600}, stereo(50, 0))
P("Keys", "Haunted Organ", osc((58, S), (116, S), (464, S), (870, S), (1740, S), (349, S)), fm(0.3, 0.3, 0.4, 0.5, 0.5), waves(width=25), mix("ALL", 60, 40), gate("A", 1, "XOR", 4), gate("B", 2, "XNOR", 5), fb("A", "GA", 3, 0.5), rx(1, "DEMUX", 75, 65, 75), rx(2, "WHISTLER", 45, 70, 60), {"attack": 40, "release": 700}, drift(25, 8, "WELL"))
P("Keys", "Broadcast Pad", osc((98, S), (123, S), (185, S), (277, S), (415, S), (622, S)), fm(1.0, 0.9, 1.0, 1.1, 1.0), waves(width=45), mix("ALL"), lfo(1, "SWELL", "TUNER FREQ", 15, 0.15, shape=50), tuner(2500, 15), rx(1, "LINK", 55, 55, 40), rx(2, "EME", 55, 45, 60), {"attack": 900, "release": 4000}, stereo(70, 0), drift(25, 10, "TRIPLE"))
P("Keys", "Digital Kalimba", osc((450, S), (900, S), (1370, S), (290, S), (610, S), (1230, S)), fm(0.6, 0.8, 1.0, 0.9, 1.1), waves(), mix("ALL", 50, 0, 50), reg(6, 4, 30, 8), {"attack": 1, "release": 260}, rx(1, "EME", 30, 5, 30), rx(2, "DFS", 25, 85, 40), stereo(30))
P("Keys", "Wheel of Chaos", osc((60, S), (190, S), (77, V), (310, S), (133, V), (505, S)), fm(0.5, 0.5, 0.6, 0.5, 0.7), waves(0, 0, 60, 30), mix("ALL"), mod(1, "MOD WHEEL", "FB A AMOUNT", 45, 80), mod(2, "VELOCITY", "GLOBAL FM", 25, 20), fb("A", "O6", 1, 0.3), tuner(1600, 40, 100), rx(1, "SSB", 55, 56, 70), rx(2, "AGC", 45, 70, 35), {"attack": 10, "release": 900}, stereo(50), drift(30, 5, "JERK"))
P("Keys", "Moonbase Lead", osc((110, V), (220, V), (331, V), (442, V), (663, V), (884, V)), fm(0.6, 0.5, 0.6, 0.6, 0.8, 110), waves(0, 0, 50, 100), mix("ALL", mode="DIFF"), {"attack": 5, "release": 300}, rx(1, "DFS", 50, 90, 75), rx(2, "EME", 30, 8, 30), stereo(25), env(2, "AHD", "TUNER FREQ", 25, 5, 50, 400), tuner(3000, 30))
P("Keys", "Rhythmic Receivers", osc((8, S), (130, S), (4, S), (210, S), (345, S), (520, S)), fm(1.0, 0.7, 1.2, 0.8, 1.0), waves(width=35), mix("ALL", 30, levels=[0, 100, 0, 90, 80, 70]), trig("EUCLID", "ENV 1+2", div="1/16", hits=7, steps=12), env(1, "DECAY", "OSC LEVEL", 95, dec=90), env(2, "DECAY", "GLOBAL FM", 30, dec=90), {"oscLevel": 2, "attack": 5, "release": 500}, rx(1, "DFS", 60, 80, 60), rx(2, "EME", 30, 5, 30), stereo(45))
P("Keys", "Velocity Nebula", osc((0.4, W), (870, V), (1310, V), (1650, V), (2200, V), (2470, V)), fm(0.4, 1.3, 1.5, 1.6, 1.4), waves(0, 0, 50, 40), mix("ALL", levels=[0, 90, 60, 90, 60, 90]), mod(1, "VELOCITY", "TUNER FREQ", 35, 40), mod(2, "AFTERTOUCH", "TUNER RESO", 50, 40), tuner(900, 25), rx(1, "WHISTLER", 35, 70, 60), rx(2, "EME", 40, 60, 50), {"attack": 120, "release": 2200}, stereo(60, 0))

# ============================================================================================
# MORPH: kaksi tai neljä kulmaa, liike niiden välillä
# ============================================================================================
def C(*parts):
    d = {}
    for p in parts: d.update(p)
    return d
P("Morph", "Four Seasons of Neptune", mix("ALL"), rx(1, "EME", 40, 45, 50), stereo(40), {"morphGlide": 800}, lfo(1, "LORENZ", "MORPH X", 45, 0.35, shape=55), lfo(2, "SWELL", "MORPH Y", 45, 0.06, shape=50), {"morphX": 50, "morphY": 50},
  corners=[C(osc((65, W), (98, W), (131, W), (196, W), (262, W), (392, W)), fm(0.02, 0.02, 0.02, 0.02, 0.02), tuner(500, 15), drift(10, 12)),
           C(osc((73, V), (110, V), (147, V), (220, V), (294, V), (440, V)), fm(0.1, 0.2, 0.1, 0.2, 0.3), tuner(1400, 40, 30), drift(30, 7)),
           C(osc((61, W), (1300, W), (185, W), (2200, W), (370, W), (740, W)), fm(0.8, 1.2, 0.8, 1.2, 1.0), tuner(900, 55, 50), drift(50, 4)),
           C(osc((55, S), (55.4, S), (82, S), (110, S), (165, S), (220, S)), fm(0.3, 0, 0.3, 0, 0.5), tuner(300, 35), drift(20, 10))])
P("Morph", "Signal to Noise", mix(6), {"morphX": 50, "morphGlide": 300}, lfo(1, "SWELL", "MORPH X", 50, 0.12, shape=40, morph=60), rx(1, "AGC", 40, 40, 30), rx(2, "EME", 30, 30, 50), stereo(30),
  corners=[C(osc((220, W), (330, W), (440, W), (550, W), (660, W), (440.5, W)), fm(0, 0, 0, 0, 0.03), tuner(3000, 10)),
           C(osc((2900, S), (1700, S), (2300, S), (950, S), (1600, S), (700, S)), fm(1.8, 2, 1.6, 2, 2.2), tuner(1000, 50, 50)),
           None, None])
P("Morph", "Docking Sequence", mix("ALL", 60), {"morphX": 0, "morphY": 50, "morphGlide": 60}, lfo(1, "STEPS", "MORPH X", 100, div="2 BAR", steps=[0, 100, 0, 50, 100, 0, 75, 25]), lfo(2, "STEPS", "MORPH Y", 50, div="4 BAR", shape=40, steps=[100, -100, 0, 50]), rx(1, "EME", 30, 15, 40),
  corners=[C(osc((110, V), (165, V), (220, V), (330, V), (440, V), (660, V)), fm(0, 0, 0, 0.1, 0.1), tuner(700, 40)),
           C(osc((110, V), (147, V), (196, V), (294, V), (392, V), (588, V)), fm(0.1, 0.1, 0.1, 0.3, 0.3), tuner(1600, 50, 30)),
           C(osc((82, S), (123, S), (165, S), (247, S), (330, S), (494, S)), fm(0, 0.1, 0, 0.1, 0.1), tuner(500, 30)),
           C(osc((73, S), (110, S), (165, S), (220, S), (330, S), (440, S)), fm(0.3, 0.3, 0.3, 0.4, 0.6), tuner(1200, 60, 50))])
P("Morph", "Shapeshifter Engine", mix("ALL", 75), {"morphX": 50, "morphY": 50, "morphGlide": 400}, mod(1, "DRIFT X", "MORPH X", 60, 100), mod(2, "DRIFT Y", "MORPH Y", 60, 100), drift(40, 6, "TRIPLE"), stereo(35),
  corners=[C(osc((55, S), (82, S), (110, S), (55.3, S), (165, S), (110.4, S)), fm(0.2, 0.2, 0.2, 0.2, 0.2), tuner(350, 45)),
           C(osc((60, S), (143, S), (87, S), (203, S), (119, S), (71, S)), fm(1.1, 1, 1.2, 0.9, 1.3), fb("A", "O6", 1, 1.0), tuner(1100, 40, 20)),
           C(osc((51, V), (77, V), (102, V), (153, V), (204, V), (306, V)), fm(0, 0.1, 0, 0.1, 0.1), tuner(900, 60, 50)),
           C(osc((400, W), (90, W), (800, W), (120, W), (1600, W), (150, W)), fm(0.8, 1, 0.9, 1.2, 1.5), tuner(600, 30))])
P("Morph", "Gate Transmutation", mix("ALL", 20, 80), {"morphX": 50, "morphGlide": 200}, lfo(1, "PENDULUM", "MORPH X", 50, 0.3, shape=55, morph=50), rx(1, "DEMUX", 40, 50, 50), rx(2, "EME", 25, 20, 40), tuner(2400, 30, 0, 20), drift(15, 8),
  corners=[C(osc((55, S), (82.5, S), (110, S), (165, S), (220, S), (330, S)), gate("A", 1, "XOR", 2), gate("B", 3, "XOR", 4)),
           C(osc((58, S), (131, S), (87, S), (233, S), (174, S), (466, S)), fm(0.4, 0.3, 0.4, 0.3, 0.5), gate("A", 1, "XOR", 2, level=40), gate("B", 3, "XOR", 4)),
           None, None])
P("Morph", "Ascension", mix("ALL", levels=[68, 89, 84, 77, 71, 63]), {"morphX": 0, "morphGlide": 1500}, env(3, "LOOP", "MORPH X", 100, 5000, 2000, 5000, 20), rx(1, "EME", 50, 50, 50), rx(2, "WHISTLER", 25, 70, 70), stereo(50), drift(15, 11),
  corners=[C(osc((55, W), (82.5, W), (110, W), (165, W), (220, W), (330, W)), fm(0, 0.02, 0.02, 0.02, 0.02), waves(38), tuner(560, 10)),
           C(osc((110, W), (165, W), (220, W), (330, W), (440, W), (660, W)), fm(0.05, 0.05, 0.1, 0.1, 0.15), waves(70, 30), tuner(5600, 30)),
           None, None])
P("Morph", "Wheel Between Worlds", mix("ALL"), {"morphX": 10, "morphY": 20, "morphGlide": 250}, mod(1, "MOD WHEEL", "MORPH X", 90, 30), lfo(2, "BEZIER", "MORPH Y", 40, 0.15, shape=50, morph=40), rx(2, "EME", 35, 35, 40), stereo(30),
  corners=[C(osc((98, W), (147, W), (196, W), (247, W), (294, W), (392, W)), fm(0, 0, 0, 0, 0.05), tuner(1000, 20)),
           C(osc((98, V), (1470, V), (196, V), (2470, V), (294, V), (980, V)), fm(1, 1.2, 1, 1.1, 1.3), tuner(1500, 55, 50)),
           C(osc((49, S, "LO"), (73.5, S), (98, S), (147, S), (196, S), (294, S)), fm(0.1, 0.1, 0.1, 0.1, 0.1), tuner(400, 40)),
           C(osc((3, S), (98, S), (5, S), (147, S), (196, S), (392, S)), fm(0.7, 0, 0.9, 0.4, 0.5), tuner(900, 45, 20))])
P("Morph", "Quantum Flicker", mix("ALL", 65), {"morphX": 50, "morphY": 50, "morphGlide": 15}, env(1, "S&H", "MORPH X", 100, dec=8), env(2, "S&H", "MORPH Y", 100, dec=8, sh="DRIFT Y"), trig("AUTOMATA", "ENV 1+2", div="1/16", rule=54, tap=8, tap2=3), rx(1, "EME", 35, 5, 30), drift(50, 3, "HYPER"), stereo(40),
  corners=[C(osc((110, W), (220, W), (330, W), (440, W), (550, W), (660, W)), fm(0, 0, 0, 0, 0.1), tuner(900, 30)),
           C(osc((220, V), (440, V), (660, V), (880, V), (1100, V), (1320, V)), fm(0.1, 0.1, 0.1, 0.1, 0.2), tuner(3000, 40, 30)),
           C(osc((82, V), (165, V), (247, V), (330, V), (412, V), (494, V)), fm(0.5, 0.3, 0.5, 0.3, 0.6), tuner(600, 60)),
           C(osc((147, S), (294, S), (441, S), (588, S), (735, S), (882, S)), fm(0.2, 0.6, 0.2, 0.6, 0.9), tuner(1800, 50, 60))])

# ============================================================================================
# LISÄLIIKE: toinen kerros edellisiin. M = MOD-paikka (ensimmäinen vapaa), X = muut parametrit.
# Tämän tehtävä on, että jokainen modulaation lähde ja kohde on jossain presetissä käytössä.
# ============================================================================================
BY_NAME = {n: d for _, n, d, _ in PRESETS}
def M(name, src, to, amount, smooth=40):
    d = BY_NAME[name]
    k = next(k for k in (1, 2) if f"mod{k}To" not in d)
    d.update(mod(k, src, to, amount, smooth))
def X(name, *parts):
    for p in parts: BY_NAME[name].update(p)

M("Lagrange Point", "LFO 1 Y", "WAVE 1 SHAPE", 20, 200)
M("Monolith Hum", "LFO 2 Y", "OSC 2 FREQ", 0.4, 300)
M("Solar Sail", "LFO 1 Y", "DRIFT AMOUNT", 20, 300)
M("Cryosleep", "ENV 3", "WAVE 1 SKEW", 40, 300)
M("Cathedral of Dust", "ENV 3", "DRIFT SPREAD", 40, 500)
M("Low Earth Choir", "LFO 1 Y", "FM 1>2", 4, 200)
M("Iron Nebula", "LFO 2 X", "LOGIC LEVEL", 25, 60)
M("Iron Nebula", "LFO 2 Y", "FM 4>5", 8, 100)
M("Dark Side Relay", "GATE B", "RX 2 A", 8, 800); X("Dark Side Relay", gate("B", 1, "XOR", 3, "/16"))
M("Perigee", "OSC 6", "FB A DEST", 12, 5)
M("Deep Field", "LFO 1 Y", "FM 3>4", 10, 200)
M("Saturnian Rings", "LFO 2 X", "LFO 1 RATE", 20, 200)
M("Ganymede Wind", "LFO 1 Y", "TUNER DRIFT", 40, 200)
M("Ganymede Wind", "DRIFT Y", "FM 2>3", 15, 100)
M("Aurora Over Titan", "LFO 2 Y", "LFO 1 SHAPE", 25, 200)
M("Abandoned Observatory", "ENV 4", "FB B AMOUNT", 25, 20); X("Abandoned Observatory", fb("B", "O6", 2, 0.05))
M("Jungle Moon", "OSC 3", "FM 3>4", 10, 20)
M("Weightless", "LFO 2 Y", "LFO 1 AMOUNT", 30, 300)
M("Magnetic Storm", "DRIFT Y", "DRIFT CHARACTER", 40, 400)
M("Magnetic Storm", "LFO 1 Y", "FB A LOGIC", 60, 50)
M("Derelict Ship", "DRIFT X", "CHANCE", 30, 200)
M("Slow Supernova", "ENV 3", "FM MODE", 60, 200)
M("Particle Shower", "AUTOMATA", "RX 1 A", 12, 200)
M("Euclid Station", "LFO 1 X", "EUCLID HITS", 30, 0); X("Euclid Station", lfo(1, "STEPS", "NONE", 0, div="4 BAR", steps=[0, 40, -20, 70]), trig("EUCLID", "ENV 1+2", hits=5, steps=8, div="1/16", rotate=2))
M("Automaton 110", "LFO 1 X", "ENV 1 AMOUNT", 20, 50); X("Automaton 110", lfo(1, "CLASSIC", "NONE", 0, div="1/4", shape=66))
M("Coin Flip Engine", "LFO 2 X", "CHANCE", 35, 50); X("Coin Flip Engine", lfo(2, "CLASSIC", "NONE", 0, div="8 BAR", shape=33))
M("Conveyor Belt", "LFO 1 X", "GATE B DIV", 50, 0)
M("Two Moons Dancing", "AUTOMATA", "OSC 4 FREQ", 1.0, 0)
M("Broken Turbine", "LFO 1 Y", "GATE A DIV", 50, 0)
M("Threshold Drummer", "LFO 2 X", "CMP THRESHOLD", 20, 50); X("Threshold Drummer", lfo(2, "CLASSIC", "NONE", 0, 0.13))
M("Game of Life Support", "AUTOMATA", "ENV 4 AMOUNT", 30, 0)
M("Sonar Grid", "AUTOMATA", "OSC 3 FREQ", 2, 0)
M("Piston Nebula", "LFO 1 X", "LFO 2 RATE", 15, 100)
M("Numbers Station", "LFO 1 X", "LFO 2 SHAPE", 30, 50)
M("Interval Signal", "ENV 1", "LFO 2 AMOUNT", 40, 20); X("Interval Signal", lfo(2, "CLASSIC", "TUNE", 1.0, 5.5))
M("Heterodyne Ghosts", "LFO 1 Y", "TUNER DRIFT", 30, 200)
M("Dial Between Stations", "LFO 2 Y", "TUNER TYPE", 30, 0)
M("Radar Sweep", "ENV 1", "ENV 2 AMOUNT", 40, 0); X("Radar Sweep", env(2, "LOOP", "TUNER FREQ", 15, 200, 0, 700))
M("Alien Handshake", "LFO 1 X", "FB B SOURCE", 40, 20)
M("Encrypted", "LFO 1 X", "SLEW", 50, 20); X("Encrypted", lfo(1, "CLASSIC", "NONE", 0, div="1/16T", shape=100), {"regMode": "ANALOG"})
M("Warp Core", "LFO 1 Y", "FB B DEST", 40, 50); X("Warp Core", fb("B", "GA", 3, 0.3))
M("Static Cathedral", "LFO 1 Y", "WAVE 2 SKEW", 20, 100)
M("Ion Thruster", "LFO 2 X", "ENV 3 AMOUNT", 10, 20)
M("Logic Meltdown", "GATE B", "DAC LEVEL", 40, 10)
M("Reactor Breathing", "LFO 1 X", "RX 1 A", 20, 100)
M("Dark Matter Grinder", "LFO 2 Y", "FB B LOGIC", 70, 100); X("Dark Matter Grinder", fb("B", "O6", 5, 0.4, 20))
M("Fax From Orion", "DAC", "TUNER FREQ", 10, 0) if "mod2To" not in BY_NAME["Fax From Orion"] else None
X("Morse Machine", {"regLength": "4", "regDataSrc": "GATE A"}, gate("A", 2, "XOR", 3))
X("Telemetry Burst", {"regLength": "3"})
X("Dark Side Relay", {"regMode": "ANALOG"})
X("Register Breaks", {"regBitTrig": "ENV 1", "dacPitchTarget": "OSC 3", "dacPitchRange": 24, "dacPitchScale": "MINOR"})
X("Fifths in Formation", {"regBitTrig": "ENV 4"}, env(4, "DECAY", "GLOBAL FM", 20, dec=500))
X("Slow Register Hymn", {"regBitTrig": "ENV 3"}, env(3, "AHD", "TUNER FREQ", 15, 800, 200, 2500))
X("Haunted Organ", reg(1, 2, 70, 2, csrc="MIDI", pitch="OSC 2", rng=12, scale="5TH"))
X("Sputnik Redux", reg(1, 2, 80, 8, pitch="OSC 5", rng=7, scale="MAJOR", trig="RESET"))
X("Glass Equations", reg(1, 2, 60, 8, csrc="SYNC", sync="1/8", pitch="OSC 4", rng=12, scale="PENTA", trig="AUTOMATA"))
X("Logic Meltdown", {"regClockSrc": "GATE B", "regClockDiv": "/3", "dacPitchTarget": "OSC 1", "dacPitchRange": 24, "dacPitchScale": "CHROM"})
X("Warp Core", gate("A", 2, "XOR", 5, "/8"))
X("Plucked Static", trig("CHANCE", "ENV 3", "MIDI", chance=80), env(3, "DECAY", "GLOBAL FM", 30, dec=300))
X("Asteroid Mill", trig("CHANCE", "RESET", "GATE B", chance=50), gate("B", 2, "AND", 4, "/8"))
X("Threshold Drummer", trig("COMPARE", "ENV 1+2", source="OSC 1", threshold=30, window=25, hyst=4))
X("Piston Nebula", trig("EUCLID", "ENV 1", "GATE A", hits=3, steps=7), gate("A", 1, "XOR", 3), env(1, "DECAY", "GLOBAL FM", 25, dec=200))
X("Digital Kalimba", lfo(1, "STEPS", "GLOBAL FM", 30, clock="MIDI", steps=[0, 50, 100, -40, 20]))
X("Broken Turbine", lfo(2, "STEPS", "TUNER RESO", 30, clock="GATE B", steps=[0, 80, -40, 40, 100, -60]))
X("Feedback Monster", lfo(2, "CLASSIC", "TUNER FREQ", 18, div="1/4T", shape=33, trig="ENV 3"), env(3, "DECAY", "FM 4>5", 20, dec=300))
X("Carrier Lost", lfo(2, "CLASSIC", "OSC 6 FREQ", 1, div="1/8T"))
X("Reactor Breathing", lfo(2, "CLASSIC", "TUNER FREQ", 22, div="1/8", shape=20))
X("Chrysalis", env(4, "S&H", "TUNER RESO", 25, dec=1500, sh="LFO 2 Y"), trig("CHANCE", "ENV 4", div="1/4", chance=50))
X("Methane Rain", {"env1ShSource": "OSC 2"})
X("Cosmic Ray Counter", {"env2ShSource": "DAC"}, reg(1, 2, 40, 8))
X("Whistler Waveguide", {"env2ShSource": "LFO 2 X"}, lfo(2, "LORENZ", "NONE", 0, 1.5, shape=70))
X("Quantum Flicker", {"env1ShSource": "LFO 1 Y"}, lfo(1, "LORENZ", "NONE", 0, 2.0, shape=80))
X("Solar Sail", {"tapAll": "ON"})
# Kaikuja ja tasoja käsin: hiljaisimpiin lisää ylä-ääntä
X("Two Moons Dancing", waves(0, 0, 85, 20), tuner(2600, 45))
X("Gravity Ball", waves(60, 30), tuner(6000, 15))
X("Register Breaks", tuner(3200, 45), {"env1Amount": 98, "env1Decay": 200, "oscLevel": 6})
X("Coin Flip Engine", tuner(4200, 30), {"env1Decay": 200})
X("Cosmic Ray Counter", {"env1Decay": 35, "env1Amount": 98})
X("Interval Signal", waves(45, 20), {"env1Amount": 92, "env1Decay": 900})
X("Haunted Organ", tuner(6000, 5))
X("Two Moons Dancing", {"oscLevel": 8, "env1Amount": 92, "env1Decay": 420})

# ============================================================================================
# Tulostus
# ============================================================================================
def emit(d, out):
    # Range ensin: taajuuden asento riippuu siitä.
    for k in sorted(d, key=lambda k: (0 if "Range" in k else 1)):
        out.append(f"{k}={d[k]}")

def main():
    names = [n for _, n, _, _ in PRESETS]
    assert len(set(names)) == len(names), "sama nimi kahdesti"
    out = []
    for category, name, d, corners in PRESETS:
        d = {"volume": LEVELS.get(name, 1.0), **d}
        out.append(f"@{category} - {name}")
        emit({k: v for k, v in d.items() if k != "volume"} | {"volume": d["volume"]}, out)
        live = {}
        for c, values in enumerate(corners):
            if values is None:
                continue
            # Kulmassa koko soundi: yhteiset osat + kulman omat.
            emit({**d, **values}, out)
            out.append(f"corner {c}")
            live = live or {**d, **values}
        if live:
            emit(live, out)      # nupit jäävät ensimmäisen kulman asentoihin
        out.append("end")
    sys.stdout.write("\n".join(out) + "\n")

if __name__ == "__main__":
    main()
