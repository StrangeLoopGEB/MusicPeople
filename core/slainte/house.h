// The Slàinte house: Nuala (fiddle), Declan (uilleann pipes and whistle), Maeve (button accordion) and Colm (bodhrán and bouzouki), having a session.
// There's a bar where the television used to be, whoever happens to drop in, a sheepdog called Fly, and a pot on the stove that nobody is watching.
//
// A set is two or three tunes of the same kind, run together. A tune has two parts, each played twice, and goes round two or three times. One of them
// starts it, the others come in as they place it, and they all play the same tune with their own cuts and rolls.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/guests.h"
#include "tunes.h"

namespace slainte
{
using namespace acoustic;
enum { Nuala, Declan, Maeve, Colm };
inline constexpr Cast kCast[kPeople] = { { "Nuala", "Fiddle", "the fiddle", r0, 92, 0.45f, 0.45f, 1.2f }, { "Declan", "Pipes and whistle", "the pipes", r1, 300, 0.4f, 0.35f, 1.1f }, { "Maeve", "Accordion", "the accordion", r2, 92, 0.3f, 0.4f, 1.25f }, { "Colm", "Bodhran and bouzouki", "the bodhran", r3, 312, 0.3f, 0.6f, 1.0f } };

/** A part of a tune, read from its ABC. Times are in eighths, p is a MIDI note. */
struct Part { struct Note { float at, len; int8_t p; }; Note t[72]; int n = 0; float len = 0; };
inline Part readPart (const char* s, int sharps)
{
    Part o; static constexpr int step[7] = { 9, 11, 0, 2, 4, 5, 7 }; while (*s && o.n < 72)
    {
        const char c = *s++; const bool low = c >= 'A' && c <= 'G', high = c >= 'a' && c <= 'g'; if (! low && ! high) continue; const int i = low ? c - 'A' : c - 'a'; int p = (low ? 60 : 72) + step[i]; if ((i == 5 && sharps > 0) || (i == 2 && sharps > 1)) ++p; while (*s == ',') { p -= 12; ++s; } float d = 0; while (*s >= '0' && *s <= '9') d = d * 10 + (float) (*s++ - '0'); if (d == 0) d = 1; o.t[o.n++] = { o.len, d, (int8_t) p }; o.len += d;
    }
    return o;
}
struct Book { Part part[kTunes][2]; Book() { for (int i = 0; i < kTunes; ++i) for (int j = 0; j < 2; ++j) part[i][j] = readPart (kTune[i].part[j], kTune[i].sharps); } };
inline const Book& book() { static const Book b; return b; }
/** Sixteenths to an eighth of the tune. A bar of a jig, a reel or a polka is half a bar of the DAW's, so feet tap in time. */
inline constexpr float kPace[5] = { 4.0f / 3, 1, 2, 1, 4 };
inline constexpr const char* const kKind[5] = { "jig", "reel", "polka", "hornpipe", "slow air" };

enum DogAct { fSit = 60, fHerd, fHowl, fSausage, fTail, fLick, fDoor, fStick, fPint, fFire, fPaw, fDogs };
/** One pint at a time, and it can't be hurried. */
enum PintIs { pNo, pDrawing, pSettling, pTopping, pReady };
struct Pint { int state = pNo, since = 0, until = 1, taker = -1 /* one of the four, or 10 + a visitor */, drawn = 0, taken = 0; };
inline constexpr float kPintX = 345, kTakeX = 333, kTapX = 365, kIdleX = 378;
enum Lines { lPint = 90, lIn = 100, lOut, lDance, lAsleep, lAwake, lPot = 110, lSee, lFixed, lSmoke, lTune = 120, lSet, lDog = 130 };

class House : public Company<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pSlainte | 1u << pViolin;      // the recordings it plays
    static constexpr int kNames = 12; static float seat (int i) { constexpr float x[kGuests] = { 316, 302, 288, 274, 260, 246, 330, 281 }; return x[i % kGuests]; }
    int set[3] = {}, tunes = 1, at = 0, pass = 0, passes = 2, half = 0 /* 0 to 3: AABB */, partAt = 0, partLen = 64, starter = Nuala, paused = 0 /* until this bar */, claim = 0, soloist = -1, soloFor = 0, tunesPlayed = 0, ended = -1, shift = 0, keyRule = -1, fixedAt = -1; bool in[4] = {}, piping = false, picking = false /* Colm has the bouzouki */; Pot pot; float potRate = 0.03f; Body dog; Rng tap; Pint pint; Guest barman; int glass[kPeople] = {} /* whoever of the four has a pint: until this bar */; int dogUntil = 2, dogNext = 3, dogSince = 0, dogMark = -1, cheers = 0; bool dogHas = false;

    static const Cast* cast() { return kCast; } static bool carries (int i) { return i != Colm; } static bool solos (int) { return true; }
    const Tune& now() const { return kTune[set[at]]; } int kind() const { return now().kind; } bool playing() const { return paused == 0; } float baseNote() const { return 62.0f + (float) shift; }
    float push() const { static constexpr float to[5] = { 1, 1, 1.06f, 0.8f, 1.12f }; return playing() ? to[kind()] : 1; } int nowKey() const { return ((now().home + shift) % 12 + 12) % 12; }

    // ---------------------------------------------------------------- the session
    void begin (const Rules& k) { (void) book(); door.seed (paws.next()); tap.seed (door.s ^ 0xBA2ull); barman.name = 0; barman.x = kIdleX; barman.f = 1; barman.at = rLounge; barman.act = gStand; potRate = 1.0f / (float) door.i (22, 44); dog.x = 128; dog.act = fFire; dog.at = rKitchen; start (k); }
    void start (const Rules& k)
    {
        auto& g = rng; paused = 0; at = pass = half = 0; int kd = k.beat > 0 ? k.beat - 1 : -1; if (kd < 0) { const float x = g.f(); kd = x < 0.38f ? tJig : x < 0.76f ? tReel : x < 0.86f ? tPolka : x < 0.92f ? tHornpipe : tAir; } int pool[kTunes], c = 0; for (int i = 0; i < kTunes; ++i) if (kTune[i].kind == kd) pool[c++] = i; for (int i = c - 1; i > 0; --i) std::swap (pool[i], pool[g.i (0, i)]); const int last = set[0];
        tunes = std::min (c, k.form == 0 ? 3 : k.form == 1 ? 2 : 1); if (kd == tAir) tunes = 1; for (int i = 0; i < tunes; ++i) set[i] = pool[i]; if (c > tunes && set[0] == last && tunesPlayed) std::swap (set[0], pool[tunes]), set[0] = pool[tunes]; if (k.piece > 0) { const int w = std::clamp (k.piece - 1, 0, kTunes - 1); if (kTune[w].kind != kd) { tunes = 1; } for (int i = 1; i < tunes; ++i) if (set[i] == w) set[i] = set[0]; set[0] = w; }
        passes = 1 + (int) std::lround (3 * k.patience / 100); if (kTune[set[0]].kind == tAir) passes = std::max (1, passes - 1); int from[3], m = 0; for (int i = 0; i < 3; ++i) if (able (i)) from[m++] = i; starter = m ? from[g.i (0, m - 1)] : 0; if (kind() == tAir && able (Declan)) starter = Declan; for (int i = 0; i < 4; ++i) in[i] = i == starter; mem.fav[starter] = set[0]; note (lSet, starter, kind()); tuneUp (k); partAt = n; round (k);
    }
    void tuneUp (const Rules& k)
    {
        if (keyRule != k.key) { keyRule = k.key; wantKey = -1; } const int usual = kind() == tAir ? 2 : now().home, want = wantKey >= 0 ? wantKey : k.key > 11 ? usual : k.key; shift = ((want - now().home) % 12 + 12) % 12; if (shift > 6) shift -= 12; tonic = want; piping = rng.chance (kind() == tAir ? 0.6f : 0.5f); picking = kind() == tAir || kind() == tHornpipe || (kind() == tReel && rng.chance (0.2f)); note (lTune, set[at], 0); ++tunesPlayed;
    }
    void next (const Rules& k)
    {
        if (++half > 3 || (kind() == tAir && half > 1)) { half = 0; ++pass; if (pass >= passes && k.form < 2) { pass = 0; if (++at >= tunes) { at = tunes - 1; finish (k); return; } tuneUp (k); speak (p[starter], sYes); } }
        partAt = n; round (k);
    }
    /** Everyone lands on the last note, more or less together, and there's a bit of a cheer. */
    void finish (const Rules&)
    {
        auto& g = rng; ended = n; paused = bar() + g.i (2, 4); const float home = (float) (((now().home - 2) % 12 + 12) % 12) + (now().home < 2 ? -12.0f : 0.0f); for (int i = 0; i < 3; ++i) { p[i].clear(); if (able (i) && in[i]) { Tone t; t.at = n; t.off = g.in (0, 0.25f); t.len = 9; t.p = home; t.v = 0.8f; t.ins = (uint8_t) tool (i); t.how = mVibrato; t.orn = 0.5f; p[i].push (t); } } p[Colm].clear(); cheers = company() > 1 ? 2 : 0; for (auto& r : p) if (r.act != aArgue && r.act != aWalk && g.chance (0.4f)) speak (r, sBravo, 20);
    }
    void decide (int) { claim = 1; } void hurry (bool on) { if (! on && passes > 1) --passes; } void solo (Person& r) { note (dSolo, r.id, 0); soloist = r.id; soloFor = 2; } void settleIn (Person& r) { r.last = 0; in[r.id] = false; }
    bool mayLeave (int i) const { return ! (playing() && i == starter && pass == 0 && half == 0); }
    int tool (int i) const { return i == Nuala ? iFiddle : i == Declan ? (piping ? iPipes : iWhistle) : i == Maeve ? iBox : iBouzouki; }
    void music (const Rules& k, Events& out)
    {
        ornNow = k.orn / 55; lilt = k.loose / 100; const bool edge = playing() && n - partAt >= partLen; if (claim && (edge || ! playing())) { claim = 0; start (k); } else if (! playing()) { if ((n & 15) == 0 && bar() >= paused) start (k); } else if (edge) next (k);
        if (cheers && (n & 7) == 3) { --cheers; noise (out, xCheer, 0.35f + 0.08f * (float) inLounge(), 1, 62); } drum (k, out); for (int i : { (int) Nuala, (int) Declan, (int) Maeve, (int) Colm }) queue (p[i], baseNote() + (i == Declan && ! piping ? 12.0f : 0.0f), out);
    }

    /** Where in time an eighth falls. Jigs lean on the first of each three, hornpipes on the first of each two. */
    float when (float e) const
    {
        const int kd = kind(); if (kd == tPolka || kd == tAir) return e * kPace[kd]; const float G = kd == tJig ? 3.0f : 2.0f, base = std::floor (e / G + 1e-4f) * G, r = e - base; float x; if (kd == tJig) { const float a = 1 + 0.24f * lilt, b = 2 + 0.12f * lilt; x = r < 1 ? r * a : r < 2 ? a + (r - 1) * (b - a) : b + (r - 2) * (3 - b); } else { const float a = 1 + (kd == tHornpipe ? 0.16f + 0.3f * lilt : 0.14f * lilt); x = r < 1 ? r * a : a + (r - 1) * (2 - a); } return (base + x) * kPace[kd];
    }
    const Part& part() const { return book().part[set[at]][kind() == tAir ? half & 1 : half / 2]; }
    /** The plainest chord that suits half a bar: home, or one of its two neighbours. */
    void chord (float from, float to, int& root, bool& minor) const
    {
        const auto& q = part(); const int h = now().home; const int roots[4] = { h, h + (now().minor ? 10 : 5), h + (now().minor ? 7 : 7), h + (now().minor ? 3 : 9) }; const bool mins[4] = { now().minor, false, now().minor, ! now().minor }; float best = -1; int b = 0; for (int c = 0; c < 4; ++c) { float s = c == 0 ? 0.35f : c == 3 ? -0.5f : 0.0f; for (int i = 0; i < q.n; ++i) { const auto& a = q.t[i]; const float o = std::min (to, a.at + a.len) - std::max (from, a.at); if (o <= 0) continue; const int d = ((a.p - roots[c]) % 12 + 12) % 12; if (d == 0 || d == 7 || d == (mins[c] ? 3 : 4)) s += o * (a.at <= from + 0.01f ? 1.5f : 1.0f); } if (s > best) { best = s; b = c; } } root = ((roots[b] % 12) + 12) % 12; minor = mins[b];
    }
    static void put_ (Person& r, float t, float len, float p_, float v, int ins, bool slur = false) { Tone x; x.at = (int32_t) std::floor (t); x.off = t - (float) x.at; x.len = len; x.p = p_; x.v = v; x.ins = (uint8_t) ins; x.slur = slur; r.push (x); }
    static void sort (Person& r) { if (! r.nq) return; const int z = r.q[0].at; auto key = [z] (const Tone& t) { return (float) (t.at - z) + t.off; }; for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; const float a = key (x); int j = i; while (j > 0 && key (r.q[j - 1]) > a + 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }
    void round (const Rules&)
    {
        auto& g = rng; const auto& q = part(); partLen = (int) std::lround (q.len * kPace[kind()]); if (soloFor > 0 && --soloFor == 0) soloist = -1; if (! able (starter)) for (int i = 0; i < 3; ++i) if (able (i)) starter = i; in[starter] = true; const bool first = at == 0 && pass == 0 && half == 0;
        for (int i = 0; i < 4; ++i) { if (! first && able (i) && ! in[i] && (g.chance (0.7f) || pass > 0)) in[i] = true; if (! able (i)) in[i] = false; p[i].clear(); } for (int i = 0; i < 3; ++i) if (in[i] && (soloist < 0 || soloist == i || soloist == Colm || ! able (soloist))) lay (p[i], q);
        if (in[Declan] && piping && (soloist < 0 || soloist == Declan)) for (float d : { -24.0f, -12.0f }) put_ (p[Declan], (float) partAt, (float) partLen * 1.01f, d, 0.5f, iPipeDrone); if (in[Maeve] && (soloist < 0 || soloist == Maeve)) bass (p[Maeve], q); if (in[Colm] && picking && (soloist < 0 || soloist == Colm)) strum (p[Colm], q); for (auto& r : p) sort (r);
    }
    /** The tune, with the small notes that make it somebody's own. */
    void lay (Person& r, const Part& q)
    {
        auto& g = rng; const int ins = tool (r.id); const bool air = kind() == tAir; const float group = kind() == tJig ? 3.0f : kind() == tPolka ? 2.0f : 4.0f; for (int i = 0; i < q.n; ++i)
        {
            const auto& a = q.t[i]; const float t = (float) partAt + when (a.at) + (air && r.id != starter ? g.in (0, 0.25f) : 0), D = when (a.at + a.len) - when (a.at), m = (float) a.p - 62; const bool strong = std::fmod (a.at + 0.01f, group) < 0.05f, stepwise = i && std::abs (a.p - q.t[i - 1].p) <= 4 && a.p != q.t[i - 1].p; const float v = (strong ? 0.8f : 0.6f) * g.in (0.93f, 1.07f) * (r.id == starter ? 1.0f : 0.88f); const float up = (float) above (a.p) - 62, dn = (float) below (a.p) - 62;
            if (! air && a.len >= 2.9f && ins != iBox && g.chance (0.62f * ornNow))
            {   // a roll: the note, a flick above, the note, a flick below, the note
                const float u = D / 6; put_ (r, t, u * 2, m, v, ins, stepwise && g.chance (0.3f)); put_ (r, t + u * 2, u * 0.45f, up, v * 0.7f, ins, true); put_ (r, t + u * 2.45f, u * 1.55f, m, v * 0.9f, ins, true); put_ (r, t + u * 4, u * 0.45f, dn, v * 0.7f, ins, true); put_ (r, t + u * 4.45f, u * 1.5f, m, v * 0.92f, ins, true); continue;
            }
            if (ins == iBox && ! air && a.len >= 1.9f && g.chance (0.28f * ornNow)) { const float u = D / 4; put_ (r, t, u * 0.8f, m, v, ins); put_ (r, t + u, u * 0.8f, m, v * 0.7f, ins); put_ (r, t + u * 2, u * 1.9f, m, v * 0.9f, ins); continue; }
            const bool cut = ! air && strong && ins != iBox && g.chance (0.26f * ornNow); if (cut) { put_ (r, t, 0.22f, up, v * 0.75f, ins); put_ (r, t + 0.22f, D - 0.22f, m, v, ins, true); continue; }
            put_ (r, t, D * (ins == iBox ? 0.86f : 0.98f), m, v, ins, stepwise && g.chance (ins == iFiddle ? 0.42f : ins == iBox ? 0.0f : 0.5f)); auto& x = r.q[r.nq - 1]; if (D > 3.5f) { x.how = mVibrato; x.orn = (ins == iPipes ? 0.6f : 0.9f) * std::min (1.2f, ornNow); } if (! x.slur && (ins == iFiddle || ins == iPipes) && a.len >= 1.9f && g.chance (0.22f * ornNow)) x.slide = -1.2f;
        }
    }
    int above (int p_) const { static constexpr int gap[12] = { 2, 1, 2, 2, 1, 2, 1, 2, 2, 2, 2, 1 }; const int pc = (p_ % 12 + 12) % 12; return p_ + (pc == 4 && now().sharps > 0 ? 2 : pc == 11 && now().sharps > 1 ? 2 : gap[pc]); }
    int below (int p_) const { for (int d = 1; d < 4; ++d) if (above (p_ - d) == p_) return p_ - d; return p_ - 2; }
    void bass (Person& r, const Part& q)
    {   // the left hand: a bass note, then the chord
        const float beat = kind() == tAir ? 8.0f : 4.0f, step = beat / kPace[kind()]; for (float e = 0; e < q.len - 0.01f; e += step) { int c; bool mn; chord (e, e + step, c, mn); const float t = (float) partAt + e * kPace[kind()], b = (float) (((c - 2) % 12 + 12) % 12) - 24 - (((c - 2) % 12 + 12) % 12 > 7 ? 12.0f : 0.0f); put_ (r, t, beat * 0.4f, b, 0.62f, iBoxBass); for (float x : { 12.0f, 12.0f + (mn ? 3 : 4), 19.0f }) put_ (r, t + beat * 0.5f, beat * 0.3f, b + x, 0.34f, iBoxBass); }
    }
    void strum (Person& r, const Part& q)
    {
        auto& g = rng; const float beat = kind() == tAir ? 8.0f : 4.0f, step = beat / kPace[kind()]; for (float e = 0; e < q.len - 0.01f; e += step) { int c; bool mn; chord (e, e + step, c, mn); const float t = (float) partAt + e * kPace[kind()], b = (float) (((c - 2) % 12 + 12) % 12) - (((c - 2) % 12 + 12) % 12 > 6 ? 24.0f : 12.0f); const float n4[4] = { b, b + 7, b + 12, b + 12 + (mn ? 3 : 4) }; for (int i = 0; i < 4; ++i) if (i == 0 || g.chance (0.85f)) put_ (r, t + beat * 0.25f * (float) i, beat * 1.1f, n4[i == 3 ? 1 + g.i (0, 2) : i], (i == 0 ? 0.7f : 0.5f) * g.in (0.9f, 1.1f), iBouzouki); }
    }
    void hit (Events& out, int s, float v, float off, float bend) { Event e; e.step = n; e.off = off; e.who = Colm; e.ins = iBodhran; e.note = (uint8_t) s; e.vel = (uint8_t) std::clamp ((int) std::lround (v * 127), 1, 127); e.len = 1; e.slide = bend; out.add (e); }
    void drum (const Rules& k, Events& out)
    {
        if (! able (Colm) || ! in[Colm] || (picking && soloist != Colm) || ! playing() || (soloist >= 0 && soloist != Colm)) return; auto& g = rng; const float fire = std::clamp (k.fire / 100 + p[Colm].extra * 0.4f, 0.0f, 1.0f), big = (soloist == Colm ? 1.0f : 0.72f) * (0.86f + 0.24f * fire); const int s = n - partAt, phrase = s / 32; const float press = 2.5f * std::sin ((float) phrase * 1.7f) + (s % 32 >= 24 ? 4.0f * fire : 0.0f);
        if (kind() == tJig) { static constexpr float acc[6] = { 1, 0.42f, 0.6f, 0.82f, 0.4f, 0.6f }; for (int e = 0; e < 6; ++e) { const float t = when ((float) e); if ((int) t != s % 8) continue; if (g.chance (acc[e] + 0.25f + 0.3f * fire)) hit (out, acc[e] > 0.7f ? 36 : 38, acc[e] * big, t - (float) (s % 8), press + (acc[e] > 0.7f ? 0 : 3)); } if (g.chance (0.06f + 0.16f * fire)) hit (out, 38, 0.36f * big, 0.55f, press + 4); }
        else if (kind() == tPolka) { static constexpr float acc[8] = { 0.75f, 0, 0.9f, 0.35f, 0.7f, 0, 0.9f, 0.4f }; const float a = acc[s % 8]; if (a > 0 && g.chance (a + 0.3f)) hit (out, s % 4 == 0 ? 36 : 38, a * big, 0, press); }
        else { static constexpr float acc[8] = { 1, 0.36f, 0.62f, 0.42f, 0.84f, 0.36f, 0.62f, 0.5f }; const float a = acc[s % 8]; if (g.chance (a + 0.25f + 0.3f * fire)) hit (out, a > 0.7f ? 36 : 38, a * big, s % 2 ? 0.14f * lilt : 0, press + (a > 0.7f ? 0 : 3)); if (g.chance (0.05f + 0.2f * fire)) hit (out, 38, 0.34f * big, 0.5f, press + 4); } if (s % 32 >= 28 && g.chance (0.3f * fire)) hit (out, 42, 0.5f * big, 0, 0);
    }
    void echo (Person& r) { if (r.id == Colm) return; r.clear(); for (int i = 0; i < r.nPhrase; ++i) put_ (r, (float) (n + 1 + i * 2), 1.9f, (float) (r.phrase[i] - (r.phrase[i] < 55 ? 50 : 62) - shift), 0.8f, tool (r.id)); }
    void wild (Person& r, Events& out) { auto& g = rng; if (! g.chance (0.34f)) return; if (r.id == Colm) { hit (out, g.one ({ 36, 38, 42 }), g.in (0.6f, 1), g.in (0, 0.5f), g.in (-3, 6)); return; } Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (70, 112); e.off = g.in (0, 0.5f); e.ins = (uint8_t) tool (r.id); e.len = g.in (0.6f, 2); e.pitch (62.0f + (float) g.i (0, 14)); e.slide = g.in (-4, 4); e.how = mGamak; e.orn = 1.4f; out.add (e); }

    // ---------------------------------------------------------------- the bar, and who's in it
    void special (const Request& q, const Rules&, Events& out)
    {
        if (q.kind == qHark) return; if (q.kind == qPot) { if (! pot.over) pot.heat = 1; return; } bool any = false; for (auto& g : guest) if (g.here() && g.at == rLounge && g.act != gSleep) { drink (g, 0.22f); any = true; } if (any) { noise (out, xCheer, 0.7f, 1, 62); noise (out, xGlass, 0.8f, 1); } else speak (p[door.i (0, 3)], sWhat);
    }
    void drink (Guest& g, float how) { ++g.had; g.merry = std::min (1.4f, g.merry + how); g.act = gStand; g.until = bar() + door.i (2, 4); greet (g, hDrink); if (bar() >= g.sup) g.holds = 2; }

    // ---------------------------------------------------------------- behind the bar
    void barSays (int what) { told (barman, what, tap.i (0, 9999)); }
    /** Draw, let it settle, top it up, and leave it on the bar. Then somebody has it, and he starts another. */
    void barBar()
    {
        auto& q = pint; const int b = bar(); if (q.state != pReady) { if (b < q.until) return; q.since = b; switch (q.state) { case pNo: q.state = pDrawing; q.until = b + 2; barman.x = kTapX; barman.dir = -1; if (tap.chance (0.35f)) barSays (hPint); break; case pDrawing: q.state = pSettling; q.until = b + 4; ++q.drawn; if (tap.chance (0.5f)) barSays (hDrink); break; case pSettling: q.state = pTopping; q.until = b + 1; barman.x = kTapX; break; default: q.state = pReady; q.until = b; if (tap.chance (0.6f)) barSays (hHello); break; } return; }
        if (q.taker >= 0) { const int i = q.taker; const bool still = i < 10 ? p[i].errand && p[i].act == aWalk && p[i].to == rLounge : guest[i - 10].here() && guest[i - 10].act == aWalk && guest[i - 10].then == gPint; if (still) return; q.taker = -1; } if (b <= q.since) return;
        int c[kPeople + kGuests], m = 0; for (auto& r : p) if (r.act == aLounge && r.until > b + 1 && glass[r.id] <= b) c[m++] = r.id; for (int i = 0; i < kGuests; ++i) { const auto& g = guest[i]; if (g.here() && g.at == rLounge && (g.act == gStand || g.act == gDance) && b >= g.sup) c[m++] = 10 + i; } if (! m) return; q.taker = c[tap.i (0, m - 1)]; if (q.taker < 10) errand (p[q.taker], rLounge, kTakeX, aLounge); else { auto& g = guest[q.taker - 10]; send (g, rLounge, kTakeX, gPint); g.until = b + 30; }
    }
    void barStep (Events& out)
    {
        auto& q = pint; if (barman.x < kIdleX && (q.state == pSettling || q.state == pReady || q.state == pNo)) barman.x = std::min (kIdleX, barman.x + 1.5f); if (q.state != pReady || q.taker < 0) return; const int i = q.taker; if (i < 10) { auto& r = p[i]; if (r.act != aLounge || std::abs (r.x - kTakeX) > 2) return; glass[i] = bar() + 6; mutter (r, 6, tap.i (0, 9999)); r.until = std::max (r.until, bar() + 4); errand (r, rLounge, spot (rLounge, i), aLounge); note (lPint, i, 0); }
        else { auto& g = guest[i - 10]; if (g.act != gPint) return; g.holds = 1; g.sup = bar() + 7; ++g.had; g.merry = std::min (1.4f, g.merry + 0.15f); told (g, hPint, tap.i (0, 9999)); send (g, rLounge, seat (i - 10), gStand); g.until = bar() + tap.i (3, 5); note (lPint, i, 0); } noise (out, xGlass, 0.35f, 1, 56); q.state = pNo; q.taker = -1; q.until = bar() + 1; ++q.taken;
    }
    void guestLife (Guest& g, int i, const Rules&)
    {
        const int b = bar(); auto& d = door; if (g.act == gSleep) { g.merry = 0.3f; g.act = gStand; greet (g, hWake); note (lAwake, g.name, 0); g.until = b + d.i (1, 3); return; }
        if (g.at != rLounge) { send (g, rLounge, seat (i), gStand); g.until = b + d.i (3, 5); return; } if (g.merry > 1) { g.act = gSleep; g.since = b; g.until = b + d.i (8, 18); greet (g, hSleepy); note (lAsleep, g.name, 0); return; }
        if (std::abs (g.x - seat (i)) > 16 && d.chance (0.6f)) { send (g, rLounge, seat (i), gStand); g.until = b + 1; return; } const float x = d.f(); if (g.had > 2 && x < 0.1f) { leave (g); return; } if (x < 0.5f) { drink (g, d.in (0.2f, 0.4f)); return; } if (x < 0.86f && playing() && kind() != tAir) { g.act = gDance; g.until = b + d.i (3, 7); if (d.chance (0.6f)) greet (g, hDance); if (d.chance (0.5f)) note (lDance, g.name, 0); return; }
        const int w = d.i (0, 3); send (g, kCast[w].room, (float) kCast[w].homeX + (kRoom[kCast[w].room].side ? -46.0f : 56.0f) + (float) d.i (-6, 6), gListen); g.until = b + d.i (4, 7);
    }
    void guestArrives (Guest& g, int) { if (g.act == gListen) { greet (g, hListen); g.dir = kRoom[g.at].side ? 1 : -1; } else if (g.act == gStand && g.fresh) { g.fresh = false; g.dir = 1; } else if (g.act == gFix) fixedAt = n + 20; }

    // ---------------------------------------------------------------- the pot
    void stove (Events& out)
    {
        if (! pot.over) { if (pot.heat >= 1) { pot.over = true; pot.since = bar(); pot.by = -1; ++pot.times; note (lPot, 0, 0); } return; } if (n % 10 == 0) noise (out, xBoil, std::min (1.0f, 0.5f + 0.06f * (float) (bar() - pot.since)), 1);
        const bool one = pot.by >= 0 && pot.by < 4, visitor = pot.by >= 10; if (one && p[pot.by].act != aWalk && p[pot.by].act != aKitchen) pot.by = -1; if (visitor && (! guest[pot.by - 10].here() || (guest[pot.by - 10].act != aWalk && guest[pot.by - 10].act != gFix))) pot.by = -1;
        if (pot.by < 0 && n % 16 == 8 && bar() > pot.since) seeToIt(); if (pot.by >= 0 && pot.by < 4 && p[pot.by].act == aKitchen && fixedAt < 0) { fixedAt = n + 20; p[pot.by].x = 110; p[pot.by].dir = -1; }
        if (fixedAt >= 0 && n >= fixedAt && pot.by >= 0) { const bool him = pot.by >= 10; note (lFixed, pot.by, 0); if (him) { auto& g = guest[pot.by - 10]; g.act = gStand; g.until = bar() + 1; } else { p[pot.by].until = bar() + 1; yap (p[pot.by], 5); } pot.over = false; pot.heat = 0; pot.by = -1; fixedAt = -1; potRate = 1.0f / (float) door.i (26, 52); }
    }
    /** Somebody has to go. Whoever's in the kitchen already, or one of the four if the tune can spare them, or a visitor who can still walk. */
    void seeToIt()
    {
        fixedAt = -1; for (auto& r : p) if (r.act == aKitchen) { pot.by = r.id; r.until = bar() + 4; note (lSee, pot.by, 0); return; } int c[4], m = 0; for (int i = 0; i < 4; ++i) if (able (i) && canGo (i)) c[m++] = i;
        if (m) { auto& r = p[c[door.i (0, m - 1)]]; pot.by = r.id; r.clear(); r.follow = 0; yap (r, 4); go (r, rKitchen, 110, aKitchen); note (lSee, pot.by, 0); return; } for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].act != gSleep && guest[i].act != aWalk) { pot.by = 10 + i; greet (guest[i], hPot); send (guest[i], rKitchen, 110, gFix); note (lSee, pot.by, 0); return; }
    }

    // ---------------------------------------------------------------- Fly, who is a sheepdog, and has no sheep
    void petHides() { dogTo (rLounge, 376, fSit); } void prod (const Rules& k, Events& out) { noise (out, xBark, 0.9f, 1, 57); dogUntil = bar(); trick (k, paws.one ({ fHerd, fHerd, fTail, fHowl, fSausage })); } void petArrives (const Rules&, Events&) {}
    void dogTo (int room, float x, int then) { if (dog.at == room && dog.act != aWalk && std::abs (dog.x - x) < 1) { dog.act = then; return; } go (dog, room, x, then); dogSince = bar(); }
    void trick (const Rules&, int t)
    {
        auto& g = paws; const int b = bar(); dogUntil = b + g.i (3, 6); dogMark = -1; switch (t)
        {
            case fHerd: dogTo (rLounge, 236, fHerd); dogUntil = b + 5; break; case fHowl: dogMark = g.i (0, 1); dogTo (kCast[dogMark].room, (float) kCast[dogMark].homeX - 26, fHowl); break; case fSausage: dogTo (rKitchen, 128, fSausage); break; case fStick: dogTo (r3, 280, fStick); break; case fPint: dogTo (rLounge, 330, fPint); break; case fFire: dogTo (rKitchen, 64, fFire); dogUntil = b + g.i (6, 14); break; case fPaw: dogMark = g.i (0, 3); dogTo (kCast[dogMark].room, (float) kCast[dogMark].homeX + (kRoom[kCast[dogMark].room].side ? -28.0f : 40.0f), fPaw); break;
            case fLick: for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].act == gSleep && guest[i].at == rLounge) dogMark = i; if (dogMark >= 0) dogTo (rLounge, guest[dogMark].x - 12, fLick); else trick (Rules(), fTail); break; case fDoor: dogTo (rKitchen, 34, fDoor); break; case fTail: dog.act = fTail; note (lDog + fTail - fSit, 0, 0); break; default: dogTo (g.chance (0.5f) ? rLounge : rKitchen, g.chance (0.5f) ? 250.0f : 60.0f, fSit); if (dog.nw && dog.to == rLounge) dog.w[dog.nw - 1].x = 250; else if (dog.nw) dog.w[dog.nw - 1].x = 60; break;
        }
    }
    void dogArrives (Events& out)
    {
        const int t = dog.act; if (t != fSit) note (lDog + t - fSit, std::max (0, dogMark), 0); dog.dir = 1; auto tell = [&] (int i, int what) { if (p[i].act != aArgue && p[i].act != aWalk) yap (p[i], what); }; dogHas = t == fSausage || t == fStick; if (t == fStick && p[Colm].at == r3) { tell (Colm, 0); p[Colm].cross = std::min (1.0f, p[Colm].cross + 0.12f); } if (t == fHowl) tell (dogMark, 1); if (t == fSausage) for (int i = 0; i < 4; ++i) if (p[i].at == rKitchen) tell (i, 2); if (t == fPaw) tell (dogMark, 3); if (t == fDoor || t == fHerd) noise (out, xBark, 0.7f, 1, 57);
        if (t == fLick && dogMark >= 0 && guest[dogMark].here() && guest[dogMark].act == gSleep) guest[dogMark].until = bar(); if (t == fHerd) for (auto& g : guest) if (g.here() && g.at == rLounge && g.act != aWalk && g.act != gSleep) greet (g, hHerd);
    }
    void petLife (const Rules& k, Events& out)
    {
        guestBar (k); barBar(); for (auto& g : guest) if (g.here()) g.merry = std::max (0.0f, g.merry - (g.act == gSleep ? 0.0f : 0.011f)); if (! pot.over) pot.heat += potRate; auto& g = paws; const int b = bar(); if (dog.act == aWalk || b < dogUntil) return; dogHas = false; if (dog.act == fTail || dog.act == fHowl) dog.act = fSit; if (b < dogNext) return; dogNext = b + (k.pet == 0 ? g.i (6, 12) : k.pet == 1 ? g.i (2, 6) : g.i (0, 2)); int t; bool sleeper = false; for (auto& q : guest) sleeper |= q.here() && q.act == gSleep && q.at == rLounge;
        if (sleeper && g.chance (0.3f)) t = fLick; else if (k.pet == 0) t = g.one ({ fSit, fFire, fFire, fPaw, fHerd }); else if (g.chance (k.pet == 2 ? 0.7f : 0.45f)) t = g.one ({ fHerd, fHerd, fHowl, fSausage, fStick, fPint, fTail, fDoor }); else t = g.one ({ fSit, fFire, fPaw, fHerd, fTail }); trick (k, t); (void) out;
    }
    void petMusic (const Rules&, Events& out)
    {
        guestStep(); barStep (out); stove (out); if (walk (dog, dog.then == fHerd || dog.then == fDoor ? 11.0f : 7.5f)) dogArrives (out); auto& g = paws; const float louder = 0.5f; switch (dog.act)
        {
            case fHowl: if (playing() && n % 12 == 0) noise (out, xSqueak, 0.35f, 8, 64); break; case fDoor: if (n % 16 == 0) noise (out, xBark, 0.6f, 1, 57); break;
            case fHerd:
            {   // round and round until they're all in one place
                const float a = (float) (n % 28) / 28 * 2, x = 236 + (a < 1 ? a : 2 - a) * 100; dog.dir = a < 1 ? 1 : -1; dog.x += std::clamp (x - dog.x, -11.0f, 11.0f); for (int i = 0; i < kGuests; ++i) { auto& q = guest[i]; if (q.here() && q.at == rLounge && (q.act == gStand || q.act == gDance)) q.x += std::clamp (286 + 7 * (float) (i - 4) - q.x, -1.6f, 1.6f); } if (n % 24 == 5) noise (out, xBark, 0.4f, 1, 58); break;
            }
            default: break;
        }
        int dancing = 0; for (auto& q : guest) { if (! q.here()) continue; dancing += q.act == gDance; if (q.act == gSleep && (n + q.seat * 7) % 26 == 0) noise (out, xSnore, 0.4f, 1); if (q.act == gStand && door.chance (0.0016f)) noise (out, door.chance (0.5f) ? xLaugh : xGlass, 0.4f, 1, (float) door.i (48, 62)); } if (dancing && playing() && n % 4 == 0) noise (out, xStep, std::min (0.9f, 0.3f + 0.12f * (float) dancing) * louder, 1); (void) g;
    }
    float ornNow = 1, lilt = 0.5f;
    template <typename B> static void dress (B& b, const House& h) { b.buzz = 0; int c = 0; for (auto& g : h.guest) c += g.here() && g.at == rLounge && g.act != gSleep; b.crowd = std::min (1.0f, 0.16f * (float) c); }
};
} // namespace slainte
