// Visitors: they come in at the front door, make for the lounge, enjoy themselves in whatever way the house allows, and go home.
// They have dice of their own, so company only changes what the four who live there play when it gets in their way.
#pragma once
#include "household.h"

namespace acoustic
{
enum GuestAct { gAway = 40, gStand /* with a drink, or just there */, gDance, gSleep, gListen /* to one of the four */, gSmoke, gBong, gDrum, gCook, gEat, gFix, gOut, gHark /* to the light in the kitchen */, gRead /* a poem, out loud */, gSnap /* fingers, instead of clapping */, gTiff /* about nothing much */, gCoffee, gScan /* with an instrument that beeps */, gBroom, gMix /* a cocktail */, gPint /* going to the bar for one */, gShoo, gDish /* cooking something with a name */, gPlate, gBang /* their head */, gStare /* at nothing */, gRummage };
enum Hello { hNone, hHello, hDrink, hDance, hSleepy, hWake, hBye, hListen, hPot, hHungry, hPizza, hDeep, hBong, hDrum, hHerd, hHark, hRead, hSnap, hTiff, hBirds, hCoffee, hCool, hScan, hBeast, hWon, hTiger, hWatched, hMix, hPint, hChicks, hShoo, hDish, hPlate, hWolf, hNick, hFar /* out of it */, hEmpty, hCat, hDoze, hKinds };
/** x: how merry (drink, or smoke), from 0 to about 1.2. hungry: only where there's something to get hungry from. */
struct Guest : Body { int name = -1, until = 0, seat = 0, say = hNone, sayPick = 0, sayUntil = 0, had = 0, since = 0, holds = 0 /* whatever that means in the house they're in */, sup = 0 /* until this bar */; float merry = 0, hungry = 0; bool fresh = false; bool here() const { return name >= 0; } };
inline constexpr int kGuests = 8;
/** What's on the stove. It gets hotter until it boils over, and then somebody has to see to it. */
struct Pot { float heat = 0.1f; bool over = false; int since = 0, by = -1 /* one of the four, or 10 + a visitor */, times = 0; };

template <typename D> class Company : public Household<D>
{
public:
    using Base = Household<D>; Rng door; Guest guest[kGuests]; int nextIn = 3, wanted = 0; float maxGuests = 0;
    int company() const { int c = 0; for (auto& g : guest) c += g.here(); return c; } int inLounge() const { int c = 0; for (auto& g : guest) c += g.here() && g.at == rLounge; return c; }
    void greet (Guest& g, int what, int steps = 18) { g.say = what; g.sayPick = (int) (door.next() & 0xffff); g.sayUntil = this->n + steps; }
    static void told (Guest& g, int what, int pick, int until) { g.say = what; g.sayPick = pick; g.sayUntil = until; } void told (Guest& g, int what, int pick) { told (g, what, pick, this->n + 24); }
    static constexpr float kDoor = 17;
    void send (Guest& g, int room, float x, int then) { Base::go (g, room, x, then); g.since = this->bar(); }
    /** One bar in the life of everybody who's visiting. D::guestLife (guest, index) decides what they do next. */
    void guestBar (const Rules& k)
    {
        maxGuests = (float) (k.guests < 7 ? 0 : std::lround (k.guests / 100 * (float) kGuests)); const int b = this->bar(); const int c = company();
        if (c < (int) maxGuests && b >= nextIn) for (int i = 0; i < kGuests; ++i) if (! guest[i].here()) { auto& g = guest[i]; int nm = 0; bool taken = true; for (int t = 0; t < 40 && taken; ++t) { nm = door.i (0, D::kNames - 1); taken = false; for (auto& q : guest) taken |= q.name == nm; } if (taken) break; g = Guest(); g.name = nm; g.f = 0; g.x = kDoor; g.fresh = true; g.seat = i; g.at = rNowhere; send (g, rLounge, D::seat (i), gStand); g.until = b + door.i (3, 7); greet (g, hHello); this->note (100, nm, 0); nextIn = b + door.i (1, 5) + (k.guests < 50 ? door.i (0, 5) : 0); break; }
        if (c > (int) maxGuests) for (auto& g : guest) if (g.here() && g.act != aWalk) { leave (g); break; }
        for (int i = 0; i < kGuests; ++i) { auto& g = guest[i]; if (g.here() && g.act != aWalk && b >= g.until) this->me().guestLife (g, i, k); }
    }
    void leave (Guest& g) { greet (g, hBye); send (g, rKitchen, kDoor, gOut); this->note (101, g.name, 0); }
    void guestStep()
    {
        for (int i = 0; i < kGuests; ++i) { auto& g = guest[i]; if (! g.here()) continue; const float pace = g.act == aWalk && g.then == gFix ? 6.5f : 4.6f - 1.6f * std::min (1.0f, g.merry); if (Base::walk (g, pace)) { if (g.act == gOut) { g = Guest(); continue; } this->me().guestArrives (g, i); } }
    }
};
} // namespace acoustic
