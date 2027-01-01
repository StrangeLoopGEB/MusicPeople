// The sounds of the Oblique house. A felt piano, which is a recording, and a choir on tape, glass and bells, and a drone, all made here from nothing.
// Each goes through a tape machine of its own that isn't quite steady, then into two shared things: a pair of tape machines
// with one long loop of tape between them, so what's played comes back seconds later, and a very large room.
#pragma once
#include "house.h"
#include "../acoustic/studio.h"
#include "../acoustic/takes.h"
#include <array>
#include <vector>

namespace oblique
{
inline constexpr float kTau = 6.2831853f;
inline float tanhFast (float x) { x = std::clamp (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float midiHz (float m) { return 440 * std::exp2 ((m - 69) / 12); }
struct Hiss { uint32_t s = 1; float tick() { s = s * 1664525u + 1013904223u; return (float) (int32_t) s * (1.0f / 2147483648.0f); } };
struct Late { static constexpr int kSize = 32768, kMax = kSize - 1; std::vector<float> b; int n = 0, w = 0; void set (int d) { d = std::clamp (d, 0, kMax); if (b.empty()) b.assign ((size_t) kSize, 0.0f); if (d == n) return; n = d; std::fill (b.begin(), b.end(), 0.0f); } float tick (float x) { if (n == 0) return x; b[(size_t) w] = x; const float y = b[(size_t) ((w - n) & kMax)]; w = (w + 1) & kMax; return y; } };

/** How each note is shaped, whoever plays it. */
struct Shape
{
    float env = 0, to = 0, up = 1, down = 1, tail = 0; int left = 0; bool on = false, back = false;
    void start (float attack, float release, float secs, bool backwards, float sr) { on = true; back = backwards; left = std::max (1, (int) (secs * sr)); to = 1; if (back) { env = 0.02f; tail = std::exp (std::log (50.0f) / (float) left); down = 1 - std::exp (-1 / (0.02f * sr)); } else { env = 0; up = 1 - std::exp (-1 / (std::max (0.0008f, attack) * 0.4f * sr)); down = 1 - std::exp (-1 / (std::max (0.01f, release) * 0.4f * sr)); } }
    void stop (float secs, float sr) { left = 0; to = 0; down = std::max (down, 1 - std::exp (-1 / (secs * 0.4f * sr))); }
    float tick() { if (left > 0 && --left == 0) to = 0; if (to > 0) { if (back) env = std::min (1.0f, env * tail); else env += (1 - env) * up; } else { env -= env * down; if (env < 1e-4f) on = false; } return env; }
};

/** A struck or stroked thing: a handful of partials, each dying at its own rate. Piano, electric piano, bells and bowed glass are all this. */
struct Struck
{
    static constexpr int kPartials = 8; Shape s; float c[kPartials] = {}, q[kPartials] = {}, amp[kPartials] = {}, fall[kPartials] = {}, hz[kPartials] = {}, rc[kPartials] = {}, rs[kPartials] = {}; int n = 0, age = 0; float knock = 0, knockFall = 0, knockLp = 0, wow = 0, bend = 0, bendTo = 0, ph = 0, pan = 0, gain = 1; Hiss h; const acoustic::Zone* z = nullptr; const int16_t* d = nullptr; double pos = 0, inc = 1; float f1 = 0, f2 = 0, felt = 1;      // a real piano, with a strip of felt in the way
    void start (const Event& e, float secs, float sr, uint32_t seed, const int16_t* piano)
    {
        const bool nell = e.who == Nell; const float f = midiHz (e.note), v = e.vel / 127.0f, br = e.bright; h.s = seed | 1; age = 0; wow = e.wow; bend = e.bend; ph = h.tick() * 3; pan = std::clamp (((float) e.note - (nell ? 80.0f : 70.0f)) / 34.0f, -0.8f, 0.8f) * (nell ? -1.0f : 1.0f);
        static constexpr float ratio[4][kPartials] = { { 1, 2, 3, 4, 5, 6, 7, 1.0021f }, { 1, 2, 1.0016f, 3, 7.02f, 14.1f, 0, 0 }, { 1, 2.003f, 2.756f, 4.07f, 5.404f, 1.0032f, 8.93f, 0 }, { 1, 1.0041f, 2.32f, 4.25f, 2.324f, 0, 0, 0 } };
        static constexpr float level[4][kPartials] = { { 1, 0.5f, 0.24f, 0.13f, 0.07f, 0.04f, 0.022f, 0.75f }, { 1, 0.16f, 0.7f, 0.05f, 0.16f, 0.03f, 0, 0 }, { 0.8f, 0.42f, 0.34f, 0.2f, 0.14f, 0.55f, 0.05f, 0 }, { 0.9f, 0.7f, 0.22f, 0.07f, 0.14f, 0, 0, 0 } };
        const int kind = (nell ? 2 : 0) + (e.patch ? 1 : 0); const float life = kind == 0 ? 7.0f * std::pow (220 / f, 0.55f) : kind == 1 ? 6.0f * std::pow (220 / f, 0.4f) : kind == 2 ? 6.5f * std::pow (600 / f, 0.5f) : 60.0f; float sum = 0; n = 0;
        for (int i = 0; i < kPartials; ++i)
        {
            const float r = ratio[kind][i]; if (r <= 0) break; const float stiff = kind == 0 ? std::sqrt (1 + 0.00035f * r * r) : 1.0f, x = f * r * stiff; if (x > 0.44f * sr) continue; const float dull = std::pow (0.22f + 0.55f * br + 0.35f * v * v, std::max (0.0f, r - 1.01f) * (kind == 0 ? 0.62f : 0.3f)); const float a = level[kind][i] * dull, p = h.tick() * 0.6f;
            hz[n] = x; amp[n] = a; c[n] = std::sin (p); q[n] = std::cos (p); const float t = e.back ? 60.0f : kind == 1 && r > 6 ? 0.35f : life / (0.75f + 0.25f * r * (kind == 2 ? 1.5f : 1.0f)); fall[n] = std::exp (-1 / (t * 0.45f * sr)); sum += a; ++n;
        }
        gain = std::pow (v, 1.4f) / std::sqrt (sum) * (kind == 0 ? 0.62f : kind == 1 ? 0.5f : kind == 2 ? 0.26f : 0.24f); knock = e.back || kind > 1 ? 0.0f : 0.10f * v * (kind == 0 ? 1.0f : 0.4f); knockFall = std::exp (-1 / (0.012f * sr)); knockLp = 0;
        if (kind == 0 && ! e.back && piano != nullptr) { float near_ = 1e9f; for (auto& t : acoustic::kZone) if (t.ins == acoustic::iPiano && std::abs (t.root - (float) e.note) < near_) { near_ = std::abs (t.root - (float) e.note); z = &t; } d = piano + z->at; pos = 0; f1 = f2 = 0; felt = 1 - std::exp (-kTau * (420 + 2600 * br + 1500 * v * v) / sr); gain = 2.6f * std::pow (v, 1.3f); knock *= 0.25f; }
        s.start (kind == 3 ? 0.9f + 1.2f * e.soft : 0.004f + (kind == 0 ? 0.006f : 0.001f) + 0.5f * e.soft, kind == 0 ? 1.4f : kind == 1 ? 1.1f : kind == 2 ? 5.0f : 2.2f, secs, e.back, sr); turn (sr);
    }
    void turn (float sr) { ph += 32 / sr; const float semis = bend * std::exp (-ph * 0.6f) + wow * (0.5f * std::sin (ph * 5.1f) + 0.22f * std::sin (ph * 17.3f)) + 0.02f * std::sin (ph * 2.3f), m = kTau / sr * std::exp2 (semis / 12); for (int i = 0; i < n; ++i) { const float w = std::min (3.0f, hz[i] * m); rc[i] = std::cos (w); rs[i] = std::sin (w); } if (z) inc = 44100 / sr * std::exp2 (((double) std::log2 (hz[0] / 440) * 12 + 69 - z->root + semis) / 12); }
    float tick (float sr)
    {
        if ((++age & 31) == 0) { turn (sr); if ((age & 1023) == 0) for (int i = 0; i < n; ++i) { const float g = 1.5f - 0.5f * (c[i] * c[i] + q[i] * q[i]); c[i] *= g; q[i] *= g; } }
        float x = 0; if (z) { const int i = (int) pos; if (i < z->len - 4) { const float f = (float) (pos - i), a = d[i > 0 ? i - 1 : 0], b = d[i], g = d[i + 1], k = d[i + 2], y = (b + 0.5f * f * (g - a + f * (2 * a - 5 * b + 4 * g - k + f * (3 * (b - g) + k - a)))) * (1.2f / 32768); pos += inc; f1 += felt * (y - f1); f2 += felt * (f1 - f2); x = f2; } } else for (int i = 0; i < n; ++i) { const float a = c[i] * rc[i] + q[i] * rs[i], b = q[i] * rc[i] - c[i] * rs[i]; c[i] = a; q[i] = b; amp[i] *= fall[i]; x += a * amp[i]; }
        if (knock > 1e-5f) { knockLp += 0.09f * (h.tick() - knockLp); x += knockLp * knock * 8; knock *= knockFall; } return x * s.tick() * gain;
    }
};

/** Voices recorded to tape long ago: one cycle of a sung vowel, read by three singers who don't quite agree. */
struct Sung
{
    static constexpr int kSize = 1024; Shape s; std::array<float, kSize + 1> w {}; float ph[3] = {}, inc = 0, vib[3] = {}, step[3] = {}, wow = 0, bend = 0, clock = 0, gain = 0, air = 0, airLp = 0; int age = 0; Hiss h;
    void start (const Event& e, float secs, float sr, uint32_t seed)
    {
        const float f = midiHz (e.note), v = e.vel / 127.0f; h.s = seed | 1; age = 0; clock = 0; wow = e.wow; bend = e.bend; inc = f / sr; for (auto& p : ph) p = 0.5f + 0.5f * h.tick(); for (auto& p : vib) p = 3 * h.tick();
        static constexpr float formant[3][4][2] = { { { 730, 1 }, { 1120, 0.5f }, { 2650, 0.13f }, { 3400, 0.08f } }, { { 330, 1 }, { 760, 0.4f }, { 2500, 0.04f }, { 3300, 0.02f } }, { { 420, 0.8f }, { 1300, 0.55f }, { 2300, 0.35f }, { 3600, 0.2f } } };
        const int kind = std::clamp ((int) e.patch, 0, 2); w.fill (0); float power = 0; const int most = std::min (40, (int) (std::min (0.42f * sr, 1800 + 4200 * e.bright) / f));
        for (int k = 1; k <= std::max (1, most); ++k)
        {
            const float x = f * (float) k; float a = 0.03f; for (auto& m : formant[kind]) { const float z = (x - m[0]) / (90 + 0.09f * m[0]); a += m[1] / (1 + z * z); } a *= std::pow ((float) k, kind == 2 ? -0.75f : -0.55f) * std::min (1.0f, (float) (most - k + 1) / 4.0f); if (k == 1) a = std::max (a, 0.35f); power += a * a;
            const float p = 2.4f * (float) (k * k % 7); double cs = std::cos (p), sn = std::sin (p); const double dc = std::cos (6.283185307179586 * k / kSize), ds = std::sin (6.283185307179586 * k / kSize); for (int i = 0; i < kSize; ++i) { w[(size_t) i] += a * (float) sn; const double t = cs * dc - sn * ds; sn = sn * dc + cs * ds; cs = t; }
        }
        w[kSize] = w[0]; gain = std::pow (v, 1.3f) * 0.13f / std::sqrt (std::max (1e-6f, power)); air = 0.05f; airLp = 0; s.start (0.9f + 1.6f * e.soft, 2.6f, secs, e.back, sr); turn (sr);
    }
    void turn (float sr) { clock += 32 / sr; const float in = std::min (1.0f, clock / 2.5f), semis = bend * std::exp (-clock * 0.6f) + wow * (0.6f * std::sin (clock * 4.3f) + 0.25f * std::sin (clock * 15.7f)); for (int i = 0; i < 3; ++i) step[i] = inc * std::exp2 ((semis + (float) (i - 1) * 0.085f + 0.13f * in * std::sin (clock * (29.0f + 2.1f * (float) i) + vib[i]) * (0.6f + 0.4f * std::sin (clock * 0.7f + vib[i]))) / 12); }
    void tick (float sr, float& L, float& R)
    {
        if ((++age & 31) == 0) turn (sr); float x[3]; for (int i = 0; i < 3; ++i) { ph[i] += step[i]; if (ph[i] >= 1) ph[i] -= 1; const float a = ph[i] * kSize; const int j = (int) a; const float t = a - (float) j; x[i] = w[(size_t) j] + t * (w[(size_t) j + 1] - w[(size_t) j]); }
        airLp += 0.22f * (h.tick() - airLp); const float g = s.tick() * gain, b = airLp * air; L += g * (x[0] + 0.7f * x[1] + 0.25f * x[2] + b); R += g * (x[2] + 0.7f * x[1] + 0.25f * x[0] + b);
    }
};

/** Something low and slow. Two rough waves and a smooth one behind a filter that opens and shuts like breathing, or a row of organ pipes. */
struct Drone
{
    Shape s; float ph[4] = {}, inc = 0, z1[2] = {}, z2[2] = {}, wow = 0, bend = 0, clock = 0, gain = 0, cut = 300, step = 0, G = 0.1f, slow = 0; int kind = 0, age = 0; Hiss h;
    static float saw (float p, float dt) { float v = 2 * p - 1; if (p < dt) { const float t = p / dt; v -= t + t - t * t - 1; } else if (p > 1 - dt) { const float t = (p - 1) / dt; v -= t * t + t + t + 1; } return v; }
    void start (const Event& e, float secs, float sr, uint32_t seed) { h.s = seed | 1; age = 0; clock = 0; for (auto& p : ph) p = 0.5f + 0.5f * h.tick(); slow = 3 * h.tick(); z1[0] = z1[1] = z2[0] = z2[1] = 0; wow = e.wow; bend = e.bend; kind = e.patch ? 1 : 0; inc = midiHz (e.note) / sr; cut = 150 * std::exp2 (2.6f * e.bright + 0.02f * (float) (e.note - 40)); gain = std::pow (e.vel / 127.0f, 1.3f) * 0.16f; s.start (std::min (3.0f, secs * 0.3f) + 1.5f * e.soft, 3.6f, secs, e.back, sr); turn (sr); }
    void turn (float sr) { clock += 32 / sr; step = inc * std::exp2 ((bend * std::exp (-clock * 0.5f) + wow * (0.5f * std::sin (clock * 3.7f) + 0.2f * std::sin (clock * 12.9f))) / 12); const float c = cut * std::exp2 (0.9f * std::sin (clock * 0.31f + slow) + 0.35f * std::sin (clock * 0.83f + slow * 2)); const float g = std::tan (3.14159265f * std::min (c, 0.2f * sr) / sr); G = g / (1 + g); }
    void tick (float sr, float& L, float& R)
    {
        if ((++age & 31) == 0) turn (sr); float a, b; auto adv = [] (float& p, float d) { p += d; if (p >= 1) p -= 1; };
        if (kind == 0) { adv (ph[0], step * 0.9968f); adv (ph[1], step * 1.0033f); adv (ph[2], step); const float sub = std::sin (kTau * ph[2]), x = saw (ph[0], step), y = saw (ph[1], step); a = 0.55f * x + 0.2f * y + 0.6f * sub; b = 0.55f * y + 0.2f * x + 0.6f * sub; }
        else { adv (ph[0], step); adv (ph[1], step * 2.002f); adv (ph[2], step * 2.997f); adv (ph[3], step * 4.005f); const float m = 0.5f + 0.5f * std::sin (clock * 0.47f + slow), k = 0.5f + 0.5f * std::sin (clock * 0.29f); const float r = std::sin (kTau * ph[0]) + 0.5f * m * std::sin (kTau * ph[1]) , t = 0.38f * k * std::sin (kTau * ph[2]), u = 0.25f * (1 - m) * std::sin (kTau * ph[3]); a = r + t; b = r + u + 0.4f * t; }
        const float g = s.tick() * gain; float x[2] = { a, b }; for (int i = 0; i < 2; ++i) { const float v = (x[i] - z1[i]) * G, lp = v + z1[i]; z1[i] = lp + v; const float v2 = (lp - z2[i]) * G, lp2 = v2 + z2[i]; z2[i] = lp2 + v2; x[i] = kind ? 0.6f * (lp + 0.25f * x[i]) : lp2; } L += g * x[0]; R += g * x[1];
    }
};

/** A tape machine past its best. wear 0 to 1: the speed wanders, the top goes, and now and then the sound drops away. */
struct Tape
{
    static constexpr int kSize = 8192; std::vector<float> b[2]; int w = 0; float sr = 48000, ph = 0, ph2 = 0, lp[2] = {}, hold = 1, holdTo = 1, drift = 0, driftTo = 0; int wait = 0; Hiss h;
    void prepare (float r, uint32_t seed) { sr = r; for (auto& x : b) x.assign ((size_t) kSize, 0.0f); w = 0; h.s = seed; lp[0] = lp[1] = 0; hold = holdTo = 1; ph = (float) (seed % 7); }
    void tick (float& L, float& R, float wear)
    {
        b[0][(size_t) w] = L; b[1][(size_t) w] = R; ph += kTau * 0.61f / sr; if (ph > kTau) ph -= kTau; ph2 += kTau * 6.7f / sr; if (ph2 > kTau) ph2 -= kTau;
        if (--wait <= 0) { wait = (int) (sr * (0.25f + 0.4f * std::abs (h.tick()))); driftTo = h.tick(); holdTo = std::abs (h.tick()) < 0.16f * wear * wear ? 1 - 0.75f * wear : 1.0f; } drift += (driftTo - drift) * 2.0f / sr; hold += (holdTo - hold) * 18 / sr;
        const float deep = sr / 48000 * (1200 * wear * wear + 60 * wear), d = 4 + deep * (1 + 0.55f * std::sin (ph) + 0.4f * drift) + 5 * wear * sr / 48000 * std::sin (ph2); float p = (float) w - d; if (p < 0) p += kSize; const int i = (int) p; const float t = p - (float) i, k = 1 - std::exp (-kTau * (15000 - 11000 * std::sqrt (wear)) / sr);
        float* o[2] = { &L, &R }; for (int c = 0; c < 2; ++c) { const float x = b[c][(size_t) (i & (kSize - 1))], y = x + t * (b[c][(size_t) ((i + 1) & (kSize - 1))] - x); lp[c] += k * (y - lp[c]); *o[c] = hold * tanhFast (lp[c] * (1 + 0.7f * wear)) / (1 + 0.45f * wear); } w = (w + 1) & (kSize - 1);
    }
};

/** Two machines and one long loop of tape between them. What goes in comes back on the other side, a little older each time. */
struct LongDelay
{
    std::vector<float> b[2]; int w = 0; float sr = 48000, len = 48000, lp[2] = {}, hp[2] = {}, ph = 0;
    void prepare (float r) { sr = r; for (auto& x : b) x.assign ((size_t) (r * 7.6f) + 8, 0.0f); w = 0; ph = 0; len = r * 4; lp[0] = lp[1] = hp[0] = hp[1] = 0; }
    void tick (float inL, float inR, float want, float keep, float wear, float& L, float& R)
    {
        const int size = (int) b[0].size(); len += (std::min (want, (float) size - 600) - len) * 0.00006f; ph += kTau * 0.43f / sr; if (ph > kTau) ph -= kTau; const float d = len + (30 + 260 * wear) * sr / 48000 * std::sin (ph); float p = (float) w - d; if (p < 0) p += (float) size; int i = (int) p; const float t = p - (float) i; if (i >= size) i -= size; const int j = i + 1 < size ? i + 1 : 0;
        float y[2]; for (int c = 0; c < 2; ++c) { y[c] = b[c][(size_t) i] + t * (b[c][(size_t) j] - b[c][(size_t) i]); lp[c] += (1 - std::exp (-kTau * (3600 - 1900 * wear) / sr)) * (y[c] - lp[c]); hp[c] += kTau * 110 / sr * (lp[c] - hp[c]); y[c] = lp[c] - hp[c]; }
        b[0][(size_t) w] = tanhFast (inL + keep * y[1]); b[1][(size_t) w] = tanhFast (inR + keep * y[0]); if (++w == size) w = 0; L = y[0]; R = y[1];
    }
};

/** The room, which is much larger than the house. `up` feeds some of it back an octave higher. */
struct Vast
{
    static constexpr int kLines = 8; std::array<std::vector<float>, kLines> d; int w[kLines] = {}; float z[kLines] = {}, g[kLines] = {}, ph = 0, sr = 48000, damp = 0.3f, secs = 0, hp[2] = {}; std::vector<float> ap[4], pre; int aw[4] = {}, pw = 0, preLen = 1; std::vector<float> oct; int ow = 0; float op = 0, olp = 0; static constexpr int kOct = 8192;
    void prepare (float r)
    {
        sr = r; constexpr float ms[kLines] = { 61.3f, 72.9f, 83.7f, 97.1f, 109.3f, 127.9f, 139.7f, 157.3f }, am[4] = { 7.3f, 11.9f, 19.1f, 27.7f }; for (int i = 0; i < kLines; ++i) { d[(size_t) i].assign ((size_t) (ms[i] * r / 1000) + 64, 0.0f); w[i] = 0; z[i] = 0; }
        for (int i = 0; i < 4; ++i) { ap[i].assign ((size_t) (am[i] * r / 1000) + 1, 0.0f); aw[i] = 0; } pre.assign ((size_t) (0.045f * r) + 1, 0.0f); pw = 0; oct.assign ((size_t) kOct, 0.0f); ow = 0; op = olp = ph = 0; damp = 1 - std::exp (-kTau * 3400 / r); secs = 0; hp[0] = hp[1] = 0; set (6);
    }
    void set (float s) { if (std::abs (s - secs) < 0.05f) return; secs = s; for (int i = 0; i < kLines; ++i) g[i] = std::pow (10.0f, -3 * (float) d[(size_t) i].size() / sr / s); }
    void tick (float x, float up, float& L, float& R)
    {
        std::swap (x, pre[(size_t) pw]); if (++pw == (int) pre.size()) pw = 0;
        if (up > 0.001f)
        {   // read a short stretch at double speed through two windows, half a stretch apart
            op += 1; if (op >= kOct / 2) op -= kOct / 2; float y = 0; for (int k = 0; k < 2; ++k) { float q = op + (float) (k * kOct / 4); if (q >= kOct / 2) q -= kOct / 2; const int at = (ow - kOct / 2 + (int) q - 1) & (kOct - 1); const float win = 0.5f - 0.5f * std::cos (kTau * q / (kOct / 2)); y += win * oct[(size_t) at]; } olp += 0.35f * (y - olp); x += up * olp;
        }
        for (int i = 0; i < 4; ++i) { auto& a = ap[i]; const float y = a[(size_t) aw[i]], v = x + 0.63f * y; a[(size_t) aw[i]] = v; x = y - 0.63f * v; if (++aw[i] == (int) a.size()) aw[i] = 0; }
        ph += kTau * 0.37f / sr; if (ph > kTau) ph -= kTau; const float m0 = 12 + 10 * std::sin (ph), m1 = 12 + 10 * std::cos (ph); float o[kLines], sum = 0;
        for (int i = 0; i < kLines; ++i) { auto& l = d[(size_t) i]; const int size = (int) l.size(); float y; if (i < 2) { const float m = i ? m1 : m0; int a = w[i] + (int) m; if (a >= size) a -= size; const int b2 = a + 1 < size ? a + 1 : 0; const float t = m - std::floor (m); y = l[(size_t) a] + t * (l[(size_t) b2] - l[(size_t) a]); } else y = l[(size_t) w[i]]; z[i] += damp * (y - z[i]); o[i] = z[i] * g[i]; sum += o[i]; }
        for (int i = 0; i < kLines; ++i) { auto& l = d[(size_t) i]; l[(size_t) w[i]] = x * (i & 1 ? -1.0f : 1.0f) + o[i] - 0.25f * sum + 1e-18f; if (++w[i] == (int) l.size()) w[i] = 0; }
        L = 0.4f * (o[0] - o[2] + o[4] - o[6]); R = 0.4f * (o[1] - o[3] + o[5] - o[7]); for (int c = 0; c < 2; ++c) { float& v = c ? R : L; hp[c] += kTau * 70 / sr * (v - hp[c]); v -= hp[c]; } oct[(size_t) ow] = 0.5f * (L + R); ow = (ow + 1) & (kOct - 1);
    }
};

/** What's outside, and what the cat does: waves on shingle, a purr, a miaow, a mug, a ship. */
struct Shore
{
    float sr = 48000, a = 0, b = 2.1f, lp[2] = {}, lo[2] = {}, hiss[2] = {}; Hiss h[2]; int purr = 0, meow = 1 << 30, smash = 1 << 30, horn = 1 << 30, flip = 1 << 30, slam = 1 << 30; float hz = 500, mph = 0, pph = 0, breath = 0, plp = 0, vel = 0, hp1 = 0, hp2 = 0, hlp = 0, s1 = 0, s2 = 0;
    void prepare (float r) { sr = r; h[0].s = 11; h[1].s = 77; purr = 0; meow = smash = horn = flip = slam = 1 << 30; }
    void on (const Event& e, float perStep) { const float v = e.vel / 127.0f; if (e.note == nPurr) purr = (int) (e.len * perStep); else if (e.note == nMeow) { meow = 0; hz = midiHz (e.bend); mph = 0; vel = v; } else if (e.note == nSmash) smash = 0; else if (e.note == nHorn) horn = 0; else if (e.note == nFlip) flip = 0; else if (e.note == nSlam) { slam = 0; s1 = s2 = 0; } }
    void quiet() { purr = 0; }
    void tick (float sea, float& L, float& R)
    {
        a += kTau * 0.091f / sr; if (a > kTau) a -= kTau; b += kTau * 0.067f / sr; if (b > kTau) b -= kTau; const float n[2] = { h[0].tick(), h[1].tick() }; float o[2];
        for (int c = 0; c < 2; ++c) { const float s = 0.5f + 0.5f * std::sin (a + 0.7f * (float) c), t = 0.5f + 0.5f * std::sin (b + 0.4f * (float) c), swell = s * s * s * 0.8f + t * t * 0.35f + 0.06f, drag = (1 - s) * s * 4 * 0.25f; const float cut = 260 + 1500 * swell; lp[c] += kTau * cut / sr * (n[c] - lp[c]); lo[c] += kTau * cut * 0.6f / sr * (lp[c] - lo[c]); hiss[c] += 0.4f * (n[c] - hiss[c]); o[c] = sea * (0.45f * swell * lo[c] + 0.022f * drag * (n[c] - hiss[c])); }
        float x = 0, wide = n[1]; const float t = 1 / sr;
        if (purr > 0) { --purr; breath += t * 0.62f; if (breath >= 1) breath -= 1; pph += t * (breath < 0.55f ? 25.5f : 22.0f); if (pph >= 1) pph -= 1; const float g = breath < 0.55f ? std::sin (3.1416f * breath / 0.55f) : 0.72f * std::sin (3.1416f * (breath - 0.55f) / 0.45f), k = std::exp (-pph * 7) * std::min (1.0f, (float) purr / (0.4f * sr)); plp += kTau * 420 / sr * (n[0] - plp); x += 0.55f * g * k * plp + 0.018f * g * k * std::sin (kTau * 52 * pph / 25); }
        if (meow < (int) (0.85f * sr))
        {   // up, a little hold, and down again, through a mouth that opens and shuts
            const float s = (float) meow++ / sr, u = s / 0.85f, f = hz * std::exp2 ((3.2f * std::sin (3.1416f * std::min (1.0f, u * 1.25f)) - 3.5f * u) / 12), open = std::sin (3.1416f * std::pow (u, 0.75f)), f1 = 480 + 620 * open, f2 = 1500 + 900 * (1 - u); mph += f * t; if (mph >= 1) mph -= 1; float y = 0; for (int k = 1; k <= 9; ++k) { const float q = f * (float) k; if (q > 0.45f * sr) break; const float p = (q - f1) / (110 + 0.1f * f1), r = (q - f2) / (170 + 0.1f * f2); y += std::sin (kTau * mph * (float) k) * (1 / (1 + p * p) + 0.5f / (1 + r * r) + 0.03f); } x += y * vel * 0.13f * std::min (1.0f, s / 0.07f) * std::min (1.0f, (0.85f - s) / 0.25f);
        }
        if (smash < (int) (1.1f * sr)) { const float s = (float) smash++ / sr; float y = 0; static constexpr float ring[6] = { 1830, 2690, 3310, 4470, 5210, 6830 }; for (int i = 0; i < 6; ++i) { const float o2 = i > 2 ? 0.05f + 0.045f * (float) (i - 3) : 0.0f; if (s > o2) y += std::sin (kTau * ring[i] * (s - o2)) * std::exp (-(s - o2) * (13 + 4 * (float) i)); } x += 0.05f * y + 0.16f * std::exp (-s * 55) * n[0] + (s > 0.12f ? 0.05f * std::exp (-(s - 0.12f) * 18) * wide : 0.0f); }
        if (flip < (int) (0.09f * sr)) { const float s = (float) flip++ / sr; x += 0.05f * std::exp (-s * 60) * (n[0] - hiss[0]); }
        if (slam < (int) (0.6f * sr)) { const float s = (float) slam++ / sr, w = 0.05f * 44100 / sr; s1 += w * (n[0] - s1); s2 += w * (s1 - s2); x += 3.6f * std::exp (-s * 14) * s2 + 0.24f * std::exp (-s * 9) * std::sin (s * kTau * 62); }
        if (horn < (int) (3.4f * sr)) { const float s = (float) horn++ / sr, env = std::min (1.0f, s / 0.35f) * std::min (1.0f, (3.4f - s) / 0.8f); hp1 += t * 73.4f; if (hp1 >= 1) hp1 -= 1; hp2 += t * 87.3f; if (hp2 >= 1) hp2 -= 1; const float y = Drone::saw (hp1, 73.4f * t) + 0.8f * Drone::saw (hp2, 87.3f * t); hlp += kTau * 330 / sr * (y - hlp); x += 0.10f * env * hlp; }
        L = o[0] + x; R = o[1] + 0.9f * x;
    }
};

class Band
{
public:
    float level[kParts] = { 1, 1, 1, 1, 1 }, out = 1, wear = 0.3f, room = 0.5f, loop = 0.5f /* how much goes round the long tape */, up = 0 /* in space */, dark = 0, open = 0; bool split = false; const float* ext[5][2] = {};
    const int16_t* piano = nullptr;
    void prepare (double rate)
    {
        sr = (float) rate; piano = acoustic::Studio::need (acoustic::pPiano); for (auto& v : struck) v = Struck(); for (auto& v : sung) v = Sung(); for (auto& v : drone) v = Drone(); for (int i = 0; i < 4; ++i) { tape[i] = Tape(); tape[i].prepare (sr, 1000003u * (uint32_t) (i + 1)); lv[i] = level[i]; } lv[4] = level[4];
        shore = Shore(); delay.prepare (sr); vast.prepare (sr); shore.prepare (sr); for (auto& k : own) for (auto& l : k) l.set (0); for (auto& k : late) for (auto& l : k) l.set (0); og = out; lim = 1; wr = wear; rm = room; lp = loop; u = up; seaNow = 1;
    }
    int latency() const { return total; } int builtInLatency() const { return 0; }
    void setHosted (const int (&h)[5]) { total = 0; for (int i = 0; i < 4; ++i) total = std::max (total, std::min (h[i], Late::kMax)); for (auto& k : own) for (auto& l : k) l.set (total); for (int i = 0; i < 4; ++i) for (auto& l : late[i]) l.set (total - std::min (h[i], Late::kMax)); }
    void on (const Event& e, float perStep)
    {
        if (e.fx) { shore.on (e, perStep); return; } const float secs = std::max (0.05f, e.len * perStep / sr); const uint32_t seed = (uint32_t) e.step * 2654435761u + e.note * 7919u + e.who;
        auto spare = [] (auto& all) -> decltype (all[0])& { size_t best = 0; float least = 1e9f; for (size_t i = 0; i < all.size(); ++i) { if (! all[i].s.on) return all[i]; const float w = all[i].s.env + (all[i].s.to > 0 ? 1.0f : 0.0f); if (w < least) { least = w; best = i; } } return all[best]; };
        if (e.who == Hilda || e.who == Nell) { auto& v = spare (struck); v = Struck(); v.start (e, secs, sr, seed, piano); who[(size_t) (&v - struck.data())] = e.who; } else if (e.who == Aidan) spare (sung).start (e, secs, sr, seed); else spare (drone).start (e, secs, sr, seed);
    }
    void quiet() { for (auto& v : struck) v.s.stop (0.5f, sr); for (auto& v : sung) v.s.stop (0.6f, sr); for (auto& v : drone) v.s.stop (0.8f, sr); shore.quiet(); }
    /** o[0] is the mix; o[1..5] are the people and the shore on their own, before the shared tape and room. */
    void render (float* const (*o)[2], int n0, int n1, float perStep)
    {
        const float sm = 40 / sr, slow = 1.2f / sr, want = perStep * 22; vast.set (3.0f + 9 * rm + 5 * u + 3 * open);
        for (int i = n0; i < n1; ++i)
        {
            for (int k = 0; k < kParts; ++k) lv[k] += (level[k] - lv[k]) * sm; og += (out - og) * sm; wr += (wear - wr) * slow; rm += (room - rm) * slow; lp += (loop - lp) * slow; u += (up - u) * slow * 0.5f; seaNow += ((1 - up) - seaNow) * slow * 0.6f;
            float s[4][2] = {}; for (size_t v = 0; v < struck.size(); ++v) if (struck[v].s.on) { const float x = struck[v].tick (sr), p = struck[v].pan; auto& t = s[who[v]]; t[0] += x * (1 - 0.6f * std::max (0.0f, p)); t[1] += x * (1 + 0.6f * std::min (0.0f, p)); }
            for (auto& v : sung) if (v.s.on) v.tick (sr, s[Aidan][0], s[Aidan][1]); for (auto& v : drone) if (v.s.on) v.tick (sr, s[Wilf][0], s[Wilf][1]);
            for (int k = 0; k < 4; ++k)
            {
                if (ext[k][0]) for (int c = 0; c < 2; ++c) s[k][c] = late[k][c].tick (ext[k][c][i]) * lv[k];
                else { tape[k].tick (s[k][0], s[k][1], std::min (1.0f, wr * (k == Aidan ? 1.15f : k == Wilf ? 0.6f : 0.85f))); for (int c = 0; c < 2; ++c) s[k][c] = own[k][c].tick (s[k][c] * lv[k]); }
            }
            float sea[2]; shore.tick (seaNow, sea[0], sea[1]); for (int c = 0; c < 2; ++c) sea[c] = own[4][c].tick (sea[c] * lv[4]);
            static constexpr float toLoop[4] = { 0.62f, 0.5f, 0.55f, 0.08f }, toRoom[4] = { 0.5f, 0.62f, 0.6f, 0.28f }, place[4] = { -0.18f, 0.22f, 0.12f, 0 }; float dl = 0, dr = 0, v = 0, l = 0, r = 0;
            for (int k = 0; k < 4; ++k) { dl += toLoop[k] * s[k][0]; dr += toLoop[k] * s[k][1]; v += toRoom[k] * 0.5f * (s[k][0] + s[k][1]); l += s[k][0] * (1 - std::max (0.0f, place[k])); r += s[k][1] * (1 + std::min (0.0f, place[k])); }
            float a, b, x, y; delay.tick (dl * lp, dr * lp, want, 0.38f + 0.42f * lp, wr, a, b); vast.tick (1.5f * v + 0.45f * (a + b) * 0.5f + 0.10f * (sea[0] + sea[1]), 0.62f * u, x, y); const float w = 0.35f + 1.05f * rm + 0.4f * u, in = split ? 0.0f : 1.0f;
            float L = in * (l + sea[0]) + 0.8f * a + w * x, R = in * (r + sea[1]) + 0.8f * b + w * y; L *= 0.95f; R *= 0.95f; const float pk = std::max (std::abs (L), std::abs (R)); lim = std::min (lim + (1 - lim) * 3 / sr, pk * lim > 0.9f ? 0.9f / pk : 1.0f); o[0][0][i] = L * lim * og; o[0][1][i] = R * lim * og;
            for (int k = 0; k < 4; ++k) if (o[k + 1][0]) for (int c = 0; c < 2; ++c) o[k + 1][c][i] = 0.95f * s[k][c] * og; if (o[5][0]) for (int c = 0; c < 2; ++c) o[5][c][i] = 0.95f * sea[c] * og;
        }
    }
private:
    std::array<Struck, 28> struck; std::array<uint8_t, 28> who {}; std::array<Sung, 9> sung; std::array<Drone, 5> drone; Tape tape[4]; LongDelay delay; Vast vast; Shore shore; Late own[5][2], late[4][2];
    float sr = 48000, lv[5] = {}, og = 1, lim = 1, wr = 0.3f, rm = 0.5f, lp = 0.5f, u = 0, seaNow = 1; int total = 0;
};
} // namespace oblique
