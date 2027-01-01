// The Oblique house: the same day twice, starting anywhere, cards, the cat, and what it all sounds like on paper.
#include "shelf.h"
#include "oblique/synth.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using namespace oblique;
static int fails = 0, checks = 0;
static void check (bool ok, const std::string& what) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", what.c_str()); } }
static uint64_t hash (const Events& e) { uint64_t h = 1469598103934665603ull; for (int i = 0; i < e.n; ++i) { const auto& x = e.e[i]; for (uint64_t v : { (uint64_t) x.step, (uint64_t) x.who, (uint64_t) x.note, (uint64_t) x.vel, (uint64_t) (x.off * 1000), (uint64_t) (x.len * 1000), (uint64_t) (x.bright * 1000) }) h = (h ^ v) * 1099511628211ull; } return h; }
static void wav (const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb"); if (! f) return; const uint32_t n = (uint32_t) L.size() * 4, r = (uint32_t) sr, br = r * 4, sz = n + 36, sixteen = 16; const uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&sz, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f); std::fwrite (&sixteen, 4, 1, f); std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f); std::fwrite (&r, 4, 1, f); std::fwrite (&br, 4, 1, f); std::fwrite (&ba, 2, 1, f); std::fwrite (&bits, 2, 1, f); std::fwrite ("data", 1, 4, f); std::fwrite (&n, 4, 1, f);
    for (size_t i = 0; i < L.size(); ++i) { const int16_t s[2] = { (int16_t) std::lround (std::clamp (L[i], -1.0f, 1.0f) * 32767), (int16_t) std::lround (std::clamp (R[i], -1.0f, 1.0f) * 32767) }; std::fwrite (s, 2, 2, f); } std::fclose (f);
}
struct Result { std::vector<float> L, R; std::vector<float> solo[kParts]; double load = 0; };
static Result render (uint32_t seed, const Rules& k, const Log& log, int bars, double bpm, double sr = 48000, int from = 0, float wear = 0.3f)
{
    auto h = std::make_unique<House>(); h->reset (seed, Memory(), k); auto b = std::make_unique<Band>(); b->wear = wear; b->level[4] = std::pow (60 / 72.0f, 2.0f); b->prepare (sr); const double sps = sr * 15 / bpm; const int total = (int) (bars * 16 * sps); Result r; r.L.assign ((size_t) total, 0); r.R = r.L; for (auto& s : r.solo) s = r.L; std::vector<float> dump ((size_t) total);
    Events junk; for (int s = 0; s < from * 16; ++s) { junk.n = 0; h->step (k, log, junk); } float* o[kParts + 1][2] = { { r.L.data(), r.R.data() } }; for (int i = 0; i < kParts; ++i) { o[i + 1][0] = r.solo[i].data(); o[i + 1][1] = dump.data(); }
    std::vector<std::pair<int, Event>> q; const auto t0 = std::chrono::steady_clock::now(); int at = 0;
    for (int s = 0; s < bars * 16; ++s)
    {
        Events e; h->step (k, log, e); for (int i = 0; i < e.n; ++i) q.push_back ({ (int) ((s + (double) e.e[i].off) * sps), e.e[i] }); std::stable_sort (q.begin(), q.end(), [] (auto& a, auto& c) { return a.first < c.first; }); const int end = std::min (total, (int) ((s + 1) * sps)); b->up = h->inSpace() ? 1.0f : 0.0f; b->open = h->bar() < h->open;
        while (! q.empty() && q.front().first < end) { const int to = std::max (at, q.front().first); if (to > at) { b->render (o, at, to, (float) sps); at = to; } b->on (q.front().second, (float) sps); q.erase (q.begin()); } if (end > at) { b->render (o, at, end, (float) sps); at = end; }
    }
    r.load = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (total / sr); return r;
}
static void level (const std::vector<float>& x, float& peak, float& db) { double s = 0; peak = 0; for (float v : x) { peak = std::max (peak, std::abs (v)); s += v * v; } db = (float) (10 * std::log10 (s / (double) x.size() + 1e-12)); }

int main (int argc, char** argv)
{ shelf();
    Rules k; auto none = std::make_unique<Log>(), log = std::make_unique<Log>();
    { Rng g; g.seed (3); for (int s = 40; s < 5000; s += g.i (20, 90)) log->add ({ s, (uint8_t) g.i (0, kAsks - 1), (uint8_t) g.i (1, 15), (uint8_t) g.i (40, 70), (uint8_t) g.i (20, 127), (uint8_t) (s & 1) }); }
    {
        auto a = std::make_unique<House>(), b = std::make_unique<House>(), c = std::make_unique<House>(); a->reset (7, Memory(), k); b->reset (7, Memory(), k); c->reset (8, Memory(), k); bool same = true; int differ = 0; std::unique_ptr<House> copy;
        for (int s = 0; s < 6000; ++s) { Events x, y, z; if (s == 3001) copy = std::make_unique<House> (*a); a->step (k, *log, x); b->step (k, *log, y); c->step (k, *log, z); same &= hash (x) == hash (y); differ += hash (x) != hash (z); if (copy) { Events w; copy->step (k, *log, w); same &= hash (w) == hash (x); } } check (same, "same seed gives the same day"); check (differ > 400, "another seed gives another day: " + std::to_string (differ));
    }
    int cards[kCards] = {}, lines[kDiaryLines] = {};
    for (int hs = 0; hs < 5; ++hs)
    {
        const Rules rs[5] = { {}, { 60, 75, 25, 8, 18, 22, 30, 5, 1, 1 }, { 50, 60, 30, 15, 30, 35, 45, 9, 4, 2 }, { 20, 20, 90, 100, 60, 55, 80, 7, 5, 2 }, { 0, 0, 100, 100, 100, 100, 100, 0, 6, 0 } };
        int bars = 0, silent = 0, on[kPeople] = {}, bad = 0, rows = 0, most = 0, space = 0, perch = 0, drew = 0, gap = 0, longest = 0; double notes = 0, cat = 0;
        for (uint32_t seed = 1; seed <= 12; ++seed)
        {
            auto h = std::make_unique<House>(); h->reset (seed, Memory(), rs[hs]); int had = 0, hadBar = -1; gap = 0;
            for (int s = 0; s < 300 * 16; ++s)
            {
                const bool was = h->row[0].on; Events e; h->step (rs[hs], seed % 2 ? *none : *log, e); rows += h->row[0].on && ! was; most = std::max (most, e.n); int real = 0;
                for (int i = 0; i < e.n; ++i) { const auto& x = e.e[i]; bad += x.step != s || x.who >= kParts || (! x.fx && (x.who >= 4 || x.note < 12 || x.note > 127)) || x.len <= 0 || x.off < 0 || x.off > 2 || ! std::isfinite (x.bend) || x.vel > 127; real += ! x.fx; } notes += real; ++gap; if (real) gap = 0; if (s > 200) longest = std::max (longest, gap);
                for (auto& r : h->p) { bad += ! (r.x >= 20 && r.x <= 392) || r.f < 0 || r.f > 2 || r.nw < 0 || r.nw > 8 || r.loop.n < 0 || r.loop.n > Loop::kStrands; for (int i = 0; i < r.loop.n; ++i) bad += r.loop.s[i].n < 1 || r.loop.s[i].n > Strand::kTones || r.loop.s[i].period < 11; } bad += ! (h->cat.x >= -17 && h->cat.x <= 392) || h->cat.nw > 8 || h->cat.nw < 0; cat += h->cat.perch >= 0 && h->cat.act != aWalk;
                if (s % 16 == 15) { ++bars; int c = 0; for (int i = 0; i < kPeople; ++i) { const bool x = h->sounding (i); on[i] += x; c += x; } silent += c == 0; space += h->inSpace(); perch += h->cat.act == cPerch; }
                if (h->shownAt == s) { ++cards[h->shown]; ++drew; } const auto& d = h->diary[h->nDiary - 1]; if (h->nDiary && (d.line != had || d.bar != hadBar)) { ++lines[d.line]; had = d.line; hadBar = d.bar; }
            }
        }
        std::printf ("house %d: %d bars, silent %d, rows %d, sounding %d %d %d %d %%, %.1f notes a bar, busiest step %d, longest gap %.1f bars, cat on an instrument %d %%, in space %d %%, a card every %d bars\n", hs, bars, silent, rows, 100 * on[0] / bars, 100 * on[1] / bars, 100 * on[2] / bars, 100 * on[3] / bars, notes / bars, most, longest / 16.0, 100 * perch / bars, 100 * space / bars, drew ? bars / drew : 0);
        check (bad == 0, "nobody leaves the house and every note is sane: " + std::to_string (bad)); check (silent < bars / 100, "hardly ever silent"); check (most < Events::kMax / 2, "events fit"); check (rs[hs].cat ? space > 0 && perch > bars / 12 : space == 0, "the cat behaves as he should"); check (drew > 0, "cards get drawn");
    }
    { int missing = 0; for (int i = 0; i < kCards; ++i) if (! cards[i]) { ++missing; std::printf ("never drawn: %s\n", kCard[i].text); } check (missing == 0, "every card turns up"); missing = 0; for (int i = 0; i < kDiaryLines; ++i) if (! lines[i]) { ++missing; std::printf ("never in the diary: line %d\n", i); } check (missing <= 1, "everything in the diary happens"); }
    {   // no cards when they're turned off; every card can be played under
        Rules q = k; q.cards = 0; auto h = std::make_unique<House>(); h->reset (5, Memory(), q); for (int s = 0; s < 6400; ++s) { Events e; h->step (q, *none, e); } check (h->shown < 0, "no cards at 0"); Log l; l.add ({ 200, qCard, 15, 0, 100, 0 }); q.obey = 100; h->reset (5, Memory(), q); for (int s = 0; s < 800; ++s) { Events e; h->step (q, l, e); } check (h->shown >= 0, "asking for a card gets one");
        for (float ob : { 0.0f, 100.0f }) { Rules z = k; z.obey = ob; z.temper = 0; Log m; for (int s = 64; s < 3000; s += 64) m.add ({ s, qLoop, 15, 0, 100, 0 }); int yes = 0, no = 0; h->reset (5, Memory(), z); for (int s = 0; s < 3000; ++s) { Events e; h->step (z, m, e); if (s >= 64 && s % 64 == 0) for (auto& r : h->p) { yes += r.say == sYes; no += r.say == sNo; } } check (ob > 50 ? no == 0 && yes > 80 : yes == 0 && no > 40, "obedience " + std::to_string (ob) + " " + std::to_string (yes) + " " + std::to_string (no)); }
        Rules z = k; z.obey = 100; z.temper = 0; Log m; m.add ({ 200, qNote, 15, 64, 100, 0 }); h->reset (5, Memory(), z); for (int s = 0; s < 900; ++s) { Events e; h->step (z, m, e); } check (h->key == 4, "the house takes up a key two people agree on");
        // the cat's own dice: a good cat and a bad one leave the first bars of everyone else's music alone
        z = k; z.cat = 0; auto a = std::make_unique<House>(), b = std::make_unique<House>(); a->reset (3, Memory(), z); z.cat = 1; b->reset (3, Memory(), z); bool eq = true; for (int s = 0; s < 64; ++s) { Events x, y; z.cat = 0; a->step (z, *none, x); z.cat = 1; b->step (z, *none, y); eq &= hash (x) == hash (y); } check (eq, "the cat has his own dice");
    }
    {   // memory
        Rules q = k; q.temper = 100; q.social = 90; auto h = std::make_unique<House>(); h->reset (4, Memory(), q); for (int s = 0; s < 300 * 16; ++s) { Events e; h->step (q, *none, e); } const auto m = h->remember(); float sum = 0; for (auto& r : m.bond) for (float v : r) sum += std::abs (v); check (sum > 0.3f && m.night == 2, "feelings are carried over"); check (m.hasLoop[0] || m.hasLoop[1] || m.hasLoop[2] || m.hasLoop[3], "loops are remembered"); check (m.warm[0] != 0.5f || m.warm[1] != 0.5f || m.warm[2] != 0.5f || m.warm[3] != 0.5f, "so is the cat's favourite seat");
        const auto t = std::chrono::steady_clock::now(); h->reset (1, Memory(), k); for (int s = 0; s < 16000; ++s) { Events e; h->step (k, *none, e); } std::printf ("fast-forward 1000 bars: %.2f ms, a house is %d bytes\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t).count(), (int) sizeof (House));
    }
    for (int hs = 0; hs < 4; ++hs)
    {
        const Rules rs[4] = { {}, { 60, 75, 25, 8, 18, 22, 30, 5, 1, 1 }, { 50, 60, 30, 15, 30, 35, 45, 9, 4, 2 }, { 20, 20, 90, 100, 60, 55, 80, 7, 5, 2 } }; const double bpm[4] = { 66, 54, 60, 72 }; auto r = render (21 + (uint32_t) hs, rs[hs], *none, 48, bpm[hs], 48000, 6, hs == 2 ? 0.68f : 0.3f); float pk, db; level (r.L, pk, db); bool fin = true; for (float v : r.L) fin &= std::isfinite (v);
        std::printf ("day %d: peak %.2f, %.1f dB rms, %.1f %% of a core", hs, pk, db, r.load * 100); for (int i = 0; i < kParts; ++i) { float a, d; level (r.solo[i], a, d); std::printf (" | %s %.2f %.1f", i < 4 ? kCast[i].name : "Shore", a, d); } std::printf ("\n"); check (fin && pk <= 0.95f && db > -34 && db < -12, "sound is finite and in range");
    }
    for (double sr : { 44100.0, 88200.0, 96000.0, 192000.0 }) { auto r = render (21, k, *none, 8, 66, sr, 24); float pk, db; level (r.L, pk, db); std::printf ("%.0f Hz: peak %.2f, %.1f dB, %.1f %%\n", sr, pk, db, r.load * 100); check (std::isfinite (db) && pk < 1 && db > -40, "works at every rate"); }
    if (argc > 2 && std::string (argv[1]) == "--demo") { const int bars = argc > 3 ? std::atoi (argv[3]) : 48; auto r = render (argc > 4 ? (uint32_t) std::atoi (argv[4]) : 21, k, *none, bars, 66); wav (argv[2], r.L, r.R, 48000); }
    std::printf ("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
