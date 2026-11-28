#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Divestan - original audio synthesis.

Generates every sound the vertical slice needs from scratch (no samples, no
third-party audio). Output: ArtSource/Audio/*.wav, imported by build_content.py.

Usage:  python Tools/generate_audio.py
"""

import math
import os
import random
import struct
import wave

SR = 44100
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "ArtSource", "Audio")


def clamp(v, lo=-1.0, hi=1.0):
    return lo if v < lo else hi if v > hi else v


def write_wav(name, samples):
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name)
    peak = max(1e-9, max(abs(s) for s in samples))
    gain = 0.72 / peak
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        frames = bytearray()
        for s in samples:
            v = int(clamp(s * gain, -1.0, 1.0) * 32767)
            frames += struct.pack("<h", v)
        w.writeframes(bytes(frames))
    print(f"  {name:34s} {len(samples)/SR:5.2f}s")


def lowpass(samples, alpha=0.15):
    out = []
    prev = 0.0
    for s in samples:
        prev += alpha * (s - prev)
        out.append(prev)
    return out


def highpass(samples, alpha=0.05):
    out = []
    prev_in = 0.0
    prev_out = 0.0
    for s in samples:
        prev_out = alpha * (prev_out + s - prev_in)
        prev_in = s
        out.append(prev_out)
    return out


def brown_noise(n, seed):
    rng = random.Random(seed)
    out = []
    v = 0.0
    for _ in range(n):
        v = 0.985 * v + rng.uniform(-1, 1) * 0.15
        out.append(v)
    return out


def torch_crackle(n, seed):
    rng = random.Random(seed)
    out = [0.0] * n
    t = 0
    while t < n:
        t += int(rng.uniform(0.01, 0.09) * SR)
        if t >= n:
            break
        amp = rng.uniform(0.15, 0.8)
        length = int(rng.uniform(0.004, 0.02) * SR)
        for i in range(length):
            if t + i >= n:
                break
            out[t + i] += amp * rng.uniform(-1, 1) * (1.0 - i / length) ** 2
    return out


def wind():
    n = int(SR * 9.0)
    base = brown_noise(n, 11)
    base = lowpass(base, 0.02)
    base = highpass(base, 0.002)
    out = []
    for i in range(n):
        t = i / SR
        lfo = 0.55 + 0.30 * math.sin(2 * math.pi * 0.11 * t) + 0.15 * math.sin(2 * math.pi * 0.043 * t)
        gust = 0.5 + 0.5 * math.sin(2 * math.pi * 0.017 * t + 1.3)
        out.append(base[i] * lfo * (0.5 + 0.5 * gust))
    return out


def heartbeat():
    n = int(SR * 5.0)
    out = [0.0] * n
    rng = random.Random(3)
    for beat in (0.25, 1.05, 2.25, 3.05, 4.25):
        for offset, gain in ((0.0, 1.0), (0.18, 0.65)):
            start = int((beat + offset) * SR)
            length = int(0.30 * SR)
            for i in range(length):
                if start + i >= n:
                    break
                env = math.exp(-i / (0.055 * SR))
                tone = math.sin(2 * math.pi * 48.0 * i / SR) * 0.9
                tone += math.sin(2 * math.pi * 91.0 * i / SR) * 0.25
                noise = rng.uniform(-1, 1) * 0.08 * math.exp(-i / (0.012 * SR))
                out[start + i] += (tone + noise) * env * gain
    return out


def breath():
    n = int(SR * 7.0)
    noise = lowpass(brown_noise(n, 21), 0.05)
    out = []
    for i in range(n):
        t = i / SR
        cycle = t % 3.5
        if cycle < 1.5:
            env = math.sin(math.pi * (cycle / 1.5)) ** 2
        else:
            env = 0.25 * math.sin(math.pi * ((cycle - 1.5) / 0.9)) ** 2
        drone = 0.10 * math.sin(2 * math.pi * 33.0 * t) * (0.6 + 0.4 * math.sin(2 * math.pi * 0.23 * t))
        out.append(noise[i] * env * 1.4 + drone)
    return out


def footstep():
    n = int(SR * 0.30)
    rng = random.Random(7)
    out = []
    for i in range(n):
        t = i / SR
        env = math.exp(-t * 26.0)
        noise = rng.uniform(-1, 1) * env * 0.55
        thump = math.sin(2 * math.pi * 95.0 * t) * math.exp(-t * 16.0) * 0.5
        out.append(noise + thump)
    return lowpass(out, 0.22)


def torch():
    n = int(SR * 6.0)
    fizz = lowpass(brown_noise(n, 31), 0.30)
    crackle = torch_crackle(n, 33)
    out = []
    for i in range(n):
        t = i / SR
        hum = 0.05 * math.sin(2 * math.pi * 62.0 * t) * (0.7 + 0.3 * math.sin(2 * math.pi * 0.7 * t))
        out.append(fizz[i] * 0.35 + crackle[i] * 0.9 + hum)
    return out


def growl():
    n = int(SR * 2.2)
    rng = random.Random(41)
    out = []
    phase = 0.0
    for i in range(n):
        t = i / SR
        freq = 78.0 - 22.0 * (t / 2.2) + 3.0 * math.sin(2 * math.pi * 5.3 * t)
        phase += 2 * math.pi * freq / SR
        saw = 2.0 * ((phase / (2 * math.pi)) % 1.0) - 1.0
        grit = rng.uniform(-1, 1) * 0.35
        raw = math.tanh((saw * 1.4 + grit) * 2.2)
        env = math.sin(math.pi * min(1.0, t / 0.25)) * math.exp(-max(0.0, t - 0.4) * 1.2)
        out.append(raw * env * 0.7)
    return lowpass(out, 0.35)


def impact():
    n = int(SR * 0.45)
    rng = random.Random(51)
    out = []
    for i in range(n):
        t = i / SR
        thud = math.sin(2 * math.pi * (82.0 - 30.0 * t) * t) * math.exp(-t * 18.0)
        noise = rng.uniform(-1, 1) * math.exp(-t * 45.0) * 0.35
        out.append(thud * 0.8 + noise)
    return lowpass(out, 0.3)


def whisper():
    """A short, unsettling breath for scripted scares."""
    n = int(SR * 2.4)
    noise = lowpass(brown_noise(n, 61), 0.25)
    out = []
    for i in range(n):
        t = i / SR
        env = math.sin(math.pi * (t / 2.4)) ** 3
        mod = 0.6 + 0.4 * math.sin(2 * math.pi * 7.0 * t)
        out.append(noise[i] * env * mod)
    return highpass(out, 0.08)


def main():
    os.makedirs(OUT, exist_ok=True)
    print("Synthesizing Divestan audio:")
    write_wav("SW_Wind_Loop.wav", wind())
    write_wav("SW_Heartbeat_Loop.wav", heartbeat())
    write_wav("SW_Creature_Breath_Loop.wav", breath())
    write_wav("SW_Footstep.wav", footstep())
    write_wav("SW_Torch_Loop.wav", torch())
    write_wav("SW_Creature_Growl.wav", growl())
    write_wav("SW_Impact.wav", impact())
    write_wav("SW_Whisper.wav", whisper())
    print("Done.")


if __name__ == "__main__":
    main()
