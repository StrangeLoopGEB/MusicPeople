// The player, with each of the houses in turn: the same bar 33 however it's reached, whatever the block size, and after saving.
#include "picture.h"
#include "player.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
using namespace mp;
static int fails = 0, checks = 0; static void check (bool ok, const std::string& s) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", s.c_str()); } }
static std::vector<char> file (const std::string& p) { std::ifstream f (p, std::ios::binary); return { std::istreambuf_iterator<char> (f), {} }; }
struct Note { double at; int who, note, vel; bool operator== (const Note& o) const { return std::abs (at - o.at) < 0.002 && who == o.who && note == o.note && vel == o.vel; } };
struct Rig
{
    std::unique_ptr<Player> p; double pos = 0, bpm = 120, sr = 48000, peak = 0, sum = 0; int bad = 0; std::vector<float> buf = std::vector<float> (12 * 8192);
    explicit Rig (std::unique_ptr<Player> x) : p (std::move (x)) { p->prepare (sr, 8192); }
    std::vector<Note> go (double bars, int block, bool vary = false, bool freely = false, bool joined = false)
    {
        std::vector<Note> out; const double per = bpm / 15 / sr, end = pos + bars * 16; uint32_t r = 7; while (pos < end - 1e-9) { r = r * 1664525u + 1013904223u; Clock c; c.n = std::max (1, std::min (vary ? 1 + (int) (r >> 8) % block : block, (int) std::ceil ((end - pos) / per))); c.pos = pos; c.per = per; c.bpm = bpm; c.run = true; c.freely = freely; p->advance (c); for (auto& d : p->due) if (! d.fx) out.push_back ({ pos + d.at * per, d.who, d.note, d.vel }); float* o[6][2]; for (int i = 0; i < 6; ++i) for (int ch = 0; ch < 2; ++ch) o[i][ch] = &buf[(size_t) ((i * 2 + ch) * 8192)]; p->mix (o, c); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < c.n; ++i) { const float v = o[0][ch][i]; bad += ! std::isfinite (v); peak = std::max (peak, (double) std::abs (v)); sum += v * v; } pos += c.n * per; } while (! joined && ! out.empty() && out.back().at > end - 0.001) out.pop_back(); return out;
    }
    void rest (int blocks) { for (int i = 0; i < blocks; ++i) { Clock c; c.n = 512; c.per = bpm / 15 / sr; c.bpm = bpm; p->advance (c); float* o[6][2]; for (int k = 0; k < 6; ++k) for (int ch = 0; ch < 2; ++ch) o[k][ch] = k ? nullptr : &buf[(size_t) (ch * 8192)]; p->mix (o, c); } }
};
static bool same (std::vector<Note> a, std::vector<Note> b) { auto s = [] (std::vector<Note>& v) { std::sort (v.begin(), v.end(), [] (auto& x, auto& y) { return x.who != y.who ? x.who < y.who : x.note != y.note ? x.note < y.note : x.at < y.at; }); }; s (a); s (b); if (a.size() != b.size()) { std::printf ("  %d against %d\n", (int) a.size(), (int) b.size()); return false; } for (size_t i = 0; i < a.size(); ++i) if (! (a[i] == b[i])) { std::printf ("  %.4f %d %d %d / %.4f %d %d %d\n", a[i].at, a[i].who, a[i].note, a[i].vel, b[i].at, b[i].who, b[i].note, b[i].vel); return false; } return true; }
int main()
{
    const std::string dir = SAMPLE_DIR; const auto v = file (dir + "/violin.ogg"), b = file (dir + "/bass.ogg"), k = file (dir + "/keys.ogg"); const Recordings rec { v.data(), (int) v.size(), b.data(), (int) b.size(), k.data(), (int) k.size() };
    auto make = [&] (int i) { return playerOf (i, rec); };
    for (int w = 0; w < kHouses; ++w)
    {
        const std::string n = infoOf (w).name; const int bars = w == 2 ? 40 : w == 3 || w == 6 ? 40 : 24; Rig a (make (w)); a.p->setSeed (4242); const auto x = a.go (bars, 512); check (x.size() > 60 && a.bad == 0 && a.peak <= 1 && a.sum > 1, n + " plays: " + std::to_string (x.size()) + " notes, peak " + std::to_string (a.peak));
        a.pos = 0; const auto y = a.go (bars, 700, true); check (same (x, y), n + ": block size makes no difference"); Rig c (make (w)); c.p->setSeed (4242); c.pos = 160; const auto z = c.go (6, 512); std::vector<Note> part; for (auto& q : x) if (q.at >= 160 - 0.001 && q.at < 256 - 0.01) part.push_back (q); std::vector<Note> got; for (auto& q : z) if (q.at < 256 - 0.01) got.push_back (q); check (same (part, got), n + ": bar 11 is the same whether you play up to it or start there");
        // requests, kept and replayed, and saved
        Rig d (make (w)); d.p->setSeed (99); auto one = d.go (8, 512, false, false, true); for (auto& q : d.p->info.asks) d.p->ask (q.kind, 15, 0, 90); auto two = d.go (bars - 8, 512); one.insert (one.end(), two.begin(), two.end()); check (d.p->requests == (int) d.p->info.asks.size(), n + ": every request is kept"); d.pos = 0; check (same (one, d.go (bars, 512)), n + ": what you asked for happens again"); check (! same (x, one), n + ": and changed something (a difference is expected above)");
        const auto saved = d.p->save(); Rig e (make (w)); check (e.p->load (saved.data(), saved.size()), n + ": loads"); check (same (one, e.go (bars, 512)), n + ": a saved project comes back the same"); check (e.p->save() == saved, n + ": saving again gives the same bytes, " + std::to_string (saved.size()));
        d.go (60, 2048); d.p->nextNight(); d.go (1, 512); check (d.p->night == 2, n + ": the next one"); const auto m = d.p->save(); Rig f (make (w)); f.p->load (m.data(), m.size()); d.pos = f.pos = 0; d.p->again(); check (same (d.go (12, 512), f.go (12, 512)), n + ": memories are saved too");
        { uint32_t r = 5; for (int i = 0; i < 400; ++i) { auto q = m; auto next = [&r] { return r = r * 1664525u + 1013904223u, r >> 7; }; if (i % 3 == 0) q.resize (next() % q.size()); for (int j = 0; j < 8 && ! q.empty(); ++j) q[next() % q.size()] = (uint8_t) next(); f.p->load (q.data(), q.size()); f.pos = 0; if (i % 8 == 0) f.go (2, 2048); } check (f.bad == 0, n + ": damaged saves don't break it"); }
        // running on, stopping
        Rig h (make (w)); std::vector<size_t> sizes; int differ = 0; std::vector<Note> last; for (int i = 0; i < 6; ++i) { h.pos = 64; auto q = h.go (4, 512, false, true); differ += i && ! (q.size() == last.size() && std::equal (q.begin(), q.end(), last.begin())); last = q; } check (differ >= 4, n + ": loops keep changing when running on"); h.rest (3000); double tail = 0; for (int i = 0; i < 512; ++i) tail = std::max (tail, (double) std::abs (h.buf[(size_t) i])); check (tail < 0.2 && std::isfinite (tail), n + ": dies away: " + std::to_string (tail));
        // a hosted instrument that's 700 samples late, in place of person 2: everyone waits for it
        Rig q (make (w)), s (make (w)); for (auto* z2 : { &q, &s }) z2->p->setSeed (7); int late[5] = { 0, 700, 0, 0, 0 }; q.p->setHosted (late); check (q.p->latency() == std::max (700, q.p->builtInLatency()), n + ": everyone waits for a late instrument"); std::vector<float> zero (8192, 0.0f); for (int ch = 0; ch < 2; ++ch) q.p->ext[1][ch] = s.p->ext[1][ch] = zero.data(); const auto before = s.p->latency(); std::vector<float> A, B; for (int i = 0; i < 400; ++i) { q.go (512 * 120 / 15.0 / 48000 / 16, 512); A.insert (A.end(), q.buf.begin(), q.buf.begin() + 512); s.go (512 * 120 / 15.0 / 48000 / 16, 512); B.insert (B.end(), s.buf.begin(), s.buf.begin() + 512); }
        { const int lag = q.p->latency() - before; double cc = 0, ee = 1e-9; for (size_t i = 60000; i + 2000 < B.size(); ++i) { cc += B[i] * A[i + (size_t) lag]; ee += 0.5 * (B[i] * B[i] + A[i + (size_t) lag] * A[i + (size_t) lag]); } check (cc / ee > (w == 2 ? 0.75 : 0.9), n + ": and stays in time with it: " + std::to_string (cc / ee)); }
        // the picture and the words
        auto pic = pictureOf (w); uint32_t had = 0; check (pic->bytes() == a.p->houseBytes(), n + ": the picture and the player agree on the size of a house"); a.p->look (pic->house(), had); pic->running = true; for (int i = 0; i < 40; ++i) pic->frame (i * 25.0 + 1); int text = 0; for (int i = 0; i < 4; ++i) text += ! pic->status (i).isEmpty(); check (text == 4 && pic->bar() > 1 && pic->diaryCount() > 0, n + ": there's something to say about everyone: " + std::string (pic->status (0).c_str()));
        for (auto& st : infoOf (w).settings) { check (st.def >= st.lo && st.def <= st.hi, n + ": " + st.id + " starts in range"); if (st.kind == kPick) check ((int) split (st.words).size() == (int) st.hi + 1, n + ": " + st.id + " has the right number of choices"); if (st.kind == kKnob) for (float z3 : { 0.0f, 50.0f, 100.0f }) check (! valueText (st, z3).empty(), n + ": " + st.id + " can be read out"); if (st.place == inRules || st.place == inTop) check (std::string (st.tip).size() > 10, n + ": " + st.id + " has help"); }
        for (auto& pr : infoOf (w).presets) for (auto& kv : split (pr.values, ',')) check (infoOf (w).find (split (kv.c_str(), '=')[0].c_str()) >= 0, n + ": preset uses " + kv); check ((int) infoOf (w).settings.size() <= kMaxSettings, n + ": settings fit");
    }
    std::printf ("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
