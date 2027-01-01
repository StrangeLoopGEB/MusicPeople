// The Slainte, Dream and Beatnik houses: the music keeps its rules, the pot gets seen to, the visitors do what visitors do, and nobody gets stuck.
//   visitors_tests                                       run everything
//   visitors_tests --demo slainte|dream|beatnik|vega|mud|metal file.wav seed bars [from] [setting=value ...]
#include "shelf.h"
#include "player.h"
#include "slainte/house.h"
#include "dream/house.h"
#include "beatnik/words.h"
#include "vega/house.h"
#include "mud/house.h"
#include "metal/house.h"
#include "acoustic/band.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
using namespace acoustic;
static int fails = 0, checks = 0; static void check (bool ok, const std::string& s) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", s.c_str()); } }
template <typename H> struct Night { std::unique_ptr<H> h = std::make_unique<H>(); std::unique_ptr<Log> l = std::make_unique<Log>(); Rules k; Events e; explicit Night (uint32_t seed, Rules r) : k (r) { h->reset (seed, Memory(), k); } void step() { e.n = 0; h->step (k, *l, e); } void ask (int kind, int who = 15, int note = 60, int vel = 90) { Request q; q.step = h->n + 1; q.kind = (uint8_t) kind; q.who = (uint8_t) who; q.note = (uint8_t) note; q.vel = (uint8_t) vel; l->add (q); } };
static float near12 (float p) { return p - 12 * std::floor (p / 12); }

template <typename H> static void both (const std::string& N, std::initializer_list<int> acts, int key)
{
    std::set<int> seen; size_t queued = 0; int most = 0, rows = 0, tune = 0, total = 0, busiest = 0; bool sane = true, empty = true; double busy[4] = {}; for (uint32_t seed = 1; seed <= 12; ++seed)
    {
        Rules k; k.key = key; k.pet = (int) seed % 3; k.guests = seed == 12 ? 0.0f : seed % 2 ? 100.0f : 50.0f; k.temper = seed % 4 == 0 ? 90.0f : 35.0f; k.social = 60; Night<H> a (seed, k), b (seed, k); for (int i = 0; i < 16 * 400; ++i)
        {
            if (i % 700 == 300) { a.ask (i / 700 % kAsks); b.ask (i / 700 % kAsks); } a.step(); b.step(); sane &= a.e.n == b.e.n; for (int j = 0; j < std::min (a.e.n, b.e.n); ++j) { const auto& x = a.e.e[j]; const auto& y = b.e.e[j]; sane &= x.note == y.note && x.vel == y.vel && x.off == y.off && x.fine == y.fine && x.note < 128 && x.off >= 0 && x.off < 1.001f && x.len > 0 && std::isfinite (x.slide) && (x.fx || x.who < 4); if (! x.fx) busy[x.who] += 1; }
            for (auto& r : a.h->p) { queued = std::max (queued, (size_t) r.nq); sane &= r.x > 15 && r.x < 395; } for (auto& g : a.h->guest) if (g.here()) { seen.insert (g.act); sane &= g.x > 10 && g.x < 400 && g.f >= 0 && g.f < 3 && g.name < H::kNames; } busiest = std::max (busiest, a.h->company()); if (seed == 12) empty &= a.h->company() == 0; most = std::max (most, a.e.n); rows += a.h->row[0].on; ++total; bool any = false; for (int q = 0; q < 4; ++q) any |= H::carries (q) && a.h->sounding (q); tune += any;
        }
    }
    check (sane, N + "the same seed gives the same night, and everything stays in range"); check (queued < (size_t) Person::kQueue - 1, N + "nobody runs out of room to plan: " + std::to_string (queued)); check (most < 60, N + "not too much at once: " + std::to_string (most)); check (rows > 50, N + "there are rows"); check (tune > total * 0.9, N + "there's nearly always a tune"); check (empty, N + "nobody comes if nobody's asked"); check (busiest == kGuests, N + "a full house is " + std::to_string (busiest)); for (int i = 0; i < 4; ++i) check (busy[i] > 500, N + H::cast()[i].name + " plays: " + std::to_string ((int) busy[i])); for (int x : acts) check (seen.count (x) == 1, N + "visitors do everything they should: " + std::to_string (x));
}

static void session()
{
    using namespace slainte; const auto& B = book(); for (int i = 0; i < kTunes; ++i) for (int j = 0; j < 2; ++j)
    {
        const auto& q = B.part[i][j]; const std::string N = std::string (kTune[i].name) + (j ? ", second part: " : ", first part: "); const float bars = q.len / (kTune[i].kind == tJig ? 6.0f : kTune[i].kind == tPolka ? 4.0f : 8.0f); check (bars == 8, N + std::to_string (bars) + " bars"); int bar = 0, bars_ = 1; float at = 0; bool lines = true; const float L = q.len / 8; for (const char* s = kTune[i].part[j]; *s; ++s) if (*s == '|') { ++bars_; ++bar; } check (bars_ == 8, N + "eight bars written"); for (int n = 0; n < q.n; ++n) { lines &= std::floor (at / L + 0.001f) == std::floor ((at + q.t[n].len - 0.01f) / L); at += q.t[n].len; } check (lines, N + "every bar is full"); bool range = true; for (int n = 0; n < q.n; ++n) range &= q.t[n].p >= 57 && q.t[n].p <= 84; check (range, N + "a fiddle can reach it");
    }
    std::set<int> played; int slips = 0, parts = 0, agree = 0, both_ = 0, alone = 0, starts = 0; for (uint32_t seed = 1; seed <= 10; ++seed) { Rules k; k.key = 12; k.temper = 0; k.span = 100; k.pet = 0; k.orn = 0; k.guests = 0; Night<House> a (seed, k); int was = -1, len = 0; for (int i = 0; i < 16 * 300; ++i) { a.step(); auto& h = *a.h; played.insert (h.set[h.at]); if (h.playing()) { if (was >= 0 && h.partAt != was) { ++parts; slips += h.partAt - was != len && h.partAt - was < len; } if (h.partAt != was && h.at == 0 && h.pass == 0 && h.half == 0 && was != -1) { ++starts; int c = 0; for (int q = 0; q < 4; ++q) c += h.in[q]; alone += c == 1; } was = h.partAt; len = h.partLen; } float p[4] = { -1, -1, -1, -1 }; for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (! e.fx && (e.ins == iFiddle || e.ins == iBox) && e.off < 0.02f && h.playing() && h.kind() != tAir) p[e.who] = near12 ((float) e.note + e.fine); } if (p[Nuala] >= 0 && p[Maeve] >= 0) { ++both_; agree += p[Nuala] == p[Maeve]; } } }
    check (played.size() == kTunes, "every tune gets played: " + std::to_string (played.size())); check (slips == 0 && parts > 100, "no part is cut short, over " + std::to_string (parts)); check (both_ > 300 && agree > both_ * 0.97, "the fiddle and the box are on the same tune: " + std::to_string (agree) + " of " + std::to_string (both_)); check (alone >= starts - 1, "somebody always starts it alone: " + std::to_string (alone) + " of " + std::to_string (starts));
    for (int w = 0; w < kTunes; ++w) { Rules k; k.piece = w + 1; k.key = 12; Night<House> a (3, k); a.step(); check (a.h->set[0] == w, std::string (kTune[w].name) + " is played when it's picked"); } for (int w = 0; w < 5; ++w) { Rules k; k.beat = w + 1; k.key = 12; Night<House> a (3, k); a.step(); check (a.h->kind() == w, std::string ("a ") + kKind[w] + " when asked for"); }
    // the pot
    int boiled = 0, longest = 0, residents = 0, visitors = 0, over = 0; for (uint32_t seed = 1; seed <= 10; ++seed) { Rules k; k.key = 12; k.guests = seed % 2 ? 70.0f : 0.0f; Night<House> a (seed, k); int was = 0, since = 0; for (int i = 0; i < 16 * 600; ++i) { a.step(); const auto& q = a.h->pot; if (q.times != was) { ++boiled; was = q.times; since = a.h->bar(); } if (q.over) { ++over; longest = std::max (longest, a.h->bar() - since); if (q.by >= 0 && a.h->fixedAt == a.h->n + 1) { residents += q.by < 4; visitors += q.by >= 10; } } } }
    check (boiled > 60, "the pot boils over: " + std::to_string (boiled)); check (longest < 60, "and is never left for ever: " + std::to_string (longest) + " bars at most"); check (residents > 40, "one of the four sees to it: " + std::to_string (residents)); { Rules k; k.key = 12; Night<House> a (5, k); a.step(); a.ask (qPot); for (int i = 0; i < 3; ++i) a.step(); check (a.h->pot.over, "clicking the pot boils it over"); } (void) visitors; (void) over;
    { Rules k; k.key = 12; k.guests = 100; Night<House> a (6, k); for (int i = 0; i < 16 * 30; ++i) a.step(); float before = 0, after = 0; for (auto& g : a.h->guest) before += g.merry; a.ask (qRound); a.step(); a.step(); for (auto& g : a.h->guest) after += g.merry; check (after > before, "a round cheers them up"); }
}

static void jazz()
{
    using namespace beatnik; const auto& B = book(); for (int i = 0; i < kTunes; ++i)
    {   // written out properly: eight eighths to a bar, as many bars of tune as of chords, and notes that suit the chords they're on
        const auto& c = B.c[i]; const std::string N = std::string (kTune[i].name) + ": "; int parts = 0; bool full = true; for (const char* f = kTune[i].form; *f; ++f, ++parts) { const char* h = kTune[i].head[*f - 'A']; int bars = 1, at = 0; for (const char* s = h; ; ++s) { if (*s == '|' || ! *s) { full &= at == 8; at = 0; if (! *s) break; ++bars; continue; } if (*s == ' ' || *s == '^' || *s == '_') continue; const char* q = s + 1; while (*q == ',') ++q; int d = 0; while (*q >= '0' && *q <= '9') d = d * 10 + (*q++ - '0'); at += d ? d : 1; s = q - 1; } int cb = 1; for (const char* s = kTune[i].chords[*f - 'A']; *s; ++s) cb += *s == '|'; full &= bars == cb; }
        check (full, N + "every bar is full, and has its chord"); check (c.bars == 12 || c.bars == 16 || c.bars == 32, N + std::to_string (c.bars) + " bars"); int fit = 0, long_ = 0; bool range = true; for (int j = 0; j < c.nh; ++j) { const auto& q = c.h[j]; range &= q.p >= 57 && q.p <= 77; if (q.len < 2) continue; ++long_; const auto& ch = c.c[q.at / 4]; fit += kScale[ch.q] >> (((q.p - ch.root) % 12 + 12) % 12) & 1; } check (range, N + "a tenor can reach it"); check (fit >= long_ * 0.88, N + "the long notes suit the chords: " + std::to_string (fit) + " of " + std::to_string (long_));
    }
    std::set<int> played, feels, stages, ideas; int strong = 0, inside = 0, down = 0, rooted = 0, seams = 0, bad = 0, leaps = 0, lines = 0, solos[4] = {}, low = 99, high = 0, ends = 0; for (uint32_t seed = 1; seed <= 24; ++seed)
    {
        Rules k; k.key = 12; k.temper = 0; k.span = 100; k.guests = 0; k.orn = 45; k.loose = 62; k.fire = 50; Night<House> a (seed, k); int was = -1, wasStage = 0; float lastP = -1; for (int i = 0; i < 16 * 400; ++i)
        {
            a.step(); auto& h = *a.h; played.insert (h.tune); feels.insert (h.feel()); stages.insert (h.stage); if (h.playing()) { ideas.insert (h.idea); if (h.startAt != was) { if (was >= 0 && h.stage != sHead) { ++seams; bad += (h.startAt - was) % (16 * 4) != 0; } was = h.startAt; } solos[h.lead()] += h.stage == sSolo; } else { was = -1; ends += wasStage; } wasStage = h.playing();
            const int at = a.h->n - 1 - h.startAt; if (! h.playing() || at < 0) continue; const auto ch = h.chordAt (at / 4); for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (e.fx) continue; const int pc = ((e.note - h.shift - ch.root) % 12 + 12) % 12; if (e.ins == iBass) { low = std::min (low, (int) e.note - h.shift); if (at % 16 == 0 && h.lead() != Clyde) { ++down; rooted += pc == 0; } } if (e.ins == iTenor && h.stage == sSolo) { high = std::max (high, (int) e.note - h.shift); ++lines; if (lastP >= 0 && std::abs (lastP - e.note) > 12) ++leaps; lastP = e.note; if (at % 4 == 0 && e.off < 0.1f) { ++strong; inside += kScale[ch.q] >> pc & 1; } } }
        }
    }
    check (played.size() == kTunes && feels.size() == kFeels, "every tune gets played, in every feel: " + std::to_string (played.size())); check (stages.size() == 4, "there are heads, solos, fours and outs"); check (seams > 100 && bad == 0, "choruses change on a four-bar line: " + std::to_string (bad) + " of " + std::to_string (seams)); check (ends > 30, "tunes end: " + std::to_string (ends)); check (down > 2000 && rooted > down * 0.97, "the bass is on the root when the chord changes: " + std::to_string (rooted) + " of " + std::to_string (down)); check (low >= 28, "and on the instrument: " + std::to_string (low)); check (strong > 2000 && inside > strong * 0.85, "solos land on the beat in the chord's scale: " + std::to_string (inside) + " of " + std::to_string (strong)); check (leaps * 40 < lines, "and move in singable steps: " + std::to_string (leaps) + " leaps in " + std::to_string (lines)); check (high <= 76, "within a tenor's reach: " + std::to_string (high)); for (int i = 0; i < 3; ++i) check (solos[i] > 1000, std::string (kCast[i].name) + " gets solos: " + std::to_string (solos[i] / 16) + " bars"); check (ideas.size() >= 5, "Dot has ideas");
    for (int w = 0; w < kTunes; ++w) { Rules k; k.piece = w + 1; k.key = 12; Night<House> a (3, k); a.step(); check (a.h->tune == w, std::string (kTune[w].name) + " is played when it's picked"); } for (int w = 0; w < kFeels; ++w) { Rules k; k.beat = w + 1; k.key = 12; Night<House> a (3, k); a.step(); check (a.h->feel() == w, std::string (kFeel[w]) + " when asked for"); }
    { Rules k; k.key = 12; k.guests = 0; k.temper = 0; k.span = 100; k.obey = 100; k.piece = 2; Night<House> a (3, k); for (int i = 0; i < 16 * 34; ++i) a.step(); a.ask (qSolo, 1 << Dot); bool got = false; for (int i = 0; i < 16 * 9; ++i) { a.step(); got |= a.h->lead() == Dot; } check (got, "a drum solo when asked for"); }
}

static void station()
{
    using namespace vega; std::set<int> scenes, with; int at[kRooms] = {}, pym = 0, bars = 0, out_ = 0, beaten = 0, tries = 0, wrong = 0, clear = 0, stops = 0, off = 0, sent = 0, brooms = 0, four = 0; int kinds[5] = {}; float most = 0; for (uint32_t seed = 1; seed <= 24; ++seed)
    {
        Rules k; k.key = 2; k.guests = seed % 4 ? 70.0f : 0.0f; k.pet = (int) seed % 3; Night<House> a (seed, k); int quiet_ = 0; for (int i = 0; i < 16 * 400; ++i)
        {
            a.step(); auto& h = *a.h; scenes.insert (h.scene); if (h.tiger.act != aWalk) { ++bars; pym += h.tiger.at == h.p[Pym].at; ++at[std::max (0, h.tiger.at)]; with.insert (h.tigerWith); } wrong += h.beast.up < -0.01f || h.beast.up > 1.01f || (h.beast.state == 0 && h.beast.foe >= 0) || h.tiger.x < 15 || h.tiger.x > 395; most = std::max (most, h.beast.up); brooms += h.atThePot(); four += h.beast.foe >= 0 && h.beast.foe < 10 && h.atThePot();
            int here = 0; for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (e.fx) continue; ++here; ++sent; off += std::abs (e.fine) > 0.06f; if (e.ins >= iSwoop && e.ins <= iHaze) ++kinds[e.ins - iSwoop]; else ++wrong; } quiet_ = here ? 0 : quiet_ + 1; stops += quiet_ == 10; const int s = h.n - 1; clear += here && s > h.silence - 12 && s < h.silence - 1 && ! h.mad (0) && ! h.mad (1) && ! h.mad (2) && ! h.mad (3) && h.nDiary && h.p[Pym].nPhrase == 0;
        }
        out_ += a.h->beast.escapes; beaten += a.h->beast.beaten; tries += a.h->beast.tries;
    }
    check (wrong == 0, "nothing's out of place: " + std::to_string (wrong)); check (scenes.size() == kScenes, "every scene comes round"); check (stops > 200, "it stops dead between them: " + std::to_string (stops)); check (off > sent * 0.7, "hardly any of it is on a piano: " + std::to_string (off) + " of " + std::to_string (sent)); for (int i = 0; i < 5; ++i) check (kinds[i] > 1000, "every kind of circuit gets used: " + std::to_string (kinds[i]));
    check (pym > bars * 0.6, "the tiger is mostly with Mrs Pym: " + std::to_string (100 * pym / bars) + "%"); check (with.size() == 5, "but he gets about"); check (tries > 200 && beaten > tries * 0.55, "it keeps trying to get out, and gets beaten back: " + std::to_string (beaten) + " of " + std::to_string (tries)); check (out_ > 10 && out_ < tries * 0.4, "sometimes it gets out: " + std::to_string (out_)); check (brooms > 2000 && four > 100, "somebody sees to it, even with nobody visiting: " + std::to_string (four)); (void) clear; (void) most;
    { Rules k; k.key = 2; k.guests = 80; Night<House> a (6, k); for (int i = 0; i < 16 * 12; ++i) a.step(); const int was = a.h->beast.tries; a.ask (qPot); bool got = false; for (int i = 0; i < 160; ++i) { a.step(); got |= a.h->beast.tries > was || a.h->beast.state > 0; } check (got, "clicking the pot starts it off"); for (int w = 1; w <= kScenes; ++w) { Rules q; q.piece = w; Night<House> z (3, q); for (int i = 0; i < 40; ++i) z.step(); check (z.h->scene == w - 1, std::string (kScene[w - 1].name) + " when it's picked"); } }
}

static void basement()
{
    using namespace beatnik; int poems = 0, lines = 0, tiffs = 0, turns = 0, wrong = 0, birdSay = 0, rooms = 0, outs = 0, sits = 0, longest = 0, man = 0, said = 0, alone_ = 0; std::set<int> which, about, perches; size_t wide = 0; for (auto& q : kPoem) for (auto* l : q.line) { ++said; wide = std::max (wide, std::strlen (l)); } for (auto& q : kTiff) for (auto* l : q) { ++said; wide = std::max (wide, std::strlen (l)); man += std::strstr (l, "man") != nullptr; } for (auto* l : aboutBirds()) { wide = std::max (wide, std::strlen (l)); man += std::strstr (l, "man") != nullptr; }
    check (wide <= 38, "everything fits in a speech bubble: " + std::to_string (wide)); check (man > 30, "they say man a lot");
    for (uint32_t seed = 1; seed <= 12; ++seed)
    {
        Rules k; k.key = 12; k.guests = seed > 10 ? 0.0f : 80.0f; k.pet = (int) seed % 3; Night<House> a (seed, k); int lastLine = -1, since = 0, tl = -1; bool was = false; for (int i = 0; i < 16 * 400; ++i)
        {
            a.step(); auto& h = *a.h; if (h.reading() && ! was) since = h.bar(); if (h.reading()) longest = std::max (longest, h.bar() - since); was = h.reading(); for (auto& g : h.guest) if (g.here()) { if (g.say == hRead && g.sayUntil == h.n + 26) { ++lines; which.insert (g.sayPick / 16); wrong += g.act != gRead; } if (g.say == hBirds && g.sayUntil == h.n + 25) ++birdSay; if (g.say == hTiff && g.sayUntil == h.n + 23 && g.sayPick != tl) { tl = g.sayPick; ++turns; about.insert (tl % 40 / 4); } } (void) lastLine;
            for (int q = 0; q < kBirds; ++q) { const auto& b = h.bird[q]; if (b.out) ++outs; else if (! b.going) { ++sits; perches.insert (b.perch); rooms |= 1 << Pet::roomAt (b.x, b.y); wrong += b.perch < 0 || std::abs (b.x - kPerch[b.perch].x) > 1; for (int z = 0; z < q; ++z) wrong += ! h.bird[z].out && ! h.bird[z].going && h.bird[z].perch == b.perch; } wrong += q >= h.birds && ! b.out && ! b.going; }
        }
        poems += a.h->poem.count; tiffs += a.h->tiff.count; if (k.guests == 0) alone_ += a.h->poem.count;
    }
    check (poems > 60 && which.size() == kPoems, "poems get read, all of them: " + std::to_string (poems)); check (longest < 60, "and they end: " + std::to_string (longest) + " bars at most"); check (alone_ > 0, "the four read to each other when nobody comes: " + std::to_string (alone_)); check (lines > poems * 3, "some of the lines can be made out: " + std::to_string (lines)); check (tiffs > 40 && turns > tiffs * 3 && about.size() == kTiffs, "people disagree, about everything: " + std::to_string (tiffs)); check (wrong == 0, "nobody reads from a chair, and birds sit where they mean to: " + std::to_string (wrong)); check (birdSay > 60, "people remark on the birds: " + std::to_string (birdSay)); check (perches.size() == kPerches && rooms == 63, "birds get everywhere"); check (outs > sits / 6 && sits > outs / 6, "and come and go");
    { Rules k; k.key = 12; k.guests = 100; Night<House> a (6, k); for (int i = 0; i < 16 * 30; ++i) a.step(); if (! a.h->reading()) a.ask (qPot); bool got = false; for (int i = 0; i < 200; ++i) { a.step(); got |= a.h->reading() && a.h->poem.line > 0; } check (got, "clicking the microphone gets a poem"); a.ask (qPet); for (int i = 0; i < 60; ++i) a.step(); int in = 0; for (auto& b : a.h->bird) in += ! b.out; check (in <= 1, "a clap sends the birds out: " + std::to_string (in)); }
}

static void chords()
{
    using namespace dream; int wrong = 0, notes = 0, scares = 0, hum = 0, steps = 0, pizzas = 0, close = 0, dogged = 0, naps = 0, nibbles = 0; bool was_[kHens] = {}, fed[kHens] = {}; std::set<int> fields, ways; bool piano = false; for (uint32_t seed = 1; seed <= 10; ++seed)
    {
        Rules k; k.key = 7; k.guests = 80; k.temper = 0; k.pet = 2; Night<House> a (seed, k); int until = 0; for (int i = 0; i < 16 * 400; ++i)
        {
            a.step(); auto& h = *a.h; fields.insert (h.field); ways.insert (h.way); piano |= h.pianist >= 0; for (int q = 0; q < h.hens; ++q) { nibbles += h.hen[q].nibble && ! fed[q]; naps += h.hen[q].asleep && ! was_[q] && fed[q]; fed[q] = h.hen[q].nibble; was_[q] = h.hen[q].asleep; } for (int j = 0; j < a.e.n; ++j) { const auto& e = a.e.e[j]; if (e.fx) continue; ++notes; const float p = near12 ((float) e.note + e.fine - h.baseNote()); bool ok = false; for (int f : { h.field, h.wasField }) for (int q = 0; q < kField[f].n; ++q) ok |= std::abs (near12 (p - kField[f].s[q] + 6) - 6) < 0.01f; wrong += ! ok; if (e.ins == iSine && e.note < 44) until = std::max (until, e.step + (int) e.len); } ++steps; hum += h.n < until;
            for (int q = 0; q < h.hens; ++q) { const auto& c = h.hen[q]; if (c.act == aWalk) continue; for (auto& g : h.guest) if (g.here() && g.act == aWalk && g.f == c.f && g.cl == 0) { ++close; dogged += std::abs (g.x - c.x) < 6 && h.n > c.scared + 12; } }
        }
        scares += a.h->scares; pizzas += a.h->pizza.made;
    }
    check (notes > 5000 && wrong == 0, "every note is one of the chord's: " + std::to_string (wrong) + " of " + std::to_string (notes) + " aren't"); check (hum > steps * 0.8, "the hum is nearly always on: " + std::to_string (100 * hum / steps) + "%"); check (fields.size() == kFields && ways.size() == wWays, "every chord, and every kind of piano"); check (scares > 100, "chickens bolt when anyone comes near: " + std::to_string (scares)); check (dogged * 50 < close, "and don't stand about: " + std::to_string (dogged) + " of " + std::to_string (close)); check (pizzas > 10, "pizza gets made: " + std::to_string (pizzas)); check (piano, "a chicken finds the piano"); check (naps > 20, "chickens get at the plants, and sleep it off: " + std::to_string (nibbles) + ", " + std::to_string (naps));
    { Rules k; k.key = 7; k.guests = 100; Night<House> a (6, k); for (int i = 0; i < 16 * 30; ++i) a.step(); a.ask (qPot); int got = 0; for (int i = 0; i < 200; ++i) { a.step(); for (int j = 0; j < a.e.n; ++j) got += a.e.e[j].ins == iBongo; } check (got > 10, "clicking the bongos gets them played: " + std::to_string (got)); }
}

static void light()
{
    using namespace dream; for (int key = 0; key < 12; ++key) { Rules k; k.key = key; Night<House> a (1, k); const float hum = a.h->baseNote(); const double hz = 440 * std::pow (2, (hum + a.h->lightCents() / 100.0 - 69) / 12); const double oct = std::log2 (100 / hz); check (std::abs (oct - std::round (oct)) < 0.001, "what they say about the light is true, with the hum on " + std::to_string (key)); }
    { Rules k; k.key = 7; k.guests = 100; Night<House> a (6, k); for (int i = 0; i < 16 * 30; ++i) a.step(); a.ask (qHark); int most = 0; for (int i = 0; i < 200; ++i) { a.step(); most = std::max (most, a.h->harking()); } check (most > 0, "clicking the light gets somebody to listen to it"); }
    // it hums at 100 Hz, and stops when everything else does
    auto b = std::make_unique<Band>(); b->room = 0; b->mains = 1; b->crowd = 1; b->prepare (48000, ~0u); std::vector<float> L (96000), R (96000); float* o[6][2] = { { L.data(), R.data() } }; Event e; e.fx = true; e.ins = xStep; b->on (e, 6000); b->render (o, 0, 96000, 0); b->crowd = 0; b->render (o, 0, 96000, 0); b->render (o, 0, 96000, 0); auto at = [&] (double f) { double x = 0, y = 0; for (int i = 0; i < 96000; ++i) { x += L[(size_t) i] * std::cos (6.283185307 * f * i / 48000); y += L[(size_t) i] * std::sin (6.283185307 * f * i / 48000); } return x * x + y * y; }; check (at (100) > 1000 * at (90) && at (200) > 1000 * at (190), "the light hums at 100 Hz"); auto level = [&] { double s = 0; for (float x : L) s += x * x; return s; }; const double loud = level(); b->crowd = 1; b->quiet(); for (int i = 0; i < 3; ++i) b->render (o, 0, 96000, 0); check (loud > 1 && level() < loud * 1e-5, "the room goes quiet when the music stops");
}

static void sound()
{
    static const char* const nm[] = { "fiddle", "whistle", "pipes", "drones", "accordion", "its bass", "bouzouki", "", "sine", "voice", "viola", "", "piano", "", "", "tenor", "bass" }; for (double sr : { 44100.0, 48000.0, 96000.0 }) for (int ins : { 0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 15, 16 }) for (int nt : ins == 3 || ins == 5 ? std::vector<int> { 38, 50 } : ins == 16 ? std::vector<int> { 31, 43, 55 } : std::vector<int> { 50, 62, 74 })
    {   // the strongest place within half a semitone of where it should be
        auto b = std::make_unique<Band>(); b->room = 0; b->prepare (sr, ~0u); Event e; e.ins = (uint8_t) (iFiddle + ins); e.who = 0; e.note = (uint8_t) nt; e.fine = 0.5f; e.vel = 95; e.len = 16; std::vector<float> L ((size_t) (sr * 2.2)), R = L; float* o[6][2] = { { L.data(), R.data() } }; b->on (e, (float) sr / 8); b->render (o, 0, (int) L.size(), 0); const double f0 = 440 * std::pow (2, (nt + 0.5 - 69) / 12); double best = 0; int at = 0; const size_t from = (size_t) (sr * 0.4), n = L.size() - from;
        for (int c = -50; c <= 50; c += 2) { const double f = f0 * std::pow (2, c / 1200.0) * 6.283185307 / sr; double x = 0, y = 0; for (size_t i = 0; i < n; i += 2) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) i / (double) n); x += w * L[from + i] * std::cos (f * (double) i); y += w * L[from + i] * std::sin (f * (double) i); } if (x * x + y * y > best) { best = x * x + y * y; at = c; } } check (std::abs (at) <= 14 /* real instruments wander a little */ && best > 1e-6, std::string (nm[ins]) + " at " + std::to_string (nt) + " is " + std::to_string (at) + " cents out at " + std::to_string ((int) sr));
    }
    for (int w : { 5, 6, 7, 8, 9, 10 })
    {   // a second bounce is the first one again, to the last sample
        auto p = mp::playerOf (w, shelf()); p->setSeed (4242); std::vector<float> first, again; std::vector<float> L (512), R (512); float* o[6][2] = { { L.data(), R.data() } }; for (auto* into : { &first, &again }) { p->prepare (48000, 512); mp::Clock c; c.n = 512; c.run = true; c.bpm = 120; c.per = 8.0 / 48000; while (c.pos < 16 * 40) { p->advance (c); p->mix (o, c); c.pos += 512 * c.per; into->insert (into->end(), L.begin(), L.end()); } } check (first == again, p->info.name + std::string (": a second bounce is exactly the same"));
    }
    for (int w : { 5, 6, 7, 8, 9, 10 }) for (float fire : { 0.0f, 100.0f }) { auto p = mp::playerOf (w, shelf()); p->setSeed (21); auto set = [&] (const char* id, float v) { p->value[p->info.find (id)] = v; }; set ("fire", fire); set ("guests", 100); set ("temper", 80); set ("social", 80); set ("pet", 2); set ("orn", 100); p->prepare (48000, 512); std::vector<float> L (512), R (512); float* o[6][2] = { { L.data(), R.data() } }; mp::Clock c; c.n = 512; c.own = c.run = true; double sum = 0; float pk = 0; bool ok = true; long n = 0; while (c.pos < 16 * 90) { c.bpm = p->tempo (100, true); c.per = c.bpm / 15 / 48000; p->advance (c); p->mix (o, c); c.pos += 512 * c.per; for (float x : L) { ok &= std::isfinite (x); sum += x * x; pk = std::max (pk, std::abs (x)); } n += 512; } const double db = 10 * std::log10 (sum / (double) n); check (ok && pk <= 1 && db > -27 && db < -11, p->info.name + std::string (" sits at a sensible level: ") + std::to_string (db) + " dB, peak " + std::to_string (pk)); }
}

static int demo (int n, char** v)
{
    auto p = mp::playerOf (std::string (v[2]) == "slainte" ? 5 : std::string (v[2]) == "dream" ? 6 : std::string (v[2]) == "vega" ? 8 : std::string (v[2]) == "mud" ? 9 : std::string (v[2]) == "metal" ? 10 : 7, shelf()); p->setSeed ((uint32_t) std::atoi (v[4])); const int bars = std::atoi (v[5]), from = n > 6 ? std::atoi (v[6]) : 0; for (int i = 7; i < n; ++i) { auto kv = mp::split (v[i], '='); p->value[p->info.find (kv[0].c_str())] = (float) std::atof (kv[1].c_str()); } p->prepare (48000, 512); std::vector<int16_t> out; std::vector<float> L (512), R (512); float* o[6][2] = { { L.data(), R.data() } }; mp::Clock c; c.n = 512; c.own = c.run = true; c.pos = from * 16;
    int tail = 48000 * 5 / 512; while (tail > 0) { if (c.pos >= (from + bars) * 16) { c.run = false; --tail; } c.bpm = p->tempo (p->value[p->info.find ("bpm")], true); c.per = c.bpm / 15 / 48000; p->advance (c); p->mix (o, c); c.pos += 512 * c.per; for (int i = 0; i < 512; ++i) for (float x : { L[(size_t) i], R[(size_t) i] }) out.push_back ((int16_t) std::lround (std::clamp (x, -1.0f, 1.0f) * 32767)); }
    FILE* f = std::fopen (v[3], "wb"); if (! f) return 1; auto u32 = [f] (uint32_t x) { std::fwrite (&x, 4, 1, f); }; auto u16 = [f] (uint16_t x) { std::fwrite (&x, 2, 1, f); }; const uint32_t bytes = (uint32_t) out.size() * 2; std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 (48000); u32 (192000); u16 (4); u16 (16); std::fwrite ("data", 1, 4, f); u32 (bytes); std::fwrite (out.data(), 2, out.size(), f); std::fclose (f); return 0;
}
int main (int n, char** v)
{ shelf();
    if (n >= 6 && std::string (v[1]) == "--demo") return demo (n, v); both<slainte::House> ("Slainte: ", { gStand, gDance, gSleep, gListen, gOut == 0 ? 0 : aWalk }, 12); both<dream::House> ("Dream: ", { gStand, gHark, gSmoke, gBong, gDrum, gDance, gCook, gEat, gSleep, gListen }, 7); both<beatnik::House> ("Beatnik: ", { gStand, gSmoke, gRead, gSnap, gTiff, gCoffee, gListen }, 12); both<vega::House> ("Vega IX: ", { gStand, gScan, gListen, gDance, gBroom }, 2); both<mud::House> ("Mud: ", { gStand, gListen, gDance, gDish, gPlate }, 12); both<metal::House> ("Metal: ", { gStare, gRummage, gBang, gSleep, gListen, gRead }, 12); station(); session(); jazz(); basement(); chords(); light(); sound(); std::printf ("%d checks, %d failed\n", checks, fails); return fails;
}
