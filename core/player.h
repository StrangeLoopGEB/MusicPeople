// Runs one house against a clock: winds it to the right bar, takes requests, keeps it a sixteenth ahead and plays what's due.
// The plug-in and the web page both use this. It knows nothing of DAWs, JUCE or browsers.
#pragma once
#include "info.h"
#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <type_traits>
#include <vector>

namespace mp
{
inline constexpr int kParts = 5, kMaxSettings = 48;

/** Held only for a copy. */
struct SpinLock { std::atomic_flag f = ATOMIC_FLAG_INIT; void lock() { while (f.test_and_set (std::memory_order_acquire)) {} } bool tryLock() { return ! f.test_and_set (std::memory_order_acquire); } void unlock() { f.clear (std::memory_order_release); } };
struct Hold { SpinLock& l; explicit Hold (SpinLock& x) : l (x) { l.lock(); } ~Hold() { l.unlock(); } };
struct TryHold { SpinLock& l; bool ok; explicit TryHold (SpinLock& x) : l (x), ok (x.tryLock()) {} ~TryHold() { if (ok) l.unlock(); } };

/** Little-endian fields one after another. What a house remembers is written field by field, so it can be read by a later version. */
struct Writer
{
    std::vector<uint8_t> b; void raw (const void* p, size_t n) { const auto* q = static_cast<const uint8_t*> (p); b.insert (b.end(), q, q + n); }
    void i32 (int v) { const auto u = (uint32_t) v; const uint8_t x[4] = { (uint8_t) u, (uint8_t) (u >> 8), (uint8_t) (u >> 16), (uint8_t) (u >> 24) }; raw (x, 4); } void f32 (float v) { int i; std::memcpy (&i, &v, 4); i32 (i); } void i8 (int v) { b.push_back ((uint8_t) v); }
};
struct Reader
{
    const uint8_t* p; size_t n, at = 0; bool ok() const { return at <= n; }
    int i8() { return at < n ? (int8_t) p[at++] : (++at, 0); } int i32() { if (at + 4 > n) { at = n + 1; return 0; } const auto* q = p + at; at += 4; return (int) ((uint32_t) q[0] | (uint32_t) q[1] << 8 | (uint32_t) q[2] << 16 | (uint32_t) q[3] << 24); }
    float f32 (float lo, float hi) { const int i = i32(); float v; std::memcpy (&v, &i, 4); return std::isfinite (v) ? std::clamp (v, lo, hi) : lo; } int in8 (int lo, int hi) { return std::clamp (i8(), lo, hi); } int in32 (int lo, int hi) { return std::clamp (i32(), lo, hi); }
};

struct Clock { double pos = 0 /* in sixteenths */, per = 0 /* sixteenths a sample */, bpm = 120; int n = 0; bool run = false, freely = false, own = false /* no DAW to fit in with */; };
/** A note due in this block. `ends` is in the clock's sixteenths. */
struct Due { int at = 0; uint8_t who = 0, note = 0, vel = 0; bool fx = false; double ends = 0; float fine = 0 /* semitones above the note, for scales that aren't the piano's */; };
/** A note as it's made, a sixteenth ahead of being heard. */
struct Soon { double due = 0, len = 0; uint8_t who = 0, note = 0, vel = 0; float fine = 0; };
struct Kept { double at; float len; int32_t who, note, vel, bend /* as a pitch wheel set to two semitones: -8192 to 8191 */; };
inline int wheelOf (float fine) { return std::clamp ((int) std::lround (fine * 4096), -8192, 8191); }
template <typename T, typename E> auto fineOf (const E& e, int) -> decltype (T::fine (e)) { return T::fine (e); } template <typename T, typename E> float fineOf (const E&, long) { return 0; }
struct Heard { int at; uint8_t channel, note, vel; };

class Player
{
public:
    explicit Player (const Info& i) : info (i) { for (size_t k = 0; k < i.settings.size(); ++k) value[k] = i.settings[k].def; due.reserve (2048); soon.reserve (512); heard.reserve (512); }
    virtual ~Player() = default;
    const Info& info; float value[kMaxSettings] = {};
    float get (int i) const { return value[i]; } int pick (int i) const { return (int) std::lround (value[i]); }   // 7 of 24 can arrive as 6.9999995

    // ---- the audio thread
    virtual void prepare (double rate, int block) = 0;
    virtual double tempo (double bpm, bool own) const { (void) own; return bpm; }
    /** Works out this block. Fills `due` (in time order) and `soon`. True if the place jumped, so anything still sounding should be let go. */
    virtual bool advance (const Clock&) = 0;
    /** Plays what advance() found due. o[0] is the mix, o[1..5] the parts, any of them null but the first. */
    virtual void mix (float* const (*o)[2], const Clock&) = 0;
    virtual void quiet() = 0;                                                  // everyone stops; the echoes carry on
    virtual void goTo (int step) = 0;                                          // wind to a step without playing
    virtual int latency() const = 0; virtual int builtInLatency() const = 0;
    virtual void setHosted (const int (&late)[kParts]) = 0;                    // how late each hosted instrument is
    const float* ext[kParts][2] = {};                                          // a hosted instrument's sound for this block
    std::vector<Due> due; std::vector<Soon> soon; std::vector<Heard> heard; bool split = false;
    double songStep = 0, heardBpm = 120, beatRate = 1; float glow[kParts] = {};

    // ---- any thread
    virtual void ask (int kind, int who, int note, int vel) = 0;
    virtual void setSeed (uint32_t) = 0; virtual void nextNight() = 0; virtual void forgetEverything() = 0; virtual void forgetRequests() = 0; void again() { rebuild = true; }
    std::atomic<uint32_t> seed { 1 }, serial { 0 }; std::atomic<int> night { 1 }, requests { 0 };
    virtual int houseBytes() const = 0; virtual bool look (void* into, uint32_t& had) = 0;                  // a copy for drawing
    virtual std::vector<uint8_t> save() = 0; virtual bool load (const uint8_t*, size_t) = 0;                  // seed, memories and requests
    virtual std::vector<Kept> keptNotes() = 0;                                                               // everything played lately
    /** What a note from the DAW asks for: a kind, or -1. `data` may be changed. */
    virtual int kindOf (int note, uint8_t& data) const { if (note > 36) return 0; (void) data; for (auto& a : info.asks) if (a.key == note) return a.kind; return -1; }

protected:
    std::atomic<bool> rebuild { true };
};

/** T ties a house to this: see the player.cpp in each house's folder. */
template <typename T> class PlayerOf : public Player
{
    using House = typename T::House; using Band = typename T::Band; using Memory = typename T::Memory; using Log = typename T::Log; using Event = typename T::Event; using Events = typename T::Events; using Request = typename T::Request; using Rules = typename T::Rules;
    static_assert (std::is_trivially_copyable<House>::value, "the house is copied byte for byte to be drawn");
public:
    explicit PlayerOf (const Info& i) : Player (i) { kept.resize (16384); queue.reserve (4096); now.reserve (2048); house->reset (1, memNow, T::rules (*this, 0)); std::memcpy ((void*) view.get(), house.get(), sizeof (House)); serial = 1; }

    void prepare (double rate, int) override { sr = rate; T::prepare (*band, *this, rate); queue.clear(); due.clear(); now.clear(); expected = -1e9; was = false; entered = INT_MIN; rebuild = true; }
    double tempo (double bpm, bool own) const override { return T::tempo (*house, *this, bpm, own); }
    int latency() const override { return band->latency(); } int builtInLatency() const override { return band->builtInLatency(); } void setHosted (const int (&h)[kParts]) override { band->setHosted (h); }
    void quiet() override { queue.clear(); due.clear(); now.clear(); band->quiet(); }

    bool advance (const Clock& c) override
    {
        due.clear(); soon.clear(); now.clear(); bpmNow = c.own ? 0 : c.bpm; T::dress (*band, *this, *house); bool jumped = false;
        if (const int ch = T::choice (*this); ch != shown) { if (shown != INT_MIN && ! c.run && ! c.freely) rebuild = true; shown = ch; }     // with nobody playing, the picture shows a new choice straight away
        if (rebuild.exchange (false))
        {
            { Hold g (session); seedNow = seed; memNow = memory; logNow = log; nAsked = 0; } if (! c.run || c.freely) { seek (0); offset = 0; publish(); } expected = -1e9;
        }
        if (! c.run) { if (was) { quiet(); jumped = true; } { Hold g (session); nAsked = 0; } heard.clear(); was = false; return jumped; }

        constexpr double eps = 1e-6; const double end = c.pos + c.n * c.per; const int first = (int) std::floor (c.pos + eps);
        if (! was || std::abs (c.pos - expected) > 0.05)
        {
            quiet(); jumped = true; entered = INT_MIN;
            if (c.freely) { offset = 16 * (int) std::ceil ((T::at (*house) - first) / 16.0 - 1e-9); while (T::at (*house) < first + offset) generate (false); }
            else { offset = 0; seek (std::max (0, first)); }
        }
        // Requests, from the window and from MIDI. They're heard two sixteenths later, whatever the block size, so they repeat exactly.
        auto enter = [this] (int h) { if (h == entered) return; entered = h; if (logNow.dropMidi (h + 2 + offset)) { Hold g (session); log.dropMidi (h + 2 + offset); } };
        auto put = [this] (const Request& q) { logNow.add (q); Hold g (session); log.add (q); requests = log.n; };
        for (int h = first; h < (int) std::floor (end + eps); ++h) enter (h); enter ((int) std::floor (end - c.per * 0.5));
        { Request a[64]; int m; { Hold g (session); m = nAsked; std::copy (asked, asked + m, a); nAsked = 0; } for (int i = 0; i < m; ++i) { a[i].step = std::max (T::next (*house), first + 2 + offset); put (a[i]); } }
        for (auto& x : heard)
        {
            Request q; q.step = std::max (T::next (*house), (int) std::floor (c.pos + x.at * c.per + eps) + 2 + offset); q.who = (uint8_t) (x.channel >= 2 && x.channel <= 5 ? 1 << (x.channel - 2) : 15); q.vel = x.vel; q.note = x.note; q.fromMidi = 1;
            const int kind = kindOf (x.note, q.note); if (kind >= 0) { q.kind = (uint8_t) kind; put (q); }
        }
        heard.clear();
        // the house lives one sixteenth ahead, so Relays always hear in time
        const int until = (int) std::floor (end + eps) + 1; bool fresh = false; while (T::at (*house) < until + 1 + offset && until + 1 + offset > 0) { generate (true); fresh = true; } if (fresh) publish(); if (jumped) T::dress (*band, *this, *house);     // it was set up from wherever the house was before the jump
        songStep = c.pos + offset; beatRate = T::rate (*house); heardBpm = c.bpm * beatRate;
        // what's due, in order
        size_t keep = 0; for (size_t i = 0; i < queue.size(); ++i) { if (queue[i].due < end) { if (now.size() < now.capacity()) now.push_back (queue[i]); } else queue[keep++] = queue[i]; } queue.resize (keep);
        std::sort (now.begin(), now.end(), [] (auto& a, auto& b) { return a.due != b.due ? a.due < b.due : a.order < b.order; });
        keep = 0; for (auto& q : now) { if (q.due < c.pos - 0.02) continue;      /* joined part way through a step: that note has gone */ Due d; d.at = std::clamp ((int) std::ceil ((q.due - c.pos) / c.per - 1e-3), 0, c.n); d.who = q.e.who; d.note = (uint8_t) T::note (q.e); d.vel = q.e.vel; d.fx = q.e.fx; d.ends = q.due + T::length (q.e); d.fine = fineOf<T> (q.e, 0); due.push_back (d); if (! d.fx) glow[d.who] = std::max (glow[d.who], d.vel / 127.0f); now[keep++] = q; }
        now.resize (keep, Pending()); expected = end; was = true; return jumped;
    }
    void mix (float* const (*o)[2], const Clock& c) override
    {
        for (int k = 0; k < kParts; ++k) for (int ch = 0; ch < 2; ++ch) band->ext[k][ch] = ext[k][ch];
        band->split = split; const float sps = (float) (1 / c.per), echo = sps * (float) (1 / T::rate (*house)); int at = 0;
        for (size_t i = 0; i < now.size(); ++i) { const int to = due[i].at; if (to > at) { band->render (o, at, to, echo); at = to; } const auto& e = now[i].e; if (ext[e.who][0] && ! e.fx) T::elsewhere (*band, e); else T::on (*band, e, sps); }
        if (c.n > at) band->render (o, at, c.n, echo); now.clear();
    }
    void goTo (int step) override { { Hold g (session); seedNow = seed; memNow = memory; logNow = log; } quiet(); offset = 0; seek (step); rebuild = false; shown = T::choice (*this); expected = -1e9; songStep = step; publish(); }

    void ask (int kind, int who, int note, int vel) override { Hold g (session); if (nAsked < 64) { Request q; q.kind = (uint8_t) kind; q.who = (uint8_t) who; q.note = (uint8_t) note; q.vel = (uint8_t) vel; asked[nAsked++] = q; } }
    void setSeed (uint32_t s) override { seed = std::max (1u, s); rebuild = true; }
    void nextNight() override { auto h = std::make_unique<House>(); { Hold g (viewLock); *h = *view; } const auto m = h->remember(); { Hold g (session); memory = m; seed = (seed * 48271u + 11u) % 99991u + 1u; log.n = 0; } night = m.night; requests = 0; rebuild = true; }
    void forgetEverything() override { { Hold g (session); memory = Memory(); log.n = 0; } night = 1; requests = 0; rebuild = true; }
    void forgetRequests() override { { Hold g (session); log.n = 0; } requests = 0; rebuild = true; }
    int houseBytes() const override { return (int) sizeof (House); }
    bool look (void* into, uint32_t& had) override { if (had == serial.load()) return false; Hold g (viewLock); std::memcpy (into, view.get(), sizeof (House)); had = serial; return true; }
    std::vector<Kept> keptNotes() override { std::vector<Kept> k; k.reserve (kept.size()); Hold g (keptLock); for (size_t i = 0; i < keptN; ++i) k.push_back (kept[(keptAt + kept.size() - keptN + i) % kept.size()]); return k; }

    static constexpr int kForm = 1;
    std::vector<uint8_t> save() override
    {
        auto m = std::make_unique<Memory>(); auto l = std::make_unique<Log>(); uint32_t s; { Hold g (session); *m = memory; *l = log; s = seed; }
        Writer w; w.i32 (kForm); w.i32 ((int) s); w.i32 (m->night); for (auto& r : m->bond) for (float v : r) w.f32 (v); for (float v : m->cross) w.f32 (v);
        Writer own; T::pack (own, *m); w.i32 ((int) own.b.size()); w.raw (own.b.data(), own.b.size()); w.i32 (l->n);     // the length lets a later version add to its end
        for (int i = 0; i < l->n; ++i) { const auto& r = l->r[i]; w.i32 (r.step); for (int b : { (int) r.kind, (int) r.who, (int) r.note, (int) r.vel, (int) r.fromMidi }) w.i8 (b); } return w.b;
    }
    bool load (const uint8_t* p, size_t n) override
    {
        Reader r { p, n }; if (r.i32() != kForm) return false; auto m = std::make_unique<Memory>(); auto l = std::make_unique<Log>(); const auto s = (uint32_t) std::max (1, r.i32()); m->night = r.in32 (1, 99999);
        for (auto& row : m->bond) for (float& v : row) v = r.f32 (-1, 1); for (float& v : m->cross) v = r.f32 (0, 1); const int size = r.i32(); if (! r.ok() || size < 0 || (size_t) size > n - r.at) return false;
        { Reader own { p + r.at, (size_t) size }; auto had = std::make_unique<Memory> (*m); T::unpack (own, *m); if (! own.ok()) *m = *had; } r.at += (size_t) size;
        int count = r.i32(); for (; count > 0 && r.at + 9 <= n; --count) { Request q; q.step = std::max (0, r.i32()); q.kind = (uint8_t) std::clamp (r.i8(), 0, T::kAsks - 1); q.who = (uint8_t) (r.i8() & 15); q.note = (uint8_t) (r.i8() & 127); q.vel = (uint8_t) (r.i8() & 127); q.fromMidi = r.i8() != 0; l->add (q); }
        { Hold g (session); memory = *m; log = *l; seed = s; nAsked = 0; } night = m->night; requests = l->n; rebuild = true; return true;
    }
    int kindOf (int note, uint8_t& data) const override { const int k = T::kindOf (note, data); return k != -2 ? k : Player::kindOf (note, data); }
    const House& inside() const { return *house; }

private:
    struct Pending { double due = 0; Event e; uint32_t order = 0; };
    void generate (bool audible)
    {
        made.n = 0; house->step (T::rules (*this, bpmNow), logNow, made); Hold g (keptLock);
        for (int i = 0; i < made.n; ++i)
        {
            const auto& e = made.e[i]; const double at = T::when (e), len = T::length (e); if (! e.fx) { kept[keptAt] = { at, (float) len, e.who, T::note (e), e.vel, wheelOf (fineOf<T> (e, 0)) }; keptAt = (keptAt + 1) % kept.size(); keptN = std::min (keptN + 1, kept.size()); }
            if (! audible) continue; if (queue.size() < queue.capacity()) queue.push_back ({ at - offset, e, count++ }); if (! e.fx && soon.size() < soon.capacity()) soon.push_back ({ at - offset, len, e.who, (uint8_t) T::note (e), e.vel, fineOf<T> (e, 0) });
        }
    }
    void seek (int step) { house->reset (seedNow, memNow, T::rules (*this, bpmNow)); { Hold g (keptLock); keptN = 0; } while (T::at (*house) < step) generate (false); }
    void publish() { TryHold g (viewLock); if (g.ok) { std::memcpy ((void*) view.get(), house.get(), sizeof (House)); ++serial; } }

    // what the project remembers, guarded by a lock that's only ever held for a copy, and the audio thread's own copies
    SpinLock session, viewLock, keptLock; Memory memory, memNow; Log log, logNow; uint32_t seedNow = 1; Request asked[64]; int nAsked = 0;
    std::unique_ptr<House> house = std::make_unique<House>(), view = std::make_unique<House>(); std::unique_ptr<Band> band = std::make_unique<Band>(); Events made;
    std::vector<Pending> queue, now; uint32_t count = 0; std::vector<Kept> kept; size_t keptAt = 0, keptN = 0;
    double sr = 48000, expected = -1e9, bpmNow = 0; bool was = false; int offset = 0, entered = INT_MIN, shown = INT_MIN;
};

/** The recordings the Goldberg house plays. They have to outlive the player. */
struct Recordings { const void* violin; int violinBytes; const void* viola; int violaBytes; const void* cello; int celloBytes; const void* keys; int keysBytes; struct Pack { const void* ogg; int bytes; }; static constexpr int kPacks = 8; Pack band[kPacks] = {}; /* ravi, otto, slainte, piano, bass, jazz, mud, metal. Any may be missing */ };
/** Puts them where the houses can find them. They aren't copied, so they have to stay where they are. */
void shelve (const Recordings&);
std::unique_ptr<Player> dancePlayer(); std::unique_ptr<Player> goldbergPlayer (const Recordings&); std::unique_ptr<Player> obliquePlayer(); std::unique_ptr<Player> raviPlayer(); std::unique_ptr<Player> ottoPlayer(); std::unique_ptr<Player> slaintePlayer(); std::unique_ptr<Player> dreamPlayer(); std::unique_ptr<Player> beatnikPlayer(); std::unique_ptr<Player> vegaPlayer(); std::unique_ptr<Player> mudPlayer(); std::unique_ptr<Player> metalPlayer();
inline std::unique_ptr<Player> playerOf (int i, const Recordings& r) { shelve (r); return i == 0 ? dancePlayer() : i == 1 ? goldbergPlayer (r) : i == 2 ? obliquePlayer() : i == 3 ? raviPlayer() : i == 4 ? ottoPlayer() : i == 5 ? slaintePlayer() : i == 6 ? dreamPlayer() : i == 7 ? beatnikPlayer() : i == 8 ? vegaPlayer() : i == 9 ? mudPlayer() : metalPlayer(); }
extern int gLadderQuality;     // 1 as in the plug-in, 0 for a slow phone. Set it before prepare()
} // namespace mp
