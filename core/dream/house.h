// The Dream house: Juniper (sine waves), River (piano), Marigold (voice) and Moss (viola and a gong), holding a few notes for a very long time.
// After the Theatre of Eternal Music, and the idea of a house where a chord is always on. The lounge is the dream room: beanbags, lava lamps, bongos,
// visitors in no hurry at all. And chickens.
//
// All the notes are whole-number ratios above one low hum, so they lock together and beat against each other instead of making tunes. A Field is which of them
// are in use. When the field moves, nobody jumps: each of them finds the new notes the next time they breathe, change bow or run out of tape.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/guests.h"

namespace dream
{
using namespace acoustic;
enum { Juniper, River, Marigold, Moss };
inline constexpr Cast kCast[kPeople] = { { "Juniper", "Sine waves", "the oscillators", r0, 92, 0.3f, 0.25f, 1.7f }, { "River", "Piano", "the piano", r1, 300, 0.4f, 0.4f, 1.1f }, { "Marigold", "Voice", "the microphone", r2, 92, 0.2f, 0.3f, 1.2f }, { "Moss", "Viola and gong", "the viola", r3, 312, 0.45f, 0.3f, 1.4f } };

/** Notes in semitones above the hum. Each is a ratio of small whole numbers, given beside it. */
struct Field { const char* name; int n; float s[6]; };
inline constexpr int kFields = 6;
inline constexpr Field kField[kFields] = { { "The hum", 4, { 0, 7.01955f, 12, 19.01955f } /* 1 3:2 2 3:1 */ }, { "Open sky", 5, { 0, 2.0391f, 7.01955f, 9.68826f, 12 } /* 1 9:8 3:2 7:4 2 */ }, { "Blue smoke", 5, { 0, 2.66871f, 7.01955f, 9.68826f, 14.66871f } /* 1 7:6 3:2 7:4 7:3 */ },
    { "Telegraph wires", 5, { 0, 4.98045f, 6.03000f, 7.01955f, 12 } /* 12:16:17:18:24 */ }, { "Slow sunrise", 5, { 0, 4.70781f, 7.01955f, 9.05865f, 14.0391f } /* 1 21:16 3:2 27:16 9:4 */ }, { "Under the hill", 5, { 0, 4.98045f, 7.01955f, 11.72736f, 16.98045f } /* 1 4:3 3:2 63:32 8:3 */ } };
enum PianoWay { wSparse, wCloud, wPrepared, wWays };
inline constexpr const char* const kWay[wWays] = { "a few notes", "clouds", "prepared" };
enum Lines { lNibble = 92, lOutCold, lHenUp, lHark = 95, lAgree, lIn = 100, lOut, lSmoke = 110, lBong, lBongos, lHungry, lPizza, lBurnt, lEaten, lAsleep, lAwake, lSway, lField = 120, lWay, lEgg = 130, lHen, lScared, lNest, lHatch, lTooMany, lShooing, lAllOut };

/** A chicken. It goes where it likes until somebody gets too near. */
struct Hen : Body { float tx = 100; int until = 0, scared = 0 /* until this step */, colour = 0; bool peck = false; int nibble = 0 /* at the plants on the kitchen table, until this step */, asleep = 0 /* until this step */, grown = 0 /* a chick until this step */, mum = 0; bool leaving = false; };
inline constexpr int kHens = 30, kCrowd = 25 /* any more than this and somebody will have had enough */;
/** In the hay, in with Moss. One of them lays, somebody sits, and in the end there are more chickens. */
struct Nest { int hen = -1, eggs = 0, want = 0, next = 90 /* the step the next thing happens */, hatched = 0; bool sitting = false; };
inline constexpr float kNestX = 249;
/** Seeing them out. who: one of the four, or 10 + a visitor. */
struct Shoo { int who = -1, leg = -1, since = 0, times = 0; bool on = false; };
struct Pizza { int state = 0 /* 1 in the oven, 2 ready, 3 burnt */, at = 0, slices = 0, made = 0; };

class House : public Company<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pPiano | 1u << pViola;      // the recordings it plays
    static constexpr int kNames = 12; static float seat (int i) { constexpr float x[kGuests] = { 262, 288, 314, 340, 275, 327, 301, 250 }; return x[i % kGuests]; }
    int field = 0, wasField = 0, fieldUntil = 0, way = wSparse, wayUntil = 0, claim = 0, soloist = -1, soloUntil = 0, keyRule = -1, motif[7] = {}, motifN = 5, cloudAt = 0, bongos = -1 /* which visitor */, scares = 0; Hen hen[kHens]; int hens = 5, flock = 5 /* how many there should be */; Nest nest; Shoo shoo; Pizza pizza; int harkAt = 0, plantsAt = 120; int pianist = -1 /* a hen */, pianoUntil = 0; float swell = 0;

    static const Cast* cast() { return kCast; } static bool carries (int i) { return i != River; } static bool solos (int) { return true; }
    const Field& now() const { return kField[field]; } float baseNote() const { return 36.0f + (float) (tonic > 6 ? tonic - 12 : tonic); } float push() const { return 1; } float haze() const { float h = 0; for (auto& g : guest) if (g.here() && g.at == rLounge) h += g.merry * 0.22f; return std::min (1.0f, h); }

    /** How far the light in the kitchen is from the nearest octave of the hum, in cents. It isn't up to anybody: it's the mains. */
    int lightCents() const { const float m = 69 + 12 * std::log2 (100.0f / 440) - baseNote(); return (int) std::lround (100 * (m - 12 * std::round (m / 12))); }
    int harking() const { int c = 0; for (auto& g : guest) c += g.here() && g.act == gHark; return c; }
    void begin (const Rules& k)
    {
        door.seed (paws.next()); tonic = std::clamp (k.key, 0, 11); keyRule = k.key; field = k.piece > 0 ? k.piece - 1 : rng.i (0, kFields - 1); fieldUntil = 8 + (int) (k.patience * 0.3f) + rng.i (0, 6); newWay (k); for (int i = 0; i < kHens; ++i) { auto& h = hen[i]; const int room = i % 2 ? rKitchen : rLounge; h.f = kRoom[room].floor; h.x = h.tx = (room == rKitchen ? 50.0f : 250.0f) + 17.0f * (float) (i % 8); h.at = room; h.act = aPlay; h.colour = i % 3; }
        for (auto& r : p) r.nextAt = n + 3 * r.id; note (lField, field, 0);
    }
    void newWay (const Rules& k) { auto& g = rng; way = k.beat > 0 ? k.beat - 1 : g.one ({ wSparse, wSparse, wCloud, wCloud, wPrepared }); wayUntil = bar() + g.i (8, 14 + (int) (k.patience * 0.12f)); cloudAt = n; motifN = g.one ({ 5, 7, 5 }); for (int& m : motif) m = g.i (-1, now().n * 2 - 1); if (bar() > 0) note (lWay, way, 0); }
    void newField (const Rules& k) { wasField = field; field = k.piece > 0 ? k.piece - 1 : (field + rng.i (1, kFields - 1)) % kFields; fieldUntil = bar() + 10 + (int) (k.patience * 0.4f) + rng.i (0, 8); if (field != wasField) note (lField, field, 0); }
    void decide (int) { claim = 1; } void hurry (bool on) { if (on) wayUntil = std::min (wayUntil, bar() + 1); } void solo (Person& r) { note (dSolo, r.id, 0); soloist = r.id; soloUntil = bar() + 8; if (r.id == River && way == wSparse) { way = wCloud; cloudAt = n; wayUntil = soloUntil; } } void settleIn (Person& r) { r.nextAt = n; } bool mayLeave (int) const { return true; }
    float pick (int octaves) { const auto& f = now(); const int i = rng.i (0, f.n - 1); return f.s[i] + 12.0f * (float) rng.i (0, octaves); }
    void music (const Rules& k, Events& out)
    {
        const int b = bar(); if ((n & 15) == 0) { if (keyRule != k.key) { keyRule = k.key; wantKey = -1; tonic = std::clamp (k.key, 0, 11); } if (wantKey >= 0 && wantKey != tonic) tonic = wantKey; if (k.piece > 0 && field != k.piece - 1) newField (k); else if (claim) newField (k); else if (k.form == 0 && b >= fieldUntil && k.piece == 0) newField (k); claim = 0; if (k.beat > 0 && way != k.beat - 1 && soloist != River) newWay (k); else if (b >= wayUntil) newWay (k); if (soloist >= 0 && b >= soloUntil) soloist = -1; }
        ornNow = k.orn / 55; prep = k.loose / 100; for (auto& r : p) if (able (r.id) && r.idle() && n >= r.nextAt) { r.clear(); if (r.id == Juniper) hum (r, k); else if (r.id == Marigold) sing (r, k); else if (r.id == Moss) bow (r, k); else play (r, k); } for (auto& r : p) queue (r, baseNote(), out, soloist >= 0 && soloist != r.id ? 0.55f : 1.0f);
    }
    static Tone& put_ (Person& r, float t, float len, float p_, float v, int ins) { Tone x; x.at = (int32_t) std::floor (t); x.off = t - (float) x.at; x.len = len; x.p = p_; x.v = v; x.ins = (uint8_t) ins; r.push (x); return r.q[r.nq - 1]; }
    static void sort (Person& r) { for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; int j = i; while (j > 0 && (float) (r.q[j - 1].at - x.at) + r.q[j - 1].off - x.off > 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }
    /** Oscillators. The low hum is always one of them; the others come and go so slowly that you notice only afterwards. */
    void hum (Person& r, const Rules& k)
    {
        auto& g = rng; const float span = (40 + 0.5f * k.patience) * g.in (0.8f, 1.2f); put_ (r, (float) n, span + 14, 0, 0.62f, iSine).orn = ornNow; if (g.chance (0.7f)) put_ (r, (float) n + g.in (0, 4), span + 10, 12, 0.4f, iSine).orn = ornNow; const int many = 1 + (int) (g.f() * (1.2f + 2.2f * k.fire / 100)); for (int i = 0; i < many; ++i) { const float at = g.in (0, span * 0.5f); put_ (r, (float) n + at, g.in (0.6f, 1.0f) * span, pick (1) + 12, g.in (0.3f, 0.48f), iSine).orn = ornNow * g.in (0.5f, 2); } sort (r); r.nextAt = n + (int) span;
    }
    void sing (Person& r, const Rules& k)
    {
        auto& g = rng; const float len = g.in (14, 26); float a = pick (0) + 24; if (g.chance (0.25f)) a -= 12; if (a > 37) a -= 12; auto& t = put_ (r, (float) n + g.in (0, 1), len, a, 0.55f, iSinger); t.slide = g.chance (0.4f) ? -g.in (0.4f, 2) : 0; t.how = mVibrato; t.orn = 0.35f * ornNow; if (g.chance (0.35f)) { const float b = pick (0) + 24; if (b < 37 && b != a) { auto& u = put_ (r, (float) n + len * 0.55f, len * 0.6f, b, 0.5f, iSinger); u.slur = true; u.how = mVibrato; u.orn = 0.35f * ornNow; } } r.nextAt = n + (int) (len + g.in (3, 16 - 10 * k.fire / 100));
    }
    void bow (Person& r, const Rules& k)
    {
        auto& g = rng; if (g.chance (0.22f)) { put_ (r, (float) n, g.in (26, 44), g.one ({ 0, 12 }), 0.6f, iGong); r.nextAt = n + g.i (24, 40); return; } const float len = g.in (26, 46), a = pick (0) + 12; put_ (r, (float) n, len, a, 0.55f, iViola).orn = 0; if (g.chance (0.6f)) { float b = pick (0) + 12; if (b == a) b = a < 18 ? 24.0f : 12.0f; put_ (r, (float) n + g.in (2, 9), len - 6, b, 0.44f, iViola); } sort (r); r.nextAt = n + (int) (len * (1.0f - 0.25f * k.fire / 100)) + g.i (0, 6);
    }
    /** The piano is tuned to the hum as well, so a cloud of fast notes turns into a chord that seems to be coming from somewhere else. */
    void play (Person& r, const Rules& k)
    {
        auto& g = rng; const float fire = std::clamp (k.fire / 100 + r.extra * 0.5f, 0.0f, 1.0f); if (n >= pianoUntil) pianist = -1; auto key = [&] (float t, float len, float p_, float v) { const bool stuck = way == wPrepared || g.chance (prep * 0.45f); put_ (r, t, stuck ? std::min (len, 6.0f) : len, p_, v, stuck ? iPrepared : iPiano); };
        if (way == wSparse) { const float a = pick (1) + 12; key ((float) n + g.in (0, 0.9f), 34, a, g.in (0.4f, 0.75f)); if (g.chance (0.4f)) key ((float) n + g.in (0.9f, 3), 30, pick (1) + 24, g.in (0.3f, 0.6f)); if (g.chance (0.15f)) key ((float) n, 40, 0, 0.7f); sort (r); r.nextAt = n + g.i (4, 14 - (int) (7 * fire)); return; }
        if (way == wCloud)
        {   // eight sixteenths at a time, swelling and sinking over a minute or so
            const float u = 0.5f - 0.5f * std::cos ((float) (n - cloudAt) * 0.026f); swell = u; const float grid = fire > 0.35f ? 0.5f : 1.0f; const int notes = 3 + (int) (u * 3.4f), low = 12 + 12 * ((n - cloudAt) / 160 % 2); const auto& f = now(); int j = g.i (0, 5); for (float t = 0; t < 7.99f; t += grid) { j = g.chance (0.75f) ? j + 1 : g.i (0, 7); const int m = j % notes; key ((float) n + t, 7, f.s[m % f.n] + (float) low + (m >= f.n ? 12.0f : 0.0f), (0.24f + 0.34f * u) * g.in (0.85f, 1.15f)); } if (g.chance (0.3f)) key ((float) n, 30, 0, 0.55f); sort (r); r.nextAt = n + 8; return;
        }
        // one short figure on the prepared strings, five or seven long, going round against everything else
        const int step = fire > 0.6f ? 1 : 2; const auto& f = now(); for (int i = 0; i < motifN; ++i) { const int m = motif[i]; if (m < 0 || g.chance (0.1f)) continue; key ((float) (n + i * step), 3, f.s[m % f.n] + 12 + 12.0f * (float) (m / f.n), (i == 0 ? 0.72f : 0.52f) * g.in (0.85f, 1.1f)); } if (g.chance (0.12f)) motif[g.i (0, motifN - 1)] = g.i (-1, f.n * 2 - 1); r.nextAt = n + motifN * step;
    }
    void echo (Person& r) { r.clear(); for (int i = 0; i < r.nPhrase; ++i) { const float w = (float) (r.phrase[i] - 36 - (tonic > 6 ? tonic - 12 : tonic)); float best = 99, s = w; for (int o = -1; o < 5; ++o) for (int j = 0; j < now().n; ++j) { const float c = now().s[j] + 12.0f * (float) o; if (std::abs (c - w) < best) { best = std::abs (c - w); s = c; } } put_ (r, (float) (n + 1 + i * 3), r.id == River ? 12.0f : 9.0f, s, 0.7f, r.id == River ? iPiano : r.id == Juniper ? iSine : r.id == Marigold ? iSinger : iViola); } r.nextAt = n + r.nPhrase * 3 + 6; }
    void wild (Person& r, Events& out) { auto& g = rng; if (! g.chance (0.2f)) return; Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (70, 110); e.off = g.in (0, 0.5f); e.ins = (uint8_t) (r.id == River ? iPrepared : r.id == Juniper ? iPipeDrone : r.id == Marigold ? iSinger : iViola); e.len = g.in (1, 4); e.pitch (baseNote() + 12 + (float) g.i (0, 20) + 0.4f); e.slide = g.in (-7, 7); e.how = mGamak; e.orn = 1.5f; out.add (e); }

    // ---------------------------------------------------------------- visitors
    void special (const Request& q, const Rules&, Events& out)
    {
        if (q.kind == qHark) { int c = 0; for (int i = 0; i < kGuests && c < 2; ++i) if (guest[i].here() && guest[i].act != gSleep && guest[i].act != aWalk && guest[i].act != gCook && guest[i].act != gHark) { hark (guest[i], i); ++c; } return; }
        if (q.kind == qPot) { if (bongos >= 0) return; for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].at == rLounge && guest[i].act != aWalk) { drumUp (guest[i], i); return; } return; } bool any = false; for (auto& g : guest) if (g.here() && g.at == rLounge && g.act != gSleep && g.act != gDrum && g.act != aWalk) { puff (g, 0.24f); any = true; } if (any) noise (out, xBubble, 0.7f, 1); else speak (p[door.i (0, 3)], sWhat);
    }
    void hark (Guest& g, int i) { send (g, rKitchen, 103.0f + 13.0f * (float) (i % 4), gHark); g.until = bar() + door.i (3, 5); }
    void puff (Guest& g, float how) { ++g.had; g.merry = std::min (1.4f, g.merry + how); g.hungry += how * 0.85f; g.act = gSmoke; g.until = bar() + door.i (2, 4); if (door.chance (0.7f)) greet (g, hDeep, 24); }
    void drumUp (Guest& g, int i) { bongos = i; send (g, rLounge, 372, gDrum); g.until = bar() + door.i (6, 12); }
    void guestLife (Guest& g, int i, const Rules&)
    {
        const int b = bar(); auto& d = door; if (bongos == i && g.act == gDrum) bongos = -1; if (g.act == gSleep) { g.merry = 0.4f; g.hungry += 0.4f; g.act = gStand; greet (g, hWake); note (lAwake, g.name, 0); g.until = b + d.i (1, 3); return; }
        if (g.act == gHark) { g.merry = std::max (g.merry, 0.2f); if (d.chance (0.6f)) { greet (g, hHark, 30); g.until = b + 2; return; } }
        if (g.act == gCook) { if (pizza.state == 1 && b < pizza.at) { g.until = pizza.at; return; } if (pizza.state == 1) { if (d.chance (0.2f)) { pizza.state = 3; pizza.at = b + 5; note (lBurnt, g.name, 0); greet (g, hWake); g.until = b + 2; g.act = gStand; return; } pizza.state = 2; pizza.slices = 8; ++pizza.made; note (lPizza, g.name, 0); greet (g, hPizza); for (auto& q : guest) if (q.here() && &q != &g && q.hungry > 0.35f && q.act != gSleep && q.act != aWalk && q.at == rLounge) { greet (q, hPizza); send (q, rKitchen, 150.0f - 12.0f * (float) (q.seat % 3), gEat); q.until = b + 5; } g.act = gEat; g.until = b + 3; return; } g.act = gStand; g.until = b; return; }
        if (g.act == gEat || (g.at == rKitchen && pizza.state == 2 && pizza.slices > 0 && g.hungry > 0.3f)) { if (g.act != gEat) { g.act = gEat; g.until = b + 2; return; } if (pizza.state == 2 && pizza.slices > 0) { pizza.slices -= 2; if (pizza.slices <= 0) { pizza.state = 0; note (lEaten, g.name, 0); } } g.hungry = 0; g.merry *= 0.6f; send (g, rLounge, seat (i), gStand); g.until = b + d.i (3, 5); return; }
        if (g.hungry > 0.95f) { if (g.at != rKitchen) { greet (g, hHungry); note (lHungry, g.name, 0); send (g, rKitchen, 112, gStand); g.until = b + 1; return; } if (pizza.state == 0) { pizza.state = 1; pizza.at = b + d.i (4, 6); g.act = gCook; g.until = pizza.at; return; } if (pizza.state == 1) { g.until = pizza.at; return; } g.until = b + 1; if (pizza.state == 3) return; }
        if (g.at != rLounge) { send (g, rLounge, seat (i), gStand); g.until = b + d.i (2, 4); return; } if (g.merry > 0.85f) { g.act = gSleep; g.until = b + d.i (7, 13); greet (g, hSleepy); note (lAsleep, g.name, 0); return; }
        const float x = d.f(); if (g.had > 4 && x < 0.08f) { leave (g); return; } if (x < 0.40f) { puff (g, d.in (0.15f, 0.28f)); if (d.chance (0.2f)) note (lSmoke, g.name, 0); return; } if (x < 0.56f) { puff (g, d.in (0.28f, 0.45f)); g.act = gBong; greet (g, hBong); if (d.chance (0.5f)) note (lBong, g.name, 0); return; } if (x < 0.72f && bongos < 0) { drumUp (g, i); return; } if (x < 0.86f) { g.act = gDance; g.until = b + d.i (3, 6); if (d.chance (0.5f)) note (lSway, g.name, 0); return; }
        if (d.chance (0.55f)) { hark (g, i); return; } const int w = d.i (0, 3); send (g, kCast[w].room, (float) kCast[w].homeX + (kRoom[kCast[w].room].side ? -46.0f : 56.0f) + (float) d.i (-6, 6), gListen); g.until = b + d.i (4, 7);
    }
    void guestArrives (Guest& g, int) { g.fresh = false; if (g.act == gHark) { greet (g, hHark, 30); g.dir = g.x > 122 ? -1 : 1; if (harking() > 1 && bar() >= harkAt) { note (lAgree, 0, 0); harkAt = bar() + 12; } else note (lHark, g.name, 0); } else if (g.act == gListen) { greet (g, hListen); g.dir = kRoom[g.at].side ? 1 : -1; } else if (g.act == gDrum) { greet (g, hDrum); note (lBongos, g.name, 0); g.dir = -1; } else if (g.at == rKitchen) g.dir = -1; else g.dir = g.seat % 2 ? -1 : 1; }

    // ---------------------------------------------------------------- the chickens
    void petHides() { for (int i = 0; i < hens; ++i) if (auto& h = hen[i]; h.f >= 1) scare (h, paws.chance (0.5f) ? 1 : -1); } void petArrives (const Rules&, Events&) {}
    static constexpr float kPlants = 131;     // the middle of the table they stand on
    void scare (Hen& h, int away) { if ((h.act == aWalk && h.cl > 0) || h.asleep || h.leaving) return; h.nibble = 0; h.nw = 0; h.act = aPlay; h.scared = n + 9; h.dir = away; h.tx = std::clamp (h.x + (float) (away * paws.i (44, 84)), 28.0f, 382.0f); if (std::abs (h.tx - h.x) < 24) { h.dir = -away; h.tx = std::clamp (h.x - (float) (away * 70), 28.0f, 382.0f); } }
    void prod (const Rules&, Events& out) { for (int i = 0; i < hens; ++i) scare (hen[i], paws.chance (0.5f) ? 1 : -1); noise (out, xCluck, 0.9f, 1, 70); note (lScared, 0, 0); }
    static int roomOf (const Hen& h) { return Pet::roomAt (h.x, (float) kFloorY[h.f] - 1); }
    bool chick (int i) const { return n < hen[i].grown; } bool onNest (int i) const { return nest.sitting && nest.hen == i; }
    void lay()
    {
        auto& g = paws; auto& q = nest; if (shoo.on || n < q.next) return; if (q.hen >= hens) q.hen = -1;
        if (q.hen < 0) { if (hens > kCrowd) return; int c[kHens], m = 0; for (int i = 0; i < hens; ++i) { const auto& h = hen[i]; if (! chick (i) && ! h.asleep && ! h.nibble && ! h.leaving && pianist != i && n >= h.scared && h.cl <= 0 && h.act != aWalk) c[m++] = i; } if (! m) return; q.hen = c[g.i (0, m - 1)]; q.sitting = false; if (! q.eggs) q.want = g.i (2, 4); auto& h = hen[q.hen]; h.peck = false; go (h, r3, kNestX, aPlay); q.next = n + 1; return; }
        auto& h = hen[q.hen]; if (h.act == aWalk) { q.next = n + 1; return; } if (std::abs (h.x - kNestX) > 3 || h.f != 0) { q.hen = -1; q.next = n + 20; return; } h.tx = h.x = kNestX; h.dir = 1; if (! q.sitting) { q.sitting = true; q.next = n + g.i (16, 28); note (lNest, 0, 0); return; }
        if (q.eggs < q.want) { ++q.eggs; q.next = n + (q.eggs == q.want ? g.i (100, 170) : g.i (18, 34)); if (q.eggs == 1) note (lEgg, 0, 0); return; }
        // out they come
        const int mum = q.hen; for (int i = 0; i < q.eggs && hens < kHens; ++i) { auto& c = hen[hens++]; c = Hen(); c.x = c.tx = kNestX - 8 + 6.0f * (float) i; c.f = 0; c.at = r3; c.act = aPlay; c.colour = g.chance (0.6f) ? hen[mum].colour : g.i (0, 2); c.mum = mum; c.grown = n + g.i (190, 300); c.until = n + g.i (4, 20); ++q.hatched; } note (lHatch, q.eggs, 0); q.eggs = 0; q.sitting = false; q.hen = -1; q.next = n + g.i (40, 110); h.until = n + 30;
    }
    /** One floor after another, from the top, and out through the front door. */
    void sendOut (Hen& h) { if (h.leaving) return; h.leaving = true; h.nibble = h.asleep = 0; h.peck = false; go (h, rKitchen, kDoor, gOut); }
    static constexpr int kLegs = 6; void nextLeg() { static constexpr int room[kLegs] = { r1, r0, r2, rLounge, r3, rKitchen }; static constexpr float x[kLegs] = { 338, 66, 66, 344, 340, 60 }; ++shoo.leg; if (shoo.leg >= kLegs) { for (int i = flock; i < hens; ++i) sendOut (hen[i]); return; } const int w = shoo.who; if (w >= 10) { auto& g = guest[w - 10]; send (g, room[shoo.leg], x[shoo.leg], gShoo); g.until = bar() + 60; } else errand (p[w], room[shoo.leg], x[shoo.leg], aKitchen); }
    void shooBar (Events& out)
    {
        auto& s = shoo; const int b = bar(); if (! s.on) { if (hens <= kCrowd) return; s = { -1, -1, b, s.times + 1, true }; if (nest.hen >= 0) nest.hen = -1; nest.sitting = false; note (lTooMany, hens, 0); }
        if (s.who >= 10) { const auto& g = guest[s.who - 10]; if (! g.here() || (g.act != gShoo && ! (g.act == aWalk && g.then == gShoo))) s.who = -1; } else if (s.who >= 0) { const auto& r = p[s.who]; if (r.act != aKitchen && ! (r.act == aWalk && r.errand)) s.who = -1; }
        if (s.who < 0)
        {
            int c[kGuests], m = 0; for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].act != aWalk && guest[i].act != gCook && (guest[i].act != gSleep || b > s.since + 3)) c[m++] = i; if (m) { s.who = 10 + c[door.i (0, m - 1)]; if (bongos == s.who - 10) bongos = -1; } else for (auto& r : p) if (r.act == aLounge || r.act == aKitchen || (b > s.since + 1 && able (r.id) && canGo (r.id))) { s.who = r.id; r.clear(); break; }
            if (s.who < 0) return; if (s.leg >= 0) --s.leg; note (lShooing, s.who, 0); nextLeg();
        }
        if (s.who < 10) p[s.who].until = b + 3; if (b % 2 == 0) { if (s.who >= 10) greet (guest[s.who - 10], hShoo, 22); else mutter (p[s.who], 2, door.i (0, 9999)); noise (out, xCluck, 0.7f, 1, 72); }
    }
    void shooStep()
    {
        auto& s = shoo; if (! s.on) return; if (hens <= flock) { note (lAllOut, 0, 0); if (s.who >= 10) { auto& g = guest[s.who - 10]; if (g.here() && (g.act == gShoo || g.act == aWalk)) { g.nw = std::min (g.nw, g.cl > 0 ? g.nw : 0); if (g.act == gShoo) g.act = gStand; else send (g, rLounge, seat (s.who - 10), gStand); g.until = bar() + 1; } } else if (s.who >= 0) p[s.who].until = bar() + 2; s.on = false; s.who = -1; s.leg = -1; nest.next = n + 160; return; }
        if (s.who < 0) return; const bool guest_ = s.who >= 10; const Body& q = guest_ ? (const Body&) guest[s.who - 10] : (const Body&) p[s.who]; for (int i = flock; i < hens; ++i) { auto& h = hen[i]; if (! h.leaving && h.cl <= 0 && h.f == q.f && q.cl <= 0 && std::abs (h.x - q.x) < 60) sendOut (h); } if (q.act != aWalk && s.leg < kLegs) nextLeg();
    }
    void chickens (Events& out)
    {
        for (int i = flock; i < hens; ++i) if (hen[i].leaving && hen[i].act == gOut) { if (pianist == i) pianist = -1; if (nest.hen == i) nest.hen = -1; hen[i] = hen[--hens]; if (pianist == hens) pianist = i; if (nest.hen == hens) nest.hen = i; for (int k = 0; k < hens; ++k) if (hen[k].mum >= hens) hen[k].mum = 0; --i; }
        lay(); shooStep(); const float few = 5.0f / (float) std::max (5, hens); auto& g = paws; for (int i = 0; i < hens; ++i)
        {
            auto& h = hen[i]; if (h.leaving) { if (h.act != gOut) walk (h, 8.5f); continue; } if (nest.hen == i && (nest.sitting || h.act == aWalk)) { if (h.act == aWalk && walk (h, 3.2f)) h.act = aPlay; if (nest.sitting && n < h.scared) { nest.sitting = false; nest.hen = -1; nest.next = n + 40; } continue; }
            if (chick (i))
            {   // never far from its mother
                if (h.act == aWalk) { if (walk (h, 3.0f)) { h.act = aPlay; h.tx = h.x; } continue; } const auto& m = hen[h.mum]; if (n >= h.until) { h.until = n + g.i (5, 22); h.peck = g.chance (0.5f); if (m.f == h.f || m.act == aWalk) h.tx = std::clamp (m.x + (float) g.i (-20, 20), 28.0f, 382.0f); else go (h, roomOf (m), std::clamp (m.x + (float) g.i (-14, 14), 28.0f, 382.0f), aPlay); } if (h.act == aWalk) continue; const float d = h.tx - h.x; if (std::abs (d) > 1) { h.dir = d > 0 ? 1 : -1; h.x += std::clamp (d, -2.0f, 2.0f); h.peck = false; } continue;
            }
            if (h.asleep) { if (n % 26 == i * 3) noise (out, xSnore, 0.14f, 1); if (n >= h.asleep) { h.asleep = 0; h.until = n + 20; note (lHenUp, 0, 0); noise (out, xCluck, 0.3f, 1, 60); } continue; }
            if (h.nibble) { if (n % 7 == i % 7 && g.chance (0.4f)) noise (out, xCluck, 0.16f, 1, 72); if (n >= h.nibble) { h.nibble = 0; h.asleep = n + g.i (150, 330); h.x = h.tx = kPlants + (g.chance (0.5f) ? 30.0f : -34.0f); h.peck = false; note (lOutCold, 0, 0); } continue; }
            if (h.act == aWalk) { if (walk (h, 3.2f)) { h.act = aPlay; h.tx = h.x; } continue; }
            // who's too close?
            if (n >= h.scared) { float near_ = 99; int side = 1; auto look = [&] (const Body& q, bool here) { if (! here || q.f != h.f || q.cl > 0) return; const float d = q.x - h.x, r = std::abs (d) * (q.act == aWalk ? 1.0f : 1.6f); if (r < near_) { near_ = r; side = d > 0 ? -1 : 1; } }; for (auto& r : p) look (r, true); for (auto& q : guest) look (q, q.here() && q.act != gSleep && q.act != gStand && q.act != gSmoke && q.act != gBong); if (near_ < 17) { scare (h, side); ++scares; if (g.chance (few)) noise (out, xCluck, 0.55f, 1, (float) g.i (62, 74)); if (g.chance (0.06f * few)) note (lScared, 0, 0); continue; } }
            const float d = h.tx - h.x, sp = n < h.scared ? 9.0f : 1.7f; if (std::abs (d) > 1) { h.dir = d > 0 ? 1 : -1; h.x += std::clamp (d, -sp, sp); h.peck = false; continue; } if (n < h.until) continue; h.until = n + g.i (6, 40); h.peck = g.chance (0.6f); if (roomOf (h) == rKitchen && n > plantsAt && ! shoo.on && g.chance (0.16f)) { h.nibble = n + g.i (36, 64); h.x = h.tx = kPlants + (g.chance (0.5f) ? 9.0f : -9.0f); h.dir = h.x > kPlants ? 1 : -1; plantsAt = n + 220; note (lNibble, 0, 0); continue; } if (g.chance (0.45f)) h.tx = std::clamp (h.x + (float) g.i (-46, 46), 28.0f, 382.0f);
            else if (g.chance (0.10f)) { const int room = g.one ({ r0, r1, r2, rLounge, rKitchen, r3 }); if (kRoom[room].floor != h.f) go (h, room, (float) (kRoom[room].side ? g.i (240, 370) : g.i (34, 170)), aPlay); }
            else if (g.chance (0.05f * few)) noise (out, xCluck, 0.22f, 1, (float) g.i (60, 72));
            if (pianist < 0 && ! h.nibble && roomOf (h) == r1 && g.chance (0.10f)) { pianist = i; pianoUntil = n + g.i (30, 70); h.x = h.tx = 324; h.until = pianoUntil; note (lHen, 0, 0); if (able (River)) yap (p[River], 0); }
        }
        if (pianist >= 0) { auto& h = hen[pianist]; if (n >= pianoUntil || n < h.scared) pianist = -1; else if (n % 3 == 0 && g.chance (0.5f)) { h.x = h.tx = 316.0f + (float) (n / 3 % 6) * 3; Event e; e.step = n; e.who = River; e.ins = g.chance (0.5f) ? iPiano : iPrepared; e.len = 5; e.vel = (uint8_t) g.i (36, 70); e.pitch (baseNote() + 24 + kField[field].s[g.i (0, now().n - 1)] + 12.0f * (float) g.i (0, 1)); out.add (e); } }
    }
    void petLife (const Rules& k, Events& out) { if (const int m = k.pet == 0 ? 3 : k.pet == 1 ? 5 : 8; m != flock || bar() == 0) { hens = flock = m; for (int i = 0; i < m; ++i) hen[i].leaving = false; nest.hen = -1; nest.sitting = false; if (shoo.on) shoo = Shoo(); } if (pianist >= hens) pianist = -1; guestBar (k); shooBar (out); if (hens > flock + 1 && ! shoo.on) for (auto& g : guest) if (g.here() && g.act != aWalk && g.act != gSleep && door.chance (0.02f)) { greet (g, hChicks); break; } for (auto& g : guest) if (g.here()) { g.merry = std::max (0.0f, g.merry - (g.act == gSleep ? 0.0f : 0.007f)); if (g.merry > 0.3f && g.at == rLounge) g.hungry += 0.012f * g.merry; } if (bongos >= 0 && (! guest[bongos].here() || (guest[bongos].act != gDrum && guest[bongos].act != aWalk))) bongos = -1; if (pizza.state == 3 && bar() >= pizza.at) pizza.state = 0; if (pizza.state == 1 && bar() > pizza.at + 3) { pizza.state = 0; } if (pizza.state == 2 && bar() > pizza.at + 24) pizza.state = 0; for (auto& r : p) if (r.act == aKitchen && bar() > r.since && door.chance (0.16f)) yap (r, 1); (void) out; }
    void petMusic (const Rules& k, Events& out)
    {
        guestStep(); chickens (out); for (auto& q : guest) if (q.here()) { if (q.act == gBong && (n + q.seat * 5) % 24 == 0) noise (out, xBubble, 0.6f, 1); if (q.act == gHark && (n + q.seat * 9) % 30 == 11 && q.seat % 3 != 2) { Event e; e.step = n; e.who = 3; e.fx = true; e.ins = xHum; e.vel = 62; e.len = 1; e.pitch (69 + 12 * std::log2 (100.0f / 440) + (q.seat % 3 ? 12.0f : 7.01955f)); out.add (e); } if (q.act == gSleep && (n + q.seat * 7) % 22 == 0) noise (out, xSnore, 0.35f, 1); if (q.at == rLounge && q.act == gSmoke && door.chance (0.004f)) noise (out, xLaugh, 0.35f, 1, (float) door.i (48, 60)); }
        if (bongos >= 0 && guest[bongos].act == gDrum) { static constexpr const char* const pat = "L.HhL.hHL.HhlhH.L.HhL.hHlhHhL.Hh"; const char c = pat[n % 32]; auto& d = door; if (c != '.' && d.chance (0.86f)) { Event e; e.step = n; e.off = d.in (0, 0.10f + 0.2f * std::min (1.0f, guest[bongos].merry)); e.who = 4; e.fx = true; e.ins = iBongo; e.len = 1; e.note = (uint8_t) (c == 'L' || c == 'l' ? 36 : d.chance (0.12f) ? 40 : 38); e.vel = (uint8_t) ((c < 'a' ? 88 : 54) + d.i (-10, 10)); out.add (e); } } (void) k;
    }
    float ornNow = 1, prep = 0.3f;
    template <typename B> static void dress (B& b, const House& h) { b.buzz = 0; int c = 0; for (auto& g : h.guest) c += g.here() && g.at == rLounge && g.act != gSleep; b.crowd = std::min (0.4f, 0.05f * (float) c); int up = h.harking(); for (auto& r : h.p) up += r.act == aKitchen; b.mains = std::min (1.0f, 0.10f + 0.35f * (float) up); }
};
} // namespace dream
