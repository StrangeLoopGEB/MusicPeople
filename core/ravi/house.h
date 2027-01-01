// The Ravi house: Kiran (sitar), Arjun (bansuri), Meena (tanpura) and Dev (tabla), playing North Indian classical music. And Chiku, a monkey.
//
// A performance is one raga from beginning to end, the way it's done: an alap with no beat, feeling out the notes from the bottom up; a jor, where
// a pulse appears; then the tabla comes in and there's a gat, a short tune that goes round the tala with improvising in between, slow, then twice
// as fast, then twice as fast again; then a jhala, all rattling high strings, and a last tihai: something said three times so that it ends on the one.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/household.h"

namespace ravi
{
using namespace acoustic;
enum { Kiran, Arjun, Meena, Dev };
inline constexpr Cast kCast[kPeople] = { { "Kiran", "Sitar", "the sitar", r0, 92, 0.45f, 0.45f, 1.25f }, { "Arjun", "Bansuri", "the bansuri", r1, 300, 0.3f, 0.3f, 1.1f }, { "Meena", "Tanpura", "the tanpura", r2, 92, 0.2f, 0.2f, 1.5f }, { "Dev", "Tabla", "the tabla", r3, 312, 0.4f, 0.6f, 1.15f } };

/** A raga is more than a scale: different ways up and down, notes to rest on, notes to sway on, and turns of phrase it's known by. All in semitones above Sa. */
struct Raga { const char* name; const char* when; int8_t up[8], dn[8]; int8_t vadi, samvadi, rest[4]; uint16_t sway; int8_t pa; int8_t pakad[3][8]; };
inline constexpr int8_t Z = 99;
inline constexpr int kRagas = 12;
inline constexpr Raga kRaga[kRagas] = {
    { "Yaman", "early evening", { 2, 4, 6, 9, 11, Z }, { 0, 2, 4, 6, 7, 9, 11, Z }, 4, 11, { 4, 7, 11, 2 }, 0, 7, { { -1, 2, 4, 2, 0, Z }, { 7, 6, 4, 2, 0, Z }, { 4, 6, 9, 11, Z } } },
    { "Bhupali", "early evening", { 0, 2, 4, 7, 9, Z }, { 0, 2, 4, 7, 9, Z }, 4, 9, { 4, 7, 2, 9 }, 0, 7, { { 4, 2, 0, -3, 0, 2, 4, Z }, { 7, 4, 9, 7, 4, Z }, { 4, 2, 7, 4, 2, 0, Z } } },
    { "Bhairav", "daybreak", { 0, 1, 4, 5, 7, 8, 11, Z }, { 0, 1, 4, 5, 7, 8, 11, Z }, 8, 1, { 7, 8, 5, 1 }, 1 << 1 | 1 << 8, 7, { { 4, 5, 8, 8, 7, Z }, { 4, 5, 1, 1, 0, Z }, { 0, 1, 4, 5, 7, Z } } },
    { "Ahir Bhairav", "morning", { 0, 1, 4, 5, 7, 9, 10, Z }, { 0, 1, 4, 5, 7, 9, 10, Z }, 5, 0, { 5, 7, 1, 9 }, 1 << 1, 7, { { 0, 1, 4, 5, Z }, { 4, 5, 1, 0, Z }, { -3, -2, 1, 0, Z } } },
    { "Todi", "late morning", { 0, 1, 3, 6, 8, 11, Z }, { 0, 1, 3, 6, 7, 8, 11, Z }, 8, 3, { 8, 3, 7, 1 }, 1 << 1 | 1 << 3 | 1 << 8, 7, { { -4, -1, 0, 1, 3, Z }, { 3, 1, 3, 1, 0, Z }, { 6, 8, 7, 6, 3, Z } } },
    { "Bhairavi", "last thing, at any hour", { 0, 1, 3, 5, 7, 8, 10, Z }, { 0, 1, 3, 5, 7, 8, 10, Z }, 5, 0, { 5, 7, 3, 8 }, 1 << 3 | 1 << 8, 7, { { 5, 3, 0, 1, 0, Z }, { 3, 5, 8, 7, Z }, { -4, -2, 0, 1, 3, Z } } },
    { "Kafi", "late evening", { 0, 2, 3, 5, 7, 9, 10, Z }, { 0, 2, 3, 5, 7, 9, 10, Z }, 7, 0, { 7, 2, 5, 3 }, 1 << 3, 7, { { 0, 2, 3, 5, 7, Z }, { 5, 7, 5, 3, 2, 0, Z }, { 9, 10, 9, 7, Z } } },
    { "Bageshri", "the middle of the night", { 0, 3, 5, 9, 10, Z }, { 0, 2, 3, 5, 9, 10, Z }, 5, 0, { 5, 9, 3, 2 }, 1 << 3 | 1 << 10, 5, { { -3, -2, 0, 5, Z }, { 9, 10, 9, 5, Z }, { 5, 3, 2, 0, Z } } },
    { "Malkauns", "after midnight", { 0, 3, 5, 8, 10, Z }, { 0, 3, 5, 8, 10, Z }, 5, 0, { 5, 3, 8, 10 }, 1 << 3 | 1 << 8 | 1 << 10, 5, { { 5, 3, 5, 3, 0, Z }, { 5, 8, 10, 8, 5, Z }, { -4, -2, 0, 5, 3, Z } } },
    { "Khamaj", "late evening", { 0, 4, 5, 7, 9, 11, Z }, { 0, 2, 4, 5, 7, 9, 10, Z }, 4, 10, { 4, 7, 9, 5 }, 0, 7, { { 4, 5, 9, 7, 5, 4, Z }, { 10, 9, 7, 5, 4, Z }, { 4, 5, 7, 9, Z } } },
    { "Des", "the rains", { 0, 2, 5, 7, 11, Z }, { 0, 2, 4, 5, 7, 9, 10, Z }, 2, 7, { 2, 7, 5, 9 }, 0, 7, { { 2, 5, 7, 10, 9, 7, Z }, { 5, 4, 2, 4, 0, Z }, { -5, -1, 0, 2, Z } } },
    { "Durga", "late evening", { 0, 2, 5, 7, 9, Z }, { 0, 2, 5, 7, 9, Z }, 5, 0, { 5, 7, 2, 9 }, 0, 7, { { 5, 7, 9, 5, 2, Z }, { 7, 5, 2, 0, -3, 0, Z }, { 0, 2, 5, 7, Z } } } };
/** How far, in cents, each note sits from the piano's: these are pure intervals above the drone. */
inline constexpr float kPure[12] = { 0, 11.7f, 3.9f, 15.6f, -13.7f, -2, -9.8f, 2, 13.7f, -15.6f, -3.9f, -11.7f };
inline float pure (float p) { const int n = (int) std::lround (p); return p + kPure[((n % 12) + 12) % 12] / 100; }

/** A tala, a letter for each beat: D dha, H dhin, T tin, N na, K ka, G ge, U tu, R tirakita. Capitals after a | start a division, only so they can be drawn. */
struct Tala { const char* name; int beats; const char* bols; uint32_t claps; };
inline constexpr int kTalas = 6;
inline constexpr Tala kTala[kTalas] = { { "Teental", 16, "DHHDDHHDDTTNNHHD", 1u | 1u << 4 | 1u << 12 }, { "Jhaptal", 10, "HNHHNTNHHN", 1u | 1u << 2 | 1u << 7 }, { "Rupak", 7, "TTNHNHN", 1u << 3 | 1u << 5 }, { "Ektal", 12, "HHDRUNKNDRHN", 1u | 1u << 4 | 1u << 8 | 1u << 10 }, { "Keherwa", 8, "DGNTNKHN", 1u }, { "Dadra", 6, "DHNDTN", 1u } };

enum Part { cAlap, cJor, cSlow, cMid, cFast, cJhala, cOver };
inline constexpr const char* const kPart[] = { "Alap", "Jor", "Slow gat", "Middle gat", "Fast gat", "Jhala", "Over" };
enum Doing { wNothing, wGat, wAntara, wWander, wTaan, wLehra };
enum Trick { mSit, mHang, mMango, mDrum, mPluck, mClap, mCopy, mSleep, mHammer, mShawl, mBell, mFlute, mEat /* what he stole, somewhere else */, kTricks };
enum Food { fMango, fBanana, fSamosa, fLaddu, fRoti, kFoods };
inline constexpr const char* const kFood[kFoods] = { "mango", "banana", "samosa", "laddu", "roti" }; inline constexpr float kFoodX[kFoods] = { 124, 131, 146, 153, 160 };
/** Where Chiku can hang from: x, and how far down. */
inline constexpr float kHang[4][2] = { { 144, 62 }, { 330, 62 }, { 146, 128 }, { 352, 128 } };

struct Gat { struct Note { int16_t at, len; int8_t p; }; Note t[40]; int n = 0; };     // at and len in half beats

class House : public Household<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pRavi;      // the recordings it plays
    int raga = 0, tala = 0, part = cAlap, since = 0, until = 8, unit = 4 /* steps a beat */, sam = 0 /* the step the cycle began */, cycle = 0, lead = Kiran, doing = wNothing, turns = 0, laps = 0, rate = 0 /* of the tabla */, tihai = -1, ended = -1, tihaiLen = 0, tihaiGap = 0, wasRaga = -1, keyRule = -1, solos_ = 0 /* cycles of tabla solo still to come */, asked = -1, claim = 0; float high = 0; bool landed = false /* a tihai has just come out on the one, so something has to be there to meet it */; Gat gat, antara; int8_t theme[8] = {}; int nTheme = 0, drums = 0 /* the monkey's on the tabla until this bar */;

    static const Cast* cast() { return kCast; } static bool carries (int i) { return i == Kiran || i == Arjun; } static bool solos (int i) { return i != Meena; }
    const Raga& now() const { return kRaga[raga]; } const Tala& beat() const { return kTala[tala]; } bool metric() const { return part >= cSlow && part <= cJhala; }
    int cycleSteps() const { return beat().beats * unit; } int beatNow() const { return metric() ? std::max (0, (n - 1 - sam) / unit) % beat().beats : -1; }
    /** For Play, when there's no DAW to fit in with: it gathers speed, as it should. */
    float push() const { static constexpr float to[] = { 1, 1.04f, 0.94f, 1.02f, 1.12f, 1.24f, 1 }; const float u = metric() ? std::clamp ((float) laps / std::max (1.0f, (float) until), 0.0f, 1.0f) : 0; return to[part] * (1 + 0.06f * u); }
    float baseNote() const { return 48.0f + (float) (tonic > 8 ? tonic - 12 : tonic); }

    // ---------------------------------------------------------------- the shape of a performance
    void begin (const Rules& k) { start (k); }
    void start (const Rules& k)
    {
        auto& g = rng; if (keyRule != k.key) { keyRule = k.key; wantKey = -1; } tonic = wantKey >= 0 ? wantKey : std::clamp (k.key, 0, 11); wasRaga = raga;
        if (k.piece > 0) raga = std::clamp (k.piece - 1, 0, kRagas - 1); else { int w = g.i (0, kRagas - 1); for (int i : { (int) Kiran, (int) Arjun }) if (mem.fav[i] >= 0 && g.chance (0.2f)) w = mem.fav[i] % kRagas; if (w == wasRaga && bar() > 0) w = (w + g.i (1, kRagas - 1)) % kRagas; raga = w; }
        if (k.beat > 0) tala = std::clamp (k.beat - 1, 0, kTalas - 1); else { const float x = g.f(); tala = x < 0.5f ? 0 : x < 0.64f ? 1 : x < 0.76f ? 2 : x < 0.86f ? 3 : x < 0.93f ? 4 : 5; } mem.fav[g.one ({ Kiran, Arjun })] = raga;
        for (auto& r : p) { r.clear(); r.last = 0; r.nextAt = n + 6 + 4 * r.id; } high = 0; turns = 0; solos_ = 0; tihai = -1; doing = wNothing; lead = g.chance (0.6f) ? Kiran : Arjun; if (! able (lead)) lead = able (Kiran) ? Kiran : Arjun; compose (k); note (dPiece, raga, tala); enter (k.form == 1 ? cSlow : cAlap, k);
    }
    void enter (int what, const Rules& k)
    {
        auto& g = rng; const float slow = k.patience / 100; part = what; since = bar(); laps = 0; tihai = -1; doing = wNothing;
        switch (what)
        {
            case cAlap: until = since + (k.form == 2 ? 60 : 5 + (int) std::lround (26 * slow)) + g.i (0, 3); break; case cJor: until = since + (k.form == 2 ? 24 : 3 + (int) std::lround (9 * slow)); break;
            case cSlow: unit = 4; until = 3 + (int) std::lround (6 * slow); break; case cMid: unit = 2; until = 5 + (int) std::lround (7 * slow); break; case cFast: unit = 1; until = 8 + (int) std::lround (10 * slow); break; case cJhala: unit = 1; until = 5 + (int) std::lround (6 * slow); break;
            default: until = since + 3; for (auto& r : p) r.clear(); if (landed) { last_ (k); ended = n; } landed = false; for (auto& r : p) if (r.act != aArgue && r.act != aWalk && g.chance (0.6f)) speak (r, sBravo, 22); break;
        }
        if (what != cAlap) note (dStage, what, raga); if (metric()) { sam = n; cycle = 0; const float shorter = 16.0f / (float) beat().beats; until = std::max (2, (int) std::lround ((float) until * std::min (1.6f, shorter))); round (k); }
    }
    void next (const Rules& k)
    {
        if (part == cOver) { start (k); return; } if (part == cAlap) { enter (k.form == 2 || k.patience > 12 ? cJor : cSlow, k); return; } if (part == cJor) { enter (k.form == 2 ? cOver : cSlow, k); return; } enter (part + 1, k);
    }
    void decide (int kind) { if (kind == qEnd) claim = 1; else claim = 2; } void hurry (bool on) { if (on) { if (part <= cJor || part == cOver) until = std::max (bar() + 1, until - 4); else until = std::max (laps + 1, until - 2); } else until += part <= cJor ? 3 : 1; }
    void solo (Person& r) { note (dSolo, r.id, 0); if (r.id == Dev) { solos_ = 3; return; } lead = r.id; turns = 4; r.nextAt = n; p[r.id == Kiran ? Arjun : Kiran].nextAt = n + 48; }
    void settleIn (Person& r) { r.last = 0; if (r.id == Dev && drums > bar()) { drums = 0; if (pet.act == mDrum) { yap (r, 0); note (dPet, kTricks + 0, r.id); flee(); } } }
    bool mayLeave (int i) const { return ! (metric() && i == lead && able (i == Kiran ? Arjun : Kiran) == false) && ! (part >= cFast && part <= cJhala); }

    void music (const Rules& k, Events& out)
    {
        if (claim && ((! metric()) || (n - sam) % cycleSteps() == 0)) { const int c = claim; claim = 0; landed = metric(); if (c == 1 && part < cOver) enter (cOver, k); else if (c == 2) start (k); }
        else if (part == cAlap || part == cJor || part == cOver) { if ((n & 15) == 0 && bar() >= until) next (k); }
        else if (n - sam >= cycleSteps() && n > sam) { landed = tihai >= 0; sam = n; ++cycle; ++laps; if (laps >= until) next (k); else round (k); }
        drone (out); if (part == cOver && n == ended && able (Dev)) bol (out, 'D', 0.95f); if (part == cAlap) alap (k); else if (part == cJor) jor (k); if (metric()) tabla (k, out);
        for (int i : { (int) Kiran, (int) Arjun }) queue (p[i], baseNote() + (i == Arjun ? 12 : 0), out);
    }

    // ---------------------------------------------------------------- finding your way about a raga
    static bool has (const int8_t* s, int q) { q = ((q % 12) + 12) % 12; for (; *s != Z; ++s) if (*s == q) return true; return false; }
    int above (int q) const { for (int i = q + 1; i < q + 7; ++i) if (has (now().up, i)) return i; return q + 2; } int below (int q) const { for (int i = q - 1; i > q - 7; --i) if (has (now().dn, i)) return i; return q - 2; }
    int nearest (int q) const { for (int d = 0; d < 6; ++d) { if (has (now().dn, q + d) || has (now().up, q + d)) return q + d; if (has (now().dn, q - d) || has (now().up, q - d)) return q - d; } return q; }
    bool sways (int q) const { return (now().sway >> (((q % 12) + 12) % 12)) & 1; }
    /** A run from one note to another by the raga's own road, sometimes turning back on the way. */
    int path (int from, int to, int8_t* o, int max, float turn) { int c = 0, q = nearest (from); while (q != to && c < max) { const bool upward = to > q; const int nx = upward ? above (q) : below (q); if ((upward && nx > to) || (! upward && nx < to)) { q = to; } else q = nx; o[c++] = (int8_t) q; if (c > 1 && c < max - 1 && q != to && rng.chance (turn)) { q = upward ? below (q) : above (q); o[c++] = (int8_t) q; } } if (c == 0 || o[c - 1] != to) { if (c >= max) c = max - 1; o[c++] = (int8_t) to; } return c; }

    /** One phrase of an alap, or of slow improvising: q[] and how many. Rises a little further each time. */
    int phrase (const Person& r, int8_t* o, int max)
    {
        auto& g = rng; const int ceiling = (int) std::lround (high); if (nTheme) { const int c = std::min (nTheme, max); for (int i = 0; i < c; ++i) o[i] = theme[i]; nTheme = 0; return c; }
        if (g.chance (0.42f)) { const auto& k = now().pakad[g.i (0, 2)]; const int o12 = ceiling >= 12 && g.chance (0.4f) ? 12 : 0; int c = 0; while (c < max && c < 8 && k[c] != Z) { o[c] = (int8_t) (k[c] + o12); ++c; } return c; }
        int to = 0; const int deep = r.id == Kiran ? -8 : -5; for (int tries = 0; tries < 8; ++tries) { const int x = g.chance (0.22f) ? 0 : now().rest[g.i (0, 3)], oct = g.chance (0.3f) ? -12 : g.chance (0.35f) && ceiling >= 12 ? 12 : 0; to = x + oct; if (to <= ceiling + 2 && to >= deep && to != (int) r.last) break; to = 0; } int from = (int) r.last; if (std::abs (to - from) > 9 || g.chance (0.25f)) from = to + (g.chance (0.5f) ? 1 : -1) * g.i (3, 7); from = std::clamp (from, deep - 2, ceiling + 3); return path (from, to, o, max, 0.22f);
    }
    /** Lays out a phrase in free time. Most of it is meend: one stroke, and the string pulled from note to note. */
    float say_ (Person& r, float at, const int8_t* o, int c, float slow, float v)
    {
        auto& g = rng; float t = at; for (int i = 0; i < c; ++i)
        {
            const bool last = i == c - 1; Tone q; q.p = pure (o[i]); q.at = (int32_t) t; q.off = t - (float) q.at; float d = last ? g.in (7, 15) : g.chance (0.3f) ? g.in (4.5f, 8) : g.chance (0.35f) ? g.in (0.8f, 1.4f) : g.in (1.8f, 3.6f); d = std::max (0.7f, d * slow); q.len = d * (r.id == Arjun ? 1.02f : 1.0f); q.ins = r.id == Kiran ? iSitar : iBansuri; q.v = v * g.in (0.85f, 1.1f) * (last ? 1.05f : 0.95f);
            const float jump = i ? (float) (o[i] - o[i - 1]) : 0; q.slur = i > 0 && std::abs (jump) <= 5 && jump != 0 && g.chance (r.id == Kiran ? 0.55f : 0.75f); if (! q.slur && g.chance (0.5f)) q.slide = g.chance (0.7f) ? -g.in (0.8f, 2.2f) : g.in (0.8f, 2.0f); if (d > 4) { if (sways (o[i])) { q.how = mAndolan; q.orn = 0.9f * ornNow; } else { q.how = mVibrato; q.orn = (r.id == Arjun ? 0.8f : 0.4f) * ornNow; } } else if (d > 1.7f && g.chance (0.18f * ornNow)) { q.how = mGamak; q.orn = 1; } r.push (q); t += d;
        }
        if (r.id == Kiran && g.chance (0.7f)) { float s = t - g.in (3, 5) * slow; for (int i = 0, m = g.i (1, 3); i < m; ++i) { chikari (r, s, 0.42f); s += 1.1f * slow; } } order (r); return t;
    }
    void chikari (Person& r, float t, float v) { Tone c; c.at = (int32_t) t; c.off = t - (float) c.at; c.len = 5; c.p = 12; c.v = v; c.ins = iChikari; r.push (c); }
    static void order (Person& r) { for (int i = r.iq + 1; i < r.nq; ++i) { const Tone x = r.q[i]; int j = i; const float a = (float) (x.at - r.q[r.iq].at) + x.off; while (j > r.iq && (float) (r.q[j - 1].at - r.q[r.iq].at) + r.q[j - 1].off > a + 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }

    void alap (const Rules& k)
    {
        ornNow = k.orn / 55; const float u = std::clamp ((float) (bar() - since) / (float) std::max (1, until - since), 0.0f, 1.0f); high = u < 0.2f ? 4.0f : u < 0.45f ? 7.0f : u < 0.7f ? 12.0f : 16.0f; if (! able (lead)) lead = lead == Kiran ? Arjun : Kiran; auto& r = p[lead]; if (! able (lead) || n < r.nextAt || ! r.idle()) return;
        auto& g = rng; r.clear(); int8_t o[10]; const int c = phrase (r, o, 9); const float slow = 1.35f - 0.45f * u - 0.2f * k.fire / 100 - 0.3f * r.extra, end = say_ (r, (float) n + g.in (0, 0.9f), o, c, slow, 0.62f + 0.12f * u); r.nextAt = (int) end + g.i (2, 7);
        auto& q = p[lead == Kiran ? Arjun : Kiran]; if (! able (q.id)) return; if (--turns <= 0) { turns = g.i (2, 4); lead = q.id; q.nextAt = (int) end + g.i (0, 3); }
        else if (g.chance (0.3f) && q.idle()) { q.clear(); say_ (q, end - g.in (4, 7), o + c - std::min (c, 3), std::min (c, 3), 0.8f, 0.36f); }     // the other one murmurs the end of it back
    }
    /** A pulse, two sixteenths long, with the high strings filling in. */
    void jor (const Rules& k)
    {
        if (n % 8) return; auto& g = rng; const float u = std::clamp ((float) (bar() - since) / (float) std::max (1, until - since), 0.0f, 1.0f); high = 9 + 7 * u; if (! able (lead)) lead = lead == Kiran ? Arjun : Kiran; if (! able (lead)) return; auto& r = p[lead]; if (! r.idle()) return; r.clear(); ornNow = k.orn / 55;
        const int steps = 16; int q = nearest ((int) r.last), dir = q > high - 2 ? -1 : q < 0 ? 1 : g.chance (0.5f) ? 1 : -1; const int cell = g.one ({ 2, 3, 4, 4 }); for (int i = 0; i < steps; i += 2) { const int j = i / 2; if (j % cell == 0 && j) { q = dir > 0 ? below (q) : above (q); if (g.chance (0.3f) || q > high || q < -8) dir = q > high ? -1 : q < -8 ? 1 : -dir; } else q = dir > 0 ? above (q) : below (q); const bool hold = i == steps - 4; Tone t; t.at = n + i; t.p = pure ((float) q); t.len = hold ? 4 : 1.9f; t.ins = lead == Kiran ? iSitar : iBansuri; t.v = (j % cell == 0 ? 0.74f : 0.58f); if (j % cell == cell - 1 && g.chance (0.35f)) t.slur = true; if (hold) { t.how = sways (q) ? mAndolan : mVibrato; t.orn = 0.6f * ornNow; } else if (g.chance (0.12f * ornNow)) { t.how = mGamak; t.orn = 1; } r.push (t); if (lead == Kiran && (u > 0.4f || j % cell == cell - 1)) chikari (r, (float) (n + i + 1), 0.34f + 0.16f * u); if (hold) break; }
        order (r); if (++laps % g.i (4, 6) == 0 && able (lead == Kiran ? Arjun : Kiran)) lead = lead == Kiran ? Arjun : Kiran;
    }

    // ---------------------------------------------------------------- tunes, and what's made up between them
    void compose (const Rules&)
    {   // the sam is the point of it: the tune sets off part way through the cycle and falls onto the raga's strongest note on the one
        auto& g = rng; const auto& R = now(); const int B = kTala[tala].beats; for (int w = 0; w < 2; ++w)
        {
            Gat& s = w ? antara : gat; s.n = 0; const int land = w ? 12 : R.vadi > 8 ? R.vadi - 12 : R.vadi; int8_t o[40]; int at[41], c = 0; at[c++] = 0; int t = 2 + 2 * (B > 6 ? g.i (0, 1) : 0); const int go = B * 2; const int kind = g.i (0, 2);
            while (t < go && c < 38) { const int left = go - t; at[c++] = t; const float x = g.f(); int d = left <= 2 ? 2 : t % 4 == 2 && x < 0.45f ? 1 : kind == 0 && x < 0.3f ? 4 : x < 0.8f ? 2 : 1; if (d == 1 && c < 38) { at[c++] = t + 1; d = 2; } t += std::min (d, left); }
            const int half = c / 2, turn = w ? nearest (12 + (g.chance (0.5f) ? 4 : 2)) : nearest (g.chance (0.5f) ? 0 : land > 4 ? 2 : 9); o[0] = (int8_t) land; int q = land;
            for (int i = 1; i < c; ++i) { const int to = i < half ? turn : land; const int left = (i < half ? half : c) - i; int d = to - q; if (i >= half && left <= 2) { q = i == c - 1 ? (g.chance (0.5f) && land > -3 ? below (land) : above (land)) : q; if (i != c - 1) q = d >= 0 ? above (q) : below (q); } else if (g.chance (0.16f)) { /* said twice */ } else if (std::abs (d) < 2 || g.chance (0.25f)) q = g.chance (0.5f) ? above (q) : below (q); else q = d > 0 ? above (q) : below (q); q = std::clamp (q, w ? 2 : -7, w ? 18 : 13); q = nearest (q); o[i] = (int8_t) q; }
            for (int i = 0; i < c; ++i) s.t[s.n++] = { (int16_t) at[i], (int16_t) ((i + 1 < c ? at[i + 1] : go) - at[i]), o[i] };
        }
    }
    void lay (Person& r, const Gat& s, float v)
    {
        auto& g = rng; const float h = (float) unit * 0.5f; for (int i = 0; i < s.n; ++i)
        {
            const auto& a = s.t[i]; Tone t; const float at = (float) sam + (float) a.at * h; t.at = (int32_t) at; t.off = at - (float) t.at; t.p = pure (a.p); t.len = (float) a.len * h * (r.id == Arjun ? 1.0f : 0.98f); t.ins = r.id == Kiran ? iSitar : iBansuri; t.v = v * (a.at == 0 ? 1.18f : a.at % 8 == 0 ? 1.05f : 0.92f); if (t.len > 2.9f) { t.how = sways (a.p) ? mAndolan : mVibrato; t.orn = 0.55f * ornNow; if (g.chance (0.4f)) t.slide = -1.2f; } else if (i && std::abs (a.p - s.t[i - 1].p) <= 3 && a.p != s.t[i - 1].p && t.len > 0.9f && g.chance (0.22f)) t.slur = true; r.push (t);
            if (r.id == Kiran && t.len >= 3.9f) chikari (r, at + h * (float) a.len * 0.5f, 0.32f); else if (r.id == Kiran && unit == 4 && t.len > 1.9f && g.chance (0.2f)) { Tone u = t; u.at = (int32_t) (at + 1); u.v *= 0.7f; u.len = t.len - 1; u.slide = 0; u.slur = false; r.push (u); }
        }
        order (r);
    }
    /** Slow phrases over the beat, joining the tune again for the end of the cycle. */
    void wander (Person& r)
    {
        float t = (float) sam + (float) unit * 0.5f; const float end = (float) (sam + cycleSteps()) - 2; high = 7.0f + 8.0f * std::min (1.0f, (float) laps / std::max (1.0f, (float) until)); int8_t o[10]; while (t < end - 5) { const int c = phrase (r, o, 7); const int from = r.nq; t = say_ (r, t, o, c, unit == 4 ? 0.8f : 0.6f, 0.68f); r.last = o[c - 1]; for (int i = from; i < r.nq; ++i) if ((float) r.q[i].at + r.q[i].off + 0.5f > end) { r.nq = i; break; } if (r.nq && (float) r.q[r.nq - 1].at + r.q[r.nq - 1].len > end + 2) r.q[r.nq - 1].len = std::max (1.0f, end + 2 - (float) r.q[r.nq - 1].at); t += rng.in (1, 3); }
    }
    /** Fast runs, in cells of three, four or five, that come out right on the one. */
    void taan (Person& r, float grid)
    {
        auto& g = rng; const int stop = tihai >= 0 ? tihai : sam + cycleSteps(); const float t0 = (float) sam + (g.chance (0.5f) ? 0.0f : (float) unit * 2); int m = std::min (92, (int) std::floor (((float) stop - t0) / grid + 0.01f)); if (m < 4) return;
        int8_t o[96]; const int top = nearest (g.one ({ 12, 14, 16, 19 })), cell = g.one ({ 3, 4, 4, 5, 8 }), shape = g.i (0, 2); int q = nearest ((int) g.one ({ 0, 4, -3 })), dir = 1, c = 0;
        while (c < m) { for (int j = 0; j < cell && c < m; ++j) { o[c++] = (int8_t) q; const int d = shape == 0 ? dir : shape == 1 ? (j < cell / 2 ? dir : -dir) : (j & 1 ? -dir : dir) * (j % 4 == 3 ? -1 : 1); if (j < cell - 1) q = d > 0 ? above (q) : below (q); } q = shape == 0 && cell > 5 ? q : dir > 0 ? above (o[c - std::min (c, cell)]) : below (o[c - std::min (c, cell)]); if (q > top) { dir = -1; q = top; } if (q < -5) { dir = 1; q = nearest (-3); } q = nearest (q); }
        { const int land = tihai >= 0 ? 0 : gat.t[0].p; for (int i = 1; i <= std::min (5, m); ++i) { int w = land; for (int j = 0; j < i; ++j) w = o[std::max (0, m - 6)] > land ? above (w) : below (w); o[m - i] = (int8_t) w; } }
        for (int i = 0; i < m; ++i) { Tone t; const float at = t0 + (float) i * grid; t.at = (int32_t) at; t.off = at - (float) t.at; t.p = pure (o[i]); t.len = grid * 0.97f; t.ins = r.id == Kiran ? iSitar : iBansuri; t.v = (i % cell == 0 ? 0.82f : 0.62f) * (0.9f + 0.2f * (float) i / (float) m); if (r.id == Arjun && i % 2) t.slur = true; if (g.chance (0.05f * ornNow) && grid > 0.9f) { t.how = mGamak; t.orn = 0.9f; } r.push (t); }
    }
    /** The same thing three times over. The last note of the third time is the one. */
    void threefold (Person& r)
    {
        if (tihai < 0) return; int8_t o[8]; const int land = gat.t[0].p; const int c = tihaiLen; int q = land; for (int i = c - 1; i >= 0; --i) { o[i] = (int8_t) q; q = (i % 3 == 1) ? below (q) : above (q); }
        const int span = tihaiLen + tihaiGap, sub = std::max (1, unit / 2); for (int w = 0; w < 3; ++w) for (int i = 0; i < c; ++i) { if (w == 2 && i == c - 1) break; Tone t; t.at = tihai + (w * span + i) * sub; t.p = pure (o[i]); t.len = (float) ((i == c - 1 ? tihaiGap + 1 : 1) * sub) * 0.95f; t.ins = r.id == Kiran ? iSitar : iBansuri; t.v = i == c - 1 ? 0.92f : 0.72f; r.push (t); }
    }
    /** The high strings four to a beat, with the tune picked out between them. */
    void jhala (Person& r, bool met)
    {
        auto& g = rng; const int L = cycleSteps(); int q = nearest (g.one ({ 0, 7, 12 })); const int kind = g.i (0, 1), stop = tihai >= 0 ? tihai - sam : L; for (int i = 0; i < stop; ++i) { const int j = kind ? i % 8 : i % 4; const bool tune = kind ? j == 0 || j == 3 || j == 6 : j == 0; if (r.id == Kiran && ! tune) { chikari (r, (float) (sam + i), j == 2 ? 0.46f : 0.38f); continue; } if (r.id == Arjun && i % 2) continue; if (i == 0 && met) q = gat.t[0].p; else if (tune) q = std::clamp (g.chance (0.6f) ? above (q) : below (q), -3, 17); Tone t; t.at = sam + i; t.p = pure ((float) nearest (q)); t.len = r.id == Arjun ? 1.9f : 1.8f; t.v = tune ? 0.84f : 0.6f; t.ins = r.id == Kiran ? iSitar : iBansuri; if (r.id == Arjun && ! tune) t.p = pure ((float) nearest (above (q))); r.push (t); }
    }
    /** The very last note, left to ring. */
    void last_ (const Rules&) { for (int i : { (int) Kiran, (int) Arjun }) if (able (i)) { Tone t; t.at = n; t.p = pure (gat.t[0].p); t.len = i == Kiran ? 20.0f : 14.0f; t.v = 0.9f; t.ins = i == Kiran ? iSitar : iBansuri; t.how = mVibrato; t.orn = 0.5f; p[i].push (t); if (i == Kiran) for (int c = 0; c < 3; ++c) chikari (p[i], (float) n + (float) c * 0.3f, 0.5f); } }
    /** A new cycle: who has the floor, and what they'll do with it. */
    void round (const Rules& k)
    {
        auto& g = rng; ornNow = k.orn / 55; const int L = cycleSteps(); tihai = -1; auto& a = p[Kiran]; auto& b = p[Arjun]; for (int i : { (int) Kiran, (int) Arjun }) p[i].clear();
        const bool final_ = laps + 1 >= until, both = able (Kiran) && able (Arjun); if (--turns <= 0) { turns = g.i (2, 5); if (both && cycle && ! landed) lead = lead == Kiran ? Arjun : Kiran; } if (! able (lead)) lead = able (Kiran) ? Kiran : Arjun;
        rate = part == cSlow ? (g.chance (0.4f) ? 2 : 1) : part == cMid ? (g.chance (0.35f) ? 2 : 1) : 1; const bool drum = solos_ > 0 && able (Dev); if (drum) --solos_; else if (part <= cMid && laps > 1 && ! final_ && able (Dev) && g.chance (0.08f)) solos_ = 2;
        // a tihai to finish: its length and its gaps have to come out on the one
        if (final_ || g.chance (part == cSlow ? 0.35f : 0.3f)) { const int sub = std::max (1, unit / 2); tihaiLen = g.i (3, 5); tihaiGap = g.i (1, 2); if (unit * beat().beats / sub < 2 * (tihaiLen + tihaiGap) + tihaiLen + 1) { tihaiLen = 2; tihaiGap = 0; } const int steps = (2 * (tihaiLen + tihaiGap) + tihaiLen - 1) * sub; if (steps < L) tihai = sam + L - steps; }
        const float bold = std::clamp (k.fire / 100 + p[lead].extra * 0.5f, 0.0f, 1.0f); const int j = cycle % 4; if (drum) doing = wLehra; else if (part == cJhala) doing = wTaan; else if (cycle == 0 || j == 0) doing = wGat; else if (j == 1 && part != cFast && laps > 1 && g.chance (0.5f)) doing = wAntara; else doing = g.chance (part == cSlow ? 0.25f + 0.45f * bold : part == cMid ? 0.35f + 0.55f * bold : 0.6f + 0.4f * bold) ? wTaan : part == cFast ? wGat : wWander;
        if (landed && ! drum && part != cJhala) doing = wGat; const bool met = landed; landed = false; if (! able (lead)) return; auto& r = p[lead]; auto& o = lead == Kiran ? b : a; const bool echoing = both && ! drum;
        if (nTheme) { say_ (r, (float) sam, theme, nTheme, 0.5f, 0.75f); r.last = theme[nTheme - 1]; nTheme = 0; doing = wWander; }
        else if (part == cJhala) { jhala (r, met); if (echoing && cycle % 2 == 0) lay (o, cycle % 4 == 0 ? gat : antara, 0.6f); }
        else if (doing == wGat || doing == wLehra) { lay (r, gat, doing == wLehra ? 0.55f : 0.76f); if (echoing && (part != cSlow || g.chance (0.5f))) lay (o, gat, 0.52f); }
        else if (doing == wAntara) { lay (r, antara, 0.8f); if (echoing && g.chance (0.4f)) lay (o, antara, 0.46f); }
        else if (doing == wTaan) { taan (r, part == cSlow ? (bold > 0.75f && g.chance (0.4f) && L <= 48 ? 0.5f : 1.0f) : part == cMid ? (g.chance (bold * 0.5f) ? 0.5f : 1.0f) : g.chance (0.35f + 0.5f * bold) ? 0.5f : 1.0f); }
        else wander (r);
        if (tihai >= 0 && doing != wLehra) { for (int i = 0; i < r.nq; ++i) if (r.q[i].at >= tihai) { r.nq = i; break; } threefold (r); if (final_ && echoing) { for (int i = 0; i < o.nq; ++i) if (o.q[i].at >= tihai) { o.nq = i; break; } threefold (o); } }
        for (int i : { (int) Kiran, (int) Arjun }) order (p[i]);
    }
    void echo (Person& r)
    {   // a few notes somebody suggested, moved to where the raga allows them
        nTheme = 0; for (int i = 0; i < r.nPhrase && nTheme < 8; ++i) { int q = (r.phrase[i] - tonic) % 12; if (q < 0) q += 12; q += r.phrase[i] - r.phrase[0] > 11 ? 12 : 0; q = nearest (q); if (nTheme == 0 || theme[nTheme - 1] != q) theme[nTheme++] = (int8_t) q; } if (carries (r.id)) { lead = r.id; turns = 3; if (! metric()) { r.clear(); r.nextAt = n; } }
    }

    // ---------------------------------------------------------------- the drone and the drums
    /** Four strings, over and over, in nobody's time but its own. When Meena's out, a little electric box does it for her, more quietly. */
    void drone (Events& out)
    {
        const int at = n % 26; const int i = at == 0 ? 0 : at == 7 ? 1 : at == 12 ? 2 : at == 18 ? 3 : -1; if (i < 0) return; const bool her = able (Meena), box = ! her && p[Meena].act != aArgue; if (! her && ! box) return;
        Event e; e.step = n; e.who = Meena; e.ins = iTanpura; e.len = 25; e.pitch (baseNote() + (i == 0 ? pure ((float) now().pa) - 12 : i == 3 ? -12 : 0)); e.vel = (uint8_t) ((her ? 74 : 44) + (i == 3 ? 8 : 0)); e.off = her ? rng.in (0, 0.25f) : 0; e.dull = her ? 0 : 0.35f; out.add (e);
    }
    void hit (Events& out, int s, float v, float off = 0, float bend = 0, float slow = 0.5f, int at = -1) { Event e; e.step = at < 0 ? n : at; e.off = off; e.who = Dev; e.ins = iTabla; e.note = (uint8_t) s; e.vel = (uint8_t) std::clamp ((int) std::lround (v * 127), 1, 127); e.len = 1; e.slide = bend; e.orn = slow; out.add (e); }
    void bol (Events& out, char c, float v, float off = 0)
    {
        auto& g = rng; const float b = g.chance (0.45f) ? g.in (1.5f, 5) : g.in (0, 1.2f), s = g.in (0.2f, 0.9f); switch (c)
        {
            case 'D': hit (out, tGe, v, off, b, s); hit (out, tNa, v, off); break; case 'H': hit (out, tGe, v * 0.95f, off, b, s); hit (out, tTin, v * 0.8f, off); break; case 'T': hit (out, tTin, v * 0.85f, off); hit (out, tKe, v * 0.3f, off); break; case 'N': hit (out, tNa, v * 0.9f, off); break;
            case 'K': hit (out, tKe, v * 0.8f, off); break; case 'G': hit (out, tGe, v * 0.8f, off, b, s); break; case 'U': hit (out, tTun, v * 0.85f, off); break; case 't': hit (out, tTe, v * 0.62f, off); break; case 'r': hit (out, tRe, v * 0.55f, off); break; case 'k': hit (out, tKe, v * 0.5f, off); break; default: break;
        }
    }
    void tabla (const Rules& k, Events& out)
    {
        const bool his = able (Dev), monkey = ! his && pet.act == mDrum && ! pet.going; if (! his && ! monkey) { if (p[Dev].act == aSulk && (n - sam) % (unit * 2) == 0) bol (out, 'K', 0.4f); return; }
        auto& g = rng; const int s = n - sam, L = cycleSteps(), b = s / unit, in = s % unit; const auto& T = beat(); const float base = (part == cSlow ? 0.66f : part == cMid ? 0.64f : 0.56f) * (0.9f + 0.2f * k.fire / 100) * (doing == wWander ? 0.88f : 1.0f);
        if (monkey) { if (in == 0 && g.chance (0.8f)) bol (out, g.chance (0.7f) ? T.bols[b] == 'R' ? 'N' : T.bols[b] : "DNUK"[g.i (0, 3)], g.in (0.4f, 0.8f), g.in (0, 0.45f)); return; }
        const bool solo = doing == wLehra || p[Dev].follow > bar(); (void) L;
        if (tihai >= 0 && n >= tihai && (solo || laps + 1 >= until || doing == wTaan))
        {   // with the others, three times
            const int sub = std::max (1, unit / 2), at = n - tihai, span = tihaiLen + tihaiGap; if (at % sub) { if (unit == 4 && g.chance (0.3f)) bol (out, 't', 0.6f); return; } const int j = (at / sub) % span; if (j < tihaiLen) bol (out, j == tihaiLen - 1 ? 'D' : j & 1 ? 't' : "GtkN"[j % 4], j == tihaiLen - 1 ? 0.95f : 0.7f); return;
        }
        if (solo)
        {   // a kayda: one pattern, turned over and doubled
            static constexpr const char* pat[4] = { "DDttDDTNNNttDDHN", "DttDttDDttDGTNKN", "DGrkttDGTNKNGtkN", "HNGHNGDGTNKTNGHN" }; const int w = (cycle / 2) % 4; const bool twice = cycle % 2 == 1 || unit == 1; const float grid = twice ? std::max (0.5f, unit / 4.0f) : std::max (1.0f, unit / 2.0f); for (float o = 0; o < 0.99f; o += grid) { const float x = ((float) s + o) / grid; if (std::abs (x - std::round (x)) > 0.01f) continue; int j = (int) std::lround (x); if (g.chance (0.08f)) j += 4; const char c = pat[w][j & 15]; bol (out, (j >> 4) & 1 && c == 'D' ? 'N' : c, (j % 4 == 0 ? 0.86f : 0.62f), o); if (grid >= 1) break; } return;
        }
        if (in == 0) { const char c = T.bols[b]; const float v = base * (b == 0 ? 1.22f : (T.claps >> b) & 1 ? 1.08f : 0.95f); if (c == 'R') { bol (out, 't', v); if (unit == 1) bol (out, 'k', v * 0.8f, 0.5f); } else bol (out, c, v); return; }
        // small strokes between the beats
        const char c = T.bols[b]; if (c == 'R' && (unit <= 2 || in < 4)) { bol (out, "trkt"[(unit == 2 ? in * 2 : in) % 4], base * 0.85f); return; } if (c == 'D' && b > 1 && tala == 3 && in == unit / 2) { bol (out, 'G', base * 0.8f); return; }
        if (unit == 4) { if (in == 2 && g.chance (rate == 2 ? 0.75f : 0.3f)) bol (out, g.chance (0.5f) ? 'G' : 'k', base * 0.55f); else if (rate == 2 && g.chance (b % 4 == 3 ? 0.8f : 0.22f)) bol (out, in == 1 ? 't' : 'r', base * 0.55f); } else if (unit == 2 && g.chance (b % 4 == 3 ? 0.6f : rate == 2 ? 0.4f : 0.14f)) { bol (out, g.chance (0.5f) ? 't' : 'G', base * 0.55f); if (g.chance (0.4f)) bol (out, 'r', base * 0.45f, 0.5f); }
    }
    void wild (Person& r, Events& out)
    {
        auto& g = rng; if (! g.chance (0.34f)) return; Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (70, 112); e.off = g.in (0, 0.5f); const float b = baseNote(); if (r.id == Dev) { bol (out, "DKGNt"[g.i (0, 4)], g.in (0.6f, 1)); return; }
        e.ins = r.id == Kiran ? iSitar : r.id == Arjun ? iBansuri : iTanpura; e.len = g.in (0.6f, 2); e.pitch (b + (r.id == Arjun ? 12.0f : r.id == Meena ? -5.0f : 0.0f) + (float) nearest (g.i (0, 12))); e.slide = g.in (-4, 4); e.how = mGamak; e.orn = 1.6f; out.add (e);
    }

    // ---------------------------------------------------------------- Chiku
    int loot = -1 /* which food he's got */, gone[kFoods] = {} /* not on the table until this bar */, stolen = 0;
    void flee() { pet.carrying = false; loot = -1; const int h = paws.i (0, 3); pet.legs = 10; pet.go (kHang[h][0], kHang[h][1], mHang); pet.mark = h; pet.until = bar() + 3; pet.since = bar(); }
    void petHides() { flee(); }
    void prod (const Rules& k, Events& out) { noise (out, xMonkey, 0.8f, 6, 70); if (pet.act == mDrum || pet.act == mPluck || k.pet == 0) flee(); else { pet.until = bar(); pet.next = 0; choose (k, paws.one ({ mClap, mCopy, mDrum, mPluck, mBell })); } }
    float kitX (int i) const { return (float) kCast[i].homeX + (i == Kiran ? 30.0f : i == Dev ? 20.0f : 26.0f); }
    void choose (const Rules& k, int t)
    {
        auto& g = paws; const int b = bar(); pet.since = b; pet.legs = g.chance (0.5f) ? 6 : 0; pet.count = 0; pet.until = b + g.i (3, 6); pet.clever = g.chance (0.5f); auto at = [&] (int room, float x, float up, int act) { pet.go (x, (float) kFloorY[kRoom[room].floor] - up, act); };
        switch (t)
        {
            case mHang: { const int h = g.i (0, 3); pet.mark = h; pet.go (kHang[h][0], kHang[h][1], mHang); break; } case mMango: { int c[kFoods], m = 0; for (int i = 0; i < kFoods; ++i) if (gone[i] <= b) c[m++] = i; if (! m) { choose (k, mHang); return; } loot = c[g.i (0, m - 1)]; at (rKitchen, kFoodX[loot], 22, mMango); pet.until = b + 1; break; }
            case mEat: { const int w = g.one ({ r0, r1, r2, rLounge, r3 }); at (w, w == r1 ? 352.0f : w == r3 ? 250.0f : w == rLounge ? 350.0f : 160.0f, 0, mEat); pet.legs = 8; pet.until = b + g.i (2, 4); break; } case mDrum: at (r3, able (Dev) ? kitX (Dev) + 14 : 312, 0, mDrum); pet.until = b + g.i (4, 8); break;
            case mPluck: at (r0, kitX (Kiran) + 10, 0, mPluck); break; case mClap: { const int w = g.one ({ r0, r2, r3 }); at (w, w == r3 ? 256.0f : 150.0f, 0, mClap); pet.until = b + g.i (5, 9); break; } case mCopy: { const int w = g.i (0, 3); pet.mark = w; at (kCast[w].room, (float) kCast[w].homeX - 30, 0, mCopy); break; }
            case mSleep: at (rLounge, 336, 16, mSleep); pet.until = b + g.i (6, 12); break; case mHammer: at (r3, 268, 0, mHammer); break; case mShawl: at (r2, 44, 0, mShawl); pet.until = b + g.i (6, 10); break; case mBell: at (rKitchen, 36, 0, mBell); break; case mFlute: at (r1, 366, 0, mFlute); break; default: at (g.one ({ rLounge, rKitchen }), g.chance (0.5f) ? 250.0f : 60.0f, 0, mSit); if (pet.wx[pet.nw - 1] < 200) { pet.wy[pet.nw - 1] = 230; pet.wx[pet.nw - 1] = 64; } else { pet.wy[pet.nw - 1] = 164; } break;
        }
        (void) k;
    }
    void petLife (const Rules& k, Events& out)
    {
        auto& g = paws; const int b = bar(); if (pet.going) return; if (b < pet.until) { if (pet.act == mClap && g.chance (0.1f) && able (Dev)) yap (p[Dev], 5); return; }
        if (pet.act == mMango && loot >= 0) { choose (k, mEat); return; } if (pet.act == mEat) { pet.act = mSit; pet.carrying = false; loot = -1; }     // off with it before anyone can stop him, and then it's gone
        if (pet.act == mDrum || pet.act == mPluck) pet.act = mSit; if (b < pet.next) return; pet.next = b + (k.pet == 0 ? g.i (6, 12) : k.pet == 1 ? g.i (2, 6) : g.i (0, 2)); const bool menace = k.pet == 2; if (metric() && ! able (Dev) && k.pet > 0 && g.chance (0.6f)) { choose (k, mDrum); return; }
        const float x = g.f(); int t = mSit; if (g.chance (k.pet == 0 ? 0.12f : menace ? 0.38f : 0.26f)) t = mMango; else if (k.pet == 0) t = g.one ({ mSit, mHang, mClap, mClap, mSleep, mCopy, mMango }); else if (x < (menace ? 0.6f : 0.35f)) t = g.one ({ mDrum, mPluck, mHammer, mFlute, mBell, mMango, mShawl }); else t = g.one ({ mSit, mHang, mHang, mClap, mCopy, mCopy, mMango, mShawl, mSleep }); if (t == mDrum && p[Dev].at == r3 && ! menace) t = mHammer; choose (k, t); (void) out;
    }
    void petArrives (const Rules&, Events& out)
    {
        auto& g = paws; pet.legs = 0; const int t = pet.act; auto tell = [&] (int i, int what) { if (p[i].act != aArgue && p[i].act != aWalk) yap (p[i], what); };
        switch (t)
        {
            case mHang: note (dPet, mHang, 0); if (g.chance (0.5f)) noise (out, xMonkey, 0.5f, 6, (float) g.i (68, 74)); break; case mMango: note (dPet, mMango, loot); pet.carrying = true; ++stolen; gone[loot] = bar() + g.i (12, 24); noise (out, xMonkey, 0.5f, 6, 72); pet.until = bar() + 1; for (int i = 0; i < 4; ++i) if (p[i].at == rKitchen) tell (i, 1); break; case mDrum: note (dPet, mDrum, 0); if (able (Dev)) { tell (Dev, 0); p[Dev].bored = std::min (1.0f, p[Dev].bored + 0.1f); } drums = pet.until; break;
            case mPluck: note (dPet, mPluck, Kiran); if (able (Kiran)) tell (Kiran, 2); break; case mClap: note (dPet, mClap, 0); break; case mCopy: note (dPet, mCopy, pet.mark); if (able (pet.mark)) tell (pet.mark, 3); break; case mSleep: note (dPet, mSleep, 0); break; case mHammer: note (dPet, mHammer, Dev); pet.carrying = true; if (p[Dev].at == r3) { tell (Dev, 4); p[Dev].cross = std::min (1.0f, p[Dev].cross + 0.15f); } break;
            case mShawl: note (dPet, mShawl, Meena); if (p[Meena].at == r2) tell (Meena, 6); break; case mEat: note (dPet, mEat, loot); break; case mBell: note (dPet, mBell, 0); break; case mFlute: note (dPet, mFlute, Arjun); if (p[Arjun].at == r1) tell (Arjun, 7); break; default: pet.carrying = false; break;
        }
    }
    /** What he plays is real, and goes out as MIDI on the owner's part. */
    void petMusic (const Rules&, Events& out)
    {
        if (pet.going) return; auto& g = paws; const float b = baseNote(); switch (pet.act)
        {
            case mPluck: if (n % 4 == 2 && g.chance (0.4f)) { Event e; e.step = n; e.off = g.in (0, 0.4f); e.who = Kiran; e.ins = able (Kiran) ? iChikari : iSitar; e.len = 4; e.vel = (uint8_t) g.i (44, 84); e.pitch (b + pure ((float) nearest (g.i (0, 14)))); out.add (e); } break;
            case mDrum: if (! metric() && g.chance (0.12f)) bol (out, "DNTG"[g.i (0, 3)], g.in (0.3f, 0.7f), g.in (0, 0.5f)); break; case mFlute: if (n % 16 == 4 && g.chance (0.6f)) { Event e; e.step = n; e.who = Arjun; e.ins = iBansuri; e.len = g.in (1, 4); e.vel = 58; e.pitch (b + 24 + (float) g.i (-3, 5) + 0.35f); e.how = mGamak; e.orn = 1.2f; if (! able (Arjun)) out.add (e); else noise (out, xSqueak, 0.4f, 3, 80); } break;
            case mClap: if (metric() && (n - sam) % unit == 0) { const int k = (n - sam) / unit; if ((beat().claps >> k) & 1) { noise (out, xThud, 0.5f, 1); ++pet.count; } } break; case mBell: if (n % 8 == 0 && pet.count < 3) { ++pet.count; noise (out, xSqueak, 0.25f, 2, 91); } break; default: if (g.chance (0.0012f)) noise (out, xMonkey, 0.35f, 6, (float) g.i (66, 74)); break;
        }
    }
    float ornNow = 1;
    template <typename B> static void dress (B& b, const House& h) { const float base = h.baseNote(); b.sa = base + 12; if (b.sa > 66) b.sa -= 12; int q = 6; for (float& u : b.under) { do ++q; while (! has (h.now().dn, q)); u = base + pure ((float) q); } }
};
} // namespace ravi
