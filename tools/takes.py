"""Makes the recorded instruments: Resources/samples/{ravi,otto,slainte,piano,bass,jazz,mud,metal,viola,cello}.ogg, core/acoustic/takes.h and the
viola and cello in core/goldberg/zones.h.

    python3 tools/takes.py <folder with the libraries in> [pack ...]

The folder holds clones of these, each named as shown, and two Debian packages unpacked:
    lib_VCSL                                github.com/sgossner/VCSL                                   CC0
    lib_virtuosity_drums                    github.com/sfzinstruments/virtuosity_drums                 CC0
    lib_karoryfer.{meatbass,big-rusty-drums,swirly-drums,black-and-green-guitars,black-and-blue-basses}         CC0
    lib_spanish-classical-guitar, lib_button-accordion-HN      github.com/freepats                     CC0
    lib_karoryfer-bigcat.cello              github.com/sfzinstruments/karoryfer-bigcat.cello               CC0
    lib_electric-guitar-FSBS-direct         github.com/freepats/electric-guitar-FSBS-direct                CC0
    lib_midi-viz                            github.com/jakerainis/midi-viz, for public/kits/crocell: a cut-down CrocellKit by DrumGizmo   CC BY 4.0
    iowa                                    the 2012 viola from theremin.music.uiowa.edu/MIS.html          "for any projects, without restrictions"
    tones                                   github.com/Goodboycat/instrument-tones, for the same viola, plucked
    discord                                 github.com/sfzinstruments/Discord-SFZ-GM-Bank  (sitar, steel guitar)   CC0
    patting                                 github.com/LoveBodhi/pattingthestar-instruments            CC0
    deb_sonic-pi-samples                    the Debian package sonic-pi-samples (tabla)                CC0
    deb_musescore-general-soundfont-lossless    the Debian package of that name (bagpipe)              MIT
It needs ffmpeg, numpy and scipy. Every note is trimmed, levelled and measured for pitch. Held notes have their vibrato ironed out, because the
players add their own, and are given a loop.
"""
import glob, os, re, struct, subprocess, sys, tempfile
import numpy as np
from scipy.interpolate import CubicSpline
from scipy.io import wavfile
from scipy.signal import butter, lfilter, resample_poly, sosfilt, sosfiltfilt
SR = 44100
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = sys.argv[1].rstrip('/') + '/' if len(sys.argv) > 1 else './'

# ------------------------------------------------------------------ reading
def load(f):
    got = sorted(glob.glob(B + f)) or [B + f]
    r = subprocess.run(['ffmpeg', '-v', 'error', '-i', got[0], '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True)
    x = np.frombuffer(r.stdout, '<f4').reshape(-1, 2).astype(float)
    if not len(x): raise SystemExit('cannot read ' + f)
    return x[:, int(np.argmax((x ** 2).sum(0)))].copy()      # one microphone, so that two can't cancel
class SF2:
    """Just enough of a SoundFont reader to get the samples out."""
    def __init__(s, f):
        b = open(f, 'rb').read(); c = {}; i = 12
        while i + 8 <= len(b):
            n = struct.unpack('<I', b[i + 4:i + 8])[0]
            if b[i:i + 4] == b'LIST':
                j = i + 12
                while j < i + 8 + n: m = struct.unpack('<I', b[j + 4:j + 8])[0]; c[b[j:j + 4]] = b[j + 8:j + 8 + m]; j += 8 + m + (m & 1)
            i += 8 + n + (n & 1)
        s.pcm = np.frombuffer(c[b'smpl'][:len(c[b'smpl']) // 2 * 2], '<i2'); s.at = {}
        for k in range(0, len(c[b'shdr']) - 46, 46): h = c[b'shdr'][k:k + 46]; s.at[h[:20].split(b'\0')[0].decode('latin1')] = struct.unpack('<IIIII', h[20:40])
    def get(s, name): a = s.at[name]; x = s.pcm[a[0]:a[1]].astype(float) / 32768; return x if a[4] == SR else resample_poly(x, SR, a[4])
fonts = {}
def font(f, name): fonts.setdefault(f, None); fonts[f] = fonts[f] or SF2(sorted(glob.glob(B + f))[0]); return fonts[f].get(name)

# ------------------------------------------------------------------ measuring
midi = lambda f: 69 + 12 * np.log2(f / 440)
hertz = lambda m: 440 * 2 ** ((m - 69) / 12)
def pitch(x, at=0.12, win=0.4, lo=25, hi=2300):
    k = int(np.argmax(np.abs(x) > .25 * np.abs(x).max())); s = x[k + int(at * SR):k + int((at + win) * SR)]
    if len(s) < SR * .06: s = x[k:k + int(win * SR)]
    s = (s - s.mean()) * np.hanning(len(s)); N = 1 << int(np.ceil(np.log2(len(s) * 2))); ac = np.fft.irfft(np.abs(np.fft.rfft(s, N)) ** 2)[:len(s)]; w = np.hanning(len(s)); aw = np.fft.irfft(np.abs(np.fft.rfft(w, N)) ** 2)[:len(s)]; r = ac / ac[0] / (aw / aw[0] + 1e-3)
    a, b = int(SR / hi), min(int(SR / lo), int(len(s) * .6)); q = r[a:b]; top = q.max(); c = [i for i in range(1, len(q) - 1) if q[i] > q[i - 1] and q[i] >= q[i + 1] and q[i] > .9 * top]; i = (c[0] if c else int(np.argmax(q))) + a
    return midi(SR / (i + (r[i - 1] - r[i + 1]) / (2 * (r[i - 1] - 2 * r[i] + r[i + 1]) + 1e-12)))
def rms(x, n): c = np.cumsum(np.concatenate([[0], x ** 2])); i = np.arange(len(x)); a = np.clip(i - n // 2, 0, len(x)); b = np.clip(i + n // 2, 0, len(x)); return np.sqrt((c[b] - c[a]) / np.maximum(1, b - a))
def track(x, f, bw=.045):
    """The pitch from moment to moment: every harmonic's own phase, weighted by its strength."""
    N = len(x); M = 1 << int(np.ceil(np.log2(N))); X = np.fft.fft(x, M); fr = np.fft.fftfreq(M, 1 / SR); num = 0; den = 1e-20
    for h in range(1, 7):
        if h * f > SR * .4: break
        w = np.exp(-.5 * ((fr - h * f) / (min(h * f * bw, .3 * f) + 2)) ** 2) * (fr > 0) * 2; z = np.fft.ifft(X * w)[:N]; d = z[1:] * np.conj(z[:-1]); d = np.concatenate([d[:1], d]); e = abs(z) ** 2 * h * h; num = num + np.angle(d) * SR / 2 / np.pi / h * e; den = den + e
    return num / den
def closer(x, m, times=2):
    """A last look at the pitch: each harmonic's, weighted by how loud it is, as an ear would."""
    for _ in range(times):
        f = hertz(m); N = 32768 if len(x) > 36000 else 16384 if len(x) > 20000 else 8192; w = np.hanning(N); H = 1024; a = np.fft.rfft(x[:N] * w); b = np.fft.rfft(x[H:H + N] * w); s = t = 0
        for h in range(1, 7):
            k = int(round(h * f * N / SR)); q = max(2, int(h * f * .02 * N / SR)); k += int(np.argmax(abs(a[k - q:k + q + 1]))) - q; d = (np.angle(b[k] * np.conj(a[k])) - 2 * np.pi * k * H / N + np.pi) % (2 * np.pi) - np.pi; g = abs(a[k]) ** 2; s += g * 12 * np.log2((k / N + d / (2 * np.pi * H)) * SR / h / f); t += g
        m += float(np.clip(s / t, -.3, .3))
    return m
def steady(x, f, on, passes=4):
    """Plays it back at a speed that undoes the vibrato."""
    y = x
    for p in range(passes):
        q = track(y, f, .045 if p < 2 else .03); r = np.clip(q / f, 2 ** (-.7 / 12), 2 ** (.7 / 12)); a = int((on + .1) * SR); r = sosfiltfilt(butter(2, [14, 24, 30, 30][p], fs=SR, output='sos'), r); r[:a] = np.median(r[a:a + int(.25 * SR)]) if p == 0 else r[a]
        P = np.concatenate([[0], np.cumsum(r)])[:-1]; m = np.arange(0, int(P[-1])); t = np.interp(m, P, np.arange(len(P))); up = resample_poly(y, 2, 1); y = CubicSpline(np.arange(len(up)) / 2, up)(t)
    return y

# ------------------------------------------------------------------ the three sorts of note
packs = {}; zones = []; now = ''
def add(ins, key, y, root, speak=0, loop=0, vel=0, right=None):
    bank = packs.setdefault(now, []); at = sum(map(len, bank)); n = len(y); pad = np.zeros(32 if loop else 96); bank.append(np.concatenate([y, pad])); off = 0
    if right is not None: bank.append(np.concatenate([right, pad])); off = n + len(pad)
    zones.append((now, ins, key, vel, at, n, loop, speak, root, off))
def onset(x, level=.08): return int(np.argmax(np.abs(x) > level * np.abs(x).max()))
def fade(x, part=.3): k = int(part * len(x)); x[-k:] *= np.cos(np.linspace(0, np.pi / 2, k)) ** 2; return x
def struck(ins, x, keep, root=None, target=.13, near=None, vel=0):
    """A string that's been plucked or hit. It dies away by itself. near: about what note it ought to be."""
    x = x[max(0, onset(x) - int(.003 * SR)):][:int(keep * SR)].copy(); m = pitch(x)
    if near is not None: m += 12 * round((near - m) / 12)
    if root is not None: m = root
    q = track(x[:int(1.2 * SR)], hertz(m), .05); a, b = int(.08 * SR), int(min(.6, len(x) / SR * .7) * SR); m = closer(x[int(.15 * SR):], midi(np.median(q[a:b])))
    x = fade(x); x[:40] *= np.linspace(0, 1, 40); x *= target / np.sqrt((x[:int(.3 * SR)] ** 2).mean()); x = np.tanh(x / 1.15) * 1.15; add(ins, -1, x, float(m), vel=vel); print('  %-10s %6.2f  %.2fs peak %.2f' % (ins, m, len(x) / SR, abs(x).max()))
def held(ins, x, first=.7, last=2.6, target=.16, near=None, flatten=True):
    """A note that lasts as long as it's wanted."""
    m = pitch(x, .35, .5)
    if near is not None: m += 12 * round((near - m) / 12)
    e = rms(x, int(.02 * SR)); top = np.percentile(e, 90); on = np.argmax(e > .35 * top) / SR; s0 = max(0, int((on - .12) * SR)); x = x[s0:s0 + int((last + 1.2) * SR)].copy(); on -= s0 / SR; f = hertz(m); y = steady(x, f, on) if flatten else x; last = min(last, len(y) / SR - on - .15); first = min(first, last * .4)
    a, b = int((on + .3) * SR), int((on + last) * SR); e = rms(y, int(.2 * SR)); ref = e[a:b].mean(); g = (ref / np.maximum(e, ref * .25)) ** .8; w = np.clip((np.arange(len(y)) / SR - on - .15) / .3, 0, 1); y = y * (1 + (g - 1) * w); y *= target / np.sqrt((y[a:b] ** 2).mean())
    k = int(min(.2, first * .5) * SR); best = None
    for L in np.arange(first, first + .4, .03):
        la = int((on + L) * SR); u = y[la - k:la]; lo = la + int(min(.9, last * .35) * SR); hi = min(len(y) - 20, int((on + last) * SR)); seg = y[lo - k:hi]
        if len(seg) < 2 * k: continue
        M = 1 << int(np.ceil(np.log2(len(seg) + k))); xc = np.fft.irfft(np.fft.rfft(seg, M) * np.conj(np.fft.rfft(u, M)), M)[:len(seg) - k]; cs = np.cumsum(np.concatenate([[0], seg ** 2])); en = cs[k:k + len(xc)] - cs[:len(xc)]; r = xc / np.sqrt((u * u).sum() * np.maximum(en, 1e-9)); i = int(np.argmax(r))
        if best is None or r[i] > best[0]: best = (float(r[i]), lo + i - la, la)
    c, n, la = best; le = la + n; th = np.linspace(0, 1, k); g = 1 / np.sqrt(th ** 2 + (1 - th) ** 2 + 2 * th * (1 - th) * max(0, c)); true = midi(np.median(track(y[a:b], f, .02)[int(.1 * SR):-int(.1 * SR)])); y = y[:le + 8].copy(); y[le - k:le] = (y[le - k:le] * (1 - th) + y[la - k:la] * th) * g; y[le:le + 8] = y[la:la + 8]
    if ins == 'iPipes': true = closer(y[a:], true)      # the accordion has two reeds to a note on purpose, so leave that in the middle of them
    e = rms(y, int(.01 * SR)); att = int(np.argmax(e > .45 * target)); st = max(0, att - int(.05 * SR)); y = y[st:]; y[:150] *= np.linspace(0, 1, 150); y = np.tanh(y / 1.15) * 1.15; add(ins, -1, y[:le - st + 8], float(true), att - st, la - st); print('  %-10s %6.2f  %.2fs loop %.2fs fits %.2f peak %.2f' % (ins, true, len(y) / SR, n / SR, c, abs(y).max()))
def hit(ins, key, x, keep, peak=.9, root=0.0, part=.35):
    """One stroke on a drum. peak sets how loud it is next to the others of its kind."""
    x = x[max(0, onset(x, .06) - int(.0015 * SR)):][:int(keep * SR)].copy(); x = fade(x, part); x[:12] *= np.linspace(0, 1, 12); x *= peak / abs(x).max(); add(ins, key, x, float(root)); print('  %-10s %-10s %.2fs peak %.2f root %.2f' % (ins, key, len(x) / SR, peak, root))
def wide(f):
    """Both channels."""
    got = sorted(glob.glob(B + f)) or [B + f]; r = subprocess.run(['ffmpeg', '-v', 'error', '-i', got[0], '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True); x = np.frombuffer(r.stdout, '<f4').reshape(-1, 2).astype(float)
    if not len(x): raise SystemExit('cannot read ' + f)
    return x.copy()
def kit(ins, key, vel, parts, keep, root=0.0, part=.5, low=0, swell=False, loud=.55):
    """One stroke on a kit, in stereo. parts: (file, how much of it) for each microphone, which all started together. vel: how hard it was hit, as MIDI
    has it. The strokes of one drum come out about equally loud, whatever vel is, because the player decides that; what's different is the sound."""
    got = [(wide(f), g) for f, g in parts]; n = max(len(x) for x, _ in got); y = np.zeros((n, 2))
    for x, g in got: y[:len(x)] += g * x
    if low: y = sosfilt(butter(2, low, 'high', fs=SR, output='sos'), y, axis=0)
    m = abs(y).max(1); on = 0 if swell else max(0, int(np.argmax(m > .05 * m.max())) - int(.0015 * SR)); y = y[on:][:int(keep * SR)].copy(); k = int(part * len(y)); y[-k:] *= (np.cos(np.linspace(0, np.pi / 2, k)) ** 2)[:, None]; u = 300 if swell else 16; y[:u] *= np.linspace(0, 1, u)[:, None]
    e = rms(np.sqrt((y ** 2).mean(1)), int(.05 * SR)).max(); y *= loud / np.sqrt(abs(y).max() * 3.2 * e); y = np.tanh(y / 1.15) * 1.15; add(ins, key, y[:, 0], float(root), vel=vel, right=y[:, 1]); print('  %-6s %-9s %3d %.2fs peak %.2f' % (ins, key, vel, len(y) / SR, abs(y).max()))
def mix(*parts):
    got = [(load(f), g) for f, g in parts]; n = max(len(x) for x, _ in got); y = np.zeros(n)
    for x, g in got: y[:len(x)] += g * x
    return y
def over(*parts):
    """Two different recordings at once, each from where it starts, and each against its own peak."""
    got = [(load(f), g) for f, g in parts]; got = [(x[max(0, onset(x) - 60):] / abs(x).max(), g) for x, g in got]; n = max(len(x) for x, _ in got); y = np.zeros(n)
    for x, g in got: y[:len(x)] += g * x
    return y
def shelf(x, hz, db, high=True):
    A = 10 ** (db / 40); w = 2 * np.pi * hz / SR; c, s = np.cos(w), np.sin(w) / np.sqrt(2); q = 2 * np.sqrt(A) * s; t = 1 if high else -1
    return lfilter([A * ((A + 1) + t * (A - 1) * c + q), -2 * t * A * ((A - 1) + t * (A + 1) * c), A * ((A + 1) + t * (A - 1) * c - q)], [(A + 1) - t * (A - 1) * c + q, 2 * t * ((A - 1) - t * (A + 1) * c), (A + 1) - t * (A - 1) * c - q], x)
def bell(x, hz, db, q=1.0): A = 10 ** (db / 40); w = 2 * np.pi * hz / SR; a = np.sin(w) / 2 / q; return lfilter([1 + a * A, -2 * np.cos(w), 1 - a * A], [1 + a / A, -2 * np.cos(w), 1 - a / A], x)

# ------------------------------------------------------------------ what's in each pack
V = 'lib_VCSL/'; GM = 'discord/Discord GM/Melodic/'; D = 'lib_virtuosity_drums/Samples/'; R = 'lib_karoryfer.big-rusty-drums/Samples/'
def ravi():
    for n in (1, 3, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24, 26): struck('iSitar', load(GM + '105-Sitar/Str%02d.flac' % n), 4.2 if n < 12 else 3.2 if n < 18 else 2.4)
    for n in (2, 6, 8, 10, 12): struck('iTanpura', load(GM + '105-Sitar/Str%02d.flac' % n), 8 if n != 2 else 5.4)
    for n in ('G#4', 'A#4', 'C5', 'C#5', 'G5'): held('iBansuri', font('patting/Bansuri Raw.sf2', 'Bansuri %sL' % n), .8, 3.0)
    T = 'deb_sonic-pi-samples/usr/share/sonic-pi/samples/tabla_'
    for n in (2, 3, 5, 6, 7): hit('iTabla', 'tGe', load(T + 'ghe%d.flac' % n), 1.6, .95, root=42.2)
    for n in (1, 2, 3): hit('iTabla', 'tKe', load(T + 'ke%d.flac' % n), .1, .62, part=.2)
    for n, r in (('na', 63.2), ('na_o', 63.2)): hit('iTabla', 'tNa', load(T + n + '.flac'), .9, .85, root=r)
    hit('iTabla', 'tTin', load(T + 'na_o.flac'), 1.4, .60, root=63.2); hit('iTabla', 'tTin', load(T + 'tun2.flac'), 1.4, .72, root=63.24)
    for n, r in ((1, 63.19), (3, 63.24)): hit('iTabla', 'tTun', load(T + 'tun%d.flac' % n), 1.8, .85, root=r)
    for n in ('te1', 'te2', 'te_m'): hit('iTabla', 'tTe', load(T + n + '.flac'), .2, .62)
    for n in ('te_ne', 're'): hit('iTabla', 'tRe', load(T + n + '.flac'), .2, .55)
def otto():
    for n in ('C2', 'D#2', 'G2', 'A2', 'C3', 'E3', 'F#3', 'A3', 'C4', 'D#4', 'G4', 'A4'): x = load('lib_spanish-classical-guitar/samples/%s.flac' % n); struck('iOud', bell(shelf(x, 2200, 5), 260, -3, 1.2), 2.4)
    for n in ('B1', 'C#2', 'D#2', 'F#2', 'G#2', 'B2', 'C#3', 'D#3', 'F#3', 'G#3', 'B3', 'C#4', 'D#4', 'F#4', 'G#4', 'B4'): struck('iQanun', shelf(load(V + 'Chordophones/Zithers/Dan Tranh/Normal/%s_%s_1.wav' % (n, 'mf' if n in ('C#2', 'D#2') else 'f')), 2500, 4), 2.8 if n[-1] < '4' else 2.0)
    for n in ('C4', 'D4', 'G4', 'A4', 'B4', 'C#5', 'D#5', 'A5'): held('iNay', font('patting/Beixiao-Raw.sf2', 'Beixiao %sL' % n), .7, 2.9)
    P = V + 'Membranophones/Struck Membranophones/'; d = P + 'Darbuka/Darbuka_%d_hit_vl%d_rr%d.wav'; t = V + 'Idiophones/Struck Idiophones/Tambourine '
    for r in (1, 2): hit('iDarbuka', 'dDum', load(d % (1, 2, r)), .9, 1.0); hit('iDarbuka', 'dTek', load(d % (2, 2, r)), .6, .8); hit('iDarbuka', 'dSlap', load(d % (3, 2, r)), .5, .8); hit('iDarbuka', 'dKa', load(d % (4, 2, r)), .6, .5)
    for r in (1, 2): s = P + 'Frame Drum/HDrumS_Hit%s_v3_rr%d_Sum.wav'; hit('iRiq', 'dDum', over((s % ('', r), 1), (t + '1/Tamb1_Hit_v1_rr1_Mid.wav', .28)), .9, .9); hit('iRiq', 'dTek', over((s % ('Muted', r), .7), (t + ('1/Tamb1_Hit_v2_rr1_Mid.wav' if r == 1 else '2/Tamb2_Hit_v2_rr2_Mid.wav'), .6)), .6, .75)
    for r in (3, 4): hit('iRiq', 'dJingle', load(t + '2/Tamb2_Shake_rr%d_Mid.wav' % r), .45, .42)
def slainte():
    for n in ('C4', 'D4', 'E4', 'F#4', 'G#4', 'A#4', 'C5', 'D5', 'E5', 'G5', 'A#5'): held('iWhistle', load(V + 'Aerophones/Edge-blown Aerophones/Baroque Soprano Recorder/Sustain/SopRecorder_Sus_%s_rr1_Main.wav' % n), .6, 2.4)
    for n in ('A4', 'F5', 'C6', 'D#6', 'G6', 'D7'): held('iPipes', font('deb_musescore-general-soundfont-lossless/usr/share/sounds/sf2/*.sf2', 'Bagpipe ' + n), .4, 2.1, flatten=False)
    for n in ('B3', 'D4', 'F#4', 'G4', 'A4', 'B4', 'C5', 'D5', 'E5', 'F#5', 'G5', 'A5', 'B5', 'D6', 'E6', 'G6'): held('iBox', load('lib_button-accordion-HN/Button Accordion HN %s.flac' % n), .35, 1.5, flatten=False)
    for n in ('043__G2', '046_Bb2', '049_Db3', '052__E3', '055__G3', '058_Bb3', '061_Db4', '064__E4', '068_Ab4', '071__B4'): struck('iBouzouki', shelf(load(GM + '026-Acoustic Guitar (steel)/MartinGM2_%s_1.wav' % n), 2500, 5), 2.6)
    f = V + 'Membranophones/Struck Membranophones/Frame Drum/HDrumL_Hit%s_v3_rr%d_Sum.wav'
    for r in (1, 2): hit('iBodhran', '36', load(f % ('', r)), 1.1, 1.0); hit('iBodhran', '38', load(f % ('Muted', r)), .6, .8); hit('iBodhran', '42', load(D + 'mid/snare/mid_snare_crossstick_vl%d.flac' % (9 + r)), .15, .6)
def piano():
    for n in ('G#1', 'C2', 'E2', 'G#2', 'C3', 'E3', 'G#3', 'C4', 'E4', 'G#4', 'C5', 'E5', 'G#5', 'C6'): struck('iPiano', load(V + 'Chordophones/Zithers/Grand Piano, Steinway B/Sus/JHPiano_Sus_Close_%s_vl3_rr1.wav' % n), 5.0 if n[-1] < '4' else 3.6 if n[-1] < '5' else 2.4)
def bass():
    for k, n in enumerate(('eb1', 'gb1', 'a1', 'c2', 'eb2', 'gb2', 'a2', 'c3', 'eb3', 'gb3', 'a3')):
        for v, r in ((3, 1), (3, 2)): struck('iBass', load('lib_karoryfer.meatbass/Samples/pizz/%s_vl%d_rr%d.*' % (n, v, r)), 2.6, near=27 + 3 * k)
def jazz():
    for n in ('A#1', 'C2', 'E2', 'G#2', 'A#2', 'D3', 'E3', 'G#3', 'A#3', 'D4', 'E4', 'G#4'): held('iTenor', load(V + 'Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato/BrettTenor_NV_Main_%s_vl3_rr1.wav' % n), .7, 2.6)
    b = V + 'Membranophones/Struck Membranophones/Bongos/Bongo%s_v3_rr%d_Mid.wav'
    for r in (1, 2): hit('iBongo', '36', load(b % ('L_Hit1', r)), .5, .9); hit('iBongo', '38', load(b % ('H_HitMuted1', r)), .3, .7); hit('iBongo', '42', load(b % ('H_Hit1', r)), .45, .85)
    # the overheads are the picture, the microphones in the middle and by the drum fill it in, and the room is the room
    def d(key, vel, name, keep, oh=1, mid=.5, room=.35, close=None, g=0, **k): f, t = name.split('/'); kit('iKit', key, vel, [(D + '%s/%s/%s_%s.flac' % (m, f, m, t), q) for m, q in (('oh', oh), ('mid', mid), ('room', room), (close, g)) if q], keep, **k)
    for v, vel in ((2, 24), (3, 58), (4, 100)):
        for r in (1, 2): d('kKick', vel, 'kick/kick_snon_vl%d_rr%d' % (v, r), .8, .8, .9, .3, 'kickmic', .35)
    for v, vel in ((8, 20), (10, 20), (15, 42), (17, 42), (21, 60), (23, 60), (27, 82), (29, 82), (33, 112), (34, 112)): d('kSnare', vel, 'snare/snare_center_vl%d' % v, .7, 1, .35, .3, 'snaremic', .25, low=70)
    for v, vel in ((7, 50), (8, 50), (11, 90), (12, 90)): d('kRim', vel, 'snare/snare_crossstick_vl%d' % v, .45, 1, .4, .3, low=90)
    for v, vel in ((1, 26), (2, 50), (3, 76)):
        for r in (1, 2, 3) if v < 3 else (1, 2, 3, 4): d('kRide', vel, 'ride/ride_ride_vl%d_rr%d' % (v, r), 3.6, 1, .1, .15, part=.75, low=200)
    for v, vel in ((1, 50), (2, 95)):
        for r in (1, 2): d('kCrash', vel, 'crash/crash_crash_vl%d_rr%d' % (v + 1, r), 4.5, 1, .25, .3, part=.75, low=120)
    for v, vel in ((2, 45), (3, 90)):
        for r in (1, 2): d('kHatFoot', vel, 'hh/hh_pedal_vl%d_rr%d' % (v, r), .4, 1, .3, .3, low=150); d('kHatShut', vel, 'hh/hh_closed_vl%d_rr%d' % (v, r), .4, 1, .3, .25, low=150)
    for v, vel in ((6, 36), (10, 68), (11, 68), (14, 104)): d('kHigh', vel, 'htom/htom_center_vl%d' % v, 1.1, 1, .5, .3); d('kLow', vel, 'ltom/ltom_center_vl%d' % v, 1.5, 1, .7, .3); 
    for v, vel in ((8, 50), (12, 95)): d('kMid', vel, 'ltom/ltom_center_vl%d' % v, 1.1, 1, .6, .3, root=3)
    # brushes: a long stir round the head, and the tap that goes with it
    w = 'lib_karoryfer.swirly-drums/Samples/'
    for r in (1, 2, 3): kit('iKit', 'kBrush', 0, [(w + 'snare_stir/stir_dl2_rr%d.wav' % r, 1)], 1.5, part=.7, low=150, swell=True)
    for v, vel in ((3, 30), (6, 55), (9, 85)):
        for r in (1, 2): kit('iKit', 'kTap', vel, [(w + 'snare_main/snare_hit_vl%d_rr%d_top.wav' % (v, r), 1), (w + 'snare_main/snare_hit_vl%d_rr%d_btm.wav' % (v, r), .6)], .6, low=120)
def rusty(key, vel, name, keep, oh=1, close=.4, mic='cl', root=0.0, part=.5, low=0): kit('iKit', key, vel, [(R + name % 'oh', oh), (R + name % mic, close)], keep, root, part, low, loud=.72)
def mud():
    G = 'lib_karoryfer.black-and-green-guitars/Samples/green/ord/twang_%s_%s_rr%d.wav'
    for n in ('e3', 'g3', 'bb3', 'db4', 'e4', 'g4', 'bb4', 'db5', 'e5', 'g5', 'bb5', 'db6', 'e6', 'g6', 'bb6', 'db7'):
        long = 3.6 if n[-1] < '5' else 3.0 if n[-1] < '6' else 1.8
        for v, r, vel in (('mf', 1, 62), ('f', 1, 98), ('f', 2, 98)):
            if n[-1] < '7' or (v, r) == ('f', 1): struck('iGuitar', load(G % (n, v, r)), long if v == 'f' else long * .8, vel=vel)
    # two small harmonicas, one in C and one in F, because that's what it's played on. Only the bottom notes come from a big one
    for n in ('C2', 'E2', 'G2'): held('iHarp', load(V + 'Aerophones/Free Aerophones/Harmonica-Hohner-Super64/Sustains/Normal/Hohner-Super64_Normal _%s.wav' % n), .6, 2.6)
    for h, n in (('C', 'C3'), ('C', 'E3'), ('F', 'F3'), ('C*Soft', 'G3'), ('F', 'A3'), ('F', 'C4'), ('C', 'E4'), ('F', 'F4'), ('C', 'G4'), ('F', 'A4'), ('F', 'C5'), ('C', 'E5')):
        k = h.split('*'); held('iHarp', load(V + 'Aerophones/Free Aerophones/Harmonica-Hohner-Special20-%s/Sustains/%s/*_%s.wav' % (k[0], k[-1] if len(k) > 1 else 'Normal', n)), .6, 3.0)
    for v, vel in ((5, 34), (9, 66), (12, 98)):
        for r in (1, 2): rusty('kKick', vel, 'kick_24/kick/%%s/k_vl%d_rr%d.flac' % (v, r), .7, 1, 1.0, 'kick')
    for v, vel in ((3, 24), (5, 48), (7, 74), (9, 104)):
        for r in (1, 2): rusty('kSnare', vel, 'snare_14/center/%%s/sn_center_vl%d_rr%d.flac' % (v, r), .7, 1, .4, 'top', low=70)
    for v, vel in ((3, 34), (6, 64), (9, 96)):
        for r in (1, 2): rusty('kRide', vel, 'ride_22/rd/%%s/rd_vl%d_rr%d.flac' % (v, r), 3.0, 1, .15, part=.75, low=200)
    for v, vel in ((3, 60), (4, 100)): rusty('kCrash', vel, 'crash_17/cr/%%s/cr_vl%d_rr1.flac' % v, 4.0, 1, .2, part=.75, low=120)
    for v, vel in ((3, 40), (5, 70), (7, 100)):
        for r in (1, 2): rusty('kHatShut', vel, 'hihat_14/tc/%%s/ht_tc_vl%d_rr%d.flac' % (v, r), .35, 1, .3, low=150)
    for v, vel in ((2, 50), (4, 90)):
        for r in (1, 2): rusty('kHatFoot', vel, 'hihat_14/chik/%%s/ht_chik_vl%d_rr%d.flac' % (v, r), .35, 1, .3, low=150)
    for v, vel in ((3, 50), (5, 90)):
        rusty('kHigh', vel, 'tom_14/center/%%s/t14_vl%d_rr1.flac' % v, .9, 1, .6); rusty('kMid', vel, 'tom_15/center/%%s/t15_vl%d_rr1.flac' % v, 1.0, 1, .6)
        for r in (1, 2): rusty('kLow', vel, 'tom_18/center/%%s/t18_vl%d_rr%d.flac' % (v, r), 1.2, 1, .7)
    for r in (1, 2): rusty('kRim', 80, 'snare_14/sidestick/%%s/sn_ss_vl3_rr%d.flac' % r, .4, 1, .4, 'top', low=90)
def metal():
    for n in ('b1', 'd2', 'f2', 'ab2', 'b2', 'd3', 'f3', 'ab3', 'b3', 'd4'):
        for r in (1, 2): struck('iLowGuitar', load('lib_karoryfer.black-and-blue-basses/Samples/darkblack/reg/darkblack_%s_f_rr%d.*' % (n, r)), 2.4)
    for n, m in (('C2_s1', 36), ('E2_s1', 40), ('F2_s1', 41), ('A2_s2', 45), ('C3_s2', 48), ('D3_s3', 50), ('E3_s3', 52), ('G3_s4', 55), ('B3_s5', 59), ('C#4_s5', 61), ('E4_s6', 64), ('G4_s6', 67), ('B4_s6', 71), ('C5_s6', 72), ('D5_s6', 74), ('F5_s6', 77), ('G#5_s6', 80), ('A#5_s6', 82), ('C#6_s6', 85)):
        for r in (1, 2, 3) if m < 56 else (1, 2): struck('iGuitar', load('lib_electric-guitar-FSBS-direct/samples/bridge/%s_%02d.wav' % (n, r)), 3.4 if m < 56 else 3.0 if m < 72 else 2.0, near=m)
    K = 'lib_midi-viz/public/kits/crocell/%s/v%03d-rr%d.flac'
    def c(key, d, keep, *layers, part=.5, low=0, root=0.0):
        for v, vel, n in layers:
            for r in range(1, n + 1): kit('iHard', key, vel, [(K % (d, v, r), 1)], keep, root, part, low)
    c('kKick', 'kick', .5, (64, 60, 2), (95, 88, 4), (127, 114, 4)); c('kSnare', 'snare', .6, (46, 30, 2), (80, 62, 3), (111, 92, 4), (127, 116, 4)); c('kHigh', 'tom1', .9, (79, 60, 1), (127, 104, 2)); c('kMid', 'tom2', 1.0, (74, 60, 1), (127, 104, 2)); c('kLow', 'tom4', 1.3, (68, 60, 1), (127, 104, 2))
    c('kHatShut', 'hihat_closed', .35, (59, 45, 2), (106, 90, 3)); c('kHatFoot', 'hihat_pedal', .35, (75, 50, 1), (127, 95, 2)); c('kRide', 'ride_bow', 2.6, (94, 60, 2), (127, 100, 3), part=.7); c('kCrash', 'crash1', 3.6, (88, 70, 1), (127, 110, 2), part=.7); c('kCrash', 'crash2', 3.6, (127, 110, 1), part=.7)
def viola():
    for s in ('sulC.C3', 'sulC.Eb3', 'sulC.Gb3', 'sulG.A3', 'sulG.C4', 'sulD.Eb4', 'sulD.Gb4', 'sulA.A4', 'sulD.C5', 'sulA.Eb5', 'sulA.Gb5', 'sulA.Ab5', 'sulA.Bb5', 'sulA.B5'): held('iViola', load('iowa/Viola.arco.ff.%s.stereo.aif' % s), .8, 2.9)
    for n in ('C3', 'Ds3', 'Fs3', 'A3', 'C4', 'Ds4', 'Fs4', 'A4', 'C5'): struck('pluck', load('tones/solo-viola-pizz/%s.ogg' % n), .9, near={'C': 0, 'D': 3, 'F': 6, 'A': 9}[n[0]] + 12 * (int(n[-1]) + 1))
def cello():
    for k, n in enumerate(('C1', 'Eb1', 'Gb1', 'A1', 'C2', 'Eb2', 'Gb2', 'A2', 'C3', 'Eb3', 'Gb3', 'A3', 'C4')): held('cello', load('lib_karoryfer-bigcat.cello/Samples/sus/%s_f_g.wav' % n), .9, 3.0, near=36 + 3 * k)
    for k, n in enumerate(('C1', 'Eb1', 'Gb1', 'A1', 'C2', 'Eb2', 'Gb2', 'A2', 'C3', 'Eb3', 'Gb3')): struck('pluck', load('lib_karoryfer-bigcat.cello/Samples/pizzcato/%s_1.wav' % n), 1.5, near=36 + 3 * k)
ORDER = ('ravi', 'otto', 'slainte', 'piano', 'bass', 'jazz', 'mud', 'metal', 'viola'); ALL = ORDER + ('cello',)
if __name__ == '__main__':
    for now in ALL: print(now); globals()[now]()
    out = ROOT + '/Resources/samples/'; total = 0
    for n in ALL:
        y = np.concatenate(packs[n]); w = tempfile.mktemp('.wav'); wavfile.write(w, SR, np.round(np.clip(y / (1.6 if n in ('viola', 'cello') else 1.2), -1, 1) * 32767).astype(np.int16)); subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', w, '-c:a', 'libvorbis', '-q:a', '5' if n in ('viola', 'cello') else '3', '-map_metadata', '-1', '-fflags', '+bitexact', '-flags:a', '+bitexact', out + n + '.ogg'], check=True); os.unlink(w); b = os.path.getsize(out + n + '.ogg'); total += b; print('%-9s %5.1f s %5d KB' % (n, len(y) / SR, b // 1024))
    print('%d KB' % (total // 1024))
    # Goldberg has the viola and the cello too, and its violin does for the fiddle
    zf = ROOT + '/core/goldberg/zones.h'; old = open(zf).read(); mine = re.findall(r'\{ [03], 0, \d+, \d+, [\d.]+f, \d+, \d+, \d+ \}', old); new = []
    for z in zones:
        if z[0] in ('viola', 'cello'): b = 1 if z[0] == 'viola' else 2; new.append('{ %d, %d, %d, %d, %.3ff, %d, %d, %d }' % (b + (3 if z[1] == 'pluck' else 0), b, z[4], z[5], z[8], z[7], z[6], z[5] - 8 if z[6] else 0))
    head = old[:old.index('    { ')]; open(zf, 'w').write(head + ''.join('    %s,\n' % q for q in mine + new) + old[old.index('};', old.index('kZone[]')):])
    zones = [z for z in zones if z[1] not in ('pluck', 'cello')]
    for a in re.findall(r'\{ 0, 0, (\d+), \d+, ([\d.]+)f, (\d+), (\d+), (\d+) \}', old): zones.append(('violin', 'iFiddle', -1, 0, int(a[0]), int(a[4]) + 8, int(a[3]), int(a[2]), float(a[1]), 0))
    L = ['// Made by tools/takes.py. Where each recorded note or stroke is in its pack, at 44.1 kHz.', '#pragma once', '#include "household.h"', 'namespace acoustic', '{', 'enum Pack { ' + ', '.join('p' + n.capitalize() for n in ORDER) + ', pViolin, kPacks };',
         '/** vel: how hard it was played, 0 to 127, or 0 if there\'s only the one way. right: how far on the other channel is, if it\'s in stereo. loop: where it goes back to, or 0. speak: where the note has got going. root: the pitch it was played at. */', 'struct Zone { uint8_t pack, ins; int8_t key; uint8_t vel; int32_t at, len, loop, speak; float root; int32_t right; };', 'inline constexpr Zone kZone[] = {']
    L += ['    { p%s, %s, %s, %d, %d, %d, %d, %d, %.3ff, %d },' % (z[0].capitalize(), *z[1:10]) for z in zones] + ['};', '} // namespace acoustic', '']
    open(ROOT + '/core/acoustic/takes.h', 'w').write('\n'.join(L))
