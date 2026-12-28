// What the pictures of the Ravi and Otto houses share: who is where, who's saying what, and a few shapes to draw with.
#pragma once
#include "../info.h"
#include "../picture.h"
#include "household.h"

namespace acoustic
{
using pix::uint32;
inline void px (pix::Graphics& g, uint32 c, float x, float y, float w, float h) { g.setColour (pix::Colour (c)); g.fillRect (pix::roundToInt (x), pix::roundToInt (y), pix::roundToInt (w), pix::roundToInt (h)); }
inline uint32 shade (uint32 c, float a) { return pix::Colour (c).withAlpha (a).getARGB(); }
/** A disc, or an ellipse, in whole pixels. */
inline void disc (pix::Graphics& g, uint32 c, float cx, float cy, float rx, float ry) { for (int y = (int) -std::ceil (ry); y <= (int) std::ceil (ry); ++y) { const float u = 1 - (float) (y * y) / (ry * ry + 0.01f); if (u <= 0) continue; const float w = std::round (rx * std::sqrt (u)); if (w > 0) px (g, c, cx - w, cy + (float) y, w * 2, 1); } }
inline void line (pix::Graphics& g, uint32 c, float x0, float y0, float x1, float y1, float w = 1) { const int n = std::max (1, (int) std::max (std::abs (x1 - x0), std::abs (y1 - y0))); for (int i = 0; i <= n; ++i) { const float u = (float) i / (float) n; px (g, c, x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, w, w); } }
/** A pointed arch, filled. */
inline void arch (pix::Graphics& g, uint32 c, float x, float y, float w, float h, float rise) { for (float j = 0; j < h; ++j) { const float u = j < rise ? std::sqrt (1 - (1 - j / rise) * (1 - j / rise)) : 1.0f, half = std::round (w * 0.5f * u); if (half > 0) px (g, c, x + w * 0.5f - half, y + j, half * 2, 1); } }
struct Look { uint32 hair, skin, top, under, leg, shoe; };

template <typename H> class HousePicture : public mp::Picture
{
public:
    void* house() override { return h.get(); } int bytes() const override { return (int) sizeof (H); }
    void frame (double ms) override
    {
        const double dt = pass (ms); auto follow = [dt] (At& a, float X, float Y, float rate) { if (a.x < -20 || a.x == -1 || std::abs (X - a.x) > 90 || std::abs (Y - a.y) > 80) { a = { X, Y }; return; } const float q = 1 - std::exp (-(float) dt * rate); a.x += (X - a.x) * q; a.y += (Y - a.y) * q; };
        for (int i = 0; i < 4; ++i) { follow (at[i], h->p[i].drawX(), h->p[i].drawY(), 8); beat[i] = std::max (beat[i] * std::exp (-(float) dt * 5), takeGlow (i)); } follow (at[4], h->pet.x, h->pet.y, h->pet.going ? 9.0f : 14.0f); takeGlow (4); moving += dt; picture();
    }
    int figures() const override { return 5; }
    mp::Figure figure (int i) const override
    {
        mp::Figure f; f.x = at[i].x; f.y = at[i].y; f.here = true; if (i == 4) { f.kind = 3; f.head = 18; f.talks = false; f.here = h->pet.act != hiddenPet || h->pet.going; return f; }
        const auto& r = h->p[i]; f.head = own (r) ? 30 : 36; f.talks = r.say != sNone && h->n <= r.sayUntil; f.mad = h->mad (i); f.say = sayText (r.say, r.sayPick); return f;
    }
    int bar() const override { return h->bar() + 1; } int step() const override { return h->n; } pix::String plays (int i) const override { return H::cast()[i].ins; }
    mp::Mood mood (int i) const override { return { h->p[i].bored, h->p[i].cross, h->sounding (i), h->mad (i) }; } float bond (int i, int j) const override { return h->mem.bond[i][j]; }
    int diaryCount() const override { return h->nDiary; } int diaryBar (int i) const override { return h->diary[i].bar; } bool diaryLoud (int i) const override { const int l = h->diary[i].line; return l == dRow || l == dStormed; } pix::String diary (int i) const override { return diaryText (h->diary[i]); }
    int click (float x, float y) const override { return std::hypot (at[4].x - x, (at[4].y + petMiddle() - y) * 1.2f) < 13 ? (int) qPet : -1; }

protected:
    virtual void picture() = 0; virtual pix::String sayText (int say, int pick) const = 0; virtual pix::String diaryText (const Diary&) const = 0; virtual float petMiddle() const { return -7; }
    static bool own (const Person& r) { return r.at == H::cast()[r.id].room && (r.act == aPlay || r.act == aSulk); }
    static pix::String choose (const std::vector<const char*>& v, int pick) { return v.empty() ? pix::String() : pix::String (v[(size_t) pick % v.size()]); }
    static pix::String noteName (int pc) { static const char* const n[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return n[((pc % 12) + 12) % 12]; }
    /** The lines every house's diary has. */
    static pix::String usual (const Diary& d, const char* lounge)
    {
        const auto& A = H::cast()[std::clamp (d.a, 0, 3)]; const auto& B = H::cast()[std::clamp (d.b, 0, 3)]; const pix::String a (A.name), b (B.name); switch (d.line)
        {
            case dKitchen: return a + " is in the kitchen"; case dLounge: return a + lounge; case dFiddle: return a + " is trying " + B.kit; case dDropIn: return a + " has dropped in on " + b; case dOffToSee: return a + " is off to see " + b; case dBored: return a + " has got restless"; case dRow: return a + " and " + b + " are having a row!"; case dMadeUp: return a + " and " + b + " have made up";
            case dStormed: return a + " stormed off. Both are sulking"; case dSulkOver: return a + " has stopped sulking"; case dBack: return a + " is back at " + A.kit; case dYes: return a + " says yes, for about " + pix::String (d.b) + " bars"; case dShared: return a + " and " + b + " have been comparing notes"; case dEcho: return a + " is trying out your tune"; default: return {};
        }
    }
    pix::String doing (int i, const char* lounge) const
    {
        const auto& r = h->p[i]; const pix::String host (H::cast()[r.host].name); switch (r.act)
        {
            case aArgue: { int o = -1; for (auto& w : h->row) if (w.on) o = w.a == i ? w.b : w.b == i ? w.a : o; return pix::String ("Arguing with ") + (o < 0 ? "someone" : H::cast()[o].name); } case aSulk: return "Sulking, hardly playing"; case aReady: return "Sitting down again"; case aLounge: return lounge; case aKitchen: return "In the kitchen"; case aVisit: return "In with " + host;
            case aWalk: return r.then == aReady ? pix::String ("On the way back") : r.then == aVisit ? "Off to see " + host : pix::String ("Off for a break"); default: break;
        }
        const int left = r.follow - h->bar(); if (r.follow && left > 0) return "Doing as asked, " + pix::String (left) + (left == 1 ? " bar left" : " bars left"); return {};
    }
    /** What they've got lined up, as a small score between two steps. */
    mp::Strip score (int i, int from, int to) const
    {
        mp::Strip s; const auto& r = h->p[i]; float lo = 99, hi = -99; for (int k = 0; k < r.nq; ++k) if (r.q[k].at >= from && r.q[k].at < to) { lo = std::min (lo, r.q[k].p); hi = std::max (hi, r.q[k].p); } const float L = (float) std::max (1, to - from), span = std::max (5.0f, hi - lo); const bool on = h->sounding (i); if (! on) return s;
        for (int k = 0; k < r.nq; ++k) { const auto& q = r.q[k]; if (q.at < from || q.at >= to) continue; const float a = ((float) (q.at - from) + q.off) / L; s.marks.push_back ({ a, std::clamp (q.len / L, 0.008f, 1 - a), std::clamp ((q.p - lo) / span, 0.0f, 1.0f), q.ins == iChikari ? 2 : 0, running && h->n - 2 >= q.at && (float) (h->n - 2) < (float) q.at + q.off + q.len }); }
        const float now = (float) (h->n - 2 - from) / L; if (now >= 0 && now <= 1) s.marks.push_back ({ now, 0, 0.5f, 3, true }); return s;
    }

    // ---- people. Everything is in whole pixels, from the feet up
    struct Pose { float x, foot, y, head, w; bool right, walk, argue, seated; float st; };
    Pose person (pix::Graphics& g, const Person& r, const Look& c, bool floor /* cross-legged, not on a stool */, bool robe)
    {
        const float tt = (float) t; Pose q; q.walk = r.act == aWalk && running; q.argue = r.act == aArgue && running; q.seated = own (r); q.right = q.seated || r.dir > 0; q.w = 10; q.x = std::round (at[r.id].x); q.foot = std::round (at[r.id].y); if (q.argue) { q.foot -= std::round (std::abs (std::sin (tt * 10 + r.id)) * 3); q.x += std::round (std::sin (tt * 21 + r.id)); } q.st = q.walk ? (float) ((int) (tt * 5) % 2) : 0;
        q.y = q.foot + (q.seated ? floor ? 8.0f : 3.0f : 0.0f) + (q.seated && running ? std::round (beat[r.id]) : 0.0f); const float X = q.x - q.w / 2, Y = q.y; const bool R = q.right; auto p = [&g] (uint32 a, float x, float y, float w, float h2) { px (g, a, x, y, w, h2); };
        if (q.seated && floor) { p (c.leg, X - 5, q.foot - 6, q.w + 10, 5); p (c.under, X - 3, q.foot - 7, q.w + 6, 2); p (c.skin, X - 6, q.foot - 3, 5, 2); p (c.skin, X + q.w + 1, q.foot - 3, 5, 2); }
        else if (q.seated) { p (c.leg, X, q.foot - 12, q.w + 5, 5); p (c.leg, X + q.w + 1, q.foot - 10, 4, 9); p (c.leg, X + q.w - 4, q.foot - 10, 3, 9); p (c.shoe, X + q.w + 1, q.foot - 2, 6, 2); p (c.shoe, X + q.w - 4, q.foot - 2, 4, 2); }
        else if (robe) { p (c.leg, X, Y - 12, q.w, 10); p (c.under, X + (R ? 0.0f : q.w - 2), Y - 12, 2, 10); p (c.shoe, X + 1 - q.st, q.foot - 2, 4, 2); p (c.shoe, X + q.w - 5 + q.st, q.foot - 2, 4, 2); }
        else { p (c.leg, X + 1 - q.st, Y - 12, 4, 10); p (c.leg, X + q.w - 5 + q.st, Y - 12, 4, 10); p (c.shoe, X + (R ? 1.0f : 0.0f) - q.st, q.foot - 2, 5, 2); p (c.shoe, X + q.w - 5 + q.st, q.foot - 2, 5, 2); }
        p (c.top, X, Y - 22, q.w, q.seated ? std::max (4.0f, q.foot - 6 - Y + 22) : 13); p (c.under, R ? X : X + q.w - 2, Y - 22, 2, q.seated ? std::max (4.0f, q.foot - 6 - Y + 22) : 13); q.head = Y - 31; const float hx = q.x - 4, hy = q.head; p (c.skin, hx + 2, hy + 8, 4, 2); p (c.skin, hx, hy, 8, 9); p (c.skin, R ? hx + 8 : hx - 1, hy + 4, 1, 2); const bool shut = q.seated && running && std::fmod (tt + (float) r.id * 1.3f, 5.0f) < 2.2f; for (float ex : { R ? 4.0f : 3.0f, R ? 7.0f : 0.0f }) p (0xff1a1210, hx + ex, hy + (shut ? 4 : 3), 1, shut ? 1.0f : 2.0f); if (q.argue) p (0xff5e1010, R ? hx + 4 : hx + 1, hy + 6, 3, 2);
        return q;
    }
    static void hand (pix::Graphics& g, const Look& c, float x0, float y0, float x1, float y1) { line (g, c.top, x0, y0, x1, y1, 3); px (g, c.skin, x1, y1, 3, 3); }
    /** Arms for someone who isn't playing. */
    void arms (pix::Graphics& g, const Person& r, const Look& c, const Pose& q)
    {
        const float X = q.x - q.w / 2, Y = q.y, tt = (float) t; if (q.argue) { const bool u = std::sin (tt * 13 + r.id * 2) > 0; hand (g, c, q.right ? X + q.w - 1 : X - 1, Y - 20, q.right ? X + q.w + 5 : X - 8, Y - (u ? 27.0f : 18.0f)); hand (g, c, q.right ? X - 1 : X + q.w - 1, Y - 20, q.right ? X - 4 : X + q.w + 2, Y - (u ? 14.0f : 24.0f)); return; }
        for (float ax : { X - 2, X + q.w - 1 }) { const float sw = q.walk ? (ax < X ? q.st : 1 - q.st) : 0; px (g, c.top, ax, Y - 21 + sw, 3, 7); px (g, c.skin, ax, Y - 14 + sw, 3, 3); } if (r.act == aKitchen || r.act == aLounge) { const float cx = q.right ? X + q.w + 1 : X - 4; px (g, 0xffe9dcc0, cx, Y - 16, 4, 4); if (running) px (g, 0x60ffffff, cx + 1 + std::sin (tt * 3), Y - 21, 1, 3); }
    }
    void wash (pix::Graphics& g, uint32 gloom, uint32 glow)
    {
        auto over = [&g] (int room, pix::Colour c) { g.setColour (c); g.fillRect (kRoom[room].side ? 228 : 22, kFloorY[kRoom[room].floor] - 62, 160, 62); }; const float tt = (float) t; for (int room = 0; room < kRooms; ++room)
        {
            bool here = false; for (auto& q : h->p) here |= q.at == room; int id = -1; for (int i = 0; i < 4; ++i) if (H::cast()[i].room == room) id = i; if (id < 0) { if (! here && room != rLounge) over (room, pix::Colour (gloom).withAlpha (0.24f)); continue; } if (h->mad (id)) { over (room, std::sin (tt * 8) > 0 ? pix::Colour (0x50ff4a28) : pix::Colour (0x28fff0a0)); continue; }
            const bool on = h->sounding (id); over (room, pix::Colour (gloom).withAlpha (on ? here ? 0.0f : 0.2f : here ? 0.1f : 0.4f)); if (on && running) over (room, pix::Colour (glow).withAlpha (0.12f * beat[id]));
        }
    }
    void notes (pix::Graphics& g, uint32 c, float x, float y, int many) const { for (int i = 0; i < many; ++i) { const float z = std::fmod ((float) t * 0.5f + (float) i / (float) many, 1.0f), a = x + 8 * std::sin ((float) t * 1.3f + (float) i * 2), b = y - z * 20; px (g, c, a, b, 2, 2); px (g, c, a + 1, b - 4, 1, 4); px (g, c, a + 2, b - 4, 1, 1); } }
    std::unique_ptr<H> h = std::make_unique<H>(); At at[5]; float beat[4] = {}; double moving = 0; int hiddenPet = -1;
};
} // namespace acoustic
