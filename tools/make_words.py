# Makes core/dance/Words.cpp: 20 words by 3 Flite voices (needs flite and numpy, Linux). The order must match kWord in core/dance/house.h.
import subprocess, wave, tempfile, os, numpy as np
# Spelt for the ear, not the eye: "base" for Bass (or it says the fish), "raive" for Rave, "ree wined" for Rewind. The bubbles use kWord.
words = ["yeah!", "hey!", "come on!", "higher!", "louder!", "again!", "base!", "move!", "raive!", "jungle!", "acid!", "love.", "dream.", "breathe.", "listen.", "massive!", "ree wined!", "house!", "now!", "dance!"]
blob, idx = b'', []
for v in ("awb", "rms", "slt"):
    for w in words:
        f = os.path.join(tempfile.gettempdir(), "w.wav")
        subprocess.run(["flite", "-voice", v, "--setf", "duration_stretch=1.35", "-t", w, "-o", f], check=True)
        a = wave.open(f); sr = a.getframerate(); x = np.frombuffer(a.readframes(-1), np.int16).astype(float) / 32768
        if sr != 16000: x = np.interp(np.arange(0, len(x), sr / 16000), np.arange(len(x)), x)
        x -= x.mean(); e = np.sqrt(np.convolve(x * x, np.ones(160) / 160, "same")); on = np.where(e > e.max() * 0.03)[0]; x = x[max(0, on[0] - 60):min(len(x), on[-1] + 500)]
        x = np.append(x[0], x[1:] - 0.35 * x[:-1]); g = np.sqrt(np.mean(np.sort(np.abs(x))[-len(x) // 3:] ** 2)); x = np.tanh(x / g * 0.75); x /= np.abs(x).max(); n = min(200, len(x)); x[-n:] *= np.linspace(1, 0, n)
        q = np.round(np.sign(x) * np.log1p(255 * np.abs(x)) / np.log(256) * 127).astype(int) + 128
        idx.append((len(blob), len(x))); blob += bytes(q.astype(np.uint8).tolist())
while len(blob) % 8: blob += b"\x80"
u = np.frombuffer(blob, "<u8"); here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "core", "dance", "Words.cpp")
with open(here, "w") as f:
    f.write('// The kitchen mic: 20 words by 3 voices, 16 kHz, mu-law. Spoken by Flite (CMU, free licence; voices awb, rms, slt). Made by docs/make_words.py.\n#include "words.h"\nnamespace lctp\n{\nconst WordClip kClip[3][20] = {\n')
    for v in range(3): f.write("    { " + ", ".join("{ %d, %d }" % idx[v * 20 + i] for i in range(20)) + " },\n")
    f.write("};\nconst uint64_t kWordData[] = {\n")
    for i in range(0, len(u), 8): f.write(",".join("0x%xu" % z + "ll" for z in u[i:i + 8]) + ",\n")
    f.write("};\n}\n")
print(len(blob), "bytes,", round(sum(b for a, b in idx) / 16000, 1), "seconds")
