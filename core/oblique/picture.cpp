// The Oblique house as a picture: a cottage by the sea, everyone in it, the cat, and now and then a view of the stars.
#include "../info.h"
#include "../picture.h"
#include "house.h"

namespace oblique
{
namespace ui
{
static pix::String noteName (int pc) { static const char* const n[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return n[((pc % 12) + 12) % 12]; }
static pix::String quote (int card) { return pix::String ("\"") + kCard[std::clamp (card, 0, kCards - 1)].text + "\""; }
static pix::String diaryText (const Diary& d)
{
    const auto& A = kCast[std::clamp (d.a, 0, 3)]; const auto& B = kCast[std::clamp (d.b, 0, 3)]; const pix::String a (A.name), b (B.name);
    switch (d.line)
    {
        case dUp: return "Morning. The drones are warming up"; case dKettle: return a + " has put the kettle on"; case dSea: return a + " is looking at the sea"; case dFiddle: return a + " is trying " + B.kit;
        case dDropIn: return a + " has dropped in on " + b; case dOffToSee: return a + " is off to see " + b; case dBored: return a + " has left the loop running"; case dRow: return a + " and " + b + " are having a row!";
        case dMadeUp: return a + " and " + b + " have made up"; case dStormed: return a + " stormed off. Both are sulking"; case dSulkOver: return a + " has stopped sulking"; case dBack: return a + " is back at " + A.kit;
        case dShared: return a + " has spliced in some of " + b + "'s tape"; case dMoves: return "Two agreed: everything now rests on " + noteName (d.a); case dYes: return a + " says yes, for about " + pix::String (d.b) + " bars";
        case dToDeck: return a + " has gone to turn over a card"; case dCard: return a + ": " + quote (d.b); case dDealt: return "You've turned over a card: " + quote (d.b); case dGiven: return "You gave " + a + " a card: " + quote (d.b); case dCardOver: return a + " has put the card back"; case dWeather: return "The weather has changed"; case dOldLoop: return a + " has found an old tape";
        case dPerch: return pix::String ("Dinah is sitting on ") + A.kit; case dOff: return a + " has lifted Dinah off " + A.kit; case dKept: return a + " has kept what Dinah played"; case dStroll: return pix::String ("Dinah is walking along ") + A.kit; case dBat: return "Dinah has got hold of the tape";
        case dStare: return "Dinah is staring at nothing at all"; case dMug: return "Dinah has pushed a mug off the table"; case dEaten: return "Dinah has eaten " + a + "'s card"; case dFish: { static const char* const in[kRooms] = { "Hilda's room", "Aidan's room", "Nell's room", "the sea room", "the kitchen", "Wilf's room" }; return pix::String ("Dinah has caught a fish, and is eating it in ") + in[std::clamp (d.a, 0, kRooms - 1)]; } case dBones: return "Dinah has finished. There's only a skeleton left"; case dTidy: return a + " has cleared up the fish bones"; case dZoom: return "Dinah is running about for no reason"; case dNap: return "Dinah is asleep";
        case dSpace: return "Cat on a synthesizer, in space"; case dLanded: return "They're back in Northumberland";
        default: return {};
    }
}
static pix::String sayText (int say, int pick)
{
    static const std::vector<const char*> w[kSays] = { {}, { "Aye, could do", "If you like", "Why not", "Mm, yes" }, { "Not just now", "I'd rather not", "It's fine as it is" }, { "In a while", "When this comes round", "Let it settle first" },
        { "It can run without me", "I'll leave that going", "Fresh air", "I've stopped hearing it" }, { "Somebody should stay" }, { "Tide's coming in", "Is that a seal?", "Listen to that", "You can still hear the loop" }, { "Tea?", "Who had the last biscuit?", "Mind the cat" },
        { "It's the SAME NOTE!", "That was my tape!", "You call that restraint?", "Too many notes!", "Leave the gap ALONE!" }, { "Sorry. It was a good gap", "Fair point", "Shall we start again?" }, { "Hmm.", "I'll just do the one, then" }, { "Right, my own thing now", "That's enough of that" },
        { "What's that one?", "I could hear it from downstairs", "Leave it on" }, { "Can I have that bit?", "Oh, that's lovely", "Don't touch it" }, { "Not NOW!" }, { "They said WHAT?" }, { "Leave us be!" }, { "Right then", "Oh, I like this one", "That might work" }, { "What does it mean?", "Is that an instruction?", "Upside down? No.", "Hm." },
        { "Off you get, Dinah", "I'm using that!", "Down, please" }, { "Actually, leave that in", "That's better than mine" }, { "Dinah! The tape!", "That's the only copy!" }, { "Dinah!", "On purpose!", "That was my good mug" }, { "He's eaten it", "I hadn't finished that" }, { "Er. Is it for me?", "Not on the rug!", "Lovely. A fish.", "Oh, Dinah" }, { "Are we moving?", "Where's the sea gone?", "Has anyone fed him?", "Mind the stars" }, { "It's looking at me", "Where's the bin?", "Every single bone", "That cat eats better than us" } };
    const auto& v = w[std::clamp (say, 0, (int) kSays - 1)]; return v.empty() ? pix::String() : pix::String (v[(size_t) pick % v.size()]);
}
}

// ---------------------------------------------------------------- colours of the picture
namespace C { enum : pix::uint32 { w = 0xfff4f3ea, k = 0xff10161a, stone = 0xffa39d8f, stoneD = 0xff87816f, slate = 0xff46525c, slateD = 0xff37424b, wood = 0xff8c6242, woodD = 0xff5d3f2b, woodL = 0xffb58a60, skin = 0xffecbd98, steel = 0xffb9c2c4, steelD = 0xff7f8b8f, dark = 0xff262e33, cream = 0xffece3cc, sea = 0xff3f7280, seaL = 0xff6fa3a8, foam = 0xffd9ebe6, tape = 0xff6b4a36, red = 0xffd4553f, mustard = 0xffd9a63c, teal = 0xff3f8a86, ginger = 0xffe5963f, gingerD = 0xffb96b26, glow = 0xffffe3a3 }; }
static void px (pix::Graphics& g, pix::uint32 c, float x, float y, float w, float h) { g.setColour (pix::Colour (c)); g.fillRect (pix::roundToInt (x), pix::roundToInt (y), pix::roundToInt (w), pix::roundToInt (h)); }
static constexpr float L0 = 22, R0 = 228, kLamp[6][2] = { { 156, 58 }, { 296, 80 }, { 120, 138 }, { 330, 206 }, { 246, 144 }, { 128, 202 } }, kPane[3][2] = { { 30, 46 }, { 30, 112 }, { 118, 174 } };

class ObliquePicture : public mp::Picture
{
public:
    ObliquePicture() { h->reset (1, Memory(), Rules()); backdrop(); }
    void* house() override { return h.get(); } int bytes() const override { return (int) sizeof (House); } void frame (double ms) override;
    int figures() const override { return 5; }
    mp::Figure figure (int i) const override
    {
        mp::Figure f; f.x = at[i].x; f.y = at[i].y; f.here = true; if (i < 4) { const auto& r = h->p[i]; f.head = r.act == aSit ? 28 : 34; f.y -= up (i); f.talks = r.say != sNone && h->n <= r.sayUntil; f.mad = h->mad (i); f.say = ui::sayText (r.say, r.sayPick); }
        else { f.kind = 3; f.head = 16; f.y -= perched(); f.talks = running && meowed > 0; f.say = "Miaow"; } return f;
    }
    int bar() const override { return h->bar() + 1; } int step() const override { return h->n; } pix::String key() const override { return ui::noteName (h->key) + " " + kMode[h->mode].name; }
    pix::String title() const override { return h->inSpace() ? "In space" : h->bar() < h->dark ? "Lights off" : h->bar() < h->ship ? "A ship is passing" : ""; }
    pix::String status (int i) const override; pix::String plays (int i) const override { return kCast[i].ins; }
    mp::Mood mood (int i) const override { return { h->p[i].bored, h->p[i].cross, h->sounding (i), h->mad (i) }; } float bond (int i, int j) const override { return h->mem.bond[i][j]; }
    mp::Strip strip (int i) const override;
    int diaryCount() const override { return h->nDiary; } int diaryBar (int i) const override { return h->diary[i].bar; } bool diaryLoud (int i) const override { const int l = h->diary[i].line; return l == dRow || l == dStormed || l == dSpace; } pix::String diary (int i) const override { return ui::diaryText (h->diary[i]); }
    int click (float x, float y) const override { return std::hypot (at[4].x - x, (at[4].y - perched() - 6 - y) * 1.3f) < 12 ? (int) qCat : -1; }
    mp::Card card() const override;
    pix::String aside() const override { if (h->dealt >= 0) return pix::String ("Your card: ") + ui::quote (h->dealt) + ". Click whoever should have it"; return h->shown < 0 ? pix::String ("No cards drawn yet") : h->shownBy > 3 ? pix::String ("Last card, drawn by you: ") + ui::quote (h->shown) : pix::String ("Last card, drawn by ") + kCast[h->shownBy].name + ": " + ui::quote (h->shown); }
    int offer() const override { return h->dealt >= 0 ? (int) qDeal : -1; } pix::String offered() const override { return h->dealt >= 0 ? ui::quote (h->dealt) : pix::String(); } bool lit (int kind) const override { return kind == qDeal && h->dealt >= 0; }
private:
    void backdrop(); void sky (pix::Graphics&); void person (pix::Graphics&, const Person&, float glow); void puss (pix::Graphics&); static void fish (pix::Graphics&, float x, float y, bool right, float left); void picture();
    /** Nothing weighs much up there. */
    float up (int i) const { return adrift * (4.5f + 2.5f * std::sin ((float) t * 0.8f + (float) i * 1.7f)); }
    float perched() const { const auto& c = h->cat; if ((c.act == cPerch || c.act == cStroll) && c.perch >= 0) return (float) kCast[c.perch].perchUp + (c.act == cPerch ? adrift * (13 + 4 * std::sin ((float) t * 0.6f)) : 0.0f); return c.act == cMug ? 22.0f : 0.0f; }
    std::unique_ptr<House> h = std::make_unique<House>(); At at[5]; float beat[4] = {}, adrift = 0, meowed = 0, lamp = 0; int lastMugs = 0, sawCard = -999, sawGiven = 0; double mugAt = -99, cardAt = -99, gaveAt = -99; static void little (pix::Graphics& g, float x, float y) { px (g, C::k, x, y, 8, 10); px (g, C::w, x + 1, y + 1, 6, 8); px (g, C::steelD, x + 2, y + 3, 4, 1); px (g, C::steelD, x + 2, y + 5, 3, 1); } int wasStep = 0;
};

void ObliquePicture::backdrop()
{
    pix::Graphics g (bg); auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    // the roof is slate and the walls are the stone from the beach; the sky is drawn fresh each time, so it's left clear here
    for (int y = 0; y < 30; ++y) { const float i = std::floor (15 + (30 - y) * 3.1f); p (y % 5 == 4 ? C::slateD : C::slate, i, 4.0f + y, 410 - 2 * i, 1); if (y % 5 == 1) for (float x = i + (y % 10 < 5 ? 2.0f : 7.0f); x < 408 - i; x += 10) p (C::slateD, x, 4.0f + y, 1, 3); }
    p (C::stone, 284, 0, 15, 22); p (C::stoneD, 282, 0, 19, 3); p (0xff6d4a3a, 286, 0, 4, 2); p (0xff6d4a3a, 293, 0, 4, 2); for (int i = 0; i < 2; ++i) { const float x = 150.0f + i * 84; p (C::slateD, x, 13, 22, 14); p (0xffcfe3e2, x + 2, 15, 18, 10); p (C::slateD, x + 10, 15, 2, 10); }
    p (C::stone, 14, 34, 382, 200); for (int y = 34, r = 0; y < 234; y += 8, ++r) for (int x = 14; x < 396; x += 14) { p (C::stoneD, (float) x, (float) y, std::min (14.0f, 396.0f - x), 1); if (x + (r % 2 ? 7 : 0) >= 395) continue; p (C::stoneD, x + (r % 2 ? 7.0f : 0.0f), (float) y, 1, 8); }
    auto room = [&] (float x, float y, pix::uint32 wall, pix::uint32 low, pix::uint32 edge) { p (wall, x, y, 160, 62); p (low, x, y + 40, 160, 18); p (edge, x, y + 40, 160, 1); for (int i = 0; i < 16; ++i) p (edge, x + 5 + i * 10, y + 41, 1, 17); p (0xffa9825c, x, y + 58, 160, 4); for (int i = 0; i < 7; ++i) p (C::wood, x + 12 + i * 23, y + 58, 1, 4); p (0x22000000, x, y, 160, 2); };
    room (L0, 36, 0xffb9a7a0, 0xffd8cec2, 0xffc3b6a8); room (R0, 36, 0xff6f8f93, 0xffc9d3cc, 0xffaebbb3); room (L0, 102, 0xffa6b59a, 0xffd9dcc8, 0xffbfc5ab); room (R0, 102, 0xff8fa9b5, 0xffdfe3dd, 0xffc4ccc8); room (L0, 168, 0xffd9c18a, 0xffe9e2cf, 0xffcdc3a6); room (R0, 168, 0xff5c5f78, 0xff474a60, 0xff393c50);
    p (0xffcfc8b8, 186, 36, 38, 194); p (0xffb7af9d, 186, 36, 2, 194); p (0xffb7af9d, 222, 36, 2, 194); for (float y : { 98.0f, 164.0f }) { p (C::woodD, 18, y, 374, 4); p (C::wood, 18, y, 374, 1); } p (C::stoneD, 14, 230, 382, 4);
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 11; ++i) { p (C::woodL, 190.0f + i * 3, kFloorY[f] - 6.0f - i * 6, 5, 2); p (C::woodD, 190.0f + i * 3, kFloorY[f] - 4.0f - i * 6, 5, 1); p (0xff8e8674, 192.0f + i * 3, kFloorY[f] - 18.0f - i * 6, 1, 12); p (C::wood, 191.0f + i * 3, kFloorY[f] - 19.0f - i * 6, 4, 1); }
    for (int y : kFloorY) for (float x : { 182.0f, 224.0f }) { p (C::cream, x, y - 40.0f, 4, 40); p (0xffc9bfa6, x, y - 40.0f, 1, 40); }
    auto window = [&] (float x, float y) { p (C::w, x - 1, y - 1, 24, 24); p (0xffb8d2d6, x + 1, y + 1, 20, 12); p (C::seaL, x + 1, y + 13, 20, 8); p (C::w, x + 10, y, 2, 22); p (C::w, x, y + 10, 22, 1); };
    // Hilda: an upright piano, a print of a contour map, a lamp
    window (30, 46); p (C::w, 66, 44, 24, 20); for (int i = 0; i < 4; ++i) { g.setColour (pix::Colour (0xff9aa79c)); for (int a = 0; a < 40; ++a) { const float q = a * 0.157f, r = 8.0f - i * 1.9f; px (g, 0xff8fa39a, 78 + r * 1.15f * std::cos (q) + std::sin (q * 2) * 1.2f, 54 + r * std::sin (q) * 0.95f, 1, 1); } }
    p (C::woodD, 104, 65, 32, 33); p (C::wood, 105, 67, 30, 12); p (C::woodD, 98, 83, 8, 3); p (C::w, 97, 81, 8, 2); p (C::woodD, 99, 86, 3, 12); p (0xffcbb89a, 108, 70, 24, 6); p (C::woodL, 104, 65, 32, 1); p (C::wood, 86, 89, 13, 3); p (C::woodD, 88, 92, 2, 6); p (C::woodD, 95, 92, 2, 6);
    p (C::steelD, 156, 60, 1, 38); p (C::steelD, 151, 97, 11, 1); p (C::mustard, 150, 54, 13, 7); p (0xff6d8b56, 168, 84, 3, 6); p (0xff7fa063, 171, 80, 3, 10); p (0xff6d8b56, 174, 85, 3, 5); p (0xffb0603f, 167, 90, 11, 8);
    // Aidan: two tape machines at either end of a bench, with the tape running between them
    p (C::woodL, 234, 84, 132, 3); for (float x : { 238.0f, 300.0f, 358.0f }) p (C::woodD, x, 87, 3, 11); for (float x : { 236.0f, 332.0f }) { p (C::steelD, x, 62, 28, 22); p (C::steel, x + 1, 63, 26, 14); p (C::dark, x + 1, 78, 26, 5); for (int i = 0; i < 5; ++i) p (i % 2 ? C::red : C::cream, x + 4 + i * 4, 80, 2, 2); }
    p (C::steelD, 296, 56, 1, 28); p (C::dark, 292, 83, 9, 1); for (int i = 0; i < 4; ++i) for (int j = 0; j < 9; ++j) { static constexpr pix::uint32 box[4] = { 0xffc9b06a, 0xffd8d3c4, 0xffa3563f, 0xff50707e }; p (box[(i * 5 + j * 3) % 4], 370.0f + (i % 2) * 8, 44.0f + j * 4, 7, 3); } p (C::wood, 368, 42, 18, 1); p (C::wood, 368, 80, 18, 1);
    // Nell: a table of glasses and a small keyboard, tubes hanging from a rail
    window (30, 112); p (C::woodL, 98, 143, 44, 3); p (C::woodD, 100, 146, 3, 18); p (C::woodD, 136, 146, 3, 18); p (C::dark, 104, 140, 26, 3); p (C::w, 105, 142, 24, 1); p (C::teal, 106, 141, 12, 1); p (C::steelD, 146, 108, 32, 1); for (int i = 0; i < 7; ++i) p (C::steel, 148.0f + i * 4, 109, 2, 26.0f - i * 2.6f); p (C::red, 64, 110, 18, 14); p (C::cream, 67, 113, 12, 8); p (C::teal, 70, 115, 6, 4);
    // the sea room: a wide window, a long sofa, and the table with the cards on it
    p (C::w, 284, 106, 100, 36); p (C::wood, 236, 150, 20, 2); p (C::woodD, 239, 152, 2, 12); p (C::woodD, 251, 152, 2, 12); p (0xff3f6d74, 284, 148, 78, 9); p (0xff56888e, 284, 142, 78, 8); p (0xff315459, 280, 146, 6, 15); p (0xff315459, 360, 146, 6, 15); p (0xff315459, 286, 157, 74, 5); p (C::mustard, 342, 150, 14, 5); for (int i = 0; i < 3; ++i) p (i % 2 ? C::cream : 0xff557d84, 238.0f + i * 11, 112, 8, 11);
    // kitchen: a range, a table, a basket for the cat; the front door
    p (C::teal, 80, 200, 24, 30); p (0xff2f6a67, 80, 200, 24, 2); p (0xff2f6a67, 83, 206, 8, 9); p (0xff2f6a67, 93, 206, 8, 9); p (0xff2f6a67, 83, 218, 18, 9); p (C::steelD, 88, 168, 7, 30); p (C::steel, 84, 194, 9, 6); p (C::dark, 93, 196, 3, 1); p (C::woodL, 112, 208, 34, 3); p (C::woodD, 115, 211, 3, 19); p (C::woodD, 140, 211, 3, 19); p (C::cream, 160, 204, 20, 26); p (0xffcfc6b0, 160, 214, 20, 1); p (C::steelD, 177, 208, 1, 4);
    p (0xffa9825c, 30, 223, 22, 7); p (0xffc9a273, 30, 223, 22, 2); p (C::red, 33, 221, 16, 3); p (C::w, 54, 180, 20, 2); for (int i = 0; i < 4; ++i) { static constexpr pix::uint32 jar[4] = { C::teal, C::mustard, C::cream, C::red }; p (jar[i], 55.0f + i * 5, 175, 3, 5); } window (118, 174); p (0xff3c6e8f, 13, 190, 9, 40); p (0xff2c5670, 15, 194, 5, 12); p (C::mustard, 20, 210, 1, 2);
    // Wilf: a wall of modules, a keyboard on trestles, one very large speaker
    p (C::woodD, 344, 174, 42, 56); for (int r = 0; r < 4; ++r) for (int c = 0; c < 5; ++c) { p ((r + c) % 3 ? 0xffaeb5b3 : 0xff2f363b, 346.0f + c * 8, 176.0f + r * 13, 7, 12); for (int d = 0; d < 3; ++d) p ((r + c) % 3 ? C::dark : C::steel, 348.0f + c * 8 + (d % 2) * 2, 178.0f + r * 13 + d * 3, 1, 1); }
    p (C::dark, 312, 209, 30, 7); p (C::w, 313, 213, 28, 2); for (int i = 0; i < 9; ++i) p (C::k, 315.0f + i * 3, 213, 1, 1); p (C::steelD, 315, 216, 2, 14); p (C::steelD, 337, 216, 2, 14); p (C::dark, 236, 186, 26, 44); p (0xff3b444a, 239, 189, 20, 14); p (0xff3b444a, 239, 206, 20, 21); p (0xffe0d9c8, 274, 176, 16, 20); p (0xff50707e, 276, 186, 12, 8); p (0xffc8a24a, 280, 180, 5, 5);
}

void ObliquePicture::sky (pix::Graphics& g)
{
    auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const float tt = (float) t;
    if (adrift < 0.99f)
    {   // evening over the water, the lighthouse, gulls
        static constexpr pix::uint32 air[7] = { 0xff5d7488, 0xff70879a, 0xff889aa7, 0xffa3adb0, 0xffc0beb4, 0xffd9cbb3, 0xffe9d3b0 }; for (int y = 0; y < 34; ++y) p (air[std::min (6, y / 5)], 0, (float) y, 410, 1); for (int y = 34; y < 212; y += 6) p (y < 60 ? 0xffe9d3b0 : 0xffdccdb4, 0, (float) y, 410, 6);
        for (int i = 0; i < 4; ++i) { const float x = std::fmod (i * 131.0f + tt * (1.5f + 0.5f * i), 470.0f) - 40; p (0x40ffffff, x, 4.0f + i * 7, 34, 2); p (0x40ffffff, x + 6, 2.0f + i * 7, 20, 2); }
        const float spin = tt * 0.62f; { const float c = std::cos (spin); if (std::abs (c) > 0.06f) { pix::Path q; const float far = c * 300, w = 3 + 10 * std::abs (c); q.addTriangle (382, 9, 382 + far, 6 - w, 382 + far, 12 + w); g.setColour (pix::Colour (C::glow).withAlpha (0.16f + 0.1f * lamp)); g.fillPath (q); } }
        p (C::w, 379, 12, 7, 22); p (C::red, 379, 18, 7, 5); p (C::red, 379, 28, 7, 5); p (C::dark, 378, 11, 9, 1); p (C::glow, 380, 7, 5, 4); p (C::red, 380, 5, 5, 2); if (lamp > 0.3f) p (0xffffffff, 379, 6, 7, 6);
        for (int i = 0; i < 3; ++i) { const float x = std::fmod (i * 170.0f + tt * (7 + i * 2), 460.0f) - 25, y = 7.0f + i * 5 + 3 * std::sin (tt * 0.7f + i), f = std::sin (tt * 5 + i * 2) > 0 ? 1.0f : -1.0f; p (C::w, x, y, 2, 1); p (C::w, x - 3, y - f, 3, 1); p (C::w, x + 2, y - f, 3, 1); }
        p (0xff4b7f8c, 0, 212, 410, 18); for (int i = 0; i < 7; ++i) for (float x : { 0.0f, 396.0f }) p (C::foam, x + 7 + 6 * std::sin (tt * 0.9f + i * 1.9f), 213.0f + i * 2.4f, 5, 1); p (0xffd8c48f, 0, 228, 410, 18); p (0xffc4ae78, 0, 236, 410, 1); for (int i = 0; i < 40; ++i) p (i % 3 ? 0xffb79f69 : 0xffefe0b4, (float) ((i * 67) % 410), 233.0f + (i * 5) % 12, 2, 1);
        for (int i = 0; i < 26; ++i) { const float x = (float) ((i * 41) % 410), s = std::sin (tt * 1.3f + i) * 1.4f; p (0xff7f9258, x, 233, 1, 5); p (0xff96a86a, x + s, 230, 1, 4); }
    }
    if (adrift > 0.01f)
    {
        const float a = adrift; g.setColour (pix::Colour (0xff070816).withAlpha (a)); g.fillRect (0, 0, 410, 246); auto fade = [a] (pix::uint32 c) { return pix::Colour (c).withAlpha (a * (float) (c >> 24) / 255).getARGB(); };
        for (int i = 0; i < 150; ++i) { const float x = std::fmod (i * 97.3f + tt * (1.0f + (i % 4) * 1.6f), 414.0f) - 2, y = (float) ((i * 61) % 246); p (fade (i % 7 == 0 ? 0xffbfd6ff : i % 5 == 0 ? 0xffffe0b8 : std::sin (tt * 2 + i) > 0.6f ? 0xffffffff : 0xff8d93b8), x, y, i % 11 == 0 ? 2.0f : 1.0f, i % 11 == 0 ? 2.0f : 1.0f); }
        for (int y = -9; y <= 9; ++y) for (int x = -9; x <= 9; ++x) if (x * x + y * y < 84) p (fade ((x * 3 + y * 5 + 200) % 13 < 5 ? 0xff5fa56b : x + y > 6 ? 0xff27507e : 0xff3f7fc0), 20.0f + x, 12.0f + y, 1, 1);
        for (int y = -8; y <= 8; ++y) for (int x = -8; x <= 8; ++x) if (x * x + y * y < 66) p (fade ((y + 20) % 5 < 2 ? 0xffc98f5a : 0xffe3b981), 388.0f + x, 14.0f + y, 1, 1); for (int i = -15; i <= 15; ++i) p (fade (0xffd9c7a5), 388.0f + i, 14.0f - i * 0.3f, 1, 1);
    }
}

void ObliquePicture::person (pix::Graphics& g, const Person& r, float glow)
{
    struct Look { pix::uint32 hair, top, shade, leg; }; static constexpr Look looks[4] = { { 0xffc9c6c0, C::mustard, 0xffb5852a, 0xff4f5a63 }, { 0xff6b4327, C::teal, 0xff2f6a67, 0xff7a6a52 }, { 0xff221b20, C::red, 0xffa83d2c, C::red }, { 0xffe9e6dd, 0xff2f4a68, 0xff223850, 0xff3b3f45 } }; const auto& c = looks[r.id];
    auto p = [&g] (pix::uint32 col, float x, float y, float w, float h2) { px (g, col, x, y, w, h2); }; const float tt = (float) t; const bool walk = r.act == aWalk && running, argue = r.act == aArgue && running, own = r.at == kCast[r.id].room && (r.act == aPlay || r.act == aSulk), sofa = r.act == aSit, piano = own && r.id == Hilda, right = r.dir > 0;
    float x = at[r.id].x, y = at[r.id].y - up (r.id); if (argue) { y -= std::abs (std::sin (tt * 10 + r.id)) * 3; x += std::sin (tt * 21 + r.id); }
    const float W = r.id == Wilf ? 12.0f : 10.0f, X = std::round (x) - W / 2, st = walk ? (float) ((int) (tt * 5) % 2) : 0.0f, F = std::round (y), Y = F + (sofa ? -3.0f : piano ? 4.0f : 0.0f) + (own && running ? std::round (glow) : 0.0f);
    if (sofa || piano) { p (c.leg, X, Y - 10, W + (right ? 3.0f : 0.0f), 4); if (! right) p (c.leg, X - 3, Y - 10, 4, 4); p (c.leg, right ? X + W : X - 3, Y - 8, 3, F - Y + 7); p (C::dark, right ? X + W : X - 5, F - 2, 5, 2); }
    else { p (c.leg, X + 1 - st, Y - 12, 4, 10 + F - Y); p (c.leg, X + W - 5 + st, Y - 12, 4, 10 + F - Y); p (r.id == Wilf ? 0xffd9b23c : C::dark, X + (right ? 1 : 0) - st, F - (r.id == Wilf ? 5 : 2), 5, r.id == Wilf ? 5.0f : 2.0f); p (r.id == Wilf ? 0xffd9b23c : C::dark, X + W - 5 + st, F - (r.id == Wilf ? 5 : 2), 5, r.id == Wilf ? 5.0f : 2.0f); }
    p (c.top, X, Y - 22, W, 12); p (c.shade, right ? X : X + W - 3, Y - 22, 3, 12); if (r.id == Nell) { p (C::w, X, Y - 22, W, 4); p (c.top, X + 2, Y - 22, 2, 4); p (c.top, X + W - 4, Y - 22, 2, 4); } if (r.id == Wilf) for (int i = 0; i < 3; ++i) p (0xff3f5f82, X + 1, Y - 20 + i * 3, W - 2, 1); if (r.id == Hilda) { p (C::w, X + W / 2 - 1, Y - 22, 2, 5); }
    auto arm = [&] (float ax, float ay) { p (r.id == Nell ? (pix::uint32) C::w : c.top, ax, ay, 3, 5); p (C::skin, ax, ay + 5, 3, 3); };
    if (argue) { const bool u = std::sin (tt * 13 + r.id * 2) > 0; p (c.top, right ? X + W : X - 6, Y - (u ? 25.0f : 19.0f), 6, 3); p (C::skin, right ? X + W + 6 : X - 8, Y - (u ? 26.0f : 19.0f), 3, 4); arm (right ? X - 2 : X + W - 1, Y - (u ? 20.0f : 25.0f)); }
    else if (r.act == aDraw)
    {   // holding it up to the light
        const float ax = right ? X + W : X - 5; p (c.top, ax, Y - 22, 5, 3); p (C::skin, right ? ax + 5 : ax - 2, Y - 24, 3, 3); p (C::k, right ? ax + 5 : ax - 6, Y - 33, 8, 10); p (C::w, right ? ax + 6 : ax - 5, Y - 32, 6, 8); p (C::steelD, right ? ax + 7 : ax - 4, Y - 30, 4, 1); p (C::steelD, right ? ax + 7 : ax - 4, Y - 28, 3, 1); arm (right ? X - 2 : X + W - 1, Y - 20);
    }
    else if (own) { const float q = running && h->sounding (r.id) ? std::round (glow * 2) : 0.0f; p (r.id == Nell ? (pix::uint32) C::w : c.top, right ? X + W - 1 : X - 5, Y - 20, 6, 3); p (C::skin, right ? X + W + 5 : X - 7, Y - 20 + q, 3, 3); p (r.id == Nell ? (pix::uint32) C::w : c.shade, right ? X + W - 3 : X - 3, Y - 17, 6, 3); p (C::skin, right ? X + W + 3 : X - 5, Y - 16 - q, 3, 3); }
    else if (r.held >= 0 && walk) { arm (X - 2, Y - 21 + st); p (c.top, right ? X + W - 1 : X - 4, Y - 20, 5, 3); little (g, right ? X + W + 2 : X - 10, Y - 27); p (C::skin, right ? X + W + 3 : X - 4, Y - 20, 3, 3); }
    else if (r.act == aTidy) { arm (X + W - 1, Y - 20); p (c.top, X - 4, Y - 18, 5, 3); p (C::skin, X - 5, Y - 15, 3, 3); for (int i = 0; i < 4; ++i) p (C::w, X - 11.0f + i * 2, Y - 13 - (i % 2), 1, 4); p (C::w, X - 12, Y - 12, 9, 1); }
    else { arm (X - 2, Y - 21 + st); arm (X + W - 1, Y - 21 + (walk ? 1 - st : 0)); if (r.act == aKitchen) { p (C::cream, right ? X + W + 1 : X - 4, Y - 16, 4, 4); if (running) p (0x60ffffff, (right ? X + W + 2 : X - 3) + std::sin (tt * 3), Y - 21, 1, 3); } }
    const float H = std::round (x) - 4, hy = Y - 31; p (C::skin, H, hy, 8, 9); p (C::skin, right ? H + 8 : H - 1, hy + 4, 1, 2); p (C::k, right ? H + 4 : H + 3, hy + 3, 1, 2); p (C::k, right ? H + 7 : H, hy + 3, 1, 2); if (argue) p (0xff5e1010, right ? H + 4 : H + 1, hy + 6, 3, 2);
    if (r.id == Hilda) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, right ? H - 1 : H + 5, hy, 4, 9); p (C::dark, right ? H + 3 : H, hy + 2, 5, 1); p (C::dark, right ? H + 3 : H + 2, hy + 3, 1, 2); }
    if (r.id == Aidan) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, right ? H - 2 : H + 6, hy, 4, 12); p (c.hair, H + (right ? 3 : 0), hy + 6, 5, 4); if (argue) p (0xff5e1010, right ? H + 5 : H + 1, hy + 7, 2, 1); }
    if (r.id == Nell) { p (c.hair, H - 1, hy - 3, 10, 5); p (c.hair, right ? H - 2 : H + 6, hy - 1, 4, 7); for (int i = 0; i < 4; ++i) p (c.hair, H - 1 + i * 3, hy - 4 + (i % 2), 2, 2); p (C::mustard, right ? H : H + 7, hy + 6, 1, 2); }
    if (r.id == Wilf) { p (c.hair, H, hy + 6, 8, 5); p (c.hair, right ? H - 1 : H + 7, hy + 2, 2, 6); p (0xff2b3640, H - 1, hy - 3, 10, 4); p (0xff3b4a57, H - 1, hy, 10, 2); if (argue) p (0xff5e1010, right ? H + 4 : H + 1, hy + 7, 3, 2); }
}

/** The card, as it's turned over. It comes up out of the hand of whoever drew it, turns round, stays long enough to be read with a line back to them,
    and goes back to where it came from. One you've drawn comes up from the bottom of the picture, and one you've given goes to whoever got it. */
mp::Card ObliquePicture::card() const
{
    mp::Card c; auto ease = [] (float u) { u = std::clamp (u, 0.0f, 1.0f); return u * u * (3 - 2 * u); }; auto handOf = [this] (int i, float& x, float& y) { x = at[i].x + (h->p[i].dir > 0 ? 9.0f : -9.0f); y = at[i].y - up (i) - 28; }; if (const float s = (float) (t - gaveAt); s < 0.9f && h->gave >= 0)
    {   // on its way to somebody
        const float u = ease (s / 0.8f); float x, y; handOf (h->gaveTo, x, y); c.on = true; c.text = kCard[h->gave].text; c.head = pix::String ("For ") + kCast[h->gaveTo].name; c.x = c.fx = 205 + (x - 205) * u; c.y = c.fy = 200 + (y - 200) * u - 26 * std::sin (u * 3.1416f); c.size = 0.5f - 0.42f * u; return c;
    }
    const float s = (float) (t - cardAt); if (h->shown < 0 || s > 7.2f || (h->shownBy > 3 && h->dealt < 0)) return c; const bool you = h->shownBy > 3; float fx = 205, fy = 240; if (! you) handOf (h->shownBy, fx, fy); const int fl = you ? 1 : h->p[h->shownBy].f; const float tx = you ? 205.0f : std::clamp (fx + (fx < 205 ? 40.0f : -20.0f), 104.0f, 306.0f), ty = you ? 122.0f : fl == 1 ? 68.0f : fl == 0 ? 126.0f : 150.0f;
    const float out = ease ((s - 0.25f) / 0.75f), back = ease ((s - 6.3f) / 0.8f), u = out * (1 - back); c.on = true; c.text = kCard[h->shown].text; c.head = you ? pix::String ("You've drawn") : pix::String (kCast[h->shownBy].name) + (kCard[h->shown].everyone ? " has drawn, for everyone" : " has drawn"); c.fx = fx; c.fy = fy; c.x = fx + (tx - fx) * u; c.y = fy + (ty - fy) * u - 14 * std::sin (out * 3.1416f) * (1 - back); c.size = 0.08f + 0.92f * u; c.turn = -std::cos (ease ((s - 0.35f) / 0.75f) * 3.1416f); return c;
}

/** Dinah, in all his moods. */
void ObliquePicture::puss (pix::Graphics& g)
{
    const auto& d = h->cat; const float tt = (float) t; const bool go = d.act == aWalk && running, stroll = d.act == cStroll && running, u = d.dir > 0; const float X = std::round (at[4].x), Y = std::round (at[4].y - perched()); constexpr pix::uint32 fur = C::ginger, dark = C::gingerD, bib = C::w;
    auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    auto q = [&] (pix::uint32 c, float a, float b, float w, float h2) { p (c, u ? X + a : X - a - w, Y + b, w, h2); };      // a runs from tail to nose, whichever way he faces
    auto head = [&] (float a, float b, bool shut) { q (fur, a, b, 8, 6); q (fur, a, b - 2, 2, 2); q (fur, a + 6, b - 2, 2, 2); q (0xfff0b7a0, a + 1, b - 1, 1, 1); q (dark, a + 3, b, 2, 2); q (bib, a + 4, b + 4, 4, 2); if (shut) { q (C::k, a + 3, b + 3, 1, 1); q (C::k, a + 6, b + 3, 1, 1); } else { q (0xffd8f07a, a + 3, b + 2, 1, 2); q (0xffd8f07a, a + 6, b + 2, 1, 2); } q (0xffd97a6a, a + 7, b + 3, 1, 1); };
    auto notes = [&] (int many) { for (int i = 0; i < many; ++i) { const float z = std::fmod (tt * 0.5f + (float) i / (float) many, 1.0f), a = X + 10 * std::sin (tt * 1.3f + i * 2) + 6, b = Y - 12 - z * 22; p (C::glow, a, b, 2, 2); p (C::glow, a + 1, b - 4, 1, 4); p (C::glow, a + 2, b - 4, 1, 1); } };
    if (d.act == cHide) { const float b = std::fmod (tt, 3.1f) < 0.15f ? 0.0f : 2.0f; p (0xffd8f07a, X - 3, Y - 6, 2, b); p (0xffd8f07a, X + 2, Y - 6, 2, b); q (fur, -12, -3 - (float) ((int) (tt * 5) % 2), 4, 2); return; }
    if (d.act == cSleep || (d.act == cPerch && ! h->inSpace() && h->bar() - d.since > 2))
    {   // curled up, breathing
        const float b = std::round (0.5f + 0.5f * std::sin (tt * 1.5f)); q (fur, -8, -6 - b, 15, 6 + b); q (dark, -5, -6 - b, 2, 4); q (dark, 0, -6 - b, 2, 4); q (fur, -9, -3, 2, 3); head (3, -7, true); q (dark, -8, -1, 12, 1); if (d.act == cPerch) { const float s = 2 + 2 * std::sin (tt * 1.9f); q (fur, -10, -2, 2, 6 + s); q (dark, -10 + (s > 2 ? -1 : 0), 3 + s, 2, 2); }
        for (int i = 0; i < 2; ++i) { const float z = std::fmod (tt * 0.3f + i * 0.5f, 1.0f), x = X + (u ? 12 : -16) + z * 6, y = Y - 10 - z * 13, w = 2 + std::round (z * 2); p (0xb0ffffff, x, y, w + 1, 1); p (0xb0ffffff, x + w * 0.5f, y + w * 0.5f, 1, 1); p (0xb0ffffff, x, y + w, w + 1, 1); } if (d.act == cPerch && d.held && running) notes (2); return;
    }
    if (d.act == cPerch)
    {   // sitting on it like a loaf. In space he has his own helmet
        q (fur, -8, -7, 15, 7); q (dark, -5, -7, 2, 4); q (dark, 0, -7, 2, 4); q (bib, 4, -4, 4, 4); const float s = 3 * std::sin (tt * 2.1f); q (fur, -11, -4 + (adrift > 0.5f ? s : 0.0f), 4, 2); q (fur, -12, -2 + s * 0.5f, 2, 5); head (2, -13, std::fmod (tt, 4.0f) < 0.2f);
        if (adrift > 0.2f) { for (int a = 0; a < 44; ++a) { const float z = a * 0.1428f; p (0xc0dff4ff, X + (u ? 6.0f : -6.0f) + 8.5f * std::cos (z), Y - 10 + 8.0f * std::sin (z), 1, 1); } q (0xa0ffffff, 9, -15, 2, 2); q (C::steel, 1, -3, 10, 2); q (C::red, -1, -6, 3, 4); q (C::steelD, -10, -9, 4, 6); q (0xffff9a4a, -9, -3, 2, 2 + std::fmod (tt * 8, 3.0f)); } if (d.held && running) notes (adrift > 0.5f ? 5 : 2); return;
    }
    if (d.act == cSit || d.act == cStare || d.act == cMug || d.act == cEat || d.act == cGift || d.act == cBat)
    {
        const float s = 2 * std::sin (tt * (d.act == cMug ? 7.0f : 2.4f)); q (fur, -5, -8, 9, 8); q (fur, -3, -11, 7, 4); q (dark, -4, -7, 2, 4); q (dark, -1, -10, 2, 3); q (bib, 2, -8, 2, 6); q (fur, -9, -2, 5, 2); q (fur, -10, -4 + s * 0.5f, 2, 3); q (bib, 2, -1, 3, 1); head (0, -17, false);
        if (d.act == cStare) for (int i = 0; i < 3; ++i) p (0xffffffff, X + (u ? 16.0f : -18.0f) + i * 3, Y - 20, 1, 1); if (d.act == cBat) { const float b = running ? std::round (3 * std::sin (tt * 11)) : 0.0f; q (fur, 4, -15 + b, 7, 2); q (bib, 10, -16 + b, 2, 3); } if (d.act == cMug) { const float b = running ? std::round (1 + std::sin (tt * 6)) : 0.0f; q (fur, 4, -4, 4 + b, 2); q (bib, 7 + b, -4, 2, 2); }
        if (d.act == cEat) { q (C::w, 7, -12, 5, 6 - std::fmod (tt * 2, 4.0f)); } return;
    }
    if (d.act == cGift)
    {   // head down, eating from the head end, until there's only the middle left
        const float left = std::clamp ((float) (d.until * 16 - h->n) / std::max (1.0f, (float) (d.until - d.since) * 16), 0.0f, 1.0f), chew = running ? std::round (std::abs (std::sin (tt * 7)) * 2) : 0; q (fur, -9, -8, 11, 8); q (dark, -6, -8, 2, 4); q (dark, -2, -8, 2, 4); q (fur, -13, -3 + std::round (std::sin (tt * 3)), 5, 2); q (bib, 0, -4, 3, 4); fish (g, X + (u ? 8.0f : -8.0f), Y, u, left); head (0, -9 + chew, false); return;
    }
    // on the move
    const float gait = go || stroll ? (float) ((int) (tt * (d.legs > 0 || d.act == cZoom ? 16 : 6)) % 2) : 0.0f; if (d.legs > 0 && go) for (int i = 0; i < 4; ++i) q (0x90ffffff, -20.0f - (i * 7) % 11, -9.0f + i * 2, 8, 1);
    q (fur, -8, -9, 15, 5); q (dark, -5, -9, 2, 3); q (dark, 0, -9, 2, 3); q (fur, -7 + gait, -4, 2, 4); q (fur, -4 - gait, -4, 2, 4); q (fur, 2 + gait, -4, 2, 4); q (fur, 5 - gait, -4, 2, 4); q (bib, 5 - gait, -1, 2, 1); const float s = std::round (std::sin (tt * 4)); q (fur, -10, -13 + s, 2, 6 - s); q (dark, -10, -14 + s, 2, 2); head (5, -14, false);
    if (d.fish) { q (C::seaL, 11, -9, 3, 7); q (C::seaL, 10, -3, 5, 2); q (C::k, 12, -8, 1, 1); } if (stroll) notes (3);
}

/** A fish lying at x, with this much of it left. At 0 it's a skeleton. */
void ObliquePicture::fish (pix::Graphics& g, float x, float y, bool right, float left)
{
    auto q = [&] (pix::uint32 c, float a, float b, float w, float h2) { px (g, c, right ? x + a : x - a - w, y + b, w, h2); }; q (C::w, 1, -3, 12, 1); for (int i = 0; i < 5; ++i) q (C::w, 3.0f + i * 2, -5 + (i > 3 ? 1.0f : 0.0f), 1, i > 3 ? 3.0f : 5.0f); q (C::w, -2, -5, 4, 4); q (C::k, -1, -4, 1, 1); q (C::w, 13, -5, 1, 5); q (C::w, 14, -6, 1, 2); q (C::w, 14, -1, 1, 2);
    const float eaten = 14 * (1 - left); if (left > 0.02f) { const float a = -2 + eaten; q (C::seaL, a, -5, std::max (0.0f, 12 - a), 5); q (0xffa9cfd0, a, -2, std::max (0.0f, 12 - a), 2); if (left > 0.6f) q (C::seaL, 12, -6, 3, 7); if (eaten < 3) q (C::k, 0, -4, 1, 1); }
}
void ObliquePicture::picture()
{
    pix::Graphics g (lo); auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const float tt = (float) t; const auto& R = h->p; sky (g);
    for (size_t i = 0; i < bg.d.size(); i += 4) if (bg.d[i + 3]) for (int k = 0; k < 4; ++k) lo.d[i + (size_t) k] = bg.d[i + (size_t) k];
    // the wide window, and the same sea going up and down in it
    g.saveState(); g.reduceClipRegion (287, 109, 94, 30);
    if (adrift < 0.99f) { static constexpr pix::uint32 far[4] = { 0xff8ea2ab, 0xffa9b3b2, 0xffc9c5b5, 0xffe3cfae }; for (int i = 0; i < 4; ++i) p (far[i], 287, 109.0f + i * 4, 94, 4); p (C::w, 366, 116, 2, 8); p (C::red, 366, 118, 2, 2); if (lamp > 0.05f) { p (C::glow, 365, 114, 4, 2); g.setColour (pix::Colour (C::glow).withAlpha (0.5f * lamp)); g.fillRect (287, 114, 94, 2); } p (C::sea, 287, 124, 94, 15); for (int i = 0; i < 16; ++i) { const float x = std::fmod (i * 37.0f + tt * (3 + i % 3), 100.0f), y = 125.0f + (i * 5) % 14; p (i % 3 ? C::seaL : C::foam, 285 + x, y + std::sin (tt * 1.1f + i), 6.0f + i % 4, 1); } }
    if (adrift > 0.01f) { auto fade = [this] (pix::uint32 c) { return pix::Colour (c).withAlpha (adrift).getARGB(); }; p (fade (0xff070816), 287, 109, 94, 30); for (int i = 0; i < 26; ++i) p (fade (i % 4 ? 0xffb9c2e8 : 0xffffffff), 287 + std::fmod (i * 29.7f + tt * 3, 94.0f), 109.0f + (i * 17) % 30, 1, 1); for (int y = -13; y <= 0; ++y) { const float w = std::sqrt (std::max (0.0f, 169.0f - y * y)) * 1.8f; p (fade (y < -11 ? 0xff9fd0ff : 0xff3f7fc0), 334 - w, 143.0f + y, w * 2, 1); if (y > -8) p (fade (0xff5fa56b), 322 + y, 143.0f + y, 14, 1); } }
    g.restoreState(); for (float x : { 316.0f, 349.0f }) p (C::w, x, 107, 2, 34);
    if (adrift > 0.01f) for (auto& q : kPane) for (int k = 0; k < 4; ++k) { const float x = q[0] + (k % 2 ? 12.0f : 1.0f), y = q[1] + (k / 2 ? 11.0f : 1.0f); g.setColour (pix::Colour (0xff0b0d20).withAlpha (adrift)); g.fillRect ((int) x, (int) y, 9, k / 2 ? 10 : 9); for (int i = 0; i < 3; ++i) p (pix::Colour (0xffd5dcff).withAlpha (adrift).getARGB(), x + 1 + (i * 5 + k * 3) % 7, y + 1 + (i * 3 + k * 2) % 7, 1, 1); }
    // tape machines, and the tape between them
    const bool turning = running && h->sounding (Aidan), caught = h->bar() < h->tangled; for (float cx : { 242.5f, 256.5f, 338.5f, 352.5f }) { for (int a = 0; a < 26; ++a) { const float z = a * 0.2417f; p (C::dark, cx + 5 * std::cos (z), 70 + 5 * std::sin (z), 1, 1); p (C::tape, cx + 3.4f * std::cos (z), 70 + 3.4f * std::sin (z), 1, 1); } const float s = turning ? tt * 1.5f : 0.4f; for (int a = 0; a < 3; ++a) p (C::w, cx + 2 * std::cos (s + a * 2.09f), 70 + 2 * std::sin (s + a * 2.09f), 1, 1); }
    for (int i = 0; i < 70; ++i) { const float x = 263.0f + i, half = i < 34 ? i / 34.0f : (i - 34) / 36.0f, sag = 4 * half * (1 - half) * (caught && i < 34 ? 12 + 3 * std::sin (tt * 9) : 3.5f), y = (i < 34 ? 74 - 15 * half : 59 + 15 * half) + sag; p (C::tape, x, y, 1, 1); if (turning && (i + (int) (tt * 9)) % 12 == 0) p (0xffa8765a, x, y, 1, 1); } p (C::steel, 295, 57, 3, 3);
    // glasses with something in them, tubes that swing, lights on the modules
    for (int i = 0; i < 5; ++i) { const float x = 131.0f + i * 2.2f, z = 4.0f + (i * 3) % 5; p (0xb0e6f4f2, x, 143 - z, 2, z); p (0xc05fa9b0, x, 143 - z * 0.5f, 2, z * 0.5f); } if (beat[Nell] > 0.02f) { for (int i = 0; i < 7; ++i) p (0xffffffff, 148.0f + i * 4 + std::round (beat[Nell] * 1.6f * std::sin (tt * 7 + i)), 109, 1, 26.0f - i * 2.6f); }
    for (int r = 0; r < 4; ++r) for (int c = 0; c < 5; ++c) { const bool on = h->sounding (Wilf) && running && std::sin (tt * (0.6f + 0.23f * ((r * 5 + c) % 7)) + r * 2 + c) > 0.2f; p (on ? ((r + c) % 2 ? C::red : 0xff9dff8a) : 0xff43303a, 351.0f + c * 8, 186.0f + r * 13, 1, 1); }
    static constexpr float wire[6][4] = { { 349, 179, 366, 206 }, { 358, 192, 381, 181 }, { 374, 205, 350, 220 }, { 366, 180, 349, 194 }, { 382, 194, 365, 219 }, { 357, 206, 374, 219 } }; static constexpr pix::uint32 lead[6] = { C::red, C::mustard, 0xff5fc0a8, 0xffe8e2d2, 0xff6f9fe0, C::red }; for (int i = 0; i < 6; ++i) for (int a = 0; a <= 26; ++a) { const float s = a / 26.0f; p (lead[i], wire[i][0] + (wire[i][2] - wire[i][0]) * s, wire[i][1] + (wire[i][3] - wire[i][1]) * s + 4 * s * (1 - s) * (7 + 0.8f * std::sin (tt * 0.9f + i)), 1, 1); }
    { const float e = std::round (beat[Wilf] * 2 + (h->sounding (Wilf) && running ? 0.6f + 0.6f * std::sin (tt * 1.7f) : 0.0f)); p (C::steelD, 246 - e, 213 - e, 6 + e * 2, 6 + e * 2); p (C::steel, 248, 215, 2, 2); p (C::steelD, 246, 193, 6, 6); }
    // the deck, the mugs, smoke
    p (C::k, 240, 146, 9, 4); p (C::w, 241, 146, 7, 3); p (0xffd6d2c4, 241, 148, 7, 1); if (h->shown >= 0) { p (C::w, 250, 148, 5, 2); }
    if (h->thrown != lastMugs) { lastMugs = h->thrown; mugAt = t; } { const float s = (float) (t - mugAt); if (s < 0.45f) p (C::cream, 141 + s * 12, 203 + s * s * 118, 4, 4); else if (s < 9) for (int i = 0; i < 5; ++i) p (i % 2 ? C::cream : 0xffcfc6b0, 143.0f + (i * 7) % 13, 228.0f + i % 2, 2, 1); if (s > 9 || s < 0) p (C::cream, 138, 204, 4, 4); } p (C::red, 118, 204, 4, 4); p (0xff6f9fe0, 126, 204, 4, 4);
    if (adrift < 0.5f) for (int i = 0; i < 4; ++i) { const float q = std::fmod (tt * 0.2f + i * 0.25f, 1.0f); p (0x50e8e4da, 287 + std::sin (tt + i) * 2 + q * 16, 2 - 6 * q, 3 + q * 5, 3); }

    auto wash = [&] (int room, pix::Colour c) { g.setColour (c); g.fillRect (kRoom[room].side ? 228 : 22, kFloorY[kRoom[room].floor] - 62, 160, 62); }; const bool dark = h->bar() < h->dark; const pix::Colour gloom (0xff0c1524);
    for (int room = 0; room < kRooms; ++room)
    {
        bool here = false; for (auto& q : R) here |= q.at == room; int who = -1; for (int i = 0; i < 4; ++i) if (kCast[i].room == room) who = i; const float night = dark ? 0.34f : 0.0f;
        if (who < 0) { wash (room, gloom.withAlpha ((here ? 0.0f : 0.26f) + night)); continue; } if (h->mad (who)) { wash (room, std::sin (tt * 8) > 0 ? pix::Colour (0x50ff4a28) : pix::Colour (0x28fff0a0)); continue; }
        wash (room, gloom.withAlpha ((h->sounding (who) ? here ? 0.0f : 0.2f : here ? 0.16f : 0.44f) + night)); if (h->sounding (who) && running) wash (room, pix::Colour (0xfffff0c8).withAlpha (0.13f * beat[who]));
    }
    if (dark) for (auto& q : kLamp) for (int i = 6; i > 0; --i) { g.setColour (pix::Colour (C::glow).withAlpha (0.05f)); g.fillEllipse (q[0] - i * 4.0f, q[1] - i * 3.4f, i * 8.0f, i * 6.8f); }
    if (lamp > 0.02f && adrift < 0.5f) for (float y : { 46.0f, 112.0f }) { g.setColour (pix::Colour (C::glow).withAlpha (0.35f * lamp)); g.fillRect (31, (int) y + 1, 20, 20); }
    for (auto& r : R) if (h->mad (r.id)) for (int i = 0; i < 10; ++i) { const float q = std::fmod (tt * 1.1f + i * 0.37f, 1.0f), cx = (float) kCast[r.id].homeX, cy = (float) kFloorY[kRoom[kCast[r.id].room].floor]; p (C::tape, cx - 24 + (i * 17) % 50 + std::sin (tt * 5 + i) * 3, cy - 22 - q * 34, 5, 1); p (C::tape, cx - 21 + (i * 17) % 50 + std::sin (tt * 5 + i) * 3, cy - 21 - q * 34, 1, 3); }
    // an empty place whose loop is still going round
    for (int i = 0; i < 4; ++i) if (R[i].alone && h->sounding (i) && running) for (int a = 0; a < 3; ++a) { const float z = std::fmod (tt * 0.35f + a * 0.333f, 1.0f); p (pix::Colour (0xffffffff).withAlpha (0.55f * (1 - z)).getARGB(), kCast[i].homeX - 6.0f + 4 * std::sin (z * 6 + a), kFloorY[kRoom[kCast[i].room].floor] - 26 - z * 20, 2, 2); }
    for (auto& q : h->bones) if (q.room >= 0) fish (g, q.x - 6, (float) kFloorY[kRoom[q.room].floor], true, 0);
    for (auto& r : R) { person (g, r, beat[r.id]); if (r.card >= 0 && r.act == aPlay && r.at == kCast[r.id].room) { const float x = kCast[r.id].homeX - 26.0f, y = (float) kFloorY[kRoom[r.at].floor]; p (C::woodD, x + 3, y - 14, 2, 14); p (C::woodD, x, y - 1, 8, 1); little (g, x, y - 24); } }
    if (h->cat.act == cHide) p (C::woodL, 112, 208, 34, 3); puss (g);
}

void ObliquePicture::frame (double ms)
{
    const double dt = pass (ms); auto follow = [&] (At& a, const Body& b) { const float X = b.drawX(), Y = b.drawY(); if (a.x < -20 || a.x == -1 || std::abs (X - a.x) > 60 || std::abs (Y - a.y) > 40) { a = { X, Y }; return; } const float q = 1 - std::exp (-(float) dt * 8); a.x += (X - a.x) * q; a.y += (Y - a.y) * q; };
    for (int i = 0; i < 4; ++i) { follow (at[i], h->p[i]); beat[i] = std::max (beat[i] * std::exp (-(float) dt * 2.2f), takeGlow (i)); } follow (at[4], h->cat); takeGlow (4);
    if (h->shownAt != sawCard) { if (sawCard > -999 || h->n - h->shownAt < 24) { cardAt = t; if (h->n - h->shownAt > 60 || h->n < h->shownAt) cardAt = -99; } sawCard = h->shownAt; } if (h->given != sawGiven) { if (h->given == sawGiven + 1) gaveAt = t; sawGiven = h->given; }
    const float to = h->inSpace() ? 1.0f : 0.0f; adrift += (to - adrift) * (1 - std::exp (-(float) dt * 0.9f)); if (std::abs (to - adrift) < 0.004f) adrift = to; lamp += ((h->lamp() && running ? 1.0f : 0.0f) - lamp) * (1 - std::exp (-(float) dt * 5));
    if (h->cat.act == cGift && h->bar() - h->cat.since < 1) meowed = 1; meowed = std::max (0.0f, meowed - (float) dt * 0.6f); picture();
}

pix::String ObliquePicture::status (int i) const
{
    const auto& r = h->p[i]; const int b = h->bar(), left = r.follow - b; const pix::String host (kCast[r.host].name), on = r.alone && h->sounding (i) ? ". The loop runs on" : "";
    switch (r.act)
    {
        case aArgue: { int o = -1; for (auto& w : h->row) if (w.on) o = w.a == i ? w.b : w.b == i ? w.a : o; return pix::String ("Arguing with ") + (o < 0 ? "someone" : kCast[o].name); }
        case aSulk: return "Sulking, on one loop"; case aReady: return "Sitting down again"; case aSit: return pix::String ("Looking at the sea") + on; case aKitchen: return pix::String ("In the kitchen") + on; case aVisit: return "In with " + host; case aDraw: return "Turning over a card"; case aTidy: return "Clearing up after the cat";
        case aWalk: return (r.then == aReady ? pix::String (r.held >= 0 ? "Taking the card back to work" : "On the way back") : r.then == aVisit ? "Off to see " + host : r.then == aDraw ? pix::String ("Off to the cards") : r.then == aTidy ? pix::String ("Off to see to the fish bones") : r.then == aSit ? pix::String ("Off to the sea room") : pix::String ("Off to the kitchen"));
        default: break;
    }
    if (r.follow && left > 0) return "Doing as asked, " + pix::String (left) + (left == 1 ? " bar left" : " bars left"); if (r.card >= 0) return kCard[r.card].doing; if (h->cat.act == cPerch && h->cat.perch == i) return "Playing round the cat"; const int l = r.loop.n; return l == 0 ? pix::String ("Listening") : r.bored > 0.75f ? pix::String ("Getting restless") : l == 1 ? pix::String ("Running one loop") : "Running " + pix::String (l) + " loops";
}
/** Each loop on a line of its own, with its own place marked, because they're all different lengths. */
mp::Strip ObliquePicture::strip (int i) const
{
    mp::Strip s; const auto& l = h->p[i].loop; const bool on = h->sounding (i); for (int k = 0; k < l.n; ++k)
    {
        const auto& w = l.s[k]; const float y = l.n > 1 ? 1 - (float) k / (float) (l.n - 1) : 0.5f, per = 1.0f / (float) w.period; const int now = ((h->n - 2 - w.phase) % w.period + w.period) % w.period;
        for (int j = 0; j < w.n; ++j) { const float a = (float) w.t[j].at * per, b = std::clamp (w.t[j].len * per, 0.02f, 1 - a); s.marks.push_back ({ a, b, y, k % 3, on && running && now >= w.t[j].at && (float) now < (float) w.t[j].at + w.t[j].len }); } if (on) s.marks.push_back ({ (float) now * per, 0, y, 3, true });
    }
    return s;
}
} // namespace oblique

std::unique_ptr<mp::Picture> mp::obliquePicture() { return std::make_unique<oblique::ObliquePicture>(); }
