// The sounds. The drums are played by the Och Aye 950 engine and the bass and acid box go through the Durham ladder,
// both exactly as they are in engines/. The pads use a light ladder of their own, because a chord needs eight of them.
#pragma once
#include "house.h"
#include "words.h"
#include "s950/S950.h"
#include "sl/ajh/Ladder.h"
#include <array>
#include <vector>

namespace mp { extern int gLadderQuality; }
namespace dance
{
inline float tanhFast (float x) { x = std::clamp (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float midiHz (float m) { return 440 * std::exp2 ((m - 69) / 12); }

struct Osc
{
    float ph = 0;
    static float blep (float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
    float saw (float dt) { const float v = 2 * ph - 1 - blep (ph, dt); adv (dt); return v; }
    float square (float dt) { float q = ph + 0.5f; if (q >= 1) q -= 1; const float v = (ph < 0.5f ? 1.0f : -1.0f) + blep (ph, dt) - blep (q, dt); adv (dt); return v; }
    float sine (float dt) { const float v = std::sin (ph * 6.2831853f); adv (dt); return v; }
    void adv (float dt) { ph += dt; if (ph >= 1) ph -= 1; }
};

/** Four poles with the feedback solved, run at twice the rate. reso 0..1, singing at about 1. */
struct PadLadder
{
    float sr = 48000, z[4] = {}, last = 0, fb = 0;
    void prepare (float rate) { sr = rate * 2; reset(); }
    void reset() { std::fill (z, z + 4, 0.0f); last = fb = 0; }
    float tick (float x, float G, float k)
    {
        const float g4 = G * G * G * G, S = (((z[0] * G + z[1]) * G + z[2]) * G + z[3]) * (1 - G);
        const float u = tanhFast ((x * (1 + k * 0.35f) - k * S) / (1 + k * g4));
        float v = u; for (auto& s : z) { const float d = (v - s) * G; v = d + s; s = v + d; }
        return v;
    }
    float process (float x, float hz, float reso)
    {
        const float g = std::tan (3.14159265f * std::clamp (hz, 20.0f, sr * 0.22f) / sr), G = g / (1 + g), k = reso * 4.05f;
        const float a = tick (0.5f * (x + last), G, k), b = tick (x, G, k); last = x; return 0.5f * (a + b);
    }
};

/** The drum machine: hits made here, sampled into the S950 (record stage, 12 bits, 16 kHz bandwidth) and played by its engine. */
struct Drums
{
    enum { Kick, Clap, Hat, Open, Tom, Crash, Slam, HardKick, BreakKick, DeepKick, Snare, Rim, Ride, Shake, kSounds };
    struct Zone { const char* name; int note, lo, hi, root, eng; float level; };   // eng: 0 drums, 1 hats (one cuts the other), 2 cymbals
    static constexpr Zone zone[kSounds] = { { "KICK", nKick, 24, 36, 30, 0, 0.92f }, { "CLAP", nClap, 37, 41, 39, 0, 0.5f }, { "HAT", nHat, 24, 60, 42, 1, 0.42f }, { "OPEN HAT", nOpen, 61, 90, 75, 1, 0.38f },
                                            { "TOM", nTom, 57, 93, 69, 0, 0.36f }, { "CRASH", nCrash, 24, 60, 42, 2, 0.3f }, { "DOOR", nSlam, 97, 99, 98, 0, 0.8f }, { "HARD KICK", nKick, 100, 106, 103, 0, 0.95f }, { "BREAK KICK", nKick, 107, 114, 110, 0, 1.0f }, { "DEEP KICK", nKick, 115, 121, 118, 0, 0.9f },
                                            { "SNARE", nSnare, 42, 56, 49, 0, 0.95f }, { "RIM", nRim, 122, 127, 125, 0, 0.4f }, { "RIDE", nRide, 61, 90, 75, 2, 0.26f }, { "SHAKER", nShake, 91, 127, 109, 2, 0.3f } };
    std::vector<s950::Sample> snd; s950::Engine eng, hats, cym;   // the hats have an engine to themselves so that one can cut the other
    std::vector<float> a, b, c;

    Drums()
    {
        static constexpr float kRate = 44100; Rng r; r.seed (950); auto nz = [&r] { return r.f() * 2 - 1; };
        auto make = [this] (int id, float secs, auto fn)
        {
            std::vector<float> x ((size_t) (secs * kRate)); float pk = 1e-6f; for (size_t i = 0; i < x.size(); ++i) { x[i] = fn ((float) i / kRate); pk = std::max (pk, std::abs (x[i])); }
            for (size_t i = 0; i < x.size(); ++i) x[i] *= std::min (1.0f, (float) (x.size() - i) / 200) / pk * 0.25f;
            s950::RecordSettings rs; rs.bandwidth = 16000; int top = 1;
            for (int pass = 0; pass < 2; ++pass) { auto q = s950::recordSample (x.data(), x.size(), kRate, rs, zone[id].name); top = 1; for (auto v : q.data) top = std::max (top, std::abs ((int) v)); rs.recLevelDb = 20 * std::log10 (1950.0 / top); if (pass) { q.pitch = zone[id].root * 16; snd.push_back (std::move (q)); } }
        };
        double ph = 0; make (Kick, 0.45f, [&] (float t) { ph += (46 + 90 * std::exp (-t * 45) + 260 * std::exp (-t * 260)) / kRate; return tanhFast (1.7f * std::exp (-t * 7.5f) * (float) std::sin (ph * 6.283185307)) + 0.25f * nz() * std::exp (-t * 700); });
        float lp = 0, bp = 0; auto band = [&] (float x, float f, float q) { const float w = 2 * std::sin (3.14159265f * f / kRate); lp += w * bp; const float hp = x - lp - q * bp; bp += w * hp; return bp; };
        make (Clap, 0.32f, [&] (float t) { float e = 0; for (float o : { 0.0f, 0.011f, 0.023f }) if (t >= o) e = std::max (e, std::exp (-(t - o) * 190)); if (t > 0.03f) e = std::max (e, 0.75f * std::exp (-(t - 0.03f) * 19)); return e * band (nz(), 1450, 0.7f); });
        float h[2] = {}, xp[2] = {}; Osc m[6]; constexpr float mf[6] = { 2050, 3070, 4150, 4390, 5400, 8100 };
        auto metal = [&] { float x = 0.7f * nz(); for (int i = 0; i < 6; ++i) x += 0.28f * m[i].square (mf[i] / kRate); for (int j = 0; j < 2; ++j) { const float y = 0.5f * (h[j] + x - xp[j]); xp[j] = x; h[j] = y; x = y; } return x; };
        make (Hat, 0.09f, [&] (float t) { return metal() * std::exp (-t * 62); });
        make (Open, 0.42f, [&] (float t) { return metal() * std::exp (-t * 9.5f); });
        ph = 0; make (Tom, 0.24f, [&] (float t) { ph += 110 * (1 + 0.6f * std::exp (-t * 60)) / kRate; return std::exp (-t * 19) * (float) std::sin (ph * 6.283185307); });
        make (Crash, 2.0f, [&] (float t) { return metal() * std::exp (-t * 2.4f); });
        float s1 = 0, s2 = 0; make (Slam, 0.5f, [&] (float t) { s1 += 0.05f * (nz() - s1); s2 += 0.05f * (s1 - s2); return 6 * std::exp (-t * 14) * s2 + 0.35f * std::exp (-t * 9) * std::sin (t * 6.2831853f * 62); });
        ph = 0; make (HardKick, 0.4f, [&] (float t) { ph += (50 + 130 * std::exp (-t * 38) + 500 * std::exp (-t * 300)) / kRate; return tanhFast (5.5f * std::exp (-t * 8) * (float) std::sin (ph * 6.283185307)); });
        lp = bp = 0; ph = 0; make (BreakKick, 0.2f, [&] (float t) { ph += (62 + 60 * std::exp (-t * 55)) / kRate; return tanhFast (1.5f * std::exp (-t * 17) * (float) std::sin (ph * 6.283185307)) + 0.9f * std::exp (-t * 120) * band (nz(), 2600, 1.2f) + 0.05f * std::exp (-t * 22) * nz(); });
        ph = 0; make (DeepKick, 0.8f, [&] (float t) { ph += (43 + 70 * std::exp (-t * 60)) / kRate; return tanhFast (1.3f * std::exp (-t * 4.2f) * (float) std::sin (ph * 6.283185307)); });
        // a small, tight, roomy snare off a funk record rather than anything electronic
        lp = bp = 0; double p1 = 0, p2 = 0; make (Snare, 0.26f, [&] (float t) { p1 += 196 / kRate; p2 += 331 / kRate; const float shell = std::exp (-t * 34) * (0.7f * (float) std::sin (p1 * 6.283185307) + 0.4f * (float) std::sin (p2 * 6.283185307)), n = nz(); return shell + 1.5f * std::exp (-t * 19) * band (n, 3400, 1.3f) + 0.45f * std::exp (-t * 90) * n + 0.12f * std::exp (-t * 9) * lp; });
        lp = bp = 0; make (Rim, 0.05f, [&] (float t) { return std::exp (-t * 150) * (std::sin (t * 6.2831853f * 1710) + 0.6f * std::sin (t * 6.2831853f * 870)) + 0.4f * std::exp (-t * 500) * nz(); });
        make (Ride, 0.7f, [&] (float t) { return 0.8f * metal() * std::exp (-t * 6) + 0.5f * std::exp (-t * 12) * std::sin (t * 6.2831853f * 5230) + 0.3f * std::exp (-t * 9) * std::sin (t * 6.2831853f * 3380); });
        lp = bp = 0; make (Shake, 0.1f, [&] (float t) { return std::min (1.0f, t * 60) * std::exp (-t * 42) * band (nz(), 6200, 0.8f); });
        s950::Program p[3]; for (auto& q : p) q.keygroups.clear();
        for (int i = 0; i < kSounds; ++i) { s950::Keygroup k; k.loKey = zone[i].lo; k.hiKey = zone[i].hi; k.softSample = snd[(size_t) i].name; k.velLoudness = 40; k.velFilter = 0; k.oneShot = true; k.filter = 99; k.amp = { 0, 99, 99, 30 }; k.loudness = 0; p[zone[i].eng].keygroups.push_back (k); }
        s950::EngineOptions o; o.noiseFloor = false; o.clockLeakage = false; o.authenticPitch = false;
        int i = 0; for (auto* e : { &eng, &hats, &cym }) { e->setOptions (o); e->setSamples (snd); e->setProgram (p[i++]); }
    }
    void prepare (double rate, int maxBlock) { a.assign ((size_t) maxBlock, 0); b.assign ((size_t) maxBlock, 0); c = b; eng.prepare (rate, maxBlock); hats.prepare (rate, maxBlock); cym.prepare (rate, maxBlock); }
    int latency() const { return eng.latencySamples(); }
    void hit (int note, float vel, float semis, int kit)
    {
        int s = Tom; for (int i = 0; i < kSounds; ++i) if (zone[i].note == note) { s = i; break; } if (s == Kick && kit > 0) s = HardKick + kit - 1; const auto& z = zone[s]; const bool hat = s == Hat || s == Open;
        const float v = std::clamp (vel, 0.01f, 1.0f) ; auto& e = z.eng == 1 ? hats : z.eng == 2 ? cym : eng; if (hat) hats.choke();
        // level is part of the velocity: the S950's own law is 16 dB over the whole range at this setting
        const float db = 20 * std::log10 (v * z.level); e.noteOn (std::clamp (z.root + (int) std::lround (semis), z.lo, z.hi), std::clamp ((int) std::lround (127 * (1 + db / 16.0f)), 1, 127));
    }
    void stop() { eng.allNotesOff(); hats.allNotesOff(); cym.allNotesOff(); }
    void render (float* out, int n) { cym.process (a.data(), b.data(), n); std::copy (a.data(), a.data() + n, c.data()); eng.process (a.data(), b.data(), n); hats.process (out, b.data(), n); for (int i = 0; i < n; ++i) a[(size_t) i] += c[(size_t) i]; for (int i = 0; i < n; ++i) out[i] = 1.25f * (out[i] + a[(size_t) i]); }
};

/** One voice's worth of Durham ladder. The oscillators run at its internal rate, so they need no oversampling of their own. */
struct DurhamVoice
{
    static constexpr int kChunk = 64;
    sl::ajh::LadderCore core; sl::ajh::Oversampler os; sl::ajh::LoopDelayComp comp; std::vector<double> buf; int N = 4; float rate = 192000, dc = 0, xp = 0, pole = 0.999f; double g = 0.01, k = 0;
    void prepare (double sr)
    {
        N = sl::ajh::qualityFactor (sr, mp::gLadderQuality); rate = (float) sr * (float) N; core.prepare (rate); core.reset(); os.prepare (N, kChunk); os.reset(); comp.prepare (sr, N, sl::ajh::qualityFactor (sr, 2)); buf.assign ((size_t) (kChunk * N), 0); dc = xp = 0; pole = 1 - 6.2831853f * 8 / (float) sr;
    }
    int latency() const { return (int) std::lround (os.getLatencySamples() / 2); }
    void tune (float hz, float reso) { const double l = std::log2 ((double) std::clamp (hz, 25.0f, 14000.0f)); comp.apply (l, reso * comp.at (l).kc, g, k); }
    /** x is about +-1; the drive sets how far that goes into the ladder's curve. */
    double tick (double x, double drive) { return core.tick (x * drive * (1 + 0.3 * k), g, k) / drive; }
    template <typename Fn> void run (float* out, int n, Fn&& one) { for (int i = 0; i < n * N; ++i) buf[(size_t) i] = one (i); os.down (buf.data(), n, out); for (int i = 0; i < n; ++i) { const float x = out[i]; dc = x - xp + pole * dc; xp = x; out[i] = dc; } }   // the matched pair is never quite matched: take off its DC
};

/** The kitchen mic: one word at a time, through an S950 of its own. */
struct Vocals
{
    s950::Sample clip[3][kWords]; s950::Engine eng; s950::Keygroup kg; std::vector<float> spare;
    Vocals()
    {
        std::vector<float> x;
        for (int v = 0; v < 3; ++v) for (int w = 0; w < kWords; ++w)
        {
            const auto c = kClip[v][w]; x.resize ((size_t) c.length); for (int i = 0; i < c.length; ++i) { const int at = c.start + i, q = (int) ((kWordData[at / 8] >> (at % 8 * 8)) & 255) - 128; const float m = (float) std::abs (q) / 127; x[(size_t) i] = (q < 0 ? -1.0f : 1.0f) * (std::exp2 (8 * m) - 1) / 255; }
            auto& s = clip[v][w]; s = s950::digitalTransfer (x.data(), x.size(), 16000, 16000, "VOX"); s.pitch = 60 * 16;
        }
        kg.loKey = 24; kg.hiKey = 127; kg.velLoudness = 30; kg.velFilter = 0; kg.oneShot = true; kg.filter = 99; kg.amp = { 0, 99, 99, 20 }; s950::EngineOptions o; o.noiseFloor = false; o.clockLeakage = false; o.authenticPitch = false; eng.setOptions (o);
    }
    void prepare (double rate, int maxBlock) { spare.assign ((size_t) maxBlock, 0); eng.prepare (rate, maxBlock); }
    void say (int voice, int word, float vel, float semis) { const auto& s = clip[std::clamp (voice, 0, 2)][std::clamp (word, 0, kWords - 1)]; s950::Engine::Region r; r.start = s.start; r.end = s.end; eng.playSample (&s, kg, r, 60 + (int) std::lround (semis), std::clamp ((int) (vel * 127), 1, 127)); }
    void stop() { eng.choke(); }
    void render (float* out, int n) { eng.process (out, spare.data(), n); }
};

struct Bass
{
    float note = 33, amp = 0, vel = 0, env = 0, cut = 300, lfo = 0, lph = 0; int left = 0, patch = bRound; Osc a, b; DurhamVoice f;
    void prepare (double r) { f.prepare (r); amp = 0; left = 0; }
    void on (const Event& e, float samples, float perStep) { note = e.note + e.bend; vel = e.vel / 127.0f; cut = e.cut; env = 1; patch = e.patch; lfo = e.lfo / (perStep * (float) f.N); lph = 0; left = std::max (1, (int) (samples * (float) f.N)); }
    void render (float* out, int n)
    {
        const float r = f.rate, dt = midiHz (note) / r, up = 1 - std::exp (-900 / r), down = 1 - std::exp (-(patch == bSub ? 60.0f : 220.0f) / r), fall = std::exp (-11 / r); const int kind = patch;
        f.run (out, n, [&] (int i)
        {
            const float t = left > 0 ? vel : 0; if (left > 0) --left; amp += (t - amp) * (t > amp ? up : down); env *= fall; if (kind == bWobble) { lph += lfo; if (lph >= 1) lph -= 1; }
            if ((i & 7) == 0) { if (kind == bWobble) f.tune (cut * std::exp2 (4.2f * (0.5f - 0.5f * std::cos (lph * 6.2831853f))), 0.62f); else f.tune (cut * (kind == bSub ? 1.0f : 1 + (kind == bReese ? 0.8f : 2.6f) * env), kind == bReese ? 0.25f : 0.35f); }
            if (kind == bSub) return 0.4 * tanhFast (1.5f * amp * a.sine (dt));
            if (kind == bRound) return 0.85 * tanhFast (1.9f * amp * (float) f.tick (0.55f * a.saw (dt) + 0.55f * b.sine (dt), 0.9));
            return (kind == bWobble ? 0.62 : 0.5) * tanhFast (2.0f * amp * (float) f.tick (0.5f * a.saw (dt * 0.9935f) + 0.5f * b.saw (dt * 1.0065f), kind == bWobble ? 1.3 : 1.0));   // two saws pulling against each other
        });
    }
};

struct Pads
{
    struct Chord { int n = 0, left = 0; bool stab = false; float note[6] = {}, bend = 0, amp = 0, env = 0, cut = 800; Osc o[6][2]; PadLadder l, r; uint32_t age = 0; float slide = 0; };
    std::array<Chord, 4> c; float sr = 48000; uint32_t clock = 0; int cur = 0;
    void prepare (float x) { sr = x; for (auto& q : c) { q.l.prepare (x); q.r.prepare (x); q.amp = 0; q.left = 0; } }
    void on (const Event& e, float samples)
    {
        if (e.first)
        {
            for (auto& q : c) if (! q.stab) q.left = 0;
            cur = 0; for (int i = 1; i < 4; ++i) if (c[(size_t) i].amp < c[(size_t) cur].amp) cur = i;
            auto& q = c[(size_t) cur]; q.n = 0; q.left = std::max (1, (int) samples); q.stab = e.stab; q.cut = e.cut; q.env = 1; q.bend = e.bend; q.slide = 0; q.age = ++clock; if (e.stab) q.amp = 0;
        }
        auto& q = c[(size_t) cur]; if (q.n < 6) { const int i = q.n++; q.note[i] = e.note; q.o[i][0].ph = 0.13f * (float) i; q.o[i][1].ph = 0.37f + 0.11f * (float) i; }
    }
    void off() { for (auto& q : c) q.left = 0; }
    void tick (float& L, float& R)
    {
        L = R = 0;
        for (auto& q : c)
        {
            if (q.left > 0) --q.left; else if (q.amp < 1e-4f) { q.amp = 0; continue; }
            const float t = q.left > 0 ? 1.0f : 0.0f, rate = q.stab ? (t > 0 ? 500.0f : 14.0f) : (t > 0 ? 4.0f : 3.0f); q.amp += (t - q.amp) * rate / sr; q.env *= 1 - 5.5f / sr; q.slide += (1 - q.slide) * 3 / sr;
            const float hz = q.stab ? q.cut * (0.35f + 1.5f * q.env) : q.cut * (0.55f + 0.45f * q.amp); float l = 0, r = 0;
            for (int i = 0; i < q.n; ++i) { const float w = midiHz (q.note[i] + q.bend * q.slide) / sr, d = 0.0035f + 0.0006f * (float) i; l += q.o[i][0].saw (w * (1 - d)); r += q.o[i][1].saw (w * (1 + d)); }
            const float g = (q.stab ? 0.55f : 0.36f) / std::sqrt ((float) std::max (1, q.n)), a = q.l.process ((0.8f * l + 0.2f * r) * g, hz, q.stab ? 0.35f : 0.12f), b = q.r.process ((0.8f * r + 0.2f * l) * g, hz, q.stab ? 0.35f : 0.12f);
            L += a * q.amp; R += b * q.amp;
        }
    }
};

struct Acid
{
    float note = 45, target = 45, amp = 0, vel = 0, env = 0, dec = 8, cut = 300, reso = 0.7f, accent = 0; int left = 0; bool square = false, sliding = false; Osc o; DurhamVoice f;
    void prepare (double r) { f.prepare (r); amp = 0; left = 0; }
    void on (const Event& e, float samples)
    {
        target = e.note; if (! (sliding && left > 0)) { note = target; env = 1; } vel = e.accent ? 1.0f : 0.66f; cut = e.cut; reso = e.reso; dec = e.accent ? 16.0f : e.decay; if (e.accent) accent = 1; square = e.square; sliding = e.slide; left = std::max (1, (int) (samples * (float) f.N));
    }
    void render (float* out, int n)
    {
        const float r = f.rate, up = 1 - std::exp (-900 / r), down = 1 - std::exp (-220 / r), fall = std::exp (-dec / r), afall = std::exp (-9 / r), gl = 1 - std::exp (-55 * 8 / r); float dt = midiHz (note) / r;
        f.run (out, n, [&] (int i)
        {
            const float t = left > 0 ? vel : 0; if (left > 0) --left; else sliding = false; amp += (t - amp) * (t > amp ? up : down); env *= fall; accent *= afall;
            if ((i & 7) == 0) { note += (target - note) * gl; dt = midiHz (note) / r; f.tune (cut * (1 + (2.4f + 2.2f * accent) * env), std::min (1.05f, reso + 0.06f * accent)); }
            return 0.4 * tanhFast (2.6f * amp * (float) f.tick (square ? 0.42f * o.square (dt) : 0.6f * o.saw (dt), 0.8));
        });
    }
};

struct Delay
{
    std::vector<float> b; size_t w = 0; float sr = 48000, len = 10000, hp = 0, lp = 0;
    void prepare (float r) { sr = r; b.assign ((size_t) (r * 2) + 8, 0); w = 0; hp = lp = 0; }
    float tick (float x, float want)
    {
        len += (want - len) * 0.0004f; float p = (float) w - std::min (len, (float) b.size() - 4); if (p < 0) p += (float) b.size(); const auto i = (size_t) p % b.size(); const float fr = p - std::floor (p);
        float y = b[i] + fr * (b[(i + 1) % b.size()] - b[i]); lp += (1 - std::exp (-6.2831853f * 2600 / sr)) * (y - lp); hp += (6.2831853f * 320 / sr) * (lp - hp); y = lp - hp; b[w] = tanhFast (x + 0.5f * y); w = (w + 1) % b.size(); return y;
    }
};
struct Reverb
{
    std::array<std::vector<float>, 8> d; std::array<size_t, 8> w {}; std::array<float, 8> z {}, g {}; float damp = 0.4f;
    void prepare (float sr)
    {
        constexpr float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
        for (size_t i = 0; i < 8; ++i) { d[i].assign ((size_t) (ms[i] * sr / 1000), 0); w[i] = 0; z[i] = 0; g[i] = std::pow (10.0f, -3 * ms[i] / 1000 / 2.3f); } damp = 1 - std::exp (-6.2831853f * 4200 / sr);
    }
    void tick (float x, float& L, float& R)
    {
        std::array<float, 8> o; float sum = 0; for (size_t i = 0; i < 8; ++i) { z[i] += damp * (d[i][w[i]] - z[i]); o[i] = z[i] * g[i]; sum += o[i]; }
        for (size_t i = 0; i < 8; ++i) { d[i][w[i]] = x * (i & 1 ? -1.0f : 1.0f) + o[i] - 0.25f * sum + 1e-18f; w[i] = (w[i] + 1) % d[i].size(); }
        L = 0.4f * (o[0] - o[2] + o[4] - o[6]); R = 0.4f * (o[1] - o[3] + o[5] - o[7]);
    }
};

class Band
{
public:
    Drums drums; Vocals vocals; Bass bass; Pads pads; Acid acid; Delay delay; Reverb verb;
    float level[kParts] = { 1, 1, 1, 1, 1 }, out = 1, space = 1, punch = 1;   // space and punch follow the genre: echo and reverb, and how loud the drums sit
    bool split = false;
    const float* ext[kParts][2] = {};                             // a hosted instrument's output for this block, in place of the built-in sound

    void prepare (double rate)
    {
        sr = (float) rate; drums.prepare (rate, kChunk); vocals.prepare (rate, kChunk); bass.prepare (rate); acid.prepare (rate); pads.prepare (sr); delay.prepare (sr); verb.prepare (sr); duckNow = lim = 1; kick = env = 0; for (int i = 0; i < kParts; ++i) lv[i] = level[i]; og = out; sp = space; pu = punch;
        lat = std::max ({ drums.latency(), bass.f.latency(), vocals.eng.latencySamples() }); line[0].set (lat - drums.latency()); line[1].set (lat - bass.f.latency()); line[2].set (lat); line[3].set (lat); line[4].set (lat - bass.f.latency()); line[5].set (lat - vocals.eng.latencySamples());
        for (int i = 0; i < 6; ++i) own[i] = line[i].n; const int none[kParts] = {}; total = -1; setHosted (none);
    }
    int latency() const { return total; }
    static int latencyWith (int builtIn, const int (&h)[kParts]) { int t = builtIn; for (int x : h) t = std::max (t, std::min (x, Line::kMax)); return t; }
    int builtInLatency() const { return lat; }
    /** Hosted instruments can be late. Everything else waits for the slowest. */
    void setHosted (const int (&h)[kParts])
    {
        const int t = latencyWith (lat, h); if (t != total) { total = t; for (int i = 0; i < 6; ++i) line[i].set (own[i] + t - lat); duckLine.set (t, 1); }
        for (int k = 0; k < kParts; ++k) for (auto& l : extLine[k]) if (l.n != t - std::min (h[k], Line::kMax)) l.set (t - std::min (h[k], Line::kMax));
    }
    void duckOnly (const Event& e) { if (e.who == Morag && e.note == nKick) kick = std::max (kick, e.duck * e.vel / 127.0f); }
    void on (const Event& e, float samplesPerStep)
    {
        const float len = e.len * samplesPerStep;
        if (e.who == Morag) { drums.hit (e.note, e.vel / 127.0f, e.bend, e.kit); if (e.note == nKick) kick = std::max (kick, e.duck * e.vel / 127.0f); }
        else if (e.who == Mic) vocals.say (e.patch, e.note, e.vel / 127.0f, e.bend); else if (e.who == Eck) bass.on (e, len, samplesPerStep); else if (e.who == Isla) pads.on (e, len); else acid.on (e, len);
    }
    void quiet() { drums.stop(); vocals.stop(); bass.left = acid.left = 0; acid.sliding = false; pads.off(); }
    /** out[0] is the mix; out[1..5] are the people and the mic on their own, before the shared effects. */
    void render (float* const (*o)[2], int n0, int n1, float samplesPerStep)
    {
        const float rel = 1 / (0.09f * sr), want = std::min (samplesPerStep * 3, sr * 1.9f), sm = 60 / sr;
        for (int i = n0; i < n1; ++i)
        {
            const int c = (i - n0) % kChunk; if (c == 0) { const int m = std::min (kChunk, n1 - i); if (! ext[0][0]) drums.render (bd, m); if (! ext[1][0]) bass.render (bb, m); if (! ext[3][0]) acid.render (ba, m); if (! ext[4][0]) vocals.render (bv, m); }
            for (int k = 0; k < kParts; ++k) lv[k] += (level[k] - lv[k]) * sm;
            og += (out - og) * sm; sp += (space - sp) * sm * 0.05f; pu += (punch - pu) * sm * 0.05f;
            kick *= 1 - rel; duckNow += (1 - kick - duckNow) * 0.02f; const float duck = duckLine.tick (duckNow);
            float s[kParts][2]; s[0][0] = s[0][1] = ext[0][0] ? 0.0f : line[0].tick (bd[c]) * lv[0] * pu; s[1][0] = s[1][1] = ext[1][0] ? 0.0f : line[1].tick (bb[c]) * lv[1]; s[3][0] = s[3][1] = ext[3][0] ? 0.0f : line[4].tick (ba[c]) * lv[3]; s[4][0] = s[4][1] = ext[4][0] ? 0.0f : line[5].tick (bv[c]) * lv[4] * 1.5f;
            if (! ext[2][0]) { pads.tick (s[2][0], s[2][1]); s[2][0] = line[2].tick (s[2][0]) * lv[2]; s[2][1] = line[3].tick (s[2][1]) * lv[2]; }
            for (int k = 0; k < kParts; ++k) if (ext[k][0]) for (int ch = 0; ch < 2; ++ch) s[k][ch] = extLine[k][ch].tick (ext[k][ch][i]) * lv[k];
            auto mid = [&s] (int k) { return 0.5f * (s[k][0] + s[k][1]); };
            const float d = mid (0), a = mid (3), v = mid (4), pm = mid (2), dl = delay.tick (sp * (0.34f * pm + 0.3f * a) + 0.42f * v, want); float rl, rr; verb.tick (0.035f * d + sp * (0.4f * pm + 0.12f * a) + 0.3f * v + 0.25f * dl, rl, rr);
            const float in = split ? 0.0f : 1.0f; float L = duck * (in * (s[1][0] + s[2][0] + s[3][0]) + rl + 0.7f * dl) + in * (s[0][0] + s[4][0]), R = duck * (in * (s[1][1] + s[2][1] + s[3][1]) + rr + 1.1f * dl) + in * (s[0][1] + s[4][1]);
            const float pk = std::max (std::abs (L), std::abs (R)); env += (pk - env) * (pk > env ? 90 / sr : 7 / sr); const float need = env > 0.32f ? std::pow (0.32f / env, 0.55f) : 1.0f; L *= need * 1.25f; R *= need * 1.25f;
            const float p2 = std::max (std::abs (L), std::abs (R)); lim = std::min (lim + (1 - lim) * 9 / sr, p2 > 0.92f ? 0.92f / p2 : 1.0f); L *= lim * og; R *= lim * og;
            o[0][0][i] = L; o[0][1][i] = R;
                        for (int k = 0; k < kParts; ++k) if (o[k + 1][0] != nullptr) { const float g = og * (k == Morag || k == Mic ? 1.0f : duck); o[k + 1][0][i] = s[k][0] * g; o[k + 1][1][i] = s[k][1] * g; }
        }
    }
private:
    static constexpr int kChunk = DurhamVoice::kChunk;
    struct Line { static constexpr int kSize = 32768, kMax = kSize - 1; std::vector<float> b = std::vector<float> ((size_t) kSize, 0.0f); int n = 0, w = 0; void set (int d, float fill = 0) { n = std::clamp (d, 0, kMax); std::fill (b.begin(), b.end(), fill); } float tick (float x) { b[(size_t) w] = x; const float y = b[(size_t) ((w - n) & kMax)]; w = (w + 1) & kMax; return y; } };
    Line line[6], extLine[kParts][2], duckLine; int own[6] = {}, total = 0;
    float bd[kChunk], bb[kChunk], ba[kChunk], bv[kChunk]; int lat = 0;
    float sr = 48000, duckNow = 1, kick = 0, env = 0, lim = 1, lv[kParts] = {}, og = 1, sp = 1, pu = 1;
};
} // namespace dance
