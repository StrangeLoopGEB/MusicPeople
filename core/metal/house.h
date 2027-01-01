// The Metal house: Kev (rhythm guitar), Morgana (lead guitar), Nigel (bass) and Big Dave (drums). Everyone has long hair and wears black, the house is
// falling to bits, and there's nothing to eat.
//
// A song is made of riffs, two bars each and new every time: one to begin with, one for the verses, big chords for the chorus, something slow and heavy for
// the breakdown, and a solo. The guitars play the riffs together. The drums follow whichever riff it is, and the bass does as it's told.
//
// There's a microphone in the kitchen. People shout into it, mostly about the food. The cat's called Diablo, and he loves everybody.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/guests.h"
#include <cstring>

namespace metal
{
using namespace acoustic;
enum { Kev, Morgana, Nigel, BigDave };
inline constexpr Cast kCast[kPeople] = { { "Kev", "Rhythm guitar", "the rhythm guitar", r0, 92, 0.35f, 0.5f, 1.3f }, { "Morgana", "Lead guitar", "the lead guitar", r1, 300, 0.5f, 0.45f, 1.0f }, { "Nigel", "Bass", "the bass", r2, 92, 0.15f, 0.15f, 1.6f }, { "Big Dave", "Drums", "the drums", r3, 306, 0.35f, 0.6f, 1.1f } };

enum Feel { fThrash, fGallop, fDoom, fGroove, kFeels };
inline constexpr const char* const kFeel[kFeels] = { "thrash", "gallop", "doom", "groove" };
struct Song { const char* name; int8_t feel, home; };
inline constexpr int kSongs = 12;
inline constexpr Song kSong[kSongs] = { { "Unholy Tuesday", fThrash, 4 }, { "Wrath of the Landlord", fGallop, 4 }, { "Crypt of the Unwashed Dishes", fDoom, 0 }, { "The Eternal Queue", fGroove, 2 }, { "Toaster of Doom", fThrash, 2 }, { "Hammer of the Bus Stop", fGallop, 9 }, { "No Milk, Part II", fDoom, 2 }, { "Goblin Overdraft", fGroove, 0 }, { "Low Blood Sugar", fThrash, 4 }, { "Beneath the Duvet of Night", fDoom, 11 }, { "Damp Beyond Death", fGallop, 2 }, { "Skeleton Key Deposit", fGroove, 4 } };
enum Part { pIntro, pVerse, pChorus, pBreak, pSolo, pLastChorus, kParts_ };
inline constexpr const char* const kPart[kParts_] = { "the opening riff", "the verse", "the chorus", "the breakdown", "the solo", "the last chorus" };
enum Lines { lIn = 100, lOut, lLooked = 110, lShouts, lShouted, lGone, lStares, lDoze, lSong = 120, lPart, lCatLoves = 130, lCatLap, lCatRoll, lCatAmp };
enum CatAct { dSit = 60, dRub, dSleep, dRoll, dLap };
inline constexpr float kCupboardX = 52, kCookerX = 88, kSinkX = 122, kMicX = 164;
inline constexpr int kShouts = 24;
inline constexpr const char* const kShout[kShouts] = { "NO MILK!", "WHERE'S THE BREAD?", "NOTHING IN THE CUPBOARD!", "WHO ATE THE CHEESE?", "HUNGER!", "ONE BISCUIT!", "THERE WAS ONE BISCUIT!", "THE DISHES! THE DISHES!", "RAAAARGH!", "TOAST!", "WHOSE TURN IS IT?", "NOT MINE!", "EMPTY!", "SO EMPTY!", "BEANS!", "COLD BEANS!", "THE KETTLE IS DEAD!", "BLEEEUUURGH!", "I WANT A SANDWICH!", "NO SPOONS!", "WHY ARE THERE NO SPOONS?", "DIABLO!", "GOOD CAT!", "RENT IS DUE!" };

class House : public Company<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pMetal;      // the recordings it plays
    static constexpr int kNames = 12; static float seat (int i) { constexpr float x[kGuests] = { 268, 292, 316, 244, 280, 304, 336, 352 }; return x[i % kGuests]; }
    static const Cast* cast() { return kCast; } static bool carries (int i) { return i == Kev || i == Morgana; } static bool solos (int) { return true; }
    int song = 0, startAt = 0, part = pIntro, plan[14] = {}, parts = 0, at_ = 0, soloist = Morgana, paused = 0, claim = 0, keyRule = -1, played = 0, floor_ = -1, floorTill = 0; float gain = 0.5f, fire = 0.5f, dirt = 0.5f; Body cat; int catUntil = 3, catWith = -1 /* one of the four, or 10 + a visitor */, loved = 0; Rng paw, mouth;
    /** Who's at the microphone: one of the four, or 10 + a visitor. */
    struct Mic { int who = -1, until = 0, again = 6, shouts = 0, turns = 0, last = -1; } mic; int looked = 0;

    /** Two bars of sixteenths. mute: with the heel of the hand on the strings, so it thuds. */
    struct Riff { struct N { int8_t at, len, p; bool mute; }; N t[34]; int n = 0; void add (int a, int l, int q, bool m) { if (n < 34) t[n++] = { (int8_t) a, (int8_t) l, (int8_t) q, m }; } };
    Riff riff[4] /* opening, verse, chorus, breakdown */; int8_t tune[8] = {} /* what's sung, or would be, over the chorus */;

    const Song& now() const { return kSong[song]; } int feel() const { return now().feel; } bool playing() const { return paused == 0; } int place() const { return (n - startAt) >> 4; } int bars() const { return part == pIntro ? 4 : 8; } int nowKey() const { return ((tonic % 12) + 12) % 12; }
    float baseNote() const { const int t = nowKey(); return (float) (36 + (t > 7 ? t - 12 : t)); } float push() const { static constexpr float to[kFeels] = { 1.16f, 1, 0.50f, 0.68f }; return playing() ? to[feel()] : 1; } bool shouting() const { return mic.who >= 0 && atMic(); }
    int lead() const { if (floor_ >= 0 && able (floor_)) return floor_; return part == pSolo ? soloist : -1; } const Riff& current() const { return riff[part == pIntro ? 0 : part == pVerse || part == pSolo ? 1 : part == pBreak ? 3 : 2]; }

    // ---------------------------------------------------------------- the song
    void begin (const Rules& k) { door.seed (paws.next()); paw.seed (door.s ^ 0xCA7ull); mouth.seed (door.s ^ 0x5C4Eull); cat.x = 290; cat.f = 1; cat.at = rLounge; cat.act = dSleep; gain = k.orn / 100; start (k); }
    void start (const Rules& k)
    {
        auto& g = rng; paused = 0; claim = 0; floor_ = -1; const int fl = k.beat > 0 ? k.beat - 1 : -1; if (k.piece > 0) song = std::clamp (k.piece - 1, 0, kSongs - 1); else { int c[kSongs], m = 0; for (int i = 0; i < kSongs; ++i) if ((fl < 0 || kSong[i].feel == fl) && (i != song || ! played)) c[m++] = i; if (m) song = c[g.i (0, m - 1)]; } ++played;
        if (keyRule != k.key) { keyRule = k.key; wantKey = -1; } tonic = wantKey >= 0 ? wantKey : k.key > 11 ? now().home : k.key; note (lSong, song, 0); dirt = k.loose / 100; writeRiffs(); parts = 0; auto add_ = [this] (int p_) { if (parts < 14) plan[parts++] = p_; }; const int more = (int) std::lround (k.patience / 50); if (k.form == 1) { add_ (pVerse); add_ (pBreak); } else { add_ (pIntro); add_ (pIntro); for (int i = 0; i <= more; ++i) { add_ (pVerse); add_ (pChorus); } add_ (pBreak); add_ (pSolo); if (more > 1) add_ (pSolo); if (more > 0) add_ (pVerse); add_ (pLastChorus); } at_ = -1; onward (k);
    }
    void onward (const Rules& k) { if (++at_ >= parts) { if (k.form == 0) { finish(); return; } at_ = 0; } startAt = n; part = plan[at_]; if (part == pSolo) { const bool kev = rng.chance (0.22f); soloist = kev && able (Kev) ? (int) Kev : able (Morgana) ? (int) Morgana : able (Kev) ? (int) Kev : (int) BigDave; for (int& i : run) i = 9; } if (at_) note (lPart, part, soloist); }
    /** One very large chord, and everything Big Dave can reach. */
    void finish()
    {
        paused = bar() + 3; for (auto& r : p) r.clear(); for (int w : { Kev, Morgana }) if (able (w)) { chord (p[w], 0, 26, 0, 0.9f, false); auto& t = put (p[w], 10, 20, w == Kev ? 19.0f : 31.0f, 0.7f, iGuitar); t.slide = w == Kev ? -3 : 5; t.how = mVibrato; t.orn = 2; sort (p[w]); } if (able (Nigel)) low (0, 28, 0, 0.9f); if (able (BigDave)) { for (int i = 0; i < 30; ++i) hit ((float) i * 0.5f, i % 6 == 0 ? kCrash : i % 2 ? kKick : (i / 4) % 3 == 0 ? kSnare : (i / 4) % 3 == 1 ? kMid : kLow, 0.55f + 0.012f * (float) i); hit (15.5f, kCrash, 1); hit (15.5f, kKick, 1); sort (p[BigDave]); }
    }
    void decide (int) { claim = 1; } void hurry (bool) {} void solo (Person& r) { note (dSolo, r.id, 0); floor_ = r.id; floorTill = bar() + 8; if (r.id < 2) run[r.id] = 9; } void settleIn (Person& r) { r.last = 0; } bool mayLeave (int i) const { return ! playing() || i != lead(); }
    void music (const Rules& k, Events& out)
    {
        gain = k.orn / 100; if ((n & 15) == 0)
        {
            if (floor_ >= 0 && bar() >= floorTill) floor_ = -1; if (! playing()) { if (bar() >= paused || claim) start (k); } else if (n > startAt) { const int b = place(); if (claim && b % 4 == 0) { claim = 0; finish(); } else if (b >= bars()) onward (k); } if (playing()) layBar (k);
        }
        for (int i = 0; i < 3; ++i) queue (p[i], baseNote(), out, lead() >= 0 && lead() != i ? 0.82f : 1.0f); queue (p[BigDave], 0, out);
    }

    // ---------------------------------------------------------------- riffs
    static constexpr int kDark = 9; static int dark (int i) { static constexpr int8_t s[kDark] = { 0, 1, 3, 5, 6, 7, 8, 10, 12 }; return s[std::clamp (i, 0, kDark - 1)]; }
    void writeRiffs()
    {
        auto& g = rng; const int f = feel(); auto bad = [&] { return g.one ({ 1, 3, 3, 5, 6, 6, 7, 8, 10 }); }; for (auto& r : riff) r.n = 0;
        // the one it opens with, and the one for the verse. The second bar is the first with a different end
        for (int w = 0; w < 2; ++w)
        {
            auto& r = riff[w]; if (f == fDoom) { const int a = bad(), b = bad(); if (w == 0) { r.add (0, 8, 0, false); r.add (8, 4, a, false); r.add (12, 4, b, false); r.add (16, 10, 0, false); r.add (26, 2, 1, false); r.add (28, 4, g.one ({ 6, 1, 3 }), false); } else { r.add (0, 6, 0, false); r.add (6, 2, 0, true); r.add (8, 6, a, false); r.add (14, 2, 0, true); r.add (16, 6, 0, false); r.add (22, 2, 0, true); r.add (24, 8, b, false); } continue; }
            struct Cell { int8_t at[4]; int n; }; static constexpr Cell cells[6] = { { { 0, 1, 2, 3 }, 4 }, { { 0, 2, 3, 0 }, 3 }, { { 0, 1, 2, 0 }, 3 }, { { 0, 2, 0, 0 }, 2 }, { { 0, 3, 0, 0 }, 2 }, { { 1, 2, 3, 0 }, 3 } };
            int shape[4], hi[8]; for (int& s : shape) s = f == fGallop ? 1 : f == fThrash ? g.one ({ 0, 0, 1, 2 }) : g.one ({ 1, 3, 4, 5, 3 }); for (int& h : hi) h = g.chance (f == fThrash && w ? 0.26f : 0.42f) ? bad() : 0; if (f == fGroove) shape[g.i (1, 3)] = 4; for (int c = 0; c < 8; ++c) { const auto& q = cells[shape[c % 4]]; const bool turn = c >= 6; const int acc = turn ? bad() : hi[c % 4 + (c > 3 && g.chance (0.3f) ? 4 : 0)]; for (int i = 0; i < q.n; ++i) { const bool up = acc && i == (turn ? 0 : q.n - 1); const int from = c * 4 + q.at[i], to = i + 1 < q.n ? c * 4 + q.at[i + 1] : c * 4 + 4; r.add (from, std::max (1, to - from), up ? acc : 0, ! up); } if (turn && c == 7 && r.n) r.t[r.n - 1].p = (int8_t) g.one ({ 1, 3, 10 }), r.t[r.n - 1].mute = false; }
        }
        { static constexpr int8_t ways[6][4] = { { 0, 8, 3, 10 }, { 0, 3, 8, 7 }, { 0, 1, 8, 10 }, { 0, 10, 8, 7 }, { 0, 5, 8, 6 }, { 0, 8, 1, 3 } }; const auto* q = ways[g.i (0, 5)]; auto& r = riff[2]; for (int i = 0; i < 4; ++i) { if (f == fDoom || g.chance (0.5f)) r.add (i * 8, 8, q[i], false); else { r.add (i * 8, 6, q[i], false); r.add (i * 8 + 6, 2, q[i], false); } tune[i * 2] = (int8_t) (q[i] + g.one ({ 3, 7, 12 })); tune[i * 2 + 1] = (int8_t) (tune[i * 2] + g.one ({ -2, -1, 2, 0 })); } }
        { auto& r = riff[3]; static constexpr int8_t spots[3][8] = { { 0, 3, 6, 10, 16, 19, 22, 28 }, { 0, 6, 8, 14, 16, 22, 26, 28 }, { 0, 3, 4, 7, 12, 16, 19, 26 } }; const auto* q = spots[g.i (0, 2)]; for (int i = 0; i < 8; ++i) { const int to = i < 7 ? q[i + 1] : 32; const bool ring = i == 7 || (i == 3 && g.chance (0.5f)); r.add (q[i], ring ? to - q[i] : std::min (2, to - q[i]), ring ? g.one ({ 1, 6, 1 }) : 0, ! ring); } }
    }
    Tone& put (Person& r, float t, float len, float p_, float v, int ins) { Tone x; const float a = (float) n + t; x.at = (int32_t) std::floor (a + 1e-4f); x.off = std::max (0.0f, a - (float) x.at); x.len = len; x.p = p_; x.v = v; x.ins = (uint8_t) ins; if (r.nq == Person::kQueue) return r.q[r.nq - 1]; r.push (x); return r.q[r.nq - 1]; }
    static void sort (Person& r) { if (! r.nq) return; const int z = r.q[0].at; auto key = [z] (const Tone& t) { return (float) (t.at - z) + t.off; }; for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; const float a = key (x); int j = i; while (j > 0 && key (r.q[j - 1]) > a + 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }
    void lastBar (Person& r) const { int m = 0; for (int i = 0; i < r.nq; ++i) if (r.q[i].at >= n - 16 && r.q[i].at < n) r.q[m++] = r.q[i]; r.nq = m; r.iq = 0; }
    void hit (float t, int what, float v) { put (p[BigDave], std::max (0.0f, t + rng.in (0, 0.04f + 0.10f * dirt)), 1, (float) what, std::clamp (v * rng.in (0.94f, 1.05f), 0.05f, 1.0f), iHard); }
    void low (float t, float len, float p_, float v) { p_ -= 12; while (baseNote() + p_ < 26) p_ += 12; put (p[Nigel], t, len, p_, v, iLowGuitar); }
    /** Two notes a fifth apart, and the octave if there's time for it. It's all you need. */
    void chord (Person& r, float t, float len, float p_, float v, bool mute) { const float late = rng.in (0, 0.03f + 0.12f * dirt); auto one = [&] (float q, float w) { auto& x = put (r, t + late, len, q, v * w, iGuitar); x.dull = mute ? 0.78f : 0; }; one (p_, 1); one (p_ + 7, 0.9f); if (! mute) one (p_ + 12, 0.75f); }
    void lay (Person& r, const Riff& f, int half, float v, float up) { for (int i = 0; i < f.n; ++i) { const auto& t = f.t[i]; if (t.at / 16 != half) continue; const float a = (float) (t.at % 16); if (r.id == Nigel) { low (a, (float) t.len * (t.mute ? 0.7f : 0.95f), (float) t.p, v * (t.mute ? 0.9f : 1.0f)); continue; } if (t.mute) { auto& x = put (r, a + rng.in (0, 0.10f * dirt), (float) t.len * 0.55f, (float) t.p + up, v * (t.at % 4 ? 0.84f : 0.96f), iGuitar); x.dull = 0.72f; } else chord (r, a, (float) t.len * 0.96f, (float) t.p + up, v, false); } }
    void layBar (const Rules& k)
    {
        const int b = place(), who_ = lead(); fire = std::clamp (k.fire / 100 + 0.3f * p[BigDave].extra, 0.0f, 1.0f); for (auto& r : p) lastBar (r); const auto& f = current(); const bool first = part == pIntro && at_ == 0;
        if (able (Kev)) { if (who_ == Kev) shred (Kev, b); else lay (p[Kev], f, b % 2, 0.82f, 0); } if (able (Morgana)) { if (who_ == Morgana) shred (Morgana, b); else if (first && able (Kev) && b < 2) {} else if ((part == pChorus || part == pLastChorus) && able (Kev)) sing (b); else lay (p[Morgana], f, b % 2, 0.80f, 0); }
        if (able (Nigel) && ! (first && b < 2)) { if (who_ == Nigel) { auto& g = rng; for (int s = 0; s < 16; ++s) if (g.chance (0.75f)) low ((float) s, 0.9f, (float) (g.chance (0.4f) ? dark (g.i (0, 8)) : 0), s % 4 ? 0.8f : 0.95f); } else lay (p[Nigel], f, b % 2, 0.86f, 0); } if (able (BigDave)) drums (b, f, who_ == BigDave, first); for (auto& r : p) sort (r);
    }
    /** What Morgana puts over the chorus. */
    void sing (int b) { auto& r = p[Morgana]; for (int i = 0; i < 2; ++i) { const int j = (b % 2) * 2 + i; for (int h = 0; h < 2; ++h) { auto& x = put (r, (float) (i * 8 + h * 4), h ? 3.8f : 4.0f, (float) tune[(j * 2 + h) & 7] + 24, 0.66f, iGuitar); x.how = mVibrato; x.orn = h ? 1.1f : 0.5f; if (h == 0 && rng.chance (0.4f)) x.slide = -2; if (part == pLastChorus || rng.chance (0.4f)) put (r, x.off + (float) (x.at - n), x.len, x.p + 3 + (float) ((tune[(j * 2 + h) & 7] + 3) % 12 == 4 ? 1 : 0), 0.5f, iGuitar); } } }
    int run[2] = { 9, 9 };
    /** As fast as possible, up, down, round and round, and then one long note with a face to go with it. */
    void shred (int who_, int b)
    {
        auto& g = rng; auto& r = p[who_]; auto step_ = [] (int i) { static constexpr int8_t s[7] = { 0, 2, 3, 5, 7, 8, 11 }; return (float) (s[((i % 7) + 7) % 7] + 12 * (i >= 0 ? i / 7 : (i - 6) / 7)); }; int& i = run[who_]; const float quick = feel() == fDoom ? 0.5f : 1; const float up = 24;
        for (int half = 0; half < 2; ++half)
        {
            const float t0 = (float) half * 8, x = g.f(); if ((b % 4 == 3 && half) || x < 0.18f) { auto& t = put (r, t0, 7.6f, step_ (std::clamp (i + 3, 5, 14)) + up, 0.86f, iGuitar); t.slide = g.one ({ -2, -3, -7, 4 }); t.how = mVibrato; t.orn = 2.2f; i = std::clamp (i + 3, 5, 14); continue; }
            if (x < 0.42f) { const int a = i; for (int s = 0; (float) s * quick < 8; ++s) { static constexpr int fig[4] = { 0, 2, 1, 3 }; auto& t = put (r, t0 + (float) s * quick, 0.95f * quick, step_ (a + fig[s & 3] - s / 4) + up, s % 4 ? 0.68f : 0.82f, iGuitar); t.slur = s % 2; } i = std::clamp (a - 2, 3, 14); } else if (x < 0.66f) { const int dir = i > 9 ? -1 : 1; for (int s = 0; (float) s * quick < 8; ++s) { put (r, t0 + (float) s * quick, 0.95f * quick, step_ (i) + up, s % 4 ? 0.68f : 0.82f, iGuitar).slur = s % 3 != 0; i += dir; } i = std::clamp (i, 2, 15); }
            else if (x < 0.84f) { const int a = g.one ({ 0, 5, 7, 8 }); static constexpr int8_t arp[8] = { 0, 3, 7, 12, 15, 12, 7, 3 }; for (int s = 0; (float) s * quick < 8; ++s) put (r, t0 + (float) s * quick, 0.95f * quick, (float) (a + arp[s & 7]) + up, s % 8 ? 0.66f : 0.82f, iGuitar).slur = s % 8 != 0; } else { const float q = step_ (std::clamp (i, 5, 12)) + up; for (int s = 0; s < 4; ++s) { put (r, t0 + (float) s * 2, 1, q, 0.8f, iGuitar).slide = -2; put (r, t0 + (float) s * 2 + 1, 0.9f, q + 3, 0.7f, iGuitar); } }
        }
    }
    void drums (int b, const Riff& f, bool alone, bool first)
    {
        auto& g = rng; const bool last = b == bars() - 1; if (first && b < 2) { for (int q = 0; q < 4; ++q) hit ((float) q * 4, kHatShut, 0.7f); if (b == 1) for (int s = 8; s < 16; ++s) hit ((float) s, s % 2 ? kSnare : kMid, 0.6f + 0.03f * (float) s); return; }
        if (alone) { for (int s = 0; s < 16; ++s) { hit ((float) s, s % 2 ? kKick : g.one ({ kSnare, kHigh, kMid, kLow, kSnare }), 0.8f); if (g.chance (0.3f)) hit ((float) s + 0.5f, kSnare, 0.5f); } hit (0, kCrash, 0.8f); return; }
        if (b % 4 == 0) { hit (0, kCrash, 0.86f); } const int fl = feel(); const bool heavy = part == pBreak || fl == fDoom, blast = fl == fThrash && fire > 0.72f && part == pVerse, skank = fl == fThrash && ! heavy && part != pChorus && part != pLastChorus;
        if (blast) for (int s = 0; s < 16; ++s) hit ((float) s, s % 2 ? kSnare : kKick, s % 2 ? 0.66f : 0.78f); else if (skank) for (int q = 0; q < 8; ++q) hit ((float) q * 2, q % 2 ? kSnare : kKick, q % 2 ? 0.86f : 0.88f);
        else { for (int i = 0; i < f.n; ++i) if (f.t[i].at / 16 == b % 2 && ! (heavy ? f.t[i].at % 16 == 8 : f.t[i].at % 8 == 4)) hit ((float) (f.t[i].at % 16), kKick, 0.86f); if (heavy) hit (8, kSnare, 0.98f); else { hit (4, kSnare, 0.94f); hit (12, kSnare, 0.94f); } if ((part == pChorus || part == pLastChorus) && ! heavy && fire > 0.3f) for (int s = 0; s < 16; ++s) if (s % 8 != 4) hit ((float) s, kKick, 0.62f); }
        for (int q = 0; q < (heavy ? 4 : 8); ++q) { const float t = (float) q * (heavy ? 4.0f : 2.0f); if (b % 4 == 0 && q == 0) continue; hit (t, part == pBreak ? kCrash : part == pChorus || part == pLastChorus || part == pSolo ? kRide : kHatShut, part == pBreak ? 0.55f : q % 2 ? 0.50f : 0.66f); } if (last || (b % 4 == 3 && g.chance (0.25f + 0.5f * fire))) { const int from = last ? 8 : 12; for (int s = from; s < 16; ++s) hit ((float) s, s < 11 ? kSnare : s < 13 ? kHigh : s < 14 ? kMid : kLow, 0.78f + 0.01f * (float) s); }
    }
    void echo (Person& r) { r.clear(); static constexpr int ins[3] = { iGuitar, iGuitar, iLowGuitar }; for (int i = 0; i < r.nPhrase; ++i) { if (r.id == BigDave) { hit ((float) (1 + i * 3), i % 2 ? kLow : kSnare, 0.9f); continue; } const float q = (float) r.phrase[i] - baseNote(); if (r.id == Nigel) low ((float) (1 + i * 3), 2.8f, q, 0.85f); else { auto& x = put (r, (float) (1 + i * 3), 2.9f, q, 0.85f, ins[r.id]); x.how = mVibrato; x.orn = 1; } } }
    void wild (Person& r, Events& out) { auto& g = rng; if (! g.chance (0.35f)) return; Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (90, 122); e.off = g.in (0, 0.5f); e.len = g.in (0.6f, 4); if (r.id == BigDave) { e.ins = iHard; e.note = (uint8_t) g.one ({ kSnare, kLow, kMid, kCrash, kKick, kCrash }); out.add (e); return; } e.ins = (uint8_t) (r.id == Nigel ? iLowGuitar : iGuitar); e.pitch (baseNote() + (float) (r.id == Nigel ? g.i (0, 12) : g.i (0, 36)) + 0.4f); e.slide = g.in (-12, 12); e.how = mGamak; e.orn = 1.5f; out.add (e); }

    // ---------------------------------------------------------------- the microphone in the kitchen
    bool atMic() const { const int w = mic.who; if (w < 0) return false; if (w >= 10) return guest[w - 10].here() && guest[w - 10].act == gSing_; return p[w].act == aKitchen && std::abs (p[w].x - kMicX) < 3; }
    static constexpr int gSing_ = gRead;     // the same as reading a poem, in a way
    void toMic (int w) { mic.who = w; mic.until = bar() + 99; if (w >= 10) { send (guest[w - 10], rKitchen, kMicX, gSing_); guest[w - 10].until = bar() + 99; } else { auto& r = p[w]; r.until = std::max (r.until, bar() + 9); errand (r, rKitchen, kMicX, aKitchen); } }
    void special (const Request& q, const Rules&, Events&) { if (q.kind != qPot || mic.who >= 0) return; for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].act != aWalk && guest[i].at == rKitchen) { toMic (10 + i); return; } for (auto& r : p) if (r.act == aKitchen) { toMic (r.id); return; } for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].act != aWalk) { toMic (10 + i); return; } for (auto& r : p) if (r.act == aLounge) { toMic (r.id); return; } for (auto& r : p) if (able (r.id) && canGo (r.id) && mayLeave (r.id)) { r.clear(); toMic (r.id); return; } }
    void micBar()
    {
        auto& m = mic; const int b = bar(); if (m.who >= 0) { const int w = m.who; const bool going = w >= 10 ? guest[w - 10].here() && guest[w - 10].act == aWalk && guest[w - 10].then == gSing_ : p[w].act == aWalk && p[w].errand; if (going) return; if (! atMic()) { m.who = -1; m.again = b + 4; return; } if (m.until > b + 50) { m.until = b + mouth.i (4, 8); ++m.turns; note (lShouts, w, 0); } if (b >= m.until) { note (lShouted, w, 0); if (w >= 10) { guest[w - 10].act = gStand; guest[w - 10].until = b; } else { p[w].until = b + 2; errand (p[w], rKitchen, spot (rKitchen, w), aKitchen); } m.who = -1; m.again = b + mouth.i (3, 10); } return; }
        if (b < m.again) return; for (auto& r : p) if (r.act == aKitchen && r.until > b + 1 && mouth.chance (0.30f)) { toMic (r.id); return; } for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].at == rKitchen && guest[i].act != aWalk && mouth.chance (0.35f)) { toMic (10 + i); return; }
    }
    /** In time, or near enough: on the first beat, sometimes the third, and once in a while a very long one. */
    void micStep (Events& out)
    {
        if (! shouting() || (n % 16 != 0 && n % 16 != 8)) return; auto& m = mic; if (n % 16 == 0 ? ! mouth.chance (0.85f) : ! mouth.chance (0.35f)) return; int c = m.last; while (c == m.last) c = mouth.i (0, kShouts - 1); m.last = c; ++m.shouts; const int w = m.who; if (w >= 10) told (guest[w - 10], hRead, c, n + 11); else { auto& r = p[w]; r.say = sPet + 7; r.sayPick = c; r.sayUntil = n + 11; }
        const float len = 0.2f + 0.045f * (float) std::strlen (kShout[c]); noise (out, xShout, 0.95f, len * 8, (float) (w >= 10 ? 38 + guest[w - 10].name % 7 : w == Morgana ? 46 : 36 + w));
    }

    // ---------------------------------------------------------------- visitors, who have been somewhere else for some time
    static float look (int i) { constexpr float x[3] = { kCupboardX + 14, kCookerX, kSinkX }; return x[i % 3]; }
    void guestLife (Guest& g, int i, const Rules&)
    {
        const int b = bar(); auto& d = door; g.merry = 0.62f; if (g.act == gSing_) { if (mic.who == 10 + i) { g.until = b + 4; return; } g.act = gStand; } if (g.act == gSleep) { greet (g, hWake, 26); g.act = gStare; g.until = b + d.i (3, 6); return; }
        if (g.act == gRummage) { ++looked; if (d.chance (0.6f)) greet (g, hEmpty, 28); if (d.chance (0.25f)) note (lLooked, 10 + i, g.holds); ++g.holds; if (g.holds < 3 && d.chance (0.75f)) { send (g, rKitchen, look (g.holds), gRummage); g.until = b + 3; return; } if (mic.who < 0 && d.chance (0.45f)) { toMic (10 + i); return; } send (g, rLounge, seat (i), gStare); g.until = b + d.i (3, 6); return; }
        if (g.at != rLounge) { send (g, rLounge, seat (i), gStare); g.until = b + d.i (3, 6); return; } ++g.had; const float x = d.f(); if (g.had > 7 && x < 0.10f) { leave (g); return; }
        if (x < 0.30f) { g.holds = d.i (0, 1); greet (g, hHungry, 26); send (g, rKitchen, look (g.holds), gRummage); g.until = b + 3; return; } if (x < 0.55f) { g.act = gStare; g.until = b + d.i (4, 9); greet (g, hFar, 30); if (d.chance (0.2f)) note (lStares, g.name, 0); return; } if (x < 0.72f) { g.act = gBang; g.until = b + d.i (3, 7); if (d.chance (0.4f)) greet (g, hDance, 24); return; } if (x < 0.84f) { g.act = gSleep; g.until = b + d.i (6, 14); greet (g, hSleepy); note (lDoze, g.name, 0); return; }
        const int w = d.i (0, 3); send (g, kCast[w].room, (float) kCast[w].homeX + (kRoom[kCast[w].room].side ? -48.0f : 56.0f) + (float) d.i (-6, 6), gListen); g.until = b + d.i (4, 8);
    }
    void guestArrives (Guest& g, int i) { g.merry = 0.62f; g.fresh = false; if (g.act == gRummage) { g.dir = g.x < 60 || g.holds % 3 == 0 ? -1 : 1; g.until = bar() + 2; return; } if (g.act == gSing_) { g.dir = -1; return; } if (g.act == gListen) { greet (g, hListen, 28); g.dir = kRoom[g.at].side ? 1 : -1; return; } if (g.act == gStand) g.act = gStare; g.dir = i % 2 ? -1 : 1; }

    // ---------------------------------------------------------------- Diablo
    void petHides() { for (auto& w : row) if (w.on && cat.act != aWalk) { const auto& r = p[w.a]; if (r.at != rNowhere) { go (cat, r.at, std::clamp (r.x + 12, 34.0f, 376.0f), dSit); catUntil = bar() + 4; catWith = -1; } } } void petArrives (const Rules&, Events&) {}
    void prod (const Rules&, Events& out) { noise (out, xMiaow, 0.8f, 1, 71); if (cat.act != aWalk) { cat.act = dRoll; catUntil = bar() + 2; note (lCatRoll, 0, 0); } }
    void catBar (const Rules& k, Events& out)
    {
        auto& g = paw; const int b = bar(); if (cat.act == aWalk) return; const Body* q = catWith >= 10 ? (guest[catWith - 10].here() ? &guest[catWith - 10] : nullptr) : catWith >= 0 ? (const Body*) &p[catWith] : nullptr; if (cat.act == dRub || cat.act == dLap) { if (q == nullptr || q->at != cat.at || q->act == aWalk) { cat.act = dSit; catUntil = std::min (catUntil, b + 1); } else { if (g.chance (0.5f)) noise (out, xPurr, 0.6f, 1); if (g.chance (0.3f)) { if (catWith >= 10) told (guest[catWith - 10], hCat, g.i (0, 9999)); else mutter (p[catWith], 0, g.i (0, 9999)); } } }
        if (b < catUntil) return; const float x = g.f(), rest = k.pet == 0 ? 0.45f : k.pet == 1 ? 0.22f : 0.05f; if (x < rest) { cat.act = g.chance (0.6f) ? dSleep : dRoll; if (cat.act == dRoll) note (lCatRoll, 0, 0); catUntil = b + g.i (4, 9); catWith = -1; return; }
        // somebody he hasn't loved lately
        int c[kPeople + kGuests], m = 0; for (auto& r : p) if (r.at != rNowhere && r.act != aArgue && r.id != catWith) c[m++] = r.id; for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].at != rNowhere && guest[i].act != aWalk && 10 + i != catWith) c[m++] = 10 + i; if (! m) { catUntil = b + 2; return; } catWith = c[g.i (0, m - 1)]; const Body& t = catWith >= 10 ? (const Body&) guest[catWith - 10] : (const Body&) p[catWith]; const bool lap = t.at == rLounge && (t.act == aLounge || t.act == gStare || t.act == gSleep); ++loved; go (cat, t.at, std::clamp (t.x + (lap ? 0.0f : g.chance (0.5f) ? 9.0f : -9.0f), 30.0f, 380.0f), lap ? dLap : dRub); catUntil = b + g.i (5, 10); note (lap ? lCatLap : lCatLoves, catWith, 0); if (g.chance (0.4f)) noise (out, xMiaow, 0.6f, 1, (float) g.i (68, 74));
    }
    void petLife (const Rules& k, Events& out) { guestBar (k); micBar(); catBar (k, out); for (auto& r : p) if (r.act == aKitchen && mic.who != r.id && ! r.errand && r.until > bar() + 1 && mouth.chance (0.28f)) { ++looked; const int w = mouth.i (0, 2); note (lLooked, r.id, w); mutter (r, 1, mouth.i (0, 9999)); errand (r, rKitchen, look (w), aKitchen); } }
    void petMusic (const Rules&, Events& out) { guestStep(); walk (cat, 5.0f); micStep (out); for (auto& q : guest) if (q.here() && q.act == gSleep && (n + q.seat * 7) % 32 == 0) noise (out, xSnore, 0.30f, 1); }
    template <typename B> static void dress (B& b, const House& h) { b.buzz = 0; b.amp[Kev] = 0.64f + 0.34f * h.gain; b.amp[Morgana] = 0.63f + 0.30f * h.gain; b.amp[Nigel] = 0.18f + 0.30f * h.gain; b.amp[BigDave] = 0; int c = 0; for (auto& g : h.guest) c += g.here() && g.at == rLounge && g.act != gSleep; b.crowd = std::min (0.4f, 0.06f * (float) c); }
};
} // namespace metal
