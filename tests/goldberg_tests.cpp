// Engine checks: that the canons are canons, the same evening twice, starting anywhere, requests, memory, and what it sounds like on paper.
#include "goldberg/synth.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
using namespace goldberg;
static int fails = 0, checks = 0;
static void check (bool ok, const std::string& what) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", what.c_str()); } }
static uint64_t hash (const Events& e) { uint64_t h = 1469598103934665603ull; for (int i = 0; i < e.n; ++i) { const auto& x = e.e[i]; for (uint64_t v : { (uint64_t) x.step, (uint64_t) x.who, (uint64_t) x.note, (uint64_t) x.vel, (uint64_t) (x.off * 1000), (uint64_t) (x.len * 1000), (uint64_t) x.bow, (uint64_t) x.pitch }) h = (h ^ v) * 1099511628211ull; } return h; }

static void wav (const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb"); if (! f) return; const uint32_t n = (uint32_t) L.size() * 4, r = (uint32_t) sr, br = r * 4, sz = n + 36, sixteen = 16; const uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&sz, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f); std::fwrite (&sixteen, 4, 1, f); std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f); std::fwrite (&r, 4, 1, f); std::fwrite (&br, 4, 1, f); std::fwrite (&ba, 2, 1, f); std::fwrite (&bits, 2, 1, f); std::fwrite ("data", 1, 4, f); std::fwrite (&n, 4, 1, f);
    for (size_t i = 0; i < L.size(); ++i) { const int16_t s[2] = { (int16_t) std::lround (std::clamp (L[i], -1.0f, 1.0f) * 32767), (int16_t) std::lround (std::clamp (R[i], -1.0f, 1.0f) * 32767) }; std::fwrite (s, 2, 2, f); }
    std::fclose (f);
}
static std::vector<char> file (const std::string& p) { std::ifstream f (p, std::ios::binary); return { std::istreambuf_iterator<char> (f), {} }; }
static std::shared_ptr<const Bank> bank;
struct Result { std::vector<float> L, R; std::vector<float> solo[kPeople]; double load = 0; };
static Result render (uint32_t seed, const Rules& k, const Log& log, int bars, double bpm, int only = -1, double sr = 48000, int from = 0, int room = 1)
{
    auto h = std::make_unique<House>(); h->reset (seed, Memory(), k); auto b = std::make_unique<Band>(); b->room = room; for (int i = 0; i < kPeople; ++i) if (only >= 0 && i != only) b->level[i] = 0;
    b->prepare (sr, bank); const double sps = sr * 15 / bpm; const int total = (int) (bars * 16 * sps); Result r; r.L.assign ((size_t) total, 0); r.R = r.L; for (auto& s : r.solo) s = r.L; std::vector<float> dump ((size_t) total);
    std::vector<std::pair<int, Event>> q; Events junk; for (int s = 0; s < from * 16; ++s) { junk.n = 0; h->step (k, log, junk); }
    for (int s = 0; s < bars * 16; ++s) { Events e; h->step (k, log, e); for (int i = 0; i < e.n; ++i) q.push_back ({ (int) ((s + e.e[i].off) * sps), e.e[i] }); }
    std::stable_sort (q.begin(), q.end(), [] (auto& a, auto& c) { return a.first < c.first; });
    float* o[kPeople + 1][2] = { { r.L.data(), r.R.data() } }; for (int i = 0; i < kPeople; ++i) { o[i + 1][0] = r.solo[i].data(); o[i + 1][1] = dump.data(); }
    const auto t0 = std::chrono::steady_clock::now(); int at = 0; for (auto& [t, e] : q) { const int to = std::min (t, total); if (to > at) { b->render (o, at, to, (float) sps); at = to; } b->on (e, (float) sps); } b->render (o, at, total, (float) sps);
    r.load = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (total / sr); return r;
}
static void level (const std::vector<float>& x, float& peak, float& db) { double s = 0; peak = 0; for (float v : x) { peak = std::max (peak, std::abs (v)); s += v * v; } db = (float) (10 * std::log10 (s / (double) x.size() + 1e-12)); }

/** Chromatic notes are spelled by guesswork here, so canons with many of them are allowed a few misses; tools/check.py uses the score's own spelling.
    White-note number of a written pitch in G major, so that upside down can be checked the way Bach meant it: by scale step. */
static int degree (int p, bool minor = false) { constexpr int d[2][12] = { { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }, { 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 } }; return p / 12 * 7 + d[minor][p % 12]; }
/** How well line b is line a, turned over (sign -1), slowed by `slow`, and moved: the best share of notes that agree, over every delay. */
static float imitates (const Canon& c, int a, int b, int sign, int slow, bool backwards = false)
{
    std::vector<std::pair<int, int>> x, y; for (int w : { a, b }) for (int i = 0; i < c.line[w].count; ++i) { const auto& n = c.line[w].n[i]; if (n.on >= c.loop && n.on < c.loop + c.cycle) (w == a ? x : y).push_back ({ n.on - c.loop, degree (n.pitch) }); }
    int best = 0; for (int d = 0; d < c.cycle; ++d) for (int step = -30; step < 90; ++step) { int hit = 0; for (auto& q : y) { bool ok = false; for (int wrap = 0; wrap < slow && ! ok; ++wrap) { const int t = (q.first - d + c.cycle) % c.cycle + wrap * c.cycle; if (t % slow) continue; const int src = backwards ? (c.cycle - t / slow) % c.cycle : t / slow; for (auto& p : x) ok |= p.first == src && std::abs (sign * p.second + step - q.second) <= 0; } hit += ok; } best = std::max (best, hit); }
    return (float) best / (float) y.size();
}

/** For the longer pieces: the share of notes where one voice answers the other after `delay` ticks, both ways round, since Bach likes to swap leader and follower half way.
    `exact` compares semitones, otherwise it's by scale step. The interval (or the mirror) is whatever fits best, but it has to be the same throughout. */
static float answers (const Canon& c, int a, int b, int delay, int sign, int slow, bool exact)
{
    float total = 0; for (int way = 0; way < 2; ++way)
    {
        const auto &x = c.line[way ? b : a], &y = c.line[way ? a : b]; int best = 0, n = 0; const int to = c.last; for (int j = 0; j < y.count; ++j) n += y.n[j].on < to;
        for (int k = -60; k < 160; ++k) { int hit = 0; for (int j = 0; j < y.count && y.n[j].on < to; ++j) { const int t = y.n[j].on - delay; if (t < 0 || t % slow) continue; for (int i = 0; i < x.count && x.n[i].on <= t / slow; ++i) if (x.n[i].on == t / slow) { const int p = exact ? x.n[i].pitch : degree (x.n[i].pitch, c.minor), q = exact ? y.n[j].pitch : degree (y.n[j].pitch, c.minor); hit += q == k + sign * p; } } best = std::max (best, hit); }
        const float s = (float) best / (float) n; if (s > 0.28f || way == 0) total += s;
    }
    return total;
}
int main (int argc, char** argv)
{
    const std::string dir = argc > 1 && argv[1][0] != '-' ? argv[1] : SAMPLE_DIR; auto v = file (dir + "/violin.ogg"), a = file (dir + "/viola.ogg"), b = file (dir + "/cello.ogg"), hk = file (dir + "/keys.ogg"); bank = Bank::open (v.data(), (int) v.size(), a.data(), (int) a.size(), b.data(), (int) b.size(), hk.data(), (int) hk.size()); check (bank->ok(), "the recordings load from " + dir);
    if (! bank->ok()) { std::printf ("%d checks, %d failed\n", checks, fails); return 1; }
    Rules k; auto none = std::make_unique<Log>(); auto log = std::make_unique<Log>();
    { Rng g; g.seed (3); for (int s = 40; s < 5000; s += g.i (20, 90)) log->add ({ s, (uint8_t) g.i (0, kAsks - 1), (uint8_t) g.i (1, 15), (uint8_t) g.i (40, 70), (uint8_t) g.i (20, 127), (uint8_t) (s & 1) }); }
    {   // the notes: every follower follows
        struct F { int canon, a, b, sign, slow; bool back; float least; }; constexpr F f[] = { { 1, 0, 1, 1, 1, true, 1 }, { 2, 0, 1, 1, 1, true, 1 }, { 3, 1, 0, -1, 1, false, 1 }, { 4, 1, 0, -1, 1, false, 1 }, { 5, 0, 1, -1, 1, false, 1 }, { 5, 2, 3, -1, 1, false, 1 }, { 6, 0, 1, -1, 1, false, 0.9f }, { 7, 1, 0, -1, 1, false, 1 }, { 8, 2, 0, -1, 1, false, 0.9f }, { 9, 0, 1, 1, 1, false, 1 }, { 10, 0, 3, -1, 1, false, 1 }, { 10, 2, 1, -1, 1, false, 1 }, { 11, 1, 0, -1, 1, false, 0.8f }, { 11, 3, 2, -1, 1, false, 0.8f }, { 12, 1, 0, -1, 1, false, 0.9f }, { 12, 3, 2, -1, 1, false, 0.9f }, { 13, 0, 3, -1, 1, false, 1 }, { 13, 1, 2, -1, 1, false, 1 }, { 13, 4, 5, -1, 1, false, 1 }, { 14, 0, 2, -1, 2, false, 0.9f } };
        for (auto& q : f) { const float s = imitates (kCanon[q.canon - 1], q.a, q.b, q.sign, q.slow, q.back); if (s < q.least) std::printf ("  canon %d, line %d from %d: %.2f\n", q.canon, q.b, q.a, s); check (s >= q.least, "canon " + std::to_string (q.canon) + " imitates exactly"); }
        struct A { const char* label; int a, b, delay, sign, slow; bool exact; float least; }; constexpr A more[] = {
            { "Variation 3", 0, 1, 48, 1, 1, false, 0.9f }, { "Variation 6", 1, 0, 12, 1, 1, false, 0.9f }, { "Variation 9", 0, 1, 32, 1, 1, false, 0.9f }, { "Variation 12", 1, 0, 24, -1, 1, false, 0.9f }, { "Variation 15", 1, 0, 16, -1, 1, false, 0.9f }, { "Variation 18", 0, 1, 16, 1, 1, true, 0 }, { "Variation 21", 0, 1, 16, 1, 1, false, 0.9f }, { "Variation 24", 0, 1, 72, 1, 1, true, 0.9f }, { "Variation 27", 0, 1, 24, 1, 1, false, 0.9f },
            { "Offering 1", 0, 1, 32, 1, 1, true, 1 }, { "Offering 3", 0, 1, 32, 1, 1, true, 1 }, { "Offering 6", 1, 2, 32, 1, 1, true, 1 }, { "Offering 7", 0, 1, 80, -1, 1, true, 1 }, { "Offering 8", 0, 1, 224, 1, 1, true, 1 }, { "Offering 8", 0, 2, 448, 1, 1, true, 1 }, { "Offering 8", 0, 3, 672, 1, 1, true, 1 },
            { "Canon in D", 0, 1, 64, 1, 1, true, 1 }, { "Canon in D", 0, 2, 128, 1, 1, true, 1 }, { "Mir ist so wunderbar", 0, 1, 192, 1, 1, true, 0.7f }, { "Canon alla Ottava", 0, 1, 72, 1, 1, true, 0.99f }, { "Canonic sonata", 0, 1, 16, 1, 1, true, 1 }, { "Fr\xc3\xa8re Jacques", 0, 1, 64, 1, 1, true, 1 }, { "Fr\xc3\xa8re Jacques", 0, 3, 192, 1, 1, true, 1 } };
        for (auto& q : more) { const Canon* c = nullptr; for (auto& x : kCanon) if (std::string (x.label) == q.label) c = &x; if (! c) { check (false, std::string ("there is a piece called ") + q.label); continue; } const float v2 = std::max (answers (*c, q.a, q.b, q.delay, q.sign, q.slow, q.exact), q.exact && q.least < 1 ? answers (*c, q.a, q.b, q.delay, q.sign, q.slow, false) : 0.0f); if (v2 < 0.999f) std::printf ("  %s, line %d from %d: %.2f\n", q.label, q.b, q.a, v2); check (v2 >= (q.least > 0 ? q.least : 0.9f), std::string (q.label) + ": the follower follows"); }
        {   // the crab: one line is the other read from the far end
            const auto& c = kCanon[kSet[mOffering].first + 1]; int hit = 0, n = 0; for (int i = 0; i < c.line[0].count; ++i) { const auto& x = c.line[0].n[i]; if (x.on >= c.last) continue; ++n; for (int j = 0; j < c.line[1].count; ++j) hit += c.line[1].n[j].on == c.last - x.on - x.len && c.line[1].n[j].pitch == x.pitch && c.line[1].n[j].len == x.len; } check (hit == n && n > 80, "the crab walks backwards");
        }
        { int at = 0; for (int m = 0; m < mAnything; ++m) { check (kSet[m].first == at && kSet[m].count > 0, std::string ("the pieces in ") + kSet[m].name + " are together"); at += kSet[m].count; } check (at == kCanons && kSet[mAnything].count == kCanons, "every piece belongs somewhere"); }
        for (auto& c : kCanon)
        {
            const bool ground = &c - kCanon < kSet[mGround].count; bool ok = c.loop + c.cycle <= c.last && (c.last - c.loop) % c.cycle == 0 && c.bar % c.beat == 0 && c.phrase % 8 == 0 && (c.laps == 1 || c.cycle % 8 == 0) && c.tail > 0 && (! ground || c.cycle % 64 == 0);
            for (int i = 0; i < c.lines; ++i) { bool end = false; int prev = -1, over = 0; for (int j = 0; j < c.line[i].count; ++j) { const auto& n = c.line[i].n[j]; ok &= n.len > 0 && n.pitch > 30 && n.pitch < 90 && n.on > prev; over += j && c.line[i].n[j - 1].on + c.line[i].n[j - 1].len > n.on; prev = n.on; end |= n.on + n.len > c.last; } ok &= end && (ground || ! over) && c.line[i].lo <= c.line[i].hi; }
            int own = 0; for (auto& s : c.seat) for (auto& x : s) if (x.line >= 0 && x.own) own |= 1 << x.line; ok &= own == (1 << c.lines) - 1; check (ok, std::string ("the parts of ") + c.label + " are whole, and somebody has each");
        }
    }
    {   // same seed, same evening; another seed, another evening; and picking up from a copy part way through
        auto a = std::make_unique<House>(), b2 = std::make_unique<House>(), c = std::make_unique<House>(); a->reset (7, Memory(), k); b2->reset (7, Memory(), k); c->reset (8, Memory(), k); bool same = true; int differ = 0; std::unique_ptr<House> copy;
        for (int s = 0; s < 6000; ++s) { Events x, y, z; if (s == 3001) copy = std::make_unique<House> (*a); a->step (k, *log, x); b2->step (k, *log, y); c->step (k, *log, z); same &= hash (x) == hash (y); differ += hash (x) != hash (z); if (copy) { Events w; copy->step (k, *log, w); same &= hash (w) == hash (x); } }
        check (same, "same seed gives the same evening"); check (differ > 1000, "another seed gives another evening: " + std::to_string (differ) + " of 6000 steps");
    }
    for (int hs = 0; hs < 4; ++hs)
    {
        Rules rs[4]; rs[1] = { 40, 80, 30, 30, 60, 60, 20, 2, 1, 0, 1 }; rs[2] = { 70, 70, 40, 8, 30, 15, 0, 19, 2, 0, 0 }; rs[3] = { 20, 20, 90, 100, 60, 40, 0, 9, 3, 0, 2 };
        int bars = 0, silent = 0, rows = 0, on[kPeople] = {}, bad = 0, most = 0, seen = 0, low = 0; double notes = 0;
        for (uint32_t seed = 1; seed <= 12; ++seed)
        {
            auto h = std::make_unique<House>(); h->reset (seed, Memory(), rs[hs]);
            for (int s = 0; s < 300 * 16; ++s)
            {
                const bool was = h->row[0].on; Events e; h->step (rs[hs], seed % 2 ? *none : *log, e); rows += h->row[0].on && ! was; notes += e.n; most = std::max (most, e.n); seen |= h->canon < 14 ? 1 << h->canon : 1 << 14;
                for (int i = 0; i < e.n; ++i) { bad += e.e[i].step != s || e.e[i].len <= 0 || e.e[i].off < 0 || e.e[i].off > 16.5f || e.e[i].note > 127; if (! e.e[i].fx && e.e[i].note < (e.e[i].bow == bKeys ? 36 : kCast[e.e[i].who].lo) - 2) ++low; }
                for (auto& r : h->p) bad += ! (r.x >= 20 && r.x <= 392) || r.f < 0 || r.f > 2 || r.nw < 0 || r.nw > 8;
                if (s % 16 == 15) { ++bars; int c = 0; for (int i = 0; i < kPeople; ++i) { const bool x = h->sounding (i); on[i] += x; c += x; } silent += c == 0; }
            }
        }
        std::printf ("house %d: %d bars, nobody playing %d, rows %d, playing %d %d %d %d %%, %.1f notes a bar, busiest step %d\n", hs, bars, silent, rows, 100 * on[0] / bars, 100 * on[1] / bars, 100 * on[2] / bars, 100 * on[3] / bars, notes / bars, most);
        check (bad == 0, "nobody leaves the house and every note is sane"); check (low == 0, "nobody is asked for a note below their lowest string: " + std::to_string (low)); check (silent < bars / 100, "somebody is always playing"); check (most < Events::kMax, "events fit"); check (seen == (1 << 14) - 1, "all fourteen canons come round, and nothing else");
    }
    for (int m = 0; m < kSets; ++m)
    {   // every other kind of evening
        const auto& w = kSet[m]; uint64_t seen = 0; int bars = 0, silent = 0, bad = 0, low = 0, most = 0, folded = 0, notes = 0, on[kPeople] = {};
        for (uint32_t seed = 1; seed <= (m == mAnything ? 30 : 10); ++seed)
        {
            Rules q; q.music = m; q.key = seed % 3 ? kAsWritten : (int) seed * 5 % 24; q.pace = seed % 5 == 4 ? 2 : seed % 7 == 6 ? 0 : 1; q.evolve = 80; auto h = std::make_unique<House>(); h->reset (seed, Memory(), q);
            for (int s = 0; s < 500 * 16; ++s)
            {
                Events e; h->step (q, seed % 2 ? *none : *log, e); most = std::max (most, e.n); seen |= 1ull << h->canon; bad += ! House::belongs (q, h->canon);
                for (int i = 0; i < e.n; ++i) { const auto& x = e.e[i]; bad += x.step != s || x.len <= 0 || x.off < 0 || x.off > 16.5f || x.note > 127; if (! x.fx && x.note < (x.bow == bKeys ? 36 : kCast[x.who].lo) - 2) ++low; }
                if (s % 16 == 15) { ++bars; int c = 0; for (int i = 0; i < kPeople; ++i) { const bool x = h->sounding (i); on[i] += x; c += x; } silent += c == 0; }
            }
        }
        for (int c = w.first; c < w.first + w.count; ++c) { check ((seen >> c) & 1, std::string (kCanon[c].label) + " comes round in " + w.name); }
        std::printf ("%s: %d bars, nobody playing %d, playing %d %d %d %d %%, busiest step %d\n", w.name, bars, silent, 100 * on[0] / bars, 100 * on[1] / bars, 100 * on[2] / bars, 100 * on[3] / bars, most);
        check (bad == 0 && low == 0 && silent < bars / 100 && most < Events::kMax, std::string (w.name) + " makes a sane evening: " + std::to_string (bad) + " bad, " + std::to_string (low) + " too low"); (void) folded; (void) notes;
    }
    {   // the sort of thing the Music box has to get right
        Rules q; q.key = kAsWritten; q.obey = 100; q.temper = 0; q.span = 100; q.evolve = 0; auto h = std::make_unique<House>(); h->reset (5, Memory(), q); check (h->key == 7, "the Goldberg ground is in G");
        const int keys[kSets] = { 7, 7, 12, 2, 7, 14, 7 }; for (int m = 1; m < mAnything; ++m) { q.music = m; int s = 0; for (; s < 20 * 16 && ! House::belongs (q, h->canon); ++s) { Events e; h->step (q, *none, e); } check (House::belongs (q, h->canon) && s < 20 * 16, std::string ("they change over to ") + kSet[m].name + " within twenty bars: " + std::to_string (s / 16 + 1)); const auto& c = h->music(); check (h->key == c.tonic + (c.minor ? 12 : 0) && (m == mMore || m == mVariations || h->key == keys[m]), std::string (kSet[m].name) + " is in its own key"); }
        q.music = mPachelbel; Log l; l.add ({ 200, qNote, 15, 65, 100, 0 }); h->reset (5, Memory(), q); check (h->key == 2, "Pachelbel starts in D"); for (int s = 0; s < 400; ++s) { Events e; h->step (q, l, e); } check (h->key == 5 && h->ct > 200, "and can be talked into F part way through"); for (int s = 0; s < 3000 && (h->stage || h->ct > 100); ++s) { Events e; h->step (q, *none, e); } check (h->key == 2, "but goes back to D next time");
        q.music = mOffering; q.canon = 6; h->reset (5, Memory(), q); int top = 0, last = -1; bool steps = true, home = false; for (int s = 0; s < 60 * 16; ++s) { Events e; h->step (q, *none, e); if (h->stage) { home = h->rise == 0; break; } if (last >= 0 && h->rise != last) steps &= h->rise == last + 2; last = h->rise; top = std::max (top, last); } check (steps && top == 10 && home, "the endless canon climbs a tone at a time through six keys and comes home: " + std::to_string (top));
        q.key = 7; h->reset (5, Memory(), q); check (h->key == 19, "asking for G gives G minor when the piece is minor");
    }
    {   // left alone and in a good mood, what they play is what was written
        for (int c = 0; c < kCanons; ++c)
        {
            const auto& m = kCanon[c]; Rules q = k; q.dog = 0; q.orn = 0; q.span = 100; q.temper = 0; q.obey = 0; q.evolve = 0; q.key = kAsWritten; for (int i = 0; i < mAnything; ++i) if (c >= kSet[i].first && c < kSet[i].first + kSet[i].count) { q.music = i; q.canon = c - kSet[i].first + 1; }
            auto h = std::make_unique<House>(); h->reset (3, Memory(), q); auto go = [&] (Events& e) { e.n = 0; for (auto& r : h->p) r.bored = r.act == aKeys ? 1.0f : 0.0f; h->step (q, *none, e); }; Events e; const int tp = h->ticks (q); for (int i = 0; i < 60 * 16; ++i) go (e);
            bool in = false; for (int i = 0; i < 40000 && ! in; ++i) { go (e); in = h->stage == 0 && h->ct == tp; for (auto& r : h->p) in &= r.act == aPlay; } if (! in) { check (false, std::string (m.label) + ": nobody sat still for it"); continue; }
            int want = 0, got = 0, wrong = 0, broken = 0, tail = 0; const int len = m.loop + m.cycle; for (int i = 0; i < m.lines; ++i) for (int j = 0; j < m.line[i].count; ++j) want += m.line[i].n[j].on < len;
            for (int t = 0; t < len; t += tp) { if (t) go (e); for (int i = 0; i < e.n; ++i) { bool ok = false; const auto& w = h->part[e.e[i].who]; const auto& l = m.line[w.line[e.e[i].line]]; for (int j = 0; j < l.count; ++j) if (l.n[j].on / tp * tp == t && h->pitch (e.e[i].who, e.e[i].line, l.n[j].pitch) == e.e[i].note) { ok = true; broken += w.own && e.e[i].note != l.n[j].pitch + 12 * w.octave[e.e[i].line]; } wrong += ! ok; got += w.own; } }
            for (int i = 0; i < 400 && c >= 14; ++i) { go (e); if (h->stage) tail += e.n; if (! h->stage && tail) break; }
            if (broken) std::printf ("  %s: %d of %d notes moved an octave to fit an instrument\n", m.label, broken, want);
            check (wrong == 0 && got == want && broken * 20 < want, std::string (m.label) + " is played as written: " + std::to_string (got) + " of " + std::to_string (want) + " notes, " + std::to_string (wrong) + " wrong, " + std::to_string (broken) + " moved"); if (c >= 14 && m.laps == 1) check (tail >= 2, std::string (m.label) + " has an ending");
        }
    }
    {   // obedience at the ends, the vote on a key, and a page turned on request
        for (float ob : { 0.0f, 100.0f }) { Rules q = k; q.obey = ob; q.temper = 0; Log l; for (int s = 64; s < 3000; s += 64) l.add ({ s, qPlain, 15, 0, 100, 0 }); int yes = 0, no = 0; auto h = std::make_unique<House>(); h->reset (5, Memory(), q); for (int s = 0; s < 3000; ++s) { Events e; h->step (q, l, e); if (s >= 64 && s % 64 == 0) for (auto& r : h->p) { yes += r.say == sYes; no += r.say == sNo; } } check (ob > 50 ? no == 0 && yes > 100 : yes == 0 && no > 50, "obedience " + std::to_string (ob)); }
        Rules q = k; q.obey = 100; q.temper = 0; q.span = 100; Log l; l.add ({ 200, qNote, 15, 62, 100, 0 }); l.add ({ 203, qNote, 15, 65, 100, 0 }); auto h = std::make_unique<House>(); h->reset (5, Memory(), q); for (int s = 0; s < 500; ++s) { Events e; h->step (q, l, e); } check (h->key == 14, "D then F moves the house to D minor: " + std::to_string (h->key));
        Log n; n.add ({ 400, qNew, 15, 0, 100, 0 }); h->reset (9, Memory(), q); int first = -1; for (int s = 0; s < 640; ++s) { Events e; h->step (q, n, e); if (s == 399) first = h->canon; } check (h->canon != first, "they turn the page when enough of them agree");
        Log d; d.add ({ 700, qTop, 15, 0, 100, 0 }); h->reset (9, Memory(), q); int was = -1, starts = 0; for (int s = 0; s < 900; ++s) { Events e; h->step (q, d, e); if (s == 699) was = h->canon; if (s > 700 && h->ct <= 2 && h->stage == 0) starts += h->canon == was; } check (starts == 1, "from the top starts the same canon again: " + std::to_string (starts));
        Rules one = q; one.canon = 9; h->reset (9, Memory(), one); bool only = true; for (int s = 0; s < 3000; ++s) { Events e; h->step (one, *none, e); only &= h->canon == 8; } check (only, "a chosen canon stays chosen");
    }
    {   // the harpsichord: one stool, somebody finds it before long, and what they play there is still what was written
        int at[kPeople] = {}, bars = 0, two = 0, bowed = 0, keyed = 0, wrong = 0, both = 0, chords = 0, first = 0; for (uint32_t seed = 1; seed <= 20; ++seed)
        {
            Rules q = k; q.orn = 0; q.music = seed % 2 ? mAnything : mGround; q.temper = 20; auto h = std::make_unique<House>(); h->reset (seed, Memory(), q); int found = -1;
            for (int s = 0; s < 300 * 16; ++s)
            {
                Events e; h->step (q, *none, e); int c = 0; for (int i = 0; i < kPeople; ++i) c += h->keys (i); two += c > 1; both += c && h->dog.act == aKeys; if (c && found < 0) found = s / 16;
                for (int i = 0; i < e.n; ++i) { const auto& x = e.e[i]; if (x.fx) continue; const bool on = h->p[x.who].act == aKeys; bowed += on && x.bow != bKeys; keyed += ! on && x.bow == bKeys; if (on && ! h->stage && x.line < 2) { const auto& w = h->part[x.who]; bool ok = false; const auto& l = h->music().line[w.line[x.line]]; for (int j = 0; j < l.count; ++j) ok |= h->pitch (x.who, x.line, l.n[j].pitch) == x.note; wrong += ! ok; } chords += on && h->stage && x.line > 0; }
                if (s % 16 == 15) { ++bars; for (int i = 0; i < kPeople; ++i) at[i] += h->p[i].act == aKeys; }
            }
            first += found < 0 ? 300 : found;
        }
        std::printf ("harpsichord: Lotte %d, Anton %d, Greta %d, Otto %d %% of the evening, first sat at after %d bars on average\n", 100 * at[0] / bars, 100 * at[1] / bars, 100 * at[2] / bars, 100 * at[3] / bars, first / 20);
        check (two == 0 && both == 0, "one player on the stool at a time, dog included: " + std::to_string (two) + ", " + std::to_string (both)); check (bowed == 0 && keyed == 0 && wrong == 0, "the harpsichord plays the same canon: " + std::to_string (bowed) + ", " + std::to_string (keyed) + ", " + std::to_string (wrong)); for (int i = 0; i < kPeople; ++i) check (at[i] > 0, std::string (kCast[i].name) + " has a turn at the harpsichord"); check (chords > 10, "and spreads the last chord");
        Rules q = k; q.obey = 100; q.temper = 0; q.span = 100; Log l; l.add ({ 400, qKeys, 1 << Greta, 0, 100, 0 }); l.add ({ 1600, qBack, 1 << Greta, 0, 100, 0 }); auto h = std::make_unique<House>(); h->reset (3, Memory(), q); for (int s = 0; s < 700; ++s) { Events e; h->step (q, l, e); } check (h->p[Greta].act == aKeys, "Greta goes to the harpsichord when asked"); for (int s = 700; s < 1700; ++s) { Events e; h->step (q, l, e); } check (h->p[Greta].at == rmGreta, "and comes back to her viola when asked");
    }
    for (int dog = 0; dog < 3; ++dog)
    {   // Wurst
        int tricks[64] = {}, noise[4] = {}, bars = 0, lost = 0, bald = 0, longest = 0, off = 0, howls = 0; for (uint32_t seed = 1; seed <= 30; ++seed)
        {
            Rules q = k; q.dog = dog; q.temper = seed % 3 ? 45.0f : 90.0f; auto h = std::make_unique<House>(); h->reset (seed, Memory(), q); int seen = 0, had = 0;
            for (int s = 0; s < 300 * 16; ++s)
            {
                Events e; h->step (q, *none, e); for (int i = 0; i < e.n; ++i) if (e.e[i].fx) { ++noise[e.e[i].note & 3]; if (e.e[i].note == nHowl) { ++howls; off += e.e[i].pitch < 57 || e.e[i].pitch > 71; } }
                const int act = h->dog.act; if (act != seen) { ++tricks[act]; seen = act; } had = h->dog.owner >= 0 ? had + 1 : 0; longest = std::max (longest, had); lost += h->dog.owner >= kPeople; bald += h->dog.owner >= 0; lost += ! (h->dog.x >= 20 && h->dog.x <= 392);
                if (s % 16 == 15) ++bars;
            }
        }
        std::printf ("dog %d: %d bars. On the keys %d times, howled %d, wigs %d (longest %d bars), sausages %d, tail %d, slept %d; %d paw notes, %d barks\n", dog, bars, tricks[aKeys], tricks[aHowl], tricks[aWear], longest / 16, tricks[aFeast], tricks[aSpin], tricks[aSleep], noise[nPaws], noise[nBark]);
        check (lost == 0 && off == 0, "Wurst stays in the house and howls in range"); check (longest < 120 * 16, "wigs come back"); if (dog == 0) check (noise[nPaws] + noise[nHowl] + noise[nBark] == 0 && bald == 0, "a good dog is a quiet dog"); else check (tricks[aKeys] > 5 && tricks[aHowl] > 5 && tricks[aWear] > 5 && tricks[aFeast] > 5 && tricks[aSpin] > 5 && tricks[aSleep] > 5 && noise[nPaws] > 100 && noise[nBark] > 0, "he gets round to everything");
    }
    {   // sometimes he plays it properly
        int turns = 0, bad = 0, notes = 0; for (uint32_t seed = 1; seed <= 40; ++seed) { Rules q = k; q.dog = 2; auto h = std::make_unique<House>(); h->reset (seed, Memory(), q); bool was = false; for (int s = 0; s < 200 * 16; ++s) { Events e; h->step (q, *none, e); const bool g = h->dog.act == aKeys && h->dog.genius; turns += g && ! was; was = g; if (! g) continue; const auto& l = h->music().line[0]; for (int i = 0; i < e.n; ++i) if (e.e[i].fx && e.e[i].note == nPaws) { ++notes; bool ok = false; for (int j = 0; j < l.count; ++j) ok |= (l.n[j].pitch + h->shift() - e.e[i].pitch) % 12 == 0; bad += ! ok; } } } std::printf ("dog: %d turns of genius, %d notes\n", turns, notes); check (turns > 3 && notes > 20 && bad == 0, "now and then Wurst plays the canon note for note");
        Log l; l.add ({ 320, qDog, 15, 0, 100, 0 }); int did = 0; for (uint32_t seed = 1; seed <= 20; ++seed) { auto h = std::make_unique<House>(); h->reset (seed, Memory(), k); bool any = false; for (int s = 0; s < 480; ++s) { Events e; h->step (k, l, e); if (s > 320) any |= h->dog.act == aKeys || h->dog.act == aHowl || h->dog.owner >= 0 || h->dog.sausages; } did += any; } check (did >= 17, "and he does something when you ask: " + std::to_string (did) + " of 20");
    }
    {   // the new sounds: how loud, and whether the howl is where it should be
        for (int what = 0; what < 4; ++what)
        {
            Band b2; b2.room = 0; b2.prepare (48000, bank); std::vector<float> x (96000), y (96000), solo (96000), dump (96000); float* o[kPeople + 1][2] = { { x.data(), y.data() }, { solo.data(), dump.data() } }; const float sps = 9474; Event e; e.who = Lotte; if (what == 0) { e.note = 69; e.len = 8; e.bow = bKeys; } else if (what == 1) { e.note = 69; e.len = 8; } else { e.fx = true; e.note = what == 2 ? nHowl : nBark; e.pitch = 64; e.len = 9; }
            b2.on (e, sps); b2.render (o, 0, 96000, sps); float pk, db; const auto& z = what < 2 ? solo : x; std::vector<float> head (z.begin(), z.begin() + 40000); level (head, pk, db); std::printf ("%s: peak %.2f, %.1f dB\n", what == 0 ? "harpsichord note" : what == 1 ? "violin note" : what == 2 ? "howl" : "bark", pk, db); check (pk > 0.02f && pk < 1, "each new noise can be heard");
        }
    }
    {   // memory
        Rules q = k; q.temper = 100; q.social = 90; auto h = std::make_unique<House>(); h->reset (4, Memory(), q); for (int s = 0; s < 300 * 16; ++s) { Events e; h->step (q, *none, e); }
        const auto m = h->remember(); float sum = 0; for (auto& r : m.bond) for (float x : r) sum += std::abs (x); check (sum > 0.5f && m.night == 2, "feelings are carried over"); bool sym = true; for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) sym &= m.bond[i][j] == m.bond[j][i]; check (sym, "feelings are mutual"); check (m.fav[0] >= 0 || m.fav[1] >= 0 || m.fav[2] >= 0 || m.fav[3] >= 0, "favourites are remembered");
        auto a = std::make_unique<House>(), b2 = std::make_unique<House>(); a->reset (11, m, q); b2->reset (11, Memory(), q); int differ = 0; for (int s = 0; s < 3000; ++s) { Events x, y; a->step (q, *none, x); b2->step (q, *none, y); differ += hash (x) != hash (y); } check (differ > 100, "memory changes the next evening");
    }
    {   // the log
        Log l; l.add ({ 10, 1, 1, 0, 1, 1 }); l.add ({ 5, 1, 1, 0, 1, 0 }); l.add ({ 10, 2, 1, 0, 1, 0 }); check (l.r[0].step == 5 && l.r[1].kind == 1 && l.r[2].kind == 2, "requests stay in order"); check (l.dropMidi (10) && l.n == 2 && l.r[1].kind == 2, "a clip's requests can be replaced without losing yours");
        auto h = std::make_unique<House>(); h->reset (1, Memory(), k); const auto t = std::chrono::steady_clock::now(); for (int s = 0; s < 16000; ++s) { Events e; h->step (k, *none, e); } std::printf ("fast-forward 1000 bars: %.2f ms, a house is %d bytes\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t).count(), (int) sizeof (House));
    }
    for (int only = -1; only < kPeople; ++only)
    {
        auto r = render (21, k, *none, 32, 76, only, 48000, 24); float pk, db; level (r.L, pk, db); bool fin = true; for (float x : r.L) fin &= std::isfinite (x);
        std::printf ("%-6s peak %.2f, %.1f dB rms, %.1f %% of a core", only < 0 ? "All" : kCast[only].name, pk, db, r.load * 100); if (only < 0) for (int i = 0; i < kPeople; ++i) { float a, d; level (r.solo[i], a, d); std::printf (" | %s %.2f %.1f", kCast[i].name, a, d); } std::printf ("\n");
        check (fin && pk <= 1.0f && pk > 0.02f, "sound is finite and in range");
    }
    for (double sr : { 44100.0, 88200.0, 96000.0, 192000.0 }) { auto r = render (21, k, *none, 4, 76, -1, sr, 24); float pk, db; level (r.L, pk, db); std::printf ("%.0f Hz: peak %.2f, %.1f dB\n", sr, pk, db); check (std::isfinite (db) && pk < 1 && db > -32, "works at every rate"); }
    {   // a DAW that changes its mind about the sample rate, downwards as well as up, part way through a note
        Band b2; std::vector<float> x (4096), y (4096); float* o[kPeople + 1][2] = { { x.data(), y.data() } }; bool fin = true; for (double sr : { 192000.0, 44100.0, 96000.0, 22050.0, 48000.0 }) for (int room = 2; room >= 0; --room) { b2.room = room; b2.prepare (sr, bank); Event e; e.note = 67; e.len = 8; for (int i = 0; i < 12; ++i) { b2.on (e, 3000); b2.render (o, 0, 4096, 3000); } for (float v2 : x) fin &= std::isfinite (v2); } check (fin, "the sample rate can change");
    }
    for (int room = 0; room < 3; ++room) { auto r = render (21, k, *none, 12, 76, -1, 48000, 24, room); float pk, db; level (r.L, pk, db); std::printf ("room %d: peak %.2f, %.1f dB\n", room, pk, db); check (std::isfinite (db) && pk < 1, "every room settles"); }
    for (int i = 1; i + 1 < argc; ++i) if (std::string (argv[i]) == "--demo")
    {   // a tour: an evening as it comes, picked because somebody takes to the harpsichord and so does the dog
        Rules q = k; q.dog = 2; q.temper = 20; q.key = kAsWritten; uint32_t best = 1; int top = -1; for (uint32_t seed = 1; seed <= 3000; ++seed)
        {
            auto h = std::make_unique<House>(); h->reset (seed, Memory(), q); int keys = 0, paws = 0, genius = 0, howl = 0; for (int s = 0; s < 64 * 16; ++s) { Events e; h->step (q, *none, e); for (int i = 0; i < kPeople; ++i) keys += h->p[i].act == aKeys; paws += h->dog.act == aKeys && ! h->dog.genius; genius += h->dog.act == aKeys && h->dog.genius; howl += h->dog.act == aHowl; }
            const int score = std::min (keys, 24 * 16) + 6 * std::min (paws, 40) + 6 * std::min (genius, 40) + 4 * std::min (howl, 48); if (score > top) { top = score; best = seed; }
        }
        { auto h = std::make_unique<House>(); h->reset (best, Memory(), q); int was = -1, sat = -1; for (int s = 0; s < 64 * 16; ++s) { Events e; h->step (q, *none, e); const int d = h->dog.act * 2 + h->dog.genius; int w = -1; for (int i = 0; i < kPeople; ++i) if (h->p[i].act == aKeys) w = i; if (d != was || w != sat) std::printf ("demo %.0f s: dog %d%s, harpsichord %s\n", s * 15 / 80.0, h->dog.act, h->dog.genius ? "!" : "", w < 0 ? "-" : kCast[w].name); was = d; sat = w; } std::printf ("demo seed %u\n", best); }
        auto r = render (best, q, *none, 64, 80); wav (argv[i + 1], r.L, r.R, 48000);
    }
    for (int i = 1; i + 3 < argc; ++i) if (std::string (argv[i]) == "--piece")
    {   // one piece on its own: --piece number bpm file.wav [bars]
        const int c = std::atoi (argv[i + 1]); Rules q; q.key = kAsWritten; q.orn = 15; q.span = 100; q.temper = 0; for (int m = 0; m < mAnything; ++m) if (c >= kSet[m].first && c < kSet[m].first + kSet[m].count) { q.music = m; q.canon = c - kSet[m].first + 1; } auto r = render (4, q, *none, i + 4 < argc ? std::atoi (argv[i + 4]) : 24, std::atof (argv[i + 2])); wav (argv[i + 3], r.L, r.R, 48000);
    }
    std::printf ("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
