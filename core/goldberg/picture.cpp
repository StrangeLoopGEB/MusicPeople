// The Goldberg house as a picture: the pixel house, everyone in it, and what they say.
#include "../info.h"
#include "../picture.h"
#include "house.h"

namespace goldberg
{
namespace ui
{
static pix::String noteName (int pc) { static const char* const n[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B" }; return n[((pc % 12) + 12) % 12]; }
static pix::String keyName (int k) { return noteName (k % 12) + (k >= 12 ? " minor" : " major"); }
static pix::String diaryText (const Diary& d)
{
    const pix::String a (kCast[pix::jlimit (0, 3, d.a)].name), b (kCast[pix::jlimit (0, 3, d.b)].name), kit (kCast[pix::jlimit (0, 3, d.a)].kit), kitB (kCast[pix::jlimit (0, 3, d.b)].kit);
    switch (d.line)
    {
        case dUp: return d.a ? "The candles are lit, and everyone is ready" : "The candles are lit. Viola and cello first"; case dSoup: return a + " is after the gingerbread"; case dCoffee: return a + " has sat down to coffee"; case dFiddle: return a + " is trying " + kitB;
        case dDropIn: return a + " has called on " + b; case dOffToSee: return a + " is off to see " + b; case dBored: return a + " is tired of " + kit; case dRow: return a + " and " + b + " are having a row!";
        case dMadeUp: return a + " and " + b + " have made up"; case dStormed: return a + " stormed off. Both are sulking"; case dSulkOver: return a + " has stopped sulking"; case dBack: return a + " has picked up " + kit;
        case dCanon: return d.a < kSet[mGround].count ? "They begin canon " + pix::String (d.a + 1) : "They begin: " + pix::String::fromUTF8 (kCanon[pix::jlimit (0, kCanons - 1, d.a)].label); case dBowing: return a + " has taken up " + b + "'s bowing"; case dMoves: return "Two agreed: they move to " + keyName (d.a); case dYes: return a + " says yes, for about " + pix::String (d.b) + " bars";
        case dSwap: return a + " and " + b + " have swapped parts"; case dCover: return a + " is covering for " + b; case dTop: return "Again, from the top"; case dFavourite: return "It's a favourite of " + a + "'s";
        case dToKeys: return a + " fancies the harpsichord"; case dKeys: return a + " is at the harpsichord"; case dHowl: return "Wurst is singing along with " + a; case dWig: return "Wurst has stolen " + a + "'s wig!"; case dWigBack: return a + " has the wig back, a bit chewed"; case dSausage: return "Wurst has made off with the sausages"; case dFeast: { static const char* const in[kRooms] = { "Lotte's room", "Anton's room", "Greta's room", "the coffee room", "the kitchen", "Otto's room" }; return pix::String ("Wurst is eating sausages in ") + in[std::clamp (d.a, 0, kRooms - 1)]; } case dHang: return a + " has hung up some fresh sausages";
        case dPaws: return "Wurst is at the harpsichord"; case dGenius: return "Wurst is playing the canon. Properly."; case dShoo: return a + " has turned Wurst off the stool"; case dTail: return "Wurst is after his own tail"; case dNap: return "Wurst is asleep by the fire";
        default: return {};
    }
}
static pix::String sayText (int say, int pick)
{
    static const std::array<std::vector<const char*>, kSays> w = { { {}, { "Very well", "Gladly", "Ach, why not", "As you wish" }, { "Nein", "It isn't written so", "I prefer mine", "Not this evening" }, { "In a moment", "After the repeat", "Patience" },
        { "I have lost count", "Round and round...", "My candle is low", "My fingers need a rest" }, { "Someone must keep it going" }, { "Is there any left?", "Black as the Devil", "Have you read this?" }, { "Any gingerbread?", "Smells good", "Who ate the sausage?" },
        { "You are FLAT!", "That is NOT the canon!", "You came in EARLY!", "A goat bows better!", "Upside DOWN, I said!", "Himmel!" }, { "Forgive me", "You had a point", "Peace, then?" }, { "Hmpf", "One note a beat. No more." }, { "Enough of that", "Back to my own way" },
        { "Which one is this?", "Play that again", "I heard you upstairs" }, { "Oh, I like that", "Show me that bow" }, { "Not NOW!" }, { "They said WHAT?" }, { "Stay out of it!" }, { "Who's with me?", "Surely you agree?", "What do you all say?" }, { "I agree", "Yes, let's", "If you insist" },
        { "No bow, no tuning. Bliss.", "Now, all ten fingers", "It never goes flat" }, { "He's sharper than you are", "Everyone's a critic", "Wurst! Not in the canon!" }, { "My WIG!", "Wurst! Bring that back!" }, { "Off the stool, Wurst!", "Down, sir!" }, { "Did he just...?", "That was the CANON!", "Bar for bar!" }, { "My sausages!", "Stop that dog!" }, { "It's wet", "Covered in hairs", "Thank you, Wurst. I think." }, { "The stool's taken" }, { "And these are NOT for the dog", "Higher, this time", "That should last a day or two", "Wurst! Don't even look" } } };
    const auto& v = w[(size_t) pix::jlimit (0, (int) kSays - 1, say)]; return v.empty() ? pix::String() : pix::String (v[(size_t) pick % v.size()]);
}
static pix::String roleText (const House& h, int who)
{
    const auto& c = h.music(); const auto& p = h.part[who]; if (p.line[0] < 0) return "Listening"; const auto& l = c.line[p.line[0]];
    if (h.stage) return "Turning the page"; if (h.ct < l.n[0].on) return "Counting the bars";
    { const int at = h.where(); const Note *e = l.n + l.count, *q = std::lower_bound (l.n, e, at, [] (const Note& a, int t) { return a.on < t; }); if (q != l.n && q != e && q[-1].on + q[-1].len + c.bar < at && q->on > at + c.beat) return "Counting the bars"; }
    if (! p.own) { for (int i = 0; i < kPeople; ++i) if (i != who && h.sounding (i) && h.part[i].own && (h.part[i].line[0] == p.line[0] || h.part[i].line[1] == p.line[0])) return pix::String ("Doubles ") + kCast[i].name; return "Fills in"; }
    static const char* const t[] = { "Plays the ground", "The ground, upside down", "The ground, backwards", "The ground, backwards, upside down", "Leads", "Follows, upside down", "Follows, note for note", "Follows, upside down, half speed", "Follows at quarter speed", "The slow tune", "The slow tune, upside down", "", "Plays the bass", "Has the King's theme", "The same line, backwards", "Follows, with words of their own", "Follows, at another pitch" };
    return pix::String (t[l.role]) + (p.line[1] >= 0 ? ", and one more" : "");
}
}


class GoldbergPicture : public mp::Picture
{
public:
    GoldbergPicture();
    void* house() override { return h.get(); } int bytes() const override { return (int) sizeof (House); } void frame (double ms) override;
    int figures() const override { return 5; }
    mp::Figure figure (int i) const override
    {
        mp::Figure f; f.x = at[i].x; f.y = at[i].y; f.here = true; if (i < 4) { const auto& r = h->p[i]; f.head = 37; f.talks = r.say != sNone && h->n <= r.sayUntil; f.mad = h->mad (i); f.say = ui::sayText (r.say, r.sayPick); }
        else { f.kind = 3; f.head = 18; f.talks = running && h->dog.act == aHowl && h->n % 24 >= 8 && h->n % 24 < 23; f.say = "Arooooo!"; } return f;
    }
    int bar() const override { return h->bar() + 1; } int step() const override { return h->n; } pix::String key() const override { return ui::keyName (h->sounds()); } pix::String title() const override { return pix::String (h->music().label) + ": " + h->music().title; }
    pix::String status (int i) const override; pix::String plays (int i) const override { return h->keys (i) ? "Harpsichord" : kCast[i].ins; }
    mp::Mood mood (int i) const override { return { h->p[i].bored, h->p[i].cross, h->sounding (i), h->mad (i) }; } float bond (int i, int j) const override { return h->mem.bond[i][j]; }
    mp::Strip strip (int i) const override;
    int diaryCount() const override { return h->nDiary; } int diaryBar (int i) const override { return h->diary[i].bar; } bool diaryLoud (int i) const override { return h->diary[i].line == dRow || h->diary[i].line == dStormed; } pix::String diary (int i) const override { return ui::diaryText (h->diary[i]); }
    int click (float x, float y) const override { return std::hypot (at[4].x - x, (at[4].y - 6 - y) * 1.4f) < 13 ? (int) qDog : -1; }
    pix::String aside() const override { const auto& c = h->music(); return pix::String (c.by) + ". Written in " + ui::keyName (c.tonic + (c.minor ? 12 : 0)) + "."; }
private:
    std::unique_ptr<House> h = std::make_unique<House>();
    void backdrop(); static void links (pix::Graphics&, float x, float y, int i); void person (pix::Graphics&, const Person&, float glow, bool busy); void instrument (pix::Graphics&, int who, float x, float y, bool right, bool plucked, bool playing); void hound (pix::Graphics&); void picture();
    At at[5]; float beat[4] = {}, bow[4] = {}, bowTo[4] = { 4, 4, 4, 4 };
};

// ---------------------------------------------------------------- colours of the picture
namespace C { enum : pix::uint32 { w = 0xfffff8ea, k = 0xff120a08, oak = 0xff5a3820, oakD = 0xff3b2314, oakL = 0xff7d5230, gold = 0xffd9a441, goldL = 0xfff6d57c, brass = 0xffb9862f, plaster = 0xffd8bd8a, plasterD = 0xffb99a66, stone = 0xffa99c88, stoneD = 0xff7f7363, skin = 0xfff0c19a, cream = 0xfff1e4c6, paper = 0xfffdf3d6, night = 0xff141a3c, wood = 0xffa8562a, woodD = 0xff6d3117, woodL = 0xffd08347, red = 0xff9c3a34, dark = 0xff2a1a14, iron = 0xff33302f, flame = 0xffffd769, flameO = 0xfff2872f, copper = 0xffc9703f, green = 0xff557a43, hair = 0xffefe9dc, hairD = 0xffcfc6b4, bow = 0xfff3e6c8 }; }
static void px (pix::Graphics& g, pix::uint32 c, float x, float y, float w, float h) { g.setColour (pix::Colour (c)); g.fillRect (pix::roundToInt (x), pix::roundToInt (y), pix::roundToInt (w), pix::roundToInt (h)); }
static constexpr float L0 = 22, R0 = 228;

GoldbergPicture::GoldbergPicture() { h->reset (1, Memory(), Rules()); backdrop(); }

void GoldbergPicture::backdrop()
{
    pix::Graphics g (bg); auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    // dusk over Leipzig
    static constexpr pix::uint32 sky[8] = { 0xff141a3c, 0xff1a2047, 0xff252a54, 0xff363562, 0xff51406b, 0xff744b6c, 0xff9c5b64, 0xffc4775c }; for (int y = 0; y < 246; ++y) p (sky[pix::jmin (7, y / 24)], 0, (float) y, 410, 1);
    for (int i = 0; i < 46; ++i) p (i % 5 ? 0xffa9a8d0 : C::w, (float) ((i * 97) % 410), (float) ((i * 53) % 70), 1, 1);
    for (int y = 0; y < 15; ++y) for (int x = 0; x < 15; ++x) if (std::hypot (x - 7, y - 7) < 7.4 && std::hypot (x - 3, y - 5) > 6.6) p (C::goldL, 386.0f + x, 6.0f + y, 1, 1);
    // the church, with its steep roof and tower
    { const pix::uint32 s = 0xff20203f, lit = 0xffe3a552; p (s, 330, 14, 12, 40); for (int i = 0; i < 9; ++i) p (s, 331.0f + i * 0.5f, 13.0f - i, 10.0f - i, 1); p (s, 335, 0, 2, 6); for (int i = 0; i < 14; ++i) p (s, 342, 20.0f + i, 8.0f + i * 1.6f, 1); p (lit, 335, 18, 2, 4); p (lit, 352, 31, 1, 2); }
    p (0xff27301c, 0, 226, 410, 20); p (0xff3d4a29, 0, 226, 410, 2); for (int i = 0; i < 42; ++i) p (i % 2 ? 0xff5b5348 : 0xff6b6255, (float) (i * 10), 238.0f + (i % 3), 8, 3);
    // roof: old tiles, two dormers, a chimney
    for (int y = 0; y < 30; ++y) { const float i = std::floor (15 + (30 - y) * 3.1f); p (y % 4 == 3 ? 0xff6e2d20 : 0xff9b4a30, i, 4.0f + y, 410 - 2 * i, 1); if (y % 4 == 1) for (float x = i + (y % 8 < 4 ? 2.0f : 5.0f); x < 408 - i; x += 6) p (0xff84402a, x, 4.0f + y, 1, 2); }
    for (float x : { 140.0f, 242.0f }) { for (int i = 0; i < 6; ++i) p (0xff6e2d20, x + 6 - i * 1.6f, 9.0f + i, 14 + i * 3.2f - 0.0f, 1); p (C::plaster, x, 15, 26, 18); p (C::oakD, x + 6, 18, 14, 15); p (0xfff0b95a, x + 7, 19, 12, 13); p (C::oakD, x + 12, 19, 2, 13); p (C::oakD, x + 7, 25, 12, 1); }
    p (0xff8d5a45, 92, 2, 13, 22); p (0xff5f3a2c, 90, 0, 17, 4); for (int y = 6; y < 22; y += 4) p (0xff744636, 92, (float) y, 13, 1);
    // plaster and corner stones
    p (C::plaster, 14, 34, 382, 200); p (C::plasterD, 14, 34, 382, 2); for (int y = 38, i = 0; y < 230; y += 9, ++i) for (float x : { 14.0f, 388.0f }) p (i % 2 ? C::stone : 0xffc4b69e, x, (float) y, 8, 8);
    // rooms: wall, a small printed pattern, a rail, panelling, boards
    auto room = [&] (float x, float y, pix::uint32 wall, pix::uint32 print, pix::uint32 panel, pix::uint32 edge, pix::uint32 boards)
    {
        p (wall, x, y, 160, 62); for (int r = 0; r < 4; ++r) for (int c = 0; c < 14; ++c) { const float a = x + 5 + c * 12 + (r % 2) * 6, b = y + 5 + r * 10; if (a > x + 156) continue; p (print, a, b - 1, 1, 4); p (print, a - 1, b, 3, 1); p (print, a, b + 4, 1, 1); }
        p (panel, x, y + 42, 160, 16); p (edge, x, y + 42, 160, 1); p (edge, x, y + 57, 160, 1); for (int i = 0; i < 8; ++i) { const float a = x + 3 + i * 20; p (edge, a, y + 45, 15, 1); p (edge, a, y + 45, 1, 10); p (edge, a, y + 54, 15, 1); p (edge, a + 14, y + 45, 1, 10); }
        p (boards, x, y + 58, 160, 4); for (int i = 0; i < 9; ++i) p (C::oakD, x + 9 + i * 18, y + 58, 1, 4); p (edge, x, y, 160, 1);
    };
    room (L0, 36, 0xff96474a, 0xffaa5c58, 0xffe2d2b0, 0xffbfa67a, C::oakL); room (R0, 36, 0xff3f5f7c, 0xff54758f, 0xffd5d3c3, 0xffa6a48f, C::oakL); room (L0, 102, 0xff71835a, 0xff85976b, 0xffe0d8b6, 0xffb7a878, C::oakL); room (R0, 102, 0xff5b3522, 0xff6b4029, 0xff43271a, 0xff7d5230, C::oak);
    room (L0, 168, 0xffcdbb95, 0xffcdbb95, 0xffb5a27c, 0xff93815e, 0xff8f8371); room (R0, 168, 0xffb28643, 0xffc59a55, 0xff5e3a28, 0xff855837, C::oakL);
    // stairs
    p (0xffcdb78c, 186, 36, 38, 194); p (0xffb39c70, 186, 36, 2, 194); p (0xffb39c70, 222, 36, 2, 194); for (float y : { 98.0f, 164.0f }) { p (C::oakD, 18, y, 374, 4); p (C::oak, 18, y, 374, 1); } p (C::stoneD, 14, 230, 382, 4); p (C::stone, 14, 230, 382, 1);
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 11; ++i) { p (C::oakL, 190.0f + i * 3, kFloorY[f] - 6.0f - i * 6, 5, 2); p (C::oakD, 190.0f + i * 3, kFloorY[f] - 4.0f - i * 6, 5, 1); p (C::oakD, 192.0f + i * 3, kFloorY[f] - 18.0f - i * 6, 1, 12); p (C::oak, 191.0f + i * 3, kFloorY[f] - 19.0f - i * 6, 4, 1); }
    for (int y : kFloorY) for (float x : { 182.0f, 224.0f }) { p (C::cream, x, y - 40.0f, 4, 40); p (0xffbfa67a, x, y - 40.0f, 1, 40); p (C::cream, x - 1, y - 43.0f, 6, 3); }
    // tall windows with small panes and curtains
    auto window = [&] (float x, float y, pix::uint32 curtain) { p (C::cream, x - 1, y - 2, 22, 38); p (C::night, x + 1, y, 18, 34); p (0xff252a54, x + 1, y + 20, 18, 14); for (int i = 1; i < 3; ++i) p (C::cream, x + 1 + i * 6 - 0.4f, y, 1, 34); for (int i = 1; i < 5; ++i) p (C::cream, x + 1, y + i * 7 - 1.0f, 18, 1); p (curtain, x - 3, y - 3, 26, 3); p (curtain, x - 3, y, 4, 28); p (curtain, x + 19, y, 4, 28); p (0x30000000, x - 1, y, 1, 28); p (0x30000000, x + 21, y, 1, 28); };
    window (30, 41, 0xffc9705c); window (362, 41, 0xff2d4763); window (30, 107, 0xffb08a3e);
    auto frame = [&] (float x, float y, float w, float h2, pix::uint32 back) { p (C::gold, x, y, w, h2); p (C::goldL, x, y, w, 1); p (back, x + 2, y + 2, w - 4, h2 - 4); };
    auto stool = [&] (float x, float y, pix::uint32 seatC) { p (C::oak, x - 6, y - 9, 2, 9); p (C::oak, x + 4, y - 9, 2, 9); p (C::oakD, x - 5, y - 4, 10, 1); p (seatC, x - 7, y - 11, 14, 3); };
    auto stand = [&] (float x, float y) { p (C::oakD, x, y - 20, 1, 20); p (C::oakD, x - 3, y - 1, 7, 1); p (C::oak, x - 4, y - 29, 9, 9); p (C::oakL, x - 5, y - 20, 11, 1); };
    // Lotte: a looking glass, a lady in a frame, a dressing table with candles
    frame (62, 43, 15, 20, 0xffa9bcc4); p (C::w, 66, 47, 1, 8); p (C::w, 68, 46, 1, 5); frame (122, 42, 18, 22, 0xff4a3426); p (C::skin, 129, 47, 4, 5); p (C::hair, 128, 45, 6, 3); p (0xff5d7f94, 127, 53, 8, 7);
    p (C::oak, 146, 82, 30, 3); p (C::oakD, 148, 85, 2, 11); p (C::oakD, 172, 85, 2, 11); p (C::oakD, 148, 88, 26, 1); p (C::brass, 151, 79, 5, 3); p (C::cream, 153, 73, 2, 6); p (0xff9fc0c9, 162, 76, 5, 6); p (0xffe7919c, 161, 72, 3, 4); p (0xffe7919c, 165, 73, 3, 3); p (C::green, 164, 71, 1, 4);
    stool (74, 98, C::red); stand (116, 98);
    // Anton: shelves of manuscript, a globe, a silhouette
    p (C::oakD, 234, 44, 34, 30); p (C::oak, 235, 45, 32, 28); for (int r = 0; r < 3; ++r) { p (C::oakD, 235, 53.0f + r * 9, 32, 1); static constexpr pix::uint32 bk[5] = { 0xff8c3b2f, 0xffc9a15a, 0xff43603f, 0xff3a4d70, C::cream }; for (int i = 0; i < 10; ++i) { const int tall = 5 + (i * 7 + r * 3) % 3; p (bk[(i * 3 + r) % 5], 236.0f + i * 3, 53.0f + r * 9 - tall, 2, (float) tall); } }
    frame (330, 44, 15, 18, C::cream); for (int y = 0; y < 5; ++y) for (int x = 0; x < 5; ++x) if (std::hypot (x - 2, y - 2) < 2.7) p (C::k, 335.0f + x, 47.0f + y, 1, 1); p (C::k, 334, 53, 7, 6);
    p (C::oakD, 249, 86, 2, 12); p (C::oakD, 245, 96, 10, 2); for (int y = 0; y < 13; ++y) for (int x = 0; x < 13; ++x) if (std::hypot (x - 6, y - 6) < 6.4) p ((x * 5 + y * 3) % 11 < 4 ? 0xff8a7d43 : 0xff6d9aa5, 244.0f + x, 74.0f + y, 1, 1); p (C::brass, 242, 80, 17, 1);
    p (C::oak, 352, 82, 28, 3); p (C::oakD, 354, 85, 2, 11); p (C::oakD, 376, 85, 2, 11); p (C::paper, 356, 78, 11, 4); p (0xffb9a883, 356, 80, 11, 1); p (C::brass, 371, 79, 5, 3); p (C::cream, 373, 73, 2, 6); stool (294, 98, 0xff3b5c86); stand (336, 98);
    // Greta: a tiled stove, a caged bird, herbs
    p (C::stoneD, 144, 160, 32, 4); p (0xffd8e2e2, 146, 120, 28, 40); for (int y = 0; y < 5; ++y) for (int x = 0; x < 4; ++x) { p (0xff9fb2b8, 146.0f + x * 7, 120.0f + y * 8, 7, 1); p (0xff9fb2b8, 146.0f + x * 7, 120.0f + y * 8, 1, 8); p (0xff4d79a5, 149.0f + x * 7, 123.0f + y * 8, 2, 2); } p (0xffd8e2e2, 149, 113, 22, 7); p (0xffb7c6c9, 144, 119, 32, 2); p (C::iron, 154, 148, 12, 9); p (C::flameO, 156, 150, 8, 5);
    p (C::brass, 73, 102, 1, 6); for (int i = 0; i < 6; ++i) p (C::brass, 67.0f + i * 2.5f, 109, 1, 13); p (C::brass, 66, 108, 15, 1); p (C::brass, 66, 122, 15, 1); p (C::goldL, 72, 115, 3, 3); p (C::goldL, 74, 114, 2, 2); p (C::brass, 68, 118, 11, 1);
    frame (108, 107, 22, 15, 0xff8fb2b6); p (C::green, 110, 114, 18, 6); p (0xff6d8f52, 112, 112, 7, 4); stool (74, 164, 0xffb08a3e); stand (116, 164);
    // coffee room: a harpsichord with its lid up, a brass chandelier, cups on a shelf
    for (int i = 0; i < 12; ++i) p (0xffb7473a, 340.0f + i * 2.4f, 131.0f + i * 0.8f, 3, 13 - i * 0.8f); p (0xff2f5a50, 334, 144, 48, 8); p (C::gold, 334, 144, 48, 1); p (C::gold, 334, 151, 48, 1); p (C::k, 326, 148, 9, 3); p (C::cream, 326, 147, 9, 1); for (float x : { 336.0f, 378.0f }) p (C::gold, x, 152, 2, 12); p (C::paper, 336, 137, 6, 7); p (0xff8a7a5c, 337, 139, 4, 1); p (0xff8a7a5c, 337, 141, 4, 1); stool (317, 164, 0xff8c3b2f);
    p (C::brass, 294, 102, 1, 7); p (C::brass, 281, 112, 27, 1); p (C::brass, 293, 108, 3, 6); for (float x : { 281.0f, 288.0f, 300.0f, 307.0f }) { p (C::brass, x - 1, 110, 3, 2); p (C::cream, x, 106, 1, 4); }
    p (C::oakL, 234, 122, 26, 2); p (C::oakL, 234, 132, 26, 2); for (int i = 0; i < 4; ++i) { p (i % 2 ? 0xff7ba0c4 : C::cream, 236.0f + i * 6, 119, 4, 3); p (i % 2 ? C::cream : C::copper, 236.0f + i * 6, 128, 4, 4); } frame (317, 108, 16, 14, 0xff314a3a); p (0xffc8b07a, 320, 112, 10, 5);
    // kitchen: the hearth, copper on the wall, a barrel, bread
    p (C::stoneD, 86, 180, 44, 50); p (C::stone, 82, 176, 52, 7); p (0xffc4b69e, 82, 176, 52, 1); p (C::iron, 92, 192, 32, 38); p (C::k, 94, 194, 28, 36); for (int y = 184; y < 230; y += 7) { p (0xff94897a, 86, (float) y, 6, 1); p (0xff94897a, 124, (float) y, 6, 1); } p (C::iron, 107, 192, 1, 9); p (C::iron, 101, 201, 13, 8); p (0xff4a4644, 101, 201, 13, 1); p (C::woodD, 98, 226, 20, 3);
    p (C::brass, 88, 170, 3, 6); p (C::copper, 96, 171, 8, 5); p (0xff7ba0c4, 118, 170, 5, 6);
    p (C::oakD, 28, 181, 44, 1); for (int i = 0; i < 4; ++i) { const float x = 32.0f + i * 11, r = 7.0f - i; p (C::iron, x + 2, 182, 1, 4); p (C::copper, x + 3 - r / 2, 186, r, r); p (0xffe39a63, x + 3 - r / 2, 186, r, 1); }
    p (C::oak, 26, 210, 15, 20); p (C::oakL, 25, 214, 17, 10); p (C::iron, 25, 213, 17, 1); p (C::iron, 25, 225, 17, 1); p (C::oak, 150, 212, 32, 3); p (C::oakD, 152, 215, 2, 15); p (C::oakD, 178, 215, 2, 15); p (0xffc98f4a, 155, 207, 10, 5); p (0xffe0ad68, 157, 206, 6, 2); p (0xffd9c06a, 169, 208, 8, 4);
    // Otto: a long-case clock, a town in a frame, shelves
    p (C::oakD, 362, 178, 16, 52); p (C::wood, 363, 179, 14, 50); p (C::oakD, 360, 175, 20, 4); p (C::gold, 366, 182, 8, 8); p (C::cream, 367, 183, 6, 6); p (C::k, 370, 184, 1, 3); p (C::k, 370, 186, 2, 1); p (C::k, 366, 194, 8, 24);
    frame (244, 175, 34, 21, 0xffb9c7bd); p (0xff6a7a55, 246, 187, 30, 7); for (int i = 0; i < 5; ++i) p (i % 2 ? 0xff8c4a38 : 0xffa86b4a, 249.0f + i * 5, 182.0f + (i * 3) % 4, 4, 7); p (0xff5d4a40, 260, 177, 2, 9);
    p (C::oak, 238, 212, 26, 3); p (C::oakD, 240, 215, 2, 15); p (C::oakD, 260, 215, 2, 15); p (0xff8c3b2f, 241, 208, 11, 2); p (0xff43603f, 242, 206, 10, 2); p (C::paper, 241, 210, 12, 2); p (C::brass, 256, 209, 5, 3); p (C::cream, 258, 203, 2, 6); stand (336, 230);
}

/** The fiddles rest on a stool when nobody is playing them, and the cello leans. */
void GoldbergPicture::instrument (pix::Graphics& g, int who, float x, float y, bool right, bool plucked, bool playing)
{
    auto p = [&g] (pix::uint32 col, float a, float b, float w, float h2) { px (g, col, a, b, w, h2); }; const float s = right ? 1.0f : -1.0f; auto q = [&] (pix::uint32 col, float a, float b, float w, float h2) { p (col, right ? x + a : x - a - w, y + b, w, h2); };
    const float slide = bow[who];
    if (who == Otto)
    {   // y is the floor, x the middle of the player
        q (C::woodD, 3, -18, 10, 16); q (C::wood, 4, -19, 8, 17); q (C::woodL, 5, -18, 3, 6); q (C::woodL, 5, -9, 3, 5); q (C::woodD, 3, -12, 1, 2); q (C::woodD, 12, -12, 1, 2); q (C::k, 7, -30, 2, 20); q (C::woodD, 7, -33, 2, 3); q (C::cream, 7, -9, 2, 1);
        if (playing && ! plucked) { const float a = std::round (slide * 1.6f); p (C::bow, x + s * 8 - 12 + a, y - 11, 24, 1); p (C::oakD, x + s * 8 - 12 + a, y - 12, 24, 1); }
        return;
    }
    const float big = who == Greta ? 1.0f : 0.0f; q (C::woodD, 4, 0, 7 + big, 4); q (C::wood, 4, -1, 7 + big, 4); q (C::woodL, 5, -1, 2, 1); q (C::woodL, 8, -1, 2, 1); q (C::k, 9, 0, 7 + big, 1); q (C::woodD, 16 + big, -1, 2, 2);
    if (playing && ! plucked) for (int i = -7; i <= 7; ++i) { const float a = right ? x + 9 + i * 0.5f : x - 9 - i * 0.5f, b = y - 1 + (float) -i + std::round (slide); p (i % 2 ? C::bow : C::bow, a, b, 1, 1); p (C::oakD, a + s, b, 1, 1); }
}

void GoldbergPicture::person (pix::Graphics& g, const Person& r, float glow, bool busy)
{
    struct Look { pix::uint32 hair, coat, shade, trim; }; static constexpr Look looks[4] = { { 0xffb5532c, 0xffe0745c, 0xffb9523f, C::cream }, { C::hair, 0xff3f6ea3, 0xff2c4f7c, C::gold }, { 0xff5b3a26, 0xff6f9850, 0xff52753a, C::cream }, { 0xffa79b8c, 0xff7d3f78, 0xff5b2c58, C::gold } }; const auto& c = looks[r.id];
    auto p = [&g] (pix::uint32 col, float x, float y, float w, float h2) { px (g, col, x, y, w, h2); };
    const bool walk = r.act == aWalk && running, argue = r.act == aArgue && running, lady = r.id == Lotte || r.id == Greta, cello = r.id == Otto && r.at == kCast[Otto].room && (busy || r.act == aPlay || r.act == aSulk), atKeys = r.act == aKeys || r.act == aTune, bald = h->dog.owner == r.id, sit = r.act == aCoffee || cello || atKeys; float x = at[r.id].x, y = at[r.id].y; const bool right = r.dir > 0; const float tt = (float) t;
    if (argue) { y -= std::abs (std::sin (tt * 10 + r.id)) * 3; x += std::sin (tt * 21 + r.id); }
    const float wide = r.id == Otto ? 1.0f : 0.0f, X = std::round (x) - 5 - wide, W = 10 + wide * 2, st = walk ? (float) ((int) (tt * 6) % 2) : 0.0f, F = std::round (y), Y = F + (sit ? 5.0f : 0.0f) + (busy ? std::round (glow * 1.2f) : 0.0f);
    if (cello) { p (C::oak, X - 1, F - 9, 2, 9); p (C::oak, X + W - 1, F - 9, 2, 9); p (0xff8c3b2f, X - 2, F - 11, W + 4, 3); }
    if (sit) { p (c.shade, X, F - 11, W + (right ? 3.0f : 0.0f), 4); if (! right) p (c.shade, X - 3, F - 11, 4, 4); p (C::w, right ? X + W - 1 : X - 2, F - 8, 3, 6); p (C::k, right ? X + W - 1 : X - 4, F - 2, 5, 2); }
    else if (lady)
    {   // skirts swing as they walk
        const float sw = walk ? st * 2 - 1 : 0.0f; for (int i = 0; i < 12; ++i) { const float e = std::round (std::min (4.0f, i * 0.55f)), o = i > 6 ? sw : 0.0f; p (c.coat, X - e + o, F - 13 + i, W + 2 * e, 1); p (c.shade, right ? X - e + o : X + W + e - 3 + o, F - 13 + i, 3, 1); if (r.id == Greta && i < 10) p (C::cream, X + 2 + o * 0.5f, F - 13 + i, W - 4, 1); }
        p (c.trim, X - 4 + sw, F - 2, W + 8, 1); p (C::k, X + 2 - st, F - 1, 3, 1); p (C::k, X + W - 5 + st, F - 1, 3, 1);
    }
    else { p (C::w, X + 1 - st, F - 7, 3, 6); p (C::w, X + W - 4 + st, F - 7, 3, 6); p (c.shade, X, F - 13, W, 6); p (c.coat, X - 1, F - 14, 3, 8); p (c.coat, X + W - 2, F - 14, 3, 8); p (C::k, X + (right ? 1 : -1) - st, F - 2, 5, 2); p (C::k, X + W - (right ? 4 : 6) + st, F - 2, 5, 2); p (C::goldL, X + 2 - st, F - 2, 1, 1); p (C::goldL, X + W - 3 + st, F - 2, 1, 1); }
    // body, with lace or buttons
    p (c.coat, X, Y - 22, W, 11); p (c.shade, right ? X : X + W - 3, Y - 22, 3, 11); if (lady) { p (c.trim, X + 3, Y - 22, W - 6, 3); p (C::skin, X + 4, Y - 23, W - 8, 2); p (c.trim, X + 4, Y - 17, W - 8, 1); } else { p (C::cream, X + W / 2 - 1, Y - 22, 3, 6); p (c.trim, right ? X + W - 3 : X + 2, Y - 20, 1, 1); p (c.trim, right ? X + W - 3 : X + 2, Y - 17, 1, 1); p (c.trim, right ? X + W - 3 : X + 2, Y - 14, 1, 1); }
    // head
    const float H = std::round (x) - 4, hy = Y - 31; 
    if (r.id == Otto && ! bald) { p (c.hair, H - 3, hy - 2, 14, 15); p (0xff8b8072, H - 3, hy + 4, 14, 1); p (0xff8b8072, H - 3, hy + 9, 14, 1); }
    if (r.id == Anton && ! bald) { p (c.hair, H - 1, hy - 2, 10, 10); p (C::hairD, right ? H - 2 : H + 7, hy + 4, 3, 2); p (C::hairD, right ? H - 2 : H + 7, hy + 7, 3, 1); p (C::k, right ? H - 3 : H + 8, hy + 9, 3, 2); p (c.hair, right ? H - 3 : H + 9, hy + 11, 2, 5); }
    p (C::skin, H + (right ? 1.0f : 0.0f), hy, 7, 9); p (C::skin, right ? H + 8 : H - 1, hy + 4, 1, 2); p (C::k, right ? H + 4 : H + 3, hy + 3, 1, 2); p (C::k, right ? H + 7 : H, hy + 3, 1, 2); p (0xffe59a80, right ? H + 5 : H + 1, hy + 6, 2, 1); if (argue) p (0xff5e1010, right ? H + 4 : H + 1, hy + 6, 3, 2);
    if (r.id == Lotte) { p (c.hair, H - 1, hy - 3, 10, 4); p (c.hair, H + 1, hy - 6, 6, 4); p (c.hair, right ? H - 1 : H + 6, hy, 3, 6); p (0xffd87f4a, H + 2, hy - 5, 3, 1); p (0xff6fb0c0, H + 6, hy - 5, 2, 2); }
    if (r.id == Greta) { p (c.hair, right ? H - 1 : H + 6, hy, 3, 7); p (C::w, H - 1, hy - 4, 10, 4); p (C::w, H + 1, hy - 5, 6, 1); p (0xffd8cfbd, H - 2, hy - 1, 12, 1); }
    if (bald) { p (C::skin, H, hy - 2, 8, 4); p (0xffffe3c8, right ? H + 4 : H + 2, hy - 2, 2, 1); p (0xffb98d6c, right ? H : H + 7, hy + 2, 1, 3); p (0xffb98d6c, H + 3, hy - 3, 1, 1); p (0xffb98d6c, H + 5, hy - 3, 1, 1); }
    if (r.id == Anton && ! bald) { p (c.hair, H, hy - 3, 8, 4); p (C::hairD, H + 1, hy - 1, 6, 1); }
    if (r.id == Otto && ! bald) { p (c.hair, H - 1, hy - 3, 10, 4); p (0xffc2b8a9, H + 1, hy - 3, 3, 1); if (! argue) p (C::hairD, right ? H + 5 : H + 1, hy + 5, 3, 1); }
    // arms, and whatever is in them
    auto arm = [&] (float ax, float ay) { p (c.coat, ax, ay, 3, 5); p (c.trim, ax, ay + 5, 3, 1); p (C::skin, ax, ay + 6, 3, 2); };
    if (argue) { const bool u = std::sin (tt * 13 + r.id * 2) > 0; const float ax = right ? X + W : X - 6, ay = Y - (u ? 25.0f : 19.0f); p (c.coat, ax, ay, 6, 3); p (C::skin, right ? ax + 6 : ax - 2, ay, 2, 3); for (int i = 0; i < 14; ++i) p (C::bow, right ? ax + 8 + i : ax - 3 - i, ay + 1 + (u ? -i * 0.7f : i * 0.4f), 1, 1); arm (right ? X - 2 : X + W - 1, Y - (u ? 20.0f : 25.0f)); return; }
    if (atKeys)
    {   // both hands on the keys, taking turns
        const float a = r.act == aKeys && running ? std::round (bow[r.id] * 0.25f) : 0.0f; p (c.shade, X + W - 3, F - 16, 7, 3); p (C::skin, X + W + 4, F - 18 - a, 2, 2); p (c.coat, X + W - 4, F - 15, 8, 3); p (c.trim, X + W + 3, F - 16, 1, 3); p (C::skin, X + W + 6, F - 18 + a, 2, 2); return;
    }
    const bool own = r.at == kCast[r.id].room && (r.act == aPlay || r.act == aSulk);
    if (own && r.id == Otto) { instrument (g, Otto, std::round (x), F, right, r.man.bow == bPlucked, true); const float a = std::round (bow[Otto] * 1.6f); p (c.coat, right ? X + W - 2 : X - 2, Y - 21, 4, 3); p (C::skin, right ? X + W + 1 : X - 3, Y - 21, 2, 3); const float hx = r.man.bow == bPlucked ? X + W / 2 : x + (right ? 8.0f : -8.0f) + (right ? -13.0f : 11.0f) + a; p (c.coat, right ? X - 2 : X + W - 1, Y - 20, 3, 5); p (c.coat, std::min (hx, right ? X - 2 : X + W), F - 13, std::abs (hx - (right ? X - 2 : X + W)) + 2, 3); p (C::skin, hx, F - 13, 3, 3); return; }
    if (own)
    {
        const float vx = std::round (x), vy = Y - 21; p (c.coat, right ? X + W - 1 : X - 5, Y - 18, 6, 3); instrument (g, r.id, vx, vy, right, r.man.bow == bPlucked, true); p (C::skin, right ? vx + 14 : vx - 16, vy + 1, 2, 2);
        const float hy2 = r.man.bow == bPlucked ? vy + 1 : vy + 6 + std::round (bow[r.id]), hx = right ? vx + 6 : vx - 8; p (c.coat, right ? X + 1 : X + W - 4, Y - 20, 3, 5); p (c.coat, right ? X + 3 : X + W - 9, Y - 16, 6, 3); p (C::skin, hx, hy2, 2, 2); return;
    }
    if (r.act == aHang || (walk && r.then == aHang && h->larder.stage == 2))
    {   // reaching into the cupboard, or up to the hooks
        const int s = h->larder.stage; if (s >= 3) { p (c.coat, X + W - 2, Y - 27, 3, 8); p (C::skin, X + W - 2, Y - 30, 3, 3); p (c.coat, X + 1, Y - 26, 3, 7); p (C::skin, X + 1, Y - 29, 3, 3); links (g, X + W - 1, Y - 38, 0); } else if (s == 1) { p (c.coat, X - 6, Y - 19, 7, 3); p (C::skin, X - 8, Y - 19, 2, 3); p (c.coat, X - 5, Y - 14, 6, 3); p (C::skin, X - 7, Y - 14, 2, 3); } else { p (c.coat, right ? X + W - 1 : X - 5, Y - 19, 6, 3); p (C::skin, right ? X + W + 5 : X - 7, Y - 19, 2, 3); for (int i = 0; i < 3; ++i) links (g, (right ? X + W + 1 : X - 9) + (float) i * 4, Y - 17, i); } return;
    }
    arm (X - 2, Y - 21 + st); arm (X + W - 1, Y - 21 + (walk ? 1 - st : 0));
    if (r.act == aKitchen) { p (0xffc07a3c, right ? X + W + 1 : X - 4, Y - 16, 4, 4); p (0xffe6b070, right ? X + W + 1 : X - 4, Y - 16, 4, 1); }
    if (r.act == aCoffee) { p (C::cream, right ? X + W + 1 : X - 4, Y - 17, 4, 3); }
}

/** Wurst, in all his moods. */
void GoldbergPicture::hound (pix::Graphics& g)
{
    const auto& d = h->dog; const float tt = (float) t; const bool go = d.act == aWalk && running, spin = d.act == aSpin && running; float X = std::round (at[4].x), Y = std::round (at[4].y); const bool u = spin ? (int) (tt * 7) % 2 == 0 : d.dir > 0; constexpr pix::uint32 fur = 0xff8a4a22, ear = 0xff5a2c14, belly = 0xffb06a34, meat = 0xffb35c44;
    auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    /** x runs from tail to nose, whichever way he faces */
    auto q = [&] (pix::uint32 c, float a, float b, float w, float h2) { p (c, u ? X + a : X - a - w, Y + b, w, h2); };
    auto wig = [&] (float a, float b) { if (d.owner == Anton) { q (C::hair, a - 1, b - 2, 8, 3); q (C::hair, a - 2, b, 3, 4); q (C::hairD, a - 1, b + 1, 2, 1); q (C::k, a - 4, b + 3, 3, 2); q (C::hair, a - 5, b + 5, 2, 4); } else if (d.owner == Otto) { q (0xffa79b8c, a - 2, b - 3, 9, 4); q (0xffa79b8c, a - 4, b - 1, 5, 11); q (0xff8b8072, a - 4, b + 3, 5, 1); q (0xff8b8072, a - 4, b + 7, 5, 1); q (0xffc2b8a9, a, b - 3, 3, 1); } };
    auto notes = [&] (float x, float y, pix::uint32 c, int many) { for (int i = 0; i < many; ++i) { const float z = std::fmod (tt * 0.8f + (float) i / (float) many, 1.0f), a = x + std::sin (tt * 3 + i * 2) * 3 + z * 9, b = y - z * 20; p (c, a, b, 2, 2); p (c, a + 1, b - 4, 1, 4); p (c, a + 2, b - 4, 1, 1); } };
    if (d.act == aKeys)
    {   // sitting up on the stool like anybody else
        const bool on = running && h->stage == 0; const float a = on ? (float) ((int) (tt * (d.genius ? 8 : 5)) % 2) : 0.0f; Y -= 11;
        p (fur, X - 4, Y - 4, 9, 4); p (fur, X - 2, Y - 14, 6, 12); p (belly, X + 2, Y - 12, 2, 9); p (fur, X + 2, Y - 1, 5, 2); p (fur, X - 8, Y - 2 - (float) ((int) (tt * 7) % 2), 4, 1);
        p (fur, X + 3, Y - 9 - a * 2, 7, 2); p (ear, X + 9, Y - 9 - a * 2, 2, 2); p (fur, X + 4, Y - 7 - (1 - a) * 2, 8, 2); p (ear, X + 11, Y - 7 - (1 - a) * 2, 2, 2);
        const float nod = on ? a : 0.0f; p (fur, X - 1, Y - 19 + nod, 7, 6); p (fur, X + 6, Y - 17 + nod, 4, 3); p (C::k, X + 9, Y - 17 + nod, 1, 1); p (d.genius ? C::k : C::k, X + 3, Y - 18 + nod, 1, d.genius ? 1.0f : 2.0f); p (ear, X - 2, Y - 19 + nod, 3, 7);
        if (on) notes (X + 20, Y - 8, d.genius ? C::goldL : 0xffe4d3b2, d.genius ? 4 : 2); return;
    }
    if (d.act == aSleep)
    {   // flat out, breathing
        const float b = std::round (0.5f + 0.5f * std::sin (tt * 1.6f)); q (fur, -9, -4 - b, 17, 4 + b); q (belly, -7, -1, 14, 1); q (fur, 7, -4, 5, 4); q (fur, 12, -2, 3, 2); q (C::k, 14, -2, 1, 1); q (ear, 9, -2, 2, 1); q (ear, 6, -4, 2, 4); q (fur, -12, -1, 3, 1);
        for (int i = 0; i < 2; ++i) { const float z = std::fmod (tt * 0.35f + i * 0.5f, 1.0f), x = (u ? X + 14 : X - 18) + z * 6, y = Y - 8 - z * 14, w = 2 + std::round (z * 2); p (0xb0fff8ea, x, y, w + 1, 1); p (0xb0fff8ea, x + w * 0.5f, y + w * 0.5f, 1, 1); p (0xb0fff8ea, x, y + w, w + 1, 1); } return;
    }
    const bool howl = d.act == aHowl && running, singing = howl && (h->n % 24) >= 8 && (h->n % 24) < 23; const float run = go || spin ? (float) ((int) (tt * 9) % 2) : 0.0f; if (spin) X += std::sin (tt * 14) * 4;
    if (d.sausages) for (int i = 0; i < 6; ++i) { if (d.act == aFeast && i >= 6 - (int) (std::fmod (tt * 0.5f, 1.0f) * 6)) break; const float a = d.act == aFeast ? 17.0f + i * 5 : -14.0f - i * 5, b = d.act == aFeast ? -2.0f : -4 + std::round (std::sin (tt * 11 - i) * 1.4f); q (meat, a, b, 4, 2); q (0xffd98a70, a + 1, b, 2, 1); }      // a string of them behind him, or going down
    q (fur, -9, -6, 18, 4); q (belly, -7, -3, 14, 1); q (fur, -8 + run, -2, 2, 2); q (fur, -5 - run, -2, 2, 2); q (fur, 4 + run, -2, 2, 2); q (fur, 7 - run, -2, 2, 2); q (fur, -12, -7 - (float) ((int) (tt * 6) % 2), 3, 1);
    if (singing) { q (fur, 6, -12, 5, 8); q (fur, 9, -15, 3, 4); q (fur, 11, -13, 3, 3); q (C::k, 11, -15, 1, 1); q (0xff7a2020, 12, -13, 2, 2); q (ear, 5, -11, 2, 6); wig (6, -12); notes (u ? X + 14 : X - 16, Y - 16, C::goldL, 2); }
    else { q (fur, 7, -10, 5, 5); q (fur, 12, -8, 3, 2); q (C::k, 14, -8, 1, 1); q (C::k, 10, -9, 1, 1); q (ear, 7, -10, 2, 5); if (d.owner >= 0) wig (7, -10); if (d.sausages && d.act != aFeast) q (meat, 13, -6, 3, 2); }
}

/** A string of sausages, folded over a hook. */
void GoldbergPicture::links (pix::Graphics& g, float x, float y, int i)
{
    const pix::uint32 a = i == 1 ? 0xffa04a34 : 0xffb5583e, b = i == 1 ? 0xffc87858 : 0xffd98a68; for (int k = 0; k < 3; ++k) { const float Y = y + (float) k * 5; px (g, a, x, Y, 2, 4); px (g, b, x, Y, 1, 2); px (g, a, x + 3, Y + (i == 1 ? 1.0f : 0.0f), 2, 4); px (g, b, x + 3, Y + (i == 1 ? 1.0f : 0.0f), 1, 2); px (g, C::iron, x + 1, Y + 4, 1, 1); } px (g, a, x + 1, y + 14, 3, 2);
}
void GoldbergPicture::picture()
{
    pix::Graphics g (lo); auto p = [&g] (pix::uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; g.drawImageAt (bg, 0, 0); const auto& R = h->p; const float tt = (float) t;
    auto flicker = [tt] (float s) { return 0.5f + 0.5f * std::sin (tt * 9 + s) * std::sin (tt * 5.3f + s * 2); };
    // the sausages, or an empty hook, and the cupboard with the rest of them in
    for (int i = 0; i < 2; ++i) { const float x = 145.0f + i * 12; p (C::iron, x + 2, 169, 1, 3); if (i < h->larder.hanging) links (g, x, 172, i); }
    { const auto& q = h->larder; const bool open = q.by >= 0 && q.stage == 1; p (C::oakD, 48, 198, 26, 32); p (C::oak, 49, 199, 24, 29); p (C::oakL, 47, 197, 28, 2); if (open) { p (C::k, 51, 202, 20, 25); p (C::oakD, 51, 214, 20, 1); for (int i = 0; i < 3; ++i) links (g, 52.0f + i * 7, 203, i); p (0xffd9c06a, 53, 220, 6, 4); p (C::copper, 62, 219, 6, 5); p (C::oakL, 43, 202, 5, 25); p (C::oakL, 74, 202, 5, 25); } else { p (C::oakD, 60, 201, 1, 26); p (C::oakL, 51, 202, 8, 1); p (C::oakL, 62, 202, 8, 1); p (C::oakD, 51, 213, 8, 1); p (C::oakD, 62, 213, 8, 1); p (C::brass, 58, 214, 1, 3); p (C::brass, 62, 214, 1, 3); } }
    // smoke from the chimney, the fire, the clock
    for (int i = 0; i < 5; ++i) { const float q = std::fmod (tt * 0.25f + i * 0.2f, 1.0f); p (0x50d8cfd8, 97 + std::sin (tt + i) * 2 + q * 14, 0 + (1 - q) * 3 - 3 * q, 3 + q * 4, 3); }
    for (int i = 0; i < 9; ++i) { const float a = 3 + 8 * std::abs (std::sin (tt * (3 + i % 3) + i * 1.7f)); p (C::flameO, 99.0f + i * 2, 227 - a, 2, a); p (C::flame, 99.0f + i * 2, 228 - a * 0.55f, 2, a * 0.55f); }
    for (int i = 0; i < 3; ++i) p (0x70ffffff, 106 + std::sin (tt * 2 + i) * 2, 200 - std::fmod (tt * 6 + i * 4, 11.0f), 2, 2);
    p (C::flameO, 156, 150, 8, 5); p (C::flame, 157 + 2 * flicker (1), 151, 4, 3);
    { const float a = std::sin (tt * 3.14159f) * 2.6f; for (int i = 0; i < 14; ++i) p (C::brass, 369.5f + a * i / 14, 197.0f + i, 1, 1); p (C::goldL, 368 + a, 211, 4, 4); }
    auto wash = [&] (int room, pix::Colour c) { g.setColour (c); g.fillRect (kRoom[room].side ? 228 : 22, kFloorY[kRoom[room].floor] - 62, 160, 62); };
    const pix::Colour gloom (0xff120a1c);
    for (int room = 0; room < kRooms; ++room)
    {
        bool here = room == rCoffee && h->dog.act == aKeys; for (auto& q : R) here |= q.at == room; int who = -1; for (int i = 0; i < 4; ++i) if (kCast[i].room == room) who = i;
        if (who < 0) { if (! here) wash (room, gloom.withAlpha (0.42f)); continue; }
        if (! h->sounding (who)) wash (room, gloom.withAlpha (here ? 0.25f : 0.55f)); else if (h->mad (who)) wash (room, std::sin (tt * 8) > 0 ? pix::Colour (0x58ff4a28) : pix::Colour (0x30fff0a0)); else wash (room, pix::Colour (0xffffd890).withAlpha (0.04f + 0.10f * beat[who]));
    }
    // candles burn where there's somebody to need them
    struct Candle { float x, y; int room; }; static constexpr Candle can[] = { { 154, 73, rmLotte }, { 374, 73, rmAnton }, { 259, 203, rmOtto }, { 281, 106, rCoffee }, { 288, 106, rCoffee }, { 300, 106, rCoffee }, { 307, 106, rCoffee } };
    for (auto& c : can) { bool here = c.room == rCoffee && h->dog.act == aKeys; for (auto& q : R) here |= q.at == c.room; if (! here) continue; const float f = flicker (c.x); for (int i = 5; i > 0; --i) { g.setColour (pix::Colour (0xffffc860).withAlpha (0.035f)); g.fillEllipse (c.x - i * 3.5f, c.y - 3 - i * 3.5f, i * 7.0f, i * 7.0f); } p (C::flameO, c.x, c.y - 3, 1, 3); p (C::flame, c.x, c.y - 3 - std::round (f), 1, 2); }
    // the music on the stands; it turns when they do
    for (int i = 0; i < 4; ++i) { const float x = kCast[i].homeX + 24.0f, y = (float) kFloorY[kRoom[kCast[i].room].floor] - 29; const bool turn = h->stage == 1 && h->sounding (i); const float w = turn ? 3 + 4 * std::abs (std::sin (tt * 6)) : 7.0f; p (C::paper, x - 3, y + 1, 7, 7); if (turn) p (C::w, x - 3 + (7 - w), y, w, 7); for (int k = 0; k < 3; ++k) p (0xff8a7a5c, x - 2, y + 2 + k * 2, 5, 1); }
    for (auto& r : R) if (h->mad (r.id))
    {   // wig powder and flying pages
        const float cx = (float) kCast[r.id].homeX, cy = (float) kFloorY[kRoom[kCast[r.id].room].floor]; for (int i = 0; i < 12; ++i) { const float q = std::fmod (tt * 1.3f + i * 0.37f, 1.0f); if (i % 3) p (0x90fff8ea, cx - 22 + (i * 17) % 48 + std::sin (tt * 5 + i) * 3, cy - 24 - q * 34, 3, 3); else { const float a = std::sin (tt * 7 + i) * 4; p (C::paper, cx - 26 + (i * 23) % 56 + a, cy - 12 - q * 44, 5, 2 + std::abs (a) * 0.7f); } }
    }
    for (int i = 0; i < 4; ++i)
    {   // an instrument nobody is holding
        const bool own = R[i].at == kCast[i].room && (R[i].act == aPlay || R[i].act == aSulk); if (own) continue; const float x = (float) kCast[i].homeX, y = (float) kFloorY[kRoom[kCast[i].room].floor];
        if (i == Otto) { if (! h->mad (Otto)) { p (C::oak, x - 6, y - 9, 2, 9); p (C::oak, x + 5, y - 9, 2, 9); p (0xff8c3b2f, x - 7, y - 11, 15, 3); } instrument (g, Otto, x - 14, y, false, true, false); } else instrument (g, i, x - 29, y - 14, true, true, false);
    }
    for (auto& r : R) if (r.act != aCoffee) person (g, r, beat[r.id], h->sounding (r.id) && ! h->mad (r.id) && running);
    for (auto& r : R) if (r.act == aCoffee) person (g, r, 0, false);
    {   // the coffee table stands in front of them
        bool here = false; for (auto& q : R) here |= q.act == aCoffee; const float d = here ? 1.0f : 0.72f; auto c = [d] (pix::uint32 x) { return pix::Colour (x).withMultipliedBrightness (d).getARGB(); };
        p (c (C::oakL), 237, 151, 70, 3); p (c (C::oak), 237, 154, 70, 1); for (float x : { 241.0f, 301.0f }) p (c (C::oakD), x, 155, 3, 9); p (c (C::copper), 270, 142, 7, 9); p (c (0xffe39a63), 271, 142, 2, 7); p (c (C::copper), 272, 139, 3, 3); p (c (C::copper), 277, 144, 3, 1); p (c (C::cream), 254, 148, 4, 3); p (c (C::cream), 291, 148, 4, 3); p (c (C::paper), 279, 149, 9, 2); if (here) for (int i = 0; i < 2; ++i) p (0x70ffffff, 273 + std::sin (tt * 2 + i * 2), 137 - std::fmod (tt * 5 + i * 5, 10.0f), 2, 2);
    }
    hound (g);
}

void GoldbergPicture::frame (double ms)
{
    const double dt = pass (ms);
    auto follow = [&] (At& a, const Body& b) { const float X = b.drawX(), Y = b.drawY(); if (a.x < 0 || std::abs (X - a.x) > 30 || std::abs (Y - a.y) > 30) { a = { X, Y }; return; } const float q = 1 - std::exp (-(float) dt * 12); a.x += (X - a.x) * q; a.y += (Y - a.y) * q; };
    for (int i = 0; i < 4; ++i)
    {
        follow (at[i], h->p[i]); const float hit = takeGlow (i); if (hit > 0) bowTo[i] = bowTo[i] > 0 ? -4.0f : 4.0f;    // every new note turns the bow
        beat[i] = std::max (beat[i] * std::exp (-(float) dt * 5), hit); if (running && h->sounding (i)) bow[i] += (bowTo[i] - bow[i]) * (1 - std::exp (-(float) dt * (3 + 9 * beat[i])));
    }
    follow (at[4], h->dog); picture();
}

pix::String GoldbergPicture::status (int i) const
{
    const auto& h = *this->h; const auto& r = h.p[i]; const int b = h.bar(), left = r.follow - b; const pix::String host (kCast[r.host].name);
    switch (r.act)
    {
        case aArgue: { int o = -1; for (auto& w : h.row) if (w.on) o = w.a == i ? w.b : w.b == i ? w.a : o; return pix::String ("Arguing with ") + (o < 0 ? "someone" : kCast[o].name); }
        case aSulk: return "Sulking, one note a beat"; case aTune: return "Waiting for a place to come in"; case aWalk: return r.then == aHang ? "Fetching more sausages" : r.then == aTune ? "Off to the harpsichord" : r.then == aReady ? "On the way back" : r.then == aVisit ? "Off to see " + host : r.then == aCoffee ? "Off to the coffee room" : pix::String ("Off to the kitchen"); case aReady: return "Waiting for the canon to come round"; case aCoffee: return "Coffee and the newspaper"; case aKitchen: return "At the gingerbread"; case aHang: return "Hanging up the sausages"; case aVisit: return "In with " + host;
        default: break;
    }
    pix::ignoreUnused (left); return ui::roleText (h, i);
}
/** Their line as it is going round now, with the canon's shape there to see: a follower's notes are the leader's, turned over. */
mp::Strip GoldbergPicture::strip (int i) const
{
    mp::Strip s; const auto& c = h->music(); const auto& w = h->part[i]; const bool on = h->sounding (i);
    const int now = std::max (0, h->where() - (2 * c.fine << std::clamp (pace, 0, 2))), wide = c.cycle <= 256 * c.fine ? c.cycle : c.phrase * std::max (1, 128 * c.fine / c.phrase) /* the long pieces scroll by a few bars at a time */, page = h->stage ? c.last : c.loop + (int) std::floor ((now - c.loop) / (double) wide) * wide; const float per = 1.0f / (float) wide; int lo = 127, hi = 0;
    for (int j = 0; j < 2; ++j) if (w.line[j] >= 0) for (int k = 0; k < c.line[w.line[j]].count; ++k) { const int q = c.line[w.line[j]].n[k].pitch; lo = std::min (lo, q); hi = std::max (hi, q); }
    for (int j = 1; j >= 0; --j) if (w.line[j] >= 0) for (int k = 0; k < c.line[w.line[j]].count; ++k)
    {
        const auto& n = c.line[w.line[j]].n[k]; if (n.on + n.len <= page || n.on >= page + wide || (h->stage == 0 && n.on >= c.last)) continue; const float a = std::max (0.0f, (float) (n.on - page) * per), b = std::min (1.0f, (float) (n.on + n.len - page) * per);
        s.marks.push_back ({ a, b - a, (float) (n.pitch - lo) / (float) std::max (12, hi - lo), j ? 2 : w.own ? 0 : 1, on && running && now >= n.on && now < n.on + n.len });
    }
    if (on && running) s.at = std::clamp ((float) (now - page) * per, 0.0f, 1.0f); return s;
}
} // namespace goldberg

std::unique_ptr<mp::Picture> mp::goldbergPicture() { return std::make_unique<goldberg::GoldbergPicture>(); }
