// The Beatnik house: Miriam (tenor saxophone), Hollis (piano), Clyde (double bass) and Dot (drums), playing jazz. Everybody is very serious.
// The lounge is the Poetry Room, where somebody is usually reading something terrible, and there's an open window that the birds use.
//
// A tune goes the way they do: the melody, a chorus or more each over the same chords, some trading of four bars with the drums, the melody again, and a last
// chord. Each bar is worked out as it comes round. A soloist aims for a note of the next chord on each beat and fills the gap with a step towards it.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/guests.h"
#include "tunes.h"

namespace beatnik
{
using namespace acoustic;
enum { Miriam, Hollis, Clyde, Dot };
inline constexpr Cast kCast[kPeople] = { { "Miriam", "Tenor sax", "the tenor", r0, 92, 0.4f, 0.45f, 1.1f }, { "Hollis", "Piano", "the piano", r1, 300, 0.3f, 0.35f, 1.2f }, { "Clyde", "Double bass", "the bass", r2, 92, 0.3f, 0.3f, 1.4f }, { "Dot", "Drums", "the drums", r3, 306, 0.4f, 0.55f, 1.2f } };

// ---------------------------------------------------------------- chords
enum Quality { qMaj, qDom, qMin, qMinSix, qHalf, qDim, qAlt, kQualities };
struct Chord { int8_t root = 0; uint8_t q = qMaj; };
inline constexpr uint16_t kScale[kQualities] = { 0b101010110101, 0b011010110101, 0b011010101101, 0b101010101101, 0b010101101101, 0b101101101101, 0b010110011011 };      // bit 0 is the root
inline constexpr int8_t kTones[kQualities][4] = { { 0, 4, 7, 11 }, { 0, 4, 7, 10 }, { 0, 3, 7, 10 }, { 0, 3, 7, 9 }, { 0, 3, 6, 10 }, { 0, 3, 6, 9 }, { 1, 4, 8, 10 } };
inline constexpr int8_t kColour[kQualities][2] = { { 2, 9 }, { 2, 9 }, { 2, 5 }, { 2, 11 }, { 5, 2 }, { 2, 8 }, { 3, 8 } };
/** For the pianist's left hand: two ways round, no root, because that's Clyde's. */
inline constexpr int8_t kVoice[kQualities][2][4] = { { { 4, 7, 11, 14 }, { 11, 14, 16, 19 } }, { { 4, 9, 10, 14 }, { 10, 14, 16, 21 } }, { { 3, 7, 10, 14 }, { 10, 14, 15, 19 } }, { { 3, 7, 9, 14 }, { 9, 14, 15, 19 } }, { { 3, 6, 10, 12 }, { 10, 12, 15, 18 } }, { { 3, 6, 9, 12 }, { 9, 12, 15, 18 } }, { { 4, 8, 10, 13 }, { 10, 13, 16, 20 } } };

struct Chart
{
    static constexpr int kBars = 32; struct Note { int16_t at; int8_t len, p; }; Chord c[kBars * 2]; Note h[200]; int bars = 0, nh = 0;
    static int letter (const char*& s) { static constexpr int step[7] = { 9, 11, 0, 2, 4, 5, 7 }; int p = step[*s++ - 'A']; if (*s == 'b') { --p; ++s; } else if (*s == '#') { ++p; ++s; } return (p + 12) % 12; }
    static Chord read (const char*& s)
    {
        Chord c; c.root = (int8_t) letter (s); auto is = [&s] (const char* w) { const char* a = s; while (*w && *a == *w) { ++a; ++w; } if (*w) return false; s = a; return true; }; c.q = is ("alt") ? qAlt : is ("M7") ? qMaj : is ("mb5") ? qHalf : is ("m7") ? qMin : is ("m6") ? qMinSix : is ("o") ? qDim : is ("7") ? qDom : qMaj; return c;
    }
    void add (const char* chords, const char* head)
    {
        const int from = bars; for (const char* s = chords; *s && bars < kBars;) { const Chord a = read (s); Chord b = a; if (*s == ' ') { ++s; b = read (s); } c[bars * 2] = a; c[bars * 2 + 1] = b; ++bars; if (*s == '|') ++s; }
        static constexpr int step[7] = { 9, 11, 0, 2, 4, 5, 7 }; int at = from * 8, acc = 0; for (const char* s = head; *s;) { const char ch = *s++; if (ch == '^') { acc = 1; continue; } if (ch == '_') { acc = -1; continue; } const bool low = ch >= 'A' && ch <= 'G', high = ch >= 'a' && ch <= 'g', rest = ch == 'z'; if (! low && ! high && ! rest) continue; int p = rest ? 0 : (low ? 60 : 72) + step[ch - (low ? 'A' : 'a')] + acc; acc = 0; while (*s == ',') { p -= 12; ++s; } int d = 0; while (*s >= '0' && *s <= '9') d = d * 10 + (*s++ - '0'); if (d == 0) d = 1; if (! rest && nh < 200) h[nh++] = { (int16_t) at, (int8_t) d, (int8_t) p }; at += d; }
    }
};
struct Book { Chart c[kTunes]; Book() { for (int i = 0; i < kTunes; ++i) for (const char* f = kTune[i].form; *f; ++f) c[i].add (kTune[i].chords[*f - 'A'], kTune[i].head[*f - 'A']); } };
inline const Book& book() { static const Book b; return b; }

enum Stage { sHead, sSolo, sFours, sOut };
enum Lines { lIn = 100, lOut, lSmoke = 110, lPoem, lPoemOver, lTiff, lTiffOver, lCoffee, lTune = 120, lSolo, lFours, lOutHead, lBirdIn = 130, lBirdOut, lBirdSits, lAllOut };
inline constexpr int kPoems = 10, kLines = 8, kTiffs = 10;

/** A bird. It comes in at the window in the Poetry Room, sits on something, and goes when it likes. */
struct Bird : Pet { int colour = 0, perch = -1; bool out = true; };
enum BirdAct { bSit = 60, bGone };
inline constexpr int kBirds = 6, kPerches = 12;
struct Perch { float x, y; };
inline constexpr float kSillX = 371, kSillY = 126;
inline constexpr Perch kPerch[kPerches] = { { 352, 69 } /* the piano */, { 372, 199 } /* Dot's ride cymbal */, { 304, 118 } /* the bookcase */, { 60, 180 } /* a shelf in the kitchen */, { 111, 119 } /* the top of the bass */, { 142, 57 } /* a picture */, { 212, 145 } /* the banister */, { 169, 193 } /* the fridge */, { 253, 60 } /* the hat stand */, { 128, 208 } /* the kitchen table, for crumbs */, { 366, 134 } /* the sill */, { 246, 128 } /* the poet's microphone */ };
enum { onPiano, onCymbal, onBooks, onShelf, onBass, onPicture, onBanister, onFridge, onHats, onTable, onSill, onMike };

class House : public Company<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pPiano | 1u << pBass | 1u << pJazz;      // the recordings it plays
    static constexpr int kNames = 12; static float seat (int i) { constexpr float x[kGuests] = { 284, 302, 320, 338, 293, 329, 311, 350 }; return x[i % kGuests]; }
    static const Cast* cast() { return kCast; } static bool carries (int i) { return i == Miriam || i == Hollis; } static bool solos (int) { return true; }

    int tune = 0, stage = sHead, startAt = 0, wasBar = -1, order[4] = {}, turns = 0, turn = 0, choruses = 1, chorus = 0, paused = 0 /* until this bar */, claim = 0, next = -1 /* who asked for the floor */, shift = 0, keyRule = -1, played = 0, pushing = 0; float swing = 0.6f, colour = 0.5f;
    Bird bird[kBirds]; int birds = 4;
    struct Reading { int who = -1 /* a visitor, or 10 + one of the four */, poem = 0, line = 0, at = 0 /* the next line's step */, again = 6 /* not before this bar */, count = 0; } poem;
    struct Tiff { int a = -1, b = -1, about = 0, line = 0, at = 0, again = 8, count = 0; } tiff;

    const Tune& now() const { return kTune[tune]; } const Chart& chart() const { return book().c[tune]; } bool playing() const { return paused == 0; } int feel() const { return now().feel; } float baseNote() const { return 60.0f + (float) shift; } int nowKey() const { return ((now().home + shift) % 12 + 12) % 12; }
    float push() const { static constexpr float to[kFeels] = { 1, 1.42f, 0.54f, 1.04f, 0.94f }; return playing() ? to[feel()] : 1; }
    int place() const { return (n - startAt) >> 4; }                     // the bar of the chorus
    int lead() const
    {
        const int tuneful = able (Miriam) ? Miriam : able (Hollis) ? Hollis : Clyde; if (stage == sHead || stage == sOut) return tuneful; if (stage == sSolo) return order[turn]; return (std::max (0, place()) / 4) % 2 ? able (Dot) ? Dot : tuneful : (std::max (0, place()) / 8) % 2 && able (Hollis) ? Hollis : tuneful;
    }
    bool reading() const { return poem.who >= 0; }

    // ---------------------------------------------------------------- the tune
    void begin (const Rules& k) { (void) book(); door.seed (paws.next()); for (int i = 0; i < kBirds; ++i) { bird[i].colour = i % 3; bird[i].x = kSillX; bird[i].y = kSillY; bird[i].until = 2 + 2 * i; } start (k); }
    void start (const Rules& k)
    {
        auto& g = rng; const int last = tune; paused = 0; claim = 0; int fl = k.beat > 0 ? k.beat - 1 : -1; if (fl < 0) { const float x = g.f(); fl = x < 0.36f ? fSwing : x < 0.54f ? fUp : x < 0.68f ? fBallad : x < 0.84f ? fLatin : fCool; } if (k.piece > 0) tune = std::clamp (k.piece - 1, 0, kTunes - 1); else { int c[kTunes], m = 0; for (int i = 0; i < kTunes; ++i) if (kTune[i].feel == fl && (i != last || ! played)) c[m++] = i; if (m) tune = c[g.i (0, m - 1)]; }
        ++played; if (keyRule != k.key) { keyRule = k.key; wantKey = -1; } const int want = wantKey >= 0 ? wantKey : k.key > 11 ? now().home : k.key; shift = ((want - now().home) % 12 + 12) % 12; if (shift > 6) shift -= 12; tonic = want; mem.fav[lead()] = tune; note (lTune, tune, 0); startAt = n; stage = sHead; chorus = 0; wasBar = -1; for (auto& r : p) r.clear(); line_[0] = line_[1] = line_[2] = Line_(); left = 0; walkTo = -1;
    }
    /** Who solos, in what order. */
    void lineUp (const Rules& k) { auto& g = rng; turns = 0; for (int i : { (int) Miriam, (int) Hollis, (int) Clyde }) if (able (i) && (i != Clyde || g.chance (0.6f))) order[turns++] = i; if (turns > 1 && g.chance (0.3f)) std::swap (order[0], order[1]); if (! turns) order[turns++] = able (Clyde) ? Clyde : Dot; turn = 0; howMany (k); }
    void howMany (const Rules& k) { const bool brief = chart().bars < 20; choruses = std::max (1, (int) std::lround ((brief ? 1.3f : 0.6f) + (brief ? 3.2f : 1.8f) * k.patience / 100)); if (order[turn] == Clyde || order[turn] == Dot) choruses = 1; if (feel() == fBallad) choruses = 1; chorus = 0; note (lSolo, order[turn], choruses); }
    void onward (const Rules& k)
    {
        startAt = n; if (next >= 0 && able (next) && stage != sOut) { stage = sSolo; order[0] = next; turns = 1; turn = 0; next = -1; howMany (k); return; } next = -1;
        if (stage == sHead) { ++chorus; if (k.form == 2) return; if (chart().bars < 14 && chorus < 2) return; stage = sSolo; lineUp (k); return; }
        if (stage == sSolo) { if (++chorus < choruses && able (order[turn])) return; while (++turn < turns) if (able (order[turn])) { howMany (k); return; } if (k.form == 1) { lineUp (k); return; } if (able (Dot) && feel() != fBallad && feel() != fCool && rng.chance (0.6f)) { stage = sFours; note (lFours, 0, 0); return; } }
        if (stage == sOut) { finish(); return; } stage = sOut; note (lOutHead, 0, 0);
    }
    /** The last chord: everyone lands on it, and it hangs there. */
    void finish()
    {
        auto& g = rng; paused = bar() + g.i (2, 3); const Chord c { (int8_t) now().home, (uint8_t) (now().minor ? qMinSix : now().feel == fSwing && tune == 0 ? qDom : qMaj) }; for (auto& r : p) r.clear(); if (able (Miriam)) { auto& t = put (p[Miriam], 0, 13, near_ (c.root + 2, 68), 0.6f, iTenor); t.slide = -1.2f; t.how = mVibrato; t.orn = 0.9f; } if (able (Hollis)) voice (0, 14, c, 0.55f, 1); if (able (Clyde)) put (p[Clyde], 0, 14, near_ (c.root, 34), 0.8f, iBass); ending = able (Dot) ? n : -100; if (company() > 1) for (auto& q : guest) if (q.here() && q.at == rLounge && q.act == gStand && door.chance (0.6f)) { q.act = gSnap; q.until = bar() + 2; }
    }
    void decide (int) { claim = 1; } void hurry (bool on) { pushing = on ? 1 : -1; if (! on && choruses > 1) --choruses; } void solo (Person& r) { note (dSolo, r.id, 0); next = r.id; } void settleIn (Person& r) { r.last = 0; }
    bool mayLeave (int i) const { return ! playing() || i != lead(); }
    void music (const Rules& k, Events& out)
    {
        colour = k.orn / 100; swing = feel() == fLatin ? 0.06f : k.loose / 100 * (feel() == fUp ? 0.82f : 1.0f); if ((n & 15) == 0)
        {
            if (! playing()) { if (bar() >= paused || claim) start (k); } else if (n > startAt) { const int b = place(); if (claim && b % 4 == 0) { claim = 0; finish(); } else if (b >= chart().bars) onward (k); else if (next >= 0 && b % 4 == 0 && stage != sHead && stage != sOut) onward (k); else if (stage == sSolo && ! able (order[turn])) { chorus = choruses; onwardMid (k); } }
            if (playing()) layBar (k);
        }
        const float hush = reading() ? 0.74f : 1.0f; for (int i = 0; i < 3; ++i) queue (p[i], baseNote() - 60, out, hush * (stage == sSolo && i == Miriam ? 1.0f : 1.0f)); drums (k, out, hush);
    }
    /** Whoever was soloing has gone. Somebody else picks it up from where they'd got to. */
    void onwardMid (const Rules& k) { const int was = startAt; stage = sSolo; int t = -1; for (int i : { (int) Miriam, (int) Hollis, (int) Clyde }) if (able (i) && i != order[turn]) { t = i; break; } if (t < 0) return; order[turn] = t; howMany (k); startAt = was; }

    // ---------------------------------------------------------------- what each of them plays in a bar
    Chord chordAt (int beat) const { const auto& c = chart(); const int all = c.bars * 4; return c.c[((beat % all) + all) % all / 2]; }
    /** Where an eighth of the bar falls, in sixteenths. The second of each pair is late, by as much as they swing. */
    float when (float e) const { const float b = std::floor (e / 2 + 1e-4f), r = e - b * 2; return b * 4 + (r < 1 ? r * (2 + swing) : 2 + swing + (r - 1) * (2 - swing)); }
    static float near_ (int pc, float to) { const int a = ((pc % 12) + 12) % 12; return (float) a + 12 * std::round ((to - (float) a) / 12); }
    /** p is a MIDI note in the tune's own key. */
    Tone& put (Person& r, float t, float len, float p_, float v, int ins) { Tone x; const float a = (float) n + t; x.at = (int32_t) std::floor (a + 1e-4f); x.off = std::max (0.0f, a - (float) x.at); x.len = len; x.p = p_; x.v = v; x.ins = (uint8_t) ins; if (r.nq == Person::kQueue) return r.q[r.nq - 1]; r.push (x); return r.q[r.nq - 1]; }
    static void sort (Person& r) { if (! r.nq) return; const int z = r.q[0].at; auto key = [z] (const Tone& t) { return (float) (t.at - z) + t.off; }; for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; const float a = key (x); int j = i; while (j > 0 && key (r.q[j - 1]) > a + 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }
    /** Forgets everything but the bar just played, which the window is still showing. */
    void lastBar (Person& r) const { int m = 0; for (int i = 0; i < r.nq; ++i) if (r.q[i].at >= n - 16 && r.q[i].at < n) r.q[m++] = r.q[i]; r.nq = m; r.iq = 0; }
    void layBar (const Rules& k)
    {
        const int b = place(), who = lead(); fireNow = std::clamp (k.fire / 100 + (feel() == fUp ? 0.1f : feel() == fBallad ? -0.25f : 0.0f), 0.0f, 1.0f); for (int i = 0; i < 3; ++i) lastBar (p[i]); const bool melody = stage == sHead || stage == sOut, drumsAlone = who == Dot && able (Dot);
        if (melody) head (p[who], b); else if (who != Dot && able (who)) improvise (p[who], b); if (drumsAlone) { if (b % 4 == 3 || stage == sSolo) return; if (b % 4 == 0 && able (Hollis) && stage == sFours) voice (0, 1.5f, chordAt (b * 4), 0.5f, 0); return; }
        if (able (Hollis)) comp (b, who); if (able (Clyde) && who != Clyde) walkBar (b, melody); for (int i = 0; i < 3; ++i) sort (p[i]);
    }
    /** The tune as written, more or less. */
    void head (Person& r, int b)
    {
        auto& g = rng; const auto& c = chart(); const int ins = r.id == Miriam ? iTenor : r.id == Hollis ? iPiano : iBass; const float up = r.id == Miriam ? feel() == fBallad ? -12.0f : 0.0f : r.id == Hollis ? 12.0f : -24.0f; bool joined = false; for (int i = 0; i < c.nh; ++i)
        {
            const auto& h = c.h[i]; if (h.at / 8 != b) continue; const float e = (float) (h.at % 8), late = feel() == fBallad ? g.in (0, 0.7f) : 0, t = std::min (15.9f, when (e) + late), D = when (std::min (8.0f, e + (float) h.len)) + std::max (0.0f, e + (float) h.len - 8) * 2 - when (e); const bool off = h.at % 2, end = i + 1 >= c.nh || c.h[i + 1].at > h.at + h.len; auto& x = put (r, t, D * (h.len == 1 && end ? 0.6f : 0.96f), (float) h.p + up, (off ? 0.80f : 0.70f) * g.in (0.94f, 1.06f), ins);
            if (ins == iTenor) { x.slur = joined && ! off && h.len < 3; if (D > 4.5f) { x.how = mVibrato; x.orn = 0.7f; if (! x.slur && g.chance (0.4f)) x.slide = -1.0f; } } else if (ins == iPiano) put (r, t, D * 0.9f, (float) h.p + up - 12, 0.42f, ins); joined = ! end;
        }
    }

    // ---- solos
    struct Line_ { float at = 0; int dir = 1, left = 0, rest = 3, aim = -1000; bool blue = false; int began = 0; struct M { int8_t e, len; int16_t p; }; M m[24]; int nm = 0, copy = -1; float moved = 0; };
    Line_ line_[3]; int left = 0; float fireNow = 0.5f;
    static bool has (const Chord& c, int p_) { return kScale[c.q] >> (((p_ - c.root) % 12 + 12) % 12) & 1; }
    static bool inChord (const Chord& c, int p_, bool rich) { const int d = ((p_ - c.root) % 12 + 12) % 12; for (int t : kTones[c.q]) if (t == d) return true; if (rich) for (int t : kColour[c.q]) if (t == d) return true; return false; }
    bool blueNote (int p_) const { static constexpr uint16_t blues = 0b010011101001; return blues >> (((p_ - now().home) % 12 + 12) % 12) & 1; }
    /** The next note to land on: in the chord, not far off, and usually the way they were already going. */
    int target (Line_& l, const Chord& c, int lo, int hi)
    {
        auto& g = rng; const int from = (int) l.at; if (from > hi - 4) l.dir = -1; else if (from < lo + 4) l.dir = 1; else if (g.chance (0.20f)) l.dir = -l.dir; const bool rich = g.chance (0.15f + 0.6f * colour); int best = from; float most = -99; for (int q = std::max (lo, from - 9); q <= std::min (hi, from + 9); ++q) { if (l.blue ? ! blueNote (q) : ! inChord (c, q, rich)) continue; const int d = std::abs (q - from); const float s = (d == 0 ? -4.0f : d <= 2 ? 1.6f : d <= 5 ? 2.0f : 0.6f) + ((q - from) * l.dir > 0 ? 2.2f : 0.0f) + g.in (0, 1.8f); if (s > most) { most = s; best = q; } } return best;
    }
    /** What goes between here and there: a step short of it, from this side or the other, or a note of the chord if it's a long way. */
    int between (Line_& l, const Chord& c, int to)
    {
        auto& g = rng; const int from = (int) l.at, s = to >= from ? 1 : -1, d = std::abs (to - from); if (d >= 6 && g.chance (0.65f)) for (int q = from + s * 3; q != to; q += s) if (inChord (c, q, false)) return q; if (d >= 2 && ! g.chance (0.12f + 0.38f * colour)) for (int j = 1; j < 4; ++j) { const int q = to - s * j; if (q != from && (l.blue ? blueNote (q) : has (c, q))) return q; } const int o = to - (g.chance (0.65f) ? 1 : -1); return o == from ? to + (from < to ? 1 : -1) : o;
    }
    void improvise (Person& r, int b)
    {
        auto& g = rng; auto& l = line_[r.id]; const bool sax = r.id == Miriam, bass = r.id == Clyde, slow = feel() == fBallad; const int ins = sax ? iTenor : bass ? iBass : iPiano, lo = sax ? 49 : bass ? 38 : 63, hi = sax ? 76 : bass ? 62 : 91; if (l.at < lo || l.at > hi) l.at = (float) (sax ? 62 : bass ? 50 : 74); const float build = std::min (1.0f, ((float) chorus + (float) b / (float) chart().bars) / (float) std::max (1, choruses)), heat = std::clamp (fireNow * (0.6f + 0.6f * build), 0.0f, 1.0f); const bool alone = stage == sFours;
        auto say = [&] (float e, float len, int p_, float v, bool slur) -> Tone& { auto& x = put (r, when (e), len, (float) p_, v * g.in (0.94f, 1.06f) * (bass ? 1.0f : 0.92f + 0.12f * build), ins); x.slur = slur && sax; l.at = (float) p_; if (l.nm < 24 && l.copy < 0) l.m[l.nm++] = { (int8_t) std::min (120, b * 8 + (int) e - l.began), (int8_t) std::lround (len), (int16_t) p_ }; return x; };
        if (b * 8 < l.began) l.began -= chart().bars * 8; bool joined = false;
        for (int e = 0; e < 8; ++e)
        {
            const int beat = b * 4 + e / 2; const Chord c = chordAt (beat), soon = chordAt (beat + 1); const bool on = e % 2 == 0;
            if (l.rest > 0) { --l.rest; joined = false; continue; }
            if (l.left <= 0)
            {   // a new phrase, or the last one again, moved to fit where the chords have got to
                if (on && g.chance (0.35f)) continue; if (! on && slow && g.chance (0.4f)) continue; l.copy = l.nm >= 4 && l.copy < 0 && g.chance (0.38f) ? 0 : -1; l.began = b * 8 + e; l.moved = (float) g.one ({ -3, -2, 0, 2, 2, 4 }); if (l.copy < 0) { l.nm = 0; l.left = slow ? g.i (4, 11) : g.i (5, 11 + (int) (12 * heat)); } else l.left = 99; l.blue = ! bass && (now().home + 0) >= 0 && g.chance (chart().bars == 12 ? 0.34f : 0.12f); l.aim = -1000; const int mid = (sax ? 60 : bass ? 48 : 74) + (int) (8 * build); if (std::abs (l.at - (float) mid) > 9) l.at += l.at < (float) mid ? 5.0f : -5.0f; joined = false;
            }
            if (l.copy >= 0)
            {
                const int at = b * 8 + e - l.began; if (l.copy >= l.nm || at > l.m[l.nm - 1].e) { l.copy = -1; l.nm = 0; l.left = 0; l.rest = g.i (2, 6 - (int) (3 * heat)); continue; } if (l.m[l.copy].e < at) while (l.copy < l.nm && l.m[l.copy].e < at) ++l.copy; if (l.copy >= l.nm || l.m[l.copy].e > at) continue; const auto m = l.m[l.copy]; int q = m.p + (int) l.moved; if (q > hi) q -= 12; if (q < lo) q += 12; for (int d = 0; d < 5; ++d) { if (on ? inChord (c, q + d, true) : has (c, q + d)) { q += d; break; } if (on ? inChord (c, q - d, true) : has (c, q - d)) { q -= d; break; } }
                auto& x = say ((float) e, (float) std::max<int> (1, m.len), std::clamp (q, lo, hi), on ? 0.66f : 0.78f, joined && on); if (m.len > 5) { x.how = mVibrato; x.orn = 0.8f; } while (l.copy < l.nm && l.m[l.copy].e <= at) ++l.copy; joined = m.len <= 3; continue;
            }
            --l.left; const bool last = l.left <= 0; if (on)
            {
                const int q = l.aim > -1000 ? l.aim : target (l, c, lo, hi); l.aim = -1000;
                if (last) { auto& x = say ((float) e, slow ? g.in (7, 11) : g.in (3.5f, 8), q, 0.72f, joined); x.how = mVibrato; x.orn = sax ? 0.8f : 0; if (sax && ! x.slur && g.chance (0.3f)) x.slide = -1.4f; l.rest = g.i (slow ? 4 : 3, 11 - (int) (6 * heat)); if (alone) l.rest = std::min (l.rest, 4); joined = false; continue; }
                const float x = g.f(), trip = slow ? 0.18f : 0.09f + 0.06f * heat, quick = feel() == fUp || bass ? 0.0f : slow ? 0.22f * heat + 0.08f : 0.16f * heat * heat; if (x < trip) { l.aim = -1000; const int a = q, z = target (l, soon, lo, hi); l.at = (float) a; const int m1 = between (l, c, z); l.at = (float) m1; const int m2 = between (l, c, z); const float t0 = (float) e; auto tri = [&] (float w, int p_, float v, bool s) { const float len = 1.25f; auto& y = put (r, when (t0) + w * 4 / 3, len, (float) std::clamp (p_, lo, hi), v, ins); y.slur = s && sax; }; tri (0, a, 0.70f, joined); tri (1, m1, 0.58f, true); tri (2, m2, 0.62f, true); l.at = (float) m2; l.aim = z; ++e; --l.left; joined = true; continue; }
                if (x < trip + quick) { const int z = target (l, soon, lo, hi), dir = z >= q ? 1 : -1; int a = q; for (int j = 0; j < 4; ++j) { auto& y = put (r, (float) (e * 2 + j) + 0.02f, 0.95f, (float) std::clamp (a, lo, hi), j ? 0.56f : 0.7f, ins); y.slur = sax && (j || joined); do a += dir; while (! has (c, a) && std::abs (a - q) < 14); if (std::abs (a - q) > 9) a = q + dir; } l.at = (float) std::clamp (a, lo, hi); l.aim = z; ++e; --l.left; joined = true; continue; }
                if (x < trip + quick + (slow ? 0.42f : 0.20f - 0.10f * heat)) { say ((float) e, 3.2f, q, 0.68f, joined); ++e; --l.left; joined = false; continue; } say ((float) e, 2.0f + swing * 0.9f, q, 0.66f, joined); joined = true;
            }
            else { l.aim = target (l, soon, lo, hi); const int q = std::clamp (between (l, c, l.aim), lo, hi); const int go_ = l.aim; if (last) { say ((float) e, 0.9f, q, 0.84f, false); l.rest = g.i (2, 10 - (int) (6 * heat)); if (alone) l.rest = std::min (l.rest, 4); l.aim = -1000; joined = false; continue; } auto& x = say ((float) e, 1.9f - swing * 0.6f, q, 0.76f, joined && g.chance (0.35f)); (void) x; l.aim = go_; joined = true; }
        }
        if (r.id == Hollis) for (int b2 : { 0, 1 }) if (g.chance (b2 ? 0.25f : 0.45f)) voice (when (b2 ? 5.0f : g.chance (0.5f) ? 0.0f : 3.0f), 2.5f, chordAt (b * 4 + b2 * 2), 0.38f, 0);
    }

    // ---- the piano behind somebody else
    float hand = 54; int walkTo = -1; float walkAt = 36; int ending = -100;
    void voice (float t, float len, const Chord& c, float v, int spread)
    {
        float best = 99; int w = 0; float at = 0; for (int i = 0; i < 2; ++i) { const float a = near_ (c.root + kVoice[c.q][i][0], hand); const float d = std::abs (a - hand) + std::abs (a - 54) * 0.35f; if (d < best) { best = d; w = i; at = a; } } hand = at; auto& g = rng; const float base = at - (float) kVoice[c.q][w][0]; for (int i = 0; i < 4; ++i) put (p[Hollis], t, len, base + (float) kVoice[c.q][w][i], v * g.in (0.9f, 1.08f) * (i == 3 ? 1.12f : 1.0f), iPiano); if (spread) put (p[Hollis], t, len, base + (float) kVoice[c.q][w][1] + 12, v, iPiano);
    }
    void comp (int b, int who)
    {
        if (who == Hollis) return; auto& g = rng; const float v = (who == Clyde ? 0.36f : 0.52f) + 0.10f * fireNow; auto at = [&] (float e, float len) { const int beat = b * 4 + (int) e / 2 + (e > 6.5f ? 1 : 0); voice (when (e), len, chordAt (beat), v, colour > 0.6f && g.chance (0.3f)); };
        if (feel() == fBallad) { at (0, 7.5f); if (g.chance (0.8f)) at (4, 7); if (g.chance (0.25f)) at (7, 1.5f); return; } if (feel() == fLatin) { if (b % 2 == 0) { at (0, 2.5f); at (3, 2.5f); at (6, 1.5f); } else { if (g.chance (0.6f)) at (1, 1.5f); at (3, 2.5f); at (6, 1.2f); } return; }
        struct Rhythm { int n; float e[3], len[3]; }; static constexpr Rhythm all[9] = { { 2, { 0, 3 }, { 3, 1.4f } }, { 1, { 3 }, { 2 } }, { 2, { 1, 4 }, { 1.2f, 3 } }, { 2, { 3, 7 }, { 1.2f, 1.6f } }, { 1, { 7 }, { 2.5f } }, { 2, { 2, 5 }, { 2, 1.2f } }, { 3, { 0, 3, 6 }, { 1.5f, 1.2f, 1.5f } }, { 1, { 1 }, { 5 } }, { 2, { 0, 5 }, { 5, 1.2f } } };
        if (who == Clyde ? g.chance (0.5f) : g.chance (0.18f - 0.14f * fireNow)) return; const auto& q = all[g.i (0, fireNow > 0.35f ? 8 : 4)]; for (int i = 0; i < q.n; ++i) at (q.e[i], q.len[i] * (feel() == fCool ? 2.0f : 1.0f));
    }

    // ---- the bass
    float root (const Chord& c, float by) const { float a = near_ (c.root, by); if (a < 28) a += 12; if (a > 46) a -= 12; return a; }
    void walkBar (int b, bool melody)
    {
        auto& g = rng; auto& r = p[Clyde]; const Chord c0 = chordAt (b * 4), c2 = chordAt (b * 4 + 2), nx = chordAt (b * 4 + 4); const bool split = c0.root != c2.root; const float v = 0.74f; float a = walkTo >= 0 ? (float) walkTo : root (c0, walkAt), to = root (nx, a + g.in (-4, 4)); if (to == a && ! g.chance (0.4f)) to = a > 38 ? a - 12 >= 28 ? a - 12 : a : a + 12 <= 46 ? a + 12 : a; const float mid = split ? root (c2, a) : 0; const int third = kTones[c0.q][1], fifth = c0.q == qAlt ? 7 : kTones[c0.q][2];
        auto fit = [] (float x) { return x > 48 ? x - 12 : x < 28 ? x + 12 : x; };
        if (feel() == fLatin) { const float f = fit (a + (float) (a > 38 ? fifth - 12 : fifth)); put (r, 0, 5.4f, a, v, iBass); put (r, 6, 1.8f, split ? mid : f, v * 0.85f, iBass); put (r, 8, 5.4f, split ? mid : f, v * 0.95f, iBass); if (g.chance (0.75f)) put (r, 14, 1.8f, split ? fit (mid + 7) : a, v * 0.8f, iBass); walkTo = (int) to; walkAt = to; return; }
        if (feel() == fBallad || (melody && feel() == fSwing && stage == sHead && chorus == 0 && b < 8)) { put (r, 0, 7.2f, a, v, iBass); const float f = split ? mid : fit (a + (float) (g.chance (0.7f) ? fifth : third)); put (r, 8, g.chance (0.4f) ? 5.0f : 7.2f, f, v * 0.92f, iBass); if (g.chance (0.35f)) put (r, when (7), 1.2f, fit (to + (g.chance (0.5f) ? 1.0f : -1.0f)), v * 0.75f, iBass); walkTo = (int) to; walkAt = to; return; }
        float q[4] = { a, 0, 0, 0 }; q[2] = split ? mid : 0; auto step = [&] (float from, const Chord& c, int dir) { for (int d = 1; d < 5; ++d) if (has (c, (int) from + dir * d)) return from + (float) (dir * d); return from + (float) dir; }; const int dir = to > a ? 1 : to < a ? -1 : g.chance (0.5f) ? 1 : -1; const float lead_ = g.chance (0.62f) ? to + (g.chance (0.55f) ? -1.0f : 1.0f) : g.chance (0.5f) ? fit (to + 7) : step (to, nx, -dir); q[3] = lead_;
        if (split) { q[1] = g.chance (0.5f) ? mid + (g.chance (0.5f) ? 1.0f : -1.0f) : fit (a + (float) (g.chance (0.5f) ? third : fifth)); } else { const float x = g.f(); if (x < 0.36f) { q[1] = step (a, c0, dir); q[2] = step (q[1], c0, dir); } else if (x < 0.66f) { q[1] = fit (a + (float) third); q[2] = fit (a + (float) fifth); } else if (x < 0.82f) { q[1] = a; q[2] = fit (a + (float) fifth); } else { q[1] = fit (a + (float) fifth); q[2] = a > 36 ? a - 12 >= 28 ? a - 12 : a : a + 12; } }
        for (int i = 0; i < 4; ++i) { if (q[i] == q[3] && i == 2 && ! split) q[i] = step (q[i], c0, -dir); put (r, (float) (i * 4) + g.in (0, 0.05f), 3.75f, fit (q[i]), v * (i % 2 ? 1.05f : 0.95f) * g.in (0.95f, 1.05f), iBass); } if (g.chance (0.06f + 0.12f * fireNow)) { const int i = g.i (0, 3); put (r, when ((float) (i * 2 + 1)), 0.8f, fit (q[i]), v * 0.5f, iBass); } walkTo = (int) to; walkAt = to;
    }

    // ---- the drums
    void hit (Events& out, int s, float v, float off = 0, float orn = 0, float dull = 0) { Event e; e.step = n; e.off = std::clamp (off, 0.0f, 1.0f); e.who = Dot; e.ins = iKit; e.note = (uint8_t) s; e.vel = (uint8_t) std::clamp ((int) std::lround (v * loudNow * 127), 1, 127); e.len = 1; e.orn = orn; e.dull = dull; out.add (e); } float loudNow = 1;
    void drums (const Rules&, Events& out, float hush)
    {
        auto& g = rng; const bool sulks = p[Dot].act == aSulk; if (! able (Dot) && ! sulks) return; loudNow = hush * (sulks ? 0.5f : 1.0f); if (! playing()) { const int s = n - ending; if (s >= 0 && s < 14 && able (Dot)) { if (s == 0) { hit (out, kCrash, 0.62f); hit (out, kKick, 0.7f); } else if (s % 2 == 0) hit (out, kRide, 0.30f - 0.015f * (float) s, 0, 0, 0.8f); } return; }
        const int at = n - startAt, s = at & 15, b = at >> 4, who = lead(), bars = chart().bars; const float w = std::min (1.0f, swing), fire = std::clamp (fireNow + p[Dot].extra * 0.4f, 0.0f, 1.0f); if (at < 0) return; const bool quarter = s % 4 == 0, off = s % 4 == 2; if (who == Dot && able (Dot)) { alone (out, s, b, fire); return; }
        if (s == 0 && b == 0 && at == 0 && stage != sHead && g.chance (0.35f + 0.5f * fire)) { hit (out, kCrash, 0.42f + 0.2f * fire); hit (out, kKick, 0.6f); } const bool turnRound = b % 8 == 7 || b == bars - 1, filling = turnRound && s >= 8 && fillBar (b, fire);
        if (feel() == fBallad) { if (s == 0 || s == 8) hit (out, kBrush, 0.62f, 0, 0.9f); if (s == 4 || s == 12) { hit (out, kHatFoot, 0.36f); hit (out, kBrush, 0.50f, 0, 0.1f); } if (off && s != 2 && g.chance (0.22f)) hit (out, kBrush, 0.34f, w, 0); if (s == 0 && g.chance (0.5f)) hit (out, kKick, 0.24f); if (quarter && g.chance (0.35f)) hit (out, kRide, 0.24f, 0, 0, 0.6f); return; }
        if (feel() == fLatin) { if (s % 2 == 0) hit (out, kRide, s % 4 == 0 ? 0.42f : 0.28f, 0, 0, 0.3f); if (s == 4 || s == 12) hit (out, kHatFoot, 0.42f); if (s == 0 || s == 8) hit (out, kKick, 0.44f); if (s == 6 || s == 14) hit (out, kKick, 0.30f); const bool one = b % 2 == 0; if (one ? s == 0 || s == 6 || s == 12 : s == 4 || s == 10) hit (out, kRim, 0.56f); if (filling && s % 2 == 0 && g.chance (0.7f)) hit (out, g.one ({ kHigh, kMid, kLow, kSnare }), 0.4f + 0.3f * fire); return; }
        if (s == 4 || s == 12) hit (out, kHatFoot, 0.46f); if (who == Clyde && stage == sSolo) { if (quarter && g.chance (0.7f)) hit (out, kRide, 0.20f, 0, 0, 0.7f); return; }
        const bool spare = feel() == fCool; if (quarter) { hit (out, kRide, (s % 8 == 4 ? 0.52f : 0.44f) * g.in (0.93f, 1.05f)); if (g.chance (0.8f)) hit (out, kKick, 0.17f + 0.05f * fire); } if ((s == 6 || s == 14) && g.chance (spare ? 0.55f : 0.93f)) hit (out, kRide, 0.33f * g.in (0.9f, 1.1f), w, 0, 0.2f); else if ((s == 2 || s == 10) && g.chance (0.05f + 0.10f * fire)) hit (out, kRide, 0.30f, w, 0, 0.3f);
        if (filling) { trip (out, s, 0.35f + 0.55f * fire, 0.42f + 0.3f * fire, 1); return; } if (off && g.chance ((spare ? 0.06f : 0.12f) + 0.26f * fire)) hit (out, kSnare, g.chance (0.25f * fire) ? 0.62f : g.in (0.16f, 0.36f), w); else if (off && g.chance (0.03f + 0.12f * fire)) hit (out, kKick, g.in (0.4f, 0.7f), w); else if (quarter && s && g.chance (0.05f + 0.08f * fire)) hit (out, kSnare, g.in (0.15f, 0.34f)); if (spare && s == 12 && g.chance (0.25f)) hit (out, kRim, 0.42f);
    }
    bool fillBar (int b, float fire) const { return ((b * 37 + tune * 11 + chorus * 53 + startAt / 16 * 7) % 100) < 30 + (int) (55 * fire); }
    /** Triplets round the kit. Three to a beat: on the step, a third of the way into the next, and two thirds into the one after. */
    void trip (Events& out, int s, float how, float v, int kind)
    {
        auto& g = rng; const int q = s % 4; if (q == 3) return; const float off = q == 0 ? 0.0f : q == 1 ? 0.333f : 0.667f; if (! g.chance (how)) return; static constexpr int round_[4] = { kSnare, kHigh, kMid, kLow }; const int drum = kind == 1 ? round_[(s / 4 + (q == 2)) % 4] : g.one ({ kSnare, kSnare, kHigh, kMid, kLow }); hit (out, drum, v * (q == 0 ? 1.0f : 0.78f) * g.in (0.88f, 1.1f), off);
    }
    /** Dot on her own. Each bar has an idea; the second and fourth of each four answer the ones before. */
    void alone (Events& out, int s, int b, float fire)
    {
        auto& g = rng; if (s == 0) { if (b % 2 == 0 || idea < 0) idea = g.i (0, 4); else if (g.chance (0.4f)) idea = (idea + 1) % 5; } const float w = std::min (1.0f, swing), v = 0.56f + 0.24f * fire; if (s == 4 || s == 12) hit (out, kHatFoot, 0.5f); switch (idea)
        {
            case 0: trip (out, s, 0.92f, v, 1); break; case 1: { static constexpr const char* const a[2] = { "S.s.H..sS.s.L...", "S..sH.s.M.s.L.kK" }; const char c = a[b & 1][s]; if (c != '.') hit (out, c == 'S' || c == 's' ? kSnare : c == 'H' ? kHigh : c == 'M' ? kMid : c == 'L' ? kLow : kKick, c < 'a' ? v * 1.1f : v * 0.62f, s % 4 == 2 ? w : 0); break; }
            case 2: if (s % 4 == 0) hit (out, s % 8 ? kSnare : kKick, v); trip (out, s, s % 4 ? 0.8f : 0.0f, v * 0.7f, 0); break; case 3: if (s % 8 < 6) trip (out, s, 0.85f, v, s < 8 ? 0 : 1); else if (s % 8 == 6) { hit (out, kCrash, 0.4f, w); hit (out, kKick, v, w); } break;
            default: if (s < 8 ? s % 2 == 0 : true) hit (out, kSnare, (s % 4 == 0 ? 0.9f : 0.42f) * v * (0.6f + 0.05f * (float) s), s < 8 && s % 4 == 2 ? w : 0); if (s % 4 == 0) hit (out, kKick, 0.3f); break;
        } if (s == 14 && b % 4 == 3) { hit (out, kKick, 0.7f, w); hit (out, kCrash, 0.42f, w); }
    } int idea = -1;

    void echo (Person& r) { if (r.id == Dot) return; r.clear(); const int ins = r.id == Miriam ? iTenor : r.id == Hollis ? iPiano : iBass; const float lo = r.id == Clyde ? 28.0f : r.id == Miriam ? 46.0f : 48.0f, hi = r.id == Clyde ? 55.0f : r.id == Miriam ? 77.0f : 96.0f; for (int i = 0; i < r.nPhrase; ++i) { float q = (float) (r.phrase[i] - shift); while (q > hi) q -= 12; while (q < lo) q += 12; put (r, 1.0f + (float) i * 2 + (i % 2 ? swing : 0), 1.9f, q, 0.8f, ins); } }
    void wild (Person& r, Events& out) { auto& g = rng; if (! g.chance (0.32f)) return; loudNow = 1; if (r.id == Dot) { hit (out, g.one ({ kSnare, kLow, kCrash, kKick }), g.in (0.5f, 0.9f), g.in (0, 0.5f)); return; } Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (74, 112); e.off = g.in (0, 0.5f); e.ins = (uint8_t) (r.id == Miriam ? iTenor : r.id == Hollis ? iPiano : iBass); e.len = g.in (0.6f, 2); e.pitch ((float) (r.id == Clyde ? g.i (30, 52) : r.id == Miriam ? g.i (58, 80) : g.i (48, 84))); e.slide = r.id == Miriam ? g.in (-6, 6) : 0; e.how = r.id == Miriam ? mGamak : mPlain; e.orn = 1.2f; out.add (e); }

    // ---------------------------------------------------------------- the Poetry Room, and the people in it
    bool idleGuest (const Guest& g) const { return g.here() && g.at == rLounge && (g.act == gStand || g.act == gSmoke || g.act == gSnap); }
    void special (const Request& q, const Rules&, Events& out) { if (q.kind == qHark) return; if (q.kind == qPot) { if (! reading()) { poem.again = 0; for (int i = 0; i < kGuests; ++i) if (idleGuest (guest[i])) { toRead (i); return; } for (auto& r : p) if (r.act == aLounge) { recite (10 + r.id); return; } speak (p[door.i (0, 3)], sWhat); } return; } bool any = false; for (auto& g : guest) if (idleGuest (g)) { light (g, out); any = true; } if (! any) speak (p[door.i (0, 3)], sWhat); }
    void light (Guest& g, Events& out) { ++g.had; g.act = gSmoke; g.until = bar() + door.i (4, 9); g.merry = std::min (1.0f, g.merry + 0.12f); noise (out, xMatch, 0.35f, 1); if (door.chance (0.25f)) note (lSmoke, g.name, 0); }
    void toRead (int i) { poem.who = i; poem.line = -1; poem.at = n + 16 * 12; send (guest[i], rLounge, 237, gRead); guest[i].until = bar() + 90; }
    void recite (int who) { poem.who = who; const int was = poem.poem; poem.poem = door.i (0, kPoems - 1); if (poem.poem == was) poem.poem = (was + 1) % kPoems; poem.line = 0; poem.at = n + 10; ++poem.count; note (lPoem, who, poem.poem); }
    void stopPoem (bool finished)
    {
        const int who = poem.who; poem.who = -1; poem.again = bar() + door.i (5, 14); if (who >= 0 && who < 10 && guest[who].here() && (guest[who].act == gRead || guest[who].then == gRead)) { auto& g = guest[who]; greet (g, finished ? hSnap : hCool, 24); g.sayPick = g.sayPick * 2 + (finished ? 1 : 0); g.act = gSnap; g.until = bar() + 2; } if (! finished) return; note (lPoemOver, who, 0); for (auto& g : guest) if (idleGuest (g)) { g.act = gSnap; g.until = bar() + door.i (2, 3); if (door.chance (0.55f)) { greet (g, hSnap, 26); g.sayPick *= 2; } }
    }
    void poetry (Events& out)
    {
        if (! reading()) return; const bool one = poem.who >= 10; const Body& b = one ? static_cast<const Body&> (p[poem.who - 10]) : guest[poem.who]; if (one ? p[poem.who - 10].act != aLounge : ! guest[poem.who].here() || (guest[poem.who].act != gRead && ! (guest[poem.who].act == aWalk && guest[poem.who].then == gRead))) { stopPoem (false); return; } if (b.act == aWalk || poem.line < 0) { if (n > poem.at) stopPoem (false); return; }
        if (one) p[poem.who - 10].until = bar() + 2; else guest[poem.who].until = bar() + 4; if (n < poem.at) return; if (poem.line >= kLines) { stopPoem (true); return; }
        const int pick = poem.poem * 16 + poem.line; noise (out, xPoet, 0.95f, 1, 43.0f + (float) ((poem.who * 5) % 9)); if (poem.line == 0 || poem.line == kLines - 1 || door.chance (0.78f)) { if (one) { auto& r = p[poem.who - 10]; r.say = sPet + 7; r.sayPick = pick; r.sayUntil = n + 27; } else { auto& g = guest[poem.who]; g.say = hRead; g.sayPick = pick; g.sayUntil = n + 27; } } ++poem.line; poem.at = n + (feel() == fBallad ? 24 : 32);
    }
    // ---- a difference of opinion about a cup
    bool fightTalk (int i) { int j = -1; float d = 60; for (int q = 0; q < kGuests; ++q) if (q != i && idleGuest (guest[q]) && std::abs (guest[q].x - guest[i].x) < d) { d = std::abs (guest[q].x - guest[i].x); j = q; } if (j < 0) return false; tiff.a = i; tiff.b = j; const int was = tiff.about; tiff.about = door.i (0, kTiffs - 1); if (tiff.about == was) tiff.about = (was + 1) % kTiffs; tiff.line = 0; tiff.at = n + 4; ++tiff.count; for (int q : { i, j }) { guest[q].act = gTiff; guest[q].until = bar() + 30; } guest[i].dir = guest[j].x > guest[i].x ? 1 : -1; guest[j].dir = -guest[i].dir; note (lTiff, guest[i].name, guest[j].name); return true; }
    void quarrel (Events&) { if (tiff.a < 0) return; auto& a = guest[tiff.a]; auto& b = guest[tiff.b]; const bool gone = ! a.here() || ! b.here() || a.act != gTiff || b.act != gTiff; if (! gone && n < tiff.at) return; if (gone || tiff.line >= 4) { for (auto* g : { &a, &b }) if (g->here() && g->act == gTiff) { g->act = gStand; g->until = bar() + door.i (1, 3); } if (! gone) note (lTiffOver, 0, 0); tiff.a = tiff.b = -1; tiff.again = bar() + door.i (6, 16); return; } auto& g = tiff.line % 2 ? b : a; g.say = hTiff; g.sayPick = door.i (0, 999) * 40 + tiff.about * 4 + tiff.line; g.sayUntil = n + 24; ++tiff.line; tiff.at = n + 24; }
    void guestLife (Guest& g, int i, const Rules&)
    {
        const int b = bar(); auto& d = door; if (g.act == gRead || g.act == gTiff) { g.until = b + 2; if ((g.act == gRead && poem.who != i) || (g.act == gTiff && tiff.a != i && tiff.b != i)) g.act = gStand; return; }
        if (g.at != rLounge) { send (g, rLounge, seat (i), gStand); g.until = b + d.i (3, 5); return; } if (std::abs (g.x - seat (i)) > 4) { send (g, rLounge, seat (i), gStand); g.until = b + d.i (1, 3); return; } if (g.act == gSnap) g.act = gStand; const float x = d.f(); if (g.had > 5 && x < 0.07f) { leave (g); return; }
        if (! reading() && b >= poem.again && x < 0.36f) { toRead (i); return; } if (tiff.a < 0 && b >= tiff.again && x > 0.80f && fightTalk (i)) return; if (x < 0.60f) { g.act = gSmoke; ++g.had; g.until = b + d.i (4, 9); lit = true; if (d.chance (0.2f)) note (lSmoke, g.name, 0); if (! reading() && d.chance (0.45f)) greet (g, hCool, 24), g.sayPick *= 2; return; } if (x < 0.70f) { send (g, rKitchen, 112.0f + 12.0f * (float) (i % 3), gCoffee); g.until = b + d.i (4, 7); if (d.chance (0.4f)) note (lCoffee, g.name, 0); return; }
        if (x < 0.80f) { const int w = d.i (0, 3); send (g, kCast[w].room, (float) kCast[w].homeX + (kRoom[kCast[w].room].side ? -46.0f : 56.0f) + (float) d.i (-6, 6), gListen); g.until = b + d.i (4, 7); return; } g.act = gStand; g.until = b + d.i (2, 4); if (! reading()) { greet (g, hCool, 24); g.sayPick *= 2; }
    }
    void guestArrives (Guest& g, int i) { g.fresh = false; if (g.act == gRead) { g.dir = 1; if (poem.who == i) recite (i); } else if (g.act == gListen) { greet (g, hListen, 24); g.dir = kRoom[g.at].side ? 1 : -1; } else if (g.act == gCoffee) { greet (g, hCoffee, 24); g.dir = i % 2 ? 1 : -1; } else g.dir = -1; }
    bool lit = false;

    // ---------------------------------------------------------------- the birds, who are free
    void petHides() { for (auto& q : bird) if (! q.out && q.then != bGone) flyOut (q); } void petArrives (const Rules&, Events&) {}
    void flyOut (Bird& q) { q.perch = -1; q.go (kSillX, kSillY, bGone); }
    bool taken (int k) const { for (auto& q : bird) if (! q.out && q.perch == k) return true; return false; }
    void flyTo (Bird& q) { auto& g = paws; for (int t = 0; t < 12; ++t) { const int k = g.i (0, kPerches - 1); if (k == q.perch || taken (k)) continue; q.perch = k; q.go (kPerch[k].x, kPerch[k].y, bSit); return; } }
    void prod (const Rules&, Events& out) { bool any = false; for (int i = 0; i < birds; ++i) if (! bird[i].out) { flyOut (bird[i]); any = true; } if (any) { noise (out, xWings, 0.9f, 1); note (lAllOut, 0, 0); } else for (int i = 0; i < birds; ++i) bird[i].until = bar(); remark (0.9f); }
    /** Somebody in the Poetry Room always has something to say about it. */
    void remark (float how) { if (! paws.chance (how)) return; int c[kGuests], m = 0; for (int i = 0; i < kGuests; ++i) if (idleGuest (guest[i]) && n > guest[i].sayUntil) c[m++] = i; if (m) { auto& g = guest[c[paws.i (0, m - 1)]]; g.say = hBirds; g.sayPick = (int) (paws.next() & 0xffff); g.sayUntil = n + 26; return; } for (auto& r : p) if (r.act == aLounge) { yap (r, 0); r.sayUntil = n + 26; return; } }
    void flock (Events& out)
    {
        auto& g = paws; for (int i = 0; i < kBirds; ++i)
        {
            auto& q = bird[i]; if (q.going) { if (q.move (11.0f)) { if (q.act == bGone) { q.out = true; q.until = bar() + g.i (3, 12); if (g.chance (0.3f)) note (lBirdOut, 0, 0); } else { q.act = bSit; q.until = bar() + g.i (3, 10); q.dir = g.chance (0.5f) ? 1 : -1; landed (q, out); } } continue; }
            if (! q.out && q.perch == onCymbal && p[Dot].at == r3 && able (Dot) && n % 16 == 4 && g.chance (0.12f)) { yap (p[Dot], 2); } if (! q.out && n % 8 == i && g.chance (0.05f)) { if (g.chance (0.5f)) q.dir = -q.dir; else noise (out, xBird, 0.26f, (float) g.i (1, 3), (float) g.i (88, 99)); }
        }
    }
    void landed (Bird& q, Events& out) { if (paws.chance (0.35f)) note (lBirdSits, q.perch, 0); if (q.perch == onCymbal) { Event e; e.step = n; e.who = Dot; e.ins = iKit; e.note = kRide; e.vel = 44; e.len = 1; e.dull = 0.4f; out.add (e); } const int who = q.perch == onPiano ? Hollis : q.perch == onBass ? Clyde : q.perch == onPicture ? Miriam : q.perch == onCymbal ? Dot : -1; if (who >= 0 && p[who].at == kCast[who].room && paws.chance (0.5f)) { yap (p[who], who == Clyde && q.perch == onBass ? 1 : 0); p[who].sayUntil = n + 26; } else if (q.perch == onBooks || q.perch == onSill || q.perch == onMike) remark (0.5f); else for (auto& r : p) if (r.at == q.at && (r.act == aKitchen || r.act == aLounge) && paws.chance (0.4f)) { yap (r, 0); r.sayUntil = n + 26; break; } }
    void petLife (const Rules& k, Events& out)
    {
        birds = k.pet == 0 ? 2 : k.pet == 1 ? 4 : 6; guestBar (k); auto& g = paws; const int b = bar(); for (int i = 0; i < kBirds; ++i)
        {
            auto& q = bird[i]; if (q.going) continue; if (i >= birds) { if (! q.out) flyOut (q); continue; } if (b < q.until) continue; if (q.out) { q.out = false; q.x = kSillX; q.y = kSillY; q.perch = -1; flyTo (q); if (! q.going) { q.out = true; q.until = b + 2; continue; } noise (out, xWings, 0.4f, 1); if (g.chance (0.35f)) note (lBirdIn, 0, 0); remark (0.4f); } else if (g.chance (0.45f)) { flyOut (q); noise (out, xWings, 0.35f, 1); remark (0.45f); } else if (g.chance (0.7f)) flyTo (q); else q.until = b + g.i (2, 5);
        }
        if (! reading() && company() == 0 && b >= poem.again) for (auto& r : p) if (r.act == aLounge && door.chance (0.35f)) { r.until = b + 20; recite (10 + r.id); break; }
    }
    void petMusic (const Rules&, Events& out)
    {
        guestStep(); poetry (out); quarrel (out); flock (out); if (lit) { lit = false; noise (out, xMatch, 0.32f, 1); } for (auto& q : guest) if (q.here()) { if (q.act == gSnap && (n + q.seat * 3) % 4 == 0 && door.chance (0.7f)) noise (out, xSnap, door.in (0.25f, 0.5f), 1, (float) door.i (74, 84), door.in (0, 0.9f)); if (q.act == gSmoke && door.chance (0.0012f)) noise (out, xCough, 0.3f, 1, (float) door.i (44, 54)); }
    }
    template <typename B> static void dress (B& b, const House& h) { b.buzz = 0; b.mains = 0; int c = 0; for (auto& g : h.guest) c += g.here() && g.at == rLounge; b.crowd = std::min (1.0f, 0.10f * (float) c) * (h.reading() ? 0.15f : 1.0f); }
};
} // namespace beatnik
