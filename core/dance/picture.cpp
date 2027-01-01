// The Dance house as a picture: the pixel house, everyone in it, and what they say.
#include "../info.h"
#include "../picture.h"
#include "house.h"

namespace dance
{
namespace ui
{
static pix::String genreName (int g) { return kGenre[pix::jlimit (0, kGenres - 1, g)].name; }
static pix::String noteName (int pc) { static const char* const n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return n[((pc % 12) + 12) % 12]; }
static pix::String diaryText (const Diary& d)
{
    const pix::String a (kCast[pix::jlimit (0, 3, d.a)].name), b (kCast[pix::jlimit (0, 3, d.b)].name), kit (kCast[pix::jlimit (0, 3, d.a)].kit), kitB (kCast[pix::jlimit (0, 3, d.b)].kit);
    auto guest = [] (int i) { return pix::String (kGuest[pix::jlimit (0, kGuestCast - 1, i)].name); }; const pix::String who = d.a == 99 ? pix::String ("You") : d.b ? guest (d.a) : a;
    switch (d.line)
    {
        case dArrive: return guest (d.a) + " has come in"; case dGone: return guest (d.a) + " wasn't into it, and left"; case dGoneHome: return guest (d.a) + " went home happy"; case dThrown: return a + " threw " + guest (d.b) + " out!"; case dTold: return guest (d.a) + " told " + b + " what to play"; case dPack: return guest (d.a) + " has put some beer in the fridge"; case dBeer: return guest (d.a) + " has got a beer"; case dTidy: return "The dog has put a can in the bin"; case dDry: return "The fridge is out of beer"; case dPizza: return "The pizza's here. " + pix::String (d.a) + " of them"; case dDogPizza: return "The dog has had a slice of pizza"; case dSpark: return who + " has fallen asleep on the sofa"; case dWoke: return who + " has woken up, and is dancing again"; case dNoPizza: return "The pizza's all gone"; case dPals: return guest (d.a) + " and " + guest (d.b) + " are getting on";
        case dNewGenre: return a + " fancies some " + genreName (d.b); case dAllGenre: return "The house has moved to " + genreName (d.a); case dLightsOn: return who + " put the disco lights on"; case dLightsOff: return who + " put the big light back on"; case dSings: return (d.a == 99 ? b : guest (d.a)) + " has got hold of the mic";
        case dUp: return "The house is up. Drums and bass first"; case dKettle: return a + " has put the kettle on"; case dTelly: return a + " is watching the telly"; case dFiddle: return a + " is having a shot of " + kitB;
        case dDropIn: return a + " has dropped in on " + b; case dOffToSee: return a + " is off to see " + b; case dBored: return a + " got bored of " + kit; case dRow: return a + " and " + b + " are having a row!";
        case dMadeUp: return a + " and " + b + " have made up"; case dStormed: return a + " stormed off. Both are sulking"; case dSulkOver: return a + " has stopped sulking"; case dBack: return a + " is back with a new idea";
        case dOldTune: return a + " is playing an old favourite"; case dRhythm: return a + " has picked up " + b + "'s rhythm"; case dMoves: return "Two agreed: the house moves to " + noteName (d.a) + " minor"; case dYes: return a + " says yes, for about " + pix::String (d.b) + " bars";
        default: return {};
    }
}
static pix::String sayText (int say, int pick)
{
    static const std::array<std::vector<const char*>, kSays> w = { { {}, { "Aye, all right", "Good shout", "Go on then", "Can do" }, { "Nah", "Not feeling it", "I like mine better", "Later, maybe never" }, { "In a minute", "Let me finish this bit", "Hang on" },
        { "Need a cuppa", "Round and round...", "Back in a bit", "My ears need a rest" }, { "Someone has to keep it going" }, { "Budge up", "What is this?", "Seen this one" }, { "Any biscuits?", "Kettle is on", "Who ate my toast?" },
        { "That is NOT in time!", "You call that a riff?", "Turn it DOWN!", "Get your hands off it!", "You always do this!", "#@%*!" }, { "Sorry, pal", "Fair enough", "Hug it out?" }, { "Hmph", "One note. That is all you get." }, { "Enough of that", "Right, back to my idea" },
        { "What is this one?", "Give us a listen", "Heard you through the wall" }, { "Oh, that works", "Do that again" }, { "Not NOW!" }, { "They said WHAT?" }, { "Stay out of it!" },
        { "Hiya!", "All right?", "Is this the party?" }, { "Cheers, that was great", "Night, all!" }, { "Woo!", "Tune!", "Oh yes!", "Come ON!" }, { "Is this a new one?", "Love your shoes", "Where's the loo?", "Who are you with?", "I felt that in my teeth" }, {}, {}, { "OUT!", "You're barred!" }, { "Not for me, this", "I'm off" }, { "Lights!", "Ooh, shiny" }, {}, { "Cheers!", "Cold one!", "That's better", "One for the road" }, { "I brought beer!", "Where's the fridge?", "Got the beers in!" }, { "Who had the last one?", "No beer left!", "Is there any more beer?" }, { "PIZZA!", "Pizza for... everybody?", "Is this the right house?", "Loud, isn't it?", "That'll be forty quid" }, { "Still hot!", "Who ordered pineapple?", "Dibs on that one", "Pizza! Pizza!", "Best thing all night" }, { "Just five minutes", "Resting my eyes", "Zzz" }, { "I wasn't asleep", "What did I miss?", "Same tune? Oh. No.", "Is it still tonight?" } } };
    if (say == sGenre) return "Play some " + genreName (pick); if (say == sSing) return kWord[pix::jlimit (0, kWords - 1, pick)]; if (say == sTell) return pick == qBusy ? "More! Busier!" : pick == qCalm ? "Ease off a bit" : pick == qDrop ? "Drop it!" : "Play something else!";
    const auto& v = w[(size_t) pix::jlimit (0, (int) kSays - 1, say)]; return v.empty() ? pix::String() : pix::String (v[(size_t) pick % v.size()]);
}
}


class DancePicture : public mp::Picture
{
public:
    DancePicture();
    void* house() override { return h.get(); } int bytes() const override { return (int) sizeof (House); } void frame (double ms) override;
    int figures() const override { return 5 + kGuests; }
    mp::Figure figure (int i) const override
    {
        mp::Figure f; if (i < 4) { const auto& r = h->p[i]; f.x = at[i].x; f.y = at[i].y; f.here = true; f.talks = r.say != sNone && h->n <= r.sayUntil; f.mad = h->mad (i); f.head = r.act == aTv ? 37 : 32; f.talks &= ! r.nap || r.say == sSleepy; f.say = ui::sayText (r.say, r.sayPick); }
        else if (i == 4 + kGuests) { const auto& q = h->rider; f.x = at[5 + kGuests].x; f.y = at[5 + kGuests].y; f.here = h->riding > 0; f.talks = f.here && q.say != sNone && h->n <= q.sayUntil; f.kind = 1; f.say = ui::sayText (q.say, q.sayPick); }
        else { const auto& q = h->guest[i - 4]; f.head = q.act == aAsleep ? 30 : 32; f.x = at[i + 1].x; f.y = at[i + 1].y; f.here = q.who >= 0; f.talks = f.here && q.say != sNone && h->n <= q.sayUntil; f.kind = q.say == sSing ? 2 : 1; f.say = ui::sayText (q.say, q.sayPick); } f.talks &= ! f.say.isEmpty(); return f;
    }
    int bar() const override { return h->songBar() + 1; } int step() const override { return h->n; } pix::String key() const override { return ui::noteName (h->key) + " minor"; } pix::String title() const override { return ui::genreName (h->genre); }
    pix::String status (int i) const override; pix::String plays (int i) const override { return kCast[i].ins; }
    mp::Mood mood (int i) const override { return { h->p[i].bored, h->p[i].cross, h->sounding (i), h->mad (i) }; } float bond (int i, int j) const override { return h->mem.bond[i][j]; }
    mp::Strip strip (int i) const override { mp::Strip s; s.steps = true; h->view (i, s.v); s.now = ((h->n - 2) % 16 + 16) % 16; return s; }
    int diaryCount() const override { return h->nDiary; } int diaryBar (int i) const override { return h->diary[i].bar; } bool diaryLoud (int i) const override { return h->diary[i].line == dRow || h->diary[i].line == dStormed; } pix::String diary (int i) const override { return ui::diaryText (h->diary[i]); }
    int want() const override { return h->genre; } bool lit (int kind) const override { return kind == qLights && h->lights; } int click (float x, float y) const override { return std::hypot (x - 134, y - 180) < 10 ? (int) qLights : -1; }
private:
    std::unique_ptr<House> h = std::make_unique<House>(); struct Look { pix::uint32 hair, top, leg; int style; bool wide; };
    void backdrop(); void person (pix::Graphics&, const Body&, const Look&, int id, float x, float y, float glow, bool busy, int beer); void can (pix::Graphics&, int colour, float x, float y, bool flat); void disco (pix::Graphics&, bool front); void picture();
    void sleeper (pix::Graphics&, const Look&, float x, float y); void zed (pix::Graphics&, float x, float y); static void wedge (pix::Graphics&, float x, float y, bool right); At at[6 + kGuests]; float beat[4] = {}; float door = 0, glitter = 0;
};

// ---------------------------------------------------------------- colours of the picture
namespace C { enum : pix::uint32 { k = 0xff000000, w = 0xffffffff, red = 0xff813338, cy = 0xff75cec8, pu = 0xff8e3c97, gn = 0xff56ac4d, bl = 0xff2e2c9b, ye = 0xffedf171, orn = 0xff8e5029, br = 0xff553800, lr = 0xffc46c71, dg = 0xff4a4a4a, mg = 0xff7b7b7b, lb = 0xff706deb, gy = 0xffb2b2b2, skin = 0xffe8b48f, cream = 0xffefeadf, black = 0xff111111, night = 0xff0d0b3a }; }
static void px (pix::Graphics& g, pix::uint32 c, float x, float y, float w, float h) { g.setColour (pix::Colour (c)); g.fillRect (pix::roundToInt (x), pix::roundToInt (y), pix::roundToInt (w), pix::roundToInt (h)); }
static constexpr float L0 = 22, R0 = 228;
struct Kit { float x, y, w, h, tx, ty, tw, th; };
static constexpr Kit kKit[4] = { { 0, 0, 0, 0, 0, 0, 0, 0 }, { 282, 209, 60, 9, 280, 218, 64, 3 }, { 62, 76, 62, 8, 60, 84, 66, 3 }, { 294, 78, 38, 7, 284, 85, 58, 3 } };

/** Morag's kit: five hexagonal pads on stands. `lit` is how hard each is being hit: snare, high tom, kick, low tom, hat. */
static void hexKit (pix::Graphics& g, const float (&lit)[5])
{
    struct Pad { float x, y, r; pix::uint32 face; }; static constexpr Pad pads[5] = { { 60, 149, 8, 0xfff0eee6 }, { 75, 139, 8, 0xffd8433a }, { 92, 153, 11, 0xffd8433a }, { 109, 139, 8, 0xffd8433a }, { 124, 149, 8, C::ye } };
    for (auto& q : pads) { px (g, C::mg, q.x - 1, q.y, 2, 164 - q.y); px (g, C::dg, q.x - 5, 163, 10, 1); }
    px (g, C::gy, 60, 157, 64, 1);
    for (int i : { 0, 4, 1, 3, 2 })
    {
        const auto& q = pads[i]; const int h = (int) q.r - 1;
        for (int d = -h; d <= h; ++d) { const float w = std::round (q.r - std::abs (d) * 0.5f); px (g, C::black, q.x - w, q.y + d, w * 2, 1); }
        const auto face = pix::Colour (q.face).interpolatedWith (pix::Colours::white, pix::jlimit (0.0f, 1.0f, lit[i]));
        for (int d = -h + 2; d <= h - 2; ++d) { const float w = std::round (q.r - 2 - std::abs (d) * 0.5f); px (g, (d < -h / 2 ? face.brighter (0.25f) : d > h / 2 ? face.darker (0.25f) : face).getARGB(), q.x - w, q.y + d, w * 2, 1); }
        if (lit[i] > 0.4f) { px (g, C::w, q.x - q.r - 3, q.y, 2, 1); px (g, C::w, q.x + q.r + 1, q.y, 2, 1); }
    }
}

DancePicture::DancePicture() { h->reset (1, Memory(), Rules()); backdrop(); }

void DancePicture::backdrop()
{
    pix::Graphics g (bg); auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    p (C::night, 0, 0, 410, 246); for (int i = 0; i < 60; ++i) p (i % 5 ? C::lb : C::w, (float) ((i * 97) % 410), (float) ((i * 53) % 150), 1, 1);
    for (int y = 0; y < 17; ++y) for (int x = 0; x < 17; ++x) if (std::hypot (x - 8, y - 8) < 8.4 && std::hypot (x - 3, y - 6) > 7.6) p (C::ye, 378.0f + x, 7.0f + y, 1, 1);
    p (0xff17351a, 0, 226, 410, 20); p (C::gn, 0, 226, 410, 1); p (0xff2c5a2b, 0, 227, 410, 2);
    for (int y = 0; y < 30; ++y) { const float i = std::floor (15 + (30 - y) * 3.1f); p (y % 4 == 3 ? 0xff5e2428 : C::red, i, 4.0f + y, 410 - 2 * i, 1); }
    p (C::orn, 86, 4, 14, 20); p (C::br, 84, 2, 18, 4); p (C::orn, 14, 34, 382, 200); for (int y = 36; y < 234; y += 4) p (0xff6d3a1c, 14, (float) y, 382, 1);
    auto room = [&] (float x, float y, pix::uint32 wall, pix::uint32 dado, pix::uint32 fl) { p (wall, x, y, 160, 62); p (dado, x, y + 44, 160, 18); p (fl, x, y + 58, 160, 4); };
    room (L0, 36, 0xff5b2a66, 0xff43204d, C::br); room (R0, 36, 0xff24452a, 0xff17301d, C::br); room (L0, 102, 0xff7a4326, 0xff5a2f1a, 0xff3a2a10); room (R0, 102, 0xff2f3f78, 0xff232f5c, 0xff4a2c5a); room (L0, 168, 0xff2f7471, 0xffe4e4d8, 0xff6a6a6a); room (R0, 168, 0xff2b2a6e, 0xff1f1e52, 0xff3b3b3b);
    p (0xff8a8478, 186, 36, 38, 194); p (0xff746e63, 186, 36, 38, 2); for (float y : { 98.0f, 164.0f }) p (C::br, 18, y, 374, 4); p (0xff3b3b3b, 14, 230, 382, 4);
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 11; ++i) { p (C::orn, 190.0f + i * 3, kFloorY[f] - 6.0f - i * 6, 5, 2); p (C::br, 190.0f + i * 3, kFloorY[f] - 4.0f - i * 6, 5, 1); }
    for (int y : kFloorY) { for (float x : { 182.0f, 224.0f }) { p (0xff8a8478, x, y - 40.0f, 4, 40); p (C::br, x, y - 42.0f, 4, 2); } }
    constexpr float win[3][2] = { { 28, 46 }, { 366, 46 }, { 28, 112 } }; for (auto& q : win) { p (C::br, q[0], q[1], 18, 20); p (0xff17154f, q[0] + 2, q[1] + 2, 14, 16); p (C::br, q[0] + 8, q[1] + 2, 2, 16); p (C::ye, q[0] + 4, q[1] + 6, 1, 1); p (C::w, q[0] + 12, q[1] + 5, 1, 1); }
    // pads: a keyboard on a stand, a print, a plant, a speaker
    p (C::dg, 60, 84, 66, 3); p (C::dg, 66, 87, 3, 11); p (C::dg, 118, 87, 3, 11); p (0xff241a2a, 62, 76, 62, 8); p (C::cream, 64, 81, 58, 3); for (int i = 0; i < 19; ++i) p (0xff241a2a, 66.0f + i * 3, 81, 1, 2);
    p (0xffefe2c0, 136, 44, 26, 18); p (C::lr, 141, 49, 7, 7); p (C::cy, 150, 47, 8, 10); p (C::orn, 168, 88, 9, 10); p (C::gn, 164, 74, 5, 12); p (C::gn, 171, 70, 4, 18); p (0xff7bcf6e, 176, 76, 5, 10); p (0xff241a2a, 28, 80, 20, 18); p (C::dg, 32, 83, 12, 12); p (C::mg, 36, 87, 4, 4);
    // acid: a little silver box on a trestle
    p (C::orn, 284, 85, 58, 3); p (C::br, 288, 88, 3, 10); p (C::br, 335, 88, 3, 10); p (C::gy, 294, 78, 38, 7); p (C::w, 294, 78, 38, 1); p (C::mg, 294, 84, 38, 1); p (C::black, 346, 74, 16, 24); p (C::dg, 349, 77, 10, 8); p (C::dg, 349, 87, 10, 9);
    p (C::ye, 242, 46, 24, 26); p (C::k, 246, 51, 3, 5); p (C::k, 258, 51, 3, 5); p (C::k, 246, 62, 15, 2); p (C::k, 251, 65, 6, 2);
    // drums
    for (float x : { 28.0f, 154.0f }) { p (C::black, x, 134, 20, 30); p (C::dg, x + 3, 137, 14, 9); p (C::dg, x + 3, 148, 14, 14); }
    p (C::cream, 136, 108, 34, 18); for (int i = 0; i < 4; ++i) p (i % 2 ? C::red : C::bl, 139.0f + i * 8, 112.0f + (i * 5) % 8, 5, 3);
    // telly
    p (C::red, 256, 144, 80, 12); p (0xffa2484d, 256, 138, 80, 8); p (0xff5e2428, 252, 144, 6, 16); p (0xff5e2428, 334, 144, 6, 16); p (0xff5e2428, 258, 156, 76, 5); p (C::br, 354, 150, 30, 14); p (C::black, 356, 130, 26, 20); p (C::gy, 368, 122, 1, 8); p (C::gy, 372, 120, 1, 10);
    p (0xffefe2c0, 280, 108, 30, 18); p (C::gn, 282, 118, 26, 6); p (C::cy, 282, 110, 26, 8); p (C::w, 290, 112, 6, 3); p (C::ye, 240, 126, 10, 8); p (C::gy, 244, 134, 2, 30);
    // kitchen
    p (C::cream, 108, 210, 32, 3); p (C::gy, 122, 213, 4, 17); p (C::red, 114, 206, 4, 4); p (C::lb, 130, 206, 4, 4);
    p (C::br, 60, 174, 60, 14); for (float x : { 62.0f, 82.0f, 101.0f }) p (0xff6f4a10, x, 176, 17, 10); p (C::cream, 150, 208, 30, 22); p (C::dg, 152, 214, 26, 12); p (C::gy, 160, 201, 10, 7); p (C::k, 170, 203, 3, 2);
    p (0xff3a1d10, 13, 188, 10, 42); p (0xffc9c6ba, 6, 228, 9, 2); p (C::ye, 8, 184, 3, 4); p (C::k, 7, 183, 5, 1);   // doorway, step and porch light
    p (C::black, 63, 206, 2, 22); p (C::dg, 59, 228, 10, 2); p (C::gy, 61, 202, 5, 5); p (C::mg, 62, 203, 3, 1);           // the mic
    p (C::cream, 176, 203, 4, 6); p (C::mg, 177, 205, 2, 2); p (C::mg, 134, 168, 1, 7);                                     // light switch, and a string for the mirror ball
    // bass
    p (C::dg, 280, 218, 64, 3); p (C::dg, 286, 221, 3, 9); p (C::dg, 336, 221, 3, 9); p (0xff3a2a1a, 282, 209, 60, 9); p (C::cream, 284, 215, 56, 3); for (int i = 0; i < 18; ++i) p (C::black, 286.0f + i * 3, 215, 1, 2);
    p (C::black, 356, 180, 28, 50); p (C::dg, 360, 184, 20, 14); p (C::dg, 360, 202, 20, 24); p (C::cy, 240, 176, 22, 16); p (0xff1c1b58, 243, 179, 16, 10); p (C::cy, 247, 182, 8, 4);
}

/** A beer can: standing up in a hand, or flat on the floor. */
void DancePicture::can (pix::Graphics& g, int colour, float x, float y, bool flat)
{
    static constexpr pix::uint32 col[3] = { 0xffe0463c, 0xff3fa35a, 0xffe2b53a }; const auto c = col[colour % 3]; if (flat) { px (g, 0xffdfe2e6, x - 3, y - 3, 1, 3); px (g, c, x - 2, y - 3, 4, 3); px (g, 0xffffffff, x - 1, y - 3, 2, 1); px (g, 0xffdfe2e6, x + 2, y - 3, 1, 3); } else { px (g, 0xffdfe2e6, x, y, 3, 1); px (g, c, x, y + 1, 3, 4); px (g, 0xffffffff, x, y + 2, 1, 2); }
}
void DancePicture::person (pix::Graphics& g, const Body& r, const Look& c, int id, float x, float y, float glow, bool busy, int beer)
{
    const bool nap = id < 4 && r.act == aTv && h->p[id].nap > 0; const int food = &r == &h->rider ? 0 : id < 4 ? h->p[id].food : 0;
    auto p = [&g] (pix::uint32 col, float x, float y, float w, float h2) { px (g, col, x, y, w, h2); };
    const bool walk = r.act == aWalk && running, sit = r.act == aTv && id < 4, argue = r.act == aArgue && running, sing = r.act == aSing; const bool dancing = running && (r.act == aDance || (r.act == aKitchen && h->lights)); const double bt = beats + (id % 3) * 0.04; const int move = (int) std::floor (bt); const bool right = r.dir > 0; const float tt = (float) t;
    if (argue) { y -= std::abs (std::sin (tt * 11 + id)) * 3; x += std::sin (tt * 23 + id); }
    if (dancing) { y -= std::round (std::abs (std::sin ((float) (bt - move) * 3.1415927f)) * (2 + id % 3)); x += std::round (2.2f * std::sin ((float) bt * 1.5707963f + id)); }
    const float wide = c.wide ? 1.0f : 0.0f, X = std::round (x) - 5 - wide, W = 10 + wide * 2, st = walk ? (float) ((int) (tt * 7) % 2) : dancing ? (float) (move & 1) : 0.0f; if (sit) y -= 5; const float bob = busy ? std::round (glow * 2) : 0, Y = std::round (y) + bob;
    if (sit) { p (c.leg, X, Y - 9, W + 4, 4); p (c.leg, X + W, Y - 9, 4, 11); p (0xff222222, X + W, Y + 2, 6, 3); }
    else { const float f = std::round (y); p (c.leg, X + 1 - st, Y - 11, 4, 9 - bob); p (c.leg, X + W - 5 + st, Y - 11, 4, 9 - bob); p (C::black, X + (right ? 1 : 0) - st, f - 2, 5, 2); p (C::black, X + W - 5 + st, f - 2, 5, 2); }
    p (c.top, X, Y - 21, W, 11); p (0x38000000, right ? X : X + W - 3, Y - 21, 3, 11);
    auto arm = [&] (float ax, float ay) { p (c.top, ax, ay, 3, 4); p (C::skin, ax, ay + 4, 3, 3); };
    if (argue) { const bool u = std::sin (tt * 14 + id * 2) > 0; p (c.top, right ? X + W : X - 6, Y - (u ? 24.0f : 19.0f), 6, 3); p (C::skin, right ? X + W + 6 : X - 8, Y - (u ? 26.0f : 19.0f), 3, 4); arm (right ? X - 2 : X + W - 1, Y - (u ? 20.0f : 25.0f)); }
    else if (sing) { p (c.top, right ? X + W : X - 5, Y - 20, 5, 3); p (C::skin, right ? X + W + 4 : X - 6, Y - 21, 3, 3); const bool u = move & 1; arm (right ? X - 2 : X + W - 1, Y - (u ? 26.0f : 21.0f)); }
    else if (dancing) { const int k = (move + id) & 3; auto up = [&] (float ax) { p (c.top, ax, Y - 26, 3, 6); p (C::skin, ax, Y - 29, 3, 3); }; if (k == 0 || k == 3 || id % 5 == 0) up (X - 3); else arm (X - 3, Y - 20); if (k == 2 || k == 3) up (X + W); else arm (X + W, Y - 20); if (beer) can (g, id, X + W + 1, k == 2 || k == 3 ? Y - 33 : Y - 18, false); }
    else if (busy && id == Morag) { const bool u = (int) (tt * 9) % 2 == 0; const float a = u ? 26.0f : 21.0f, b = u ? 21.0f : 26.0f; p (c.top, X - 4, Y - 20, 4, 4); p (C::skin, X - 6, Y - a + 3, 3, 3); p (C::orn, X - 12, Y - a, 7, 1); p (c.top, X + W, Y - 20, 4, 4); p (C::skin, X + W + 3, Y - b + 3, 3, 3); p (C::orn, X + W + 5, Y - b, 7, 1); }
    else if (busy) { const float q = (float) ((int) (tt * 8 + id) % 2); p (c.top, X - 3, Y - 20, 3, 5); p (c.top, X + W, Y - 20, 3, 5); p (C::skin, X - 3 + q, Y - 15, 3, 3); p (C::skin, X + W - q, Y - 15, 3, 3); }
    else if (beer && ! walk && std::fmod (tt + id * 0.9f, 5.0f) < 1.4f) { /* a swig */ const float s = right ? 1.0f : -1.0f; arm (right ? X - 2 : X + W - 1, Y - 20); p (c.top, right ? X + W - 1 : X - 2, Y - 21, 3, 3); p (C::skin, right ? X + W : X - 3, Y - 24, 3, 3); can (g, id, std::round (x) + s * 6 - 1, Y - 29, false); }
    else { arm (X - 2, Y - 20 + st); arm (X + W - 1, Y - 20 + (walk ? 1 - st : 0)); if (beer) can (g, id, right ? X + W + 1 : X - 3, Y - 18, false); else if (r.act == aKitchen && id < 4) p (C::w, right ? X + W + 1 : X - 4, Y - 15, 4, 4); }
    if (food) wedge (g, right ? X + W + 1 : X - 5, Y - 21, right);
    const float H = std::round (x) - 4 + (nap ? 2.0f : 0.0f), hy = Y - 30 + (nap ? 3 + std::round (0.5f + 0.5f * std::sin (tt * 1.3f + id)) : 0.0f); if (nap) zed (g, H + 8, hy - 2); p (C::skin, H, hy, 8, 9); p (C::skin, right ? H + 8 : H - 1, hy + 4, 1, 2); p (C::black, right ? H + 5 : H + 2, hy + (nap ? 4 : 3), 1, nap ? 1.0f : 2.0f); p (C::black, right ? H + 7 : H, hy + (nap ? 4 : 3), 1, nap ? 1.0f : 2.0f); if (argue || (sing && (move & 1))) p (0xff5e1010, right ? H + 4 : H + 1, hy + 6, 3, 2);
    if (c.style == 0) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, right ? H - 1 : H + 6, hy, 3, 7); }
    if (c.style == 1) { p (c.hair, H - 1, hy - 2, 10, 3); p (c.hair, right ? H - 2 : H + 6, hy - 1, 4, 15); }
    if (c.style == 2) { const pix::uint32 cap = id < 4 ? (pix::uint32) C::red : c.leg; p (cap, H - 1, hy - 2, 10, 4); p (cap, right ? H + 8 : H - 4, hy + 1, 4, 1); p (c.hair, H + 1, hy + 7, 6, 2); }
    if (c.style == 3) { p (c.hair, H + 2, hy - 5, 4, 6); p (c.hair, H + 1, hy - 3, 6, 3); p (c.hair, H + 3, hy - 7, 2, 2); }
}

void DancePicture::zed (pix::Graphics& g, float x, float y) { for (int k = 0; k < 2; ++k) { const float z = std::fmod ((float) t * 0.3f + (float) k * 0.5f, 1.0f), a = x + z * 6, b = y - z * 13; px (g, 0xd0ffffff, a, b, 4, 1); px (g, 0xd0ffffff, a + 2, b + 1, 1, 1); px (g, 0xd0ffffff, a + 1, b + 2, 1, 1); px (g, 0xd0ffffff, a, b + 3, 4, 1); } }
void DancePicture::wedge (pix::Graphics& g, float x, float y, bool right) { px (g, 0xffd99a4a, right ? x : x + 1, y, 5, 3); px (g, 0xfff2d060, right ? x : x + 2, y, 4, 2); px (g, 0xffcf4030, right ? x + 1 : x + 3, y, 1, 1); }
/** Flat out on the sofa, breathing. */
void DancePicture::sleeper (pix::Graphics& g, const Look& c, float x, float y)
{
    const float b = std::round (0.5f + 0.5f * std::sin ((float) t * 1.2f + x)), X = std::round (x) - 15, F = y - 17; px (g, C::black, X - 3, F - 4, 3, 4); px (g, c.leg, X, F - 4, 12, 4); px (g, c.top, X + 11, F - 5 - b, 11, 5 + b); px (g, C::skin, X + 14, F - 6 - b, 5, 2); px (g, C::skin, X + 22, F - 7, 8, 7); px (g, c.hair, X + 27, F - 8, 4, 8); px (g, c.hair, X + 23, F - 8, 5, 2); px (g, C::black, X + 24, F - 4, 2, 1); zed (g, X + 27, F - 11);
}
/** The mirror ball: beams and a dark room behind the dancers, spots of light over everything. */
void DancePicture::disco (pix::Graphics& g, bool front)
{
    const float cx = 134.5f, cy = 180; const double b = beats; const float turn = glitter; static constexpr pix::uint32 cols[6] = { 0xffff5e8a, 0xff5ee0ff, 0xffedf171, 0xffa98bff, 0xff7dff8a, 0xffffa04d }; g.saveState(); g.reduceClipRegion (22, 168, 160, 62);
    if (! front)
    {
        g.setColour (pix::Colour (0x8a0a0628)); g.fillRect (22, 168, 160, 62);
        for (int i = 0; i < 4; ++i) { const float a = 1.5707963f + 1.05f * std::sin (turn * 0.7f + i * 1.57f), w = 0.09f; pix::Path q; q.addTriangle (cx, cy, cx + std::cos (a - w) * 150, cy + std::sin (a - w) * 150, cx + std::cos (a + w) * 150, cy + std::sin (a + w) * 150); g.setColour (pix::Colour (cols[(i + (int) (b / 4)) % 6]).withAlpha (0.30f)); g.fillPath (q); }
    }
    else for (int i = 0; i < 34; ++i)
    {   // each facet throws a spot that drifts round the room
        const float a = turn * 0.55f + i * 2.399963f, q = std::fmod (i * 0.618034f, 1.0f), x = 102 + 84 * std::sin (a), y = 172 + 56 * q; if (std::cos (a) < -0.2f) continue; const auto c = pix::Colour (i % 3 ? 0xffffffff : cols[i % 6]).withAlpha (0.25f + 0.35f * std::abs (std::sin (a * 2 + i))); px (g, c.getARGB(), x, y, 2, 2);
    }
    g.restoreState();
}

void DancePicture::picture()
{
    static constexpr Look looks[4] = { { 0xffc4552f, C::ye, C::bl, 0, false }, { C::dg, C::cy, C::br, 2, true }, { 0xff1c1420, 0xffc65fd0, C::dg, 1, false }, { C::gn, 0xffe6e6e6, C::red, 3, false } };
    pix::Graphics g (lo); auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; g.drawImageAt (bg, 0, 0); const auto& R = h->p; const float tt = (float) t; const int s = ((h->n - 2) % 16 + 16) % 16;
    float v[4][16]; for (int i = 0; i < 4; ++i) h->view (i, v[i]);
    if (h->sounding (Morag)) for (float x : { 28.0f, 154.0f }) { const float e = std::round (beat[0] * 2); p (C::mg, x + 7 - e, 152 - e, 6 + e * 2, 6 + e * 2); p (C::gy, x + 9, 154, 2, 2); }
    if (h->sounding (Eck)) { const float e = std::round (beat[1] * 4); p (C::mg, 366 - e, 210 - e, 8 + e * 2, 8 + e * 2); p (C::gy, 368, 212, 4, 4); }
    if (h->sounding (Shug)) { const float e = std::round (beat[3] * 2); p (C::mg, 352 - e, 90 - e, 4 + e * 2, 4 + e * 2); }
    p (C::orn, 154, 94, 7, 4); p (0xffc65fd0, 155, 78, 5, 16); p (0xffffd0f5, 156, 80 + std::abs (std::fmod (tt * 4, 20.0f) - 10), 3, 3);
    const int f = (int) (tt * 1.2f); constexpr pix::uint32 a4[4] = { C::lb, C::cy, C::gn, C::ye }, b4[4] = { C::w, C::red, C::bl, C::lr }; p (a4[f % 4], 358, 132, 22, 16); p (b4[f % 4], 362 + std::fmod (tt * 6, 12.0f), 138, 4, 10);
    {   // the fridge, the bin, and what's missed it
        const bool open = h->n < h->open; p (0xffd8e6ea, 24, 180, 22, 50); p (0xffb3c4ca, 44, 180, 2, 50); p (0xffb3c4ca, 24, 197, 22, 1); p (C::mg, 41, 186, 1, 7); p (C::mg, 41, 201, 1, 12); p (C::red, 28, 185, 3, 3); p (C::ye, 33, 189, 2, 2); p (C::black, 25, 229, 20, 1);
        if (open) { p (0xfffff6c8, 25, 198, 19, 31); for (int s = 0; s < 3; ++s) p (0xffb9b08a, 25, 207.0f + s * 10, 19, 1); for (int k = 0; k < std::min (12, h->fridge); ++k) can (g, k, 26.0f + (k % 4) * 4.5f, 202.0f + (k / 4) * 10, false); p (0xffeef6f8, 46, 198, 3, 32); p (0xffb3c4ca, 48, 198, 1, 32); p (0x30fff6c8, 49, 198, 16, 32); }
        const float full = (float) std::min (4, h->bin); for (int k = 0; k < (int) full; ++k) can (g, k + 1, 142.0f + (k % 3) * 3, 212.0f - (k / 3) * 3, false); p (0xff5c6672, 141, 216, 11, 14); p (0xff7d8894, 140, 215, 13, 2); for (int k = 0; k < 3; ++k) p (0xff454d57, 143.0f + k * 3, 219, 1, 9);
        for (auto& c : h->can) if (c.on) can (g, c.colour, c.x, (float) kFloorY[c.f], true);
        // pizza, or the boxes it came in
        if (h->boxes) { const float X = 111; for (int k = 0; k < h->boxes; ++k) { p (0xffb98a5a, X, 207.0f - k * 3, 24, 3); p (0xff8f6640, X, 209.0f - k * 3, 24, 1); } const float top = 207.0f - (float) (h->boxes - 1) * 3; if (h->slices) { p (0xffcfa06c, X, top - 7, 24, 7); p (0xffb98a5a, X + 1, top - 6, 22, 5); p (C::red, X + 8, top - 5, 8, 2); const float w = std::min (20.0f, 4.0f * (float) h->slices); p (0xffd99a4a, X + 2, top - 1, w, 2); p (0xfff2d060, X + 3, top - 2, w - 2, 1); for (float i = 4; i < w; i += 4) p (0xffcf4030, X + i, top - 2, 2, 1); } }
    }
    // the front door swings when someone's near it
    if (door > 0.5f) { p (C::night, 14, 190, 8, 40); p (0xffa03038, 4, 189, 9, 41); p (0xff6e2026, 4, 189, 1, 41); p (C::ye, 6, 210, 1, 2); } else { p (0xffa03038, 14, 190, 8, 40); p (0xff6e2026, 16, 194, 4, 12); p (0xff6e2026, 16, 211, 4, 14); p (C::ye, 20, 208, 1, 2); }
    for (int i = 0; i < 3; ++i) p (0x8cffffff, 164 + std::sin (tt * 2 + i) * 2, 198 - std::fmod (tt * 7 + i * 6, 18.0f), 2, 2);
    auto wash = [&] (int room, pix::Colour c) { g.setColour (c); g.fillRect (kRoom[room].side ? 228 : 22, kFloorY[kRoom[room].floor] - 62, 160, 62); };
    for (auto& r : R)
    {
        bool here = false; for (auto& q : R) here |= q.at == kCast[r.id].room;
        if (! h->sounding (r.id)) wash (kCast[r.id].room, pix::Colour (6, 5, 40).withAlpha (here ? 0.3f : 0.62f)); else if (h->mad (r.id)) wash (kCast[r.id].room, std::sin (tt * 9) > 0 ? pix::Colour (0x60ff3c28) : pix::Colour (0x33fff078)); else wash (kCast[r.id].room, pix::Colour (0xfffff0aa).withAlpha (0.16f * beat[r.id]));
    }
    for (int room : { rTv, rKitchen }) { bool here = false; for (auto& q : R) here |= q.at == room; for (auto& q : h->guest) here |= q.who >= 0 && q.at == room; if (! here && ! (room == rKitchen && h->lights)) wash (room, pix::Colour (6, 5, 40).withAlpha (0.5f)); }
    if (h->lights) disco (g, false);
    for (int y = -5; y <= 5; ++y) { const float w = std::round (std::sqrt (30.0f - y * y)); for (float x = -w; x < w; x += 1) { const int k = (int) std::floor (x + y * 0.5f + (h->lights ? glitter * 4 : 0)) & 3; p (h->lights ? (k == 0 ? 0xffffffff : k == 1 ? 0xffb9c8ff : k == 2 ? 0xff7b86c8 : 0xffe8ecff) : k & 1 ? 0xff8a8fa8 : 0xff6a6f88, 134 + x, 180.0f + y, 1, 1); } }
    p (h->lights ? C::ye : C::mg, 177, h->lights ? 204.0f : 206.0f, 2, 2);
    for (auto& r : R) if (h->mad (r.id)) for (int i = 0; i < 9; ++i) { const float q = std::fmod (tt * 1.6f + i * 0.37f, 1.0f); p (i % 3 ? 0x99c8c8c8 : (pix::uint32) C::ye, kCast[r.id].homeX - 20.0f + (i * 17) % 44 + std::sin (tt * 5 + i) * 3, kFloorY[kRoom[kCast[r.id].room].floor] - 26 - q * 32, i % 3 ? 4.0f : 2.0f, i % 3 ? 4.0f : 2.0f); }
    for (auto& r : R)
    {
        if (r.at != kCast[r.id].room) continue; person (g, r, looks[r.id], r.id, at[r.id].x, at[r.id].y, beat[r.id], h->sounding (r.id) && ! h->mad (r.id) && running, 0); if (h->mad (r.id) || r.id == Morag) continue; const auto& k = kKit[r.id];
        for (auto q : { pix::Rectangle<float> (k.x, k.y, k.w, k.h), pix::Rectangle<float> (k.tx, k.ty, k.tw, k.th) }) { const auto z = q.toNearestInt(); g.drawImage (bg, z.getX(), z.getY(), z.getWidth(), z.getHeight(), z.getX(), z.getY(), z.getWidth(), z.getHeight()); }
    }
    for (auto& r : R)
    {
        if (! h->sounding (r.id)) continue;
        if (r.id == Eck) for (int i = 0; i < 6; ++i) p (i / 6.0f < beat[1] ? C::ye : C::br, 286.0f + i * 5, 211, 3, 2);
        if (r.id == Isla) for (int i = 0; i < 10; ++i) p ((i + (int) (tt * 3)) % 4 ? (pix::uint32) C::pu : 0xfff0b6f7, 66.0f + i * 5, 78, 3, 2);
        if (r.id == Shug) for (int i = 0; i < 16; ++i) p (i == s ? 0xffff3b30 : v[3][i] > 0 ? C::red : C::mg, 297.0f + i * 2, 81, 1, 2);
    }
    {   // the pads go over Morag, and light up with what she's playing
        float lit[5] = {}; const auto& d = R[Morag].pat.drum; const bool on = h->sounding (Morag), mad = h->mad (Morag); constexpr int row[5] = { kClap, kTom, kKick, kTom, kHat };
        if (on) for (int i = 0; i < 5; ++i) lit[i] = mad ? (std::sin (tt * (7 + i * 3) + i) > 0.5f ? 0.9f : 0.0f) : (i == 3 && s % 2 == 0) || (i == 1 && s % 2) ? 0.0f : (d[row[i]][s] > 0 || (i == 4 && d[kOpen][s] > 0)) ? beat[0] : 0.0f;
        hexKit (g, lit);
        if (! on) { bool here = false; for (auto& q : R) here |= q.at == rDrums; g.setColour (pix::Colour (6, 5, 40).withAlpha (here ? 0.3f : 0.62f)); g.fillRect (48, 130, 88, 34); }
    }
    for (auto& r : R) if (r.at != kCast[r.id].room) person (g, r, looks[r.id], r.id, at[r.id].x, at[r.id].y, 0, false, r.beer);
    if (h->riding) { const auto& q = h->rider; const float x = at[5 + kGuests].x, y = at[5 + kGuests].y; person (g, q, { C::br, 0xffe04a2a, 0xffb02a1a, 2, false }, 30, x, y, 0, false, 0); const float s = q.dir > 0 ? 1.0f : -1.0f, X = std::round (x), Y = std::round (y); p (C::ye, X - 5, Y - 15, 10, 1); if (h->riding == 1) for (int k = 0; k < 3; ++k) { p (0xffcfa06c, X + (s > 0 ? 3.0f : -23.0f), Y - 15.0f - k * 3, 20, 3); p (0xff8f6640, X + (s > 0 ? 3.0f : -23.0f), Y - 13.0f - k * 3, 20, 1); } if (h->riding == 1) p (C::skin, X + (s > 0 ? 4.0f : -7.0f), Y - 12, 3, 2); }
    for (int i = 0; i < kGuests; ++i) { const auto& q = h->guest[i]; if (q.who < 0) continue; const auto& c = kGuest[q.who]; if (q.act == aAsleep) { sleeper (g, { c.hair, c.top, c.leg, c.style, false }, at[5 + i].x, at[5 + i].y); continue; } person (g, q, { c.hair, c.top, c.leg, c.style, q.who == 3 || q.who == 9 }, 5 + i + q.who, at[5 + i].x, at[5 + i].y, 0, false, q.beer); if (q.food) wedge (g, std::round (at[5 + i].x) + (q.dir > 0 ? 6.0f : -11.0f), std::round (at[5 + i].y) - (std::fmod (tt * 0.8f + i * 0.3f, 1.0f) < 0.4f ? 25.0f : 18.0f), q.dir > 0); if (q.pack) { const float X = std::round (at[5 + i].x) + (q.dir > 0 ? 6.0f : -13.0f), Y = std::round (at[5 + i].y) - 14; p (0xff8a5a2c, X, Y + 1, 8, 5); for (int k = 0; k < 3; ++k) can (g, k, X + k * 3 - 0.5f, Y - 2, false); p (0xffb07a40, X, Y + 3, 8, 3); } }
    if (h->lights) disco (g, true);
    const auto& d = h->dog; const float run = d.act == aWalk && running ? (float) ((int) (tt * 9) % 2) : 0.0f, X = std::round (at[4].x), Y = std::round (at[4].y); const bool u = d.dir > 0;
    p (C::w, X - 6, Y - 8, 12, 5); p (C::br, X - 2, Y - 8, 5, 3); p (C::w, X - 6 + run, Y - 3, 2, 3); p (C::w, X + 4 - run, Y - 3, 2, 3); p (C::w, u ? X + 4 : X - 9, Y - 12, 6, 6); p (C::br, u ? X + 4 : X - 5, Y - 13, 2, 4); p (C::black, u ? X + 9 : X - 9, Y - 9, 1, 1); p (C::w, u ? X - 8 : X + 6, Y - 10 - (float) ((int) (tt * 6) % 2), 2, 3); if (h->mouth) can (g, h->mouth - 1, u ? X + 11 : X - 11, Y - 6, true); if (h->dogEats) wedge (g, u ? X + 8 : X - 13, Y - 3, u);
}

void DancePicture::frame (double ms)
{
    const double dt = pass (ms);
    auto follow = [&] (At& a, const Body& b) { const float X = b.drawX(), Y = b.drawY(); if (std::abs (X - a.x) > 30 || std::abs (Y - a.y) > 30) { a = { X, Y }; return; } const float q = 1 - std::exp (-(float) dt * 14); a.x += (X - a.x) * q; a.y += (Y - a.y) * q; };
    for (int i = 0; i < 4; ++i) { follow (at[i], h->p[i]); beat[i] = std::max (beat[i] * std::exp (-(float) dt * 9), takeGlow (i)); } follow (at[4], h->dog); door = 0;
    for (int i = 0; i < kGuests; ++i) { const auto& q = h->guest[i]; if (q.who < 0) { at[5 + i].x = -1000; continue; } follow (at[5 + i], q); if (at[5 + i].x < 34 && q.f == 0) door = 1; } if (h->riding) { follow (at[5 + kGuests], h->rider); if (at[5 + kGuests].x < 34) door = 1; } else at[5 + kGuests].x = -1000;
    if (running) glitter += (float) dt; picture();
}

pix::String DancePicture::status (int i) const
{
    const auto& h = *this->h; const auto& r = h.p[i]; const int b = h.bar(), left = r.follow - b; const pix::String host (kCast[r.host].name);
    switch (r.act)
    {
        case aArgue: { int o = -1; for (auto& w : h.row) if (w.on) o = w.a == i ? w.b : w.b == i ? w.a : o; return pix::String ("Arguing with ") + (o < 0 ? "someone" : kCast[o].name); }
        case aSulk: return "Sulking, on minimum effort"; case aWalk: return r.then == aReady ? "On the way back to work" : r.then == aVisit ? "Off to see " + host : r.then == aTv ? "Off to the telly" : r.then == aSing ? "Off to the mic" : r.then == aFridge ? "Off to the fridge" : r.then == aEat ? "Off to get some pizza" : pix::String ("Off to the kitchen"); case aReady: return "Waiting for the next four bars"; case aTv: return r.nap ? "Asleep in front of the telly" : "Watching the telly"; case aKitchen: return h.lights ? "Dancing in the kitchen" : "Tea and a biscuit"; case aSing: return "On the mic"; case aVisit: return "In with " + host;
        default: break;
    }
    if (r.hold > b) return "Holding for the drop, " + pix::String (r.hold - b) + (r.hold - b == 1 ? " bar" : " bars"); if (r.follow && left > 0) return "Doing as asked, " + pix::String (left) + (left == 1 ? " bar left" : " bars left"); const auto what = ui::genreName (r.genre); return r.nextGenre >= 0 && r.nextGenre != r.genre ? "Moving to " + ui::genreName (r.nextGenre) + " soon" : b - r.since < 4 && b > 4 ? "Easing in some " + what : r.bored > 0.75f ? "Playing " + what + ", getting restless" : "Playing " + what;
}
} // namespace dance

std::unique_ptr<mp::Picture> mp::dancePicture() { return std::make_unique<dance::DancePicture>(); }
