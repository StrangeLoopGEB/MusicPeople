// What the Ravi and Otto houses have in common: four people who play, get bored, visit, fall out and are asked for things, and an animal
// who gets about by leaping or flying. What they play, and what the animal is like, is up to each house: see House in ravi/ and otto/.
//
// Nothing here knows about audio, JUCE or real time. Everything follows from the seed, the memory, the house rules, the requests and the position.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace acoustic
{
inline constexpr int kPeople = 4;
enum Room { r0, r1, r2, rLounge, rKitchen, r3, kRooms, rNowhere = -1 };       // the four have a room each, in this order
enum Act { aPlay, aSulk, aArgue, aReady, aWalk, aLounge, aKitchen, aVisit };
enum Plan { pNone, pJam, pArgue, pFiddle };
enum Ask { qNote, qNew, qLively, qCalm, qBreak, qBack, qStir, qPeace, qEnd, qPet, qSolo, qPot, qRound, qHark /* the last three only in houses with visitors */, kAsks };
enum Say { sNone, sYes, sNo, sLater, sBored, sStay, sLounge, sKitchen, sRow, sSorry, sSulk, sDone, sVisit, sLike, sNotNow, sWhat, sStayOut, sPersuade, sAgree, sBravo, sPet, kSays = sPet + 8 };   // the last eight are what people say to the animal
enum DiaryLine { dUp, dKitchen, dLounge, dFiddle, dDropIn, dOffToSee, dBored, dRow, dMadeUp, dStormed, dSulkOver, dBack, dPiece, dStage, dSolo, dVoted, dYes, dShared, dEcho, dKey, dPet /* a says what the animal did, b to whom */, kDiaryLines };

inline constexpr int kFloorY[3] = { 230, 164, 98 };
struct RoomInfo { int floor, side; };
inline constexpr RoomInfo kRoom[kRooms] = { { 2, 0 }, { 2, 1 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } };
struct Cast { const char* name; const char* ins; const char* kit; int room, homeX; float stub, temper, span; };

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

struct Memory
{
    int night = 1; float bond[kPeople][kPeople] = {}; float cross[kPeople] = { 0.1f, 0.1f, 0.1f, 0.1f };
    int fav[kPeople] = { -1, -1, -1, -1 };                                    // the raga or maqam each of them would choose
    float fond[kPeople] = { 0.5f, 0.5f, 0.5f, 0.5f };                         // whom the animal has taken to
};
/** piece and beat: 0 leaves it to them. pet: 0 good, 1 as usual, 2 a menace. key: 0 to 11, or 12 for whatever is usual. */
struct Rules { float obey = 55, span = 45, social = 50, temper = 35, patience = 40, fire = 50, orn = 55, loose = 50, guests = 0; int key = 2, piece = 0, beat = 0, form = 0, pet = 1; };

struct Request { int32_t step = 0; uint8_t kind = 0, who = 0, note = 0, vel = 100, fromMidi = 0; };
struct Log
{
    static constexpr int kMax = 2048; Request r[kMax]; int n = 0;
    int find (int step) const { int a = 0, b = n; while (a < b) { const int m = (a + b) / 2; if (r[m].step < step) a = m + 1; else b = m; } return a; }
    bool add (const Request& q) { if (n >= kMax) return false; const int i = find (q.step + 1); std::memmove (r + i + 1, r + i, sizeof (Request) * (size_t) (n - i)); r[i] = q; ++n; return true; }
    bool dropMidi (int step) { bool any = false; for (int i = find (step); i < n && r[i].step == step;) { if (r[i].fromMidi) { std::memmove (r + i, r + i + 1, sizeof (Request) * (size_t) (n - i - 1)); --n; any = true; } else ++i; } return any; }
};

enum Instrument { iSitar, iChikari /* the sitar's high strings */, iTanpura, iBansuri, iTabla, iOud, iQanun, iNay, iDarbuka, iRiq,
    iFiddle, iWhistle, iPipes, iPipeDrone, iBox /* a button accordion */, iBoxBass, iBouzouki, iBodhran, iSine, iSinger, iViola, iGong, iPiano, iPrepared /* with bolts and rubbers between the strings */, iBongo, iTenor /* a tenor saxophone */, iBass /* a double bass, plucked */, iKit /* jazz drums */, iSwoop /* circuits, from here: one that slides about */, iClang /* two multiplied together */, iBlip, iThrob, iHaze, iGuitar /* electric, and it goes through whatever amplifier its owner has */, iHarp /* a mouth organ, into a cheap microphone */, iLowGuitar, iHard /* drums, hit a great deal harder */, /* and noises: */ xSlam, xMonkey, xBird, xSeeds, xSqueak, xThud,
    xBark, xGlass, xCheer, xBoil, xCluck, xBubble, xSnore, xLaugh, xStep, xHum, xPoet, xSnap, xMatch, xCough, xWings, xGrowl, xSquelch, xPurr, xRoar, xScan, xHowl /* at the moon */, xSizzle, xMiaow, xShout /* into a microphone, by somebody who means it */ };
enum Manner { mPlain, mVibrato, mAndolan /* a slow, wide sway */, mGamak /* a quick, heavy shake */, mTrill };
/** One thing played. Times are in sixteenths. The pitch is note + fine, because these scales don't keep to the piano's twelve. */
struct Event
{
    int32_t step = 0; float off = 0, len = 1; uint8_t who = 0, note = 60, vel = 100, ins = 0, how = mPlain; bool fx = false, slur = false /* no new stroke: the same string pulled to another pitch */;
    float fine = 0, slide = 0 /* semitones it starts away */, orn = 0, dull = 0;
    void pitch (float p) { note = (uint8_t) std::clamp ((int) std::lround (p), 0, 127); fine = std::clamp (p - (float) note, -1.0f, 1.0f); }
};
struct Events { static constexpr int kMax = 160; Event e[kMax]; int n = 0; void add (const Event& x) { if (n < kMax) e[n++] = x; } };

/** The strokes of each drum, as MIDI notes. */
enum Stroke { tGe = 36, tKe = 37, tNa = 38, tTin = 39, tTe = 42, tRe = 43, tTun = 45,   kKick = 36, kRim = 37, kSnare = 38, kBrush = 40, kLow = 41, kTap = 39 /* a brush, patted */, kHatShut = 42, kHatFoot = 44, kMid = 45, kHigh = 48, kCrash = 49, kRide = 51,   dDum = 36, dKa = 37, dTek = 38, dSlap = 39, dJingle = 42, dRoll = 46 };

struct Way { int16_t x = 0; int8_t climb = 0; };
struct Body
{
    float x = 130, cl = 0; int f = 0, act = aKitchen, then = aKitchen, at = rKitchen, to = rKitchen, dir = 1, nw = 0; Way w[8];
    void shift() { for (int i = 1; i < nw; ++i) w[i - 1] = w[i]; --nw; }
    float drawX() const { return cl > 0 && nw ? (w[0].climb > 0 ? 191 + 28 * cl : 219 - 28 * cl) : x; }
    float drawY() const { return (float) kFloorY[f] - (cl > 0 && nw ? 66 * cl * w[0].climb : 0); }
};
/** Something about to be played. p is in semitones from the home note. */
struct Tone { int32_t at = 0; float off = 0, len = 1, p = 0, v = 0.6f, slide = 0, orn = 0, dull = 0; uint8_t how = mPlain, ins = 0; bool slur = false; };
struct Person : Body
{
    static constexpr int kQueue = 224;
    int id = 0, since = 0, until = 0, follow = 0, host = 0, plan = pNone; float bored = 0, cross = 0, extra = 0; bool forced = false, sulky = false, took = false, errand = false /* off to fetch something, and then carrying on as before */;
    int want = -1, wantVal = 0, wantUntil = 0, nPhrase = 0, phrase[12] = {}, phraseStep = -999, laterBar = 0, laterKind = -1, say = sNone, sayPick = 0, sayUntil = 0;
    Tone q[kQueue]; int nq = 0, iq = 0; int32_t nextAt = 0; float last = 0;                     // what's lined up, and the last note played
    void push (const Tone& t) { if (nq < kQueue) q[nq++] = t; } void clear() { nq = iq = 0; } bool idle() const { return iq >= nq; }
};
/** The animal doesn't use the stairs. It goes by way of the stairwell, up or down or across, however it likes. */
struct Pet
{
    float x = 150, y = 230; int act = 0, then = 0, dir = 1, until = 0, next = 8, mark = -1, legs = 0, since = 0, nw = 0, count = 0, at = rKitchen; float wx[5] = {}, wy[5] = {}; bool going = false, clever = false, carrying = false;
    static int roomAt (float x, float y) { const int f = y > 172 ? 0 : y > 106 ? 1 : 2, s = x > 205; return f == 2 ? s : f == 1 ? 2 + s : 4 + s; }
    void go (float tx, float ty, int what)
    {
        nw = 0; const bool same = roomAt (x, y) == roomAt (tx, ty); if (! same) { const float a = std::max (0.0f, (float) kFloorY[roomFloor (x, y)] - 30), b = (float) kFloorY[roomFloor (tx, ty)] - 30; wx[nw] = 203; wy[nw++] = a; if (a != b) { wx[nw] = 206; wy[nw++] = b; } } wx[nw] = tx; wy[nw++] = ty; then = what; going = true; at = rNowhere;
    }
    static int roomFloor (float x, float y) { return kRoom[roomAt (x, y)].floor; }
    bool move (float speed)
    {
        if (! going) return false; float left = speed; while (nw && left > 0) { const float dx = wx[0] - x, dy = wy[0] - y, d = std::sqrt (dx * dx + dy * dy); if (std::abs (dx) > 0.5f) dir = dx > 0 ? 1 : -1; if (d <= left) { x = wx[0]; y = wy[0]; left -= d; for (int i = 1; i < nw; ++i) { wx[i - 1] = wx[i]; wy[i - 1] = wy[i]; } --nw; } else { x += dx / d * left; y += dy / d * left; left = 0; } }
        if (nw) return false; going = false; act = then; at = roomAt (x, y); return true;
    }
};
struct Row { int a = -1, b = -1, until = 0; bool on = false; };
struct Diary { int bar = 0, line = -1, a = 0, b = 0; };

/** D is the house. It has: cast(), begin (k), settleIn (person), music (k, out), wild (person, out), echo (person), decide (kind), petLife (k, out), petArrives (k, out), petMusic (k, out), petHides(), prod (k, out). */
template <typename D> class Household
{
public:
    static constexpr int kDiary = 6;
    Rng rng, paws; int n = 0, nDiary = 0, tonic = 2, wantKey = -1; Person p[kPeople]; Pet pet; Row row[2]; Diary diary[kDiary]; Memory mem;

    int bar() const { return n >> 4; }
    bool sounding (int i) const { return p[i].act == aPlay || p[i].act == aSulk || p[i].act == aArgue; } bool able (int i) const { return p[i].act == aPlay; } bool mad (int i) const { return p[i].act == aArgue; }

    void reset (uint32_t seed, const Memory& m, const Rules& k)
    {
        me() = D(); mem = m; rng.seed (seed); paws.seed (seed * 31u + 17u);
        for (int i = 0; i < kPeople; ++i) { auto& r = p[i]; const auto& c = D::cast()[i]; r.id = i; r.x = (float) c.homeX; r.at = c.room; r.f = kRoom[r.at].floor; r.act = aPlay; r.cross = m.cross[i]; r.bored = 0.1f * (float) i; }
        note (dUp, 0, 0); me().begin (k);
    }
    Memory remember() const { Memory m = mem; ++m.night; for (int i = 0; i < kPeople; ++i) { m.cross[i] = p[i].cross * 0.5f; for (int j = 0; j < kPeople; ++j) m.bond[i][j] *= 0.9f; } return m; }
    void step (const Rules& k, const Log& log, Events& out)
    {
        for (int i = log.find (n); i < log.n && log.r[i].step == n; ++i) ask (log.r[i], k, out);
        for (auto& r : p) if (walk (r, 6.0f)) arrive (r); if (pet.move (pet.legs > 0 ? 26.0f : 13.0f)) me().petArrives (k, out);
        if ((n & 15) == 0) onBar (k, out); for (auto& r : p) if (r.nPhrase >= 3 && r.took && n - r.phraseStep == 7) { me().echo (r); note (dEcho, r.id, 0); r.nPhrase = 0; }
        me().music (k, out); for (auto& r : p) if (r.act == aArgue) me().wild (r, out); me().petMusic (k, out); ++n;
    }

    void special (const Request&, const Rules&, Events&) {}
protected:
    D& me() { return static_cast<D&> (*this); } static const Cast& who (int i) { return D::cast()[i]; }
    void note (int line, int a, int b) { if (nDiary == kDiary) { for (int i = 1; i < kDiary; ++i) diary[i - 1] = diary[i]; --nDiary; } diary[nDiary++] = { bar() + 1, line, a, b }; }
    void speak (Person& r, int what, int steps = 14) { r.say = what; r.sayPick = (int) (rng.next() & 0xffff); r.sayUntil = n + steps; }
    void yap (Person& r, int what) { if (r.act == aArgue) return; r.say = sPet + what; r.sayPick = (int) (paws.next() & 0xffff); r.sayUntil = n + 18; }
    /** The same, with dice from somewhere else, so that it changes nothing they play. */
    void mutter (Person& r, int what, int pick, int steps = 22) { if (r.act == aArgue) return; r.say = sPet + what; r.sayPick = pick; r.sayUntil = n + steps; }
    void bond (int a, int b, float d) { const float v = std::clamp (mem.bond[a][b] + d, -1.0f, 1.0f); mem.bond[a][b] = mem.bond[b][a] = v; }
    void noise (Events& out, int ins, float v, float len = 4, float pitch = 60, float off = 0) { Event e; e.step = n; e.off = off; e.who = 3; e.ins = (uint8_t) ins; e.fx = true; e.vel = (uint8_t) std::clamp (v * 127, 1.0f, 127.0f); e.len = len; e.pitch (pitch); out.add (e); }
    static float spot (int room, int id) { constexpr float kit[4] = { 62, 84, 142, 164 }, lounge[4] = { 262, 286, 310, 334 }; return room == rLounge ? lounge[id] : kit[id]; }
    void put (Person& r, int room, int act) { r.at = room; r.f = kRoom[room].floor; r.x = spot (room, r.id); r.act = act; }
    /** Plays whatever is lined up for this sixteenth. */
    void queue (Person& r, float home, Events& out, float loud = 1)
    {
        while (r.iq < r.nq && r.q[r.iq].at < n) ++r.iq; for (; r.iq < r.nq && r.q[r.iq].at == n; ++r.iq)
        {
            const auto& t = r.q[r.iq]; r.last = t.p; if (! able (r.id) && r.act != aSulk) continue; if (r.act == aSulk && (r.iq % 3 || t.len < 2)) continue;
            Event e; e.step = n; e.off = std::max (0.0f, t.off); e.len = std::max (0.1f, t.len); e.who = (uint8_t) r.id; e.ins = t.ins; e.pitch (home + t.p); e.vel = (uint8_t) std::clamp ((int) std::lround (t.v * loud * (r.act == aSulk ? 0.55f : 1.0f) * 127), 1, 127); e.slide = t.slide; e.orn = t.orn; e.how = t.how; e.slur = t.slur; e.dull = t.dull; out.add (e);
        }
    }

    // ---- getting about. Speeds are per sixteenth, so they walk in time.
    static void go (Body& r, int room, float x, int then)
    {
        const bool keep = r.cl > 0 && r.nw > 0; const Way first = r.w[0]; int f = r.f; r.nw = 0; if (keep) { r.w[r.nw++] = first; f += first.climb; }
        while (f != kRoom[room].floor) { const int d = kRoom[room].floor > f ? 1 : -1; r.w[r.nw++] = { (int16_t) (d > 0 ? 191 : 219), 0 }; r.w[r.nw++] = { 0, (int8_t) d }; f += d; } r.w[r.nw++] = { (int16_t) x, 0 }; r.act = aWalk; r.then = then; r.to = room; r.at = rNowhere;
    }
    static bool walk (Body& r, float speed)
    {
        if (r.act != aWalk) return false;
        if (r.nw) { const Way w = r.w[0]; if (w.climb) { r.cl += speed / 50; r.dir = w.climb; if (r.cl >= 0.999f) { r.f += w.climb; r.x = w.climb > 0 ? 219.0f : 191.0f; r.cl = 0; r.shift(); } } else { const float d = w.x - r.x; if (std::abs (d) > 0.01f) r.dir = d > 0 ? 1 : -1; if (std::abs (d) <= speed) { r.x = w.x; r.shift(); } else r.x += d > 0 ? speed : -speed; } }
        if (r.nw) return false; r.at = r.to; r.act = r.then; return true;
    }
    void errand (Person& r, int room, float x, int then) { go (r, room, x, then); r.errand = true; }
    void home (Person& r) { r.errand = false; go (r, who (r.id).room, (float) who (r.id).homeX, aReady); }
    void arrive (Person& r)
    {
        if (r.errand) { r.errand = false; return; } const int b = bar(); if (r.act == aLounge || r.act == aKitchen) { r.until = b + rng.i (4, 9); speak (r, r.act == aLounge ? sLounge : sKitchen); r.dir = r.id < 2 ? 1 : -1; note (r.act == aLounge ? dLounge : dKitchen, r.id, 0); }
        else if (r.act == aVisit)
        {
            auto& h = p[r.host]; r.dir = who (h.id).homeX > r.x ? 1 : -1; if (h.at != who (h.id).room) { r.plan = pFiddle; r.until = b + 3; note (dFiddle, r.id, h.id); return; }
            if (r.plan != pArgue) r.plan = rng.chance (temperNow * (0.25f + 0.5f * who (r.id).temper + (r.cross + h.cross) * 0.6f) * (1 - mem.bond[r.id][h.id])) ? pArgue : pJam; r.until = b + (r.forced ? 1 : rng.i (2, 5)); r.forced = false; speak (r, sVisit); note (dDropIn, r.id, h.id);
        }
        else r.dir = 1;
    }
    void visit (Person& r, Person& h, bool angry) { r.errand = false; r.host = h.id; r.plan = angry ? pArgue : pNone; r.forced = angry; const int s = kRoom[who (h.id).room].side; go (r, who (h.id).room, (float) (who (h.id).homeX + (s ? -34 - r.id * 5 : 40 + r.id * 5)), aVisit); }
    /** Somebody has to carry the tune, and two in all have to be left. */
    bool canGo (int i) const { int c = 0; bool tune = false; for (int j = 0; j < kPeople; ++j) if (j != i && sounding (j)) { ++c; tune |= D::carries (j) && p[j].act != aArgue; } return c >= 2 && tune; }
    void leave (Person& r, const Rules& k, int where = rNowhere)
    {
        r.errand = false; speak (r, sBored); if (where == rNowhere && rng.chance (0.1f + 0.8f * k.social / 100))
        {
            float w[kPeople] = {}, sum = 0; for (int j = 0; j < kPeople; ++j) if (j != r.id && (p[j].act == aPlay || p[j].act == aSulk)) sum += w[j] = 1.05f + 0.8f * mem.bond[r.id][j];
            if (sum > 0) { float x = rng.f() * sum; int last = 0; for (int j = 0; j < kPeople; ++j) { if (w[j] <= 0) continue; last = j; if ((x -= w[j]) <= 0) break; } note (dOffToSee, r.id, last); visit (r, p[last], false); return; }
        }
        const int w = where == rNowhere ? rng.one ({ rLounge, rKitchen }) : where; note (dBored, r.id, 0); go (r, w, spot (w, r.id), w == rLounge ? aLounge : aKitchen);
    }
    void fight (Person& a, Person& b) { for (auto* r : { &a, &b }) { r->act = aArgue; r->nw = 0; r->cl = 0; r->follow = 0; r->want = -1; r->cross = 1; r->clear(); } a.dir = b.x >= a.x ? 1 : -1; b.dir = -a.dir; bond (a.id, b.id, -0.1f); for (auto& q : row) if (! q.on) { q = { a.id, b.id, bar() + rng.i (3, 6), true }; break; } note (dRow, a.id, b.id); me().petHides(); }
    void settle (Row& w, bool peace, Events* out)
    {
        w.on = false; auto& a = p[w.a]; auto& b = p[w.b]; const bool ok = peace || rng.chance (std::clamp (0.5f + 0.3f * mem.bond[a.id][b.id], 0.1f, 0.9f)); bond (a.id, b.id, ok ? 0.25f : -0.2f);
        if (ok) { for (auto* r : { &a, &b }) { r->cross = 0.1f; speak (*r, sSorry); } note (dMadeUp, a.id, b.id); } else { if (out) noise (*out, xSlam, 0.8f); note (dStormed, a.id, b.id); }
        for (auto* r : { &a, &b }) { r->bored = 0.15f; r->nextAt = n + 4; if (! ok) { r->sulky = true; speak (*r, sSulk); } if (r->at == who (r->id).room) { r->act = ok ? aPlay : aSulk; r->until = bar() + 6; r->sulky = false; } else home (*r); }
    }

    // ---- decisions, once a bar
    void onBar (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; temperNow = k.temper / 100; for (auto& w : row) if (w.on) { if (b >= w.until) settle (w, false, &out); else speak (p[g.chance (0.5f) ? w.a : w.b], sRow, 12); }
        for (auto& r : p)
        {
            if (r.act != aArgue) r.cross = std::max (0.0f, r.cross - 0.012f); if (r.laterKind >= 0 && b >= r.laterBar) { const int kind = r.laterKind; r.laterKind = -1; carry (r, kind, 0, k); }
            if (r.follow && b >= r.follow) { r.follow = 0; r.extra = 0; if (r.act == aPlay) speak (r, sDone); } if (r.want >= 0 && b >= r.wantUntil) r.want = -1;
            if (r.act == aPlay) { r.bored = std::min (1.0f, r.bored + g.in (0.6f, 1.4f) / (9 * std::exp2 (k.span / 100 * 3) * who (r.id).span)); if (r.bored >= 1 && b % 2 == 0) { if (canGo (r.id) && me().mayLeave (r.id)) leave (r, k); else { r.bored = 0.75f; if (g.chance (0.4f)) speak (r, sStay); } } }
            else if (r.act == aSulk) { if (b >= r.until) { r.act = aPlay; r.since = b; note (dSulkOver, r.id, 0); } }
            else if (r.act == aReady) { r.since = b; r.bored = 0; r.dir = 1; if (r.sulky) { r.act = aSulk; r.sulky = false; r.until = b + 5; } else { r.act = aPlay; note (dBack, r.id, 0); } r.clear(); r.nextAt = n; me().settleIn (r); }
            else if (r.act == aLounge || r.act == aKitchen)
            {
                r.bored = std::max (0.0f, r.bored - 0.12f); Person* m = nullptr; for (auto& q : p) if (&q != &r && q.act == r.act) m = &q; if (m) bond (r.id, m->id, 0.01f);
                if (m && g.chance (temperNow * 0.1f * (0.5f + who (r.id).temper + r.cross) * (1 - mem.bond[r.id][m->id]))) fight (r, *m); else if (b >= r.until) home (r); else if (g.chance (0.18f)) speak (r, r.act == aLounge ? sLounge : sKitchen);
            }
            else if (r.act == aVisit && b >= r.until)
            {
                auto& h = p[r.host]; if (r.plan == pArgue && (h.act == aPlay || h.act == aSulk) && h.at == who (h.id).room) { fight (r, h); continue; }
                if (r.plan == pFiddle) { h.cross = std::min (1.0f, h.cross + 0.35f); bond (r.id, h.id, -0.1f); } else if (h.act == aPlay) { h.bored *= 0.4f; mem.fav[h.id] = mem.fav[r.id] >= 0 ? mem.fav[r.id] : mem.fav[h.id]; bond (r.id, h.id, 0.15f); speak (h, sLike); note (dShared, h.id, r.id); } r.bored = 0.1f; home (r);
            }
        }
        int tune = 0, all = 0; for (int i = 0; i < kPeople; ++i) { all += sounding (i); tune += D::carries (i) && sounding (i); } if ((tune == 0 || all < 2) && b > 1) for (auto& r : p) if (r.act == aLounge || r.act == aKitchen || (r.act == aVisit && r.plan != pArgue)) if (tune || D::carries (r.id)) { home (r); break; }
        agree(); me().petLife (k, out);
    }
    /** A new piece, an ending or another key needs two who want it. Anyone who wants it tries to talk the others round. */
    void agree()
    {
        auto& g = rng; int have = 0; for (int i = 0; i < kPeople; ++i) have += able (i); const int need = have >= 2 ? 2 : 1;
        for (auto& r : p) if (able (r.id) && r.want < 0) for (auto& q : p) if (q.id != r.id && able (q.id) && q.want >= 0 && g.chance (0.2f + 0.15f * mem.bond[r.id][q.id])) { r.want = q.want; r.wantVal = q.wantVal; r.wantUntil = q.wantUntil; speak (r, sAgree); break; }
        for (auto& r : p) { if (r.want < 0 || ! able (r.id)) continue; int c = 0; for (auto& q : p) c += able (q.id) && q.want == r.want && q.wantVal == r.wantVal; if (c < need) { if (g.chance (0.35f)) speak (r, sPersuade); continue; } const int kind = r.want, val = r.wantVal; for (auto& q : p) if (q.want == kind) q.want = -1; if (kind == qNote) { wantKey = val; note (dKey, val, 0); } else { note (dVoted, r.id, kind); me().decide (kind); } }
    }

    // ---- being told what to do
    void ask (const Request& q, const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; const float firm = q.vel / 127.0f; auto listed = [&q] (int i) { return ((q.who >> i) & 1) != 0; };
        if (q.kind == qStir)
        {
            int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i) && p[i].act != aArgue) from[c++] = i; if (! c) return; auto& a = p[from[g.i (0, c - 1)]]; c = 0; for (int i = 0; i < kPeople; ++i) if (i != a.id && p[i].act == aPlay && p[i].at == who (i).room) from[c++] = i;
            if (c) { a.cross = 1; speak (a, sWhat); visit (a, p[from[g.i (0, c - 1)]], true); } return;
        }
        if (q.kind == qPeace) { for (auto& r : p) if (listed (r.id)) { r.cross *= 0.3f; if (r.act == aSulk) r.until = b; } for (auto& w : row) if (w.on && (listed (w.a) || listed (w.b))) { if (g.chance (0.35f + k.obey / 200)) settle (w, true, nullptr); else speak (p[w.a], sStayOut); } return; }
        if (q.kind == qPet) { me().prod (k, out); return; } if (q.kind > qSolo) { me().special (q, k, out); return; }
        if (q.kind == qSolo)
        {   // the first who says yes has the floor
            int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i) && able (i) && D::solos (i)) from[c++] = i; while (c) { const int j = g.i (0, c - 1); if (askOne (p[from[j]], q, firm, k)) return; from[j] = from[--c]; } return;
        }
        for (auto& r : p) if (listed (r.id)) askOne (r, q, firm, k);
    }
    bool askOne (Person& r, const Request& q, float firm, const Rules& k)
    {
        const int b = bar(); auto& g = rng; if (q.kind == qNote && r.nPhrase && n - r.phraseStep < 7) { r.phraseStep = n; if (r.nPhrase < 12) r.phrase[r.nPhrase++] = q.note; if (r.nPhrase == 3) r.want = -1; return r.took; }     // several notes are a tune, not a key
        if (r.act == aArgue) { speak (r, sNotNow); return false; }
        const float c = std::clamp (k.obey / 100 * 1.05f + (firm - 0.6f) * 0.5f - who (r.id).stub * 0.35f - r.cross * 0.4f - (r.act == aSulk ? 0.4f : 0.0f), k.obey <= 0 ? 0.0f : 0.03f, k.obey >= 100 ? 1.0f : 0.98f); if (firm > 0.75f) r.cross = std::min (1.0f, r.cross + 0.1f);
        const float x = g.f(); const bool yes = x < c || k.obey >= 100; if (q.kind == qNote) { r.nPhrase = 1; r.phrase[0] = q.note; r.phraseStep = n; r.took = yes; }
        if (yes) { speak (r, sYes); carry (r, q.kind, q.note, k); } else if (x < c + 0.2f && q.kind != qNote) { speak (r, sLater); r.laterBar = b + g.i (2, 5); r.laterKind = q.kind; } else speak (r, sNo); return yes;
    }
    void carry (Person& r, int kind, int nt, const Rules& k)
    {
        const int b = bar(); auto& g = rng; if (r.act == aArgue) return; if (kind == qBreak) { if (r.act == aPlay || r.act == aSulk) { if (canGo (r.id)) leave (r, k, g.one ({ rLounge, rKitchen })); else speak (r, sStay); } return; }
        if (kind == qBack) { if (r.act == aLounge || r.act == aKitchen || r.act == aVisit || (r.act == aWalk && r.then != aReady)) home (r); else r.bored *= 0.4f; return; } if (kind == qNew || kind == qEnd || kind == qNote) { r.want = kind; r.wantVal = kind == qNote ? nt % 12 : 0; r.wantUntil = b + 8; return; }
        if (kind == qSolo) { me().solo (r); return; } r.follow = b + g.i (8, 10 + (int) std::lround (10 * (1 - who (r.id).stub))); r.extra = kind == qLively ? 0.4f : -0.4f; note (dYes, r.id, r.follow - b); me().hurry (kind == qLively);
    }
    float temperNow = 0.35f;
};
} // namespace acoustic
