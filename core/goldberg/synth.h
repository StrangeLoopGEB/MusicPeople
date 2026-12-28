// The quartet. Each note is a recording with its vibrato taken out, so that the bowing, the vibrato and the tuning
// belong to the player and not to the microphone. Two violins, a viola made from the violin tuned down, and a
// cello made from the double bass an octave up. A harpsichord for whoever sits down at it, a dog, and the room they are all in.
#pragma once
#include "bank.h"
#include "house.h"
#include <array>

namespace goldberg
{
/** Holds a sound back by a fixed number of samples. */
struct Late { static constexpr int kSize = 32768, kMax = kSize - 1; std::vector<float> b; int n = 0, w = 0; void set (int d) { d = std::clamp (d, 0, kMax); if (b.empty()) b.assign ((size_t) kSize, 0.0f); if (d == n) return; n = d; std::fill (b.begin(), b.end(), 0.0f); } float tick (float x) { if (n == 0) return x; b[(size_t) w] = x; const float y = b[(size_t) ((w - n) & kMax)]; w = (w + 1) & kMax; return y; } };
inline float tanhFast (float x) { x = std::clamp (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void peak (float sr, float hz, float q, float db) { const float A = std::pow (10.0f, db / 40), w = 6.2831853f * hz / sr, s = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + s / A; b0 = (1 + s * A) / a0; b1 = -2 * c / a0; b2 = (1 - s * A) / a0; a1 = b1; a2 = (1 - s / A) / a0; z1 = z2 = 0; }
    void high (float sr, float hz, float db)
    {
        const float A = std::pow (10.0f, db / 40), w = 6.2831853f * hz / sr, c = std::cos (w), s = std::sin (w) * 0.70710678f, r = 2 * std::sqrt (A) * s, a0 = (A + 1) - (A - 1) * c + r;
        b0 = A * ((A + 1) + (A - 1) * c + r) / a0; b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0; b2 = A * ((A + 1) + (A - 1) * c - r) / a0; a1 = 2 * ((A - 1) - (A + 1) * c) / a0; a2 = ((A + 1) - (A - 1) * c - r) / a0; z1 = z2 = 0;
    }
    float tick (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

/** How each of them sounds: which recording to reach for, the body of the instrument, and their left hand. */
struct Tone { int kind; float reach, shift, trim, bodyHz, bodyDb, topHz, topDb, vibHz, sour, pan; };
inline constexpr Tone kTone[kPeople] = {
    { 0, 0.0f, 0, 1.00f, 480, 1.5f, 5200, -4.0f, 5.9f, 2.5f, -0.62f },
    { 0, 3.5f, 0, 0.92f, 390, 2.5f, 4200, -5.5f, 5.5f, 4.0f, -0.24f },
    { 0, 6.0f, 0, 1.18f, 235, 4.0f, 3000, -7.0f, 5.2f, 3.5f, 0.26f },
    { 1, 0.0f, -12, 1.02f, 190, 2.0f, 3400, -7.0f, 4.9f, 3.0f, 0.60f }
};

struct Voice
{
    const Zone* z = nullptr; const float* d = nullptr; double pos = 0, inc = 0, ratio = 1; int who = 0, line = 0, left = 0, age = 0, total = 1; bool plucked = false, held = false, keys = false;
    float env = 0, up = 1, down = 1, gain = 0, vib = 0, ph = 0, rough = 0, wander = 0, wanderTo = 0, bend = 0, bendK = 0, lp = 0, open = 1; uint32_t rnd = 1;
    float noise() { rnd = rnd * 1664525u + 1013904223u; return (float) (int32_t) rnd * (1.0f / 2147483648.0f); }
    bool on() const { return z != nullptr; }
};

/** Wurst's voice, added up from harmonics through a mouth that opens and shuts. */
struct Hound
{
    int t = 1 << 30, len = 1; float hz = 300, ph = 0; bool bark = false; uint32_t rnd = 5;
    void go (float note, float secs, bool b, float sr) { t = 0; bark = b; hz = 440 * std::exp2 ((note - 69) / 12); len = std::max (1, (int) ((b ? 0.42f : secs) * sr)); }
    float tick (float sr)
    {
        if (t >= len) return 0; const float s = (float) t / sr, u = (float) t / (float) len; ++t; float f, env, open;
        if (bark) { const float q = std::fmod (s, 0.21f); f = 430 * std::exp (-q * 5) + 130; env = std::min (1.0f, q * 140) * std::exp (-q * 26); open = 1 - q * 5; }
        else
        {   // up to the note from below, a wobble that grows, and a sag at the end
            const float up = std::min (1.0f, s / 0.28f), sag = std::max (0.0f, (u - 0.8f) / 0.2f); f = hz * std::exp2 ((-6 * (1 - up) * (1 - up) - 4 * sag * sag + 0.4f * std::min (1.0f, s) * std::sin (s * 6.2831853f * 5.2f)) / 12);
            env = std::min (1.0f, s / 0.12f) * std::min (1.0f, (1 - u) / 0.22f); open = std::sin (3.14159f * std::min (1.0f, u * 1.15f));
        }
        ph += f / sr; if (ph >= 1) ph -= 1; const float f1 = 340 + 420 * open, f2 = 780 + 620 * open; float x = 0;
        for (int h = 1; h <= 10; ++h) { const float hf = f * (float) h; if (hf > 0.45f * sr) break; const float a = (hf - f1) / (90 + 0.12f * f1), b = (hf - f2) / (130 + 0.12f * f2); x += std::sin (6.2831853f * ph * (float) h) * (1 / (1 + a * a) + 0.45f / (1 + b * b) + 0.02f); }
        rnd = rnd * 1664525u + 1013904223u; x += (bark ? 0.35f : 0.03f) * (float) (int32_t) rnd * (1.0f / 2147483648.0f); return x * env * (bark ? 0.16f : 0.085f);
    }
};

class Quartet
{
public:
    void prepare (float rate, std::shared_ptr<const Bank> b)
    {
        sr = rate; bank = std::move (b); for (auto& v : voice) v = Voice();
        for (int i = 0; i < kPeople; ++i) { const auto& t = kTone[i]; body[i].peak (sr, t.bodyHz, 0.9f, t.bodyDb); top[i].high (sr, t.topHz, t.topDb); }
        slam = 1 << 30; wurst = Hound();
    }
    void on (const Event& e, float samplesPerStep, float tune)
    {
        if (e.fx && e.note == nSlam) { slam = 0; return; } if (e.fx && e.note != nPaws) { wurst.go ((float) e.pitch + e.bend + tune, e.len * samplesPerStep / sr, e.note == nBark, sr); return; } if (! bank || ! bank->ok()) return;
        if (e.fx || e.bow == bKeys) { key (e, samplesPerStep, tune); return; }
        const auto& t = kTone[e.who]; const bool pluck = e.bow == bPlucked; const int kind = t.kind + (pluck ? 2 : 0); const float want = (float) e.note + t.shift;
        const Zone* best = nullptr; float bd = 1e9f; for (auto& z : kZone) if (z.kind == kind) { const float q = std::abs (z.root - want - (pluck ? 0.0f : t.reach)); if (q < bd) { bd = q; best = &z; } }
        // the same string can only do one thing at a time
        bool joined = false; for (auto& v : voice) if (v.on() && v.who == e.who && v.line == e.line && v.held && ! v.keys) { v.held = false; v.left = 0; joined = ! v.plucked; v.down = rel (v.plucked ? 0.12f : e.slur ? 0.045f : 0.055f); }
        Voice* v = spare(); *v = Voice(); v->rnd = (uint32_t) e.step * 2654435761u + (uint32_t) (e.off * 977) * 40503u + e.who * 7919u + e.line * 104729u + 1; for (int i = 0; i < 3; ++i) v->noise();
        const float bankRate = best->bank ? 22050.0f : 44100.0f; v->z = best; v->d = bank->pcm[best->bank].data() + best->at; v->who = e.who; v->line = e.line; v->held = true; v->plucked = pluck; v->vib = e.vib; v->rough = e.rough;
        const float sour = v->noise() * t.sour * 0.01f; v->ratio = bankRate / sr; v->inc = v->ratio * std::exp2 ((want + tune + sour - best->root) / 12); v->bend = e.bend; v->bendK = 1 - std::exp (-6.0f / (std::max (1.0f, e.len) * samplesPerStep));
        const float len = std::max (0.03f * sr, e.len * samplesPerStep); v->left = v->total = (int) len; const float vel = e.vel / 127.0f, secs = len / sr;
        v->gain = std::pow (vel, 1.5f) * t.trim * (pluck ? 0.62f : 1.0f); v->open = 1 - std::exp (-6.2831853f * std::min (0.45f * sr, 1500 * std::exp2 (vel * 3.2f)) / sr); v->ph = v->noise() * 3.14159f;
        const float per = bankRate / 1000;                                                       // recorded samples in a millisecond
        if (pluck) { v->pos = 0; v->up = 1; v->down = rel (0.16f); }
        else if (e.slur && joined) { v->pos = std::min (best->attack + (220 + 60 * v->noise()) * per, best->loop - 1.0f); v->up = rel (0.032f); v->down = rel (0.09f); }     // same bow: no new attack
        else if (e.bow == bSustained && secs > 0.4f) { v->pos = std::max (0.0f, best->attack - 30 * per); v->up = rel (0.05f); v->down = rel (0.13f); }
        else { v->pos = best->attack + (secs < 0.16f ? 12 : -8) * per; if (v->pos < 0) v->pos = 0; v->up = rel (secs < 0.2f ? 0.007f : 0.013f); v->down = rel (e.bow == bLifted ? 0.10f : 0.075f); }
    }
    void quiet() { for (auto& v : voice) { v.held = false; v.left = 0; v.down = rel (0.05f); } }
    /** The harpsichord. However hard you press, a string is only ever plucked, so loud and soft hardly differ. */
    void key (const Event& e, float samplesPerStep, float tune)
    {
        const int who = e.fx ? (int) kPeople : e.who; const float want = (float) (e.fx ? e.pitch : e.note), vel = e.vel / 127.0f; for (auto& v : voice) if (v.on() && v.keys && v.held && v.who == who && v.line == e.line) let (v);
        pluck (who, e.line, 4, want + tune, (0.72f + 0.28f * vel) * 0.95f, std::max (1, (int) (std::max (0.05f * sr, e.len * samplesPerStep))));
    }
    void tick (float (&o)[kPeople], float& door)
    {
        float keys[kPeople + 1] = {}; for (auto& x : o) x = 0;
        for (auto& v : voice)
        {
            if (! v.on()) continue; const auto& z = *v.z;
            if ((v.age & 15) == 0)
            {   // the left hand, sixteen samples at a time
                const float s = (float) v.age / sr, lateIn = std::clamp ((s - 0.16f) / 0.35f, 0.0f, 1.0f), hz = kTone[std::min (v.who, kPeople - 1)].vibHz * (0.94f + 0.12f * v.vib); v.ph += 6.2831853f * hz * 16 / sr;
                if ((v.age & 1023) == 0) v.wanderTo = v.noise(); v.wander += (v.wanderTo - v.wander) * 16 * 4 / sr; float semis = v.keys ? 0.0f : 0.26f * v.vib * lateIn * std::sin (v.ph) + 0.035f * v.wander + v.bend; if (v.rough > 0) semis += v.rough * 0.9f * v.noise() * std::abs (v.noise());
                v.now = v.inc * std::exp2 ((double) semis / 12); v.swell = v.plucked ? 1.0f : 0.84f + 0.16f * std::sin (3.14159265f * std::min (1.0f, 0.12f + 0.8f * (float) v.age / (float) v.total));
            }
            v.bend -= v.bend * v.bendK;
            const int i = (int) v.pos; const float f = (float) (v.pos - i), a = i > 0 ? v.d[i - 1] : 0, b = v.d[i], c = v.d[i + 1], e = v.d[i + 2];
            float x = b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
            v.pos += v.now; ++v.age; if (! v.plucked) { while (v.pos >= z.end) v.pos -= z.end - z.loop; } else if (v.pos >= z.len - 3) { v.z = nullptr; continue; }
            if (v.left > 0 && --v.left == 0) { if (v.keys) let (v); v.held = false; }
            const float to = v.held || (v.plucked && ! v.keys && v.age < (int) (0.09f * sr)) ? 1.0f : 0.0f; v.env += (to - v.env) * (to > v.env ? v.up : v.down); if (to == 0 && v.env < 3e-4f) { v.z = nullptr; continue; }
            if (v.rough > 0) x = (1 - 0.6f * v.rough) * x + 0.6f * v.rough * (0.22f * tanhFast (9 * x) + 0.12f * v.noise() * std::abs (x) * 6);
            if (v.keys) { keys[v.who] += x * v.env * v.gain; continue; } v.lp += v.open * (x - v.lp); o[v.who] += v.lp * v.env * v.gain * v.swell;
        }
        for (int i = 0; i < kPeople; ++i) o[i] = top[i].tick (body[i].tick (o[i] + 1e-18f)) + keys[i];
        while (nFalling) { const auto f = falling[--nFalling]; pluck (f.who, 99, 5, f.note, f.gain * 0.5f, 1 << 20); }
        door = keys[kPeople] + wurst.tick (sr); if (slam < (int) (0.6f * sr)) { const float t = (float) slam / sr; if (slam == 0) { s1 = s2 = 0; dr = 77; } dr = dr * 1664525u + 1013904223u; const float w = 0.05f * 44100 / sr; s1 += w * ((float) (int32_t) dr * (1.0f / 2147483648.0f) - s1); s2 += w * (s1 - s2); door += 1.6f * std::exp (-t * 14) * s2 * 3 + 0.3f * std::exp (-t * 9) * std::sin (t * 6.2831853f * 62); ++slam; }
    }
private:
    float rel (float secs) const { return 1 - std::exp (-1 / (secs * 0.36f * sr)); }
    struct V : Voice { double now = 0; float swell = 1; V& operator= (const Voice& o) { Voice::operator= (o); now = 0; swell = 1; return *this; } };
    Voice* spare() { Voice* v = &voice[0]; for (auto& x : voice) { if (! x.on()) return &x; if (! x.held && (v->held || x.env * x.gain < v->env * v->gain)) v = &x; } return v; }
    /** A key let go: the damper comes down, and the jack falls back with a small click. */
    void let (Voice& v) { v.held = false; v.left = 0; v.down = rel (0.11f); if (nFalling < 16 && v.line != 99) falling[nFalling++] = { v.who, (float) v.z->root + 12 * (float) std::log2 (v.inc / v.ratio), v.gain }; }
    void pluck (int who, int line, int kind, float want, float gain, int left)
    {
        const Zone* best = nullptr; float bd = 1e9f; for (auto& z : kKeyZone) if (z.kind == kind && std::abs (z.root - want) < bd) { bd = std::abs (z.root - want); best = &z; }
        auto* v = static_cast<V*> (spare()); *v = Voice(); v->z = best; v->d = bank->pcm[best->bank].data() + best->at; v->who = who; v->line = line; v->held = true; v->plucked = v->keys = true; v->left = left; v->total = left; v->ratio = 44100.0f / sr; v->inc = v->ratio * std::exp2 ((want - best->root) / 12); v->gain = gain; v->up = 1; v->down = rel (0.11f);
    }
    struct Fall { int who; float note, gain; } falling[16]; int nFalling = 0; Hound wurst;
    std::array<V, 48> voice; std::shared_ptr<const Bank> bank; Biquad body[kPeople], top[kPeople]; float sr = 48000, s1 = 0, s2 = 0; int slam = 1 << 30; uint32_t dr = 1;
};

/** Early reflections, then eight delays feeding each other. A parlour, a panelled chamber, or a church. */
struct Room3
{
    struct Kind { float size, secs, damp, pre, early, wet; };
    static constexpr Kind kinds[3] = { { 0.42f, 0.55f, 3600, 3, 0.34f, 0.20f }, { 0.85f, 1.35f, 4200, 11, 0.26f, 0.30f }, { 1.75f, 3.9f, 3300, 26, 0.16f, 0.42f } };
    static constexpr float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
    struct Line { std::vector<float> b; int n = 1, w = 0; void room (int most) { b.assign ((size_t) most + 1, 0); w = 0; } void set (int len) { n = std::clamp (len, 1, (int) b.size() - 1); } float read() const { int r = w - n; if (r < 0) r += (int) b.size(); return b[(size_t) r]; } float tap (int d) const { int r = w - std::min (d, (int) b.size() - 1); if (r < 0) r += (int) b.size(); return b[(size_t) r]; } void put (float x) { b[(size_t) w] = x; if (++w == (int) b.size()) w = 0; } };
    std::array<Line, 8> d; std::array<Line, 4> ap; Line in[2]; float z[8] = {}, g[8] = {}, damp = 0.4f, sr = 48000, hp = 0; int kind = -1, pre = 0; int e[2][6] = {};
    void prepare (float rate) { sr = rate; for (int i = 0; i < 8; ++i) d[(size_t) i].room ((int) (ms[i] * 1.8f * sr / 1000) + 2); for (auto& a : ap) a.room ((int) (0.02f * sr) + 2); for (auto& l : in) l.room ((int) (0.12f * sr)); kind = -1; }
    void set (int k)
    {
        k = std::clamp (k, 0, 2); if (k == kind) return; kind = k; const auto& q = kinds[k]; damp = 1 - std::exp (-6.2831853f * q.damp / sr); pre = (int) (q.pre * sr / 1000); hp = 0;
        for (int i = 0; i < 8; ++i) { auto& l = d[(size_t) i]; std::fill (l.b.begin(), l.b.end(), 0.0f); l.set ((int) (ms[i] * q.size * sr / 1000)); z[i] = 0; g[i] = std::pow (10.0f, -3 * ms[i] * q.size / 1000 / q.secs); }
        constexpr float am[4] = { 4.77f, 3.59f, 12.73f, 9.31f }; for (int i = 0; i < 4; ++i) { auto& l = ap[(size_t) i]; std::fill (l.b.begin(), l.b.end(), 0.0f); l.set ((int) (am[i] * sr / 1000)); }
        constexpr float t[2][6] = { { 7.1f, 11.3f, 17.9f, 23.3f, 31.7f, 41.9f }, { 8.3f, 13.1f, 16.7f, 25.9f, 29.3f, 44.3f } }; for (int c = 0; c < 2; ++c) for (int i = 0; i < 6; ++i) e[c][i] = (int) (t[c][i] * (0.5f + 0.6f * q.size) * sr / 1000);
    }
    void tick (float l, float r, float& L, float& R)
    {
        in[0].put (l); in[1].put (r); const auto& q = kinds[kind]; float el = 0, er = 0, s = 0.8f; for (int i = 0; i < 6; ++i) { el += s * (i & 1 ? -1.0f : 1.0f) * in[(i >> 1) & 1].tap (e[0][i]); er += s * (i & 1 ? 1.0f : -1.0f) * in[1 - ((i >> 1) & 1)].tap (e[1][i]); s *= 0.8f; }
        float x = 0.5f * (in[0].tap (pre + 1) + in[1].tap (pre + 1)); hp += (6.2831853f * 90 / sr) * (x - hp); x -= hp; for (auto& a : ap) { const float y = a.read(), v = x + 0.62f * y; a.put (v); x = y - 0.62f * v; }
        float o[8], sum = 0; for (int i = 0; i < 8; ++i) { z[i] += damp * (d[(size_t) i].read() - z[i]); o[i] = z[i] * g[i]; sum += o[i]; }
        for (int i = 0; i < 8; ++i) d[(size_t) i].put (x * (i & 1 ? -1.0f : 1.0f) + o[i] - 0.25f * sum + 1e-18f);
        L = q.early * el + q.wet * (o[0] - o[2] + o[4] - o[6]); R = q.early * er + q.wet * (o[1] - o[3] + o[5] - o[7]);
    }
};

class Band
{
public:
    Quartet quartet; Room3 hall; float level[kPeople] = { 1, 1, 1, 1 }, out = 1; const float* ext[5][2] = {};   // a hosted instrument, in place of someone's own
    bool split = false, low = false /* A = 415 */; int room = 1;
    void prepare (double rate, std::shared_ptr<const Bank> b)
    {
        for (auto& l : own) l.set (0); for (auto& k : ext_) for (auto& l : k) l.set (0); sr = (float) rate; quartet.prepare (sr, std::move (b)); hall.prepare (sr); hall.set (room); for (int i = 0; i < kPeople; ++i) { lv[i] = level[i]; const float a = (kTone[i].pan + 1) * 0.7853982f; gl[i] = std::cos (a) * 1.25f; gr[i] = std::sin (a) * 1.25f; } og = out; lim = 1;
    }
    int latency() const { return total; } int builtInLatency() const { return 0; }
    /** Hosted instruments can be late. Everyone else waits for the slowest. */
    void setHosted (const int (&h)[5]) { total = 0; for (int i = 0; i < kPeople; ++i) total = std::max (total, std::min (h[i], Late::kMax)); for (auto& l : own) l.set (total); for (int i = 0; i < kPeople; ++i) for (auto& l : ext_[i]) l.set (total - std::min (h[i], Late::kMax)); }
    void on (const Event& e, float samplesPerStep) { quartet.on (e, samplesPerStep, low ? -1.0f : 0.0f); }
    void quiet() { quartet.quiet(); }
    /** out[0] is the mix; out[1..4] are the players on their own, dry. */
    void render (float* const (*o)[2], int n0, int n1, float)
    {
        hall.set (room); const float sm = 60 / sr;
        for (int i = n0; i < n1; ++i)
        {
            float x[kPeople], door; quartet.tick (x, door); og += (out - og) * sm; float l = 0, r = 0; float xl[kPeople], xr[kPeople]; for (int k = 0; k < kPeople; ++k)
            {
                lv[k] += (level[k] - lv[k]) * sm; if (ext[k][0]) { xl[k] = ext_[k][0].tick (ext[k][0][i]) * lv[k]; xr[k] = ext_[k][1].tick (ext[k][1][i]) * lv[k]; l += xl[k]; r += xr[k]; continue; }
                x[k] = own[k].tick (x[k] * lv[k]); xl[k] = xr[k] = x[k]; l += gl[k] * x[k]; r += gr[k] * x[k];
            }
            door = own[kPeople].tick (door); l += door; r += 0.8f * door; float a, b; hall.tick (l, r, a, b); const float in = split ? 0.0f : 1.0f; float L = 1.0f * (in * l + a), R = 1.0f * (in * r + b);
            const float pk = std::max (std::abs (L), std::abs (R)); lim = std::min (lim + (1 - lim) * 5 / sr, pk * lim > 0.92f ? 0.92f / pk : 1.0f); L *= lim * og; R *= lim * og; o[0][0][i] = L; o[0][1][i] = R;
            for (int k = 0; k < kPeople; ++k) if (o[k + 1][0] != nullptr) { o[k + 1][0][i] = xl[k] * og; o[k + 1][1][i] = xr[k] * og; }
        }
    }
private:
    Late own[kPeople + 1], ext_[kPeople][2]; int total = 0;
    float sr = 48000, lv[kPeople] = {}, gl[kPeople] = {}, gr[kPeople] = {}, og = 1, lim = 1;
};
} // namespace goldberg
