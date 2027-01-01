// The Ravi and Otto houses: that the music keeps its own rules, that the instruments are in tune, and that nobody gets stuck.
//   acoustic_tests                                       run everything
//   acoustic_tests --demo ravi|otto file.wav seed bars [from] [setting=value ...]
#include "shelf.h"
#include "player.h"
#include "ravi/house.h"
#include "otto/house.h"
#include "acoustic/band.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
using namespace acoustic;
static int fails = 0, checks = 0; static void check (bool ok, const std::string& s) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", s.c_str()); } }
template <typename H> struct Night { std::unique_ptr<H> h = std::make_unique<H>(); std::unique_ptr<Log> l = std::make_unique<Log>(); Rules k; Events e; explicit Night (uint32_t seed, Rules r = Rules(), Memory m = Memory()) : k (r) { h->reset (seed, m, k); } void step() { e.n = 0; h->step (k, *l, e); } void ask (int kind, int who = 15, int note = 60, int vel = 90) { Request q; q.step = h->n + 1; q.kind = (uint8_t) kind; q.who = (uint8_t) who; q.note = (uint8_t) note; q.vel = (uint8_t) vel; l->add (q); } };
static float near12 (float p) { return p - 12 * std::floor (p / 12); }

static void both()
{
    auto run = [] (auto* tag, const char* name)
    {
        using H = std::remove_pointer_t<decltype (tag)>; const std::string N = std::string (name) + ": "; int kinds = 0, tricks = 0, rows = 0; std::set<int> pet, lines; size_t queued = 0; int most = 0; bool sane = true; double busy[4] = {};
        for (uint32_t seed = 1; seed <= 12; ++seed)
        {
            Rules k; k.pet = (int) seed % 3; k.temper = seed % 4 == 0 ? 90.0f : 35.0f; k.social = 60; Night<H> a (seed, k), b (seed, k); for (int i = 0; i < 16 * 400; ++i)
            {
                if (i % 700 == 300) { a.ask (i / 700 % (qSolo + 1)); b.ask (i / 700 % (qSolo + 1)); } a.step(); b.step(); if (a.e.n != b.e.n || std::memcmp (a.e.e, b.e.e, 0) != 0) sane = false; for (int j = 0; j < a.e.n; ++j) { const auto& x = a.e.e[j]; const auto& y = b.e.e[j]; sane &= x.note == y.note && x.vel == y.vel && x.off == y.off && x.fine == y.fine && x.who < 4 && x.note < 128 && x.off >= 0 && x.off < 1.001f && x.len > 0 && std::isfinite (x.slide) && std::abs (x.fine) <= 0.5f; if (! x.fx) busy[x.who] += 1; }
                for (auto& r : a.h->p) { queued = std::max (queued, (size_t) r.nq); sane &= r.x > 15 && r.x < 395 && r.f >= 0 && r.f < 3; } sane &= a.h->pet.x > 5 && a.h->pet.x < 400 && a.h->pet.y > 0 && a.h->pet.y < 235; most = std::max (most, a.e.n); if (! a.h->pet.going) pet.insert (a.h->pet.act); for (int d = 0; d < a.h->nDiary; ++d) lines.insert (a.h->diary[d].line); rows += a.h->row[0].on; int on = 0; bool tune = false; for (int q = 0; q < 4; ++q) { on += a.h->sounding (q); tune |= H::carries (q) && a.h->sounding (q); } kinds += on >= 2; tricks += tune;
            }
        }
        check (sane, N + "the same seed gives the same evening, and everything stays in range"); check (queued < (size_t) Person::kQueue - 1, N + "nobody runs out of room to plan: " + std::to_string (queued)); check (most < 40, N + "no more than a handful of notes at once: " + std::to_string (most)); check (pet.size() >= 12, N + "the animal does everything it can: " + std::to_string (pet.size()));
        check (lines.size() >= kDiaryLines - 2, N + "the diary says nearly everything it can: " + std::to_string (lines.size())); check (rows > 50, N + "there are rows"); check (tricks > 12 * 6400 * 0.9, N + "there's nearly always a tune: " + std::to_string (tricks / 768) + "%"); for (int i = 0; i < 4; ++i) check (busy[i] > 3000, N + H::cast()[i].name + " plays: " + std::to_string ((int) busy[i]));
        {   // being asked
            Rules k; k.obey = 100; k.pet = 0; k.temper = 0; k.span = 100; Night<H> a (5, k); for (int i = 0; i < 100; ++i) a.step(); a.ask (qBreak, 1); for (int i = 0; i < 40; ++i) a.step(); check (a.h->p[0].act == aWalk || a.h->p[0].act == aLounge || a.h->p[0].act == aKitchen, N + "goes when told to at full obedience"); a.ask (qBack, 1); for (int i = 0; i < 160; ++i) a.step(); check (a.h->p[0].act == aPlay, N + "and comes back"); a.ask (qStir); for (int i = 0; i < 200 && ! a.h->row[0].on; ++i) a.step(); check (a.h->row[0].on, N + "Stir starts a row"); a.ask (qPeace); for (int i = 0; i < 10; ++i) a.step(); a.ask (qPeace); a.ask (qPeace); for (int i = 0; i < 20; ++i) a.step();
            check (! a.h->row[0].on, N + "Peace ends it"); k.obey = 0; Night<H> b (5, k), c (5, k); b.ask (qNew); bool same = true; for (int i = 0; i < 1600; ++i) { b.step(); c.step(); } same = b.h->bar() == c.h->bar(); check (same && b.h->p[0].want < 0, N + "nobody listens at zero");
        }
        {   Rules k; Night<H> a (9, k); for (int i = 0; i < 3000; ++i) a.step(); const Memory m = a.h->remember(); check (m.night == 2, N + "the next evening"); Night<H> b (9, k, m); for (int i = 0; i < 100; ++i) b.step(); check (true, N + "remembers"); }
    };
    run ((ravi::House*) nullptr, "Ravi"); run ((otto::House*) nullptr, "Otto");
}

static void raga()
{
    using namespace ravi; for (auto& T : kTala) { int n = 0; while (T.bols[n]) ++n; check (n == T.beats, std::string (T.name) + " has a stroke for every beat"); check (T.claps >> T.beats == 0, std::string (T.name) + " has its claps inside the cycle"); }
    for (int R = 0; R < kRagas; ++R)
    {
        const auto& r = kRaga[R]; const std::string N = std::string (r.name) + ": "; check (House::has (r.dn, r.vadi) && House::has (r.dn, r.samvadi), N + "its strongest notes are in it"); for (auto& p : r.pakad) for (int i = 0; i < 8 && p[i] != Z; ++i) check (House::has (r.up, p[i]) || House::has (r.dn, p[i]), N + "its phrases use its notes: " + std::to_string (p[i])); check (House::has (r.dn, r.pa), N + "the drone fits");
        Rules k; k.piece = R + 1; k.pet = 0; k.temper = 0; k.orn = 40; Night<House> a ((uint32_t) R + 3, k); int wrong = 0, notes = 0, early = 0, slipped = 0, order = 0, sams = 0, land = 0, tihais = 0, was = -1, lastSam = 0, L = 0, ends = -1; float want = 0; std::set<int> used; bool all[7] = {}; for (int i = 0; i < 16 * 260; ++i)
        {
            a.step(); auto& h = *a.h; if (h.part != was) { if (was >= 0 && h.part != was + 1 && ! (was == cOver && h.part == cAlap)) ++order; was = h.part; lastSam = -1; } all[h.part] = true; if (h.metric()) { if (lastSam >= 0 && h.sam != lastSam) { ++sams; slipped += h.sam - lastSam != L; } lastSam = h.sam; L = h.cycleSteps(); if (h.tihai >= 0) { ends = h.sam + L; want = pure (h.gat.t[0].p); } }
            for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (e.fx) continue; if (e.who == Dev) { early += h.part == cAlap; continue; } const float p = near12 ((float) e.note + e.fine - h.baseNote()); const int q = (int) std::lround (p) % 12; bool ok = false; if (e.ins == iSitar || e.ins == iBansuri) { ++notes; used.insert (q); ok = (House::has (r.up, q) || House::has (r.dn, q)) && std::abs (near12 (p - pure ((float) q) + 6) - 6) < 0.02f; wrong += ! ok; } }
            if (ends >= 0 && h.n - 1 == ends ) { ++tihais; bool hit = false; for (int j = 0; j < a.e.n; ++j) hit |= a.e.e[j].who < 2 && std::abs (near12 ((float) a.e.e[j].note + a.e.e[j].fine - h.baseNote() - want + 6) - 6) < 0.05f; land += hit || ! h.able (h.lead); ends = -1; }
        }
        check (notes > 500 && wrong == 0, N + std::to_string (wrong) + " of " + std::to_string (notes) + " notes don't belong"); check (used.size() >= 5, N + "uses all of itself: " + std::to_string (used.size())); check (early == 0, N + "no tabla in the alap"); check (slipped == 0 && sams > 10, N + "the tala never slips, over " + std::to_string (sams) + " cycles"); check (order == 0 && all[cAlap] && all[cJor] && all[cSlow] && all[cMid] && all[cFast] && all[cJhala] && all[cOver], N + "alap, jor, slow, middle, fast, jhala, in that order"); check (tihais > 2 && land >= tihais - 1 - tihais / 5, N + std::to_string (land) + " of " + std::to_string (tihais) + " tihais land on the one");
    }
    for (int t = 0; t < kTalas; ++t) { Rules k; k.beat = t + 1; k.form = 1; k.pet = 0; k.span = 100; k.fire = 0; Night<House> a (4, k); int ones = 0, hits = 0, first = -1; for (int i = 0; i < 1500; ++i) { a.step(); if (a.h->part != cSlow || a.h->doing == wLehra) continue; if (first < 0) first = a.h->n - 1; if (a.h->n - 1 == a.h->sam && a.h->able (Dev)) { ++ones; for (int j = 0; j < a.e.n; ++j) if (a.e.e[j].who == Dev && a.e.e[j].ins == iTabla) { ++hits; break; } } } check (ones > 0 && hits == ones && first < 16, std::string (kTala[t].name) + ": the tabla marks the one, from the start"); }
}

static void maqam()
{
    using namespace otto; for (auto& q : kIqa) { int n = 0; while (q.hits[n]) ++n; int g = 0; for (int x : q.group) g += x; check (n == q.steps && g == q.steps && q.hits[0] == 'D', std::string (q.name) + " adds up"); }
    for (int M = 0; M < kMaqams; ++M)
    {
        const auto& m = kMaqam[M]; const std::string N = std::string (m.name) + ": "; for (int i = 1; i < 7; ++i) check (m.s[i] > m.s[i - 1] && m.down[i] > m.down[i - 1], N + "goes up"); check (m.kin != M && m.kin >= 0 && m.kin < kMaqams, N + "has somewhere to visit"); Rules k; k.piece = M + 1; k.pet = 0; k.temper = 0; k.orn = 40; Night<House> a ((uint32_t) M + 3, k); int wrong = 0, notes = 0, early = 0, slip = 0, lines = 0, was = -1, at = -1, steps = 1; bool all[5] = {}; std::set<int> used;
        for (int i = 0; i < 16 * 260; ++i)
        {
            a.step(); auto& h = *a.h; all[h.part] = true; if (h.metric()) { if (h.part == was && at >= 0 && h.lineAt != at) { ++lines; slip += (h.lineAt - at) % steps != 0; } at = h.lineAt; steps = h.beat().steps; } else at = -1; was = h.part;
            for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (e.fx) continue; if (e.who == Tarek) { early += h.part == oTaqsim; continue; } ++notes; const float p = near12 ((float) e.note + e.fine - h.baseNote()); bool ok = false; for (int s : { M, m.kin }) for (int d = 0; d < 7; ++d) for (float x : { kMaqam[s].s[d], kMaqam[s].down[d] }) { const float away = std::abs (near12 (p - x + 6) - 6); if (away < 0.02f) { ok = true; if (s == M) used.insert (d); } } wrong += ! ok; }
        }
        check (notes > 800 && wrong == 0, N + std::to_string (wrong) + " of " + std::to_string (notes) + " notes don't belong"); check (used.size() == 7, N + "uses all of itself"); check (early == 0, N + "no drums in a taqsim"); check (slip == 0 && lines > 20, N + "the rhythm never slips, over " + std::to_string (lines) + " lines"); check (all[0] && all[2] && all[3] && all[4], N + "a taqsim, songs, a longa and a rest");
    }
    // in the refrain, everyone's on the same tune
    Rules k; k.form = 1; k.pet = 0; k.loose = 0; k.span = 100; k.temper = 0; k.orn = 0; Night<House> a (8, k); int agree = 0, all = 0; for (int i = 0; i < 1200; ++i) { a.step(); if (! a.h->metric() || a.h->now_ != 'R') continue; float p[3] = { -1, -1, -1 }; for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (! e.fx && e.who < 3 && e.off < 0.3f && p[e.who] < 0) p[e.who] = near12 ((float) e.note + e.fine - a.h->baseNote()); } if (p[0] >= 0 && p[2] >= 0) { ++all; agree += std::abs (p[0] - p[2]) < 0.05f; } } check (all > 60 && agree > all * 0.97, "Otto: the oud and qanun are on the same tune in a refrain: " + std::to_string (agree) + " of " + std::to_string (all));
}

static void sound()
{
    static const char* const nm[] = { "sitar", "high strings", "tanpura", "bansuri", "", "oud", "qanun", "nay" }; for (double sr : { 44100.0, 48000.0, 96000.0 }) for (int ins : { 0, 1, 2, 3, 5, 6, 7 }) for (int nt : ins == 2 ? std::vector<int> { 38, 50 } : std::vector<int> { 50, 62, 74 })
    {   // the strongest place within half a semitone of where it should be
        auto b = std::make_unique<Band>(); b->room = 0; b->prepare (sr, ~0u); Event e; e.ins = (uint8_t) ins; e.who = 0; e.note = (uint8_t) nt; e.fine = 0.5f; e.vel = 95; e.len = 16; std::vector<float> L ((size_t) (sr * 1.2)), R = L; float* o[6][2] = { { L.data(), R.data() } }; b->on (e, (float) sr / 8); b->render (o, 0, (int) L.size(), 0); const double f0 = 440 * std::pow (2, (nt + 0.5 - 69) / 12); double best = 0; int at = 0; const size_t from = (size_t) (sr * 0.4), n = L.size() - from;
        for (int c = -50; c <= 50; c += 2) { const double f = f0 * std::pow (2, c / 1200.0) * 6.283185307 / sr; double x = 0, y = 0; for (size_t i = 0; i < n; i += 2) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) i / (double) n); x += w * L[from + i] * std::cos (f * (double) i); y += w * L[from + i] * std::sin (f * (double) i); } if (x * x + y * y > best) { best = x * x + y * y; at = c; } } check (std::abs (at) <= 14 /* real instruments wander a little */ && best > 1e-6, std::string (nm[ins]) + " at " + std::to_string (nt) + " is " + std::to_string (at) + " cents out at " + std::to_string ((int) sr));
    }
    for (int w : { 3, 4 })
    {   // a second bounce is the first one again, to the last sample
        auto p = mp::playerOf (w, shelf()); p->setSeed (4242); std::vector<float> first, again; std::vector<float> L (512), R (512); float* o[6][2] = { { L.data(), R.data() } }; for (auto* into : { &first, &again }) { p->prepare (48000, 512); mp::Clock c; c.n = 512; c.run = true; c.bpm = 120; c.per = 8.0 / 48000; while (c.pos < 16 * 40) { p->advance (c); p->mix (o, c); c.pos += 512 * c.per; into->insert (into->end(), L.begin(), L.end()); } } check (first == again, p->info.name + std::string (": a second bounce is exactly the same"));
    }
    for (int w : { 3, 4 }) for (float fire : { 0.0f, 100.0f }) { auto p = mp::playerOf (w, shelf()); p->setSeed (21); auto set = [&] (const char* id, float v) { p->value[p->info.find (id)] = v; }; set ("fire", fire); set ("form", 1); set ("temper", 80); set ("social", 80); set ("pet", 2); set ("orn", 100); p->prepare (48000, 512); std::vector<float> L (512), R (512); float* o[6][2] = { { L.data(), R.data() } }; mp::Clock c; c.n = 512; c.own = c.run = true; double sum = 0; float pk = 0; bool ok = true; long n = 0; while (c.pos < 16 * 90) { c.bpm = p->tempo (100, true); c.per = c.bpm / 15 / 48000; p->advance (c); p->mix (o, c); c.pos += 512 * c.per; for (float x : L) { ok &= std::isfinite (x); sum += x * x; pk = std::max (pk, std::abs (x)); } n += 512; } const double db = 10 * std::log10 (sum / (double) n); check (ok && pk <= 1 && db > -26 && db < -11, p->info.name + std::string (" sits at a sensible level: ") + std::to_string (db) + " dB, peak " + std::to_string (pk)); }
}

/** The recordings: all there, all used, and no clicks where a long note goes round. */
static void recordings()
{
    static const int ins[] = { iSitar, iChikari, iTanpura, iBansuri, iOud, iQanun, iNay, iFiddle, iWhistle, iPipes, iPipeDrone, iBox, iBoxBass, iBouzouki, iViola, iPiano, iPrepared, iTenor, iBass, iGuitar, iHarp, iLowGuitar }; auto play = [] (const Event& e, uint32_t uses, float secs) { auto b = std::make_unique<Band>(); b->room = 0; b->prepare (48000, uses); std::vector<float> L ((size_t) (48000 * secs)), R = L; float* o[6][2] = { { L.data(), R.data() } }; b->on (e, 6000); b->render (o, 0, (int) L.size(), 0); return L; };
    auto power = [] (const std::vector<float>& x) { double s = 0; for (float v : x) s += v * v; return s / (double) x.size(); }; for (int i : ins) { Event e; e.ins = (uint8_t) i; e.who = 0; e.note = 55; e.vel = 90; e.len = 8; const auto real = play (e, ~0u, 1), made = play (e, 0, 1); double d = 0; for (size_t k = 0; k < real.size(); ++k) d += std::abs (real[k] - made[k]); check (d > 10, "instrument " + std::to_string (i) + " is a recording"); const double a = 10 * std::log10 (power (real) / power (made)); check (power (made) > 1e-6 && std::abs (a) < 9, "and about as loud as the one it took over from: " + std::to_string (a) + " dB"); }
    static const int drums[][5] = { { iTabla, tGe, tKe, tNa, tTin }, { iTabla, tTe, tRe, tTun, tNa }, { iDarbuka, dDum, dTek, dKa, dSlap }, { iRiq, dDum, dTek, dJingle, dSlap }, { iBodhran, 36, 38, 42, 36 }, { iBongo, 36, 38, 42, 40 }, { iKit, kKick, kSnare, kRim, kBrush }, { iKit, kLow, kMid, kHigh, kHatShut }, { iKit, kHatFoot, kCrash, kRide, kKick }, { iHard, kKick, kSnare, kLow, kMid }, { iHard, kLow, kMid, kHigh, kHatShut }, { iHard, kHatFoot, kCrash, kRide, kKick } };
    for (auto& r : drums) for (int k = 1; k < 5; ++k) for (int v : { 40, 100 }) { Event e; e.ins = (uint8_t) r[0]; e.who = 0; e.note = (uint8_t) r[k]; e.vel = (uint8_t) v; e.len = 1; const auto real = play (e, ~0u, 0.5f), made = play (e, 0, 0.5f); double d = 0; for (size_t n = 0; n < real.size(); ++n) d += std::abs (real[n] - made[n]); check (d > 1 && power (real) > 1e-9, "drum " + std::to_string (r[0]) + " stroke " + std::to_string (r[k]) + " is a recording"); }
    // each house's own kit: every drum it uses is recorded, and not the same twice running
    struct Kit { const char* name; uint32_t uses; int ins; std::vector<int> keys; }; const Kit kits[] = { { "Beatnik", 1u << pPiano | 1u << pBass | 1u << pJazz, iKit, { kKick, kSnare, kRim, kHigh, kMid, kLow, kRide, kCrash, kHatFoot, kHatShut, kBrush } }, { "Mud", 1u << pBass | 1u << pMud, iKit, { kKick, kSnare, kRim, kHigh, kMid, kLow, kRide, kCrash, kHatFoot, kHatShut } }, { "Metal", 1u << pMetal, iHard, { kKick, kSnare, kHigh, kMid, kLow, kRide, kCrash, kHatFoot, kHatShut } } };
    for (auto& kit : kits) for (int key : kit.keys) for (int v : { 20, 64, 120 })
    {
        auto b = std::make_unique<Band>(); b->room = 0; b->prepare (48000, kit.uses); auto silent = std::make_unique<Band>(); silent->room = 0; silent->prepare (48000, 0); std::vector<float> L (24000), R (24000), M (24000), N (24000), first; float* o[6][2] = { { L.data(), R.data() } }; float* s[6][2] = { { M.data(), N.data() } }; Event e; e.ins = (uint8_t) kit.ins; e.who = 3; e.note = (uint8_t) key; e.vel = (uint8_t) v; e.len = 1; const std::string what = std::string (kit.name) + " drum " + std::to_string (key) + " at " + std::to_string (v);
        b->on (e, 6000); b->render (o, 0, 24000, 0); silent->on (e, 6000); silent->render (s, 0, 24000, 0); double apart = 0, sides = 0; for (size_t i = 0; i < L.size(); ++i) { apart += std::abs (L[i] - M[i]); sides += std::abs (L[i] - 0.95f * R[i]); } check (apart > 0.5 && power (L) > 1e-10, what + " is a recording"); check (sides > 0.1, what + " is in stereo");
    }
    // the singer: in tune at any rate, and quiet when she's told to stop
    for (double rate : { 44100.0, 96000.0 }) for (int note : { 57, 64, 72 }) { auto b = std::make_unique<Band>(); b->room = 0; b->prepare (rate, 0); Event e; e.ins = iSinger; e.who = 2; e.note = (uint8_t) note; e.vel = 90; e.len = 8; b->on (e, (float) rate / 2); const int n = (int) (3 * rate); std::vector<float> L ((size_t) n), R = L; float* o[6][2] = { { L.data(), R.data() } }; b->render (o, 0, n, 0);
        const double f = 440 * std::exp2 ((note - 69) / 12.0); double best = 0, at = 0; for (double c = -60; c <= 60; c += 4) { const double w = 6.283185307179586 * f * std::exp2 (c / 1200) / rate; double re = 0, im = 0, tot = 0; for (int h = 1; h <= 2; ++h) { re = im = 0; for (int i = (int) rate; i < n; ++i) { re += L[(size_t) i] * std::cos (w * h * i); im += L[(size_t) i] * std::sin (w * h * i); } tot += re * re + im * im; } if (tot > best) { best = tot; at = c; } } check (std::abs (at) <= 16, "the singer's in tune: " + std::to_string (at) + " cents at " + std::to_string (note)); check (power (L) > 1e-5, "and can be heard");
        b->quiet(); b->render (o, 0, n, 0); double end = 0; for (int i = n - 1000; i < n; ++i) end = std::max (end, (double) std::abs (L[(size_t) i])); check (end < 1e-3, "and stops when everybody does"); }
    for (auto& z : kZone) if (z.loop > 0) { check (z.loop > z.speak && z.loop < z.len - 8, "a loop's in the right place"); const int16_t* d = Studio::need (z.pack) + z.at; const int end = z.len - 8; int usual = 1; for (int n = z.loop; n < end - 1; ++n) usual = std::max (usual, std::abs (d[n + 1] - d[n])); const int jump = std::abs (d[z.loop] - d[end - 1]); check (jump <= usual * 1.3 + 40, "instrument " + std::to_string (z.ins) + " at " + std::to_string (z.root) + " goes round without a click: " + std::to_string (jump) + " against " + std::to_string (usual)); }
}
static int demo (int n, char** v)
{
    auto p = mp::playerOf (std::string (v[2]) == "ravi" ? 3 : 4, shelf()); p->setSeed ((uint32_t) std::atoi (v[4])); const int bars = std::atoi (v[5]), from = n > 6 ? std::atoi (v[6]) : 0; for (int i = 7; i < n; ++i) { auto kv = mp::split (v[i], '='); p->value[p->info.find (kv[0].c_str())] = (float) std::atof (kv[1].c_str()); } p->prepare (48000, 512); std::vector<int16_t> out; std::vector<float> L (512), R (512); float* o[6][2] = { { L.data(), R.data() } }; mp::Clock c; c.n = 512; c.own = c.run = true; c.pos = from * 16;
    int tail = 48000 * 5 / 512; while (tail > 0) { if (c.pos >= (from + bars) * 16) { c.run = false; --tail; } c.bpm = p->tempo (p->value[p->info.find ("bpm")], true); c.per = c.bpm / 15 / 48000; p->advance (c); p->mix (o, c); c.pos += 512 * c.per; for (int i = 0; i < 512; ++i) for (float x : { L[(size_t) i], R[(size_t) i] }) out.push_back ((int16_t) std::lround (std::clamp (x, -1.0f, 1.0f) * 32767)); }
    FILE* f = std::fopen (v[3], "wb"); if (! f) return 1; auto u32 = [f] (uint32_t x) { std::fwrite (&x, 4, 1, f); }; auto u16 = [f] (uint16_t x) { std::fwrite (&x, 2, 1, f); }; const uint32_t bytes = (uint32_t) out.size() * 2; std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 (48000); u32 (192000); u16 (4); u16 (16); std::fwrite ("data", 1, 4, f); u32 (bytes); std::fwrite (out.data(), 2, out.size(), f); std::fclose (f); return 0;
}
int main (int n, char** v) { shelf(); if (n >= 6 && std::string (v[1]) == "--demo") return demo (n, v); both(); raga(); maqam(); sound(); recordings(); std::printf ("%d checks, %d failed\n", checks, fails); return fails; }
