"""Generates crisp, gentle retro-synthwave WAV SFX and imports them into /Game/Audio/."""
import math
import os
import struct
import wave

SAMPLE_RATE = 22050
OUT_DIR = r"E:\Projects\Unreal\NeonCoinDash\AssetsSrc\Audio"

def write_wav(filename, samples):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, filename)
    with wave.open(path, "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            val = max(-1.0, min(1.0, s))
            frames.extend(struct.pack("<h", int(val * 32767.0)))
        wf.writeframes(bytes(frames))
    return path

def env_ar(t, dur, attack=0.008):
    if t < attack:
        return t / max(attack, 1e-4)
    return max(0.0, 1.0 - (t - attack) / max(dur - attack, 1e-4)) ** 1.6

def tone(freq, t, shape="sine"):
    phase = 2.0 * math.pi * freq * t
    if shape == "sine":
        return math.sin(phase)
    if shape == "tri":
        return (2.0 / math.pi) * math.asin(math.sin(phase))
    if shape == "soft_sq":
        return 0.65 * math.sin(phase) + 0.25 * math.sin(3 * phase)
    return math.sin(phase)

def gen_coin():
    dur = 0.22
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f = 880.0 if t < 0.08 else 1318.5
        out.append(0.28 * env_ar(t, dur) * tone(f, t, "sine"))
    return out

def gen_powerup():
    dur = 0.45
    notes = [523.25, 659.25, 783.99, 1046.5]
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        idx = min(len(notes) - 1, int(t / (dur / len(notes))))
        f = notes[idx]
        out.append(0.26 * env_ar(t, dur, 0.01) * (0.7 * tone(f, t, "sine") + 0.3 * tone(f * 2, t, "tri")))
    return out

def gen_checkpoint():
    dur = 0.38
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f = 587.33 if t < 0.14 else 880.0
        out.append(0.26 * env_ar(t, dur, 0.01) * tone(f, t, "tri"))
    return out

def gen_boost():
    dur = 0.36
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f = 220.0 + 780.0 * (t / dur) ** 1.4
        out.append(0.22 * env_ar(t, dur, 0.015) * tone(f, t, "soft_sq"))
    return out

def gen_jump():
    dur = 0.16
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f = 210.0 + 260.0 * (t / dur)
        out.append(0.20 * env_ar(t, dur, 0.005) * tone(f, t, "sine"))
    return out

def gen_hit():
    dur = 0.28
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f = max(70.0, 260.0 - 210.0 * (t / dur))
        out.append(0.30 * env_ar(t, dur, 0.004) * tone(f, t, "soft_sq"))
    return out

def gen_win():
    dur = 0.65
    notes = [523.25, 659.25, 783.99, 1046.5, 1318.5]
    n = int(SAMPLE_RATE * dur)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        idx = min(len(notes) - 1, int(t / (dur / len(notes))))
        f = notes[idx]
        out.append(0.26 * env_ar(t, dur, 0.01) * (0.75 * tone(f, t, "sine") + 0.25 * tone(f * 0.5, t, "tri")))
    return out

def generate_all_wavs():
    files = {
        "SFX_Coin.wav": gen_coin(),
        "SFX_PowerUp.wav": gen_powerup(),
        "SFX_Checkpoint.wav": gen_checkpoint(),
        "SFX_Boost.wav": gen_boost(),
        "SFX_Jump.wav": gen_jump(),
        "SFX_Hit.wav": gen_hit(),
        "SFX_Win.wav": gen_win(),
    }
    paths = [write_wav(name, data) for name, data in files.items()]
    print(f"GENERATED_{len(paths)}_WAVS")
    return paths

if __name__ == "__main__":
    generate_all_wavs()
