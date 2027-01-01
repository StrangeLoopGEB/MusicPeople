// The instruments of every house from Ravi on. Most of the real ones are recordings now, played by Take. What follows works each one out from how it makes its
// sound. It's used for whatever isn't recorded: circuits, voices, animals, and anything whose recording is missing.
//   Strings (sitar, tanpura, oud, qanun): a pluck going round a loop as long as the string. The sitar and tanpura have a wide, nearly flat
//   bridge that the string keeps grazing, which is where the buzz comes from: here, the string gets a little shorter whenever it swings that way.
//   Flutes (bansuri, nay): a column of air, with the breath that never quite becomes sound.
//   Drums (tabla, darbuka, riq): what each kind of stroke sets ringing in the skin. The tabla's black patch makes its overtones nearly whole numbers.
#pragma once
#include "household.h"
#include <array>
#include <vector>

namespace acoustic
{
inline constexpr float kTau = 6.2831853f;
inline float tanhFast (float x) { x = std::clamp (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float midiHz (float m) { return 440 * std::exp2 ((m - 69) / 12); }
struct Hiss { uint32_t s = 1; float tick() { s = s * 1664525u + 1013904223u; return (float) (int32_t) s * (1.0f / 2147483648.0f); } };
struct Late { static constexpr int kSize = 32768, kMax = kSize - 1; std::vector<float> b; int n = 0, w = 0; void set (int d) { d = std::clamp (d, 0, kMax); if (b.empty()) b.assign ((size_t) kSize, 0.0f); if (d == n) return; n = d; std::fill (b.begin(), b.end(), 0.0f); } float tick (float x) { if (n == 0) return x; b[(size_t) w] = x; const float y = b[(size_t) ((w - n) & kMax)]; w = (w + 1) & kMax; return y; } };
/** One resonance of a wooden body. */
struct Peak { float a1 = 0, a2 = 0, g = 0, z1 = 0, z2 = 0; void set (float sr, float hz, float q, float gain) { const float w = kTau * hz / sr, r = std::exp (-0.5f * w / q); a1 = 2 * r * std::cos (w); a2 = -r * r; g = gain * (1 - r); z1 = z2 = 0; } float tick (float x) { const float y = x + a1 * z1 + a2 * z2; const float o = g * (y - z2); z2 = z1; z1 = y; return o; } };

/** Where the pitch is, moment by moment: slides in from somewhere else, then sways or shakes. */
struct Line
{
    float to = 60, from = 0, slide = 0.1f, depth = 0, t = 0, ph = 0, now = 60; int how = mPlain;
    void start (const Event& e, float secs) { to = (float) e.note + e.fine; from = e.slide; slide = std::clamp (secs * 0.55f, 0.03f, 0.42f); depth = e.orn; how = e.how; t = 0; ph = 0; now = to + from; }
    void pull (const Event& e, float secs) { const float was = now; start (e, secs); from = was - to; slide = std::clamp (secs * 0.4f, 0.025f, 0.22f); now = was; }
    float step (float dt)
    {
        t += dt; float u = std::min (1.0f, t / slide); u = u * u * (3 - 2 * u); float p = to + from * (1 - u); const float in = std::clamp ((t - slide) / 0.35f, 0.0f, 1.0f);
        if (how == mVibrato) { ph += dt * 5.3f; p += 0.28f * depth * in * std::sin (kTau * ph); } else if (how == mAndolan) { ph += dt * 1.5f; p -= 0.75f * depth * in * (0.5f - 0.5f * std::cos (kTau * ph)); } else if (how == mGamak) { ph += dt * 6.4f; p += 0.95f * depth * std::min (1.0f, t / 0.08f) * std::sin (kTau * ph); } else if (how == mTrill) { ph += dt * 9; p += depth * in * (std::sin (kTau * ph) > 0 ? 1.0f : 0.0f); }
        return now = p;
    }
};

struct Pluck
{
    static constexpr int kSize = 8192; std::vector<float> d; int w = 0, age = 0, left = 0, burst = 0, who = 0, kind = 0; bool on = false, ringing = false; Line line; Hiss h;
    float len = 100, lenTo = 100, lp = 0, damp = 0.5f, keep = 0.99f, buzz = 0, env = 0, gain = 0, exLp = 0, exK = 0.5f, comb = 0, dc = 0, xp = 0, power = 0, spread = 0, pan = 0, body = 1, secs = 1, block = 0.9996f, hit = 0, graze = 0, peak = 0, fall = 0, shine = 0, bk = 0.1f, bl = 0, bb = 0;
    void start (const Event& e, float seconds, float sr, float jawari, float detune, uint32_t seed)
    {
        if (d.empty()) d.assign ((size_t) kSize, 0.0f); std::fill (d.begin(), d.end(), 0.0f); on = ringing = true; age = 0; w = 0; lp = dc = xp = exLp = 0; h.s = seed | 1; who = e.who; kind = e.ins; secs = seconds; line.start (e, seconds); spread = detune; const float v = e.vel / 127.0f, f = midiHz (line.to);
        struct Make { float ring, bright, buzz, pick, level; }; static constexpr Make make[12] = { { 5.2f, 0.94f, 0.55f, 0.10f, 0.62f } /* sitar */, { 2.4f, 0.93f, 0.40f, 0.09f, 0.32f } /* its high strings */, { 9.0f, 0.95f, 1.0f, 0.42f, 0.15f } /* tanpura */, {}, {}, { 2.2f, 0.76f, 0, 0.17f, 0.40f } /* oud */, { 3.0f, 0.95f, 0, 0.13f, 0.74f } /* qanun */, { 2.8f, 0.90f, 0, 0.15f, 0.40f } /* bouzouki */, { 9.0f, 0.88f, 0, 0.12f, 0.36f } /* piano */, { 1.5f, 0.56f, 0, 0.20f, 0.33f } /* double bass */, { 5.5f, 0.92f, 0, 0.13f, 0.42f } /* electric guitar */, { 4.0f, 0.84f, 0, 0.11f, 0.46f } /* electric bass, with a pick */ }; const auto& m = make[kind == iGuitar ? 10 : kind == iLowGuitar ? 11 : kind == iBouzouki ? 7 : kind == iPiano ? 8 : kind == iBass ? 9 : std::min (kind, 6)];
        const float dull = 1 - 0.75f * e.dull, ring = m.ring * std::pow (220 / f, 0.35f) * (0.4f + 0.6f * dull); block = 1 - 0.0004f * 48000 / sr; damp = 1 - std::pow (1 - std::clamp (m.bright * (0.82f + 0.18f * v) * (0.6f + 0.4f * dull), 0.2f, 0.97f), 48000 / sr); tune (f, sr); keep = std::pow (10.0f, -3 / (ring * f)); graze = m.buzz * jawari * (kind == iTanpura ? 1.35f : 2.0f); peak = bl = bb = 0; bk = 0.1f; fall = std::exp (-1 / (0.05f * sr)); shine = 1; buzz = m.buzz * jawari * 0.0042f * sr / 48000 * std::min (3.0f, lenTo / 100); gain = m.level * std::pow (v, 1.2f); comb = std::max (2.0f, lenTo * m.pick); hit = kind == iOud ? 0.10f : kind == iBass ? 0.16f : 0.05f; exK = 1 - std::pow (1 - std::clamp (0.05f + m.bright * m.bright * (0.25f + 0.6f * v) * dull, 0.05f, 0.95f), 48000 / sr); left = std::max (1, (int) (seconds * sr)); env = 1; power = 1; len = lenTo; burst = (int) len;
    }
    /** The filter in the loop delays things a little, so the string is made shorter by as much. */
    void tune (float f, float sr) { const float a = damp, om = kTau * f / sr, lag = std::atan2 ((1 - a) * std::sin (om), 1 - (1 - a) * std::cos (om)) / om, lead = std::atan2 ((1 - block) * std::sin (om) , (1 + block) * (1 - std::cos (om))) / om; lenTo = std::clamp (sr / (f * std::exp2 (spread / 1200)) - lag + lead, 4.0f, (float) kSize - 40); }
    void turn (float sr) { tune (midiHz (line.step (16 / sr)), sr); }
    float tick (float sr)
    {
        if ((++age & 15) == 0) { turn (sr); if ((age & 1023) == 0) { if (power < 1e-5f) on = false; power *= 0.5f; } } len += (lenTo - len) * 0.06f; if (left > 0 && --left == 0) ringing = false;
        const float y0 = d[(size_t) ((w - (int) (0.5f * len)) & (kSize - 1))]; float at = len - (buzz > 0 ? buzz * 1000 * std::max (0.0f, y0 - 0.02f) / (1 + 6 * std::abs (y0)) : 0.0f); if (at < 3) at = 3; const int i = (int) at; const float t = at - (float) i; auto rd = [this] (int k) { return d[(size_t) ((w - k) & (kSize - 1))]; };
        const float a = rd (i - 1), b = rd (i), c = rd (i + 1), e = rd (i + 2); float y = b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a))); lp += damp * (y - lp); float x = lp * keep; if (! ringing) x *= kind == iTanpura || kind == iChikari ? 0.9995f : kind == iQanun ? 0.992f : 0.984f;
        if (age <= burst + 60) { /* the shape a pulled string has when it's let go, as the bridge feels it, and the click of the pick */ const float n = age <= burst ? ((float) age < comb ? 0.75f : -0.75f * comb / std::max (1.0f, (float) burst - comb)) + hit * h.tick() * ((float) age < comb ? 1.0f : 0.2f) : 0.0f; exLp += exK * (n - exLp); x += exLp; }
        dc = x - xp + block * dc; xp = x; d[(size_t) w] = std::clamp (dc, -1.5f, 1.5f); w = (w + 1) & (kSize - 1); float out = dc;
        if (graze > 0)
        {   // each time the string swings down onto the bridge it grazes it: a click a period, through a resonance that slides down as the note dies away
            peak = std::max (std::abs (dc), peak * fall); const float u = dc / (peak + 1e-5f) - 0.45f, c = u > 0 ? u * u * 3.3f : 0.0f; if ((age & 15) == 0) { shine *= 1 - 16 * (kind == iTanpura ? 0.9f : 2.2f) / sr; bk = 2 * std::sin (3.14159265f * std::min (0.12f, (4.5f + 15 * shine) / lenTo)); } bl += bk * bb; bb += bk * (c - bl - 0.35f * bb); out += graze * peak * bb;
        } power = std::max (power, std::abs (out)); return out * gain;
    }
};

struct Reed    // the two flutes; neither has a reed, but both have somebody's breath
{
    Line line; Hiss h; float ph = 0, air = 0, to = 0, inc = 0, n1 = 0, n2 = 0, chiff = 0, vel = 0, flick = 0; int left = 0, age = 0, kind = iBansuri; bool on = false;
    void start (const Event& e, float secs, float sr) { const bool joined = on && left > 0; kind = e.ins; if (joined) line.pull (e, e.slur ? secs : 0.05f); else line.start (e, secs); if (! e.slur) chiff = joined ? 0.35f : 1.0f; vel = e.vel / 127.0f; left = std::max (1, (int) (secs * sr)); on = true; }
    float tick (float sr)
    {
        if (! on) return 0; if ((++age & 15) == 0) { inc = midiHz (line.step (16 / sr)) / sr; flick += 0.04f * (h.tick() - flick); } if (left > 0) --left; to = left > 0 ? vel : 0; air += (to - air) * (to > air ? 26.0f : 15.0f) / sr; chiff *= 1 - 24 / sr; if (left == 0 && air < 1e-4f) { on = false; return 0; }
        ph += inc; if (ph >= 1) ph -= 1; const float a = kTau * ph, s = std::sin (a), c = std::cos (a), s2 = 2 * s * c, c2 = 1 - 2 * s * s, s3 = s2 * c + c2 * s, s4 = 2 * s2 * c2, s5 = s4 * c + (1 - 2 * s2 * s2) * s, b = air * (1 + 0.5f * flick);
        const float n = h.tick(), w = std::min (0.45f, kTau * inc * (kind == iNay ? 2.0f : 1.0f)); n1 += w * n2; const float hp = n - n1 - 0.35f * n2; n2 += w * hp;      // breath, coloured by the pipe
        if (kind == iNay) return 0.20f * b * (0.62f * s + b * (0.62f * s2 + 0.42f * s3 + 0.16f * s4 + 0.12f * s5) + n2 * (0.26f + 0.6f * chiff) + 0.05f * n); return 0.21f * b * (s + 0.30f * b * s2 + 0.16f * b * s3 + 0.05f * b * s4 + n2 * (0.085f + 0.75f * chiff) + 0.012f * n);
    }
};

} // namespace acoustic
#include "studio.h"
#include "../loulie/loulie_dsp.h"
#include "take.h"
namespace acoustic
{
/** Everything that goes on sounding for as long as somebody keeps at it: bows, bellows, bags, breath and oscillators. */
struct Hold_
{
    Line line; Hiss h; float ph[3] = {}, inc = 0, air = 0, vel = 0, up = 1, down = 1, lp = 0, lpK = 0.3f, wob = 0, t = 0, gain = 0, flick = 0, cents[3] = {}, mix[3] = {}; Peak body[4]; int left = 0, age = 0, kind = 0, who = 0, bodies = 0, voices = 1; bool on = false, narrow = false;
    static float blep (float p, float d) { if (p < d) { p /= d; return p + p - p * p - 1; } if (p > 1 - d) { p = (p - 1) / d; return p * p + p + p + 1; } return 0; }
    static float saw (float p, float d) { return 2 * p - 1 - blep (p, d); }
    void start (const Event& e, float secs, float sr, uint32_t seed)
    {
        const bool joined = e.slur && on && left > 0; if (joined) line.pull (e, secs); else { line.start (e, secs); air = 0; h.s = seed | 1; for (int i = 0; i < 3; ++i) ph[i] = 0.5f + 0.17f * h.tick(); age = 0; lp = t = flick = 0; }
        kind = e.ins; who = e.who; on = true; vel = e.vel / 127.0f; left = std::max (1, (int) (secs * sr)); inc = midiHz (line.now) / sr; if (joined) return;
        struct Make { float up, down, cut, gain; int n; float c[3], m[3]; bool narrow; int nb; float hz[4], q[4], g[4]; };
        static constexpr Make make[] = { { 0.022f, 0.05f, 5200, 0.23f, 1, { 0, 0, 0 }, { 1, 0, 0 }, false, 4, { 290, 480, 1150, 2900 }, { 5, 5, 3, 3 }, { 0.9f, 0.8f, 0.7f, 0.7f } } /* fiddle */, {} /* the whistle is a Reed */,
            { 0.008f, 0.03f, 6000, 0.16f, 1, { 0, 0, 0 }, { 1, 0, 0 }, true, 3, { 780, 1500, 2700, 0 }, { 3, 3, 3, 1 }, { 1.0f, 1.0f, 0.7f, 0 } } /* pipes */, { 0.05f, 0.12f, 1900, 0.10f, 1, { 0, 0, 0 }, { 1, 0, 0 }, true, 1, { 420, 0, 0, 0 }, { 2, 1, 1, 1 }, { 0.8f, 0, 0, 0 } } /* their drones */,
            { 0.018f, 0.04f, 4200, 0.165f, 3, { -7, 6, 1200 }, { 0.8f, 0.8f, 0.3f }, true, 2, { 620, 1900, 0, 0 }, { 2, 2, 1, 1 }, { 0.5f, 0.4f, 0, 0 } } /* accordion */, { 0.012f, 0.05f, 1500, 0.13f, 2, { -4, 1200, 0 }, { 1, 0.6f, 0 }, true, 1, { 260, 0, 0, 0 }, { 2, 1, 1, 1 }, { 0.6f, 0, 0, 0 } } /* and its left hand */, {}, {},
            { 3.0f, 3.5f, 9000, 0.10f, 2, { 0, 0, 0 }, { 1, 0.7f, 0 }, false, 0, {}, {}, {} } /* sine waves */, { 0.8f, 1.3f, 3600, 0.46f, 1, { 0, 0, 0 }, { 1, 0, 0 }, false, 3, { 640, 1080, 2650, 0 }, { 7, 9, 10, 1 }, { 1.6f, 1.0f, 0.35f, 0 } } /* a voice */,
            { 1.3f, 1.8f, 2600, 0.25f, 2, { -1.2f, 1.4f, 0 }, { 0.7f, 0.7f, 0 }, false, 3, { 220, 370, 950, 0 }, { 5, 5, 3, 1 }, { 0.9f, 0.8f, 0.5f, 0 } } /* viola */, { 3.5f, 5.0f, 9000, 0.12f, 3, { 0, 0, 0 }, { 1, 0.6f, 0.4f }, false, 0, {}, {}, {} } /* a bowed gong */,
            { 0.030f, 0.05f, 2300, 0.32f, 1, { 0, 0, 0 }, { 1, 0, 0 }, false, 4, { 330, 560, 1350, 2500 }, { 2, 3, 3, 4 }, { 0.5f, 1.2f, 0.7f, 0.45f } } /* tenor sax */,
            { 0.014f, 0.04f, 4300, 0.17f, 2, { 0, 3, 0 }, { 0.9f, 0.5f, 0 }, true, 3, { 870, 1750, 2900, 0 }, { 2, 2, 3, 1 }, { 0.7f, 0.7f, 0.5f, 0 } } /* mouth organ */ };
        const auto& m = make[kind == iHarp ? 13 : kind == iTenor ? 12 : std::clamp (kind - iFiddle, 0, 11)]; up = 1 - std::exp (-1 / (m.up * 0.4f * sr)); down = 1 - std::exp (-1 / (m.down * 0.4f * sr)); lpK = 1 - std::exp (-kTau * m.cut * (0.55f + 0.6f * vel) * (1 - 0.6f * e.dull) / sr); gain = m.gain; voices = m.n; for (int i = 0; i < 3; ++i) { cents[i] = std::exp2 (m.c[i] / 1200); mix[i] = m.m[i]; } narrow = m.narrow; bodies = m.nb; for (int i = 0; i < bodies; ++i) body[i].set (sr, m.hz[i], m.q[i], m.g[i]);
        if (kind == iSine) cents[1] = 1 + 0.25f / midiHz (line.to) * (1 + e.orn); if (kind == iGong) { cents[1] = 1.483f; cents[2] = 2.127f; }
    }
    float tick (float sr)
    {
        if ((++age & 15) == 0) { inc = midiHz (line.step (16 / sr)) / sr; flick += 0.03f * (h.tick() - flick); } if (left > 0) --left; const float to = left > 0 ? vel : 0.0f; air += (to - air) * (to > air ? up : down); if (left == 0 && air < 2e-4f) { on = false; return 0; } float x = 0;
        if (kind == iSine || kind == iGong) { for (int i = 0; i < voices; ++i) { ph[i] += inc * cents[i]; if (ph[i] >= 1) ph[i] -= 1; x += mix[i] * std::sin (kTau * ph[i]); } if (kind == iGong) { t += 1 / sr; x *= 0.75f + 0.25f * std::sin (t * 2.3f + ph[1] * 0.2f); lp += 0.2f * (h.tick() - lp); x += 0.05f * lp; } return x * gain * air; }
        for (int i = 0; i < voices; ++i) { const float d = std::min (0.45f, inc * cents[i]); ph[i] += d; if (ph[i] >= 1) ph[i] -= 1; float y = saw (ph[i], d); if (narrow) { float q = ph[i] + 0.22f; if (q >= 1) q -= 1; y -= saw (q, d); } x += mix[i] * y; }
        if (kind == iFiddle || kind == iViola) x += 0.16f * h.tick() * (0.5f + std::abs (flick)); else if (kind == iSinger) x += 0.10f * h.tick(); else if (kind == iTenor) { t += 1 / sr; x += h.tick() * (0.10f + 0.26f * std::exp (-t * 26)) * (1.3f - 0.7f * vel); x += 0.3f * x * std::max (0.0f, x) * vel; } lp += lpK * (x - lp); float o = 0.32f * lp; for (int i = 0; i < bodies; ++i) o += body[i].tick (lp); if (kind == iSinger) o -= 0.27f * lp; return o * gain * air * (1 + 0.35f * flick);
    }
};

/** One stroke on a skin: up to six rings, each with its own length, a scrape of noise, and for the low drum the heel of the hand pushing the pitch up. */
struct Skin
{
    static constexpr int kRings = 6; float c[kRings] = {}, s[kRings] = {}, r[kRings] = {}, hz[kRings] = {}, amp[kRings] = {}, fall[kRings] = {}, noise = 0, nFall = 0, nLp = 0, nHp = 0, nK = 0.5f, nCut = 0.1f, gain = 0, swell = 24 /* samples to get going */, bend = 0, bendT = 0, t = 0, pan = 0; int n = 0, age = 0, who = 0, group = 0; bool on = false; Hiss h;
    void ring (float f, float a, float secs, float sr) { if (n < kRings && f < 0.45f * sr) { hz[n] = f; amp[n] = a; fall[n] = std::exp (-1 / (secs * 0.35f * sr)); c[n] = 0; s[n] = 0; ++n; } }
    void hiss (float a, float secs, float bright, float cut, float sr) { noise = a; nFall = std::exp (-1 / (secs * 0.35f * sr)); nK = bright; nCut = cut; }
    void start (const Event& e, float sr, float sa, uint32_t seed)
    {
        *this = Skin(); on = true; h.s = seed | 1; who = e.who; const float v = e.vel / 127.0f; gain = std::pow (v, 1.5f); const int k = e.note; for (int i = 0; i < kRings; ++i) { c[i] = 1; s[i] = 0; }
        if (e.ins == iTabla)
        {
            const float f = midiHz (sa); pan = 0.18f; group = 1; if (k == tNa) { ring (f, 0.10f, 0.5f, sr); ring (f * 2.0f, 0.50f, 0.62f, sr); ring (f * 3.01f, 0.62f, 0.44f, sr); ring (f * 4.03f, 0.34f, 0.24f, sr); ring (f * 5.08f, 0.26f, 0.15f, sr); hiss (0.8f, 0.012f, 0.9f, 0.25f, sr); }
            else if (k == tTin) { ring (f, 0.50f, 0.9f, sr); ring (f * 2.0f, 0.42f, 0.55f, sr); ring (f * 3.01f, 0.14f, 0.26f, sr); hiss (0.16f, 0.01f, 0.7f, 0.2f, sr); } else if (k == tTun) { ring (f * 0.995f, 0.95f, 1.15f, sr); ring (f * 2.0f, 0.10f, 0.4f, sr); hiss (0.12f, 0.01f, 0.5f, 0.1f, sr); }
            else if (k == tTe) { ring (f * 1.45f, 0.20f, 0.05f, sr); hiss (0.85f, 0.035f, 0.42f, 0.05f, sr); } else if (k == tRe) { ring (f * 1.7f, 0.16f, 0.045f, sr); hiss (0.7f, 0.03f, 0.6f, 0.1f, sr); }
            else if (k == tKe) { group = 2; pan = -0.2f; ring (185, 0.18f, 0.05f, sr); hiss (0.9f, 0.04f, 0.22f, 0.02f, sr); } else { group = 2; pan = -0.2f; const float g = midiHz (sa - 21); ring (g, 0.85f, 0.7f, sr); ring (g * 2.02f, 0.36f, 0.4f, sr); ring (g * 3.1f, 0.10f, 0.2f, sr); hiss (0.22f, 0.012f, 0.25f, 0.02f, sr); bend = e.slide; bendT = 0.10f + 0.2f * e.orn; } gain *= 0.46f;
        }
        else if (e.ins == iDarbuka)
        {
            group = 3;
            if (k == dDum) { ring (92, 1.0f, 0.34f, sr); ring (158, 0.42f, 0.2f, sr); ring (214, 0.16f, 0.12f, sr); hiss (0.28f, 0.012f, 0.3f, 0.03f, sr); bend = -2.2f; bendT = 0.03f; pan = -0.08f; } else if (k == dTek || k == dKa) { const float a = k == dKa ? 0.62f : 1.0f; ring (392, 0.55f * a, 0.16f, sr); ring (655, 0.66f * a, 0.13f, sr); ring (905, 0.52f * a, 0.1f, sr); ring (1470, 0.36f * a, 0.06f, sr); ring (2350, 0.2f * a, 0.035f, sr); hiss (0.8f * a, 0.02f, 0.85f, 0.25f, sr); pan = k == dKa ? 0.12f : 0.05f; }
            else if (k == dSlap) { ring (330, 0.3f, 0.05f, sr); ring (820, 0.3f, 0.04f, sr); hiss (1.1f, 0.05f, 0.6f, 0.1f, sr); } else { ring (520, 0.22f, 0.05f, sr); hiss (0.35f, 0.02f, 0.6f, 0.2f, sr); } gain *= 0.66f;
        }
        else if (e.ins == iBodhran)
        {   // pitch goes up and down with the hand pressed on the back of the skin, which arrives as slide
            group = 5; pan = 0.05f; const float f = 86 * std::exp2 (e.slide / 12); if (k == 42) { ring (760, 0.4f, 0.03f, sr); ring (1330, 0.3f, 0.02f, sr); hiss (0.9f, 0.012f, 0.9f, 0.3f, sr); } else { const float a = k == 36 ? 1.0f : 0.62f; ring (f, 1.15f * a, 0.26f, sr); ring (f * 1.59f, 0.55f * a, 0.15f, sr); ring (f * 2.14f, 0.3f * a, 0.1f, sr); ring (f * 2.92f, 0.16f * a, 0.06f, sr); hiss (0.5f, 0.014f, 0.35f, 0.04f, sr); } bend = -1.2f; bendT = 0.05f; gain *= 0.62f;
        }
        else if (e.ins == iBongo) { group = 6; const float f = k == 36 ? 215.0f : k == 38 ? 320.0f : 470.0f; ring (f, 0.8f, k == 38 ? 0.14f : 0.22f, sr); ring (f * 1.62f, 0.3f, 0.09f, sr); ring (f * 2.3f, 0.16f, 0.05f, sr); hiss (0.35f, 0.012f, 0.6f, 0.1f, sr); gain *= 0.5f; }
        else if (e.ins == iKit || e.ins == iHard)
        {
            group = 0; switch (k)
            {
                case kKick: ring (61, 0.80f, 0.28f, sr); ring (104, 0.36f, 0.16f, sr); ring (168, 0.14f, 0.08f, sr); hiss (0.22f, 0.010f, 0.3f, 0.03f, sr); bend = -1.6f; bendT = 0.03f; break;
                case kRim: ring (415, 0.55f, 0.05f, sr); ring (1130, 0.55f, 0.035f, sr); ring (1720, 0.30f, 0.025f, sr); hiss (0.3f, 0.01f, 0.8f, 0.2f, sr); pan = -0.12f; break;
                case kBrush: hiss (0.42f, 0.42f, 0.62f, 0.22f, sr); swell = (0.05f + 0.16f * e.orn) * sr; pan = -0.15f; break;
                case kLow: ring (98, 1.0f, 0.5f, sr); ring (156, 0.42f, 0.28f, sr); ring (217, 0.18f, 0.18f, sr); hiss (0.25f, 0.015f, 0.4f, 0.05f, sr); bend = -1.2f; bendT = 0.05f; pan = 0.3f; break;
                case kMid: ring (138, 0.95f, 0.42f, sr); ring (220, 0.42f, 0.24f, sr); ring (303, 0.18f, 0.15f, sr); hiss (0.25f, 0.014f, 0.45f, 0.06f, sr); bend = -1.2f; bendT = 0.05f; pan = 0.1f; break;
                case kHigh: ring (186, 0.9f, 0.36f, sr); ring (297, 0.42f, 0.2f, sr); ring (410, 0.18f, 0.12f, sr); hiss (0.25f, 0.012f, 0.5f, 0.07f, sr); bend = -1.2f; bendT = 0.05f; pan = -0.1f; break;
                case kHatShut: case kHatFoot: { const float a = k == kHatFoot ? 0.7f : 1.0f; ring (5310, 0.10f * a, 0.05f, sr); ring (7230, 0.10f * a, 0.05f, sr); hiss (0.65f * a, k == kHatFoot ? 0.055f : 0.04f, 1.0f, 0.62f, sr); pan = -0.28f; break; }
                case kCrash: ring (487, 0.07f, 1.5f, sr); ring (1219, 0.07f, 1.6f, sr); ring (2370, 0.08f, 1.5f, sr); ring (3790, 0.09f, 1.3f, sr); ring (5630, 0.08f, 1.0f, sr); ring (8110, 0.06f, 0.7f, sr); hiss (0.60f, 1.5f, 1.0f, 0.50f, sr); pan = -0.3f; break;
                case kRide: { const float ping = 1 - 0.6f * e.dull; ring (437, 0.05f, 0.9f, sr); ring (1043, 0.06f, 1.0f, sr); ring (2791, 0.16f * ping, 0.55f, sr); ring (4127, 0.15f * ping, 0.45f, sr); ring (6053, 0.11f, 0.5f, sr); ring (8377, 0.07f, 0.35f, sr); hiss (0.17f, 0.85f, 1.0f, 0.62f, sr); pan = 0.32f; break; }
                default: ring (192, 0.55f, 0.13f, sr); ring (338, 0.34f, 0.09f, sr); ring (560, 0.12f, 0.05f, sr); hiss (0.75f, 0.13f, 0.75f, 0.18f, sr); pan = -0.05f; break;
            }
            gain *= 1.15f; if (e.ins == iHard) { if (k == kKick) { ring (2900, 0.80f, 0.018f, sr); ring (4700, 0.42f, 0.013f, sr); noise += 0.35f; amp[0] *= 1.25f; } else if (k == kSnare) { noise *= 1.5f; nFall = std::exp (-1 / (0.22f * 0.35f * sr)); amp[0] *= 1.5f; amp[1] *= 1.3f; } else if (k == kHatShut) noise *= 1.3f; gain *= 1.12f; }
        }
        else if (e.ins == iPrepared)
        {   // a piano string with something wedged in it is half a gong and half a wood block
            group = 0; const float f = midiHz ((float) k + e.fine); Hiss z; z.s = (uint32_t) k * 7919u + 77u; z.tick(); const float odd = 1 + 0.18f * z.tick(), rub = z.tick(); const float l = rub > 0.2f ? 0.22f : 1.6f; ring (f * 0.5f, 0.5f, 0.12f, sr); ring (f * odd, 0.55f, l, sr); ring (f * (1.41f + 0.2f * z.tick()), 0.4f, l * 0.8f, sr); ring (f * (2.76f + 0.3f * z.tick()), 0.32f, l * 0.6f, sr); ring (f * (4.1f + 0.5f * z.tick()), 0.18f, l * 0.35f, sr); ring (f * (5.4f + 0.6f * z.tick()), 0.12f, l * 0.25f, sr); hiss (0.35f, rub > 0.2f ? 0.02f : 0.09f, 0.4f, 0.05f, sr); pan = 0.25f * z.tick(); gain *= 0.34f;
        }
        else { group = 4; if (k == dDum) { ring (128, 0.8f, 0.22f, sr); ring (226, 0.26f, 0.12f, sr); } else if (k == dTek || k == dSlap) { ring (610, 0.3f, 0.07f, sr); ring (1040, 0.18f, 0.05f, sr); } static constexpr float jingle[4] = { 5210, 6480, 7930, 9650 }; const float a = k == dDum ? 0.07f : 0.13f, l = k == dJingle ? 0.26f : 0.16f; for (float f : jingle) ring (f, a, l, sr); hiss (k == dJingle ? 0.32f : 0.22f, l * 0.5f, 1.0f, 0.75f, sr); pan = 0.1f; gain *= 0.62f; }
        turn (sr);
    }
    void turn (float sr) { t += 16 / sr; const float u = bend != 0 ? bend * (1 - std::exp (-t / bendT)) : 0.0f, m = kTau / sr * std::exp2 (u / 12); for (int i = 0; i < n; ++i) { const float w = std::min (3.0f, hz[i] * m); r[i] = w; } }
    float tick (float sr)
    {
        if ((++age & 15) == 0) { turn (sr); if ((age & 1023) == 0) { float a = noise; for (int i = 0; i < n; ++i) a = std::max (a, amp[i]); if (a < 2e-4f) on = false; } } float x = 0;
        for (int i = 0; i < n; ++i) { s[i] += r[i]; if (s[i] > kTau) s[i] -= kTau; const float q = s[i], z = q > 3.14159265f ? q - 3.14159265f : q, b = 1.27323954f * z - 0.405284735f * z * z, w = 0.225f * (b * b - b) + b; x += amp[i] * (q > 3.14159265f ? -w : w); amp[i] *= fall[i]; }
        if (noise > 1e-4f) { nLp += nK * (h.tick() - nLp); nHp += nCut * (nLp - nHp); x += noise * (nLp - nHp); noise *= nFall; } return x * gain * std::min (1.0f, (float) age / swell);
    }
};

/** The electronics of about 1955: valves, coils and capacitors, wired up so that they behave as if they were alive, and driven until some of them die.
    A swoop slides from one pitch to another and overshoots. A clang is two oscillators multiplied, so all you hear is their sums and differences.
    A blip is over before it's begun. A throb is a generator turning over, getting faster or slower. A haze is a rack of oscillators left on. */
struct Circuit
{
    int kind = 0, who = 0, age = 0, total = 1; bool on = false; float p = 60, slide = 0, orn = 0, dull = 0, vel = 0, sr = 48000, ph[5] = {}, inc[5] = {}, amp = 0, lp = 0, lp2 = 0, fb = 0, beat = 0, rate = 2, wander = 0, lean = 0, pan = 0, gain = 0; int how = 0; Hiss h;
    void start (const Event& e, float secs, float rate_, uint32_t seed)
    {
        *this = Circuit(); on = true; kind = e.ins; who = e.who; sr = rate_; total = std::max (32, (int) (secs * sr)); p = (float) e.note + e.fine; slide = e.slide; orn = e.orn; dull = e.dull; how = e.how; vel = e.vel / 127.0f; h.s = seed | 1; for (int i = 0; i < 7; ++i) h.tick(); for (float& x : ph) x = 0.5f + 0.5f * h.tick(); pan = 0.7f * h.tick(); lean = h.tick(); rate = 1.6f + 2.2f * std::abs (h.tick()); beat = 0; turn();
        gain = (kind == iSwoop ? 0.30f : kind == iClang ? 0.42f : kind == iBlip ? 0.56f : kind == iThrob ? 0.34f : 0.115f) * std::pow (vel, 1.2f);
    }
    void turn()
    {   // sixteen samples at a time
        const float t = (float) age / sr, u = std::min (1.0f, (float) age / (float) total); wander += 0.02f * (h.tick() - wander); float q = p; switch (kind)
        {
            case iSwoop: { const float a = 1 - u, over = std::sin (3.1416f * std::min (1.0f, u * 1.25f)) * 0.14f * slide; q += slide * a * a * a - over + 5 * wander * orn + 0.42f * orn * std::min (1.0f, t / 0.6f) * std::sin (kTau * (4.2f + 2.4f * u) * t); if (how == mGamak) q += 2.6f * orn * std::sin (kTau * (7 + 5 * u) * t); inc[0] = midiHz (q) / sr; inc[1] = inc[0] * 2.004f; break; }
            case iClang: { const float die = u > 0.55f ? (u - 0.55f) * (u - 0.55f) * 34 : 0.0f; q += slide * u + 3 * wander * orn - (how == mAndolan ? die : 0); inc[0] = midiHz (q) / sr; inc[1] = inc[0] * (1.414f + 0.93f * std::abs (lean) + 0.02f * orn * std::sin (t * 3)); inc[2] = inc[0] * 0.2513f; break; }
            case iBlip: q += slide * u * (2 - u); inc[0] = midiHz (q) / sr; inc[1] = inc[0] * 1.503f; break;
            case iThrob: { q += slide * u + 0.5f * wander; const float speed = how == mGamak ? rate * (1 + 5 * u * u) : how == mAndolan ? rate * (3.5f - 3 * u) : rate; beat += speed * 16 / sr; if (beat >= 1) beat -= 1; inc[0] = midiHz (q) / sr; inc[1] = inc[0] * 1.4966f; inc[2] = inc[0] * 0.5f; break; }
            default: for (int i = 0; i < 5; ++i) { static constexpr float up[5] = { 0, 6.8f, 11.3f, 17.9f, 23.4f }; inc[i] = midiHz (q + up[i] + 0.35f * orn * std::sin (t * (0.31f + 0.13f * (float) i) + lean * 9 + (float) i)) / sr; } break;
        }
        for (float& x : inc) x = std::min (x, 0.45f);
    }
    void tick (float& L, float& R)
    {
        if (++age >= total) { on = false; return; } if ((age & 15) == 0) turn(); for (int i = 0; i < 5; ++i) { ph[i] += inc[i]; if (ph[i] >= 1) ph[i] -= 1; } const float t = (float) age / sr, u = (float) age / (float) total, left = (float) (total - age) / sr; float x = 0;
        switch (kind)
        {
            case iSwoop: { const float e = std::min (1.0f, t / 0.16f) * std::min (1.0f, left / std::min (0.5f, 0.3f * (float) total / sr)); fb = std::sin (kTau * ph[0] + (0.5f + 1.1f * orn * u) * fb); x = e * (fb + 0.22f * std::sin (kTau * ph[1])) * (1 - 0.25f * std::sin (t * 5.1f + lean * 6)); break; }
            case iClang: { const float e = std::min (1.0f, t / 0.004f) * std::exp (-3.6f * u) * std::min (1.0f, left / 0.03f); x = std::sin (kTau * ph[0]) * std::sin (kTau * ph[1] + 0.8f * orn * std::sin (kTau * ph[2])); x = e * tanhFast ((1.6f + 2 * orn) * x); lp += (1 - 0.8f * dull) * (x - lp); x = lp; break; }
            case iBlip: { const float e = std::min (1.0f, t / 0.003f) * (1 - u) * (1 - u); x = e * std::sin (kTau * ph[0] + 0.9f * orn * std::sin (kTau * ph[1])); break; }
            case iThrob: { const float e = std::min (1.0f, t / 0.9f) * std::min (1.0f, left / 0.9f), w = 0.5f + 0.5f * std::sin (kTau * beat), g = 0.24f + 0.76f * w * w; x = tanhFast (3.2f * std::sin (kTau * ph[0]) + 1.5f * std::sin (kTau * ph[1]) + 0.8f * std::sin (kTau * ph[2])); const float k = std::min (0.5f, kTau * (170 + 900 * g * (0.3f + orn) * (1 - 0.7f * dull)) / sr); lp += k * (x - lp); lp2 += k * (lp - lp2); x = e * g * lp2 * 1.5f; break; }
            default: { const float e = std::min (1.0f, t / 2.0f) * std::min (1.0f, left / 2.5f); float l = 0, r = 0; for (int i = 0; i < 5; ++i) { const float a = 0.55f + 0.45f * std::sin (t * (0.5f + 0.23f * (float) i) + (float) i * 2 + lean * 5), s = a * std::sin (kTau * ph[i]) / (1 + 0.35f * (float) i); (i & 1 ? r : l) += s; (i & 1 ? l : r) += 0.35f * s; } L += gain * e * l; R += gain * e * r; return; }
        }
        x *= gain; L += x * (1 - std::max (0.0f, pan)); R += x * (1 + std::min (0.0f, pan));
    }
};
/** Two heads on one loop of tape. What goes round comes back duller, and not quite steady. */
struct Tape
{
    std::vector<float> b[2]; int w = 0; float lp[2] = {}, hp[2] = {}, t = 0, sr = 48000; void prepare (float r) { sr = r; for (auto& x : b) x.assign ((size_t) (r * 1.2f), 0.0f); w = 0; t = 0; for (int i = 0; i < 2; ++i) lp[i] = hp[i] = 0; }
    void tick (float in, float keep, float& L, float& R)
    {
        const int size = (int) b[0].size(); t += 1 / sr; if (t > 1000) t -= 1000; const float wow = 0.0011f * std::sin (kTau * 0.6f * t) + 0.00022f * std::sin (kTau * 6.3f * t); float o[2]; for (int i = 0; i < 2; ++i) { float at = (float) w - ((i ? 0.61f : 0.43f) + wow) * sr; if (at < 0) at += (float) size; const int a = (int) at % size, c = (a + 1) % size; const float f = at - std::floor (at), y = b[i][(size_t) a] + f * (b[i][(size_t) c] - b[i][(size_t) a]); lp[i] += std::min (0.9f, kTau * 2700 / sr) * (y - lp[i]); hp[i] += kTau * 110 / sr * (lp[i] - hp[i]); o[i] = lp[i] - hp[i]; }
        b[0][(size_t) w] = tanhFast (in + keep * o[1]) + 1e-18f; b[1][(size_t) w] = tanhFast (0.6f * in + keep * o[0]) + 1e-18f; if (++w == size) w = 0; L = o[0]; R = o[1];
    }
};

/** The animals, and things getting knocked about. */
struct Creature
{
    int t = 1 << 30, len = 1, kind = 0; float hz = 500, ph = 0, ph2 = 0, vel = 0, lp = 0, s1 = 0, s2 = 0; Hiss h;
    void go (const Event& e, float secs, float sr) { t = 0; kind = e.ins; hz = midiHz ((float) e.note + e.fine); vel = e.vel / 127.0f; const float fixed = kind == xMonkey ? 0.95f : kind == xSlam ? 0.6f : kind == xThud ? 0.3f : kind == xSeeds ? 0.8f : kind == xShout ? secs : kind >= xBark ? longest (kind) : secs; len = std::max (1, (int) (fixed * sr)); h.s = (uint32_t) (e.step * 7919 + 13); s1 = s2 = lp = 0; }
    /** The noises of the houses that have visitors. Lengths in seconds. */
    static float longest (int k) { switch (k) { case xBark: return 0.34f; case xGlass: return 0.7f; case xCheer: return 2.4f; case xBoil: return 1.4f; case xCluck: return 0.5f; case xBubble: return 1.5f; case xSnore: return 2.2f; case xLaugh: return 1.1f; case xStep: return 0.12f; case xHum: return 3.2f; case xPoet: return 2.1f; case xSnap: return 0.10f; case xMatch: return 0.8f; case xCough: return 0.5f; case xWings: return 0.55f; case xGrowl: return 1.6f; case xSquelch: return 0.5f; case xPurr: return 2.6f; case xRoar: return 1.7f; case xScan: return 0.7f; case xHowl: return 3.6f; case xSizzle: return 1.6f; case xMiaow: return 0.7f; case xShout: return 0; default: return 0; } }
    float more (float s, float u, float n, float sr)
    {
        const float env = std::min (1.0f, s / 0.015f) * std::min (1.0f, (1 - u) * 5); auto band = [&] (float x, float f, float q) { const float k = 2 * std::sin (3.14159265f * std::min (0.2f, f / sr)); s1 += k * s2; s2 += k * (x - s1 - q * s2); return s2; }; auto buzz = [&] (float f) { ph += f / sr; if (ph >= 1) ph -= 1; return 2 * ph - 1; };
        switch (kind)
        {
            case xBark: { const float q = std::fmod (s, 0.17f) / 0.17f, f = hz * (1.25f - 0.6f * q); return 0.5f * vel * env * std::exp (-q * 4) * band (buzz (f) + 0.7f * n, 900 - 350 * q, 0.35f); } case xGlass: { const float b = std::exp (-s * 9); return 0.09f * vel * b * (std::sin (kTau * 2350 * s) + 0.7f * std::sin (kTau * 3970 * s) + 0.4f * std::sin (kTau * 6110 * s)); }
            case xCheer: { const float w = 0.6f + 0.4f * std::sin (s * 31) * std::sin (s * 17.3f); lp += 0.35f * (n - lp); return 0.30f * vel * std::sin (3.1416f * std::sqrt (u)) * w * (band (lp, 950, 0.7f) + 0.35f * band (buzz (hz * (1 + 0.1f * std::sin (s * 9))), 800, 0.6f)); } case xBoil: { lp += 0.5f * (n - lp); const float rattle = std::sin (kTau * 11 * s) > 0.6f ? 1.0f : 0.15f; return 0.10f * vel * env * ((n - lp) * 0.8f + rattle * std::sin (kTau * 1240 * s) * 0.3f); }
            case xCluck: { const float q = std::fmod (s, 0.13f) / 0.13f, up = s > 0.26f ? 1.7f : 1.0f; return 0.34f * vel * env * (q < 0.55f ? std::sin (3.1416f * q / 0.55f) : 0.0f) * band (buzz (hz * up * (1 + 0.25f * q)), 1100 * up, 0.3f); } case xBubble: { const float r = std::fmod (s * 13 + 0.6f * std::sin (s * 23), 1.0f); return 0.16f * vel * env * std::exp (-r * 5) * std::sin (kTau * (s * 210 + 0.6f * r * r)); }
            case xSnore: { const bool in = u < 0.5f; const float q = in ? u * 2 : u * 2 - 1; return 0.22f * vel * std::sin (3.1416f * q) * (in ? band (buzz (38) * 0.8f + 0.4f * n, 420, 0.5f) : 0.35f * band (n, 1400, 0.8f)); } case xLaugh: { const float q = std::fmod (s, 0.16f) / 0.16f; return 0.32f * vel * env * (1 - 0.5f * u) * (q < 0.6f ? std::sin (3.1416f * q / 0.6f) : 0.0f) * band (buzz (hz * (1.2f - 0.4f * u)) + 0.25f * n, 850, 0.4f); }
            case xHum: return 0.20f * vel * std::sin (3.1416f * u) * band (buzz (hz * (1 + 0.004f * std::sin (s * 31))) + 0.04f * n, 520, 0.6f);
            case xPoet:
            {   // somebody reading aloud. You can hear that it's words, and that he means them
                const float syl = s * 4.6f, q = syl - std::floor (syl), w = std::sin (std::floor (syl) * 12.9898f + hz) * 0.5f + 0.5f, gate = w > 0.14f ? std::sin (3.1416f * std::min (1.0f, q * 1.15f)) : 0.0f; return 0.42f * vel * env * std::max (0.0f, gate) * (band (buzz (hz * (1.12f - 0.22f * u + 0.10f * (w - 0.5f))) * 0.8f + 0.14f * n, 420 + 620 * w, 0.42f));
            }
            case xSnap: return 0.5f * vel * std::exp (-s * 95) * band (n, hz * 4, 0.30f);
            case xMatch: { lp += 0.5f * (n - lp); return 0.20f * vel * (n - lp) * (s < 0.09f ? 0.5f + 0.5f * std::sin (s * 900) : std::exp (-(s - 0.09f) * 7)); }
            case xCough: { const float q = std::fmod (s, 0.24f) / 0.24f; return 0.36f * vel * env * std::exp (-q * 7) * band (n + 0.5f * buzz (hz), 760, 0.6f); }
            case xGrowl: { const float w = 0.6f + 0.4f * std::sin (s * 47); return 0.42f * vel * std::sin (3.1416f * u) * w * band (buzz (hz * (1 + 0.25f * std::sin (s * 5.3f)) * (1 + 0.5f * u)) + 0.35f * n, 330 + 420 * u, 0.4f); }
            case xSquelch: { const float f = 260 + 900 * std::abs (std::sin (s * 21)); return 0.55f * vel * std::exp (-s * 8) * band (n + 0.6f * buzz (hz), f, 0.22f); }
            case xPurr: { const float q = std::fmod (s * 25, 1.0f); return 0.30f * vel * std::sin (3.1416f * std::fmod (u * 2, 1.0f)) * std::exp (-q * 5) * band (n + 0.4f, 170, 0.5f); }
            case xRoar: { const float e = std::min (1.0f, s / 0.12f) * std::min (1.0f, (1 - u) * 2.2f); return 0.62f * vel * e * (0.7f + 0.3f * std::sin (s * 190)) * band (buzz (hz * (1.25f - 0.45f * u)) + 0.6f * n, 720 - 380 * u, 0.35f); }
            case xScan: { const float q = std::fmod (s, 0.175f); return q < 0.05f ? 0.13f * vel * std::sin (kTau * hz * (s < 0.35f ? 1.0f : 1.335f) * s) : 0.0f; }
            case xHowl:
            {   // up to the note, along it for a while, wavering, and down again. The mouth closes at the end
                const float up = std::min (1.0f, s / 0.55f), down = std::max (0.0f, (u - 0.72f) / 0.28f), f = hz * (0.62f + 0.38f * std::sin (1.5708f * up)) * (1 - 0.30f * down * down) * (1 + 0.012f * std::sin (s * 31) * up); ph2 += f / sr; if (ph2 >= 1) ph2 -= 1; const float a = kTau * ph2, e = std::min (1.0f, s / 0.18f) * std::min (1.0f, (1 - u) * 3.5f); return 0.30f * vel * e * (std::sin (a) + 0.42f * std::sin (2 * a) + 0.16f * std::sin (3 * a) + 0.10f * band (n, f * 2, 0.3f));
            }
            case xSizzle: { lp += 0.6f * (n - lp); const float w = 0.55f + 0.45f * std::sin (s * 61) * std::sin (s * 23.7f), pop = std::exp (-std::fmod (s * 7 + 0.7f * std::sin (s * 11), 1.0f) * 30); return 0.12f * vel * std::sin (3.1416f * std::sqrt (u)) * (n - lp) * (w + 1.4f * pop); }
            case xShout:
            {   // from the bottom of the throat: a voice with another half as fast underneath, a lot of air, a mouth opening and shutting, and a microphone that can't cope
                const float syl = s * 5.4f, q = syl - std::floor (syl), w = 0.5f + 0.5f * std::sin (std::floor (syl) * 12.9898f + hz), f = hz * (1.35f - 0.35f * u + 0.10f * w), a = buzz (f), rough = 0.62f + 0.38f * std::sin (kTau * f * 0.5f * s) * std::sin (s * 71); const float open = 0.45f + 0.55f * std::sin (3.1416f * std::min (1.0f, q * 1.2f)); lp += 0.55f * (n - lp);
                const float x = band ((a * 0.9f + 0.75f * lp) * rough, 520 + 700 * w * open, 0.55f); return 0.34f * vel * std::min (1.0f, s / 0.02f) * std::min (1.0f, (1 - u) * 6) * tanhFast (3.4f * x * open);
            }
            case xMiaow: { const float f = hz * (1 + 0.38f * std::sin (3.1416f * std::min (1.0f, u * 1.15f)) - 0.12f * u); return 0.34f * vel * std::sin (3.1416f * std::pow (u, 0.7f)) * band (buzz (f) + 0.08f * n, 900 + 1500 * std::sin (3.1416f * u), 0.35f); }
            case xWings: { const float q = std::fmod (s * 13, 1.0f); lp += 0.25f * (n - lp); return 0.30f * vel * env * (1 - u) * std::sin (3.1416f * q) * lp; }
            default: return 0.4f * vel * std::exp (-s * 45) * (std::sin (kTau * 95 * s) + 0.25f * n);
        }
    }
    float tick (float sr)
    {
        if (t >= len) return 0; if (kind >= xBark) { const float s = (float) t / sr, u = (float) t / (float) len; ++t; return more (s, u, h.tick(), sr); } const float s = (float) t / sr, u = (float) t / (float) len; ++t; const float n = h.tick(); float y = 0;
        if (kind == xSlam) { const float w = 0.05f * 44100 / sr; s1 += w * (n - s1); s2 += w * (s1 - s2); return 3.6f * std::exp (-s * 14) * s2 + 0.24f * std::exp (-s * 9) * std::sin (s * kTau * 62); }
        if (kind == xThud) return 0.3f * vel * std::exp (-s * 26) * std::sin (kTau * (s * 90 + 6 * (1 - std::exp (-s * 30)) / 30)); if (kind == xSeeds) { lp += 0.6f * (n - lp); const float q = std::fmod (s * 23 + 0.4f * std::sin (s * 71), 1.0f); return 0.22f * vel * (n - lp) * std::exp (-q * 16) * (1 - u); }
        const float env = std::min (1.0f, s / 0.02f) * std::min (1.0f, (1 - u) * 6);
        if (kind == xMonkey) { const float q = std::fmod (s, 0.19f) / 0.19f, up = s < 0.38f ? 0.0f : 1.0f, f = hz * (up > 0 ? 1.9f - 0.5f * q : 0.85f + 0.5f * q); ph += f / sr; if (ph >= 1) ph -= 1; const float f1 = up > 0 ? 950.0f : 420.0f, f2 = up > 0 ? 1700.0f : 800.0f; for (int k = 1; k <= 8; ++k) { const float x = f * (float) k, a = (x - f1) / 160, b = (x - f2) / 220; y += std::sin (kTau * ph * (float) k) * (1 / (1 + a * a) + 0.5f / (1 + b * b)); } return 0.13f * vel * env * std::sin (3.1416f * std::min (1.0f, q * 1.35f)) * (q < 0.74f ? 1.0f : 0.0f) * (y + 0.2f * n); }
        if (kind == xBird) { const float wob = std::sin (kTau * s * 27) * 0.045f * std::min (1.0f, s * 6) * (1 - u), f = hz * (1 + wob + 0.12f * std::exp (-s * 40)); ph += f / sr; if (ph >= 1) ph -= 1; return 0.12f * vel * env * (std::sin (kTau * ph) + 0.14f * std::sin (2 * kTau * ph)); }
        const float f = hz * (1 + 0.3f * std::sin (kTau * s * 7) + 0.4f * u); ph += f / sr; if (ph >= 1) ph -= 1; lp += 0.3f * (n - lp); return 0.12f * vel * env * (std::sin (kTau * ph) + 0.4f * std::sin (kTau * 3 * ph) + 0.8f * lp);
    }
};

/** A courtyard, or a hall. size and length follow one knob. */
struct Court
{
    static constexpr int kLines = 8; std::array<std::vector<float>, kLines> d; int w[kLines] = {}; float z[kLines] = {}, g[kLines] = {}, damp = 0.4f, sr = 48000, secs = 0, hp = 0; std::vector<float> ap[3], pre; int aw[3] = {}, pw = 0;
    void prepare (float r) { sr = r; constexpr float ms[kLines] = { 23.7f, 29.3f, 33.1f, 38.9f, 44.3f, 51.7f, 58.1f, 66.3f }, am[3] = { 4.7f, 7.9f, 12.1f }; for (int i = 0; i < kLines; ++i) { d[(size_t) i].assign ((size_t) (ms[i] * r / 1000) + 1, 0.0f); w[i] = 0; z[i] = 0; } for (int i = 0; i < 3; ++i) { ap[i].assign ((size_t) (am[i] * r / 1000) + 1, 0.0f); aw[i] = 0; } pre.assign ((size_t) (0.016f * r) + 1, 0.0f); pw = 0; damp = 1 - std::exp (-kTau * 4600 / r); secs = hp = 0; }
    void set (float s) { if (std::abs (s - secs) < 0.02f) return; secs = s; for (int i = 0; i < kLines; ++i) g[i] = std::pow (10.0f, -3 * (float) d[(size_t) i].size() / sr / s); }
    void tick (float x, float& L, float& R)
    {
        std::swap (x, pre[(size_t) pw]); if (++pw == (int) pre.size()) pw = 0; hp += kTau * 120 / sr * (x - hp); x -= hp; for (int i = 0; i < 3; ++i) { auto& a = ap[i]; const float y = a[(size_t) aw[i]], v = x + 0.6f * y; a[(size_t) aw[i]] = v; x = y - 0.6f * v; if (++aw[i] == (int) a.size()) aw[i] = 0; }
        float o[kLines], sum = 0; for (int i = 0; i < kLines; ++i) { z[i] += damp * (d[(size_t) i][(size_t) w[i]] - z[i]); o[i] = z[i] * g[i]; sum += o[i]; } for (int i = 0; i < kLines; ++i) { auto& l = d[(size_t) i]; l[(size_t) w[i]] = x * (i & 1 ? -1.0f : 1.0f) + o[i] - 0.25f * sum + 1e-18f; if (++w[i] == (int) l.size()) w[i] = 0; } L = 0.4f * (o[0] - o[2] + o[4] - o[6]); R = 0.4f * (o[1] - o[3] + o[5] - o[7]);
    }
};

/** The sitar's under-strings. Nobody plucks them: they're tuned to the raga and ring by themselves when the right note goes by. */
struct Under
{
    static constexpr int kStrings = 9; std::vector<float> d[kStrings]; int w[kStrings] = {}; float lp[kStrings] = {}, frac[kStrings] = {}, keep[kStrings] = {}, set_[kStrings] = {}, sr = 48000; int len[kStrings] = {}; bool any = false;
    void prepare (float r) { sr = r; for (int i = 0; i < kStrings; ++i) { d[i].assign ((size_t) (r / 60) + 8, 0.0f); w[i] = 0; lp[i] = 0; set_[i] = 0; len[i] = 0; } any = false; }
    void tune (const float* pitch) { any = pitch[0] > 0; for (int i = 0; i < kStrings; ++i) if (pitch[i] != set_[i]) { set_[i] = pitch[i]; const float f = midiHz (pitch[i]), l = std::clamp (sr / f - 0.6f, 4.0f, (float) d[i].size() - 4); len[i] = (int) l; frac[i] = l - (float) len[i]; keep[i] = std::pow (10.0f, -3 / (4.2f * f)); std::fill (d[i].begin(), d[i].end(), 0.0f); w[i] = 0; } }
    float tick (float x) { if (! any) return 0; float o = 0; for (int i = 0; i < kStrings; ++i) { auto& b = d[i]; const int size = (int) b.size(); int a = w[i] - len[i]; if (a < 0) a += size; const int e = a > 0 ? a - 1 : size - 1; const float y = b[(size_t) a] + frac[i] * (b[(size_t) e] - b[(size_t) a]); lp[i] += 0.62f * (y - lp[i]); b[(size_t) w[i]] = 0.018f * x + lp[i] * keep[i] + 1e-18f; if (++w[i] == size) w[i] = 0; o += i & 1 ? -lp[i] : lp[i]; } return o; }
};

/** A room full of people talking, none of it to be made out. */
struct Murmur
{
    Hiss h; float ph[4] = {}, amp[4] = {}, to[4] = {}, a[4] = {}, b[4] = {}, hz[4] = { 118, 164, 205, 142 }, lp = 0; int wait[4] = {};
    float tick (float level, float sr)
    {
        if (level < 1e-4f) return 0; float o = 0; for (int i = 0; i < 4; ++i) { if (--wait[i] <= 0) { wait[i] = (int) (sr * (0.09f + 0.09f * (h.tick() + 1))); to[i] = std::max (0.0f, h.tick() * 1.3f); hz[i] *= 1 + 0.06f * h.tick(); hz[i] += (120.0f + 32 * (float) i - hz[i]) * 0.2f; } amp[i] += (to[i] - amp[i]) * 45 / sr; ph[i] += hz[i] / sr; if (ph[i] >= 1) ph[i] -= 1; const float f = 380 + 190.0f * (float) i + 260 * to[i], k = kTau * f / sr; a[i] += k * b[i]; b[i] += k * ((2 * ph[i] - 1) * amp[i] + 0.15f * h.tick() * amp[i] - a[i] - 0.45f * b[i]); o += b[i]; } lp += 0.4f * (o - lp); return 0.08f * level * lp;
    }
};

/** Somebody singing. It's the voice from Loulie Jean, one of our other instruments: a little puff of sound for every time the throat opens, shaped by five
    resonances. Here the tune, the slides and the sway come from Line, and the vowel opens as a note gets going and closes as it ends. */
struct Singer
{
    loulie::FofVoice fof; loulie::Biquad hp, lp; loulie::Rng rng; loulie::SmoothRandom drift, jitter, shimmer; Line line; int who = 0, left = 0, age = 0, tick_ = 0, every = 48, n = 0; bool on = false;
    float sr = 48000, f0 = 220, to = 220, amp = 0, ampTo = 0, env = 0, up = 0.01f, down = 0.01f, norm = 1, vel = 0.5f, vowel = 0.1f, aim = 0.5f, secs = 1, pk = 0.01f, ak = 0.01f;
    void prepare (float r, uint32_t seed)
    {
        sr = r; fof.Init (sr); fof.SetGrain (0.016f); fof.SetAttack (0.0018f + 0.0035f * 0.3f); hp.HighPass (1200, 0.707f, sr); lp.LowPass (6000, 0.707f, sr); hp.z1 = hp.z2 = lp.z1 = lp.z2 = 0; every = std::max (1, (int) std::lround (sr / 1000)); const float cr = sr / (float) every; rng.s = seed * 2654435761u + 1u; drift.Init (0.45f, cr, seed * 31u + 1234567u); jitter.Init (0.012f, cr, seed * 37u + 7654321u); shimmer.Init (0.01f, cr, seed * 43u + 5647382u); pk = loulie::Coef (0.003f, sr); ak = loulie::Coef (0.002f, sr); on = false; amp = ampTo = env = 0;
    }
    void start (const Event& e, float s, uint32_t seed) { who = e.who; secs = s; vel = e.vel / 127.0f; line.start (e, s); left = std::max (1, (int) (s * sr)); age = tick_ = 0; n = 0; env = 0; vowel = 0.10f; aim = 0.30f + 0.26f * (float) ((seed >> 11) & 255) / 255; f0 = 0; const float cr = sr / (float) every; up = loulie::Coef (std::min (0.16f, 0.12f * s), cr); down = loulie::Coef (std::min (0.16f, 0.05f + 0.1f * s), cr); on = true; }
    /** On to another note, in the same breath. */
    void pull (const Event& e, float s, uint32_t seed) { line.pull (e, s); left = std::max (1, (int) (s * sr)); age = 0; secs = s; vel += 0.6f * (e.vel / 127.0f - vel); aim = 0.30f + 0.26f * (float) ((seed >> 11) & 255) / 255; }
    void control()
    {
        const float dt = (float) every / sr; const bool singing = left > 0; env += singing ? (1.05f - env) * up : -env * down; env = std::min (env, 1.0f); if (! singing && env < 3e-4f) { on = false; return; }
        const float rest = (float) left / sr, want = singing && rest > 0.5f ? aim : 0.12f; vowel += (want - vowel) * loulie::Coef (want > vowel ? std::min (1.4f, 0.25f * secs) : 0.45f, 1 / dt);
        const float d = drift.Process(), j = jitter.Process(), sh = shimmer.Process(), p = line.step (dt) + 0.07f * d + 0.035f * j, hz = loulie::Clamp (loulie::MidiToHz (p), 40.0f, 0.4f * sr); to = hz; if (f0 <= 0) f0 = hz;
        float F[6], B[6], A[6]; loulie::ComputeFormants (std::clamp (vowel + 0.03f * d, 0.0f, 1.0f), loulie::V_MEZZO, loulie::STYLE_WESTERN, 1.0f, hz, 0.7f * (0.5f + 0.7f * vel), F, B, A); if ((n++ & 3) == 0) { const float w = 1 / std::max (loulie::FormantLevel (hz, F, B, A), 1e-3f); norm = n == 1 ? w : norm + 0.15f * (w - norm); } for (int k = 0; k < 6; ++k) fof.SetFormant (k, F[k], B[k], A[k]);
        ampTo = 0.125f * env * (0.12f + 0.88f * vel * vel) * (1 + 0.035f * sh) * loulie::DbToAmp (4 * (1 - std::abs (2 * vowel - 1)));
    }
    float tick()
    {
        if (--tick_ < 0) { tick_ = every - 1; control(); if (! on) return 0; } if (left > 0) --left; f0 += (to - f0) * pk; amp += (ampTo - amp) * ak; float y = fof.Process (f0, amp * norm); const float b = 1 - fof.Phase(); return y + lp.Process (hp.Process (rng.Next())) * 0.0575f * (0.35f + b * b) * amp * 2.2f;      // and the breath, which comes in puffs as well
    }
};

/** An amplifier and the box its loudspeaker's in. Everything a player does goes through it together, which is what makes two notes growl at each other. */
struct Stack
{
    float hx = 0, hy = 0, px = 0, env = 0, l1 = 0, l2 = 0, l3 = 0, wool = 0, dx = 0, dy = 0, sr = 48000, amount = -1, gain = 1, bias = 0, hk = 0.99f, lk = 0.4f, trim = 1; Peak box, bark, dip; bool tight = false;
    void set (float rate, float drive) { if (rate == sr && std::abs (drive - amount) < 0.004f) return; const bool new_ = amount < 0 || rate != sr; sr = rate; amount = drive; tight = drive > 0.62f; gain = std::exp2 (1 + 7.2f * drive); bias = 0.18f; hk = std::exp (-kTau * (tight ? 230.0f : 65.0f) / sr); lk = 1 - std::exp (-kTau * (tight ? 8200.0f : 4300.0f) / sr); trim = 0.44f / (1 + 0.55f * drive); if (new_) { box.set (sr, 118, 2.2f, 1.0f); dip.set (sr, 850, 0.7f, 1.0f); bark.set (sr, tight ? 2700.0f : 2300.0f, tight ? 0.9f : 1.6f, 1.3f); } }
    float shape (float v) const { v = tanhFast (v + bias) - 0.178f; return tight ? tanhFast (2.6f * v) : v; }
    float tick (float x)
    {
        hy = hk * (hy + x - hx); hx = x; const float in = hy * gain, mid = 0.5f * (in + px); px = in; float y = 0.5f * (shape (mid) + shape (in)); env = std::max (std::abs (hy), env * (1 - 9 / sr)); if (tight) { const float open = std::clamp ((env - 0.0008f) * 700, 0.0f, 1.0f); y *= open; }      // a gate, or it would hiss all night
        dy = 0.9995f * (dy + y - dx); dx = y; l1 += lk * (dy - l1); l2 += lk * (l1 - l2); l3 += lk * (l2 - l3); if (tight) { wool += 0.05f * 48000 / sr * (l3 - wool); return trim * 1.25f * (1.15f * (l3 - 0.40f * wool) + 0.85f * box.tick (l3) + 1.9f * bark.tick (l3) - 0.50f * dip.tick (l3)); } return trim * (l3 + 0.45f * box.tick (l3) + 0.6f * bark.tick (l3));      // the wool is what's under 400 Hz or so, and heavy guitars leave some of that to the bass. The dip's the one a real amplifier put in the middle when this same guitar went through it
    }
};

class Band
{
public:
    float level[kPeople] = { 1, 1, 1, 1 }, out = 1, room = 0.4f, buzz = 0.6f, noises = 0.7f, tape = 0 /* how much comes round again, 0 to 1 */, crowd = 0 /* how many are talking, 0 to 1 */, mains = 0 /* how closely anyone's listening to the light, 0 to 1 */, amp[4] = {} /* how hard each of them drives an amplifier, 0 for none */, sa = 62 /* what the tabla is tuned to */, under[Under::kStrings] = {}; bool split = false; const float* ext[5][2] = {};
    static constexpr float kMains = 100;      // Hz
    /** uses: which packs of recordings this house wants, a bit each. Whatever there's no recording for is worked out instead. */
    void prepare (double rate, uint32_t uses = 0)
    {
        for (int i = 0; i < kPacks; ++i) pcm[i] = (uses >> i) & 1 ? Studio::need (i) : nullptr; for (auto& v : takes) v = Take(); for (auto& h : lastHit) h = 0; for (auto& h : lastNote) h = 0; for (size_t i = 0; i < voice.size(); ++i) voice[i].prepare ((float) rate, 17u + 131u * (uint32_t) i);
        sr = (float) rate; for (auto& a : stack) a = Stack(); for (auto& v : string) v.on = false; for (auto& v : skin) v.on = false; for (auto& v : flute) v = Reed(); pet = Creature(); for (auto& c : extra) c = Creature(); for (auto& v : held) v.on = false; for (auto& v : circuit) v.on = false; echo.prepare (sr); heard = 0; talk = Murmur(); talked = lit = tube = 0; hush = true; court.prepare (sr); low.prepare (sr); for (auto& k : own) for (auto& l : k) l.set (0); for (auto& k : late) for (auto& l : k) l.set (0); lim = 1; count = 0; fresh = true;
        wood[0].set (sr, 205, 5, 1.5f); wood[1].set (sr, 420, 6, 1.0f); wood[2].set (sr, 98, 4, 2.6f); wood[3].set (sr, 196, 5, 2.2f); wood[4].set (sr, 355, 6, 1.3f); belly[0].set (sr, 92, 3, 0.9f); belly[1].set (sr, 176, 4, 0.7f); belly[2].set (sr, 620, 3, 0.8f);
    }
    int latency() const { return total; } int builtInLatency() const { return 0; }
    void setHosted (const int (&h)[5]) { total = 0; for (int i = 0; i < 4; ++i) total = std::max (total, std::min (h[i], Late::kMax)); for (auto& k : own) for (auto& l : k) l.set (total); for (int i = 0; i < 4; ++i) for (auto& l : late[i]) l.set (total - std::min (h[i], Late::kMax)); }
    void on (const Event& e, float perStep)
    {
        const float secs = std::max (0.04f, e.len * perStep / sr); const uint32_t seed = (uint32_t) e.step * 2654435761u + e.note * 7919u + (uint32_t) (e.off * 977) * 40503u; hush = false; if (e.fx && e.ins >= xBark) { Creature* c = &extra[0]; for (auto& v : extra) if (v.t >= v.len) { c = &v; break; } *c = Creature(); c->go (e, secs, sr); return; } if (e.fx && e.ins != iBongo) { pet.go (e, secs, sr); return; }
        if (recorded (e, secs, seed)) return;
        if (e.ins == iSinger) { if (e.slur) for (auto& v : voice) if (v.on && v.left > 0 && v.who == e.who) { v.pull (e, secs, seed); return; } for (auto& v : voice) if (v.on && v.who == e.who) v.left = std::min (v.left, (int) (0.1f * sr)); Singer* s = &voice[0]; for (auto& v : voice) { if (! v.on) { s = &v; break; } if (v.env < s->env) s = &v; } s->start (e, secs, seed); return; }      // one breath at a time
        if (e.ins >= iSwoop && e.ins <= iHaze) { Circuit* s = &circuit[0]; for (auto& v : circuit) { if (! v.on) { s = &v; break; } if ((float) v.age / (float) v.total > (float) s->age / (float) s->total) s = &v; } s->start (e, secs, sr, seed); return; }
        if (e.ins == iWhistle) { flute[0].start (e, secs, sr); flute[0].kind = iBansuri; who[0] = e.who; return; }
        if ((e.ins >= iFiddle && e.ins <= iBoxBass) || (e.ins >= iSine && e.ins <= iGong) || e.ins == iTenor || e.ins == iHarp) { Hold_* s = nullptr; if (e.slur) for (auto& v : held) if (v.on && v.left > 0 && v.who == e.who && v.kind == e.ins) s = &v; if (s == nullptr) { if (e.ins == iFiddle || e.ins == iPipes || e.ins == iTenor) for (auto& v : held) if (v.on && v.who == e.who && v.kind == e.ins && ! e.dull) v.left = std::min (v.left, 1); s = &held[0]; for (auto& v : held) { if (! v.on) { s = &v; break; } if (v.age > s->age) s = &v; } } s->start (e, secs, sr, seed); return; }
        if (e.ins == iBansuri || e.ins == iNay) { flute[e.ins == iNay].start (e, secs, sr); who[e.ins == iNay] = e.who; return; }
        if (e.ins == iTabla || e.ins == iDarbuka || e.ins == iRiq || e.ins == iBodhran || e.ins == iBongo || e.ins == iPrepared || e.ins == iKit || e.ins == iHard) { Skin* s = &skin[0]; for (auto& v : skin) { if (! v.on) { s = &v; break; } if (v.age > s->age) s = &v; } s->start (e, sr, sa, seed); const bool flat = e.note == tTe || e.note == tKe || e.note == tRe; for (auto& v : skin) if (&v != s && v.on && v.group == s->group && v.group > 0 && v.who == e.who) for (auto& f : v.fall) f = std::min (f, std::exp ((flat ? -60.0f : -22.0f) / sr)); return; }    // there's only one skin: a new stroke takes over from the last, and a flat hand stops it
        if (e.slur) { Pluck* had = nullptr; for (auto& v : string) if (v.on && v.ringing && v.who == e.who && v.kind == e.ins && (had == nullptr || v.age < had->age)) had = &v; if (had) { had->line.pull (e, secs); had->left = std::max (1, (int) (secs * sr)); return; } }
        const int courses = e.ins == iQanun || e.ins == iOud || e.ins == iBouzouki || e.ins == iPiano ? 2 : 1; if (e.ins == iSitar || e.ins == iOud || e.ins == iBass || e.ins == iLowGuitar) for (auto& v : string) if (v.on && v.who == e.who && v.kind == e.ins) v.ringing = false;       // one string at a time
        for (int c = 0; c < courses; ++c) { Pluck* s = &string[0]; for (auto& v : string) { if (! v.on) { s = &v; break; } if ((! v.ringing && s->ringing) || (v.ringing == s->ringing && v.age > s->age)) s = &v; } s->start (e, secs, sr, buzz, c ? (e.ins == iQanun ? 3.5f : e.ins == iPiano ? 0.5f : 5.0f) : e.ins == iQanun ? -2.5f : 0.0f, seed + (uint32_t) c * 104729u); if (courses > 1) s->gain *= 0.66f; s->pan = e.ins == iQanun ? (c ? 0.35f : -0.35f) : 0.0f; }
    }
    /** Everyone stops, and the room goes quiet until something is played again. */
    void quiet() { hush = true; for (auto& v : takes) if (v.on) v.stop (0.25f, sr); for (auto& v : voice) v.left = 0; for (auto& v : string) v.ringing = false; for (auto& v : flute) v.left = std::min (v.left, 1); for (auto& v : held) v.left = std::min (v.left, 1); for (auto& v : circuit) if (v.on) v.age = std::max (v.age, v.total - (int) (0.12f * sr)); for (auto& v : skin) for (auto& f : v.fall) f *= std::exp (-14 / sr); }
    /** o[0] is the mix; o[1..4] are the people on their own, before the courtyard. */
    void render (float* const (*o)[2], int n0, int n1, float)
    {
        if (fresh) { fresh = false; for (int i = 0; i < kPeople; ++i) lv[i] = level[i]; og = out; rm = room; }     // nothing to glide from yet
        const float sm = 50 / sr; court.set (0.5f + 2.6f * room); for (int k = 0; k < 4; ++k) if (amp[k] > 0) stack[k].set (sr, amp[k]); low.tune (under); static constexpr float side[4] = { -0.34f, 0.3f, 0.08f, -0.05f };
        for (int i = n0; i < n1; ++i)
        {
            float x[4][2] = {}, sitar = 0, oud = 0, deep = 0, real = 0, tap = 0; int su = 0, ou = 0, du = 2; og += (out - og) * sm; rm += (room - rm) * sm * 0.05f;
            for (auto& v : string) if (v.on) { const float y = v.tick (sr); if (v.kind == iSitar || v.kind == iChikari) { sitar += y; su = v.who; } else if (v.kind == iOud) { oud += y; ou = v.who; } else if (v.kind == iBass) { deep += y; du = v.who; } else { x[v.who][0] += y * (1 - std::max (0.0f, v.pan)); x[v.who][1] += y * (1 + std::min (0.0f, v.pan)); } }
            for (auto& v : takes) if (v.on) { const float y = v.tick (sr); if (v.who >= 4) { tap += y; continue; } if (v.ins == iSitar || v.ins == iChikari) { real += y; su = v.who; } x[v.who][0] += y * (1 - std::max (0.0f, v.pan)); x[v.who][1] += v.yr * (1 + std::min (0.0f, v.pan)); } for (auto& v : voice) if (v.on) { const float y = v.tick(); x[v.who][0] += y; x[v.who][1] += y; }
            { const float r = low.tick (sitar + 0.8f * real), b = 0.8f * sitar + wood[0].tick (sitar) + wood[1].tick (sitar) + 0.5f * r; x[su][0] += b + 0.12f * r; x[su][1] += b - 0.12f * r; const float w = 0.55f * oud + wood[2].tick (oud) + wood[3].tick (oud) + wood[4].tick (oud); x[ou][0] += w; x[ou][1] += w; const float u = 0.8f * deep + belly[0].tick (deep) + belly[1].tick (deep) + belly[2].tick (deep); x[du][0] += u; x[du][1] += u; }
            for (int f = 0; f < 2; ++f) if (flute[f].on) { const float y = flute[f].tick (sr); x[who[f]][0] += y; x[who[f]][1] += y; } for (auto& v : held) if (v.on) { const float y = v.tick (sr); x[v.who][0] += y; x[v.who][1] += y; } for (auto& v : circuit) if (v.on) v.tick (x[v.who][0], x[v.who][1]); float drum = 0; for (auto& v : skin) if (v.on) { const float y = v.tick (sr); if (v.who >= 4) { drum += y; continue; } x[v.who][0] += y * (1 - std::max (0.0f, v.pan)); x[v.who][1] += y * (1 + std::min (0.0f, v.pan)); }
            for (int k = 0; k < 4; ++k) if (amp[k] > 0) { const float y = stack[k].tick (0.5f * (x[k][0] + x[k][1])); x[k][0] = x[k][1] = y; }
            const float d = own[4][0].tick (noises * (pet.tick (sr) + drum + tap + others())); float l = d, r = 0.85f * d, wet = 0.6f * d;
            for (int k = 0; k < 4; ++k) { lv[k] += (level[k] - lv[k]) * sm; for (int c = 0; c < 2; ++c) x[k][c] = ext[k][0] ? late[k][c].tick (ext[k][c][i]) * lv[k] : own[k][c].tick (x[k][c] * lv[k]); l += x[k][0] * (1 - std::max (0.0f, side[k])); r += x[k][1] * (1 + std::min (0.0f, side[k])); wet += (k == 3 ? 0.6f : 1.0f) * 0.5f * (x[k][0] + x[k][1]); }
            float tl = 0, tr = 0; if (tape > 0 || heard > 1e-4f) { heard += (tape - heard) * sm; echo.tick (wet * 1.6f * std::min (1.0f, 2 * heard), 0.30f + 0.52f * heard, tl, tr); wet += 0.45f * (tl + tr) * heard; }
            float a, b; court.tick (wet, a, b); const float in = split ? 0.0f : 1.0f, m = 0.10f + 0.62f * rm; float L = 1.15f * (in * l + m * a + 0.8f * heard * tl), R = 1.15f * (in * r + m * b + 0.8f * heard * tr); const float pk = std::max (std::abs (L), std::abs (R)); lim = std::min (lim + (1 - lim) * 5 / sr, pk * lim > 0.92f ? 0.92f / pk : 1.0f); o[0][0][i] = L * lim * og; o[0][1][i] = R * lim * og;
            for (int k = 0; k < 4; ++k) if (o[k + 1][0]) for (int c = 0; c < 2; ++c) o[k + 1][c][i] = 1.15f * x[k][c] * og;
        }
    }
private:
    /** Plays it from a recording, if there is one. False if it has to be worked out. */
    bool recorded (const Event& e, float secs, uint32_t seed)
    {
        if (e.ins >= iSwoop && e.ins <= iHaze) return false; if (Take::struck (e.ins))
        {
            int k = e.note; if (e.ins == iRiq) k = k == dSlap || k == dKa ? (int) dTek : k == dRoll ? (int) dJingle : k; else if (e.ins == iDarbuka) k = k == dDum || k == dTek || k == dSlap ? k : (int) dKa; else if (e.ins == iBongo) k = k == 36 || k == 38 ? k : 42; if (e.ins == iKit && k == kBrush && e.orn < 0.5f) k = kTap; const Zone* got[8]; const int n = alike (e.ins, k, 0, e.vel, got); if (n == 0) return false;
            int c = (int) ((seed >> 9) % (uint32_t) n); auto& was = lastHit[k & 63]; if (n > 1 && c + 1 == was) c = (c + 1) % n; was = c + 1; Take* s = &takes[0]; for (auto& v : takes) { if (! v.on) { s = &v; break; } if (v.age > s->age) s = &v; } *s = Take(); s->beat (e, got[c], pcm[got[c]->pack], sr, sa, 0.10f * ((float) ((seed >> 13) & 255) / 127.5f - 1)); if (e.ins == iKit) { const float a = (float) ((seed >> 5) & 255) / 255, d = (float) ((seed >> 21) & 255) / 255; s->wait = (int) (sr * (k == kRide || k == kHatFoot ? 0.003f * (a + d) : 0.005f * (a + d))); s->gain *= 0.90f + 0.2f * (float) ((seed >> 17) & 255) / 255; } const bool flat = e.ins == iTabla && (k == tTe || k == tKe || k == tRe);
            if (s->group > 0) for (auto& v : takes) if (&v != s && v.on && v.drum && v.group == s->group && v.who == e.who) v.stop (flat || s->group == 7 ? 0.03f : 0.12f, sr); if (k == kRide || k == kCrash) { Take* old = nullptr; int ringing = 0; if (k == kRide) for (auto& v : takes) if (&v != s && v.on && v.drum && v.z->key == k && v.z->ins == e.ins) { if (v.left > 0) v.down = Take::fall (1.5f, sr); v.left = 0; } /* hitting it again stops some of the ring it had */ for (auto& v : takes) if (v.on && v.drum && v.z->key == k && v.z->ins == e.ins && v.left > 0) { ++ringing; if (old == nullptr || v.age > old->age) old = &v; } if (ringing > 7) old->stop (0.6f, sr); } return true;      // there's only one skin: a new stroke takes over from the last, and a flat hand stops it
        }
        const float note = (float) e.note + e.fine; const Zone* some[8]; const int n = alike (e.ins, -1, note, e.vel, some); if (n == 0) return false; int c_ = (int) ((seed >> 9) % (uint32_t) n); auto& was_ = lastNote[e.ins & 63]; if (n > 1 && c_ + 1 == was_) c_ = (c_ + 1) % n; was_ = c_ + 1; const Zone* q = some[c_]; Take* had = nullptr; for (auto& v : takes) if (v.on && ! v.drum && v.left > 0 && v.who == e.who && v.ins == e.ins && (had == nullptr || v.age < had->age)) had = &v; const bool hold = Take::held (e.ins);
        if (e.slur && had) { if (std::abs (note - had->z->root) < (hold ? 4.5f : 7.5f)) { had->pull (e, secs, sr); return true; } if (hold) { Take* s = spare(); if (s != had) { s->carry (*had, e, q, pcm[q->pack], secs, sr); had->stop (0.05f, sr); return true; } } }
        if (Take::alone (e.ins) && ! (e.ins == iFiddle && e.dull > 0)) for (auto& v : takes) if (v.on && ! v.drum && v.left > 0 && v.who == e.who && v.ins == e.ins) v.stop (hold ? 0.05f : e.ins == iSitar ? 0.5f : 0.12f, sr);
        const int courses = e.ins == iOud || e.ins == iBouzouki || e.ins == iQanun ? 2 : 1; for (int c = 0; c < courses; ++c) { Take* s = spare(); *s = Take(); s->start (e, q, pcm[q->pack], secs, sr, courses == 1 ? 0.0f : e.ins == iQanun ? (c ? 3.5f : -2.5f) : (c ? 5.0f : -1.0f), buzz); if (courses > 1) { s->gain *= 0.66f; if (c) s->pos = 0; else s->pos = e.ins == iQanun ? 0.0f : 0.004f * 44100; s->pan = e.ins == iQanun ? (c ? 0.35f : -0.35f) : 0.0f; } }
        return e.ins != iPrepared && e.ins != iTanpura;      // these two are half recorded and half worked out: the wedge in the string, and the long slow buzz
    }
    /** All the recordings that would do, at the strength nearest to the one that's wanted: strokes on one drum, or takes of one note. */
    int alike (int ins, int key, float note, int vel, const Zone* (&got)[8]) const
    {
        const int f = Take::from (ins); int from = -1; const Zone* best = nullptr; float bd = 1e9f; for (auto& q : kZone) if (q.ins == f && pcm[q.pack] != nullptr && (from < 0 || q.pack == from) && (key < 0 ? q.key < 0 : q.key == key)) { from = q.pack; const float a = key < 0 ? std::abs (q.root - note) : 0.0f; if (a < bd) { bd = a; best = &q; } }
        if (best == nullptr) return 0; int vd = 1000, n = 0; for (int go = 0; go < 2; ++go) for (auto& q : kZone) if (q.ins == f && q.pack == from && q.key == best->key && std::abs (q.root - best->root) < 0.4f) { const int a = q.vel > 0 ? std::abs (q.vel - vel) : 0; if (go == 0) vd = std::min (vd, a); else if (a == vd && n < 8) got[n++] = &q; } return n;
    }
    Take* spare() { Take* s = &takes[0]; for (auto& v : takes) { if (! v.on) return &v; if ((v.left == 0 && s->left > 0) || ((v.left == 0) == (s->left == 0) && v.age > s->age)) s = &v; } return s; }
    std::array<Take, 64> takes; std::array<Singer, 3> voice; int lastNote[64] = {}; const int16_t* pcm[kPacks] = {}; int lastHit[64] = {};
    float others() { float o = 0; for (auto& c : extra) if (c.t < c.len) o += c.tick (sr); const float to = hush ? 0.0f : crowd, glow = hush ? 0.0f : mains, slow = (hush ? 5.0f : 0.6f) / sr; if (to > 0 || talked > 1e-4f) { talked += (to - talked) * slow; o += talk.tick (talked, sr); }
        if (glow > 0 || lit > 1e-4f)
        {   // the ballast of a fluorescent light. Its core tightens twice in every turn of the mains, so on 50 Hz it hums at 100, with a rasp on top
            lit += (glow - lit) * slow; tube += kMains / sr; if (tube >= 1) tube -= 1; const float a = kTau * tube, s = std::sin (a), c = std::cos (a), s2 = 2 * s * c, c2 = 1 - 2 * s * s, s4 = 2 * s2 * c2, c4 = 1 - 2 * s2 * s2; o += 0.085f * lit * (0.5f * s + 0.55f * s2 + 0.22f * (s2 * c + c2 * s) + 0.3f * s4 + 0.12f * (s4 * c2 + c4 * s2) + 0.10f * tanhFast (6 * s4 * s));
        }
        return o; }
    std::array<Stack, 4> stack; std::array<Circuit, 26> circuit; Tape echo; float heard = 0;
    std::array<Hold_, 28> held; std::array<Creature, 7> extra; Murmur talk; float talked = 0, lit = 0, tube = 0; bool hush = true, fresh = true;
    std::array<Pluck, 30> string; std::array<Skin, 14> skin; Reed flute[2]; int who[2] = { 1, 1 }; Creature pet; Court court; Under low; Peak wood[5], belly[3]; Late own[5][2], late[4][2]; float sr = 48000, lv[4] = {}, og = 1, lim = 1, rm = 0.4f; int total = 0; uint32_t count = 0;
};
} // namespace acoustic
