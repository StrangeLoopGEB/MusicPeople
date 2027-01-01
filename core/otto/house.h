// The Otto house: Yusuf (oud), Leyla (nay), Samira (qanun) and Tarek (darbuka and riq), playing the old music of Istanbul, Cairo and Aleppo. And Simsim, a hoopoe.
//
// They play in sets, all in one maqam: somebody improvises alone (a taqsim), then there's a sama'i in ten, some songs with verses and a refrain, and a longa
// to finish. Everyone who has a tune plays the same tune, each in their own way, and fills the gap at the end of a line. The tunes are made up
// as they go along, from the shapes such tunes have: a small figure stepped down the scale, a half close on the maqam's second centre, a full close at home.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/household.h"

namespace otto
{
using namespace acoustic;
enum { Yusuf, Leyla, Samira, Tarek };
inline constexpr Cast kCast[kPeople] = { { "Yusuf", "Oud", "the oud", r0, 92, 0.45f, 0.5f, 1.2f }, { "Leyla", "Nay", "the nay", r1, 300, 0.3f, 0.35f, 1.05f }, { "Samira", "Qanun", "the qanun", r2, 92, 0.35f, 0.4f, 1.3f }, { "Tarek", "Darbuka and riq", "the darbuka", r3, 312, 0.35f, 0.55f, 1.1f } };

/** s: the seven notes going up, in semitones above home; down: going down. Halves and near-halves are real: the third of Rast lies between major and minor. */
struct Maqam { const char* name; const char* mood; float s[7], down[7]; int home /* where it usually sits, in semitones above C, in halves */; int second /* its other centre, as a degree */; int kin /* where its tunes go visiting */; int start; };
inline constexpr int kMaqams = 10;
inline constexpr Maqam kMaqam[kMaqams] = {
    { "Rast", "upright and settled", { 0, 2, 3.55f, 5, 7, 9, 10.55f }, { 0, 2, 3.55f, 5, 7, 9, 10 }, 0, 4, 6, 0 }, { "Bayati", "warm, a little wistful", { 0, 1.45f, 3, 5, 7, 8, 10 }, { 0, 1.45f, 3, 5, 7, 8, 10 }, 4, 3, 0, 3 },
    { "Hijaz", "far off, across the sand", { 0, 1.1f, 3.9f, 5, 7, 8.5f, 10 }, { 0, 1.1f, 3.9f, 5, 7, 8, 10 }, 4, 3, 1, 3 }, { "Nahawand", "romantic", { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, 0, 4, 2, 4 },
    { "Kurd", "simple and sad", { 0, 1, 3, 5, 7, 8, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, 4, 3, 1, 4 }, { "Saba", "grieving", { 0, 1.45f, 3, 4, 7, 8, 10 }, { 0, 1.45f, 3, 4, 7, 8, 10 }, 4, 2, 1, 2 },
    { "Suznak", "Rast with a shadow on it", { 0, 2, 3.55f, 5, 7, 8.1f, 10.9f }, { 0, 2, 3.55f, 5, 7, 8.1f, 10.9f }, 0, 4, 0, 4 }, { "Sikah", "tender", { 0, 1.5f, 3.5f, 5.5f, 7, 8.5f, 10.5f }, { 0, 1.5f, 3.5f, 5.5f, 7, 8.5f, 10.5f }, 7, 2, 8, 2 },
    { "Huzam", "tender, and aching", { 0, 1.5f, 3.5f, 4.6f, 7.4f, 8.5f, 10.5f }, { 0, 1.5f, 3.5f, 4.6f, 7.4f, 8.5f, 10.5f }, 7, 2, 7, 2 }, { "Ajam", "bright, for weddings", { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 11 }, 20, 4, 3, 4 } };

/** An iqa', one letter a sixteenth: D dum, T tek, k ka, . nothing. The group lengths are how the tune is felt. */
struct Iqa { const char* name; int steps; const char* hits; int8_t group[5]; int kind /* 0 songs, 1 sama'i, 2 quick */; };
inline constexpr int kIqas = 9;
inline constexpr Iqa kIqa[kIqas] = { { "Maqsum", 16, "D.T...T.D...T...", { 4, 4, 4, 4, 0 }, 0 }, { "Baladi", 16, "D.D...T.D...T...", { 4, 4, 4, 4, 0 }, 0 }, { "Saidi", 16, "D.T...D.D...T...", { 4, 4, 4, 4, 0 }, 0 }, { "Masmudi", 32, "D...D.......T...D.......T...T...", { 8, 8, 8, 8, 0 }, 0 },
    { "Sama'i thaqil", 20, "D.....T...D.D.T.....", { 6, 4, 4, 6, 0 }, 1 }, { "Aqsaq", 18, "D...T.k.D...T.....", { 4, 4, 4, 6, 0 }, 0 }, { "Dawr hindi", 14, "D.T.T.D...T...", { 6, 4, 4, 0, 0 }, 0 }, { "Malfuf", 8, "D..T..T.", { 4, 4, 0, 0, 0 }, 2 }, { "Ayyub", 8, "D..kD.T.", { 4, 4, 0, 0, 0 }, 2 } };

enum Part { oTaqsim, oSamai, oSong, oLonga, oOver };
enum Trick { bPerch, bPegs, bFeather, bSeeds, bWalk, bSing, bMirror, bNap, bOut, bFig, bCall, bCoffee, kTricks };
struct Note { int16_t at, len; int8_t deg; };
struct Line { Note t[44]; int n = 0; };           // one line of a tune
enum { vVerse, vHigh, vRefrain, vAway /* in another maqam */, kLines };

class House : public Household<House>
{
public:
    static constexpr uint32_t kRecorded = 1u << pOtto;      // the recordings it plays
    int maqam = 0, iqa = 0, part = oTaqsim, since = 0, until = 8, sam = 0, laps = 0, nth = 0 /* where in the set */, place = 0 /* in the running order of the tune */, len = 32 /* of a line, in steps */, lineAt = 0, cur = vRefrain, lead = Yusuf, keyRule = -1, turns = 0, claim = 0, breaks = 0; char order_[16] = {}; Line line[kLines]; int8_t theme[8] = {}; int nTheme = 0; float high = 0; bool half = false /* home is a quarter tone flat of the note it's named for */; int8_t heard[6] = {}; int nHeard = 0;

    static const Cast* cast() { return kCast; } static bool carries (int i) { return i < Tarek; } static bool solos (int) { return true; }
    const Maqam& scale() const { return kMaqam[metric() && cur == vAway ? kMaqam[maqam].kin : maqam]; } const Iqa& beat() const { return kIqa[iqa]; } bool metric() const { return part == oSamai || part == oSong || part == oLonga; } int beatNow() const { return metric() ? std::max (0, n - 1 - sam) % beat().steps : -1; }
    float push() const { static constexpr float to[] = { 0.95f, 0.92f, 1, 1.12f, 1 }; return to[part] * (part == oSong && nth > 3 ? 1.08f : 1.0f); }
    float baseNote() const { const int t = tonic > 7 ? tonic - 12 : tonic; return 48.0f + (float) t - (half ? 0.5f : 0.0f); }
    float pitch (int deg, bool up) const { int o = 0; while (deg < 0) { deg += 7; --o; } while (deg > 6) { deg -= 7; ++o; } const auto& m = scale(); return (up ? m.s[deg] : m.down[deg]) + 12.0f * (float) o; }

    // ---------------------------------------------------------------- the shape of a set
    void begin (const Rules& k) { start (k); }
    void start (const Rules& k)
    {
        auto& g = rng; if (keyRule != k.key) { keyRule = k.key; wantKey = -1; } const int was = maqam; if (k.piece > 0) maqam = std::clamp (k.piece - 1, 0, kMaqams - 1); else { int w = g.i (0, kMaqams - 1); const int f = mem.fav[g.i (0, 2)]; if (f >= 0 && g.chance (0.3f)) w = f % kMaqams; if (w == was && bar() > 0) w = (w + g.i (1, kMaqams - 1)) % kMaqams; maqam = w; } mem.fav[g.i (0, 2)] = maqam;
        half = false; if (wantKey >= 0) tonic = wantKey; else if (k.key < 12) tonic = std::clamp (k.key, 0, 11); else { const int h = kMaqam[maqam].home; tonic = (h + 1) / 2; half = h & 1; } nth = 0; high = 0; for (auto& r : p) { r.clear(); r.last = 0; r.nextAt = n + 4; } note (dPiece, maqam, 0); enter (k.form == 1 ? oSong : oTaqsim, k);
    }
    void enter (int what, const Rules& k)
    {
        auto& g = rng; const float slow = k.patience / 100; part = what; since = bar(); laps = 0; place = 0; ++nth; breaks = 0; for (auto& r : p) r.clear(); cur = vRefrain;
        if (what == oTaqsim) { until = since + 5 + (int) std::lround (15 * slow) + g.i (0, 3); int from[3], c = 0; for (int i = 0; i < 3; ++i) if (able (i)) from[c++] = i; if (turns == 0 || ! able (lead)) lead = c ? from[g.i (0, c - 1)] : 0; turns = 0; p[lead].nextAt = n + 4; p[lead].last = 0; note (dSolo, lead, 0); return; }
        if (what == oOver) { until = since + 2; for (auto& r : p) if (r.act != aArgue && r.act != aWalk && g.chance (0.6f)) speak (r, sBravo, 22); return; }
        const int kind = what == oSamai ? 1 : what == oLonga ? 2 : 0; if (k.beat > 0) iqa = std::clamp (k.beat - 1, 0, kIqas - 1); else if (kind == 1) iqa = 4; else if (kind == 2) iqa = g.i (7, 8); else iqa = g.one ({ 0, 0, 0, 1, 1, 2, 3, 5, 6 }); note (dStage, what, iqa); compose(); sam = lineAt = n;
        // the running order. R refrain, V verse, H the high part, A away in another maqam, S somebody alone over the rhythm, D the drum alone
        const char* o = what == oSamai ? "VRHRAR" : what == oLonga ? "RVRHRDRR" : g.one ({ 0, 1 }) ? "RVVRHVRSRVVR" : "RVVHRSRAVRR"; if (what == oSamai && slow > 0.6f) o = "VRHRARSRVR"; if (slow < 0.25f && what == oSong) o = "RVVRHVR"; int c = 0; for (; o[c] && c < 15; ++c) order_[c] = o[c]; order_[c] = 0; round (k);
    }
    void next (const Rules& k)
    {
        auto& g = rng; if (part == oOver) { start (k); return; } if (k.form == 2) { if (part == oTaqsim && nth < 4) { enter (oTaqsim, k); return; } enter (oOver, k); return; }
        if (part == oTaqsim) enter (nth <= 1 && k.form == 0 && g.chance (0.65f) ? oSamai : oSong, k); else if (part == oSamai) enter (g.chance (0.3f) ? oTaqsim : oSong, k); else if (part == oSong) { if (nth < 4 || g.chance (0.35f - 0.1f * (float) std::max (0, nth - 4))) enter (k.form == 0 && nth < 5 && g.chance (0.3f) ? oTaqsim : oSong, k); else enter (oLonga, k); } else enter (oOver, k);
    }
    void decide (int kind) { claim = kind == qEnd ? 1 : 2; } void hurry (bool on) { if (on && part == oTaqsim) until = std::max (bar() + 1, until - 4); }
    void solo (Person& r) { note (dSolo, r.id, 0); if (r.id == Tarek) { breaks = 1; return; } lead = r.id; turns = 1; r.nextAt = n; if (metric()) breaks = 2; } void settleIn (Person& r) { r.last = 0; }
    bool mayLeave (int i) const { return ! (part == oTaqsim && i == lead); }

    void music (const Rules& k, Events& out)
    {
        ornNow = k.orn / 55; loose = k.loose / 100; const bool edge = metric() && n > lineAt && n - lineAt >= len; if (claim && (! metric() || edge)) { const int c = claim; claim = 0; if (c == 1 && part != oOver) enter (oOver, k); else if (c == 2) start (k); }
        else if (! metric()) { if ((n & 15) == 0 && bar() >= until) next (k); }
        else if (edge) { lineAt = n; ++laps; if (breaks) { /* not part of the order */ } else ++place; if (order_[place] == 0) next (k); else round (k); }
        if (part == oTaqsim) taqsim (k, out); if (metric()) drums (k, out); const float b = baseNote(); queue (p[Yusuf], b, out); queue (p[Leyla], b + 12, out); queue (p[Samira], b + 12, out);
    }

    // ---------------------------------------------------------------- making up a tune
    /** Fills a group of sixteenths with notes. */
    static int rhythm (int g, int pick, int8_t* o)
    {
        static constexpr int8_t four[7][5] = { { 2, 2, 0 }, { 4, 0 }, { 1, 1, 2, 0 }, { 2, 1, 1, 0 }, { 3, 1, 0 }, { 2, 2, 0 }, { 1, 1, 1, 1, 0 } }, six[6][5] = { { 4, 2, 0 }, { 2, 2, 2, 0 }, { 3, 1, 2, 0 }, { 2, 4, 0 }, { 2, 1, 1, 2, 0 }, { 6, 0 } }, eight[6][6] = { { 4, 4, 0 }, { 6, 2, 0 }, { 2, 2, 4, 0 }, { 4, 2, 2, 0 }, { 3, 1, 4, 0 }, { 2, 2, 2, 2, 0 } };
        const int8_t* s = g == 4 ? four[pick % 7] : g == 6 ? six[pick % 6] : eight[pick % 6]; int c = 0; while (s[c]) { o[c] = s[c]; ++c; } return c;
    }
    /** One line: a figure said on one step of the scale, then on the next one down (or up), and a close at the end. */
    void write (Line& l, int from, int to, int peak, const int8_t (*fig)[4], const int* pick, int cycles)
    {
        auto& g = rng; const auto& q = beat(); l.n = 0; int groups = 0; while (groups < 5 && q.group[groups]) ++groups; const int all = groups * cycles; int at = 0, i = 0; const int rise = std::max (1, all / 3);
        for (int c = 0; c < cycles; ++c) for (int j = 0; j < groups; ++j, ++i)
        {
            const float u = (float) i / (float) std::max (1, all - 1), base = i <= rise ? (float) from + (float) (peak - from) * (float) i / (float) rise : (float) peak + (float) (to - peak) * (u - (float) rise / (float) all) / (1 - (float) rise / (float) all); int deg = (int) std::lround (base);
            int8_t d[6]; const bool close = i == all - 1; int m = rhythm (q.group[j], pick[j], d); if (close) { m = 0; if (q.group[j] >= 6 && g.chance (0.5f)) { d[m++] = 2; d[m++] = (int8_t) (q.group[j] - 2); } else d[m++] = q.group[j]; }
            for (int x = 0; x < m && l.n < 44; ++x) { int e = deg + (close ? (x == m - 1 ? 0 : 1) : fig[(c + j) & 1][x & 3]); if (close) e = to + (x == m - 1 ? 0 : 1); if (l.n > 0 && std::abs (e - l.t[l.n - 1].deg) > 4) e = l.t[l.n - 1].deg + (e > l.t[l.n - 1].deg ? 2 : -2); l.t[l.n++] = { (int16_t) at, d[x], (int8_t) std::clamp (e, -4, 11) }; at += d[x]; }
        }
    }
    void compose()
    {
        auto& g = rng; const auto& m = kMaqam[maqam]; const auto& q = beat(); const int cycles = q.steps <= 8 ? 4 : q.steps >= 32 ? 1 : 2; len = q.steps * cycles; int pick[5], other[5]; const int lively = q.kind == 2 ? 6 : 0; for (int j = 0; j < 5; ++j) { pick[j] = lively && g.chance (0.5f) ? g.one ({ 0, 2, 3, 6 }) : g.i (0, 5); other[j] = g.chance (0.6f) ? pick[j] : g.i (0, 5); }
        static constexpr int8_t shape[8][4] = { { 0, 1, 0, -1 }, { 0, -1, -2, -1 }, { 0, 1, 2, 1 }, { 1, 0, -1, 0 }, { 0, 0, 1, 0 }, { 2, 1, 0, -1 }, { 0, -1, 0, 1 }, { 1, 2, 1, 0 } }; int8_t fig[2][4]; for (auto& f : fig) std::memcpy (f, shape[g.i (0, 7)], 4); int8_t more[2][4]; for (auto& f : more) std::memcpy (f, shape[g.i (0, 7)], 4); const int s = m.second;
        write (line[vRefrain], s, 0, s + g.i (1, 3), more, other, cycles); write (line[vVerse], g.one ({ 0, 0, m.start }), g.chance (0.4f) ? s : 0, s + g.i (0, 1), fig, pick, cycles); write (line[vHigh], s + 1, s, 7 + g.i (0, 1), fig, pick, cycles); write (line[vAway], s + 1, 0, 5 + g.i (0, 2), more, pick, cycles);
        if (nTheme) { auto& l = line[vRefrain]; for (int i = 0; i < std::min (nTheme, l.n - 2); ++i) l.t[i].deg = theme[i]; nTheme = 0; }
    }
    /** The next line of it: who plays the tune, who answers. */
    void round (const Rules& k)
    {
        auto& g = rng; for (int i = 0; i < 3; ++i) { p[i].clear(); p[i].last = 0; } if (place == 0 || order_[place] == 'S') { int from[3], c = 0; for (int i = 0; i < 3; ++i) if (able (i)) from[c++] = i; if (c && (turns == 0 || ! able (lead))) lead = from[g.i (0, c - 1)]; turns = 0; }
        char what = order_[place]; if (breaks == 1) what = 'D'; else if (breaks == 2) what = 'S'; breaks = 0; if (what == 'D' && ! able (Tarek)) what = 'R'; now_ = what;
        cur = what == 'V' ? vVerse : what == 'H' ? vHigh : what == 'A' ? vAway : vRefrain; if (what == 'D') return; const Line& l = line[cur]; int singer = lead; if (what == 'V' && laps % 2 && able ((lead + 1) % 3)) singer = (lead + 1) % 3; if (! able (singer)) for (int i = 0; i < 3; ++i) if (able (i)) singer = i;
        if (what == 'S') { if (able (singer)) alone (p[singer], k); for (int i = 0; i < 3; ++i) if (i != singer && able (i)) under (p[i]); return; }
        for (int i = 0; i < 3; ++i) if (able (i)) { if (what == 'R' || what == 'A' || i == singer) tune (p[i], l, i == singer ? 0.8f : 0.62f); else { if (i == Yusuf && g.chance (0.6f)) under (p[i]); answer (p[i], l); } }
    }
    static void put_ (Person& r, float at, float len_, float pitch_, float v, int ins) { Tone t; t.at = (int32_t) std::floor (at); t.off = at - (float) t.at; t.len = len_; t.p = pitch_; t.v = v; t.ins = (uint8_t) ins; r.push (t); }
    static int instrument (int i) { return i == Yusuf ? iOud : i == Leyla ? iNay : iQanun; }
    /** The same notes, as each of them would play them. */
    void tune (Person& r, const Line& l, float v)
    {
        auto& g = rng; const int ins = instrument (r.id); const bool singing = v > 0.7f; for (int i = 0; i < l.n; ++i)
        {
            const auto& a = l.t[i]; const bool up = i + 1 < l.n && l.t[i + 1].deg > a.deg; const float q = pitch (a.deg, up), lag = i && r.id != Samira ? loose * (r.id == Leyla ? g.in (0, 0.3f) : g.in (0, 0.16f)) : 0.0f, at = (float) (lineAt + a.at) + lag, w = v * (a.at == 0 ? 1.15f : a.at % 8 == 0 ? 1.05f : 0.92f) * g.in (0.94f, 1.06f), D = a.len; const int step = i ? a.deg - l.t[i - 1].deg : 0; if (! singing && i && a.len <= 1 && g.chance (0.4f * loose)) continue;      // not everyone plays every note
            if (std::abs (step) >= 2 && D >= 2 && lag < 0.5f && r.id != Leyla && g.chance (0.35f * loose)) put_ (r, at - 0.5f, 0.5f, pitch (a.deg + (step > 0 ? -1 : 1), step > 0), w * 0.55f, ins);
            if (r.id == Leyla) { put_ (r, at, D * 1.02f, q, w, ins); auto& t = r.q[r.nq - 1]; t.slur = i && std::abs (step) <= 2 && step && g.chance (0.6f); if (! t.slur && g.chance (0.4f)) t.slide = -g.in (0.5f, 1.4f); if (D >= 3) { t.how = mVibrato; t.orn = 0.9f * ornNow; } else if (D == 2 && g.chance (0.18f * ornNow)) { t.how = mTrill; t.orn = pitch (a.deg + 1, true) - q; } continue; }
            if (r.id == Yusuf)
            {   // down, up, down: long notes are struck again to keep them going
                const float o = q >= 9 ? -12.0f : 0.0f; if (D >= 4) { put_ (r, at, 2, q + o, w, ins); if (g.chance (0.4f)) r.q[r.nq - 1].slide = -1; const bool roll = g.chance (0.35f * ornNow); if (roll) for (float x = 2; x < D - 0.1f; x += 0.5f) put_ (r, at + x, 0.5f, q + o, w * (0.5f + 0.2f * x / D), ins); else { put_ (r, at + 2, 1, q + o - 12, w * 0.6f, ins); put_ (r, at + 3, D - 3, q + o, w * 0.66f, ins); } } else { put_ (r, at, D, q + o, w, ins); if (D == 2 && g.chance (0.3f)) { r.q[r.nq - 1].len = 1; put_ (r, at + 1, 1, q + o, w * 0.62f, ins); } else if (i && std::abs (step) == 1 && D == 1 && g.chance (0.3f)) r.q[r.nq - 1].slur = true; } continue;
            }
            // the qanun: octaves, and nothing left to die away
            put_ (r, at, D, q, w * 0.95f, ins); if (D >= 2 && g.chance (0.55f)) put_ (r, at, D, q - 12, w * 0.55f, ins); if (D >= 4) { const float gap = g.chance (0.5f * ornNow) ? 0.5f : 1; for (float x = gap; x < D - 0.1f; x += gap) put_ (r, at + x, gap * 1.5f, q - (std::lround (x / gap) & 1 ? 12.0f : 0.0f), w * 0.5f, ins); } else if (D == 2 && g.chance (0.3f * ornNow)) { const float n1 = pitch (a.deg + 1, true); put_ (r, at + 1, 0.5f, n1, w * 0.55f, ins); put_ (r, at + 1.5f, 0.5f, q, w * 0.5f, ins); }
        }
        sort (r);
    }
    /** While the last note of a line is held, whoever hasn't got the tune runs down (or up) to where the next line starts. */
    void answer (Person& r, const Line& l)
    {
        auto& g = rng; if (l.n < 3 || ! g.chance (r.id == Samira ? 0.9f : 0.55f)) return; for (int i = 1; i < l.n; ++i)
        {
            const auto& a = l.t[i]; if (a.len < 4 || (i < l.n - 1 && ! g.chance (0.4f))) continue; const float grid = r.id == Samira && g.chance (0.5f) ? 0.5f : 1; const int m = std::min (8, (int) ((float) (a.len - 1) / grid)), dir = g.chance (0.65f) ? -1 : 1, to = i == l.n - 1 ? l.t[0].deg : a.deg; for (int j = 0; j < m; ++j) { const int d = std::clamp (to - dir * (m - j), -4, 12); put_ (r, (float) (lineAt + a.at + 1) + (float) j * grid, grid, pitch (d, dir > 0), 0.5f + 0.02f * (float) j, instrument (r.id)); }
        }
        sort (r);
    }
    /** The home note and its fifth, on the drum's strong beats. */
    void under (Person& r)
    {
        const auto& q = beat(); const bool oud = r.id == Yusuf; if (r.id == Leyla) { if (rng.chance (0.5f)) { put_ (r, (float) lineAt, (float) len * 0.9f, 0, 0.3f, iNay); r.q[0].how = mVibrato; r.q[0].orn = 0.4f; } return; }
        for (int s = 0; s < len; ++s) { const char c = q.hits[s % q.steps]; if (c == 'D') put_ (r, (float) (lineAt + s), 2, oud ? -12 : 0, 0.5f, instrument (r.id)); else if (c == 'T') put_ (r, (float) (lineAt + s), 1, oud ? 0 : pitch (kMaqam[maqam].second, false), 0.36f, instrument (r.id)); }
    }
    /** Improvising over the rhythm. */
    void alone (Person& r, const Rules& k)
    {
        auto& g = rng; const float bold = k.fire / 100; int d = g.one ({ 0, kMaqam[maqam].second, 7 }), dir = d > 4 ? -1 : 1; const int ins = instrument (r.id); float t = 0; while (t < (float) len - 4)
        {
            const float grid = g.chance (0.3f + 0.4f * bold) ? 1 : 2; const int m = g.i (3, 7), pattern = g.i (0, 2); for (int j = 0; j < m && t < (float) len - 4; ++j) { put_ (r, (float) lineAt + t, grid, pitch (d, dir > 0), (j == 0 ? 0.84f : 0.68f), ins); if (r.id == Leyla && j) r.q[r.nq - 1].slur = true; d += pattern == 0 ? dir : pattern == 1 ? (j % 3 == 2 ? -dir : dir) : (j & 1 ? -2 * dir : 3 * dir); d = std::clamp (d, -3, 11); t += grid; } if (d > 8) dir = -1; else if (d < 0) dir = 1; else if (g.chance (0.4f)) dir = -dir;
            const float hold = (float) g.one ({ 2, 3, 4 }); if (t + hold < (float) len - 3) { put_ (r, (float) lineAt + t, hold, pitch (d, false), 0.8f, ins); r.q[r.nq - 1].how = mVibrato; r.q[r.nq - 1].orn = 0.7f; t += hold; }
        }
        put_ (r, (float) lineAt + t, (float) len - t, 0, 0.86f, ins); r.q[r.nq - 1].how = mVibrato; r.q[r.nq - 1].orn = 0.6f; if (r.nq > Person::kQueue - 1) r.nq = Person::kQueue - 1; sort (r);
    }
    static void sort (Person& r) { if (! r.nq) return; const int z = r.q[0].at; auto key = [z] (const Tone& t) { return (float) (t.at - z) + t.off; }; for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; const float a = key (x); int j = i; while (j > 0 && key (r.q[j - 1]) > a + 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }

    // ---------------------------------------------------------------- the taqsim
    void taqsim (const Rules& k, Events&)
    {   // starts low and near home, visits the second centre, goes up to the octave, perhaps next door, and comes down
        if (! able (lead)) { for (int i = 0; i < 3; ++i) if (able (i)) { lead = i; break; } if (! able (lead)) return; } auto& g = rng; auto& r = p[lead]; const float u = std::clamp ((float) (bar() - since) / (float) std::max (1, until - since), 0.0f, 1.0f); const auto& m = kMaqam[maqam];
        if (n % 32 == 8) for (int i = 0; i < 3; ++i) if (i != lead && able (i) && p[i].idle() && g.chance (i == Leyla ? 0.3f : 0.55f)) { auto& q = p[i]; q.clear(); if (i == Leyla) { put_ (q, (float) n, 22, 0, 0.26f, iNay); } else { put_ (q, (float) n, 12, -12, 0.34f, instrument (i)); if (g.chance (0.5f)) put_ (q, (float) n + 6, 8, 0, 0.26f, instrument (i)); } }
        if (n < r.nextAt || ! r.idle()) return; r.clear(); const int ins = instrument (lead), top = u < 0.3f ? m.second + 1 : u < 0.55f ? m.second + 3 : u < 0.85f ? 9 : 5, rest = u > 0.85f ? 0 : u < 0.2f ? 0 : g.one ({ m.second, m.second, 0, u > 0.5f ? 7 : m.second }); int d = std::clamp ((int) r.last, -3, 10), c = 0; int8_t o[16]; if (nTheme) { for (; c < nTheme; ++c) o[c] = theme[c]; nTheme = 0; }
        else { const int go = g.i (std::min (d, top), top); int dir = go >= d ? 1 : -1; while (c < 9 && d != go) { o[c++] = (int8_t) d; d += dir; if (g.chance (0.2f) && c < 9) o[c++] = (int8_t) (d + dir); } dir = rest >= d ? 1 : -1; const bool seq = g.chance (0.5f); while (c < 14 && d != rest) { o[c++] = (int8_t) d; if (seq && c < 14) o[c++] = (int8_t) (d + 1); d += dir; } o[c++] = (int8_t) rest; }
        float t = (float) n + g.in (0, 0.8f); const float quick = 1.1f - 0.35f * u - 0.3f * k.fire / 100; for (int i = 0; i < c; ++i)
        {
            const bool last = i == c - 1; const float D = std::max (0.45f, (last ? g.in (6, 13) : i == 0 ? g.in (3, 6) : g.chance (0.15f) ? g.in (3, 5) : g.in (0.7f, 1.5f)) * quick), q = pitch (o[i], i + 1 < c && o[i + 1] > o[i]); const float v = (last ? 0.76f : 0.62f) * g.in (0.88f, 1.1f);
            if (lead == Leyla) { put_ (r, t, D * 1.02f, q, v, ins); auto& x = r.q[r.nq - 1]; x.slur = i && g.chance (0.75f); if (i == 0) x.slide = -2; if (D > 2.5f) { x.how = mVibrato; x.orn = ornNow; } }
            else { const float low = lead == Yusuf && q > 14 ? -12.0f : 0.0f; if (D > 3.5f && ornNow > 0.3f) { const float z = lead == Samira ? 0.5f : 0.55f, stop = last ? D * 0.62f : D - 0.3f; int j = 0; for (float x = 0; x < stop && r.nq < Person::kQueue - 4; x += z, ++j) put_ (r, t + x, x + z >= stop ? D - x : z * 1.4f, q + low - (lead == Samira && (j & 1) ? 12.0f : 0.0f), v * (j == 0 ? 1.1f : 0.5f + 0.35f * std::abs (x / stop - 0.4f)), ins); if (last && lead == Yusuf) put_ (r, t + D * 0.7f, D, -12, v * 0.6f, ins); } else { put_ (r, t, D, q + low, v, ins); auto& x = r.q[r.nq - 1]; if (lead == Yusuf) { x.slur = i && std::abs (o[i] - o[i - 1]) == 1 && g.chance (0.3f); if (! x.slur && g.chance (0.2f)) x.slide = -1; } if (D > 2) { x.how = mVibrato; x.orn = 0.5f * ornNow; } } } t += D;
        }
        nHeard = std::min (c, 6); for (int i = 0; i < nHeard; ++i) heard[i] = o[c - nHeard + i]; r.last = o[c - 1]; sort (r); r.nextAt = (int) t + g.i (3, 9);
    }
    void echo (Person& r)
    {
        nTheme = 0; for (int i = 0; i < r.nPhrase && nTheme < 8; ++i) { float q = (float) ((r.phrase[i] - tonic) % 12); if (q < 0) q += 12; int best = 0; for (int d = 0; d < 7; ++d) if (std::abs (kMaqam[maqam].s[d] - q) < std::abs (kMaqam[maqam].s[best] - q)) best = d; theme[nTheme++] = (int8_t) (best + (r.phrase[i] - r.phrase[0] > 11 ? 7 : 0)); }
        if (metric()) { auto& l = line[vRefrain]; for (int i = 0; i < std::min (nTheme, l.n - 2); ++i) l.t[i].deg = theme[i]; nTheme = 0; } else if (carries (r.id)) { lead = r.id; r.clear(); r.nextAt = n; }
    }

    // ---------------------------------------------------------------- the drums
    void hit (Events& out, int ins, int s, float v, float off = 0) { Event e; e.step = n; e.off = off; e.who = Tarek; e.ins = (uint8_t) ins; e.note = (uint8_t) s; e.vel = (uint8_t) std::clamp ((int) std::lround (v * 127), 1, 127); e.len = 1; out.add (e); }
    void drums (const Rules& k, Events& out)
    {
        if (! able (Tarek)) return; auto& g = rng; const auto& q = beat(); const int s = (n - lineAt) % q.steps, left = len - (n - lineAt); const char c = q.hits[s]; const bool riq = part == oSamai || (part == oSong && nth % 2 == 0), alone_ = now_ == 'D', big = now_ == 'R' || now_ == 'A' || part == oLonga; const float fire = k.fire / 100 + p[Tarek].extra * 0.4f, v = (big ? 0.78f : 0.62f) * (0.88f + 0.24f * fire); const int ins = riq ? iRiq : iDarbuka;
        if (alone_)
        {
            if (c == 'D') hit (out, iDarbuka, dDum, 0.95f); else if (c == 'T') hit (out, iDarbuka, g.chance (0.3f) ? dSlap : dTek, 0.92f); else hit (out, iDarbuka, n & 1 ? dKa : dTek, g.in (0.3f, 0.6f)); if (g.chance (0.25f + 0.5f * fire)) hit (out, iDarbuka, dKa, g.in (0.25f, 0.5f), 0.5f); return;
        }
        if (left <= 4 && big == false && g.chance (0.5f + 0.4f * fire)) { hit (out, ins, left & 1 ? dKa : dTek, 0.45f + 0.09f * (float) (4 - left)); if (left <= 2) hit (out, ins, dKa, 0.5f, 0.5f); return; }
        if (c == 'D') { hit (out, ins, dDum, v * (s == 0 ? 1.15f : 1.0f)); if (big && ! riq) hit (out, iRiq, dDum, v * 0.4f); } else if (c == 'T') hit (out, ins, dTek, v * 0.95f); else if (c == 'k') hit (out, ins, dKa, v * 0.7f);
        else { const float busy = part == oLonga ? 0.55f : big ? 0.42f : 0.22f; if (s % 2 == 0 ? g.chance (busy + 0.25f * fire) : g.chance (busy * (0.25f + 0.7f * fire))) hit (out, ins, s % 4 == 3 ? dKa : riq ? dJingle : dKa, v * (s % 2 ? 0.4f : 0.5f)); }
        if (! riq && big && s % 4 == 2 && g.chance (0.6f)) hit (out, iRiq, dJingle, v * 0.36f);
    }
    void wild (Person& r, Events& out)
    {
        auto& g = rng; if (! g.chance (0.34f)) return; if (r.id == Tarek) { hit (out, iDarbuka, g.one ({ dDum, dTek, dSlap, dKa }), g.in (0.6f, 1), g.in (0, 0.5f)); return; } Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (70, 112); e.off = g.in (0, 0.5f); e.ins = (uint8_t) instrument (r.id); e.len = g.in (0.6f, 2); e.pitch (baseNote() + (r.id == Yusuf ? 0.0f : 12.0f) + pitch (g.i (0, 8), true)); e.slide = g.in (-4, 4); e.how = mGamak; e.orn = 1.4f; out.add (e);
    }

    // ---------------------------------------------------------------- Simsim
    void flee() { pet.legs = 10; pet.go (paws.chance (0.5f) ? 124.0f : 338.0f, paws.chance (0.5f) ? 48.0f : 114.0f, bPerch); pet.until = bar() + 3; pet.since = bar(); } void petHides() { flee(); }
    void prod (const Rules& k, Events& out) { noise (out, xBird, 0.8f, 2, 86); if (pet.act == bWalk || pet.act == bPegs || k.pet == 0) flee(); else { pet.until = bar(); pet.next = 0; choose (k, paws.one ({ bSing, bSing, bWalk, bFeather, bCall })); } }
    void choose (const Rules&, int t)
    {
        auto& g = paws; const int b = bar(); pet.since = b; pet.legs = 0; pet.count = 0; pet.until = b + g.i (3, 6); pet.clever = g.chance (0.5f); auto at = [&] (int room, float x, float up, int act) { pet.go (x, (float) kFloorY[kRoom[room].floor] - up, act); };
        switch (t)
        {
            case bPegs: at (r0, 122, 31, bPegs); break; case bFeather: at (r0, 60, 0, bFeather); break; case bSeeds: at (r3, 334, 26, bSeeds); break; case bWalk: at (r2, 120, 22, bWalk); break; case bSing: { const int w = g.i (0, 2); at (w == 0 ? r0 : w == 1 ? r1 : r2, w == 1 ? 338.0f : 124.0f, 50, bSing); pet.until = b + g.i (4, 7); break; } case bMirror: at (rLounge, 366, 30, bMirror); break; case bNap: at (rLounge, 262, 46, bNap); pet.until = b + g.i (6, 12); break;
            case bOut: at (r1, 380, 34, bOut); pet.until = b + g.i (4, 8); break; case bFig: at (rKitchen, 128, 23, bFig); break; case bCall: at (r1, 244, 48, bCall); break; case bCoffee: at (rLounge, 300, 15, bCoffee); break; default: pet.go (g.chance (0.5f) ? 124.0f : 338.0f, g.chance (0.5f) ? 48.0f : 114.0f, bPerch); break;
        }
    }
    void petLife (const Rules& k, Events&)
    {
        auto& g = paws; const int b = bar(); if (pet.going || b < pet.until) return; if (pet.act == bOut) { pet.carrying = g.chance (0.4f); } if (pet.act == bWalk || pet.act == bPegs || pet.act == bOut) { flee(); return; } if (b < pet.next) return; pet.next = b + (k.pet == 0 ? g.i (6, 12) : k.pet == 1 ? g.i (2, 6) : g.i (0, 2)); const bool menace = k.pet == 2;
        int t; if (k.pet == 0) t = g.one ({ bPerch, bPerch, bSing, bNap, bOut, bMirror }); else if (g.chance (menace ? 0.65f : 0.35f)) t = g.one ({ bPegs, bFeather, bSeeds, bWalk, bWalk, bFig, bCoffee, bCall }); else t = g.one ({ bPerch, bSing, bSing, bSing, bMirror, bNap, bOut, bFig }); choose (k, t);
    }
    void petArrives (const Rules&, Events& out)
    {
        auto& g = paws; pet.legs = 0; const int t = pet.act; auto tell = [&] (int i, int what) { if (p[i].act != aArgue && p[i].act != aWalk) yap (p[i], what); }; switch (t)
        {
            case bPegs: note (dPet, t, Yusuf); if (able (Yusuf)) tell (Yusuf, 0); break; case bFeather: note (dPet, t, Yusuf); pet.carrying = true; if (p[Yusuf].at == r0) { tell (Yusuf, 1); p[Yusuf].cross = std::min (1.0f, p[Yusuf].cross + 0.12f); } break; case bSeeds: note (dPet, t, Tarek); noise (out, xSeeds, 0.6f, 4); if (p[Tarek].at == r3) tell (Tarek, 2); break; case bWalk: note (dPet, t, Samira); if (p[Samira].at == r2) tell (Samira, 3); break;
            case bSing: note (dPet, t, 0); break; case bMirror: note (dPet, t, 0); break; case bNap: note (dPet, t, 0); break; case bOut: note (dPet, t, 0); break; case bFig: note (dPet, t, 0); for (int i = 0; i < 4; ++i) if (p[i].at == rKitchen) tell (i, 4); break; case bCall: note (dPet, t, Leyla); if (able (Leyla)) tell (Leyla, 5); break; case bCoffee: note (dPet, t, 0); for (int i = 0; i < 4; ++i) if (p[i].at == rLounge) tell (i, 6); break;
            default: if (pet.carrying) { pet.carrying = false; const int w = g.i (0, 3); note (dPet, kTricks, w); if (p[w].at == kCast[w].room) tell (w, 7); } break;
        }
    }
    void petMusic (const Rules&, Events& out)
    {
        if (pet.going) return; auto& g = paws; const float b = baseNote(); switch (pet.act)
        {
            case bWalk: if (n % 2 == 0 && g.chance (0.4f)) { Event e; e.step = n; e.off = g.in (0, 0.5f); e.who = Samira; e.ins = iQanun; e.len = 2; e.vel = (uint8_t) g.i (38, 74); e.pitch (b + 12 + pitch (pet.count, true)); pet.count = std::clamp (pet.count + g.i (-1, 2), -3, 13); out.add (e); } break;
            case bPegs: if (n % 16 == 6 && able (Yusuf) && g.chance (0.5f)) noise (out, xSqueak, 0.3f, 3, 84); break;
            case bSing:
            {   // the end of the line he's just heard, two octaves up
                if (metric()) { const auto& l = line[cur]; if ((n - lineAt) == 0) pet.count = 0; const int left = len - (n - lineAt); if (left <= 6 && left > 0 && l.n > 6) { const int i = 6 - left; noise (out, xBird, 0.42f, 0.9f, b + 36 + pitch (l.t[l.n - 6 + i].deg, false)); } } else if (part == oTaqsim && nHeard > 2 && ! p[lead].idle()) pet.count = 0; else if (part == oTaqsim && nHeard > 2 && pet.count < nHeard && n % 2 == 0) { noise (out, xBird, 0.45f, 1.7f, b + 36 + pitch (heard[pet.count], false)); ++pet.count; } break;
            }
            case bCall: if (n % 32 < 6 && n % 2 == 0 && pet.count < 9) { ++pet.count; noise (out, xBird, 0.5f, 1.1f, b + 24); } break; case bMirror: if (g.chance (0.03f)) noise (out, xBird, 0.32f, 1, (float) g.i (84, 92)); break; case bSeeds: if (g.chance (0.02f)) noise (out, xSeeds, 0.35f, 3); break; default: if (g.chance (0.0025f)) noise (out, xBird, 0.3f, 1.4f, (float) g.i (80, 92)); break;
        }
    }
    char now_ = 'R'; float ornNow = 1, loose = 0.5f;
    template <typename B> static void dress (B& b, const House&) { b.buzz = 0; }
};
} // namespace otto
