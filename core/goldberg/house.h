// The Goldberg house: the place, the four people in it and their dog, and how they get through an evening of Bach.
//
// Nothing here knows about audio, JUCE or real time. The house moves on one sixteenth at a time, and everything
// that happens follows from four things: the seed, the memory it started the evening with, the house rules (the knobs)
// and the log of requests. Same four things, same evening, so a bounce matches what you heard.
#pragma once
#include "canons.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>

namespace goldberg
{
enum Who { Lotte, Anton, Greta, Otto, kPeople };
enum Room { rmLotte, rmAnton, rmGreta, rCoffee, rKitchen, rmOtto, kRooms, rNowhere = -1 };
enum Act { aPlay, aSulk, aArgue, aReady, aWalk, aCoffee, aKitchen, aVisit, aSit, aHide, aTune /* waiting at the harpsichord to come in */, aKeys, /* and the dog's own: */ aSleep, aSpin, aHowl, aGrab, aFeast, aWear, aReturn, aHang /* fresh sausages */ };
enum Plan { pNone, pJam, pArgue, pFiddle };
enum Ask { qNote, qNew, qOrnate, qPlain, qBreak, qBack, qStir, qPeace, qTop, qKeys, qDog, kAsks };
enum Say { sNone, sYes, sNo, sLater, sBored, sStay, sCoffee, sKitchen, sRow, sSorry, sSulk, sDone, sVisit, sLike, sNotNow, sWhat, sStayOut, sPersuade, sAgree, sKeys, sHowl, sWig, sOff, sPerfect, sSausage, sThanks, sTaken, sHang, kSays };
enum DiaryLine { dUp, dSoup, dCoffee, dFiddle, dDropIn, dOffToSee, dBored, dRow, dMadeUp, dStormed, dSulkOver, dBack, dCanon, dBowing, dMoves, dYes, dSwap, dCover, dTop, dFavourite, dToKeys, dKeys, dHowl, dWig, dWigBack, dSausage, dPaws, dGenius, dShoo, dTail, dNap, dFeast, dHang, kDiaryLines };

inline constexpr int kFloorY[3] = { 230, 164, 98 };
struct RoomInfo { int floor, side; };
inline constexpr RoomInfo kRoom[kRooms] = { { 2, 0 }, { 2, 1 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } };
struct Cast { const char* name; const char* ins; const char* kit; int room, homeX; float stub, temper, span; int lo, hi; };
inline constexpr Cast kCast[kPeople] = {
    { "Lotte", "First violin", "the first violin", rmLotte, 92, 0.45f, 0.75f, 0.9f, 55, 90 },
    { "Anton", "Second violin", "the second violin", rmAnton, 312, 0.35f, 0.6f, 0.95f, 55, 88 },
    { "Greta", "Viola", "the viola", rmGreta, 92, 0.25f, 0.3f, 1.05f, 48, 79 },
    { "Otto", "Cello", "the cello", rmOtto, 312, 0.7f, 0.4f, 1.35f, 36, 69 }
};

struct Rng
{
    uint64_t s = 1;
    void seed (uint64_t v) { v = (v ^ (v >> 31) ^ 0x5DEECE66Dull) * 0xD6E8FEB86659FD93ull; v = (v ^ (v >> 32)) * 0xD6E8FEB86659FD93ull; s = v ^ (v >> 32); }   // scrambled, or seeds 7 and 8 would be the same numbers one place along
    uint32_t next() { s += 0x9E3779B97F4A7C15ull; uint64_t z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (uint32_t) ((z ^ (z >> 31)) >> 32); }
    float f() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float in (float a, float b) { return a + f() * (b - a); }
    int i (int a, int b) { return a + (int) (next() % (uint32_t) (b - a + 1)); }
    bool chance (float p) { return f() < p; }
    int one (std::initializer_list<int> a) { return *(a.begin() + next() % (uint32_t) a.size()); }
};

/** How someone is playing just now. The notes are Bach's; this is what they make of them. */
enum Bow { bDetached, bSlurred, bLifted, bPlucked, bSustained, bKeys, kBows };
struct Manner { int bow = bDetached; float orn = 0.3f, dyn = 0.7f, vib = 0.3f; };

/** What the people carry over from one evening to the next. Saved with the project. */
struct Memory
{
    int night = 1;
    float bond[kPeople][kPeople] = {};   // -1 not speaking, +1 the best of friends; kept symmetrical
    float cross[kPeople] = { 0.1f, 0.1f, 0.1f, 0.1f };
    int fav[kPeople] = { -1, -1, -1, -1 };   // the canon each of them would choose
};

/** key: 0 to 11 are C major to B major, 12 to 23 the same in minor, 24 is whatever each piece was written in. music: which of kSet.
    canon: 0 is their choice, 1 upwards is yours, counting within the music. pace: 0 half, 1 as written, 2 double. */
struct Rules { float obey = 55, span = 45, social = 50, temper = 45, evolve = 50, orn = 35, swing = 0; int key = 7, house = 0, canon = 0, pace = 1, music = mGround, dog = 1 /* 0 good, 1 himself, 2 a menace */; };
inline constexpr int kAsWritten = 24;

struct Request { int32_t step = 0; uint8_t kind = 0, who = 0 /* bit per person */, note = 0, vel = 100, fromMidi = 0; };
struct Log
{
    static constexpr int kMax = 2048;
    Request r[kMax]; int n = 0;
    int find (int step) const { int a = 0, b = n; while (a < b) { const int m = (a + b) / 2; if (r[m].step < step) a = m + 1; else b = m; } return a; }
    bool add (const Request& q) { if (n >= kMax) return false; const int i = find (q.step + 1); std::memmove (r + i + 1, r + i, sizeof (Request) * (size_t) (n - i)); r[i] = q; ++n; return true; }
    /** A clip that plays again brings its own requests again, so last time's have to go. */
    bool dropMidi (int step) { bool any = false; for (int i = find (step); i < n && r[i].step == step;) if (r[i].fromMidi) { std::memmove (r + i, r + i + 1, sizeof (Request) * (size_t) (n - i - 1)); --n; any = true; } else ++i; return any; }
};

/** One thing played. Times are in sixteenths, so tempo never matters here. */
struct Event
{
    int32_t step = 0; float off = 0, len = 1;
    uint8_t who = 0, note = 60, vel = 100, line = 0 /* second string of a double stop */;
    uint8_t bow = bDetached; bool slur = false, fx = false;
    float vib = 0.3f, rough = 0, bend = 0 /* semitones it starts away and slides in from */;
    uint8_t pitch = 60;                              // when fx is set, `note` says which noise and this how high
};
struct Events { static constexpr int kMax = 256; Event e[kMax]; int n = 0; void add (const Event& x) { if (n < kMax) e[n++] = x; } };
enum { nSlam, nHowl, nBark, nPaws };

struct Way { int16_t x = 0; int8_t climb = 0; };
struct Body
{
    float x = 130, cl = 0; int f = 0, act = aSit, then = aSit, at = rKitchen, to = rKitchen, dir = 1, nw = 0; Way w[8];
    void shift() { for (int i = 1; i < nw; ++i) w[i - 1] = w[i]; --nw; }
    float drawX() const { return cl > 0 && nw ? (w[0].climb > 0 ? 191 + 28 * cl : 219 - 28 * cl) : x; }
    float drawY() const { return (float) kFloorY[f] - (cl > 0 && nw ? 66 * cl * w[0].climb : 0); }
};
struct Person : Body
{
    int id = 0, since = 0, until = 0, follow = 0, host = 0, plan = pNone;
    float bored = 0, cross = 0, extra = 0;
    bool forced = false, sulky = false, took = false;
    int want = -1, wantVal = 0, wantUntil = 0;       // qNew, qTop or qNote (a key): needs others to agree
    int phraseStep = -999, phraseRoot = 0;
    int laterBar = 0, laterKind = -1;
    int say = sNone, sayPick = 0, sayUntil = 0;
    Manner man;
};
/** Wurst, the dachshund. He has his own dice, so whatever he does the people's evening only changes where he actually gets in the way. */
struct Dog : Body { int until = 0, next = 9, owner = -1 /* whose wig he has */, paw = 60, mark = 0; bool sausages = false, genius = false; };
struct Part { int8_t line[2] = { -1, -1 }, octave[2] = { 0, 0 }; bool own = false; int8_t cover = -1; };
struct Row { int a = -1, b = -1, until = 0; bool on = false; };
struct Diary { int bar = 0, line = -1, a = 0, b = 0; };

class House
{
public:
    static constexpr int kDiary = 6;
    Rng rng, pup; int n = 0, key = 7, nDiary = 0;
    /** Two strings of them, until the dog's been. Then somebody has to go to the cupboard. by: who. stage: 0 on the way to the cupboard, 1 at it, 2 taking them across, 3 hanging them up. */
    struct Larder { int hanging = 2, by = -1, stage = 0, until = 0, bare = 0, stolen = 0, refills = 0; } larder; static constexpr float kCupboard = 78, kHooks = 142;
    Person p[kPeople]; Dog dog; Row row[2]; Diary diary[kDiary]; Memory mem;
    // the music: which canon, how far in (its own ticks), and who has which line
    int canon = 0, rise = 0 /* semitones, in the canon that climbs */, ct = 0, stage = 0 /* 0 playing, 1 final chord and a breath */, endAt = 0, turn = 0 /* 1 another canon, 2 from the top */, recent[4] = { -1, -1, -1, -1 };
    int seat[kPeople] = { 0, 1, 2, 3 }; Part part[kPeople]; uint8_t last[kPeople] = { 72, 67, 60, 48 };   // the last note each of them played, for anyone who wants to howl along

    int bar() const { return n >> 4; }
    static bool plays (int act) { return act == aPlay || act == aSulk || act == aKeys; }
    bool sounding (int i) const { return plays (p[i].act) || p[i].act == aArgue; }
    bool keys (int i) const { return p[i].act == aKeys || p[i].act == aTune; }
    /** The harpsichord goes a little lower than the viola and higher than anybody needs. */
    int lowest (int i) const { return keys (i) ? 36 : kCast[i].lo; }
    int highest (int i) const { return keys (i) ? 86 : kCast[i].hi; }
    bool mad (int i) const { return p[i].act == aArgue; }
    const Canon& music() const { return kCanon[canon]; }
    int ticks (const Rules& k) const { return music().fine << std::clamp (k.pace, 0, 2); }
    /** Where a moment `t` ticks into the canon falls in the written notes. */
    static int place (const Canon& c, int t) { return t < c.loop + c.cycle ? t : c.loop + (t - c.loop) % c.cycle; }
    int where() const { return stage ? music().last + ct : place (music(), ct); }
    /** The key a piece ends up in: minor pieces stay minor whatever you ask for. */
    static int settleKey (const Canon& c, int want) { return want >= kAsWritten ? c.tonic + (c.minor ? 12 : 0) : c.minor ? want % 12 + 12 : want; }
    /** What you'd hear if you asked them now. */
    int sounds() const { return (key % 12 + rise) % 12 + (key >= 12 ? 12 : 0); }
    int shift() const { const int d = (key % 12 - music().tonic + 12) % 12; return (d > 5 ? d - 12 : d) + rise; }
    /** Which canon the knobs insist on, or -1 to let them choose. */
    static int insisted (const Rules& k) { const auto& m = kSet[std::clamp (k.music, 0, kSets - 1)]; return m.count == 1 ? m.first : k.music != mAnything && k.canon > 0 && k.canon <= m.count ? m.first + k.canon - 1 : -1; }
    static bool belongs (const Rules& k, int c) { const auto& m = kSet[std::clamp (k.music, 0, kSets - 1)]; return c >= m.first && c < m.first + m.count; }
    int pitch (int who, int j, int written) const
    {
        const int deg = ((written - music().tonic) % 12 + 12) % 12; int q = written - (key >= 12 && ! music().minor && (deg == 4 || deg == 9) ? 1 : 0) + shift() + 12 * part[who].octave[j];
        while (q < lowest (who)) q += 12; while (q > highest (who) + (canon < kSet[mGround].count ? 0 : 7)) q -= 12; return q;   // the big pieces go up the neck rather than break a line
    }

    void reset (uint32_t seed, const Memory& m, const Rules& k)
    {
        *this = House(); mem = m; rng.seed (seed); pup.seed (seed * 31u + 17u); keyKnob = k.key;
        for (int i = 0; i < kPeople; ++i) { auto& r = p[i]; r.id = i; r.x = (float) kCast[i].homeX; r.at = kCast[i].room; r.f = kRoom[r.at].floor; r.act = aPlay; r.cross = m.cross[i]; r.bored = i ? 0.15f : 0.0f; fresh (r, k); }
        // On the ground, the evening starts with viola and cello and the bare tune. The violins are still finishing supper. Anything else needs them all from the first bar.
        if (k.music == mGround)
        {
            put (p[Lotte], rKitchen, aKitchen); p[Lotte].until = rng.i (3, 5);
            put (p[Anton], rCoffee, aCoffee); p[Anton].until = rng.i (6, 11);
        }
        note (dUp, k.music == mGround ? 0 : 1, 0); const int only = insisted (k); begin (only >= 0 ? only : kSet[std::clamp (k.music, 0, kSets - 1)].first, k);
    }

    /** Hand over to the next evening: feelings settle a little but nobody forgets. */
    Memory remember() const
    {
        Memory m = mem; ++m.night;
        for (int i = 0; i < kPeople; ++i) { m.cross[i] = p[i].cross * 0.5f; for (int j = 0; j < kPeople; ++j) m.bond[i][j] *= 0.9f; }
        return m;
    }

    void step (const Rules& k, const Log& log, Events& out)
    {
        for (int i = log.find (n); i < log.n && log.r[i].step == n; ++i) ask (log.r[i], k);
        walkAll (k);
        const int tp = ticks (k); if (ct % tp) ct += tp - ct % tp;   // the pace was changed part way through a beat
        conduct (k);
        if ((n & 15) == 0) { onBar (k, out); share(); }
        play (k, out); dogSounds (k, out);
        ++n; ct += tp;
    }

private:
    void note (int line, int a, int b) { if (nDiary == kDiary) { for (int i = 1; i < kDiary; ++i) diary[i - 1] = diary[i]; --nDiary; } diary[nDiary++] = { bar() + 1, line, a, b }; }
    void speak (Person& r, int what, int steps = 14) { r.say = what; r.sayPick = (int) (rng.next() & 0xffff); r.sayUntil = n + steps; }
    void bond (int a, int b, float d) { const float v = std::clamp (mem.bond[a][b] + d, -1.0f, 1.0f); mem.bond[a][b] = mem.bond[b][a] = v; }
    static float spot (int room, int id) { constexpr float kit[4] = { 58, 80, 144, 166 }, cof[4] = { 246, 263, 280, 297 }; return room == rCoffee ? cof[id] : kit[id]; }
    void put (Person& r, int room, int act) { r.at = room; r.f = kRoom[room].floor; r.x = spot (room, r.id); r.act = act; }
    int seated() const { int c = 0; for (auto& r : p) c += plays (r.act); return c; }

    // ---- the canon
    void begin (int c, const Rules& k)
    {
        canon = c; ct = 0; stage = 0; turn = 0; rise = 0; for (int i = 3; i > 0; --i) recent[i] = recent[i - 1]; recent[0] = c;
        // how many times round before they turn the page
        const int laps = std::max (1, (int) std::lround (std::exp2 (3.3f - 2.4f * k.evolve / 100) * rng.in (0.7f, 1.3f) * 64 * music().fine / music().cycle)); endAt = music().loop + music().cycle * (music().laps ? music().laps : laps);
        if (k.key >= kAsWritten) voted = -1; key = settleKey (music(), voted >= 0 ? voted : k.key);     // left to themselves, a new piece goes back to its own key
        for (auto& r : p) if (r.want == qNew || r.want == qTop) r.want = -1;
        if (rng.chance (0.5f)) for (int i = 0; i < kPeople; ++i) seat[i] = i;      // back to their own parts
        note (dCanon, c, 0); share();
    }
    int choose (const Rules& k)
    {
        if (const int only = insisted (k); only >= 0) return only; if (turn == 2) return canon;
        const int have = seated(), from = kSet[std::clamp (k.music, 0, kSets - 1)].first, to = from + kSet[std::clamp (k.music, 0, kSets - 1)].count; float w[kCanons], sum = 0;
        for (int c = from; c < to; ++c)
        {
            w[c] = 1; for (int i = 0; i < 4; ++i) if (recent[i] == c) w[c] *= i ? 0.15f : 0.01f;
            if (kCanon[c].own > have) w[c] *= 0.12f; if (kCanon[c].own < 3 && have > 2) w[c] *= 0.4f;     // enough hands for the parts, or parts for the hands
            for (int i = 0; i < kPeople; ++i) if (sounding (i) && mem.fav[i] == c) w[c] += 0.8f * (recent[0] == c ? 0.0f : 1.0f);
            sum += w[c];
        }
        float x = rng.f() * sum; for (int c = from; c < to; ++c) if ((x -= w[c]) <= 0) return c; return to - 1;
    }
    /** Turns pages: a final chord, a breath, then the next one starts on a bar line. */
    void conduct (const Rules& k)
    {
        const auto& c = music();
        if (stage == 1)
        {
            if (ct < std::max (64 * c.fine, c.tail + 16 * c.fine) || (n & 15) != 0) return;
            const bool again = turn == 2; const int was = canon < kSet[mGround].count ? -1 : canon, next = choose (k);
            for (int i = 0; i < kPeople; ++i) if (p[i].act == aPlay || p[i].act == aKeys) { if (! again && rng.chance (0.25f)) mem.fav[i] = canon; for (int j = 0; j < i; ++j) if (p[j].act == aPlay || p[j].act == aKeys) bond (i, j, 0.02f); }
            begin (next, k); if (again) note (dTop, 0, 0); else for (int i = 0; i < kPeople; ++i) if (sounding (i) && mem.fav[i] == next && next != 0 && next != was) { note (dFavourite, i, 0); break; }
            return;
        }
        const int tp = ticks (k); if (c.climb && ct >= c.loop) rise = (ct - c.loop) / c.cycle * c.climb % 12;
        if (ct < tp || ((ct - c.loop) % c.phrase + c.phrase) % c.phrase >= tp) return;                          // only where a phrase ends
        if (pending >= 0) { voted = pending; pending = -1; key = settleKey (c, voted); note (dMoves, key, 0); }
        if (const int only = insisted (k); (only >= 0 && only != canon) || ! belongs (k, canon)) turn = 1;
        if (turn || ct >= endAt) { stage = 1; ct = 0; }
    }
    bool roundAgain (const Rules& k) const { const auto& c = music(); return stage == 1 || ct == 0 || ((ct - c.loop) % c.phrase + c.phrase) % c.phrase < 16 * ticks (k); }

    /** Who plays what. If somebody is away, a player who was only doubling takes over the missing line. */
    void share()
    {
        const auto& c = music(); Part was[kPeople]; for (int i = 0; i < kPeople; ++i) { was[i] = part[i]; part[i] = Part(); }
        auto give = [&] (int i, int s) { part[i].own = c.seat[s][0].own != 0; for (int j = 0; j < 2; ++j) { part[i].line[j] = c.seat[s][j].line; part[i].octave[j] = c.seat[s][j].octave; } };
        for (int i = 0; i < kPeople; ++i) give (i, seat[i]);
        auto here = [this] (int i) { return plays (p[i].act); };
        // somebody already covering carries on, if there's still a need
        for (int j = 0; j < kPeople; ++j) { const int i = was[j].cover; if (i >= 0 && i < kPeople && here (j) && ! here (i) && ! part[j].own && part[i].own && part[i].cover < 0) { give (j, seat[i]); part[j].own = true; part[j].cover = (int8_t) i; part[i].cover = 9; } }
        for (int i = 0; i < kPeople; ++i)
        {
            if (here (i) || ! part[i].own || part[i].cover == 9) continue;
            for (int j = 0; j < kPeople; ++j) if (here (j) && ! part[j].own) { give (j, seat[i]); part[j].own = true; part[j].cover = (int8_t) i; if (was[j].cover != i) note (dCover, j, i); break; }
        }
        for (int i = 0; i < kPeople; ++i) for (int j = 0; j < 2; ++j)
        {   // the octave that suits the instrument
            if (part[i].line[j] < 0) continue; const auto& l = c.line[part[i].line[j]]; int lo = l.lo, hi = l.hi;
            int o = part[i].octave[j]; lo += shift(); hi += shift(); while (lo + 12 * o < lowest (i)) ++o; while (hi + 12 * o > highest (i) && lo + 12 * (o - 1) >= lowest (i)) --o; part[i].octave[j] = (int8_t) o;
        }
    }

    // ---- how each of them would play it, left alone
    void fresh (Person& r, const Rules& k)
    {
        auto& g = rng; auto& m = r.man; m.bow = r.id == Otto ? g.one ({ bDetached, bDetached, bLifted, bSustained }) : r.id == Greta ? g.one ({ bDetached, bSlurred, bSustained, bLifted }) : g.one ({ bDetached, bSlurred, bSlurred, bLifted, bDetached });
        if (g.chance (k.house == 2 ? 0.2f : 0.07f)) m.bow = bPlucked;
        m.orn = std::clamp (k.orn / 100 * g.in (0.5f, 1.5f) + r.extra, 0.0f, 1.0f); m.dyn = std::clamp (g.in (0.58f, 0.82f) + 0.12f * r.extra, 0.4f, 0.95f); m.vib = g.in (0.12f, 0.6f);
    }
    void vary (Person& r, const Rules& k)
    {
        auto& g = rng; auto& m = r.man; const int w = g.i (0, 5);
        if (w < 2) { const float d = m.dyn; fresh (r, k); m.dyn = d; } else if (w < 4) m.dyn = std::clamp (m.dyn + g.in (-0.15f, 0.15f), 0.45f, 0.9f); else m.orn = std::clamp (k.orn / 100 * g.in (0.4f, 1.7f) + r.extra, 0.0f, 1.0f);
    }
    /** A friendly visit: the host takes up the visitor's bowing, and sometimes they swap parts. */
    void borrow (Person& h, const Person& v)
    {
        const float d = h.man.dyn; h.man = v.man; h.man.dyn = d; mem.fav[h.id] = canon; note (dBowing, h.id, v.id);
        if (rng.chance (0.5f)) { std::swap (seat[h.id], seat[v.id]); note (dSwap, h.id, v.id); }
    }

    // ---- getting about. Speeds are per sixteenth, so they walk in time.
    static void go (Body& r, int room, float x, int then)
    {
        const bool keep = r.cl > 0 && r.nw > 0; const Way first = r.w[0]; int f = r.f; r.nw = 0;
        if (keep) { r.w[r.nw++] = first; f += first.climb; }
        while (f != kRoom[room].floor) { const int d = kRoom[room].floor > f ? 1 : -1; r.w[r.nw++] = { (int16_t) (d > 0 ? 191 : 219), 0 }; r.w[r.nw++] = { 0, (int8_t) d }; f += d; }
        r.w[r.nw++] = { (int16_t) x, 0 }; r.act = aWalk; r.then = then; r.to = room; r.at = rNowhere;
    }
    // ---- the harpsichord. One stool, so one player, unless you count the dog.
    bool stoolFree() const { for (auto& r : p) if (keys (r.id) || (r.act == aWalk && r.then == aTune)) return false; return true; }
    static constexpr float kStool = 317;
    void toKeys (Person& r) { note (dToKeys, r.id, 0); go (r, rCoffee, kStool, aTune); }
    void home (Person& r) { go (r, kCast[r.id].room, (float) kCast[r.id].homeX, aReady); }
    static bool walk (Body& r, float speed)
    {
        if (r.act != aWalk) return false;
        if (r.nw)
        {
            const Way w = r.w[0];
            if (w.climb) { r.cl += 1.0f / 8; r.dir = w.climb; if (r.cl >= 0.999f) { r.f += w.climb; r.x = w.climb > 0 ? 219.0f : 191.0f; r.cl = 0; r.shift(); } }
            else { const float d = w.x - r.x; if (std::abs (d) > 0.01f) r.dir = d > 0 ? 1 : -1; if (std::abs (d) <= speed) { r.x = w.x; r.shift(); } else r.x += d > 0 ? speed : -speed; }
        }
        if (r.nw) return false;
        r.at = r.to; r.act = r.then; return true;
    }
    void walkAll (const Rules& k) { for (auto& r : p) if (walk (r, 6.4f)) arrive (r); if (walk (dog, dog.owner >= 0 || dog.sausages ? 12.0f : 9.0f)) dogArrives (k); }
    void arrive (Person& r)
    {
        if (r.act == aHang) { ++larder.stage; larder.until = bar() + (larder.stage == 1 ? 2 : 1); r.dir = larder.stage == 1 ? -1 : 1; return; }
        const int b = bar();
        if (r.act == aTune)
        {
            r.dir = 1; r.until = b; if (dog.act == aKeys) { speak (r, sOff); note (dShoo, r.id, 0); go (dog, rKitchen, 146, aSleep); dog.until = b + 6; } else speak (r, sKeys);
            return;
        }
        if (r.act == aCoffee || r.act == aKitchen) { r.until = b + rng.i (4, 10); speak (r, r.act == aCoffee ? sCoffee : sKitchen); r.dir = r.id < 2 ? 1 : -1; note (r.act == aCoffee ? dCoffee : dSoup, r.id, 0); }
        else if (r.act == aVisit)
        {
            auto& h = p[r.host]; r.dir = kCast[h.id].homeX > r.x ? 1 : -1;
            if (h.at != kCast[h.id].room) { r.plan = pFiddle; r.until = b + 3; note (dFiddle, r.id, h.id); return; }
            if (r.plan != pArgue) r.plan = rng.chance (temperNow * (0.25f + 0.5f * kCast[r.id].temper + (r.cross + h.cross) * 0.6f) * (1 - mem.bond[r.id][h.id])) ? pArgue : pJam;
            r.until = b + (r.forced ? 1 : rng.i (2, 5)); r.forced = false; speak (r, sVisit); note (dDropIn, r.id, h.id);
        }
        else r.dir = 1;
    }
    void visit (Person& r, Person& h, bool angry)
    {
        r.host = h.id; r.plan = angry ? pArgue : pNone; r.forced = angry; const int s = kRoom[kCast[h.id].room].side;
        go (r, kCast[h.id].room, (float) (kCast[h.id].homeX + (s ? -34 - r.id * 5 : 34 + r.id * 5)), aVisit);
    }
    /** Two are enough to keep the ground going. The bigger pieces fall apart sooner, so there only one slips out at a time, unless you send them. */
    bool canGo (int i, bool sent = false) const { int c = 0; for (int j = 0; j < kPeople; ++j) c += j != i && sounding (j); return c >= (sent || canon < kSet[mGround].count ? 2 : 3); }
    void leave (Person& r, const Rules& k, int where = rNowhere)
    {
        speak (r, sBored);
        if (where == rNowhere && stoolFree() && rng.chance (0.2f)) { toKeys (r); return; }
        if (where == rNowhere && rng.chance (0.1f + 0.8f * k.social / 100))
        {
            float w[kPeople] = {}, sum = 0; for (int j = 0; j < kPeople; ++j) if (j != r.id && (p[j].act == aPlay || p[j].act == aSulk)) sum += w[j] = 1.05f + 0.8f * mem.bond[r.id][j];
            if (sum > 0) { float x = rng.f() * sum; int j = 0, last = 0; for (; j < kPeople; ++j) { if (w[j] <= 0) continue; last = j; if ((x -= w[j]) <= 0) break; } note (dOffToSee, r.id, last); visit (r, p[last], false); return; }
        }
        const int w = where == rNowhere ? rng.one ({ rCoffee, rKitchen }) : where; note (dBored, r.id, 0); go (r, w, spot (w, r.id), w == rCoffee ? aCoffee : aKitchen);
    }
    void fight (Person& a, Person& b)
    {
        for (auto* r : { &a, &b }) { r->act = aArgue; r->nw = 0; r->cl = 0; r->follow = 0; r->want = -1; r->cross = 1; }
        a.dir = b.x >= a.x ? 1 : -1; b.dir = -a.dir; bond (a.id, b.id, -0.1f);
        for (auto& q : row) if (! q.on) { q = { a.id, b.id, bar() + rng.i (4, 7), true }; break; }
        note (dRow, a.id, b.id); bark(); go (dog, rKitchen, 164, aHide);
    }
    void settle (Row& w, bool peace, const Rules&, Events* out)
    {
        w.on = false; auto& a = p[w.a]; auto& b = p[w.b]; const bool ok = peace || rng.chance (std::clamp (0.45f + 0.3f * mem.bond[a.id][b.id], 0.1f, 0.9f));
        bond (a.id, b.id, ok ? 0.25f : -0.2f);
        if (ok) { for (auto* r : { &a, &b }) { r->cross = 0.1f; speak (*r, sSorry); } borrow (b, a); note (dMadeUp, a.id, b.id); }
        else { if (out) { Event e; e.step = n; e.who = Otto; e.note = nSlam; e.fx = true; e.vel = 110; out->add (e); } note (dStormed, a.id, b.id); }
        for (auto* r : { &a, &b })
        {
            r->bored = 0.15f; if (! ok) { r->sulky = true; speak (*r, sSulk); }
            if (r->at == kCast[r->id].room) { r->act = ok ? aPlay : aSulk; r->until = bar() + 8; r->sulky = false; } else home (*r);
        }
    }

    // ---- decisions, once a bar
    void onBar (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; temperNow = k.temper / 100; const bool again = roundAgain (k);
        if (k.key != keyKnob) { keyKnob = k.key; pending = voted = -1; key = settleKey (music(), k.key); }
        for (auto& w : row) if (w.on) { if (b >= w.until) settle (w, false, k, &out); else speak (p[g.chance (0.5f) ? w.a : w.b], sRow, 12); }
        for (auto& r : p)
        {
            if (r.act != aArgue) r.cross = std::max (0.0f, r.cross - 0.012f);
            if (r.laterKind >= 0 && b >= r.laterBar) { const int kind = r.laterKind; r.laterKind = -1; carry (r, kind, 0, k); }
            if (r.follow && b >= r.follow) unfollow (r, k);
            if (r.want >= 0 && b >= r.wantUntil) r.want = -1;
            if (r.act == aPlay)
            {
                r.bored = std::min (1.0f, r.bored + g.in (0.6f, 1.4f) / (8 * std::exp2 (k.span / 100 * 3) * kCast[r.id].span));
                if (r.bored >= 1 && again) { if (canGo (r.id)) leave (r, k); else { r.bored = 0.75f; speak (r, sStay); vary (r, k); } }
                else if (again && b > r.since && g.chance (0.6f * k.evolve / 100)) vary (r, k);
            }
            else if (r.act == aKeys)
            {
                r.bored = std::min (1.0f, r.bored + g.in (0.6f, 1.4f) / (7 * std::exp2 (k.span / 100 * 3) * kCast[r.id].span));
                if (r.bored >= 1 && again && canGo (r.id)) { r.bored = 0; home (r); } else if (again && b > r.since && g.chance (0.6f * k.evolve / 100)) vary (r, k);
            }
            else if (r.act == aTune) { if (again) { r.act = aKeys; if (! r.follow) fresh (r, k); r.since = b; r.bored = 0; note (dKeys, r.id, 0); } }
            else if (r.act == aSulk) { if (b >= r.until && again) { r.act = aPlay; r.since = b; fresh (r, k); note (dSulkOver, r.id, 0); } }
            else if (r.act == aReady)
            {
                if (again) { if (r.sulky) { r.act = aSulk; r.sulky = false; r.until = b + 6; } else { r.act = aPlay; if (! r.follow) fresh (r, k); r.since = b; r.bored = 0; note (dBack, r.id, 0); } }
            }
            else if (r.act == aCoffee || r.act == aKitchen)
            {
                r.bored = std::max (0.0f, r.bored - 0.12f); Person* m = nullptr; for (auto& q : p) if (&q != &r && q.act == r.act) m = &q;
                if (m) bond (r.id, m->id, 0.01f);
                if (m && g.chance (temperNow * 0.1f * (0.5f + kCast[r.id].temper + r.cross) * (1 - mem.bond[r.id][m->id]))) fight (r, *m);
                else if (b >= r.until) { if (r.act == aCoffee && stoolFree() && g.chance (0.3f)) toKeys (r); else home (r); } else if (g.chance (0.2f)) speak (r, r.act == aCoffee ? sCoffee : sKitchen);
            }
            else if (r.act == aVisit && b >= r.until)
            {
                auto& h = p[r.host];
                if (r.plan == pArgue && (h.act == aPlay || h.act == aSulk) && h.at == kCast[h.id].room) { fight (r, h); continue; }
                if (r.plan == pFiddle) { h.cross = std::min (1.0f, h.cross + 0.35f); bond (r.id, h.id, -0.1f); }
                else if (h.act == aPlay) { borrow (h, r); h.bored *= 0.5f; bond (r.id, h.id, 0.15f); speak (h, sLike); }
                r.bored = 0.1f; home (r);
            }
        }
        if (seated() < 2 && b > 2) for (auto& r : p) if ((r.act == aCoffee || r.act == aKitchen || r.act == aVisit) && r.plan != pArgue) home (r);
        agree(); larderBar();
        dogsLife (k);
    }
    // ---- the sausages
    void larderBar()
    {
        const int b = bar(); auto& q = larder; if (q.hanging > 0) { q.bare = b; return; } if (q.by >= 0)
        {
            auto& r = p[q.by]; const bool walking = r.act == aWalk && r.then == aHang; if (r.act != aHang && ! walking) { q.by = -1; return; } if (walking || b < q.until) return;
            if (q.stage == 1) { q.stage = 2; go (r, rKitchen, kHooks, aHang); } else if (q.stage == 3) { q.hanging = 2; ++q.refills; note (dHang, r.id, 0); yap (r, sHang); q.by = -1; r.act = aKitchen; r.until = b + 2; } return;
        }
        if (b < q.bare + 3) return; int who = -1; for (auto& r : p) if (r.act == aKitchen) who = r.id; if (who < 0 && b > q.bare + 5) for (auto& r : p) if (r.act == aCoffee) who = r.id; if (who < 0 && b > q.bare + 14) for (auto& r : p) if (r.act == aPlay && ! r.follow && canGo (r.id, true)) who = r.id; if (who < 0) return; q.by = who; q.stage = 0; go (p[who], rKitchen, kCupboard, aHang);
    }

    // ---- Wurst
    void yap (Person& r, int what) { if (r.act == aArgue) return; r.say = what; r.sayPick = (int) (pup.next() & 0xffff); r.sayUntil = n + 18; }      // what people say to a dog
    void bark() { dogNoise = nBark; }
    void dogGoes (int room, float x, int then) { go (dog, room, std::clamp (x, 34.0f, 376.0f), then); }
    /** Off to some other room with whatever he has just stolen. */
    void dogBolts (int then) { int to = dog.at; const int from = dog.at; while (to == from) to = pup.i (0, kRooms - 1); dogGoes (to, (float) (kRoom[to].side ? pup.i (246, 276) : pup.i (126, 166)), then); }
    bool dogTo (int act)
    {   // start one of his tricks, if it can be done
        if (act == aKeys) { if (! stoolFree()) return false; dogGoes (rCoffee, kStool, aKeys); return true; }
        if (act == aHowl) { const int i = pup.i (0, 3); if (p[i].act != aPlay && p[i].act != aKeys) return false; dog.mark = i; dogGoes (p[i].at, p[i].x + (kRoom[p[i].at].side ? -26.0f : 34.0f), aHowl); return true; }
        if (act == aGrab) { if (larder.hanging <= 0) return false; dog.mark = -1; dogGoes (rKitchen, 156, aGrab); return true; }
        if (act == aWear) { const int i = pup.chance (0.5f) ? Anton : Otto; if (dog.owner >= 0 || p[i].at == rNowhere || p[i].act == aArgue) return false; dog.mark = i; dogGoes (p[i].at, p[i].x + 12, aGrab); return true; }
        if (act == aSpin) { dog.act = aSpin; dog.until = bar() + 1; note (dTail, 0, 0); return true; }
        if (act == aSleep) { dogGoes (rKitchen, 146, aSleep); return true; }
        const auto& q = p[pup.i (0, 3)]; if (q.at == rNowhere || q.act == aArgue) return false; dogGoes (q.at, q.x + 26, aSit); return true;
    }
    void dogArrives (const Rules&)
    {
        const int b = bar(); auto& g = pup; dog.until = b + g.i (3, 6); if (dog.act == aFeast) note (dFeast, dog.at, 0);
        if (dog.act == aKeys) { if (! stoolFree()) { dog.act = aSit; return; } dog.dir = 1; dog.paw = g.i (55, 76); dog.genius = false; dog.until = b + g.i (3, 5); note (dPaws, 0, 0); }
        else if (dog.act == aHowl) { const auto& q = p[dog.mark]; dog.dir = q.x > dog.x ? 1 : -1; dog.until = b + 3; if (q.at == dog.at) { note (dHowl, dog.mark, 0); yap (p[dog.mark], sHowl); } else dog.act = aSit; }
        else if (dog.act == aGrab)
        {
            if (dog.mark < 0) { dog.sausages = true; --larder.hanging; ++larder.stolen; note (dSausage, 0, 0); bark(); for (auto& q : p) if (q.at == rKitchen) yap (q, sSausage); dogBolts (aFeast); return; }
            auto& v = p[dog.mark]; if (v.at != dog.at || std::abs (v.x - dog.x) > 20 || v.act == aArgue) { dog.act = aSit; return; }     // he moved
            dog.owner = v.id; v.cross = std::min (1.0f, v.cross + 0.2f); note (dWig, v.id, 0); yap (v, sWig); dogBolts (aWear);
        }
        else if (dog.act == aSleep) { dog.until = b + g.i (6, 12); note (dNap, 0, 0); }
        else if (dog.act == aReturn) { auto& v = p[dog.owner]; if (v.at == dog.at || v.at == rNowhere) { note (dWigBack, v.id, 0); yap (v, sThanks); dog.owner = -1; dog.act = aSit; } else dogGoes (v.at, v.x + 14, aReturn); }
    }
    void dogsLife (const Rules& k)
    {
        const int b = bar(); auto& g = pup; if (dog.act == aWalk) return;
        if (dog.act == aHide) { for (auto& w : row) if (w.on) return; dog.act = aSit; dog.until = b; dog.sausages = false; }
        if (dog.act == aKeys && ! dog.genius && b + 2 == dog.until && g.chance (0.3f)) { dog.genius = true; dog.until = b + 3; note (dGenius, 0, 0); int c = 0; for (auto& q : p) if (sounding (q.id) && c < 2) { yap (q, sPerfect); q.sayPick = b + c++; } }
        if (b < dog.until) return;
        if (dog.act == aFeast) dog.sausages = false;
        if (dog.owner >= 0) { auto& v = p[dog.owner]; if (v.at == rNowhere) return; dogGoes (v.at, v.x + 14, aReturn); return; }
        if (dog.act == aKeys) { dog.act = aSit; dog.x -= 10; }
        if (dog.act == aHowl || dog.act == aSpin || dog.act == aSleep || dog.act == aFeast) dog.act = aSit;
        if (b < dog.next) return;
        const float x = g.f(); const int want = k.dog <= 0 ? (x < 0.6f ? aSit : aSleep) : x < 0.16f ? aSit : x < 0.28f ? aSleep : x < 0.36f ? aSpin : x < 0.52f ? aHowl : x < 0.66f ? aKeys : x < 0.88f ? aGrab : aWear;
        dog.next = b + (dogTo (want) ? k.dog >= 2 ? g.i (2, 5) : g.i (7, 14) : 1);
    }
    void dogSounds (const Rules& k, Events& out)
    {
        auto& g = pup; auto fx = [&] (int what, int pitch, float off, float len, int vel, int line = 0) { Event e; e.step = n; e.fx = true; e.note = (uint8_t) what; e.pitch = (uint8_t) pitch; e.off = off; e.len = len; e.vel = (uint8_t) vel; e.line = (uint8_t) line; e.who = Otto; e.bow = bKeys; out.add (e); };
        if (dogNoise >= 0) { if (k.dog > 0) fx (dogNoise, 60, 0, 2, 100); dogNoise = -1; }
        if (k.dog <= 0) return;
        if (dog.act == aHowl && n % 24 == 8) { int q = last[dog.mark]; while (q > 70) q -= 12; while (q < 58) q += 12; fx (nHowl, q, 0, (float) g.i (12, 18), 90); out.e[out.n - 1].bend = g.in (-0.55f, -0.15f); }      // nearly in tune
        if (dog.act != aKeys || stage) return;
        if (dog.genius)
        {   // the leader's part, note for note
            const auto& c = music(); const auto& l = c.line[0]; const int at = where(), tp = ticks (k); for (int i = 0; i < l.count; ++i) if (l.n[i].on >= at && l.n[i].on < at + tp && l.n[i].on < c.last) { int q = l.n[i].pitch + shift(); while (q < 60) q += 12; while (q > 84) q -= 12; fx (nPaws, q, (float) (l.n[i].on - at) / (float) tp, std::max (0.3f, 0.9f * (float) l.n[i].len / (float) tp), 90, 0); }
        }
        else if (g.chance (n % 4 == 0 ? 0.7f : n % 2 == 0 ? 0.42f : 0.12f))
        {   // paws: two or three white notes side by side, wandering up and down
            constexpr int up[12] = { 2, 1, 2, 1, 1, 2, 1, 2, 1, 2, 1, 1 }; auto white = [&up] (int q) { return ((0xAB5 >> (q % 12)) & 1) ? q : q + (up[q % 12] ? 1 : 0); };
            dog.paw = std::clamp (dog.paw + g.i (-5, 5), 50, 80); int q = white (dog.paw); const int c = g.i (2, 3), side = g.i (0, 1); for (int i = 0; i < c; ++i) { fx (nPaws, q, g.in (0, 0.12f), g.in (0.8f, 2.5f), g.i (60, 120), side * 3 + i); q = white (q + 1); }
        }
    }
    /** A canon needs everyone in the same key and on the same page, so these things go to a vote. */
    void agree()
    {
        auto& g = rng; const int have = seated(), need = have >= 2 ? 2 : 1;
        for (auto& r : p) if ((r.act == aPlay || r.act == aKeys) && r.want < 0) for (auto& q : p) if (q.id != r.id && (q.act == aPlay || q.act == aKeys) && q.want >= 0 && g.chance (0.14f + 0.14f * mem.bond[r.id][q.id])) { r.want = q.want; r.wantVal = q.wantVal; r.wantUntil = q.wantUntil; speak (r, sAgree); break; }
        for (auto& r : p)
        {
            if (r.want < 0 || ! plays (r.act)) continue; int c = 0; for (auto& q : p) c += plays (q.act) && q.want == r.want && q.wantVal == r.wantVal;
            if (c < need) { if (g.chance (0.35f)) speak (r, sPersuade); continue; }
            const int kind = r.want, val = r.wantVal; for (auto& q : p) if (q.want == kind) q.want = -1;
            if (kind == qNote) { if (settleKey (music(), val) != key) pending = val; } else if (stage == 0) turn = kind == qTop ? 2 : 1;
        }
    }

    // ---- being told what to do
    void unfollow (Person& r, const Rules& k) { r.follow = 0; const bool was = r.extra != 0; r.extra = 0; if (was && (r.act == aPlay || r.act == aKeys)) { fresh (r, k); speak (r, sDone); } }
    void ask (const Request& q, const Rules& k)
    {
        const int b = bar(); auto& g = rng; const float firm = q.vel / 127.0f;
        auto listed = [&q] (int i) { return ((q.who >> i) & 1) != 0; };
        if (q.kind == qStir)
        {
            int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i) && p[i].act != aArgue) from[c++] = i; if (! c) return;
            auto& a = p[from[g.i (0, c - 1)]]; c = 0; for (int i = 0; i < kPeople; ++i) if (i != a.id && p[i].act == aPlay && p[i].at == kCast[i].room) from[c++] = i;
            if (c) { a.cross = 1; speak (a, sWhat); visit (a, p[from[g.i (0, c - 1)]], true); }
            return;
        }
        if (q.kind == qPeace)
        {
            for (auto& r : p) if (listed (r.id)) { r.cross *= 0.3f; if (r.act == aSulk) r.until = b; }
            for (auto& w : row) if (w.on && (listed (w.a) || listed (w.b))) { if (g.chance (0.35f + k.obey / 200)) settle (w, true, k, nullptr); else speak (p[w.a], sStayOut); }
            return;
        }
        if (q.kind == qDog)
        {   // nobody tells Wurst what to do, but he'll always do something
            if (k.dog <= 0 || dog.act == aHide || dog.owner >= 0 || dog.sausages) return; if (dog.act == aWalk && dog.cl > 0) return; if (dog.act == aKeys) dog.x -= 10;
            const int c = pup.i (0, 3); for (int i = 0; i < 4; ++i) { constexpr int t[4] = { aKeys, aWear, aHowl, aGrab }; if (dog.act != t[(c + i) & 3] && dogTo (t[(c + i) & 3])) { dog.next = b + pup.i (6, 12); return; } }
            return;
        }
        if (q.kind == qKeys && ! stoolFree()) { for (auto& r : p) if (listed (r.id) && ! keys (r.id) && r.act != aArgue) { speak (r, sTaken); break; } return; }
        for (auto& r : p)
        {
            if (! listed (r.id)) continue; if (q.kind == qKeys && (keys (r.id) || ! stoolFree())) continue;    // one stool
            // a second note soon after the first can only say "minor": the first one named the key
            if (q.kind == qNote && n - r.phraseStep < 16) { r.phraseStep = n; if (r.took && r.want == qNote && (q.note - r.phraseRoot + 120) % 12 == 3) r.wantVal = r.phraseRoot % 12 + 12; continue; }
            if (r.act == aArgue) { speak (r, sNotNow); continue; }
            const float c = std::clamp (k.obey / 100 * 1.05f + (firm - 0.6f) * 0.5f - kCast[r.id].stub * 0.35f - r.cross * 0.4f - (r.act == aSulk ? 0.4f : 0.0f), k.obey <= 0 ? 0.0f : 0.03f, k.obey >= 100 ? 1.0f : 0.98f);
            if (firm > 0.75f) r.cross = std::min (1.0f, r.cross + 0.1f);
            const float x = g.f(); const bool yes = x < c || k.obey >= 100;
            if (q.kind == qNote) { r.phraseRoot = q.note; r.phraseStep = n; r.took = yes; }
            if (yes) { speak (r, sYes); carry (r, q.kind, q.note, k); }
            else if (x < c + 0.2f && q.kind != qNote) { speak (r, sLater); r.laterBar = b + g.i (2, 5); r.laterKind = q.kind; }
            else speak (r, sNo);
        }
    }
    void carry (Person& r, int kind, int nt, const Rules& k)
    {
        const int b = bar(); auto& g = rng;
        if (r.act == aArgue) return;
        if (kind == qKeys) { if (! stoolFree()) return; if (plays (r.act) && ! canGo (r.id, true)) { speak (r, sStay); return; } r.sulky = false; toKeys (r); return; }
        if (kind == qBreak) { if (plays (r.act)) { if (canGo (r.id, true)) leave (r, k, g.one ({ rCoffee, rKitchen })); else speak (r, sStay); } return; }
        if (kind == qBack) { if (r.act == aCoffee || r.act == aKitchen || r.act == aVisit || keys (r.id)) home (r); else r.bored *= 0.4f; return; }
        if (kind == qNew || kind == qTop || kind == qNote) { r.want = kind; r.wantVal = kind == qNote ? nt % 12 : 0; r.wantUntil = b + 8; return; }
        r.follow = b + g.i (6, 8 + (int) std::lround (10 * (1 - kCast[r.id].stub)));
        r.extra = kind == qOrnate ? 0.5f : -0.6f; fresh (r, k); if (kind == qPlain) r.man.bow = g.one ({ bSustained, bDetached }); note (dYes, r.id, r.follow - b);
    }

    // ---- one sixteenth of music
    int neighbour (int q, int dir) const
    {   // the next note of the scale, above or below; under a trill the leading note stays sharp
        constexpr int maj = 0xAB5, min = 0x9AD; const int set = key >= 12 ? min : maj, to = sounds() % 12; for (int i = 1; i < 4; ++i) { const int x = q + dir * i; if ((set >> (((x - to) % 12 + 12) % 12)) & 1) return x; } return q + dir * 2;
    }
    void play (const Rules& k, Events& out)
    {
        auto& g = rng; const auto& c = music(); const int tp = ticks (k), s = n & 15, fine = c.fine, at = where(); const float sw = c.beat % (4 * fine) ? 0.0f : k.swing / 100 * 0.33f;
        // Unequal notes, as the French played them: each pair of written sixteenths leans on the first.
        auto lean = [&] (int t) { const float u = (float) (t & (4 * fine - 1)) / (float) (2 * fine); return ((u < 1 ? u * (1 + sw) : (1 + sw) + (u - 1) * (1 - sw)) - u) * (float) (2 * fine) / (float) tp; };
        for (auto& r : p)
        {
            if (! sounding (r.id)) continue; const int id = r.id;
            auto ev = [&] (int nt, float v, float off, float len) { Event e; e.step = n; e.off = std::max (0.0f, off); e.who = (uint8_t) id; e.note = (uint8_t) std::clamp (nt, 0, 127); e.vel = (uint8_t) std::clamp ((int) std::lround (v * 127), 1, 127); e.len = std::max (0.08f, len); e.bow = (uint8_t) r.man.bow; e.vib = r.man.vib; return e; };
            if (r.act == aArgue)
            {   // Everything at once: sawing, sliding, snapping, and bits of some other canon in the wrong key
                const int lo = kCast[id].lo; const float x = g.f();
                if (x < 0.2f) { const int q = lo + g.i (0, 24), m = g.i (2, 4); for (int i = 0; i < m; ++i) { auto e = ev (q + (i & 1), g.in (0.6f, 1), (float) i / (float) m, 1.0f / (float) m); e.bow = bDetached; e.rough = g.in (0.4f, 1); out.add (e); } }
                else if (x < 0.36f) { auto e = ev (lo + g.i (3, 28), g.in (0.6f, 1), 0, g.in (1.5f, 4)); e.bow = bSustained; e.bend = g.in (-14, 14); e.rough = g.in (0.2f, 0.8f); out.add (e); }
                else if (x < 0.46f) { auto e = ev (lo + g.i (0, 20), 1, 0, 1); e.bow = bPlucked; e.rough = 0.6f; out.add (e); }
                else if (x < 0.72f) { const auto& o = kCanon[(canon + 3 + id * 4) % (canon < 14 ? 14 : kCanons)]; const auto& l = o.line[(id + bar()) % o.lines]; const int q = place (o, n * 2 % (o.loop + o.cycle)); for (int i = 0; i < l.count; ++i) if (l.n[i].on >= q && l.n[i].on < q + 2) { int nt = l.n[i].pitch + (id & 1 ? 1 : 6); while (nt < lo) nt += 12; auto e = ev (nt, 0.95f, (float) (l.n[i].on - q) / 2, (float) l.n[i].len / 2); e.bow = bDetached; e.rough = 0.25f; out.add (e); } }
                continue;
            }
            const bool sulk = r.act == aSulk, atKeys = r.act == aKeys; const auto& w = part[id]; bool first = true;
            for (int j = 0; j < 2; ++j)
            {
                if (w.line[j] < 0) continue; const auto& l = c.line[w.line[j]];
                for (int i = (int) (std::lower_bound (l.n, l.n + l.count, at, [] (const Note& a, int t) { return a.on < t; }) - l.n); i < l.count; ++i)
                {
                    const auto& x = l.n[i]; if (x.on >= at + tp) break;
                    if (stage == 0 && x.on >= c.last) break;
                    const int t = x.on, q = pitch (id, j, x.pitch); const float len = (float) x.len / (float) tp, off = (float) (t - at) / (float) tp + lean (t);
                    if (sulk && t % c.beat) continue;                                            // the least they can get away with
                    float v = r.man.dyn * (t % c.bar == 0 ? 1.0f : c.bar % (2 * c.beat) == 0 && t % (c.bar / 2) == 0 ? 0.95f : t % c.beat == 0 ? 0.9f : t % (4 * fine) == 0 ? 0.84f : 0.78f) * (0.95f + 0.05f * std::sin ((float) t / (float) fine * 0.0982f)) * g.in (0.95f, 1.03f);
                    if (! w.own) v *= 0.68f; if (j) v *= 0.85f; if (sulk) v *= 0.6f;
                    const float late = sulk ? 0.16f : t % c.beat ? g.in (0, 0.04f) : g.in (0, 0.02f);
                    auto e = ev (q, v, off + late, len); e.line = (uint8_t) j; if (atKeys) { e.bow = bKeys; e.vib = 0; } last[id] = (uint8_t) q;
                    if (stage == 1 && atKeys)
                    {   // a harpsichord can't swell, so the last chord is spread, with everybody's note in it
                        out.add (e); if (x.on == c.last && j == 0) for (int m = 0, a = 1; m < c.lines; ++m) if (m != w.line[0]) for (int h = 0; h < c.line[m].count; ++h) if (c.line[m].n[h].on == c.last) { auto y = e; int z = c.line[m].n[h].pitch + shift(); while (z < 41) z += 12; while (z > 79) z -= 12; y.note = (uint8_t) z; y.off = e.off + 0.16f * (float) a++; y.line = (uint8_t) (1 + m); y.len = std::max (0.5f, e.len - y.off); out.add (y); }
                        first = false; continue;
                    }
                    if (stage == 1) { e.bow = bSustained; e.vel = (uint8_t) (e.vel * 0.92f); out.add (e); first = false; continue; }
                    if (sulk) { e.bow = bDetached; e.vib = 0; e.rough = 0.12f; e.len = std::min (e.len, 6.0f * (float) fine / (float) tp); out.add (e); continue; }
                    // slurred in beats: only the first note of the beat gets a new bow
                    e.slur = ! atKeys && r.man.bow == bSlurred && t % c.beat != 0 && i > 0 && l.n[i - 1].on + l.n[i - 1].len == t;
                    const float room = std::min (len, (float) (16 - s) - off - late) ; const float th = (float) fine / (float) tp * (k.pace <= 0 ? 0.75f : k.pace >= 2 ? 1.5f : 1.0f);   // one note of a trill
                    const float orn = std::min (1.0f, r.man.orn * (atKeys ? 1.7f : 1.0f));   // shakes are how a harpsichord holds a note
                    const bool can = first && j == 0 && (atKeys || r.man.bow != bPlucked) && i > 0; first = false;
                    if (can && x.len >= 8 * fine && room >= 8 * th && g.chance (orn * (w.own ? 0.3f : 0.1f)))
                    {   // a trill, from the note above
                        const int up = neighbour (q, 1), shakes = std::min (6, (int) (room * 0.75f / th)) / 2 * 2; for (int a = 0; a < shakes; ++a) { auto y = e; y.note = (uint8_t) (a & 1 ? q : up); y.off = e.off + (float) a * th; y.len = th; y.slur = a > 0; out.add (y); }
                        auto y = e; y.off = e.off + (float) shakes * th; y.len = std::max (0.1f, len - (float) shakes * th); y.slur = true; out.add (y);
                    }
                    else if (can && x.len >= 4 * fine && t % (4 * fine) == 0 && room >= 4 * th && g.chance (orn * 0.22f))
                    {   // a mordent
                        const float mt = th * 0.75f; const int dn = neighbour (q, -1); auto y = e; y.len = mt; out.add (y); y.note = (uint8_t) dn; y.off = e.off + mt; y.slur = true; out.add (y); y = e; y.off = e.off + 2 * mt; y.len = std::max (0.1f, len - 2 * mt); y.slur = true; out.add (y);
                    }
                    else { if (atKeys) e.len = len * 0.9f; else if (r.man.bow == bLifted) e.len = len * (x.len <= 4 * fine ? 0.6f : 0.55f); else if (r.man.bow == bDetached) e.len = len * 0.93f; out.add (e); }
                }
            }
        }
    }
    float temperNow = 0.45f; int keyKnob = 7, pending = -1, voted = -1, dogNoise = -1;
};
} // namespace goldberg
