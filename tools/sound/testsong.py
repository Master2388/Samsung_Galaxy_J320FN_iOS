#!/usr/bin/env python3
"""testsong.py out.m4a: three minutes of soft, steady chords, our own; every gap would be heard.  Left and right say themselves apart: the low notes are more on
the left, the high ones on the right.  At each half minute one bell.  Needs macOS's afconvert.  The result is a build output and stays out of git."""
import array, math, os, subprocess, sys, tempfile, wave
R, S = 44100, 180
N = 4096
T = [math.sin(2 * math.pi * i / N) + .25 * math.sin(4 * math.pi * i / N) + .1 * math.sin(6 * math.pi * i / N) for i in range(N)]
CH = [(45, 52, 57, 60, 64), (41, 48, 57, 60, 65), (48, 55, 60, 64, 67), (43, 50, 59, 62, 67)]
L = [0.0] * (R * S); Q = [0.0] * (R * S)
def note(m, at, dur, vol, pan):
    f = 440 * 2 ** ((m - 69) / 12) * N / R
    a, n = int(at * R), int(dur * R)
    up, down = int(.4 * R), int(1.2 * R)
    l, q = vol * math.cos(pan * math.pi / 2), vol * math.sin(pan * math.pi / 2)
    for i in range(min(n, R * S - a)):
        e = min(1, i / up, (n - i) / down)
        v = T[int(i * f) % N] * e
        L[a + i] += l * v; Q[a + i] += q * v
for k in range(S // 6):
    for j, m in enumerate(CH[k % 4]):
        note(m, k * 6, 7.2, .085, .25 + .125 * j)
for t in range(0, S, 30):
    for i in range(int(2.5 * R)):
        v = .16 * math.sin(2 * math.pi * 1046.5 * i / R) * math.exp(-i / R * 2.2) * min(1, i / 200)
        L[t * R + i] += v; Q[t * R + i] += v
top = max(max(map(abs, L)), max(map(abs, Q)))
g = 32767 * .6 / top
for x in (L, Q):
    for i in range(R * S):
        x[i] *= g * min(1, i / 4000, (R * S - i) / (2 * R))
pcm = array.array("h", bytes(4 * R * S))
pcm[0::2] = array.array("h", map(int, L)); pcm[1::2] = array.array("h", map(int, Q))
with tempfile.TemporaryDirectory() as d:
    w = wave.open(os.path.join(d, "a.wav"), "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(R); w.writeframes(pcm.tobytes()); w.close()
    subprocess.run(["afconvert", "-f", "m4af", "-d", "aac", "-b", "96000", os.path.join(d, "a.wav"), sys.argv[1]], check=True)
