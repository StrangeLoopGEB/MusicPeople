// The Vega IX house: a station on a far-off planet, with Mrs Pym (swoops), Skip (clangs), Zib (blips) and Dial, who is a robot (generators).
// The music is like the soundtrack of a science fiction film of about 1956: no instruments and no tune, only circuits. Each scene is a set of pitches that
// don't belong to any scale, and how each of the four behaves for as long as it lasts. Between scenes everything surges, then stops dead for a moment.
//
// There's a tiger, who prefers Mrs Pym. Visitors are the crew of a rocket. And something with one eye lives in the cooking pot and wants to get out.
#pragma once
#include "../acoustic/takes.h"
#include "../acoustic/guests.h"

namespace vega
{
using namespace acoustic;
enum { Pym, Skip, Zib, Dial };
inline constexpr Cast kCast[kPeople] = { { "Mrs Pym", "Swoops", "the oscillators", r0, 92, 0.35f, 0.25f, 1.4f }, { "Skip", "Clangs", "the ring modulator", r1, 306, 0.4f, 0.55f, 1.0f }, { "Zib", "Blips", "the bubble machine", r2, 92, 0.25f, 0.3f, 1.1f }, { "Dial", "Generators", "the generator", r3, 306, 0.6f, 0.2f, 1.7f } };

/** s: pitches in semitones from the home note. The rest say what each of them does: how often (1 is usual), and what sort of thing. */
struct Scene { const char* name; int n; float s[6]; float busy[kPeople]; float rise /* which way swoops go, -1 to 1 */, high /* octaves */, speed /* of the generator: 0 slowing, 1 steady, 2 racing */; };
inline constexpr int kScenes = 7;
inline constexpr Scene kScene[kScenes] = {
    { "Landfall", 5, { 0, 3.4f, 6.1f, 10.7f, 13.2f }, { 1.0f, 0.7f, 0.7f, 1.2f }, -0.7f, 0, 0 }, { "Empty desert", 4, { 0, 5.3f, 11.4f, 17.8f }, { 0.8f, 0.35f, 0.3f, 0.7f }, 0.1f, 0.5f, 1 },
    { "The machines below", 5, { 0, 1.6f, 6.6f, 8.3f, 13.9f }, { 0.4f, 1.3f, 1.4f, 1.5f }, 0.2f, -0.5f, 1 }, { "Something outside", 6, { 0, 1.1f, 5.7f, 6.8f, 12.4f, 18.6f }, { 1.0f, 0.9f, 0.4f, 1.6f }, 0.8f, -1, 2 },
    { "Two moons", 5, { 0, 4.2f, 7.3f, 11.6f, 16.1f }, { 1.5f, 0.3f, 0.6f, 0.5f }, 0.3f, 1, 0 }, { "Specimens", 6, { 0, 2.3f, 4.9f, 7.7f, 10.2f, 14.6f }, { 0.5f, 0.6f, 2.0f, 0.5f }, 0, 1, 1 }, { "Red alert", 5, { 0, 1.4f, 6.3f, 7.5f, 12.9f }, { 1.5f, 1.5f, 1.3f, 1.5f }, 1, 0.5f, 2 } };
enum Lines { lIn = 100, lOut, lScan = 110, lDrinks, lScene = 120, lBeastUp = 130, lBroom, lBeaten, lEscaped, lGaveUp, lTigerPym, lTigerOther, lTigerPot, lTigerRoars, lTigerGuest, lCocktail, lEye };
enum TigerAct { tLie = 60, tSit, tSniff, tGlare };

/** What's in the pot. up is how far out it has got. */
struct Beast { float up = 0, vigour = 0.01f /* a step; some nights it's keener than others */; int state = 0 /* 0 simmering, 1 climbing out, 2 out */, next = 10 /* the bar it tries again */, foe = -1 /* one of the four, or 10 + a visitor */, hitAt = -99, hits = 0, tries = 0, beaten = 0, escapes = 0, since = 0; };
inline constexpr float kPotX = 88, kBroomX = 66, kBarX = 350;
/** What goes by outside the Lounge. Only the one with one eye ever stops to look in. */
struct Prowler { int kind = 0 /* 0 one eye, 1 all legs, 2 a slug the size of a bus, 3 several small ones */, state = 0 /* 0 nobody, 1 walking, 2 looking in */, dir = 1, until = 0, next = 5, eerie = 0 /* the bar they stop talking about it */, went = 0, looks = 0; bool nosy = false; float x = 0; };
inline constexpr int kProwlers = 4, kCocktails = 14;
inline constexpr const char* kCocktail[kCocktails] = { "Nebula Sling", "Old Fusioned", "Gin and Ionic", "Zero G and T", "Asteroid Sour", "Escape Velocity", "Airlock Surprise", "Dark Matter on the Rocks", "Event Horizon", "Blue Dwarf", "Solar Flare Fizz", "Long Orbit Iced Tea", "Neutrino Colada", "Bloody Martian" };

class House : public Company<House>
{
public:
    static constexpr uint32_t kRecorded = 0;      // the recordings it plays
    static constexpr int kNames = 12; static float seat (int i) { constexpr float x[kGuests] = { 252, 278, 304, 330, 265, 317, 291, 243 }; return x[i % kGuests]; }
    static const Cast* cast() { return kCast; } static bool carries (int i) { return i != Skip; } static bool solos (int) { return true; }
    int scene = 0, sceneUntil = 0, silence = 0 /* until this step */, claim = 0, soloist = -1, soloUntil = 0, keyRule = -1, scenes = 0; float dread = 0; Body tiger; int tigerUntil = 6, tigerWith = -1, roars = 0; Beast beast; Rng yonder; Prowler prowler; int mixer = -1 /* one of the four, or 10 + a visitor */, mixUntil = 0, mixed = 0;

    const Scene& now() const { return kScene[scene]; } float baseNote() const { return 48.0f + (float) (tonic > 6 ? tonic - 12 : tonic); } float push() const { return 1; }

    // ---------------------------------------------------------------- the circuits
    void begin (const Rules& k) { door.seed (paws.next()); yonder.seed (door.s ^ 0x517Eull); tonic = std::clamp (k.key, 0, 11); keyRule = k.key; scene = k.piece > 0 ? k.piece - 1 : rng.one ({ 0, 0, 1, 4 }); lasts (k); for (auto& r : p) r.nextAt = n + 5 * r.id; p[Dial].nextAt = 0; tiger.x = 120; tiger.f = 2; tiger.at = r0; tiger.act = tLie; tigerWith = Pym; note (lScene, scene, 0); }
    void lasts (const Rules& k) { sceneUntil = bar() + 9 + (int) (k.patience * 0.32f) + rng.i (0, 7); dread = 0; ++scenes; }
    /** Up it all goes, and then nothing at all. */
    void change (const Rules& k)
    {
        auto& g = rng; const int was = scene; scene = k.piece > 0 ? k.piece - 1 : (scene + g.i (1, kScenes - 1)) % kScenes; lasts (k); claim = 0; for (auto& r : p) { r.clear(); if (! able (r.id)) continue; if (r.id == Pym) for (int i = 0; i < 3; ++i) add (r, (float) n + 0.4f * (float) i, 11, 24 + kScene[was].s[i], 0.62f, iSwoop, -g.in (14, 26), 0.8f); if (r.id == Skip) for (int i = 0; i < 9; ++i) add (r, (float) n + 11 * std::sqrt ((float) i / 9), 2, 12 + 2.3f * (float) i, 0.4f + 0.04f * (float) i, iClang, 0, 0.9f); if (r.id == Dial) add (r, (float) n, 13, -12, 0.75f, iThrob, 9, 0.9f).how = mGamak; r.nextAt = n + 28 + 5 * r.id; } silence = n + 24; if (scene != was) note (lScene, scene, 0);
    }
    void decide (int) { claim = 1; } void hurry (bool on) { if (on) sceneUntil = std::min (sceneUntil, bar() + 3); } void solo (Person& r) { note (dSolo, r.id, 0); soloist = r.id; soloUntil = bar() + 8; r.nextAt = std::min (r.nextAt, n + 2); } void settleIn (Person& r) { r.nextAt = std::max (n, silence); } bool mayLeave (int) const { return true; }
    static Tone& add (Person& r, float t, float len, float p_, float v, int ins, float slide = 0, float orn = 0.5f, float dull = 0) { Tone x; t = std::max (0.0f, t); x.at = (int32_t) std::floor (t); x.off = t - (float) x.at; x.len = len; x.p = p_; x.v = v; x.ins = (uint8_t) ins; x.slide = slide; x.orn = orn; x.dull = dull; r.push (x); return r.q[r.nq - 1]; }
    static void sort (Person& r) { for (int i = 1; i < r.nq; ++i) { const Tone x = r.q[i]; int j = i; while (j > 0 && (float) (r.q[j - 1].at - x.at) + r.q[j - 1].off - x.off > 1e-4f) { r.q[j] = r.q[j - 1]; --j; } r.q[j] = x; } }
    /** A pitch from the scene, or somewhere near it if they're drifting. */
    float pitch (float octave) { auto& g = rng; const auto& c = now(); return c.s[g.i (0, c.n - 1)] + 12 * std::round (octave) + (g.chance (drift) ? g.in (-0.8f, 0.8f) : 0.0f); }
    void music (const Rules& k, Events& out)
    {
        const int b = bar(); volts = k.fire / 100; drift = k.orn / 100; wild_ = k.beat == 0 ? 0.5f : k.beat == 1 ? 0.12f : k.beat == 2 ? 0.55f : 1.0f; if ((n & 15) == 0)
        {
            if (keyRule != k.key) { keyRule = k.key; wantKey = -1; tonic = std::clamp (k.key, 0, 11); } if (wantKey >= 0 && wantKey != tonic) tonic = wantKey; dread = std::clamp (1 - (float) (sceneUntil - b) / 14.0f, 0.0f, 1.0f); if (k.piece > 0 && scene != k.piece - 1) change (k); else if (claim) change (k); else if (b >= sceneUntil) { if (k.form == 0 || k.piece > 0) change (k); else lasts (k); } if (soloist >= 0 && b >= soloUntil) soloist = -1;
        }
        for (auto& r : p) if (able (r.id) && r.idle() && n >= r.nextAt) { r.clear(); if (r.id == Pym) swoop (r); else if (r.id == Skip) clang (r); else if (r.id == Zib) blips (r); else generate (r); sort (r); } for (auto& r : p) queue (r, baseNote(), out, soloist >= 0 && soloist != r.id ? 0.5f : 1.0f);
    }
    /** How long to leave it, in steps: less when the scene is busy, the volts are up or it's about to break. */
    float gap (const Person& r, float usual) { const float b = now().busy[r.id] * (0.55f + 0.95f * volts) * (1 + 0.5f * r.extra) * (1 + 0.8f * dread * now().rise * (now().rise > 0 ? 1.0f : 0.0f)) * (soloist == r.id ? 1.8f : 1.0f); return usual * rng.in (0.6f, 1.4f) / std::max (0.2f, b); }
    /** Mrs Pym turns a knob, slowly, and something very large goes past. */
    void swoop (Person& r)
    {
        auto& g = rng; const auto& c = now(); const float up = g.chance (0.5f + 0.4f * c.rise) ? 1.0f : -1.0f, o = 1 + c.high + (g.chance (0.3f) ? 1.0f : 0.0f); float t = (float) n + g.in (0, 0.9f); const int many = g.chance (0.35f + 0.3f * wild_) ? g.i (2, 4) : 1; float a = pitch (o); for (int i = 0; i < many; ++i)
        {
            const float len = many > 1 ? g.in (6, 15) : g.in (14, 36), from = -up * g.in (3, 9 + 17 * wild_); auto& x = add (r, t, len, a, g.in (0.42f, 0.66f) + 0.12f * dread, iSwoop, from, std::clamp (0.25f + 0.6f * drift + 0.4f * dread, 0.0f, 1.3f)); if (g.chance (0.10f + 0.25f * wild_ * dread)) x.how = mGamak; if (g.chance (0.3f)) add (r, t + g.in (0, 1.5f), len * 0.9f, a + g.one ({ 6, 7, 11, 13 }) + 0.3f, 0.34f, iSwoop, from * g.in (0.6f, 1.2f), 0.6f); t += len * g.in (0.55f, 1.05f); a = std::clamp (a + up * g.in (1, 7), 0.0f, 43.0f);
        }
        r.nextAt = (int) (t + gap (r, 9));
    }
    /** Skip hits things with a ring modulator: one great toll, a scatter, or a bounce that gets faster as it dies. */
    void clang (Person& r)
    {
        auto& g = rng; const auto& c = now(); const float t = (float) n + g.in (0, 0.9f), x = g.f(), hot = 0.3f + 0.7f * wild_; if (x < 0.42f) { auto& a = add (r, t, g.in (12, 30), pitch (c.high) - (g.chance (0.4f) ? 12.0f : 0.0f), g.in (0.55f, 0.8f), iClang, g.in (-1.5f, 0.5f), hot, 0.35f); a.how = mAndolan; if (g.chance (0.5f)) add (r, t + g.in (0.1f, 2), 16, pitch (c.high + 1), 0.4f, iClang, 0, hot).how = mAndolan; }
        else if (x < 0.72f) { const float q = pitch (c.high + 1); float d = g.in (2.4f, 4), z = t; for (int i = 0; i < 14 && d > 0.22f; ++i) { add (r, z, std::max (0.8f, d * 1.4f), q + (float) i * 0.12f, 0.62f - 0.028f * (float) i, iClang, 0, hot, 0.1f); z += d; d *= g.in (0.76f, 0.84f); } } else { const int m = g.i (3, 6 + (int) (5 * volts)); float z = t; for (int i = 0; i < m; ++i) { add (r, z, g.in (1.5f, 6), pitch (c.high + (float) g.i (0, 2)), g.in (0.3f, 0.62f), iClang, g.in (-3, 3), hot, g.in (0, 0.5f)); z += g.in (0.4f, 2.6f); } }
        r.nextAt = n + (int) (8 + gap (r, 15));
    }
    /** Zib's machine talks to itself. */
    void blips (Person& r)
    {
        auto& g = rng; const auto& c = now(); const int kind = g.i (0, 4), m = g.i (7, 14 + (int) (16 * volts)); float t = (float) n + g.in (0, 0.9f), d = g.in (0.34f, 0.9f), a = pitch (c.high + 1), b = pitch (c.high + 2); const float to = g.in (0.93f, 1.09f); if (b > 50) b -= 12; for (int i = 0; i < m && r.nq < 60; ++i)
        {
            float q = a; if (kind == 0) q = pitch (c.high + 1) + 12.0f * (float) g.i (0, 1); else if (kind == 1) q = a + (float) i * g.in (0.7f, 1.5f); else if (kind == 2) q = i % 2 ? b : a; else if (kind == 3) q = b - (float) i * 1.1f; else q = a + 9 * std::sin ((float) i * 0.9f); if (! g.chance (0.12f)) add (r, t, d * g.in (0.5f, 1.3f) + 0.25f, std::clamp (q, 0.0f, 58.0f), g.in (0.3f, 0.58f), iBlip, g.chance (0.6f) ? g.in (3, 16) : -g.in (2, 9), g.in (0.1f, 0.4f + 0.8f * wild_)); t += d; d = std::clamp (d * to, 0.25f, 1.8f);
        }
        r.nextAt = (int) (t + gap (r, 17));
    }
    /** Dial minds the generator, and the rack of oscillators that nobody has ever turned off. */
    void generate (Person& r)
    {
        auto& g = rng; const auto& c = now(); const float len = g.in (44, 84), t = (float) n; const int how = c.speed > 1.5f ? mGamak : c.speed < 0.5f ? mAndolan : mPlain; if (g.chance (0.35f + 0.4f * c.busy[Dial])) add (r, t, len, pitch (-1) - (g.chance (0.35f) ? 12.0f : 0.0f), 0.55f + 0.2f * dread, iThrob, c.rise * g.in (0, 5), 0.25f + 0.5f * volts, 0.3f).how = (uint8_t) how; add (r, t + g.in (0, 6), len + 10, pitch (c.high > 0.4f ? 1.0f : 0.0f), g.in (0.45f, 0.65f), iHaze, 0, 0.4f + drift); if (g.chance (0.4f)) add (r, t + g.in (8, 30), len * 0.6f, pitch (1), 0.4f, iHaze, 0, 0.6f + drift); r.nextAt = n + (int) (len * g.in (0.72f, 0.95f));
    }
    void echo (Person& r) { r.clear(); static constexpr int ins[4] = { iSwoop, iClang, iBlip, iHaze }; for (int i = 0; i < r.nPhrase; ++i) add (r, (float) (n + 1 + i * 3), r.id == Dial ? 14.0f : r.id == Zib ? 1.0f : 4.5f, (float) r.phrase[i] - baseNote(), 0.72f, ins[r.id], r.id == Pym && i ? (float) (r.phrase[i - 1] - r.phrase[i]) : 0.0f, 0.4f); r.nextAt = n + r.nPhrase * 3 + 8; }
    void wild (Person& r, Events& out) { auto& g = rng; if (! g.chance (0.24f)) return; Event e; e.step = n; e.who = (uint8_t) r.id; e.vel = (uint8_t) g.i (70, 108); e.off = g.in (0, 0.5f); static constexpr int ins[4] = { iSwoop, iClang, iBlip, iThrob }; e.ins = (uint8_t) ins[r.id]; e.len = g.in (1, 5); e.pitch (baseNote() + (float) (r.id == Dial ? g.i (-12, 6) : g.i (8, 38)) + 0.37f); e.slide = g.in (-18, 18); e.how = mGamak; e.orn = 1.3f; out.add (e); }

    // ---------------------------------------------------------------- the pot
    void special (const Request& q, const Rules&, Events&) { if (q.kind == qPot && beast.state == 0) beast.next = 0; }
    bool fighting (int i) const { return beast.foe == i; }
    void beastBar (Events& out)
    {
        auto& b = beast; auto& d = door; const int at = bar(); if (b.state == 0) { if (at >= b.next) { b.state = 1; b.vigour = d.in (0.0085f, 0.0175f); b.since = at; ++b.tries; b.hits = 0; note (lBeastUp, 0, 0); noise (out, xGrowl, 0.55f, 1, 38); callHelp(); } return; }
        if (b.state == 1 && b.foe < 0) callHelp(); if (b.state == 2 && at >= b.since) { b.state = 0; b.up = 0; b.next = at + d.i (12, 26); b.foe = -1; note (lGaveUp, 0, 0); }
        if (d.chance (0.35f)) noise (out, xGrowl, 0.4f, 1, (float) d.i (36, 43)); for (auto& r : p) if (r.act == aKitchen && ! fighting (r.id) && d.chance (0.4f)) yap (r, 1); for (auto& g : guest) if (g.here() && g.at == rKitchen && g.act != gBroom && g.act != aWalk && d.chance (0.5f)) greet (g, hBeast, 24);
    }
    /** Whoever's nearest gets the broom. If nobody's visiting, and somebody can be spared, one of the four comes down. */
    void callHelp()
    {
        int best = -1; float far_ = 1e9f; for (int i = 0; i < kGuests; ++i) { auto& g = guest[i]; if (! g.here() || g.act == gOut || (g.act == aWalk && (g.fresh || g.then == gOut))) continue; const float w = std::abs (g.x - kBroomX) + 160.0f * (float) g.f; if (w < far_) { far_ = w; best = 10 + i; } } for (auto& r : p) if (r.act == aKitchen && std::abs (r.x - kBroomX) < far_) { far_ = std::abs (r.x - kBroomX); best = r.id; }
        if (best < 0) for (auto& r : p) if (r.act == aLounge || (able (r.id) && canGo (r.id) && door.chance (0.4f))) { best = r.id; break; } if (best < 0) return; beast.foe = best; note (lBroom, best, 0); if (best >= 10) { auto& g = guest[best - 10]; greet (g, hBeast, 22); send (g, rKitchen, kBroomX, gBroom); g.until = bar() + 40; } else { auto& r = p[best]; yap (r, 1); r.clear(); go (r, rKitchen, kBroomX, aKitchen); }
    }
    bool atThePot() const { const int f = beast.foe; if (f < 0) return false; if (f >= 10) return guest[f - 10].here() && guest[f - 10].act == gBroom; return p[f].act == aKitchen && std::abs (p[f].x - kBroomX) < 4; }
    void beastStep (Events& out)
    {
        auto& b = beast; if (b.state != 1) { b.up = b.state == 2 ? 1.0f : std::max (0.0f, b.up - 0.03f); return; } const int f = b.foe; if (f >= 10 && (! guest[f - 10].here() || (guest[f - 10].act != gBroom && ! (guest[f - 10].act == aWalk && guest[f - 10].then == gBroom)))) b.foe = -1; else if (f >= 0 && f < 10 && p[f].act != aKitchen && ! (p[f].act == aWalk && p[f].then == aKitchen)) b.foe = -1;
        b.up += b.vigour; if (atThePot()) { if (f < 10) { p[f].until = bar() + 2; p[f].dir = 1; } else guest[f - 10].dir = 1; if (n - b.hitAt >= 6 && b.up > 0.12f) { b.hitAt = n; ++b.hits; if (! door.chance (0.22f)) b.up = std::max (0.0f, b.up - door.in (0.06f, 0.15f)); noise (out, xThud, 0.9f, 1); noise (out, xSquelch, 0.6f, 1, (float) door.i (40, 50), 0.15f); if (door.chance (0.25f)) { if (f < 10) yap (p[f], 2); else greet (guest[f - 10], hBeast, 16); } } }
        if (b.up <= 0.12f && b.hits > 2) { b.up = std::max (0.0f, b.up); b.state = 0; ++b.beaten; b.next = bar() + door.i (12, 28); note (lBeaten, f, 0); if (f >= 10) { greet (guest[f - 10], hWon, 26); guest[f - 10].until = bar() + 2; guest[f - 10].act = gStand; } else if (f >= 0) { yap (p[f], 3); p[f].until = bar() + 2; } b.foe = -1; return; } if (b.up >= 1) { b.up = 1; b.state = 2; b.since = bar() + door.i (3, 5); ++b.escapes; note (lEscaped, 0, 0); noise (out, xGrowl, 0.9f, 1, 45); if (f >= 10 && guest[f - 10].act == gBroom) { guest[f - 10].act = gStand; guest[f - 10].until = bar() + 1; } b.foe = -1; }
    }

    // ---------------------------------------------------------------- outside, and the cocktail cabinet
    /** Did anybody else see that? */
    void wonder()
    {
        int them[kPeople + kGuests], c = 0; for (auto& r : p) if (r.at == rLounge && r.act != aArgue) them[c++] = r.id; for (int i = 0; i < kGuests; ++i) if (guest[i].here() && guest[i].at == rLounge) them[c++] = 10 + i; if (! c) for (auto& r : p) if (r.at != rNowhere && r.act != aArgue) them[c++] = r.id; if (! c) return;
        const int w = them[yonder.i (0, c - 1)], pick = yonder.i (0, 9999); if (w < 10) mutter (p[w], 5, pick); else told (guest[w - 10], hWatched, pick);
    }
    void prowlBar()
    {
        auto& o = prowler; auto& y = yonder; const int b = bar(); if (o.state == 0 && b >= o.next) { o.kind = y.chance (0.45f) ? 0 : y.i (1, kProwlers - 1); o.dir = y.chance (0.5f) ? 1 : -1; o.x = o.dir > 0 ? 214.0f : 370.0f; o.state = 1; o.nosy = o.kind == 0 && y.chance (0.65f); ++o.went; }
        else if (o.state == 2 && b >= o.until) { o.state = 1; o.eerie = b + 5; } if (o.state != 2 && b < o.eerie && b >= o.eerie - 4) wonder();
    }
    void prowlStep()
    {
        auto& o = prowler; if (o.state != 1) return; const float was = o.x; o.x += (float) o.dir * (o.kind == 2 ? 0.75f : o.kind == 3 ? 1.6f : 1.05f); if (o.nosy && (was - 292) * (o.x - 292) <= 0) { o.x = 292; o.state = 2; o.nosy = false; o.until = bar() + yonder.i (3, 5); ++o.looks; note (lEye, 0, 0); return; } if (o.x < 212 || o.x > 372) { o.state = 0; o.next = bar() + yonder.i (4, 11); }
    }
    /** One at a time at the cabinet. Visitors go for themselves; one of the four goes when there's room. */
    void barBar()
    {
        const int b = bar(); if (mixer >= 10) { const auto& g = guest[mixer - 10]; if (! g.here() || (g.act != gMix && ! (g.act == aWalk && g.then == gMix))) mixer = -1; } else if (mixer >= 0)
        {
            auto& r = p[mixer]; if (r.act != aLounge && ! (r.act == aWalk && r.errand)) mixer = -1; else if (r.act == aLounge && std::abs (r.x - kBarX) < 2) { r.dir = 1; if (mixUntil == 0) mixUntil = b + 2; else if (b >= mixUntil) { const int c = yonder.i (0, kCocktails - 1); mutter (r, 6, c); note (lCocktail, mixer, c); ++mixed; r.until = std::max (r.until, b + 3); errand (r, rLounge, spot (rLounge, r.id), aLounge); mixer = -1; } } return;
        }
        if (mixer < 0) for (auto& r : p) if (r.act == aLounge && r.until > b + 2 && yonder.chance (0.3f)) { mixer = r.id; mixUntil = 0; errand (r, rLounge, kBarX, aLounge); break; }
    }

    // ---------------------------------------------------------------- the crew
    void guestLife (Guest& g, int i, const Rules&)
    {
        const int b = bar(); auto& d = door; if (g.act == gBroom) { g.until = b + 4; if (beast.foe != 10 + i) { g.act = gStand; g.until = b + 1; } return; } if (g.act == gMix) { g.holds = 1 + yonder.i (0, kCocktails - 1); ++mixed; note (lCocktail, 10 + i, g.holds - 1); greet (g, hMix, 26); g.sayPick = g.holds - 1; send (g, rLounge, seat (i), gStand); g.until = b + 4; if (mixer == 10 + i) mixer = -1; return; } if (g.at != rLounge) { send (g, rLounge, seat (i), gStand); g.until = b + d.i (3, 5); return; } const float x = d.f(); ++g.had; if (g.had > 7 && x < 0.10f) { leave (g); return; }
        if (x < 0.34f) { const int w = d.i (0, 3); send (g, kCast[w].room, (float) kCast[w].homeX + (kRoom[kCast[w].room].side ? -50.0f : 58.0f) + (float) d.i (-6, 6), d.chance (0.55f) ? gListen : gScan); g.until = b + d.i (4, 7); return; } if (x < 0.52f) { send (g, rKitchen, 112.0f + 13.0f * (float) (i % 4), gScan); g.until = b + d.i (3, 6); return; } if (x < 0.66f) { g.act = gDance; g.until = b + d.i (3, 6); greet (g, hDance); return; } if (mixer < 0 && d.chance (0.6f)) { mixer = 10 + i; send (g, rLounge, kBarX, gMix); g.until = b + 1; return; } g.act = d.chance (0.3f) ? gScan : gStand; g.until = b + d.i (3, 6); greet (g, g.act == gScan ? hScan : hDrink); if (g.act == gStand && d.chance (0.15f)) note (lDrinks, g.name, 0);
    }
    void guestArrives (Guest& g, int i) { g.fresh = false; if (g.act == gBroom) { g.dir = 1; return; } if (g.act == gMix) { g.dir = 1; g.until = bar() + 2; return; } if (g.act == gListen) { greet (g, hListen); g.dir = kRoom[g.at].side ? 1 : -1; } else if (g.act == gScan) { greet (g, hScan); if (door.chance (0.3f)) note (lScan, g.name, g.at); g.dir = g.at == rKitchen ? -1 : kRoom[g.at].side ? 1 : -1; } else g.dir = i % 2 ? -1 : 1; }

    // ---------------------------------------------------------------- the tiger
    static int roomIn (const Body& q) { return q.at; } void petHides() { if (tiger.act != aWalk) toPym (false); } void petArrives (const Rules&, Events&) {}
    void toPym (bool say) { const auto& m = p[Pym]; const int room = m.at == rNowhere ? (m.act == aWalk ? m.to : (int) r0) : m.at; tigerWith = Pym; const float x = m.act == aWalk && m.nw ? (float) m.w[m.nw - 1].x : m.x; go (tiger, room, std::clamp (x + (room == r0 && x > 80 ? -36.0f : 26.0f), 36.0f, 374.0f), paws.chance (0.7f) ? tLie : tSit); if (say) note (lTigerPym, 0, 0); }
    void prod (const Rules&, Events& out) { ++roars; noise (out, xRoar, 0.9f, 1, 40); note (lTigerRoars, 0, 0); tiger.act = tiger.act == aWalk ? (int) aWalk : (int) tGlare; tigerUntil = bar() + 1; for (auto& g : guest) if (g.here() && g.at == tiger.at && g.act != gBroom && g.act != aWalk) greet (g, hTiger, 26); }
    void tigerBar (const Rules& k, Events& out)
    {
        auto& g = paws; const int b = bar(); auto& m = p[Pym]; if (tiger.act == aWalk) return; if (tigerWith == Pym && m.at != rNowhere && m.at != tiger.at) { toPym (false); tigerUntil = b + g.i (6, 14); return; }     // where she goes, he goes
        if (tigerWith == Pym && m.at == tiger.at) { if (g.chance (0.08f)) yap (m, 0); if (tiger.act == tLie && g.chance (0.30f)) noise (out, xPurr, 0.42f, 1); } else if (tiger.at != rNowhere) for (auto& q : guest) if (q.here() && q.at == tiger.at && q.act != aWalk && q.act != gBroom && door.chance (0.12f)) greet (q, hTiger, 24); if (b < tigerUntil) return; tigerUntil = b + (tigerWith == Pym ? g.i (4, 8) : g.i (8, 18));
        const float stay = k.pet == 0 ? 0.88f : k.pet == 1 ? 0.76f : 0.62f; if (tigerWith != Pym || g.chance (stay)) { if (tigerWith == Pym) { tiger.act = g.chance (0.7f) ? tLie : tSit; tigerUntil = b + g.i (8, 18); return; } toPym (true); return; } tigerUntil = b + g.i (3, 7); const float x = g.f(); if (x < 0.35f) { tigerWith = -1; go (tiger, rKitchen, 118, tSniff); note (lTigerPot, 0, 0); return; } if (x < 0.65f) { tigerWith = -1; go (tiger, rLounge, 256, tGlare); note (lTigerGuest, 0, 0); return; } tigerWith = g.i (1, 3); const auto& c = kCast[tigerWith]; go (tiger, c.room, (float) c.homeX + (kRoom[c.room].side ? -44.0f : 62.0f), tSit); note (lTigerOther, tigerWith, 0);
    }
    void petLife (const Rules& k, Events& out) { guestBar (k); barBar(); prowlBar(); beastBar (out); tigerBar (k, out); for (auto& r : p) if (r.act == aKitchen && beast.state == 0 && bar() > r.since && door.chance (0.12f)) yap (r, 4); }
    void petMusic (const Rules&, Events& out) { guestStep(); prowlStep(); walk (tiger, 5.2f); beastStep (out); for (auto& q : guest) if (q.here() && q.act == gScan && (n + q.seat * 7) % 20 == 0) noise (out, xScan, 0.4f, 1, 86.0f + (float) (q.seat % 4) * 2); }
    float volts = 0.5f, drift = 0.5f, wild_ = 0.5f;
    template <typename B> static void dress (B& b, const House& h) { b.tape = std::min (1.0f, b.buzz / 1.6f); b.buzz = 0; b.mains = 0; int c = 0; for (auto& g : h.guest) c += g.here() && g.at == rLounge; b.crowd = std::min (0.7f, 0.08f * (float) c); }
};
} // namespace vega
