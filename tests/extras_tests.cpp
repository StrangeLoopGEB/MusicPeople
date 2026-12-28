// Small things people do: beer and a tidy dog in the Dance house, a thieving monkey, a card of your own, and how often a beatnik says "man".
#include "beatnik/words.h"
#include "dance/house.h"
#include "oblique/house.h"
#include "ravi/house.h"
#include <cstdio>
#include <memory>
#include <set>
#include <string>
static int fails = 0, checks = 0; static void check (bool ok, const std::string& s) { ++checks; if (! ok) { ++fails; std::printf ("FAIL  %s\n", s.c_str()); } }

static void beer()
{
    using namespace dance; auto floor_ = [] (const House& h) { int c = 0; for (auto& q : h.can) c += q.on; return c; }; int brought = 0, drunk = 0, dropped = 0, tidied = 0, left = 0, wrong = 0, most = 0, walks = 0, empty = 0; bool same = true; std::set<int> rooms; for (uint32_t seed = 1; seed <= 12; ++seed)
    {
        Rules k; k.guests = seed == 12 ? 0.0f : 80.0f; static Log log; auto a = std::make_unique<House>(), z = std::make_unique<House>(); a->reset (seed, Memory(), k); z->reset (seed, Memory(), k); Events e, f; int stock = a->fridge; for (int i = 0; i < 16 * 300; ++i)
        {
            e.n = f.n = 0; a->step (k, log, e); z->step (k, log, f); same &= e.n == f.n && a->tidied == z->tidied; const auto& h = *a; int held = 0; for (auto& q : h.guest) held += q.who >= 0 && q.beer; for (auto& r : h.p) held += r.beer > 0; wrong += h.fridge < 0 || h.mouth < 0; empty += h.fridge == 0; most = std::max (most, floor_ (h)); walks += h.mouth > 0; for (auto& c : h.can) if (c.on) { rooms.insert (c.room); wrong += c.x < 20 || c.x > 385 || c.f < 0 || c.f > 2; }
        }
        (void) stock; brought += a->brought; drunk += a->drunk; dropped += a->dropped; tidied += a->tidied; left += floor_ (*a) + (a->mouth > 0); wrong += a->dropped != a->tidied + floor_ (*a) + (a->mouth > 0);
    }
    check (same, "the same seed gives the same beers"); check (wrong == 0, "every can dropped is on the floor, in the dog's mouth or in the bin: " + std::to_string (wrong)); check (brought > 60, "visitors bring beer: " + std::to_string (brought)); check (drunk > 250 && dropped > drunk * 0.6, "it gets drunk, and the cans get dropped: " + std::to_string (drunk) + ", " + std::to_string (dropped)); check (tidied > dropped * 0.85, "the dog puts them in the bin: " + std::to_string (tidied)); check (rooms.size() >= 2, "from wherever they are"); check (most >= 2 && walks > 500, "and you can see it happen: " + std::to_string (most)); std::printf ("  fridge empty for %d%% of the time\n", empty * 100 / (12 * 16 * 300));
}
static void thief()
{
    using namespace ravi; for (int pet = 0; pet < 3; ++pet)
    {
        int stolen = 0, eaten = 0, wrong = 0, bars = 0; std::set<int> food, where; for (uint32_t seed = 1; seed <= 8; ++seed)
        {
            Rules k; k.pet = pet; static Log log; auto h = std::make_unique<House>(); h->reset (seed, Memory(), k); Events e; int was = -1; for (int i = 0; i < 16 * 300; ++i) { e.n = 0; h->step (k, log, e); if (h->pet.act == mEat && ! h->pet.going) { if (was != mEat) ++eaten; where.insert (h->pet.at); wrong += h->loot < 0 || ! h->pet.carrying || h->pet.at == rKitchen; } was = h->pet.going ? -1 : h->pet.act; if (h->loot >= 0) food.insert (h->loot); wrong += h->loot >= kFoods; } stolen += h->stolen; bars += 300;
        }
        check (wrong == 0, "Chiku has what he's eating, and eats it elsewhere: " + std::to_string (wrong)); check (stolen > (pet == 0 ? 25 : 80), "Chiku steals food: " + std::to_string (stolen) + " in " + std::to_string (bars) + " bars"); check (eaten > stolen / 2, "and gets away with it: " + std::to_string (eaten)); if (pet) { check (food.size() == kFoods, "any food"); check (where.size() >= 4, "and eats it all over the house"); }
    }
}
static void cards()
{
    using namespace oblique; int given = 0, playing = 0, wrong = 0; std::set<int> which; for (uint32_t seed = 1; seed <= 160; ++seed)
    {
        Rules k; k.cards = 0; k.temper = 0; auto log = std::make_unique<Log>(); auto h = std::make_unique<House>(); h->reset (seed, Memory(), k); Events e; auto run = [&] (int steps) { for (int i = 0; i < steps; ++i) { e.n = 0; h->step (k, *log, e); } }; auto ask = [&] (int who) { Request q; q.step = h->n + 1; q.kind = qDeal; q.who = (uint8_t) who; log->add (q); run (3); };
        run (100 + (int) seed * 5); const int w = (int) seed % kPeople; ask (15); const int c = h->dealt; wrong += c < 0 || h->shown != c || h->shownBy != 4; ask (15); wrong += h->dealt < 0 || h->dealt == c; const int mine = h->dealt; which.insert (mine); run (40); wrong += h->dealt != mine; const bool there = h->p[w].act == aPlay; ask (1 << w); wrong += h->dealt >= 0; ++given;
        if (there && ! kCard[mine].everyone && mine != cdKettle) { ++playing; wrong += h->p[w].card != mine; } else if (! there && ! kCard[mine].everyone) { bool got = h->p[w].held == mine || h->p[w].card == mine; for (int i = 0; i < 16 * 40 && ! got; ++i) { run (1); got |= h->p[w].card == mine || h->p[w].held == mine; } wrong += ! got; } run (300);
        ask (1 << w); wrong += h->dealt < 0;      // nothing in hand, so that's another one
    }
    check (wrong == 0, "you can turn over a card, change your mind, keep it and give it to anybody: " + std::to_string (wrong)); check (playing > 60, "and they start on it straight away: " + std::to_string (playing) + " of " + std::to_string (given)); check (which.size() > 24, "it could be any card: " + std::to_string (which.size()));
}
static void man()
{
    using namespace beatnik; int with = 0, all = 0, twice = 0; size_t wide = 0; std::set<std::string> forms; Rng d; d.seed (7); for (int i = 0; i < 40000; ++i)
    {
        const int pick = d.i (0, 65535); const auto& b = aboutBirds(); std::string s = i % 2 ? hip (b[(size_t) pick % b.size()], pick) : hip (kTiff[i % kTiffs][pick % 4], d.i (0, 999) * 40 + (i % kTiffs) * 4 + pick % 4); size_t c = 0; for (size_t at = 0; (at = s.find (", man", at)) != std::string::npos; at += 5) ++c; with += c > 0; twice += c > 1; ++all; wide = std::max (wide, s.size());
    }
    const double pc = 100.0 * with / all; check (pc > 28 && pc < 32, "they say man " + std::to_string (pc) + "% of the time"); check (twice == 0 && wide <= 41, "never twice, and it still fits: " + std::to_string (wide)); for (int i = 0; i < 400; ++i) forms.insert (hip ("That's far out!", i)); check (forms.size() == 2 && forms.count ("That's far out, man!") && forms.count ("That's far out!"), "and it's the same line either way");
}
int main() { beer(); thief(); cards(); man(); std::printf ("%d checks, %d failed\n", checks, fails); return fails != 0; }
