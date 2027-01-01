// The Mud house: Catfish (slide guitar), Biscuit (harmonica), Two-Ton (double bass) and No Shoes (drums), in a shack on stilts at the edge of a swamp,
// playing electric blues the way it was played in Chicago in about 1954 by people who'd come up from the Delta.
//
// A song is an introduction, some verses, a solo or two and an end. A verse is twelve bars: a line, the same line again, and another that answers them. The
// guitar sings the line, sliding into it, and the harmonica fills in after. Each song has a riff and a line of its own, made up here.
//
// Visitors cook. They call out what it is, and people come and get it. So does Lonesome, who's a wolf, when he isn't at the window seeing to the moon.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/guests.h"

namespace mud
{
using namespace acoustic;
enum { Catfish, Biscuit, TwoTon, NoShoes };
inline constexpr Cast kCast[kPeople] = { { "Catfish", "Slide guitar", "the guitar", r0, 92, 0.45f, 0.45f, 1.2f }, { "Biscuit", "Harmonica", "the harp", r1, 300, 0.3f, 0.4f, 1.0f }, { "Two-Ton", "Double bass", "the bass", r2, 92, 0.35f, 0.25f, 1.5f }, { "No Shoes", "Drums", "the drums", r3, 306, 0.35f, 0.5f, 1.2f } };

enum Feel { fShuffle, fSlow, fStop, fBoogie, kFeels };
inline constexpr const char* const kFeel[kFeels] = { "shuffle", "slow blues", "stop-time", "boogie" };
/** Twelve places to a bar, three to a beat. A riff is two bars long, in semitones above whatever chord it's over. */
struct Bit { int8_t u, len, p; };
struct Song { const char* name; int8_t feel, home; Bit riff[14]; int nr; };
inline constexpr int kSongs = 12;
inline constexpr Song kSong[kSongs] = {
    { "Left My Boots in the Levee", fShuffle, 4, { { 0, 2, 0 }, { 3, 2, 7 }, { 5, 1, 9 }, { 6, 2, 10 }, { 9, 2, 9 }, { 11, 1, 7 }, { 12, 2, 0 }, { 15, 2, 7 }, { 17, 1, 9 }, { 18, 3, 12 }, { 21, 2, 9 } }, 11 },
    { "Eviction Notice Stomp", fBoogie, 9, { { 0, 1, 0 }, { 2, 1, 0 }, { 3, 2, 3 }, { 5, 1, 0 }, { 6, 2, 5 }, { 8, 1, 3 }, { 9, 2, 0 }, { 12, 1, 0 }, { 14, 1, 0 }, { 15, 2, 3 }, { 17, 1, 5 }, { 18, 3, 0 }, { 23, 1, -2 } }, 13 },
    { "Nobody Touched My Gumbo", fSlow, 7, {}, 0 },
    { "The Truck Took the Dog", fStop, 9, { { 0, 3, 0 }, { 9, 1, -5 }, { 10, 1, -2 }, { 12, 3, 0 }, { 20, 1, 3 }, { 21, 2, 0 }, { 23, 1, -2 } }, 7 },
    { "Water Up to Here", fSlow, 4, {}, 0 },
    { "Possum on the Porch", fShuffle, 2, { { 0, 3, 0 }, { 5, 1, 4 }, { 6, 2, 7 }, { 8, 1, 4 }, { 9, 3, 9 }, { 12, 3, 0 }, { 17, 1, 4 }, { 18, 2, 7 }, { 20, 1, 9 }, { 21, 2, 7 } }, 10 },
    { "I'm a Reasonably Big Man", fStop, 4, { { 0, 2, 0 }, { 8, 1, 0 }, { 9, 1, 3 }, { 11, 1, 5 }, { 12, 3, 0 }, { 20, 1, 0 }, { 21, 1, 3 }, { 23, 1, -2 } }, 8 },
    { "Rent Man's Got a Ladder", fShuffle, 0, { { 0, 2, 0 }, { 2, 1, 0 }, { 3, 3, 10 }, { 6, 2, 9 }, { 8, 1, 7 }, { 9, 3, 5 }, { 12, 2, 0 }, { 14, 1, 0 }, { 15, 3, 10 }, { 18, 2, 12 }, { 21, 2, 7 } }, 11 },
    { "Mosquito Got My Number", fBoogie, 7, { { 0, 2, 0 }, { 3, 1, 10 }, { 5, 1, 12 }, { 6, 2, 0 }, { 9, 1, 7 }, { 11, 1, 9 }, { 12, 2, 0 }, { 15, 1, 10 }, { 17, 1, 12 }, { 18, 1, 10 }, { 20, 1, 7 }, { 21, 2, 5 } }, 12 },
    { "Tuesday Wasn't Any Better", fSlow, 9, {}, 0 },
    { "Two Flat Tyres and a Hymn", fShuffle, 7, { { 0, 2, 0 }, { 3, 2, 4 }, { 6, 2, 7 }, { 9, 2, 9 }, { 12, 2, 10 }, { 15, 2, 9 }, { 18, 2, 7 }, { 21, 2, 4 } }, 8 },
    { "Moon Won't Mind Its Business", fStop, 7, { { 0, 3, 0 }, { 6, 1, 10 }, { 8, 1, 12 }, { 12, 3, 0 }, { 18, 1, 5 }, { 19, 1, 4 }, { 20, 1, 3 }, { 21, 2, 0 } }, 8 } };
/** Which chord each bar of a verse is over, in semitones. The slow ones go to the second chord early, and come back. */
inline constexpr int8_t kTwelve[2][12] = { { 0, 0, 0, 0, 5, 5, 0, 0, 7, 5, 0, 7 }, { 0, 5, 0, 0, 5, 5, 0, 0, 7, 5, 0, 7 } };

enum Stage { sIntro, sVerse, sSolo, sOut };
enum Lines { lIn = 100, lOut, lDance, lJar, lCook = 110, lServed, lGone, lWolfAte, lSong = 120, lSolo, lOutVerse, lHowl = 130, lWolfLies, lWolfSits, lWolfNose };
enum WolfAct { wLie = 60, wSit, wHowl, wEat, wBeg };
inline constexpr int kDishes = 16;
inline constexpr const char* const kDish[kDishes] = { "Three-Alarm Jambalaya", "Hush-Yo-Mouth Puppies", "Swamp Water Gumbo", "Grandma's Revenge Grits", "Low-Down Dirty Rice", "Collard Greens of Sorrow", "Crawdad Calamity", "Cornbread Confession", "Catfish Regret", "Lonesome Biscuits and Gravy", "Fried Chicken Alibi", "Hoppin' Mad John", "Okra Nobody Asked For", "Sweet Potato Lawsuit", "Red Beans and Rent", "Burnt-End Baptism" };
/** What's cooking. state: 0 nothing, 1 on the stove, 2 on the table. */
struct Supper { int state = 0, dish = 0, cook = -1, ready = 0, left = 0, again = 5, made = 0, eaten = 0, wolfs = 0, cold = 0; };
inline constexpr float kStoveX = 72, kTableX = 131, kMoonX = 300;

class House : public Company<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pBass | 1u << pMud;      // the recordings it plays
    static constexpr int kNames = 14; static float seat (int i) { constexpr float x[kGuests] = { 262, 284, 322, 340, 272, 332, 250, 351 }; return x[i % kGuests]; }
    static const Cast* cast() { return kCast; } static bool carries (int i) { return i == Catfish || i == Biscuit; } static bool solos (int) { return true; }
    int song = 0, stage = sIntro, startAt = 0, plan[10] = {}, sections = 0, section = 0, soloist = Catfish, paused = 0 /* until this bar */, claim = 0, keyRule = -1, played = 0, floor_ = -1 /* who asked for a solo */, floorTill = 0, howls = 0; float swing = 0.8f, grit = 0.5f, fire = 0.5f; Supper supper; Body wolf; int wolfUntil = 4, wolfNext = 6; Rng cook_;

    struct Lick { struct T { int8_t u, len, p, slide; bool shake, tied; } t[26]; int n = 0; };
    Lick line[2] /* the line, and its answer: this song's own */, phrase[2] /* whatever each of the two is in the middle of */; int idx[2] = { 5, 5 };

    const Song& now() const { return kSong[song]; } int feel() const { return now().feel; } bool playing() const { return paused == 0; } int place() const { return (n - startAt) >> 4; } int bars() const { return stage == sIntro ? 4 : 12; }
    int nowKey() const { return ((tonic % 12) + 12) % 12; } float baseNote() const { int d = ((tonic - 4) % 12 + 12) % 12; if (d > 6) d -= 12; return 40.0f + (float) d; }
    float push() const { static constexpr float to[kFeels] = { 1, 0.60f, 0.94f, 1.22f }; return playing() ? to[feel()] : 1; }
    int chordAt (int bar_) const { return feel() == fBoogie ? (bar_ == 8 ? 7 : bar_ == 9 ? 5 : bar_ == 4 || bar_ == 5 ? 5 : 0) : kTwelve[feel() == fSlow][bar_ % 12]; }
    int inVerse() const { return stage == sIntro ? place() + 8 : place(); }
    /** Who has the floor, or -1 when it's the guitar and the harp between them. */
    int lead() const { if (floor_ >= 0 && able (floor_)) return floor_; return stage == sSolo ? soloist : -1; }

    // ---------------------------------------------------------------- the song
    void begin (const Rules& k) { door.seed (paws.next()); cook_.seed (door.s ^ 0xC00Cull); wolf.x = 120; wolf.at = rKitchen; wolf.act = wLie; grit = k.orn / 100; start (k); }
    void start (const Rules& k)
    {
        auto& g = rng; paused = 0; claim = 0; floor_ = -1; int fl = k.beat > 0 ? k.beat - 1 : -1; if (k.piece > 0) song = std::clamp (k.piece - 1, 0, kSongs - 1); else { int c[kSongs], m = 0; for (int i = 0; i < kSongs; ++i) if ((fl < 0 || kSong[i].feel == fl) && (i != song || ! played)) c[m++] = i; if (m) song = c[g.i (0, m - 1)]; } ++played;
        if (keyRule != k.key) { keyRule = k.key; wantKey = -1; } tonic = wantKey >= 0 ? wantKey : k.key > 11 ? now().home : k.key; note (lSong, song, 0);
        make (line[0], 21, 0.25f, 0, true); make (line[1], 21, 0.40f, 0, true); for (auto& p_ : phrase) p_.n = 0; sections = 0; auto add_ = [this] (int s) { if (sections < 10) plan[sections++] = s; }; if (k.form != 1) add_ (sIntro); const int verses = 1 + (int) std::lround (k.patience / 34); for (int i = 0; i < verses; ++i) { if (k.form != 1) { add_ (sVerse); if (i == 0) add_ (sVerse); } add_ (sSolo); } if (k.form == 0) { add_ (sVerse); add_ (sOut); } section = -1; onward (k);
    }
    void onward (const Rules& k) { if (++section >= sections) { if (k.form == 0) { finish(); return; } section = 0; } startAt = n; stage = plan[section]; if (stage == sSolo) { const int other = soloist == Catfish ? Biscuit : Catfish; soloist = able (other) ? other : able (soloist) ? soloist : TwoTon; if (rng.chance (0.10f) && able (NoShoes) && section > 3) soloist = NoShoes; note (lSolo, soloist, 0); } else if (stage == sOut) note (lOutVerse, 0, 0); }
    /** The last bar: everyone lands on it and shakes it for as long as it lasts. */
    void finish()
    {
        paused = bar() + 3; for (auto& r : p) r.clear(); if (able (Catfish)) { for (float q : { 0.0f, 7.0f, 12.0f, 16.0f, 22.0f }) put (p[Catfish], 0, 22, q, 0.62f, iGuitar); auto& t = put (p[Catfish], 5, 18, 24, 0.7f, iGuitar); t.slide = -5; t.how = mVibrato; t.orn = 1.6f; sort (p[Catfish]); } if (able (Biscuit)) { auto& t = put (p[Biscuit], 0.4f, 20, 24, 0.7f, iHarp); t.slide = -2; t.how = mVibrato; t.orn = 1.2f; put (p[Biscuit], 0.4f, 20, 28, 0.5f, iHarp); } if (able (TwoTon)) low (0, 20, 0, 0.85f);
        if (able (NoShoes)) { hit (0, kCrash, 0.9f); hit (0, kKick, 0.9f); for (int i = 0; i < 14; ++i) hit (1.5f + (float) i * 0.9f, i % 3 ? kSnare : kLow, 0.35f + 0.03f * (float) i); hit (14.5f, kCrash, 0.95f); hit (14.5f, kKick, 0.95f); sort (p[NoShoes]); } for (auto& q : guest) if (q.here() && q.at == rLounge && q.act != aWalk && door.chance (0.5f)) greet (q, hListen); cheer = company() > 1;
    }
    void decide (int) { claim = 1; } void hurry (bool) {} void solo (Person& r) { note (dSolo, r.id, 0); floor_ = r.id; floorTill = bar() + 12; if (r.id < 2) phrase[r.id].n = 0; } void settleIn (Person& r) { r.last = 0; if (r.id < 2) phrase[r.id].n = 0; } bool mayLeave (int i) const { return ! playing() || i != lead(); }
    void music (const Rules& k, Events& out)
    {
        swing = feel() == fSlow ? 0.8f : k.loose / 100; grit = k.orn / 100; if ((n & 15) == 0)
        {
            if (cheer) { cheer = false; noise (out, xCheer, 0.6f, 1, 58); } if (floor_ >= 0 && bar() >= floorTill) floor_ = -1; if (! playing()) { if (bar() >= paused || claim) start (k); } else if (n > startAt) { const int b = place(); if (claim && b % 4 == 0) { claim = 0; finish(); } else if (b >= bars()) onward (k); } if (playing()) layBar (k);
        }
        for (int i = 0; i < 3; ++i) queue (p[i], baseNote(), out, floor_ >= 0 && floor_ != i ? 0.72f : 1.0f); queue (p[NoShoes], 0, out);
    }

    // ---------------------------------------------------------------- what each of them plays in a bar
    /** Where a place in the bar falls, in sixteenths. The last of each three is where the shuffle is. */
    float when (int u) const { const int b = u / 3, r = u - b * 3; const float late = 2 + 0.84f * swing; return (float) (b * 4) + (r == 0 ? 0.0f : r == 1 ? late * 0.5f : late); }
    float last_ (int u, int len) const { const int e = u + len; return when (e % 12) + (float) (e / 12 * 16) - when (u); }
    Tone& put (Person& r, float t, float len, float p_, float v, int ins) { Tone x; const float a = (float) n + t; x.at = (int32_t) std::floor (a + 1e-4f); x.off = std::max (0.0f, a - (float) x.at); x.len = len; x.p = p_; x.v = v; x.ins = (uint8_t) ins; if (r.nq == Person::kQueue) return r.q[r.nq - 1]; r.push (x); return r.q[r.nq - 1]; }
    static void sort (Person& r) { if (! r.nq) return; const int z = r.q[0].at; auto key = [z] (const Tone& t) { return (float) (t.at - z) + t.off; }; for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; const float a = key (x); int j = i; while (j > 0 && key (r.q[j - 1]) > a + 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }
    void lastBar (Person& r) const { int m = 0; for (int i = 0; i < r.nq; ++i) if (r.q[i].at >= n - 16 && r.q[i].at < n) r.q[m++] = r.q[i]; r.nq = m; r.iq = 0; }
    void hit (float t, int what, float v) { put (p[NoShoes], std::max (0.0f, t + rng.in (0, 0.05f)), 1, (float) what, std::clamp (v * rng.in (0.92f, 1.06f), 0.05f, 1.0f), iKit); }
    /** The bass, kept on the instrument. */
    void low (float t, float len, float p_, float v) { p_ -= 12; while (baseNote() + p_ < 28) p_ += 12; while (baseNote() + p_ > 47) p_ -= 12; put (p[TwoTon], t, len, p_, v, iBass); }
    static constexpr int kScale = 14; static int scale (int i) { static constexpr int8_t s[kScale] = { -2, 0, 3, 5, 6, 7, 10, 12, 15, 17, 18, 19, 22, 24 }; return s[std::clamp (i, 0, kScale - 1)]; }
    /** Something to say, over two bars or so: a few notes, some of them slid into, coming to rest on the home note or the fifth. */
    void make (Lick& l, int span, float heat, int who_, bool sung)
    {
        auto& g = rng; l.n = 0; int u = g.one ({ 0, 0, 1, 2, 3 }), i = std::clamp (idx[who_] + g.i (-2, 3), 4, 12); const int most = sung ? 11 : 22; while (u < span - 4 && l.n < most)
        {
            const int r = u % 3; if (l.n && g.chance (sung ? 0.10f : 0.16f - 0.10f * heat)) { u += r == 0 ? 2 : r == 1 ? 1 : 1; continue; }
            if (r == 0 && ! sung && g.chance (0.10f + 0.40f * heat) && l.n + 3 <= most) { const bool same = g.chance (0.45f); const int a = i, b = std::clamp (i + g.one ({ -1, 1, 2 }), 1, kScale - 1); for (int k = 0; k < 3; ++k) { const int q = same ? (k == 1 ? b : a) : a - k; l.t[l.n++] = { (int8_t) (u + k), 1, (int8_t) scale (q), (int8_t) (k == 0 && g.chance (0.3f) ? -1 : 0), false, k > 0 }; if (! same) i = std::max (1, q); } u += 3; continue; }
            const int len = r == 0 ? g.one ({ 2, 2, 3, 2 }) : r == 1 ? g.one ({ 1, 2 }) : g.one ({ 1, 1, 1, 4 }); const bool long_ = len > 2; l.t[l.n++] = { (int8_t) u, (int8_t) len, (int8_t) scale (i), (int8_t) (g.chance (sung ? 0.5f : 0.3f) ? g.one ({ -1, -2, -2, -3 }) : 0), long_, l.n > 0 && g.chance (0.35f) }; u += len; if (! g.chance (0.18f)) i += g.one ({ -1, -1, -1, -2, 1, 1 }); if (i < 1) i = 3; if (i > 12) i = 11;
        }
        const int end = i > 9 ? g.one ({ 11, 13, 7 }) : i > 5 ? g.one ({ 7, 7, 5 }) : g.one ({ 1, 1, 5 }); u = std::max (u, span - 6); if (l.n < 26) l.t[l.n++] = { (int8_t) u, (int8_t) std::max (3, std::min (8, span + 2 - u)), (int8_t) scale (end), (int8_t) (g.chance (0.7f) ? -2 : 0), true, false }; idx[who_] = std::clamp (end, 4, 10);
    }
    void say (Person& r, const Lick& l, int part, float up, int ins, float v)
    {
        for (int i = 0; i < l.n; ++i) { const auto& t = l.t[i]; if (t.u / 12 != part) continue; const int u = t.u % 12; auto& x = put (r, when (u), last_ (u, t.len) * (t.shake ? 0.98f : 0.90f), (float) t.p + up + (((t.p % 12) + 12) % 12 == 3 ? 0.3f : 0.0f) /* between the major and the minor */, v * (u % 3 ? 0.88f : 1.0f) * rng.in (0.94f, 1.06f), ins); x.slide = (float) t.slide * (ins == iGuitar ? 1.3f : 0.8f); if (t.shake) { x.how = mVibrato; x.orn = ins == iGuitar ? 1.7f : 1.1f; } x.slur = t.tied && t.slide == 0 && ins == iHarp; }
    }
    void solo_ (int who_, int b) { auto& l = phrase[who_]; const float build = (float) b / 12; if (b % 2 == 0 || l.n == 0) make (l, 22, std::clamp (fire * 0.8f + 0.5f * build - (feel() == fSlow ? 0.0f : 0.05f), 0.0f, 1.0f), who_, false); say (p[who_], l, b % 2, who_ == Biscuit ? 24.0f : 12.0f, who_ == Biscuit ? iHarp : iGuitar, 0.70f + 0.16f * build); }
    void layBar (const Rules& k)
    {
        const int b = place(), v = inVerse(), c = chordAt (v), who_ = lead(); fire = std::clamp (k.fire / 100 + 0.25f * p[Catfish].extra, 0.0f, 1.0f); for (auto& r : p) lastBar (r); const bool stop = feel() == fStop && v < 4 && stage != sIntro, sung = who_ < 0 && stage != sIntro; int call = able (Catfish) ? (int) Catfish : (int) Biscuit, answer = able (Biscuit) ? (int) Biscuit : (int) Catfish;
        if (who_ == Catfish || who_ == Biscuit) solo_ (who_, b); else if (stage == sIntro) { if (able (call)) solo_ (call, b); }
        else if (sung) { if (v % 4 < 2) { if (able (call)) say (p[call], line[v >= 8], v % 4, call == Biscuit ? 24.0f : 12.0f, call == Biscuit ? iHarp : iGuitar, 0.80f); } else if (able (answer)) { if (v % 4 == 2 || phrase[answer].n == 0) make (phrase[answer], 20, 0.3f + 0.4f * fire, answer, false); say (p[answer], phrase[answer], v % 4 - 2, answer == Biscuit ? 24.0f : 12.0f, answer == Biscuit ? iHarp : iGuitar, 0.66f); } }
        if (able (Catfish) && who_ != Catfish && ! (sung && call == Catfish && v % 4 < 2) && ! (stage == sIntro && call == Catfish)) comp (v, c, stop); if (able (Biscuit) && who_ != Biscuit && ! (sung && (answer == Biscuit && v % 4 >= 2)) && call != Biscuit && stage != sIntro) puff (c, stop); if (able (TwoTon)) { if (who_ == TwoTon) slap (c); else bass (v, c, stop); } if (able (NoShoes)) drums (v, stop, who_ == NoShoes); for (auto& r : p) sort (r);
    }
    /** The guitar behind somebody else: the riff, a boogie on the low strings, or chords with the top left hanging. */
    void comp (int v, int c, bool stop)
    {
        auto& r = p[Catfish]; auto& g = rng; const float hush = 0.50f + 0.10f * fire; if (feel() == fSlow) { for (int u : { 5, 6, 11 }) if (g.chance (u == 5 ? 0.85f : 0.5f)) for (int q : { 10, 14, 16, 19 }) { auto& x = put (r, when (u), last_ (u, u == 6 ? 4 : 1), (float) (c + q), hush * 0.72f, iGuitar); x.dull = 0.25f; if (u == 5) x.slide = -1; } return; }
        if (now().nr && (stop || feel() == fBoogie || v % 4 < 2 || g.chance (0.5f))) { riff (r, v, c, hush + 0.12f, 0, iGuitar); return; } for (int q = 0; q < 8; ++q) { const int u = q / 2 * 3 + (q % 2) * 2; const bool six = q / 2 % 2; auto& a = put (r, when (u), last_ (u, 1) * 0.9f, (float) c, hush * (q % 2 ? 0.8f : 1.0f), iGuitar); a.dull = 0.45f; auto& e = put (r, when (u), last_ (u, 1) * 0.9f, (float) (c + (six ? 9 : 7)), hush * (q % 2 ? 0.8f : 1.0f), iGuitar); e.dull = 0.45f; }
    }
    void riff (Person& r, int v, int c, float vel, float up, int ins) { const auto& s = now(); for (int i = 0; i < s.nr; ++i) { const auto& t = s.riff[i]; if (t.u / 12 != v % 2) continue; const int u = t.u % 12; if (ins == iBass) low (when (u), last_ (u, t.len) * 0.95f, (float) (c + t.p) + up, vel * rng.in (0.94f, 1.05f)); else { auto& x = put (r, when (u), last_ (u, t.len) * 0.92f, (float) (c + t.p) + up, vel * rng.in (0.94f, 1.05f), ins); x.dull = 0.2f; if (t.p == 3) x.slide = -1; if (t.len > 2) { x.how = mVibrato; x.orn = 0.8f; } } } }
    /** The harp behind somebody else: long chords, or a train. */
    void puff (int c, bool stop) { auto& r = p[Biscuit]; auto& g = rng; if (stop || g.chance (0.25f)) return; if (feel() != fSlow && g.chance (0.3f + 0.4f * fire)) { for (int b = 0; b < 4; ++b) for (int k = 0; k < 2; ++k) { const int u = b * 3 + k * 2; for (int q : { 12, 16 }) put (r, when (u), last_ (u, 1) * 0.6f, (float) (c + q), k ? 0.34f : 0.26f, iHarp); } return; } for (int q : { 16, 19, 22 }) { auto& x = put (r, 0.3f, 14, (float) (c + q), 0.24f, iHarp); x.slide = -0.8f; x.how = mVibrato; x.orn = 0.6f; } }
    void bass (int v, int c, bool stop)
    {
        auto& g = rng; if (stop || (feel() == fBoogie && now().nr)) { riff (p[TwoTon], v, c, 0.82f, 0, iBass); return; } const int next = chordAt ((v + 1) % 12); if (feel() == fSlow) { low (when (0), last_ (0, 5), (float) c, 0.84f); if (g.chance (0.5f)) low (when (5), last_ (5, 1), (float) c, 0.6f); low (when (6), last_ (6, 3), (float) (c + 7), 0.76f); low (when (9), last_ (9, 2), (float) (c + 10), 0.74f); low (when (11), last_ (11, 1), (float) (next - 1), 0.62f); return; }
        static constexpr int8_t walk[4][4] = { { 0, 4, 7, 9 }, { 10, 9, 7, 4 }, { 0, 0, 7, 9 }, { 12, 10, 9, 7 } }; const auto* w = walk[(v % 2 ? g.one ({ 1, 3 }) : g.one ({ 0, 0, 2 }))]; for (int b = 0; b < 4; ++b) { const bool last = b == 3 && next != c; low (when (b * 3), 3.7f, (float) (last ? next + (g.chance (0.5f) ? -1 : 1) : c + w[b]), 0.80f); if (g.chance (0.14f + 0.2f * fire)) low (when (b * 3 + 2), 1.1f, (float) (c + w[b]), 0.52f); } if (v == 11) low (when (9), 3, (float) (7), 0.8f);
    }
    /** Two-Ton's solo, which is mostly slapping it. */
    void slap (int c) { auto& g = rng; for (int b = 0; b < 4; ++b) { const float q = (float) (c + g.one ({ 0, 3, 5, 7, 10, 12 })); low (when (b * 3), 2, q, 0.92f); if (g.chance (0.8f)) low (when (b * 3 + 2), 1, q + (float) g.one ({ 0, 0, 12, 7 }), 0.8f); if (g.chance (0.35f)) low (when (b * 3 + 1), 1, q, 0.6f); } }
    void drums (int v, bool stop, bool alone)
    {
        auto& g = rng; const float f = fire; if (alone) { for (int u = 0; u < 12; ++u) if (g.chance (0.72f)) hit (when (u), g.one ({ kSnare, kSnare, kLow, kMid, kHigh }), u % 3 ? 0.55f : 0.8f); for (int b = 0; b < 4; ++b) hit ((float) b * 4, kKick, 0.7f); if (v % 4 == 3) hit (12, kCrash, 0.7f); return; }
        if (v == 0 && stage != sIntro) hit (0, kCrash, 0.55f); if (stop) { const auto& s = now(); for (int i = 0; i < s.nr; ++i) if (s.riff[i].u / 12 == v % 2) { const float t = when (s.riff[i].u % 12); hit (t, kKick, 0.85f); hit (t, kSnare, 0.62f); } for (int b = 0; b < 4; ++b) hit ((float) b * 4, kHatFoot, 0.45f); return; }
        const bool slow = feel() == fSlow, ride = lead() >= 0; for (int u = 0; u < 12; ++u) { const int r = u % 3; if (r == 1 && ! slow) continue; hit (when (u), ride ? kRide : kHatShut, r == 0 ? 0.52f : slow ? 0.30f : 0.40f); } hit (when (0), kKick, 0.82f); hit (when (6), kKick, 0.76f); if (g.chance (0.3f + 0.4f * f)) hit (when (5), kKick, 0.55f); if (g.chance (0.25f * f)) hit (when (11), kKick, 0.5f); for (int u : { 3, 9 }) hit (when (u) + 0.06f, kSnare, 0.84f + 0.08f * f); if (feel() == fBoogie) for (int b = 0; b < 4; ++b) hit ((float) b * 4, kKick, 0.6f);
        if (v == 11 || (v % 4 == 3 && g.chance (0.2f + 0.5f * f))) for (int u = v == 11 ? 6 : 9; u < 12; ++u) hit (when (u), u % 3 == 2 ? kLow : kSnare, 0.5f + 0.04f * (float) u);
    }
    void echo (Person& r) { r.clear(); const float home = baseNote(); static constexpr int ins[3] = { iGuitar, iHarp, iBass }; for (int i = 0; i < r.nPhrase; ++i) { if (r.id == NoShoes) { hit ((float) (1 + i * 3), i % 2 ? kLow : kSnare, 0.8f); continue; } if (r.id == TwoTon) { low ((float) (1 + i * 3), 2.8f, (float) r.phrase[i] - home, 0.85f); continue; } auto& x = put (r, (float) (1 + i * 3), 2.9f, (float) r.phrase[i] - home, 0.8f, ins[r.id]); x.slide = -1; } }
    void wild (Person& r, Events& out) { auto& g = rng; if (! g.chance (0.3f)) return; Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (80, 118); e.off = g.in (0, 0.5f); e.len = g.in (0.6f, 3); if (r.id == NoShoes) { e.ins = iKit; e.note = (uint8_t) g.one ({ kSnare, kLow, kMid, kCrash, kKick }); out.add (e); return; } static constexpr int ins[3] = { iGuitar, iHarp, iBass }; e.ins = (uint8_t) ins[r.id]; e.pitch (baseNote() + (float) (r.id == TwoTon ? g.i (-6, 8) : g.i (14, 34)) + 0.4f); e.slide = g.in (-9, 9); e.how = mGamak; e.orn = 1.2f; out.add (e); }

    // ---------------------------------------------------------------- supper
    void special (const Request& q, const Rules&, Events&) { if (q.kind != qPot) return; if (supper.state == 0) { supper.again = 0; if (company() == 0) for (auto& r : p) if (r.act == aKitchen || r.act == aLounge) return; } }
    bool cooking (int i) const { return supper.cook == i; }
    static float plate (int i) { constexpr float x[8] = { 112, 150, 104, 158, 118, 144, 98, 164 }; return x[i & 7]; }
    void supperBar (Events& out)
    {
        auto& s = supper; auto& g = cook_; const int b = bar(); if (s.state == 0)
        {
            if (s.cook >= 0) { if (s.cook >= 10) { const auto& q = guest[s.cook - 10]; if (! q.here() || (q.act != gDish && ! (q.act == aWalk && q.then == gDish))) s.cook = -1; } else { const auto& r = p[s.cook]; if (r.act != aKitchen && ! (r.act == aWalk && r.errand)) s.cook = -1; } }
            if (s.cook >= 10 && guest[s.cook - 10].act == gDish) { s.state = 1; s.ready = b + g.i (4, 6); s.dish = pickDish(); note (lCook, s.cook, s.dish); guest[s.cook - 10].until = b + 60; } else if (s.cook >= 0 && s.cook < 10 && p[s.cook].act == aKitchen && std::abs (p[s.cook].x - kStoveX) < 3) { s.state = 1; s.ready = b + g.i (4, 6); s.dish = pickDish(); note (lCook, s.cook, s.dish); }
            if (s.cook < 0 && b >= s.again) { int c[kGuests], m = 0; for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].act != aWalk && guest[i].act != gSleep) c[m++] = i; if (m) { const int i = c[g.i (0, m - 1)]; s.cook = 10 + i; send (guest[i], rKitchen, kStoveX, gDish); guest[i].until = b + 60; } else for (auto& r : p) if (r.act == aKitchen || (r.act == aLounge && b > s.again + 12)) { s.cook = r.id; r.until = b + 12; errand (r, rKitchen, kStoveX, aKitchen); break; } }
        }
        else if (s.state == 1)
        {
            const bool there = s.cook >= 10 ? guest[s.cook - 10].here() && guest[s.cook - 10].act == gDish : s.cook >= 0 && p[s.cook].act == aKitchen; if (! there) { s.state = 0; s.cook = -1; s.again = b + 4; return; } if (s.cook < 10) p[s.cook].until = std::max (p[s.cook].until, b + 2); noise (out, xSizzle, 0.8f, 1); if (b < s.ready) return;
            s.state = 2; s.left = 7; ++s.made; s.cold = b + 26; note (lServed, s.dish, 0); if (s.cook >= 10) { auto& q = guest[s.cook - 10]; told (q, hDish, s.dish + kDishes * g.i (0, 99), n + 40); q.act = gPlate; q.until = b + 4; } else { mutter (p[s.cook], 3, s.dish, 40); } comeAndGet (s.cook); s.cook = -1;
        }
        else if (s.left <= 0 || b >= s.cold) { note (lGone, s.dish, s.left > 0); s.state = 0; s.again = b + g.i (9, 20); }
    }
    int pickDish() { int d = supper.dish; while (d == supper.dish) d = cook_.i (0, kDishes - 1); return d; }
    /** Word gets round. */
    void comeAndGet (int cook)
    {
        const int b = bar(); int k = 0; for (int i = 0; i < kGuests; ++i) { auto& q = guest[i]; if (! q.here() || 10 + i == cook || q.act == aWalk || q.act == gSleep || ! cook_.chance (0.62f) || k >= 5) continue; send (q, rKitchen, plate (k++), gPlate); q.until = b + 40; }
        for (auto& r : p) if (r.id != cook && k < 7 && (r.act == aLounge || r.act == aKitchen || (r.act == aPlay && ! r.follow && canGo (r.id) && mayLeave (r.id) && cook_.chance (0.45f)))) { const bool was = r.act == aPlay; r.clear(); errand (r, rKitchen, plate (k++), aKitchen); r.until = b + 9; if (was) note (dKitchen, r.id, 0); eats[r.id] = true; } if (wolf.act != aWalk && wolf.act != wHowl) { go (wolf, rKitchen, 176, wBeg); wolfUntil = b + 3; }
    }
    bool eats[kPeople] = {}; int plateTill[kPeople] = {}; bool cheer = false;
    void eating() { auto& s = supper; for (auto& r : p) if (eats[r.id]) { if (r.act == aKitchen) { eats[r.id] = false; if (s.state == 2 && s.left > 0) { --s.left; ++s.eaten; plateTill[r.id] = bar() + 5; r.until = bar() + 4; r.dir = r.x < kTableX ? 1 : -1; mutter (r, 4, cook_.i (0, 9999)); } } else if (! (r.act == aWalk && r.errand)) eats[r.id] = false; } }

    // ---------------------------------------------------------------- visitors
    int other (const Guest& g) { int c[kGuests], m = 0; for (auto& q : guest) if (q.here() && &q != &g) c[m++] = q.name; return m ? c[door.i (0, m - 1)] : -1; }
    void nick (Guest& g) { const int o = other (g); if (o < 0) { greet (g, hDrink); return; } told (g, hNick, o + kNames * door.i (0, 999), n + 26); }
    void guestLife (Guest& g, int i, const Rules&)
    {
        const int b = bar(); auto& d = door; if (g.act == gDish) { g.until = b + 4; if (supper.cook != 10 + i) { g.act = gStand; g.until = b; } return; } if (g.act == gPlate || g.at != rLounge) { send (g, rLounge, seat (i), gStand); g.until = b + d.i (3, 5); return; } ++g.had; const float x = d.f(); if (g.had > 8 && x < 0.10f) { leave (g); return; }
        if (x < 0.30f) { g.act = gDance; g.until = b + d.i (4, 8); if (d.chance (0.5f)) greet (g, hDance); if (d.chance (0.3f)) note (lDance, g.name, 0); return; } if (x < 0.60f) { g.act = gStand; g.until = b + d.i (2, 5); nick (g); return; } if (x < 0.78f) { g.act = gStand; g.until = b + d.i (3, 6); greet (g, hDrink); if (d.chance (0.3f)) note (lJar, g.name, 0); return; } const int w = d.i (0, 3); send (g, kCast[w].room, (float) kCast[w].homeX + (kRoom[kCast[w].room].side ? -46.0f : 56.0f) + (float) d.i (-6, 6), gListen); g.until = b + d.i (4, 7);
    }
    void guestArrives (Guest& g, int i)
    {
        if (g.act == gPlate) { g.dir = g.x < kTableX ? 1 : -1; g.until = bar() + 4; auto& s = supper; if (s.state == 2 && s.left > 0) { --s.left; ++s.eaten; g.holds = 1; g.sup = bar() + 6; if (door.chance (0.7f)) greet (g, hPlate, 26); } else if (door.chance (0.6f)) greet (g, hEmpty, 24); return; } if (g.act == gDish) { g.dir = 1; return; } if (g.act == gListen) { greet (g, hListen); g.dir = kRoom[g.at].side ? 1 : -1; return; } if (g.fresh && door.chance (0.7f)) nick (g); g.fresh = false; g.dir = i % 2 ? -1 : 1;
    }

    // ---------------------------------------------------------------- Lonesome
    void petHides() { if (wolf.act != aWalk) { go (wolf, rKitchen, 40, wLie); wolfUntil = bar() + 5; } } void petArrives (const Rules&, Events&) {}
    void prod (const Rules&, Events&) { if (wolf.act == aWalk && wolf.then == wHowl) return; if (wolf.act == wHowl) { wolfUntil = std::max (wolfUntil, bar() + 3); return; } go (wolf, rLounge, kMoonX, wHowl); wolfUntil = bar() + 99; }
    void wolfBar (const Rules& k, Events& out)
    {
        auto& g = paws; const int b = bar(); if (wolf.act == aWalk) return; if (wolf.act == wHowl) { if (b >= wolfUntil) { wolf.act = wSit; wolfUntil = b + 2; wolfNext = b + (k.pet == 0 ? g.i (22, 40) : k.pet == 1 ? g.i (10, 22) : g.i (4, 10)); return; } if ((b - wolfCame) % 2 == 0) { ++howls; float q = baseNote() + (g.chance (0.5f) ? 24.0f : 19.0f); noise (out, xHowl, 0.8f, 1, q); howledAt = n; for (auto& r : p) if (r.at == rLounge && g.chance (0.5f)) yap (r, 0); for (auto& q2 : guest) if (q2.here() && q2.at == rLounge && q2.act != aWalk && door.chance (0.22f)) greet (q2, hWolf, 26); } return; }
        if ((wolf.act == wBeg || wolf.act == wEat) && supper.state == 2 && supper.left > 0 && b >= wolfUntil) { supper.left = std::max (0, supper.left - 2); ++supper.wolfs; wolf.act = wEat; wolf.dir = -1; wolfUntil = b + 4; note (lWolfAte, supper.dish, 0); for (auto& r : p) if (r.act == aKitchen && g.chance (0.5f)) { yap (r, 1); break; } return; }
        if (b < wolfUntil) return; if (b >= wolfNext) { go (wolf, rLounge, kMoonX, wHowl); wolfUntil = b + 99; return; } const float x = g.f(); wolfUntil = b + g.i (5, 10); if (x < 0.35f) { if (wolf.at != rKitchen) { go (wolf, rKitchen, 40, wLie); note (lWolfLies, 0, 0); } else wolf.act = wLie; } else if (x < 0.8f) { const int w = g.i (0, 3); const auto& c = kCast[w]; go (wolf, c.room, (float) c.homeX + (kRoom[c.room].side ? -44.0f : 60.0f), g.chance (0.5f) ? wSit : wLie); note (lWolfSits, w, 0); } else wolf.act = wSit;
    }
    int wolfCame = 0, howledAt = -99;
    void petLife (const Rules& k, Events& out) { guestBar (k); supperBar (out); wolfBar (k, out); for (auto& r : p) if (r.act == aKitchen && supper.state == 1 && ! cooking (r.id) && door.chance (0.2f)) yap (r, 2); }
    void petMusic (const Rules& k, Events& out)
    {
        guestStep(); eating(); if (walk (wolf, 6.4f) && wolf.act == wHowl) { wolfCame = bar() + 1; wolfUntil = bar() + (k.pet == 2 ? 7 : 5); wolf.dir = 1; note (lHowl, 0, 0); } int dancing = 0; for (auto& q : guest) { if (! q.here()) continue; dancing += q.act == gDance; if (q.act == gStand && door.chance (0.0016f)) noise (out, xLaugh, 0.4f, 1, (float) door.i (46, 60)); } if (dancing && playing() && n % 8 == 4) noise (out, xStep, std::min (0.8f, 0.3f + 0.1f * (float) dancing), 1);
    }
    template <typename B> static void dress (B& b, const House& h) { b.buzz = 0; b.amp[Catfish] = 0.12f + 0.42f * h.grit; b.amp[Biscuit] = 0.16f + 0.40f * h.grit; b.amp[TwoTon] = b.amp[NoShoes] = 0; int c = 0; for (auto& g : h.guest) c += g.here() && g.at == rLounge; b.crowd = std::min (0.8f, 0.12f * (float) c); }
};
} // namespace mud
