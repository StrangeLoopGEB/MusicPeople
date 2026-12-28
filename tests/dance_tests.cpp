// Engine checks: the same night twice, starting anywhere, requests, memory, and what the band sounds like on paper.
#include "dance/synth.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using namespace dance;
static int fails = 0, checks = 0;
static void check (bool ok, const std::string& what) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", what.c_str()); } }
static uint64_t hash (const Events& e) { uint64_t h = 1469598103934665603ull; for (int i = 0; i < e.n; ++i) { const auto& x = e.e[i]; for (uint64_t v : { (uint64_t) x.step, (uint64_t) x.who, (uint64_t) x.note, (uint64_t) x.vel, (uint64_t) (x.off * 1000), (uint64_t) (x.len * 1000), (uint64_t) (x.cut) }) h = (h ^ v) * 1099511628211ull; } return h; }

static void wav (const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb"); if (! f) return; const uint32_t n = (uint32_t) L.size() * 4, r = (uint32_t) sr, br = r * 4, sz = n + 36, sixteen = 16; const uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&sz, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f); std::fwrite (&sixteen, 4, 1, f); std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f); std::fwrite (&r, 4, 1, f); std::fwrite (&br, 4, 1, f); std::fwrite (&ba, 2, 1, f); std::fwrite (&bits, 2, 1, f); std::fwrite ("data", 1, 4, f); std::fwrite (&n, 4, 1, f);
    for (size_t i = 0; i < L.size(); ++i) { const int16_t s[2] = { (int16_t) std::lround (std::clamp (L[i], -1.0f, 1.0f) * 32767), (int16_t) std::lround (std::clamp (R[i], -1.0f, 1.0f) * 32767) }; std::fwrite (s, 2, 2, f); }
    std::fclose (f);
}
struct Result { std::vector<float> L, R; std::vector<float> solo[kParts]; double load = 0; };
static Result render (uint32_t seed, const Rules& k, const Log& log, int bars, double bpm, int only = -1, double sr = 48000, int from = 0, uint32_t* words = nullptr)
{
    auto h = std::make_unique<House>(); h->reset (seed, Memory(), k); auto b = std::make_unique<Band>(); b->prepare (sr); for (int i = 0; i < kParts; ++i) if (only >= 0 && i != only) b->level[i] = 0;
    b->prepare (sr); const double sps = sr * 15 / bpm; const int total = (int) (bars * 16 * sps); Result r; r.L.assign ((size_t) total, 0); r.R = r.L; for (auto& s : r.solo) s = r.L; std::vector<float> dump ((size_t) total);
    std::vector<std::pair<int, Event>> q; Events junk; for (int s = 0; s < from * 16; ++s) { junk.n = 0; h->step (k, log, junk); }
    while (h->tick < (int64_t) (from + bars) * 192) { Events e; h->step (k, log, e); for (int i = 0; i < e.n; ++i) { q.push_back ({ (int) ((e.e[i].at - from * 16) * sps), e.e[i] }); if (words && e.e[i].who == Mic) ++*words; } b->space = kGenre[h->genre].space; b->punch = kGenre[h->genre].punch; }
    std::stable_sort (q.begin(), q.end(), [] (auto& a, auto& c) { return a.first < c.first; });
    float* o[kParts + 1][2] = { { r.L.data(), r.R.data() } }; for (int i = 0; i < kParts; ++i) { o[i + 1][0] = r.solo[i].data(); o[i + 1][1] = dump.data(); }
    const auto t0 = std::chrono::steady_clock::now(); int at = 0; for (auto& [t, e] : q) { const int to = std::min (t, total); if (to > at) { b->render (o, at, to, (float) sps); at = to; } b->on (e, (float) sps * e.scale); } b->render (o, at, total, (float) sps);
    r.load = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (total / sr); return r;
}
static void level (const std::vector<float>& x, float& peak, float& db) { double s = 0; peak = 0; for (float v : x) { peak = std::max (peak, std::abs (v)); s += v * v; } db = (float) (10 * std::log10 (s / (double) x.size() + 1e-12)); }

int main (int argc, char** argv)
{
    Rules k; auto none = std::make_unique<Log>(); auto log = std::make_unique<Log>();
    { Rng g; g.seed (3); for (int s = 40; s < 5000; s += g.i (20, 90)) log->add ({ s, (uint8_t) g.i (0, kAsks - 1), (uint8_t) g.i (1, 15), (uint8_t) g.i (40, 70), (uint8_t) g.i (20, 127), (uint8_t) (s & 1) }); }
    {   // same seed, same night; another seed, another night; and picking up from a copy part way through
        auto a = std::make_unique<House>(), b = std::make_unique<House>(), c = std::make_unique<House>(); a->reset (7, Memory(), k); b->reset (7, Memory(), k); c->reset (8, Memory(), k); bool same = true; int differ = 0; std::unique_ptr<House> copy;
        for (int s = 0; s < 6000; ++s) { Events x, y, z; if (s == 3001) copy = std::make_unique<House> (*a); a->step (k, *log, x); b->step (k, *log, y); c->step (k, *log, z); same &= hash (x) == hash (y); differ += hash (x) != hash (z); if (copy) { Events w; copy->step (k, *log, w); same &= hash (w) == hash (x); } }
        check (same, "same seed gives the same night"); check (differ > 1000, "another seed gives another night: " + std::to_string (differ) + " of 6000 steps");
    }
    for (int hs = 0; hs < 4; ++hs)
    {
        const Rules rs[4] = { { 55, 45, 50, 45, 50, 55, 10, 9, 0, gTechno, 50, 50 }, { 40, 80, 30, 30, 70, 85, 0, 4, 1, gHard, 80, 100, 132 }, { 70, 70, 40, 8, 35, 30, 24, 5, 2, gTripHop, 100, 30, 132 }, { 20, 20, 90, 100, 60, 60, 8, 7, 3, gDnb, 60, 80 } };
        int seen[kGenres] = {}, visits = 0, lit = 0, sung = 0, told = 0, slip = 0; int bars = 0, silent = 0, thin = 0, rows = 0, on[kPeople] = {}, bad = 0, most = 0; double notes = 0;
        for (uint32_t seed = 1; seed <= 12; ++seed)
        {
            auto h = std::make_unique<House>(); h->reset (seed, Memory(), rs[hs]);
            for (int s = 0; s < 300 * 16; ++s)
            {
                bool was = h->row[0].on; Events e; h->step (rs[hs], seed % 2 ? *none : *log, e); rows += h->row[0].on && ! was; notes += e.n; most = std::max (most, e.n);
                for (int i = 0; i < e.n; ++i) bad += e.e[i].step != s || (e.e[i].who == Mic && e.e[i].note >= kWords) || e.e[i].at < 0 || e.e[i].len <= 0 || e.e[i].off < 0 || e.e[i].off > 2.6f || e.e[i].note > 127 || ! std::isfinite (e.e[i].cut);
                for (auto& r : h->p) bad += ! (r.x >= 20 && r.x <= 392) || r.f < 0 || r.f > 2 || r.nw < 0 || r.nw > 8;
                for (auto& q : h->guest) if (q.who >= 0) bad += ! (q.x >= -15 && q.x <= 392) || q.f < 0 || q.f > 2 || q.nw > 8;
                if (s % 64 == 63 && h->tick % 192) ++slip;
                for (int i = 0; i < e.n; ++i) sung += e.e[i].who == Mic;
                if (s % 16 == 15) { ++bars; ++seen[h->genre]; visits += h->guests(); lit += h->lights; for (int i = 0; i < h->nDiary; ++i) told += h->diary[i].line == dTold && h->diary[i].bar == h->songBar(); int c = 0; for (int i = 0; i < kPeople; ++i) { const bool x = h->sounding (i); on[i] += x; c += x; } silent += c == 0; thin += c < 2; }
            }
        }
        std::printf ("house %d: %d bars, silent %d, one person %d, rows %d, playing %d %d %d %d %%, %.1f notes a bar, busiest step %d, %.1f guests, lights on %d %%, %d words, told what to play %d times\n   ", hs, bars, silent, thin, rows, 100 * on[0] / bars, 100 * on[1] / bars, 100 * on[2] / bars, 100 * on[3] / bars, notes / bars, most, (double) visits / bars, 100 * lit / bars, sung, told); for (int i = 0; i < kGenres; ++i) std::printf (" %s %d%%", kGenre[i].brief, 100 * seen[i] / bars); std::printf ("\n"); check (slip == 0, "whatever the speed, every four bars land on a DAW bar line"); int kinds = 0; for (int v : seen) kinds += v > 0; check (kinds >= 6, "they get through a few genres"); check (sung > 50 && lit > 0 && lit < bars && visits > bars, "guests come, sing and play with the lights");
        check (bad == 0, "nobody leaves the house and every note is sane"); check (silent == 0, "never silent"); check (thin < bars / 12, "rarely down to one"); check (most < Events::kMax, "events fit");
    }
    {   // Obedience at the ends
        for (float ob : { 0.0f, 100.0f }) { Rules q = k; q.obey = ob; q.temper = 0; q.drift = 0; q.guests = 0; Log l; for (int s = 64; s < 3000; s += 64) l.add ({ s, qIdea, 15, 0, 100, 0 }); int yes = 0, no = 0; auto h = std::make_unique<House>(); h->reset (5, Memory(), q); for (int s = 0; s < 3000; ++s) { Events e; h->step (q, l, e); if (s >= 64 && s % 64 == 0) for (auto& r : h->p) { yes += r.say == sYes; no += r.say == sNo; } } check (ob > 50 ? no == 0 && yes > 100 : yes == 0 && no > 50, "obedience " + std::to_string (ob)); }
        // two people taking up the same note moves the house
        Rules q = k; q.obey = 100; q.temper = 0; q.drift = 0; q.guests = 0; Log l; l.add ({ 200, qNote, 15, 62, 100, 0 }); auto h = std::make_unique<House>(); h->reset (5, Memory(), q); for (int s = 0; s < 900; ++s) { Events e; h->step (q, l, e); } check (h->key == 2, "the house takes up a key two people agree on");
        Log d; d.add ({ 400, qDrop, 15, 0, 100, 0 }); h->reset (9, Memory(), q); int low = 0, crash = 0; for (int s = 0; s < 640; ++s) { Events e; h->step (q, d, e); for (int i = 0; i < e.n; ++i) { if (s >= 400 && h->p[0].hold && e.e[i].who < 2 && ! e.e[i].fx) ++low; crash += s >= 400 && e.e[i].note == nCrash; } } check (low == 0 && crash >= 1, "a drop holds the drums and bass, then lands");
    }
    {   // memory: a stormy house remembers its grudges, and the next night starts from them
        Rules q = k; q.temper = 100; q.social = 90; auto h = std::make_unique<House>(); h->reset (4, Memory(), q); for (int s = 0; s < 300 * 16; ++s) { Events e; h->step (q, *none, e); }
        const auto m = h->remember(); float sum = 0; for (auto& r : m.bond) for (float v : r) sum += std::abs (v); check (sum > 0.5f && m.night == 2, "feelings are carried over"); bool sym = true; for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) sym &= m.bond[i][j] == m.bond[j][i]; check (sym, "feelings are mutual"); check (m.hasTune[0] || m.hasTune[1] || m.hasTune[2] || m.hasTune[3], "tunes are remembered");
        auto a = std::make_unique<House>(), b = std::make_unique<House>(); a->reset (11, m, q); b->reset (11, Memory(), q); int differ = 0; for (int s = 0; s < 3000; ++s) { Events x, y; a->step (q, *none, x); b->step (q, *none, y); differ += hash (x) != hash (y); } check (differ > 100, "memory changes the next night");
    }
    {   // the log
        Log l; l.add ({ 10, 1, 1, 0, 1, 1 }); l.add ({ 5, 1, 1, 0, 1, 0 }); l.add ({ 10, 2, 1, 0, 1, 0 }); check (l.r[0].step == 5 && l.r[1].kind == 1 && l.r[2].kind == 2, "requests stay in order"); check (l.dropMidi (10) && l.n == 2 && l.r[1].kind == 2, "a clip's requests can be replaced without losing yours");
        auto h = std::make_unique<House>(); h->reset (1, Memory(), k); const auto t = std::chrono::steady_clock::now(); for (int s = 0; s < 16000; ++s) { Events e; h->step (k, *none, e); } std::printf ("fast-forward 1000 bars: %.2f ms, a house is %d bytes\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t).count(), (int) sizeof (House));
    }
    for (int only = -1; only < kPeople; ++only)
    {
        auto r = render (21, k, *none, 32, 132, only, 48000, 24); float pk, db; level (r.L, pk, db); bool fin = true; for (float v : r.L) fin &= std::isfinite (v);
        std::printf ("%-6s peak %.2f, %.1f dB rms, %.1f %% of a core", only < 0 ? "All" : kCast[only].name, pk, db, r.load * 100); if (only < 0) for (int i = 0; i < kPeople; ++i) { float a, d; level (r.solo[i], a, d); std::printf (" | %s %.2f %.1f", kCast[i].name, a, d); } std::printf ("\n");
        check (fin && pk <= 1.0f && pk > 0.02f, "sound is finite and in range");
    }
    for (double sr : { 44100.0, 88200.0, 96000.0, 192000.0 }) { auto r = render (21, k, *none, 4, 132, -1, sr, 24); float pk, db; level (r.L, pk, db); std::printf ("%.0f Hz: peak %.2f, %.1f dB\n", sr, pk, db); check (std::isfinite (db) && pk < 1 && db > -30, "works at every rate"); }
    {   // each genre on its own: the tempo it settles on beside a 132 BPM DAW, and its level
        for (int G = 0; G < kGenres; ++G)
        {
            Rules q = k; q.genre = G; q.drift = 0; q.guests = 60; q.temper = 0; q.bpm = 0; const double bpm = kGenre[G].bpm; auto r2 = render (300 + (uint32_t) G, q, *none, 24, bpm, -1, 48000, 20); float pk, db; level (r2.L, pk, db); auto h = std::make_unique<House>(); q.bpm = 132; h->reset (1, Memory(), q); std::printf ("%-14s peak %.2f %.1f dB; at 132 it runs at %.0f |", kGenre[G].name, pk, db, 132.0 * 12 / h->dur); for (int i = 0; i < kParts; ++i) { float a, d; level (r2.solo[i], a, d); std::printf (" %.1f", d); } std::printf ("\n"); check (std::isfinite (db) && db > -34 && pk <= 0.93f, "every genre makes a sound");
            if (argc > 2) wav ((std::string (argv[2]) + "." + kGenre[G].brief + ".wav").c_str(), r2.L, r2.R, 48000);
        }
        // asking for a genre, and the switch by the door
        Rules q = k; q.obey = 100; q.drift = 0; q.guests = 0; q.temper = 0; Log l; l.add ({ 160, qGenre, 15, gJungle, 100, 0 }); l.add ({ 100, qLights, 15, 0, 100, 0 }); auto h = std::make_unique<House>(); h->reset (3, Memory(), q); int when = 0; for (int s = 0; s < 1200; ++s) { Events e; const bool was = h->lights; h->step (q, l, e); if (s == 100) check (h->lights != was, "the lights can be switched"); if (h->genre == gJungle && ! when) when = s / 16;  } std::printf ("asked for jungle at bar 11, the house got there at bar %d\n", when + 1); check (when > 9 && when < 30, "the house changes genre when asked");
    }
    if (argc > 2 && std::string (argv[1]) == "--demo")
    {   // a tour: a night as it comes, with a few requests and one row
        Rules q2 = k; q2.bpm = 132; q2.guests = 90; q2.drift = 90; Log l; l.add ({ 70 * 16, qDrop, 15, 0, 90, 0 }); auto r = render (21, q2, l, 128, 132); wav (argv[2], r.L, r.R, 48000);
        if (argc > 3) for (int i = 0; i < kPeople; ++i) { auto q = render (21, k, l, 40, 132, i, 48000, 16); wav ((std::string (argv[3]) + kCast[i].name + ".wav").c_str(), q.L, q.R, 48000); }
    }
    std::printf ("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
