// Drawing for houses that have visitors: everybody who's come in, whatever state they're in.
#pragma once
#include "picture.h"
#include "guests.h"

namespace acoustic
{
template <typename H, int kAnimals> class CompanyPicture : public HousePicture<H>
{
public:
    using Base = HousePicture<H>;
    int figures() const override { return 4 + kGuests + kAnimals; }
    mp::Figure figure (int i) const override
    {
        if (i < 4) return Base::figure (i); mp::Figure f; f.x = more[i - 4].x; f.y = more[i - 4].y; if (i < 4 + kGuests) { const auto& g = this->h->guest[i - 4]; f.kind = 1; f.here = g.here(); f.head = g.act == gSleep ? 16 : low (g) ? 26 : 36; f.talks = g.say != hNone && this->h->n <= g.sayUntil; f.say = guestText (g.say, g.sayPick); return f; } f.kind = 3; f.head = 18; f.here = animalHere (i - 4 - kGuests); return f;
    }
    void frame (double ms) override
    {
        const double was = this->t; settle (0); (void) was; Base::frame (ms); const float q = 1 - std::exp (-(float) std::min (0.1, this->t - then) * 9); then = this->t; settle (q);
    }
protected:
    typename Base::At more[kGuests + kAnimals]; double then = 0;
    virtual bool animalHere (int) const { return true; } virtual const Body& animal (int) const { static const Body none; return none; } virtual typename Base::At whereIs (int i) const { const Body& b = animal (i); return { b.drawX(), b.drawY() }; } virtual pix::String guestText (int say, int pick) const = 0; virtual bool low (const Guest&) const { return false; }
    void settle (float q) { for (int i = 0; i < kGuests + kAnimals; ++i) { const auto to = i < kGuests ? typename Base::At { this->h->guest[i].drawX(), this->h->guest[i].drawY() } : whereIs (i - kGuests); auto& a = more[i]; const float X = to.x, Y = to.y; if (a.x < 0 || std::abs (X - a.x) > 60 || std::abs (Y - a.y) > 45) { a.x = X; a.y = Y; } else { a.x += (X - a.x) * q; a.y += (Y - a.y) * q; } } }
    struct Shape { float x, foot, y, head; bool right; };
    /** Somebody on their feet, or on their back. tipsy is 0 to 1. */
    Shape visitor (pix::Graphics& g, const Guest& r, int i, const Look& c, float tipsy, bool sits, bool skirt)
    {
        const float tt = (float) this->t; auto p = [&g] (uint32 a, float x, float y, float w, float h2) { px (g, a, x, y, w, h2); }; Shape s; const bool run = this->running, walks = r.act == aWalk && run, dances = r.act == gDance && run; s.right = dances ? std::sin (tt * 1.7f + (float) i) > 0 : r.dir > 0; const float lean = tipsy * 2.4f * std::sin (tt * 1.3f + (float) i * 2); s.x = std::round (more[i].x + lean * (walks ? 1.4f : 0.6f)); s.foot = std::round (more[i].y);
        if (r.act == gSleep)
        {   // flat out, breathing
            const float b = std::round (0.5f + 0.5f * std::sin (tt * 1.2f + (float) i)), X = s.x - 14, F = s.foot; p (c.leg, X, F - 4, 11, 4); p (c.shoe, X - 3, F - 5, 3, 4); p (c.top, X + 11, F - 5 - b, 11, 5 + b); p (c.under, X + 11, F - 2, 11, 1); p (c.skin, X + 22, F - 7, 8, 7); p (c.hair, X + 27, F - 8, 4, 8); p (0xff1a1210, X + 24, F - 4, 2, 1); for (int k = 0; k < 2; ++k) { const float z = std::fmod (tt * 0.3f + (float) k * 0.5f, 1.0f), x = X + 28 + z * 6, y = F - 12 - z * 13; p (0xd0ffffff, x, y, 4, 1); p (0xd0ffffff, x + 2, y + 1, 1, 1); p (0xd0ffffff, x + 1, y + 2, 1, 1); p (0xd0ffffff, x, y + 3, 4, 1); } s.y = F; s.head = F - 8; return s;
        }
        const float hop = dances ? std::round (std::abs (std::sin (tt * 7 + (float) i)) * 4) : 0, st = walks ? (float) ((int) (tt * 5) % 2) : 0; s.y = s.foot - hop + (sits ? 9.0f : 0.0f); const float X = s.x - 5, Y = s.y; const bool R = s.right;
        if (sits) { p (c.leg, X - 2, s.foot - 6, 14, 5); p (c.leg, R ? X + 9 : X - 6, s.foot - 5, 7, 4); p (c.shoe, R ? X + 15 : X - 8, s.foot - 6, 3, 5); } else if (skirt) { p (c.leg, X - 1, Y - 12, 12, 9); p (c.under, X - 1, Y - 4, 12, 1); p (c.skin, X + 1 - st, Y - 3, 2, 2); p (c.skin, X + 7 + st, Y - 3, 2, 2); p (c.shoe, X - st, Y - 1, 4, 1); p (c.shoe, X + 6 + st, Y - 1, 4, 1); }
        else { const float kick = dances ? std::round (3 * std::sin (tt * 7 + (float) i)) : 0; p (c.leg, X + 1 - st - std::max (0.0f, kick), Y - 12, 4, 10); p (c.leg, X + 5 + st + std::max (0.0f, -kick), Y - 12, 4, 10); p (c.shoe, X + (R ? 1.0f : 0.0f) - st - std::max (0.0f, kick), Y - 2, 5, 2); p (c.shoe, X + 5 + st + std::max (0.0f, -kick), Y - 2, 5, 2); }
        const float up = sits ? s.foot - 6 - Y + 22 : 11; p (c.top, X, Y - 22, 10, up); p (c.under, R ? X : X + 8, Y - 22, 2, up); s.head = Y - 31; const float hx = s.x - 4 + std::round (lean * 0.4f), hy = s.head; p (c.skin, hx + 2, hy + 8, 4, 2); p (c.skin, hx, hy, 8, 9); p (c.hair, hx - 1, hy - 2, 10, 4); p (c.hair, R ? hx - 1 : hx + 6, hy, 3, 5); const bool shut = tipsy > 0.75f || std::fmod (tt + (float) i, 4.0f) < 0.15f; for (float ex : { R ? 4.0f : 2.0f, R ? 7.0f : 5.0f }) p (0xff1a1210, hx + ex, hy + (shut ? 4 : 3), 1, shut ? 1.0f : 2.0f); if (tipsy > 0.45f) { p (0x60ff5040, hx + (R ? 3 : 1), hy + 5, 2, 1); p (0x60ff5040, hx + 6, hy + 5, 1, 1); }
        if (dances) { const float a = std::round (5 * std::sin (tt * 7 + (float) i * 1.3f)); this->hand (g, c, X - 1, Y - 20, X - 5, Y - 22 - a); this->hand (g, c, X + 8, Y - 20, X + 12, Y - 22 + a); } return s;
    }
    void limp (pix::Graphics& g, const Look& c, const Shape& s) { this->hand (g, c, s.x - 6, s.y - 20, s.x - 7, s.y - 14); this->hand (g, c, s.x + 3, s.y - 20, s.x + 4, s.y - 14); }
};
} // namespace acoustic
