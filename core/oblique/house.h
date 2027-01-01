// The Oblique house: an old coastguard cottage on the Northumberland shore, four people with tape loops, a deck of cards and a cat.
//
// The music is loops of different lengths going round at once, so they hardly ever line up the same way twice. A loop doesn't need
// anybody beside it: people start one and wander off, and it plays on until it fades.
//
// Nothing here knows about audio, JUCE or real time. The house moves on one sixteenth at a time, and everything that happens
// follows from four things: the seed, the memory it started the day with, the house rules (the knobs) and the log of requests.
#pragma once
#include "cards.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace oblique
{
enum Who { Hilda, Aidan, Nell, Wilf, kPeople, Sea = kPeople, kParts };   // the shore outside is a fifth part
enum Room { rmHilda, rmAidan, rmNell, rSea, rKitchen, rmWilf, kRooms, rNowhere = -1 };
enum Act { aPlay, aSulk, aArgue, aReady, aWalk, aSit /* in the sea room */, aKitchen, aVisit, aDraw, /* and the cat's own: */ cSit, cSleep, cPerch, cStroll, cBat, cStare, cMug, cEat, cOut, cGift, cHide, cZoom, aTidy /* somebody has to */ };
enum Plan { pNone, pJam, pArgue, pFiddle };
enum Ask { qNote, qLoop, qFuller, qSparser, qBreak, qBack, qStir, qPeace, qCard, qCat, qDeal /* turn one over yourself, or hand over the one you've got */, kAsks };
enum Say { sNone, sYes, sNo, sLater, sBored, sStay, sSea, sKitchen, sRow, sSorry, sSulk, sDone, sVisit, sLike, sNotNow, sWhat, sStayOut, sDraw, sPuzzled, sOff, sKeep, sTape, sMug, sEaten, sGift, sSpace, sBones, kSays };
enum DiaryLine { dUp, dKettle, dSea, dFiddle, dDropIn, dOffToSee, dBored, dRow, dMadeUp, dStormed, dSulkOver, dBack, dShared, dMoves, dYes, dToDeck, dCard, dCardOver, dWeather, dPerch, dOff, dKept, dStroll, dBat, dStare, dMug, dEaten, dFish, dZoom, dNap, dSpace, dLanded, dOldLoop, kDiaryLines, dDealt, dGiven, dBones, dTidy };

inline constexpr int kFloorY[3] = { 230, 164, 98 };
struct RoomInfo { int floor, side; };
inline constexpr RoomInfo kRoom[kRooms] = { { 2, 0 }, { 2, 1 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } };
struct Cast { const char* name; const char* ins; const char* kit; int room, homeX, perchX /* where the cat fits */, perchUp /* and how high */; float stub, temper, span; int low, octaves; };
inline constexpr Cast kCast[kPeople] = {
    { "Hilda", "Felt piano", "the piano", rmHilda, 92, 118, 33, 0.35f, 0.35f, 1.1f, 57, 2 },
    { "Aidan", "Tape voices", "the tapes", rmAidan, 306, 346, 36, 0.3f, 0.4f, 1.2f, 53, 2 },
    { "Nell", "Glass and bells", "the bells", rmNell, 92, 116, 21, 0.4f, 0.6f, 0.85f, 67, 2 },
    { "Wilf", "Drones", "the drones", rmWilf, 300, 330, 21, 0.75f, 0.45f, 1.4f, 33, 1 }
};
inline constexpr float kDeckX = 262, kMugX = 128, kTapeX = 268;
inline constexpr int kBeam = 40;                                          // sixteenths between flashes of the lighthouse

struct ModeInfo { const char* name; int8_t n[7]; };
inline constexpr int kModes = 6;
inline constexpr ModeInfo kMode[kModes] = { { "Lydian", { 0, 2, 4, 6, 7, 9, 11 } }, { "major", { 0, 2, 4, 5, 7, 9, 11 } }, { "Mixolydian", { 0, 2, 4, 5, 7, 9, 10 } }, { "Dorian", { 0, 2, 3, 5, 7, 9, 10 } }, { "minor", { 0, 2, 3, 5, 7, 8, 10 } }, { "Phrygian", { 0, 1, 3, 5, 7, 8, 10 } } };
/** Which steps of the scale are in the air just now, and which of them it rests on. They move like weather, sharing most of their notes. */
struct Field { int root, mask; };
inline constexpr int kFields = 6;
inline constexpr Field kField[kFields] = { { 0, 0x37 }, { 5, 0x35 }, { 3, 0x3D }, { 4, 0x73 }, { 1, 0x3B }, { 2, 0x76 } };
inline constexpr int kDrift[kFields][3] = { { 1, 2, 3 }, { 0, 2, 5 }, { 0, 1, 4 }, { 0, 1, 5 }, { 2, 3, 0 }, { 1, 3, 0 } };
inline constexpr int kPrime[] = { 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 107, 113, 127, 137, 149 };

struct Rng
{
    uint64_t s = 1;
    void seed (uint64_t v) { v = (v ^ (v >> 31) ^ 0x5DEECE66Dull) * 0xD6E8FEB86659FD93ull; v = (v ^ (v >> 32)) * 0xD6E8FEB86659FD93ull; s = v ^ (v >> 32); }
    uint32_t next() { s += 0x9E3779B97F4A7C15ull; uint64_t z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (uint32_t) ((z ^ (z >> 31)) >> 32); }
    float f() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float in (float a, float b) { return a + f() * (b - a); }
    int i (int a, int b) { return a + (int) (next() % (uint32_t) (b - a + 1)); }
    bool chance (float p) { return f() < p; }
    int one (std::initializer_list<int> a) { return *(a.begin() + next() % (uint32_t) a.size()); }
};

struct Tone { int16_t at = 0; int8_t deg = 0; float off = 0, v = 0.6f, len = 8; };
/** One piece of tape: a few notes, and how long it is before they come round again. */
struct Strand { static constexpr int kTones = 5; int8_t n = 0; int16_t period = 64, phase = 0; Tone t[kTones]; };
struct Loop { static constexpr int kStrands = 4; int8_t n = 0, patch = 0; float bright = 0.5f; Strand s[kStrands]; };

struct Memory
{
    int night = 1;
    float bond[kPeople][kPeople] = {};
    float cross[kPeople] = { 0.1f, 0.1f, 0.1f, 0.1f };
    bool hasLoop[kPeople] = {}; Loop loop[kPeople];                       // the last one each made that went down well
    float warm[kPeople] = { 0.5f, 0.5f, 0.5f, 0.5f };                     // how comfortable the cat has found each instrument
};
/** mode: 0 lets it drift, 1 upwards is one of kMode. cat: 0 a good cat, 1 himself, 2 a menace. */
struct Rules { float obey = 55, span = 45, social = 40, temper = 25, evolve = 40, fuller = 45, cards = 50; int key = 2, mode = 0, cat = 1; };

struct Request { int32_t step = 0; uint8_t kind = 0, who = 0, note = 0, vel = 100, fromMidi = 0; };
struct Log
{
    static constexpr int kMax = 2048; Request r[kMax]; int n = 0;
    int find (int step) const { int a = 0, b = n; while (a < b) { const int m = (a + b) / 2; if (r[m].step < step) a = m + 1; else b = m; } return a; }
    bool add (const Request& q) { if (n >= kMax) return false; const int i = find (q.step + 1); std::memmove (r + i + 1, r + i, sizeof (Request) * (size_t) (n - i)); r[i] = q; ++n; return true; }
    bool dropMidi (int step) { bool any = false; for (int i = find (step); i < n && r[i].step == step;) { if (r[i].fromMidi) { std::memmove (r + i, r + i + 1, sizeof (Request) * (size_t) (n - i - 1)); --n; any = true; } else ++i; } return any; }
};

/** One thing played. Times are in sixteenths, so tempo never matters here. */
struct Event
{
    int32_t step = 0; float off = 0, len = 1; uint8_t who = 0, note = 60, vel = 100; int8_t patch = 0; bool fx = false, back = false /* swells in and stops dead */;
    float bright = 0.5f, soft = 0 /* a slower start */, wow = 0 /* how badly the tape is running */, bend = 0;
};
struct Events { static constexpr int kMax = 128; Event e[kMax]; int n = 0; void add (const Event& x) { if (n < kMax) e[n++] = x; } };
enum Noise { nSlam, nSmash, nMeow, nPurr, nHorn, nFlip };

struct Way { int16_t x = 0; int8_t climb = 0; };
struct Body
{
    float x = 130, cl = 0; int f = 0, act = aKitchen, then = aKitchen, at = rKitchen, to = rKitchen, dir = 1, nw = 0; Way w[8];
    void shift() { for (int i = 1; i < nw; ++i) w[i - 1] = w[i]; --nw; }
    float drawX() const { return cl > 0 && nw ? (w[0].climb > 0 ? 191 + 28 * cl : 219 - 28 * cl) : x; }
    float drawY() const { return (float) kFloorY[f] - (cl > 0 && nw ? 66 * cl * w[0].climb : 0); }
};
struct Person : Body
{
    int id = 0, since = 0, until = 0, follow = 0, host = 0, plan = pNone;
    float bored = 0, cross = 0, extra = 0, air = 0 /* how loud the loop is: it fades when nobody's there */;
    bool forced = false, sulky = false, took = false, alone = false /* the loop is running by itself */;
    int key = -1, nTones = 0, tones[6] = {}, nPhrase = 0, phrase[8] = {}, phraseStep = -999;
    int laterBar = 0, laterKind = -1, say = sNone, sayPick = 0, sayUntil = 0;
    int card = -1, cardUntil = 0, held = -1 /* drawn, but not back at the instrument yet */, lastCard = 0, avoid = -1, wrong = -99, echo = -1, waitUntil = 0;
    Loop loop;
};
/** Dinah, who was Cuddy until 0.9.0. He has his own dice, so whatever he does only changes the people's day where he gets in the way. */
struct Cat : Body { int until = 0, next = 6, perch = -1, mark = -1, legs = 0, deg[3] = {}, held = 0, paw = 0, since = 0; bool fish = false; };
/** What's left of a fish. */
struct Bones { float x = 0; int room = -1 /* or -1: none */, since = 0; };
struct Row { int a = -1, b = -1, until = 0; bool on = false; };
struct Diary { int bar = 0, line = -1, a = 0, b = 0; };

class House
{
public:
    static constexpr int kDiary = 6;
    Rng rng, paws; int n = 0, key = 2, mode = 0, field = 0, fieldAt = 0, nDiary = 0;
    Person p[kPeople]; Cat cat; Row row[2]; Diary diary[kDiary]; Memory mem;
    Bones bones[3]; int tidier = -1, tidying = 0, fishEaten = 0, tidied = 0; int dealt = -1 /* the card in your hand */, given = 0, gaveTo = 0, gave = -1; int shown = -1, shownBy = 0 /* 4 is you */, shownAt = -999, deck[10] = {}, dark = 0, open = 0, cup = 0, ship = 0, space = 0, tangled = 0, hush = 0;     // bars until which each of these lasts
    int thrown = 0;                                                       // which mug is on the floor

    int bar() const { return n >> 4; }
    bool sounding (int i) const { return p[i].loop.n > 0 && p[i].air > 0.04f; }
    bool there (int i) const { return p[i].act == aPlay || p[i].act == aSulk || p[i].act == aArgue; }
    bool mad (int i) const { return p[i].act == aArgue; }
    bool inSpace() const { return bar() < space; }
    bool lamp() const { return n % kBeam < 6; }

    /** A step of the scale, moved to the nearest one that's in the air. */
    int snap (int d) const { const int m = kField[field].mask; auto ok = [m] (int x) { return ((m >> (((x % 7) + 7) % 7)) & 1) != 0; }; for (int a : { 0, -1, 1, -2, 2 }) if (ok (d + a)) return d + a; return d; }
    int pitch (int who, int d) const
    {
        const auto& r = p[who]; d = snap (d); if (r.avoid >= 0 && ((d % 7) + 7) % 7 == r.avoid) d = snap (d + 2); const int o = (int) std::floor (d / 7.0), k = r.key >= 0 ? r.key : key;
        int q = kCast[who].low + ((k - kCast[who].low) % 12 + 12) % 12 + kMode[mode].n[d - 7 * o] + 12 * o;
        if (r.nTones > 1) { int best = q, far = 99; for (int i = 0; i < r.nTones; ++i) for (int a = -12; a <= 12; ++a) if (((q + a) % 12 + 12) % 12 == (r.key + r.tones[i]) % 12 && std::abs (a) < far) { far = std::abs (a); best = q + a; } q = best; }
        return q;
    }

    void reset (uint32_t seed, const Memory& m, const Rules& k)
    {
        *this = House(); mem = m; rng.seed (seed); paws.seed (seed * 31u + 17u); key = keyKnob = k.key; modeKnob = k.mode; mode = k.mode ? std::min (k.mode - 1, kModes - 1) : rng.one ({ 0, 0, 1, 3 }); fieldAt = rng.i (10, 20); for (int& d : deck) d = -1;
        for (int i = 0; i < kPeople; ++i)
        {
            auto& r = p[i]; r.id = i; r.x = (float) kCast[i].homeX; r.at = kCast[i].room; r.f = kRoom[r.at].floor; r.act = aPlay; r.cross = m.cross[i]; r.bored = i == Wilf ? 0.0f : 0.15f;
            if (m.hasLoop[i] && rng.chance (0.3f)) r.loop = m.loop[i]; else fresh (r, k);
        }
        // The drone comes up first, then the tapes. The other two are looking at the sea.
        p[Wilf].air = 0.35f; put (p[Hilda], rSea, aSit); p[Hilda].until = rng.i (2, 4); put (p[Nell], rKitchen, aKitchen); p[Nell].until = rng.i (4, 8); p[Hilda].loop.n = p[Nell].loop.n = 0;
        cat.x = 146; cat.act = cSleep; cat.until = paws.i (3, 6); cat.next = cat.until; note (dUp, 0, 0);
    }
    Memory remember() const
    {
        Memory m = mem; ++m.night; for (int i = 0; i < kPeople; ++i) { m.cross[i] = p[i].cross * 0.5f; for (int j = 0; j < kPeople; ++j) m.bond[i][j] *= 0.9f; } return m;
    }

    void step (const Rules& k, const Log& log, Events& out)
    {
        for (int i = log.find (n); i < log.n && log.r[i].step == n; ++i) ask (log.r[i], k, out);
        walkAll (k, out); if ((n & 15) == 0) onBar (k, out);
        for (auto& r : p)
        {   // loops come up slowly, and fade more slowly still once nobody is minding them
            const float to = r.loop.n == 0 ? 0.0f : r.alone && bar() > r.until + 6 ? 0.0f : r.act == aSulk ? 0.4f : 1.0f; r.air += (to - r.air) * (to > r.air ? 0.02f : 0.012f);
            if (to == 0 && r.air < 0.02f && r.loop.n) { r.air = 0; if (r.alone) r.loop.n = 0; }
        }
        play (k, out); catPlays (k, out); ++n;
    }

private:
    void note (int line, int a, int b) { if (nDiary == kDiary) { for (int i = 1; i < kDiary; ++i) diary[i - 1] = diary[i]; --nDiary; } diary[nDiary++] = { bar() + 1, line, a, b }; }
    void speak (Person& r, int what, int steps = 14) { r.say = what; r.sayPick = (int) (rng.next() & 0xffff); r.sayUntil = n + steps; }
    void bond (int a, int b, float d) { const float v = std::clamp (mem.bond[a][b] + d, -1.0f, 1.0f); mem.bond[a][b] = mem.bond[b][a] = v; }
    static float spot (int room, int id) { constexpr float kit[4] = { 60, 82, 142, 164 }, sea[4] = { 292, 308, 324, 340 }; return room == rSea ? sea[id] : kit[id]; }
    void put (Person& r, int room, int act) { r.at = room; r.f = kRoom[room].floor; r.x = spot (room, r.id); r.act = act; }
    float full (const Person& r, const Rules& k) const { return std::clamp (k.fuller / 100 + r.extra, 0.03f, 1.0f); }
    static void noise (Events& out, int n, int what, float v, int who = Sea, float len = 4, float pitch = 60) { Event e; e.step = n; e.who = (uint8_t) who; e.note = (uint8_t) what; e.fx = true; e.vel = (uint8_t) (v * 127); e.len = len; e.bend = pitch; out.add (e); }

    // ---- what each of them would put on a loop, left alone
    int length (float d) { constexpr int c = (int) (sizeof (kPrime) / sizeof (int)); const float x = std::clamp (rng.f() * 0.55f + (1 - d) * 0.5f, 0.0f, 0.999f); return kPrime[(int) (x * c)]; }
    void strand (Strand& s, int who, float d)
    {
        auto& g = rng; s = Strand(); s.period = (int16_t) length (d); const int top = 7 * kCast[who].octaves; auto tone = [&] (int i, int at, int deg, float v, float len) { auto& t = s.t[i]; t.at = (int16_t) at; t.deg = (int8_t) std::clamp (deg, -3, top + 4); t.off = g.in (0, 0.9f); t.v = v; t.len = len; };
        if (who == Hilda)
        {   // a few notes, unhurried, then nothing
            s.n = (int8_t) g.i (1, d > 0.5f ? 4 : 3); int at = 0, deg = g.i (0, top - 1); for (int i = 0; i < s.n; ++i) { tone (i, at, deg, g.in (0.38f, 0.72f), g.in (10, 22)); at += g.one ({ 3, 4, 4, 6, 7, 9 }); deg += g.one ({ -4, -2, -1, 1, 2, 2, 4 }); }
        }
        else if (who == Aidan) { s.n = 1; s.period = (int16_t) std::max<int> (s.period, 47); tone (0, 0, g.i (0, top - 1), g.in (0.5f, 0.75f), g.in (14, 30)); }                                              // one long sung note to a loop
        else if (who == Nell)
        {
            s.n = (int8_t) g.i (1, d > 0.4f ? 5 : 2); int at = 0, deg = g.i (0, top); const int way = g.chance (0.6f) ? -1 : 1; for (int i = 0; i < s.n; ++i) { tone (i, at, deg, g.in (0.3f, 0.6f), g.in (8, 18)); at += g.one ({ 1, 2, 2, 3, 5 }); deg += way * g.one ({ 1, 2, 2, 3 }); }
        }
        else { s.n = 1; s.period = (int16_t) std::max<int> (s.period, 71); tone (0, 0, g.one ({ 0, 0, 4, 7, 2 }), g.in (0.6f, 0.85f), (float) s.period * g.in (0.55f, 0.95f)); }
        while (s.n > 1 && s.t[s.n - 1].at >= s.period - 2) --s.n; s.phase = (int16_t) g.i (0, s.period - 1);
    }
    void fresh (Person& r, const Rules& k)
    {
        auto& g = rng; const float d = full (r, k); auto& l = r.loop; l = Loop(); l.patch = (int8_t) (r.id == Aidan ? g.i (0, 2) : g.chance (0.6f) ? 0 : 1); l.bright = g.in (0.25f, 0.75f); l.n = (int8_t) std::clamp ((int) std::lround (0.6f + d * 3.2f + g.in (-0.5f, 0.6f)), 1, r.id == Wilf ? 2 : Loop::kStrands);
        for (int i = 0; i < l.n; ++i) strand (l.s[i], r.id, d); if (r.id == Wilf) { l.s[0].t[0].deg = 0; }
        // the first of them comes in soon, so that starting a loop sounds like something happening
        l.s[0].phase = (int16_t) ((n + g.i (2, 12)) % l.s[0].period);
    }
    void mutate (Person& r, const Rules& k)
    {
        auto& g = rng; auto& l = r.loop; if (l.n == 0) return; auto& s = l.s[g.i (0, l.n - 1)]; const int w = g.i (0, 5);
        if (w == 0) strand (s, r.id, full (r, k)); else if (w == 1) { const int was = s.period; s.period = (int16_t) std::max (length (full (r, k)), (int) s.t[s.n - 1].at + 3); s.phase = (int16_t) (s.phase % s.period); if (r.id == Wilf) s.t[0].len *= (float) s.period / (float) was; }
        else if (w == 2) l.bright = std::clamp (l.bright + g.in (-0.25f, 0.25f), 0.1f, 0.95f); else { auto& t = s.t[g.i (0, s.n - 1)]; t.deg = (int8_t) std::clamp (t.deg + g.one ({ -2, -1, 1, 2 }), -3, 7 * kCast[r.id].octaves + 4); }
    }
    /** A friendly visit: a strand of the visitor's tape gets spliced into the host's. */
    void splice (Person& h, const Person& v)
    {
        if (v.loop.n == 0 || h.loop.n == 0) return; auto& g = rng; const auto& from = v.loop.s[g.i (0, v.loop.n - 1)]; auto& to = h.loop.s[h.loop.n < (h.id == Wilf ? 2 : Loop::kStrands) ? h.loop.n++ : g.i (0, h.loop.n - 1)]; to = from; const int top = 7 * kCast[h.id].octaves;
        for (int i = 0; i < to.n; ++i) { while (to.t[i].deg > top) to.t[i].deg = (int8_t) (to.t[i].deg - 7); if (h.id == Aidan || h.id == Wilf) to.t[i].len = std::max (to.t[i].len, 16.0f); else to.t[i].len = std::min (to.t[i].len, 24.0f); } if (h.id == Wilf) to.n = 1;
        mem.loop[h.id] = h.loop; mem.hasLoop[h.id] = true; note (dShared, h.id, v.id);
    }

    // ---- getting about. Speeds are per sixteenth, so they walk in time.
    static void go (Body& r, int room, float x, int then)
    {
        const bool keep = r.cl > 0 && r.nw > 0; const Way first = r.w[0]; int f = r.f; r.nw = 0;
        if (keep) { r.w[r.nw++] = first; f += first.climb; }
        while (f != kRoom[room].floor) { const int d = kRoom[room].floor > f ? 1 : -1; r.w[r.nw++] = { (int16_t) (d > 0 ? 191 : 219), 0 }; r.w[r.nw++] = { 0, (int8_t) d }; f += d; }
        r.w[r.nw++] = { (int16_t) x, 0 }; r.act = aWalk; r.then = then; r.to = room; r.at = rNowhere;
    }
    static bool walk (Body& r, float speed)
    {
        if (r.act != aWalk) return false;
        if (r.nw)
        {
            const Way w = r.w[0];
            if (w.climb) { r.cl += speed / 50; r.dir = w.climb; if (r.cl >= 0.999f) { r.f += w.climb; r.x = w.climb > 0 ? 219.0f : 191.0f; r.cl = 0; r.shift(); } }
            else { const float d = w.x - r.x; if (std::abs (d) > 0.01f) r.dir = d > 0 ? 1 : -1; if (std::abs (d) <= speed) { r.x = w.x; r.shift(); } else r.x += d > 0 ? speed : -speed; }
        }
        if (r.nw) return false; r.at = r.to; r.act = r.then; return true;
    }
    void walkAll (const Rules& k, Events& out) { for (auto& r : p) if (walk (r, 6.0f)) arrive (r, out); if (walk (cat, cat.legs > 0 ? 17.0f : cat.fish ? 9.0f : 7.0f)) catArrives (k, out); }
    void home (Person& r) { go (r, kCast[r.id].room, (float) kCast[r.id].homeX, aReady); }
    void setOff (Person& r) { r.alone = r.loop.n > 0; r.until = bar() + 4; }
    bool deckFree() const { for (auto& r : p) if (r.act == aDraw || (r.act == aWalk && r.then == aDraw)) return false; return true; }
    void toDeck (Person& r) { setOff (r); note (dToDeck, r.id, 0); go (r, rSea, kDeckX, aDraw); }
    void arrive (Person& r, Events& out)
    {
        const int b = bar();
        if (r.act == aSit || r.act == aKitchen) { r.until = b + rng.i (4, 10); speak (r, r.act == aSit ? sSea : sKitchen); r.dir = r.act == aSit ? 1 : r.id < 2 ? 1 : -1; note (r.act == aSit ? dSea : dKettle, r.id, 0); }
        else if (r.act == aTidy) { r.dir = -1; r.until = b + 1; }
        else if (r.act == aDraw) { r.dir = -1; r.until = b + 2; turnOver (r, out); }
        else if (r.act == aVisit)
        {
            auto& h = p[r.host]; r.dir = kCast[h.id].homeX > r.x ? 1 : -1; if (h.at != kCast[h.id].room) { r.plan = pFiddle; r.until = b + 3; note (dFiddle, r.id, h.id); return; }
            if (r.plan != pArgue) r.plan = rng.chance (temperNow * (0.25f + 0.5f * kCast[r.id].temper + (r.cross + h.cross) * 0.6f) * (1 - mem.bond[r.id][h.id])) ? pArgue : pJam;
            r.until = b + (r.forced ? 1 : rng.i (3, 6)); r.forced = false; speak (r, sVisit); note (dDropIn, r.id, h.id);
        }
        else r.dir = 1;
    }
    void visit (Person& r, Person& h, bool angry)
    {
        setOff (r); r.host = h.id; r.plan = angry ? pArgue : pNone; r.forced = angry; const int s = kRoom[kCast[h.id].room].side; go (r, kCast[h.id].room, (float) (kCast[h.id].homeX + (s ? -32 - r.id * 5 : -26 - r.id * 4)), aVisit);
    }
    void leave (Person& r, const Rules& k, int where = rNowhere)
    {
        speak (r, sBored); if (where == rNowhere && deckFree() && rng.chance (0.7f * k.cards / 100)) { toDeck (r); return; }
        if (where == rNowhere && rng.chance (0.1f + 0.8f * k.social / 100))
        {
            float w[kPeople] = {}, sum = 0; for (int j = 0; j < kPeople; ++j) if (j != r.id && (p[j].act == aPlay || p[j].act == aSulk)) sum += w[j] = 1.05f + 0.8f * mem.bond[r.id][j];
            if (sum > 0) { float x = rng.f() * sum; int last = 0; for (int j = 0; j < kPeople; ++j) { if (w[j] <= 0) continue; last = j; if ((x -= w[j]) <= 0) break; } note (dOffToSee, r.id, last); visit (r, p[last], false); return; }
        }
        setOff (r); const int w = where == rNowhere ? rng.one ({ rSea, rSea, rKitchen }) : where; note (dBored, r.id, 0); go (r, w, spot (w, r.id), w == rSea ? aSit : aKitchen);
    }
    void fight (Person& a, Person& b)
    {
        for (auto* r : { &a, &b }) { r->act = aArgue; r->nw = 0; r->cl = 0; r->follow = 0; r->cross = 1; drop (*r); } a.dir = b.x >= a.x ? 1 : -1; b.dir = -a.dir; bond (a.id, b.id, -0.1f);
        for (auto& q : row) if (! q.on) { q = { a.id, b.id, bar() + rng.i (3, 6), true }; break; } note (dRow, a.id, b.id); if (! inSpace()) { cat.perch = -1; cat.legs = 0; cat.fish = false; go (cat, rKitchen, 40, cHide); }
    }
    void settle (Row& w, bool peace, const Rules&, Events* out)
    {
        w.on = false; auto& a = p[w.a]; auto& b = p[w.b]; const bool ok = peace || rng.chance (std::clamp (0.5f + 0.3f * mem.bond[a.id][b.id], 0.1f, 0.9f)); bond (a.id, b.id, ok ? 0.25f : -0.2f);
        if (ok) { for (auto* r : { &a, &b }) { r->cross = 0.1f; speak (*r, sSorry); } splice (b, a); note (dMadeUp, a.id, b.id); } else { if (out) noise (*out, n, nSlam, 0.8f); note (dStormed, a.id, b.id); }
        for (auto* r : { &a, &b }) { r->bored = 0.15f; if (! ok) { r->sulky = true; speak (*r, sSulk); } if (r->at == kCast[r->id].room) { r->act = ok ? aPlay : aSulk; r->until = bar() + 8; r->sulky = false; r->alone = false; } else home (*r); }
    }

    // ---- the cards
    /** Someone turns a card over at the table. What's asked of everyone starts now; the rest waits until they're back at their instrument. */
    void turnOver (Person& r, Events& out) { const int c = fromTheTop(); show (c, r.id, out); r.held = c; r.lastCard = bar(); speak (r, rng.chance (0.3f) ? sPuzzled : sDraw, 24); note (dCard, r.id, c); everybody (c); }
    /** One that hasn't been out lately. */
    int fromTheTop() { auto& g = rng; int c = 0; for (int tries = 0; tries < 40; ++tries) { c = g.i (0, kCards - 1); bool had = false; for (int d : deck) had |= d == c; if (! had) break; } for (int i = 9; i > 0; --i) deck[i] = deck[i - 1]; deck[0] = c; return c; }
    void show (int c, int by, Events& out) { shown = c; shownBy = by; shownAt = n; noise (out, n, nFlip, 0.5f); }
    /** You turn one over, and it stays in your hand until you give it to somebody. */
    void deal (Events& out) { dealt = fromTheTop(); show (dealt, 4, out); note (dDealt, 0, dealt); }
    /** They always take it. If they're at their instrument they start at once, and if they aren't, they go back to it. */
    bool give (Person& r, const Rules& k)
    {
        if (dealt < 0) return false; if (r.act == aArgue) { speak (r, sNotNow); return false; } const int c = dealt; dealt = -1; ++given; gaveTo = r.id; gave = c; r.lastCard = bar(); r.cross = std::max (0.0f, r.cross - 0.1f); note (dGiven, r.id, c); speak (r, rng.chance (0.3f) ? sPuzzled : sDraw, 24); if (r.follow) { r.follow = 0; r.key = -1; r.nTones = 0; r.extra = 0; }
        if (kCard[c].everyone) { everybody (c); if (r.act == aPlay) { r.card = c; r.cardUntil = bar() + 8; } return true; } if (r.act == aPlay) { drop (r); begin (r, c, k); return true; } r.held = c; if (r.act == aSulk) { r.sulky = false; r.act = aReady; } else if (r.act != aReady && ! (r.act == aWalk && r.then == aReady)) home (r); return true;
    }
    /** What some cards ask of the whole house, whoever turned them over. */
    void everybody (int c)
    {
        auto& g = rng; const int b = bar();
        switch (c)
        {
            case cdDoor: open = b + g.i (12, 20); break;
            case cdDisagree: for (auto& q : p) for (int i = 0; i < q.loop.n; ++i) { auto& s = q.loop.s[i]; s.period = (int16_t) std::max (length (0.5f), (int) s.t[s.n - 1].at + 3); s.phase = (int16_t) g.i (0, s.period - 1); } break;
            case cdDark: dark = b + g.i (12, 20); break;
            case cdWeather: weather (true); break;
            case cdCup: cup = b + g.i (6, 10); break;
            case cdShip: ship = b + g.i (10, 16); break;
            default: break;
        }
        if (kCard[c].everyone) for (auto& q : p) if (q.act == aPlay && q.card < 0) { q.card = c; q.cardUntil = c == cdDoor ? open : c == cdDark ? dark : c == cdCup ? cup : c == cdShip ? ship : b + 6; }
    }
    /** Back at the instrument, doing what the card said, or what they've decided it means. */
    void begin (Person& r, int c, const Rules& k)
    {
        auto& g = rng; auto& l = r.loop; const int b = bar(); r.card = c; r.cardUntil = b + g.i (12, 24); r.avoid = -1; r.wrong = -99; r.echo = -1; r.waitUntil = 0;
        if (l.n == 0) fresh (r, k); auto other = [&] { int o = g.i (0, kPeople - 2); return o >= r.id ? o + 1 : o; };
        switch (c)
        {
            case cdFinish: { const int o = other(); splice (r, p[o]); break; }
            case cdFavourite: { int count[7] = {}; for (int i = 0; i < l.n; ++i) for (int j = 0; j < l.s[i].n; ++j) ++count[((snap (l.s[i].t[j].deg) % 7) + 7) % 7]; int top = 0; for (int i = 1; i < 7; ++i) if (count[i] > count[top]) top = i; r.avoid = top; break; }
            case cdMove: mutate (r, k); break;
            case cdStairs: l.n = 1; { auto& s = l.s[0]; s = Strand(); s.n = Strand::kTones; s.period = (int16_t) kPrime[g.i (12, 18)]; const int from = g.i (-1, 2); for (int i = 0; i < s.n; ++i) { s.t[i].at = (int16_t) (i * 7); s.t[i].deg = (int8_t) (from + i * 2); s.t[i].v = 0.32f + 0.05f * (float) i; s.t[i].len = 14; } s.phase = (int16_t) ((n + 4) % s.period); } break;
            case cdCat: { l.n = (int8_t) std::max<int> (1, l.n); auto& s = l.s[l.n - 1]; s.n = (int8_t) (r.id == Wilf ? 1 : 3); const int from = cat.held ? cat.deg[0] : g.i (0, 9); for (int i = 0; i < s.n; ++i) { s.t[i].at = (int16_t) i; s.t[i].deg = (int8_t) (from + i); s.t[i].v = 0.5f; s.t[i].len = 24; } break; }
            case cdMistake: r.wrong = g.i (0, 11); break;
            case cdBury: r.waitUntil = b + 4; r.extra = 0.25f; fresh (r, k); break;
            case cdChild: l.n = 1; { auto& s = l.s[0]; s = Strand(); s.n = 3; s.period = (int16_t) kPrime[g.i (4, 9)]; constexpr int tune[4][3] = { { 0, 2, 4 }, { 4, 2, 0 }, { 0, 4, 2 }, { 2, 4, 0 } }; const auto& q = tune[g.i (0, 3)]; for (int i = 0; i < 3; ++i) { s.t[i].at = (int16_t) (i * 6); s.t[i].deg = (int8_t) q[i]; s.t[i].v = 0.6f; s.t[i].len = 12; } s.phase = (int16_t) ((n + 4) % s.period); } break;
            case cdTape: if (mem.hasLoop[r.id]) { l = mem.loop[r.id]; note (dOldLoop, r.id, 0); } break;
            case cdKettle: setOff (r); r.card = -1; go (r, rKitchen, spot (rKitchen, r.id), aKitchen); break;
            case cdChairs: { const int o = other(); if (p[o].loop.n && r.id != Wilf && o != Wilf) std::swap (p[o].loop.s, l.s), std::swap (p[o].loop.n, l.n); else splice (r, p[o]); break; }
            case cdOnce: l.n = 1; l.s[0].n = 1; l.s[0].period = (int16_t) kPrime[g.i (13, 19)]; l.s[0].t[0].v = 0.95f; l.s[0].t[0].len = std::max (l.s[0].t[0].len, 24.0f); l.s[0].phase = (int16_t) ((n + 6) % l.s[0].period); break;
            case cdStrangers: r.echo = other(); break;
            default: break;
        }
        for (int i = 0; i < l.n; ++i) { auto& s = l.s[i]; if (s.period < 11) s.period = 11; s.phase = (int16_t) (s.phase % s.period); }
    }
    void drop (Person& r) { r.card = r.held = -1; r.avoid = -1; r.wrong = -99; r.echo = -1; r.waitUntil = 0; }
    void weather (bool all)
    {
        auto& g = rng; field = kDrift[field][g.i (0, 2)]; if (all || g.chance (0.25f)) { if (modeKnob == 0) { const int was = mode; mode = g.one ({ 0, 0, 1, 2, 3 }); if (mode == was) mode = (mode + 1) % 4; } note (dWeather, 0, 0); }
    }

    // ---- decisions, once a bar
    void onBar (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; temperNow = k.temper / 100;
        if (k.key != keyKnob) { keyKnob = k.key; key = k.key; } if (k.mode != modeKnob) { modeKnob = k.mode; if (k.mode) mode = std::min (k.mode - 1, kModes - 1); }
        if (b >= fieldAt) { if (b) weather (false); fieldAt = b + std::max (4, (int) std::lround (g.in (0.7f, 1.4f) * 32 * std::exp2 (-3.0f * k.evolve / 100))); }
        for (auto& w : row) if (w.on) { if (b >= w.until) settle (w, false, k, &out); else speak (p[g.chance (0.5f) ? w.a : w.b], sRow, 12); }
        for (auto& r : p)
        {
            if (r.act != aArgue) r.cross = std::max (0.0f, r.cross - 0.012f);
            if (r.laterKind >= 0 && b >= r.laterBar) { const int kind = r.laterKind; r.laterKind = -1; carry (r, kind, false, k); }
            if (r.follow && b >= r.follow) unfollow (r, k); if (r.card >= 0 && b >= r.cardUntil) { const int had = r.card; drop (r); if (! kCard[had].everyone) { note (dCardOver, r.id, had); if (r.act == aPlay && ! r.follow) { r.extra = 0; if (g.chance (0.5f)) { mem.loop[r.id] = r.loop; mem.hasLoop[r.id] = true; } else fresh (r, k); } } }
            if (r.act == aPlay)
            {
                r.bored = std::min (1.0f, r.bored + g.in (0.6f, 1.4f) / (10 * std::exp2 (k.span / 100 * 3) * kCast[r.id].span));
                if (r.bored >= 1 && b % 2 == 0) { if (there (0) + there (1) + there (2) + there (3) > 1) leave (r, k); else { r.bored = 0.75f; speak (r, sStay); mutate (r, k); } }
                else if (r.card < 0 && b - std::max (r.lastCard, r.since) >= 6 && deckFree() && g.chance (0.045f * k.cards / 50)) toDeck (r);
                else if (b > r.since && (b - r.since) % 4 == 0 && r.card < 0 && g.chance (0.8f * k.evolve / 100)) mutate (r, k);
            }
            else if (r.act == aSulk) { if (b >= r.until) { r.act = aPlay; r.since = b; if (! r.follow) fresh (r, k); note (dSulkOver, r.id, 0); } }
            else if (r.act == aReady)
            {
                r.alone = false; r.since = b; r.bored = 0; if (r.sulky) { r.act = aSulk; r.sulky = false; r.until = b + 6; if (! r.loop.n) fresh (r, k); }
                else { r.act = aPlay; if (r.held >= 0) { const int c = r.held; r.held = -1; if (kCard[c].everyone) { if (! r.loop.n) fresh (r, k); r.card = c; r.cardUntil = b + 8; } else begin (r, c, k); } else { if (! r.follow && (! r.loop.n || g.chance (0.55f))) { if (mem.hasLoop[r.id] && g.chance (0.25f)) { r.loop = mem.loop[r.id]; note (dOldLoop, r.id, 0); } else fresh (r, k); } note (dBack, r.id, 0); } }
            }
            else if (r.act == aDraw) { if (b >= r.until) { r.bored = 0.1f; home (r); } }
            else if (r.act == aSit || r.act == aKitchen)
            {
                r.bored = std::max (0.0f, r.bored - 0.12f); Person* m = nullptr; for (auto& q : p) if (&q != &r && q.act == r.act) m = &q; if (m) bond (r.id, m->id, 0.01f);
                if (m && g.chance (temperNow * 0.1f * (0.5f + kCast[r.id].temper + r.cross) * (1 - mem.bond[r.id][m->id]))) fight (r, *m);
                else if (b >= r.until) { if (r.act == aSit && deckFree() && g.chance (0.6f * k.cards / 100)) toDeck (r); else home (r); } else if (g.chance (0.16f)) speak (r, r.act == aSit ? sSea : sKitchen);
            }
            else if (r.act == aVisit && b >= r.until)
            {
                auto& h = p[r.host]; if (r.plan == pArgue && (h.act == aPlay || h.act == aSulk) && h.at == kCast[h.id].room) { fight (r, h); continue; }
                if (r.plan == pFiddle) { mutate (h, k); mutate (h, k); h.cross = std::min (1.0f, h.cross + 0.3f); bond (r.id, h.id, -0.1f); } else if (h.act == aPlay) { splice (h, r); h.bored *= 0.5f; bond (r.id, h.id, 0.15f); speak (h, sLike); } r.bored = 0.1f; home (r);
            }
        }
        // the tapes can run by themselves, but not for ever
        int loud = 0; for (int i = 0; i < kPeople; ++i) loud += p[i].loop.n > 0 && ! (p[i].alone && b > p[i].until + 6); if (loud < 2 && b > 2) for (auto& r : p) if ((r.act == aSit || r.act == aKitchen) || (r.act == aVisit && r.plan != pArgue)) { home (r); if (++loud >= 2) break; }
        if (space && b == space) { space = 0; note (dLanded, 0, 0); if (cat.act == cPerch) cat.until = b + 2; }
        catsLife (k, out); clearUp();
    }

    // ---- being told what to do
    void unfollow (Person& r, const Rules& k)
    {
        int same = 0; for (auto& q : p) same += r.key >= 0 && q.key == r.key; if (same >= 2 && key != r.key) { key = r.key; note (dMoves, key, 0); }
        r.follow = 0; r.key = -1; r.nTones = 0; r.extra = 0; if (r.act == aPlay && r.card < 0) { fresh (r, k); speak (r, sDone); }
    }
    void ask (const Request& q, const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; const float firm = q.vel / 127.0f; auto listed = [&q] (int i) { return ((q.who >> i) & 1) != 0; };
        if (q.kind == qStir)
        {
            int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i) && p[i].act != aArgue) from[c++] = i; if (! c) return;
            auto& a = p[from[g.i (0, c - 1)]]; c = 0; for (int i = 0; i < kPeople; ++i) if (i != a.id && p[i].act == aPlay && p[i].at == kCast[i].room) from[c++] = i; if (c) { a.cross = 1; speak (a, sWhat); visit (a, p[from[g.i (0, c - 1)]], true); } return;
        }
        if (q.kind == qPeace)
        {
            for (auto& r : p) if (listed (r.id)) { r.cross *= 0.3f; if (r.act == aSulk) r.until = b; }
            for (auto& w : row) if (w.on && (listed (w.a) || listed (w.b))) { if (g.chance (0.35f + k.obey / 200)) settle (w, true, k, nullptr); else speak (p[w.a], sStayOut); } return;
        }
        if (q.kind == qCat) { prod (k, out); return; }
        if (q.kind == qDeal) { if (dealt < 0 || (q.who & 15) == 15 || (q.who & 15) == 0) deal (out); else for (auto& r : p) if (listed (r.id) && give (r, k)) break; return; }
        if (q.kind == qCard)
        {   // the deck only takes one at a time, so whoever says yes first goes
            if (! deckFree()) return; int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i) && p[i].act != aArgue && p[i].act != aWalk && p[i].act != aDraw) from[c++] = i;
            while (c) { const int j = g.i (0, c - 1); if (askOne (p[from[j]], q, firm, k)) return; from[j] = from[--c]; } return;
        }
        for (auto& r : p) if (listed (r.id)) askOne (r, q, firm, k);
    }
    bool askOne (Person& r, const Request& q, float firm, const Rules& k)
    {
        const int b = bar(); auto& g = rng;
        if (q.kind == qNote && r.nPhrase && n - r.phraseStep < 22) { r.phraseStep = n; if (r.took && r.nPhrase < 8) { r.phrase[r.nPhrase++] = q.note; carry (r, qNote, true, k); } return r.took; }
        if (r.act == aArgue) { speak (r, sNotNow); return false; }
        const float c = std::clamp (k.obey / 100 * 1.05f + (firm - 0.6f) * 0.5f - kCast[r.id].stub * 0.35f - r.cross * 0.4f - (r.act == aSulk ? 0.4f : 0.0f), k.obey <= 0 ? 0.0f : 0.03f, k.obey >= 100 ? 1.0f : 0.98f); if (firm > 0.75f) r.cross = std::min (1.0f, r.cross + 0.1f);
        const float x = g.f(); const bool yes = x < c || k.obey >= 100; if (q.kind == qNote) { r.nPhrase = 1; r.phrase[0] = q.note; r.phraseStep = n; r.took = yes; }
        if (yes) { speak (r, sYes); carry (r, q.kind, false, k); } else if (x < c + 0.2f && q.kind != qNote) { speak (r, sLater); r.laterBar = b + g.i (2, 5); r.laterKind = q.kind; } else speak (r, sNo); return yes;
    }
    void carry (Person& r, int kind, bool more, const Rules& k)
    {
        const int b = bar(); auto& g = rng; if (r.act == aArgue) return;
        if (kind == qCard) { if (deckFree() && r.act != aWalk) toDeck (r); return; }
        if (kind == qBreak) { if (r.act == aPlay || r.act == aSulk) leave (r, k, g.one ({ rSea, rKitchen })); return; }
        if (kind == qBack) { if (r.act == aSit || r.act == aKitchen || r.act == aVisit) home (r); else r.bored *= 0.4f; return; }
        if (! more) { r.follow = b + g.i (8, 12 + (int) std::lround (12 * (1 - kCast[r.id].stub))); drop (r); }
        if (kind == qLoop) fresh (r, k); if (kind == qFuller || kind == qSparser) { r.extra = kind == qFuller ? 0.4f : -0.4f; fresh (r, k); }
        if (kind == qNote) { r.key = r.phrase[0] % 12; r.nTones = 0; for (int i = 0; i < r.nPhrase; ++i) { const int t = (r.phrase[i] % 12 - r.key + 12) % 12; bool had = false; for (int j = 0; j < r.nTones; ++j) had |= r.tones[j] == t; if (! had && r.nTones < 6) r.tones[r.nTones++] = t; } if (! r.loop.n) fresh (r, k); }
        if (! there (r.id)) r.alone = r.loop.n > 0; if (! more) note (dYes, r.id, r.follow - b);
    }

    // ---- the fish, and what's left of it
    void clearUp()
    {
        const int b = bar(); auto& g = paws; if (tidier >= 0) { auto& r = p[tidier]; if (r.act == aTidy && b >= r.until) { bones[tidying].room = -1; ++tidied; note (dTidy, r.id, 0); yap (r, sBones); home (r); tidier = -1; } else if (r.act != aTidy && ! (r.act == aWalk && r.then == aTidy)) tidier = -1; return; }
        for (int i = 0; i < 3; ++i) { const auto& q = bones[i]; if (q.room < 0 || b < q.since + 7 || ! g.chance (0.22f)) continue; int who = -1; for (auto& r : p) if (r.act == aSit || r.act == aKitchen) who = r.id; for (auto& r : p) if (r.at == q.room && (r.act == aSit || r.act == aKitchen || (r.act == aPlay && r.card < 0 && ! r.follow))) who = r.id; if (who < 0 && b > q.since + 24) for (auto& r : p) if (r.act == aPlay && r.card < 0 && ! r.follow) who = r.id; if (who < 0) return; auto& r = p[who]; tidier = who; tidying = i; r.alone = r.alone || (r.act == aPlay && r.loop.n > 0); go (r, q.room, q.x + 9, aTidy); return; }
    }

    // ---- Dinah
    void yap (Person& r, int what) { if (r.act == aArgue) return; r.say = what; r.sayPick = (int) (paws.next() & 0xffff); r.sayUntil = n + 18; }     // what people say to a cat
    void catGoes (int room, float x, int then) { cat.perch = -1; cat.held = 0; go (cat, room, std::clamp (x, 34.0f, 376.0f), then); }
    bool catTo (int act, const Rules& k)
    {   // start something, if it can be done
        auto& g = paws; const int b = bar();
        if (act == cPerch || act == cStroll)
        {   // he goes back to whichever has been warmest
            float w[kPeople], sum = 0; for (int i = 0; i < kPeople; ++i) sum += w[i] = p[i].act == aArgue ? 0.0f : 0.15f + mem.warm[i] * mem.warm[i]; float x = g.f() * sum; int c = 0; for (int i = 0; i < kPeople; ++i) if (w[i] > 0) { c = i; if ((x -= w[i]) <= 0) break; }
            cat.mark = c; catGoes (kCast[c].room, (float) kCast[c].perchX, act); return true;
        }
        if (act == cBat) { if (! p[Aidan].loop.n) return false; catGoes (rmAidan, kTapeX, cBat); return true; }
        if (act == cMug) { catGoes (rKitchen, kMugX, cMug); return true; }
        if (act == cEat) { for (auto& r : p) if (r.card >= 0 && ! kCard[r.card].everyone && r.act == aPlay) { cat.mark = r.id; catGoes (r.at, r.x + 14, cEat); return true; } return false; }
        if (act == cOut) { catGoes (rKitchen, 0, cOut); cat.w[cat.nw - 1].x = -16; return true; }
        if (act == cZoom) { cat.legs = g.i (4, 7); note (dZoom, 0, 0); zoom(); return true; }
        if (act == cSleep) { catGoes (g.chance (0.5f) ? rSea : rKitchen, g.chance (0.5f) ? 300.0f : 40.0f, cSleep); if (cat.to == rSea) cat.w[cat.nw - 1].x = 352; else cat.w[cat.nw - 1].x = 40; return true; }
        if (act == cStare) { cat.act = cStare; cat.until = b + g.i (2, 4); if (k.cat) hush = cat.until; note (dStare, 0, 0); return true; }
        const auto& q = p[g.i (0, 3)]; if (q.at == rNowhere || q.act == aArgue) return false; catGoes (q.at, q.x + 24, cSit); return true;
    }
    void zoom() { auto& g = paws; int to = cat.at == rNowhere ? cat.to : cat.at; const int from = to; while (to == from) to = g.i (0, kRooms - 1); --cat.legs; const int side = kRoom[to].side; go (cat, to, (float) (side ? g.i (244, 370) : g.i (40, 170)), cZoom); }
    void prod (const Rules& k, Events& out)
    {   // nobody tells a cat what to do, but he'll always do something
        if (cat.act == cHide || cat.fish || (cat.act == aWalk && (cat.cl > 0 || cat.then == cOut || cat.x < 20)) || cat.act == cOut || inSpace()) return; if (k.cat) noise (out, n, nMeow, 0.6f, Sea, 3, (float) paws.i (62, 68));
        if (cat.act == cPerch) { if (k.cat && paws.chance (0.6f)) { launch(); return; } }
        const int c = paws.i (0, 5); for (int i = 0; i < 6; ++i) { constexpr int t[6] = { cPerch, cStroll, cBat, cMug, cZoom, cOut }; const int a = t[(c + i) % 6]; if (cat.act != a && catTo (a, k)) { cat.next = bar() + paws.i (8, 14); return; } }
    }
    void launch() { space = bar() + paws.i (9, 14); cat.until = space + 2; note (dSpace, cat.perch, 0); for (auto& r : p) if (r.act != aWalk && paws.chance (0.6f)) yap (r, sSpace); }
    void sitOn (int who) { auto& g = paws; cat.held = 3; const int from = g.i (0, 7 * kCast[who].octaves - 2); for (int i = 0; i < 3; ++i) cat.deg[i] = from + i; }
    void catArrives (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = paws; cat.until = b + g.i (3, 7); cat.since = b; auto real = [&] { return k.cat > 0; };
        if (cat.act == cPerch) { cat.perch = cat.mark; cat.dir = g.chance (0.5f) ? 1 : -1; cat.until = b + g.i (8, 18); if (real()) sitOn (cat.perch); note (dPerch, cat.perch, 0); if (real()) noise (out, n, nPurr, 0.5f, Sea, 40); }
        else if (cat.act == cStroll) { cat.perch = cat.mark; cat.dir = g.chance (0.5f) ? 1 : -1; cat.x += cat.dir > 0 ? -12.0f : 12.0f; cat.paw = cat.dir > 0 ? -2 : 7 * kCast[cat.perch].octaves + 2; cat.until = b + 2; note (dStroll, cat.perch, 0); }
        else if (cat.act == cBat) { cat.dir = 1; cat.until = b + g.i (2, 3); if (real()) tangled = cat.until; note (dBat, 0, 0); if (p[Aidan].at == rmAidan) yap (p[Aidan], sTape); }
        else if (cat.act == cMug) { cat.dir = 1; cat.until = b + 2; }
        else if (cat.act == cEat) { auto& r = p[cat.mark]; if (r.card >= 0 && r.at == cat.at) { note (dEaten, r.id, r.card); drop (r); yap (r, sEaten); cat.until = b + 2; } else cat.act = cSit; }
        else if (cat.act == cOut) { cat.until = b + g.i (2, 4); }
        else if (cat.act == cGift) { cat.until = b + g.i (4, 7); note (dFish, cat.at, 0); for (auto& r : p) if (r.at == cat.at) { yap (r, sGift); break; } if (real()) noise (out, n, nMeow, 0.5f, Sea, 3, 65); }
        else if (cat.act == cZoom) { if (cat.legs > 0) zoom(); else { cat.act = cSit; cat.until = b + 2; } }
        else if (cat.act == cSleep) { cat.until = b + g.i (6, 14); note (dNap, 0, 0); }
        else if (cat.act == cHide) cat.until = b + 4;
    }
    void catsLife (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = paws; if (cat.act == aWalk) return; if (cat.act == cHide) { for (auto& w : row) if (w.on) return; if (b < cat.until) return; cat.act = cSit; }
        if (cat.act == cPerch)
        {
            auto& r = p[cat.perch]; const bool home = r.at == kCast[r.id].room && r.act == aPlay; mem.warm[cat.perch] = std::min (1.0f, mem.warm[cat.perch] + 0.01f); if (inSpace()) { cat.until = std::max (cat.until, space + 2); return; }
            if (k.cat && b % 4 == 0) noise (out, n, nPurr, 0.45f, Sea, 48); if (k.cat && b - cat.since >= 3 && g.chance (k.cat > 1 ? 0.09f : 0.05f)) { launch(); return; }
            if (home && k.cat && g.chance (0.07f)) { yap (r, sOff); note (dOff, r.id, 0); mem.warm[cat.perch] = std::max (0.1f, mem.warm[cat.perch] - 0.08f); catGoes (rKitchen, 150, cSit); cat.next = b + g.i (3, 6); return; }
            if (home && k.cat && cat.held && g.chance (0.06f) && r.card < 0 && r.loop.n && r.id != Wilf)
            {   // it does sound better like that
                auto& s = r.loop.s[r.loop.n < Loop::kStrands ? r.loop.n++ : 0]; s = Strand(); s.n = 3; s.period = 97; s.phase = (int16_t) ((n + 8) % 97); for (int i = 0; i < 3; ++i) { s.t[i].at = (int16_t) (i * 2); s.t[i].deg = (int8_t) cat.deg[i]; s.t[i].v = 0.45f; s.t[i].len = 24; } yap (r, sKeep); note (dKept, r.id, 0);
            }
            if (k.cat && b % 4 == 2 && g.chance (0.4f)) sitOn (cat.perch);      // shifts his weight
        }
        if (b < cat.until) return;
        if (cat.act == cMug) { ++thrown; if (k.cat) noise (out, n, nSmash, 0.7f); note (dMug, 0, 0); for (auto& r : p) if (r.at == rKitchen) yap (r, sMug); cat.act = cSit; cat.until = b + 2; return; }
        if (cat.act == cOut) { int to = g.i (0, kRooms - 2); if (to >= rKitchen) ++to; cat.fish = true; cat.x = -14; go (cat, to, (float) (kRoom[to].side ? g.i (268, 330) : g.i (112, 166)), cGift); return; }
        if (cat.act == cGift) { cat.fish = false; cat.act = cSit; int at_ = 0; for (int i = 0; i < 3; ++i) if (bones[i].room < 0) at_ = i; bones[at_] = { cat.x + 13.0f * (float) cat.dir, cat.at, b }; if (tidier >= 0 && tidying == at_) tidier = -1; ++fishEaten; note (dBones, 0, 0); cat.until = b + 1; return; }
        if (cat.act == cPerch || cat.act == cStroll) { cat.held = 0; cat.perch = -1; cat.act = cSit; }
        if (cat.act == cBat || cat.act == cStare || cat.act == cSleep || cat.act == cEat || cat.act == cZoom) cat.act = cSit; if (b < cat.next) return;
        const float x = g.f(); const int want = k.cat <= 0 ? (x < 0.32f ? cSit : x < 0.55f ? cSleep : x < 0.80f ? cPerch : cOut) : x < 0.07f ? cSit : x < 0.15f ? cSleep : x < 0.42f ? cPerch : x < 0.53f ? cStroll : x < 0.60f ? cBat : x < 0.66f ? cMug : x < 0.70f ? cEat : x < 0.92f ? cOut : x < 0.96f ? cZoom : cStare;
        cat.next = b + (catTo (want, k) ? k.cat >= 2 ? g.i (1, 4) : g.i (5, 11) : 1);
    }
    /** What he plays goes out like anyone else's notes, because he really is on the keys. */
    void catPlays (const Rules& k, Events& out)
    {
        if (k.cat <= 0 || cat.perch < 0 || cat.act == aWalk) return; auto& g = paws; const int w = cat.perch; auto hit = [&] (int d, float v, float off, float len, int extra) { Event e; e.step = n; e.off = off; e.who = (uint8_t) w; e.note = (uint8_t) std::clamp (pitch (w, d) + extra, 0, 127); e.vel = (uint8_t) std::clamp ((int) (v * 127), 1, 127); e.len = len; e.patch = p[w].loop.patch; e.bright = 0.35f; e.soft = 0.3f; out.add (e); };
        if (cat.act == cPerch && cat.held && n % 32 == 7) for (int i = 0; i < cat.held; ++i) if (w != Wilf || i == 0) hit (cat.deg[i], inSpace() ? 0.5f : 0.36f, 0.12f * (float) i, 34, inSpace() && w != Wilf ? 12 : 0);
        if (cat.act == cStroll && n % 2 == 0)
        {   // four feet, one after another
            const int top = 7 * kCast[w].octaves + 2; if (cat.paw >= -2 && cat.paw <= top) { hit (cat.paw, g.in (0.25f, 0.5f), g.in (0, 0.3f), w == Wilf ? 6.0f : 9.0f, k.cat > 1 && g.chance (0.35f) ? 1 : 0); cat.paw += cat.dir * g.one ({ 1, 1, 2, 2, 3, -1 }); cat.x = std::clamp (cat.x + 1.6f * (float) cat.dir, 24.0f, 384.0f); } else cat.until = bar();
        }
    }

    // ---- one sixteenth of music
    void play (const Rules&, Events& out)
    {
        auto& g = rng; const int b = bar(); if (b < ship && n % 80 == 12) noise (out, n, nHorn, 0.7f, Sea, 20, 38);
        for (auto& r : p)
        {
            if (r.act == aArgue && n % 3 == 0 && g.chance (0.35f))
            {   // the tape being dragged about by two people at once
                Event e; e.step = n; e.off = g.in (0, 0.5f); e.who = (uint8_t) r.id; e.note = (uint8_t) std::clamp (pitch (r.id, g.i (-2, 12)) + g.i (-1, 1), 0, 127); e.vel = (uint8_t) g.i (60, 105); e.len = g.in (1.5f, 9); e.patch = r.loop.patch; e.bright = g.in (0.4f, 1); e.back = g.chance (0.5f); e.wow = 1; e.bend = g.in (-9, 9); out.add (e); continue;
            }
            if (r.act == aArgue || r.loop.n == 0 || r.air < 0.04f || b < r.waitUntil) continue; const int c = r.act == aSulk ? -1 : r.card; const auto& l = r.loop; const int strands = r.act == aSulk ? 1 : l.n;
            for (int i = 0; i < strands; ++i)
            {
                const auto& s = l.s[i]; const int at = ((n - s.phase) % s.period + s.period) % s.period, lap = (n - s.phase + s.period * 8) / s.period;
                for (int j = 0; j < s.n; ++j)
                {
                    const auto& t = s.t[j]; int when = t.at; if (c == cdGaps && s.period > 12) when = (t.at + s.period / 2) % s.period; if (when != at) continue;
                    if (c == cdHalf && (lap + i + j) % 2) continue; if (c == cdBeam && ! lamp() && ! (n % kBeam < 12 && j)) continue;
                    if (b < ship && r.id != Wilf && g.chance (0.5f)) continue;
                    int d = t.deg; if (c == cdInteresting) d = l.s[0].t[0].deg; if (c == cdCup && b < cup) d = 7 * (int) std::lround (d / 7.0); if (r.id == Wilf) d += i == 0 ? kField[field].root - (kField[field].root > 3 ? 7 : 0) : 0;
                    int q = pitch (r.id, d); if (r.wrong > -99 && j == s.n - 1 && lap % 2 == 0) q += r.wrong % 2 ? 1 : -1; if (r.echo >= 0) { const auto& o = p[r.echo]; if (o.loop.n) { q = pitch (r.id, o.loop.s[i % o.loop.n].t[j % std::max<int> (1, o.loop.s[i % o.loop.n].n)].deg); } }
                    if (c == cdLight) q += 12; if (b < space && r.id != Wilf && g.chance (0.35f)) q += 12;
                    Event e; e.step = n; e.off = t.off; e.who = (uint8_t) r.id; e.len = t.len; e.patch = l.patch; e.bright = l.bright; float v = t.v * g.in (0.88f, 1.04f) * (0.35f + 0.65f * r.air);
                    if (c == cdSea) { v *= 0.55f + 0.45f * std::sin ((float) n * 0.0785f); e.soft = 0.6f; } if (c == cdWinter) { e.bright *= 0.35f; e.len *= 1.5f; e.soft = 0.4f; q -= r.id == Wilf ? 0 : 12; } if (c == cdEnding) e.back = true; if (c == cdWallpaper || c == cdStairs) v *= 0.62f; if (c == cdCorners) { e.soft = 1; e.len *= 1.3f; } if (c == cdLight) e.bright = std::min (1.0f, e.bright + 0.35f); if (c == cdTape) e.wow = 0.5f; if (b < open) e.len *= 1.4f; if (b < dark) { e.bright *= 0.45f; v *= 0.85f; } if (b < hush) v *= 0.5f; if (r.act == aSulk) { v *= 0.6f; e.bright *= 0.5f; }
                    if (r.alone) e.wow = std::max (e.wow, 0.12f); if (r.id == Aidan && b < tangled) { e.wow = 1; e.bend = paws.in (-4, 4); }
                    e.note = (uint8_t) std::clamp (q, 12, 115); e.vel = (uint8_t) std::clamp ((int) std::lround (v * 127), 1, 127); out.add (e);
                    if (c == cdOctaves) { auto y = e; y.note = (uint8_t) std::clamp (q + (r.id == Wilf ? 12 : j % 2 ? 12 : -12), 12, 115); y.off += 0.3f; y.vel = (uint8_t) (e.vel * 0.8f); out.add (y); }
                }
            }
        }
    }
    float temperNow = 0.25f; int keyKnob = 2, modeKnob = 0;
};
} // namespace oblique
