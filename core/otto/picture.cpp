// The Otto house as a picture: a wooden house on the Bosphorus after dark, with the old city across the water, everyone in it, and a hoopoe.
#include "../acoustic/picture.h"
#include "house.h"

namespace otto
{
namespace C { enum : uint32 { w = 0xfff7f0de, k = 0xff17130f, clap = 0xff8f3b2c, clapD = 0xff74301f, clapL = 0xffb0543f, trim = 0xfff1e4c6, trimD = 0xffcbb68c, wood = 0xff6b4226, woodD = 0xff442816, woodL = 0xffa8713f, honey = 0xffd49a4c, brass = 0xffe5b64a, brassD = 0xffa67c25, tile = 0xff2a7f9c, tileD = 0xff1b5670, tileL = 0xff8fd3d8, red = 0xffb8322c, redD = 0xff862019, green = 0xff3c7a5a, night = 0xff141c3c, sea = 0xff22335e, seaL = 0xff5f7fb4, copper = 0xffc9743c, buff = 0xffe0a06c, buffD = 0xffb97743 }; }
static constexpr Look kLook[4] = { { 0xffd7d2c8, 0xffd9a577, 0xff4a3a5c, 0xff34283f, 0xff5e5348, C::woodD }, { 0xff3a2016, 0xffe6b58c, 0xff2f8f86, 0xff206660, 0xff2f8f86, C::k }, { 0xff1e1512, 0xffcf9468, 0xffc8472f, 0xff93301f, 0xffc8472f, C::brassD }, { 0xff1d1815, 0xffc28a5c, 0xfff1e6cd, 0xffcbbd9c, 0xff3d4a63, C::woodD } };
static constexpr float kLamps[6][2] = { { 124, 56 }, { 338, 56 }, { 124, 122 }, { 246, 120 }, { 104, 184 }, { 268, 184 } };

class OttoPicture : public HousePicture<House>
{
public:
    OttoPicture() { hiddenPet = bOut; h->reset (1, Memory(), Rules()); backdrop(); }
    pix::String key() const override { return "Home is " + (h->half ? noteName (h->tonic) + " half-flat" : noteName (h->tonic)); }
    pix::String title() const override { const pix::String m (h->scale().name); return h->part == oTaqsim ? pix::String (kCast[h->lead].name) + " alone, in " + kMaqam[h->maqam].name : h->part == oOver ? pix::String ("Coffee") : (h->part == oSamai ? "Sama'i " : h->part == oLonga ? "Longa " : "Song in ") + m + ", " + h->beat().name; }
    pix::String aside() const override
    {
        const auto& m = kMaqam[h->maqam]; pix::String s = pix::String ("Maqam ") + m.name + ": " + m.mood + ". "; if (h->part == oTaqsim) return s + "A taqsim: one of them alone, with no beat"; if (h->part == oOver) return s + "That was the last of the set"; s += pix::String (h->part == oSamai ? "A sama'i" : h->part == oLonga ? "A longa, to finish" : "A song") + " in " + h->beat().name + ". ";
        switch (h->now_) { case 'V': return s + "The verse"; case 'H': return s + "The high part"; case 'A': return s + "Off visiting maqam " + h->scale().name; case 'S': return s + kCast[h->lead].name + " takes a solo"; case 'D': return s + "Just the drum"; default: return s + "Everyone: the refrain"; }
    }
    pix::String status (int i) const override
    {
        const auto s = doing (i, "In the coffee room"); if (! s.isEmpty()) return s; if (h->part == oOver) return "Reaching for the coffee"; if (h->part == oTaqsim) return i == h->lead ? "Improvising, alone" : i == Tarek ? "Listening, hands still" : h->p[i].nq ? "Holding the home note" : "Listening"; if (i == Tarek) return h->now_ == 'D' ? "A break, all to himself" : pix::String ("Playing ") + h->beat().name;
        switch (h->now_) { case 'D': return "Leaving it to Tarek"; case 'S': return i == h->lead ? "Taking a solo" : "Keeping it going underneath"; case 'V': case 'H': return h->p[i].nq > 12 ? "Playing the tune" : h->p[i].nq ? "Answering" : "Waiting for the refrain"; default: return "Playing the tune with everyone"; }
    }
    mp::Strip strip (int i) const override
    {
        if (i < 3) { if (h->metric()) return score (i, h->lineAt, h->lineAt + h->len); const auto& r = h->p[i]; const int a = r.nq ? r.q[0].at : h->n; return score (i, a, std::max (a + 32, r.nq ? r.q[r.nq - 1].at + 12 : a)); }
        mp::Strip s; if (! h->sounding (i)) return s; const auto& q = h->beat(); const float w = 1.0f / (float) q.steps; const int now = h->metric() ? std::max (0, h->n - 2 - h->lineAt) % q.steps : -1; for (int b = 0; b < q.steps; ++b) { const char c = q.hits[b]; if (c == '.') continue; s.marks.push_back ({ (float) b * w, w * 0.85f, c == 'D' ? 0.0f : c == 'T' ? 1.0f : 0.6f, c == 'k' ? 2 : 0, running && b == now }); } if (now >= 0) s.marks.push_back ({ (float) now * w, 0, 0.5f, 3, true }); return s;
    }
private:
    pix::String diaryText (const Diary& d) const override
    {
        const auto& A = kCast[std::clamp (d.a, 0, 3)]; const auto& B = kCast[std::clamp (d.b, 0, 3)]; const pix::String a (A.name), b (B.name); switch (d.line)
        {
            case dUp: return "The coffee's on. Samira is still tuning"; case dPiece: return pix::String ("A set in ") + kMaqam[std::clamp (d.a, 0, kMaqams - 1)].name + ": " + kMaqam[std::clamp (d.a, 0, kMaqams - 1)].mood; case dStage: return (d.a == oSamai ? "A sama'i, in " : d.a == oLonga ? "A longa to finish, in " : "A song, in ") + pix::String (kIqa[std::clamp (d.b, 0, kIqas - 1)].name);
            case dSolo: return d.a == Tarek ? "Drum break!" : a + " is improvising"; case dVoted: return d.b == qEnd ? "Two agreed: time to finish" : "Two agreed: another set"; case dKey: return "Two agreed: home will be " + noteName (d.a) + " next time";
            case dPet: switch (d.a) { case bPegs: return "Simsim is sitting on Yusuf's tuning pegs"; case bFeather: return "Simsim has taken Yusuf's plectrum. It's a feather"; case bSeeds: return "Simsim is keeping seeds in the spare drum"; case bWalk: return "Simsim is walking on the qanun"; case bSing: return "Simsim is singing along"; case bMirror: return "Simsim has met the bird in the mirror"; case bNap: return "Simsim is asleep on the shelf"; case bOut: return "Simsim has gone out"; case bFig: return "Simsim is eating the figs"; case bCall: return "Simsim is telling Leyla how it goes"; case bCoffee: return "Simsim has had some coffee"; case kTricks: return "Simsim has brought something back for " + b; default: return {}; }
            default: return usual (d, " is having a coffee");
        }
    }
    pix::String sayText (int say, int pick) const override
    {
        static const std::vector<const char*> w[kSays] = { {}, { "With pleasure", "Why not", "On my eyes", "Of course" }, { "Not in this maqam", "After my coffee", "My mother would hear" }, { "After this verse", "In a while", "Slowly, slowly" }, { "I need some air", "My coffee's getting cold", "Back for the refrain" }, { "Somebody has to stay" }, { "Shall I read your cup?", "Look at the lights", "There goes the last ferry" }, { "Any more baklava?", "Who finished the figs?", "Tea or coffee?" },
            { "That's a quarter tone FLAT!", "It's in TEN! Ten!", "You call that a taqsim?", "My uncle wrote that!" }, { "Sorry. Have some coffee", "It was a good quarter tone", "Friends" }, { "Hmph.", "I'll play the home note, then" }, { "Enough of that" }, { "I heard you from the stairs", "Play that bit again" }, { "Aman, aman!", "Ya salam!", "Do that again" }, { "Not NOW!" }, { "They said WHAT?" }, { "Leave us alone!" }, { "Shall we?", "Come on, everyone", "What do you say?" }, { "All right then", "Fine by me" }, { "Ya salam!", "Bravo!", "Beautiful", "Again! Again!" },
            { "Not on the pegs!", "I'd just tuned that!" }, { "That's MY feather!", "Give it back!", "Get your own feathers" }, { "Why does this drum rattle?", "Seeds. Again." }, { "She's in the right maqam", "Mind the strings!" }, { "The figs!", "Leave some for us" }, { "Yes, yes, I know the tune", "Everyone's a critic" }, { "No coffee for birds!", "Now she'll never sleep" }, { "For me? A button.", "Thank you. I think." } }; return choose (w[std::clamp (say, 0, (int) kSays - 1)], pick);
    }
    void backdrop(); void sky (pix::Graphics&); void kit (pix::Graphics&, int i, bool held, float x, float foot); void people (pix::Graphics&, const Person&); void bird (pix::Graphics&); void picture() override;
};

void OttoPicture::backdrop()
{
    pix::Graphics g (bg); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    // a low tiled roof with deep eaves, and painted boards
    for (int y = 0; y < 18; ++y) { const float i = std::floor (6 + (18 - y) * 4.6f); p (y % 4 == 3 ? 0xff7a3a26 : 0xffa04f33, i, 14.0f + y, 410 - 2 * i, 1); if (y % 4 == 1) for (float x = i + (y % 8 < 4 ? 2.0f : 6.0f); x < 408 - i; x += 8) p (0xff7a3a26, x, 14.0f + y, 1, 3); } p (C::trim, 4, 31, 402, 3); p (C::trimD, 4, 33, 402, 1); for (int i = 0; i < 33; ++i) p (C::trimD, 10.0f + i * 12, 34, 3, 3); p (C::clapD, 292, 4, 12, 16); p (C::trim, 290, 3, 16, 2);
    p (C::clap, 14, 37, 382, 197); for (int y = 37; y < 234; y += 5) { p (C::clapD, 14, (float) y, 382, 1); p (C::clapL, 14, (float) y + 1, 382, 1); } for (float x : { 14.0f, 393.0f }) p (C::trim, x, 37, 3, 197);
    auto room = [&] (float x, float y, uint32 wall, uint32 low, uint32 trim) { p (wall, x, y, 160, 62); p (low, x, y + 40, 160, 18); p (trim, x, y + 39, 160, 1); p (C::wood, x, y, 160, 3); for (int i = 0; i < 10; ++i) p (C::woodL, x + 6 + i * 16, y + 3, 4, 2); p (0xff9a6a3c, x, y + 58, 160, 4); for (int i = 0; i < 6; ++i) p (C::wood, x + 14 + i * 27, y + 58, 1, 4); };
    auto tiles = [&] (float x, float y, int m, int rows) { for (int j = 0; j < rows; ++j) for (int i = 0; i < m; ++i) { const float a = x + i * 8, b = y + j * 8; p (C::w, a, b, 8, 8); p (C::tileL, a, b, 7, 7); p ((i + j) % 2 ? C::tile : C::tileD, a + 1, b + 1, 5, 5); p (C::w, a + 3, b + 1, 1, 5); p (C::w, a + 1, b + 3, 5, 1); p ((i + j) % 2 ? C::red : C::w, a + 3, b + 3, 1, 1); } };
    room (22, 36, 0xff38526e, 0xff2b4058, 0xff7f9bb5); room (228, 36, 0xffc9a05c, 0xffa57e42, 0xffecd194); room (22, 102, 0xff7c3345, 0xff602433, 0xffc97f78); room (228, 102, 0xff3f6b57, 0xff2f5343, 0xff93bd9e); room (22, 168, 0xffe6d3a8, 0xffcdb988, 0xffa88f5c); room (228, 168, 0xffb5653a, 0xff8f4b2a, 0xffe7a873); tiles (22, 208, 20, 2); tiles (228, 142, 20, 2);
    p (C::trim, 186, 36, 38, 194); p (C::trimD, 186, 36, 2, 194); p (C::trimD, 222, 36, 2, 194); for (float y : { 98.0f, 164.0f }) { p (C::woodD, 18, y, 374, 4); p (C::woodL, 18, y, 374, 1); } p (0xff8d8676, 14, 230, 382, 4);
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 11; ++i) { p (C::red, 190.0f + i * 3, kFloorY[f] - 6.0f - i * 6, 6, 2); p (C::wood, 190.0f + i * 3, kFloorY[f] - 4.0f - i * 6, 6, 1); p (C::brassD, 192.0f + i * 3, kFloorY[f] - 18.0f - i * 6, 1, 12); p (C::wood, 191.0f + i * 3, kFloorY[f] - 19.0f - i * 6, 4, 1); }
    auto window = [&] (float x, float y, float w, float h2) { p (C::trim, x - 2, y - 2, w + 4, h2 + 4); p (C::trimD, x - 3, y + h2 + 1, w + 6, 2); g.setColour (pix::Colour (0u)); for (int j = 0; j < (int) h2; ++j) for (int i = 0; i < (int) w; ++i) bg.d[(size_t) ((((int) y + j) * 410 + (int) x + i) * 4 + 3)] = 0; }; auto kilim = [&] (float x, float y, float w, uint32 a, uint32 b) { p (a, x, y - 2, w, 2); for (float i = 0; i < w - 3; i += 6) p (b, x + i + 1, y - 2, 3, 1); p (C::w, x - 1, y - 2, 1, 2); p (C::w, x + w, y - 2, 1, 2); };
    auto stool = [&] (float x, float y) { p (C::red, x - 7, y - 9, 13, 3); p (C::brass, x - 7, y - 7, 13, 1); p (C::woodD, x - 6, y - 6, 2, 6); p (C::woodD, x + 3, y - 6, 2, 6); };
    // Yusuf: ouds on the wall, a music stand
    window (30, 46, 24, 28); kilim (62, 98, 70, C::red, C::brass); stool (92, 98); for (float x : { 150.0f, 170.0f }) { disc (g, C::honey, x, 72, 7, 8); for (int i = -2; i < 3; ++i) p (C::wood, x + i * 3, 66, 1, 13); p (C::k, x - 2, 70, 4, 4); p (C::woodD, x - 1, 48, 3, 18); p (C::woodD, x - 1, 46, 7, 3); } p (C::woodD, 62, 74, 14, 9); p (C::w, 63, 75, 5, 7); p (C::w, 70, 75, 5, 7); p (C::woodD, 68, 83, 2, 15);
    // Leyla: books, reeds in a jar, a high window
    window (358, 46, 24, 28); kilim (266, 98, 72, C::tileD, C::copper); stool (300, 98); p (C::woodD, 236, 50, 22, 2); p (C::woodD, 236, 64, 30, 2); p (C::woodD, 236, 78, 30, 2); for (int i = 0; i < 9; ++i) { static constexpr uint32 b[4] = { C::red, C::green, C::tile, C::w }; p (b[(i * 3) % 4], 238.0f + i * 3, 56.0f + i % 2, 2, 8.0f - i % 2); p (b[(i * 5 + 1) % 4], 238.0f + i * 3, 70.0f + i % 3, 2, 8.0f - i % 3); } p (C::tile, 374, 86, 10, 12); p (C::w, 374, 89, 10, 1); for (int i = 0; i < 4; ++i) line (g, C::honey, 376.0f + i * 2, 86, 371.0f + i * 5, 66);
    // Samira: a hanging rug, a low table for the qanun, a chest
    window (30, 112, 24, 28); kilim (62, 164, 84, C::green, C::w); stool (92, 164); p (C::redD, 142, 110, 32, 26); p (C::tileD, 144, 112, 28, 22); for (int i = 0; i < 3; ++i) for (int k = -3; k <= 3; ++k) p (i == 1 ? C::brass : C::red, 151.0f + i * 7 - (3 - std::abs (k)), 123.0f + k, (float) (3 - std::abs (k)) * 2 + 1, 1); for (int i = 0; i < 10; ++i) p (C::w, 143.0f + i * 3, 136, 1, 3); p (C::wood, 152, 148, 26, 16); p (C::brass, 164, 153, 2, 3); p (C::woodL, 152, 148, 26, 1);
    // the coffee room: a long low divan, a brass tray, a mirror, a shelf
    p (C::redD, 312, 152, 70, 12); p (C::red, 312, 148, 70, 6); for (int i = 0; i < 3; ++i) { static constexpr uint32 b[3] = { C::brass, C::tile, C::w }; p (b[i], 316.0f + i * 22, 140, 16, 9); p (C::redD, 319.0f + i * 22, 143, 10, 1); } p (C::brass, 288, 150, 26, 2); p (C::brassD, 294, 152, 2, 12); p (C::brassD, 306, 152, 2, 12); line (g, C::brassD, 295, 163, 307, 153); p (C::copper, 298, 144, 5, 6); p (C::woodD, 302, 145, 6, 1); p (C::w, 291, 147, 3, 3); p (C::w, 309, 147, 3, 3);
    disc (g, C::brass, 366, 124, 9, 11); disc (g, 0xffb9d6d8, 366, 124, 7, 9); p (C::woodD, 354, 134, 24, 2); p (C::woodD, 250, 118, 28, 2); disc (g, C::copper, 272, 114, 3, 4); p (C::tile, 253, 111, 5, 7);
    // the kitchen: a copper range, a table with figs, jars, a front door the colour of the sea
    p (C::w, 74, 196, 28, 34); p (C::trimD, 74, 196, 28, 2); p (C::k, 79, 212, 18, 14); p (C::copper, 78, 188, 9, 8); p (C::copper, 90, 190, 9, 6); p (C::woodD, 87, 190, 3, 1); p (C::woodL, 112, 207, 34, 3); p (C::woodD, 115, 210, 3, 20); p (C::woodD, 140, 210, 3, 20); p (C::woodD, 126, 184, 40, 2); for (int i = 0; i < 6; ++i) { static constexpr uint32 b[3] = { C::tile, C::red, C::brass }; p (b[i % 3], 128.0f + i * 6, 178, 4, 6); p (C::w, 128.0f + i * 6, 177, 4, 1); } p (C::green, 156, 200, 22, 30); p (0xff2b5a42, 156, 214, 22, 1); p (C::brass, 175, 205, 1, 5); p (C::brass, 175, 219, 1, 5); p (C::copper, 40, 178, 10, 2); p (C::copper, 54, 178, 8, 2); p (C::copper, 42, 180, 6, 5); p (C::copper, 56, 180, 4, 4); p (C::tileD, 13, 186, 10, 44); p (C::tileL, 15, 189, 6, 10); p (C::brass, 20, 210, 2, 2);
    // Tarek: drums along the wall
    kilim (268, 230, 74, C::redD, C::brass); stool (312, 230); p (C::woodD, 350, 200, 36, 2); auto goblet = [&] (float x, float y, uint32 c) { p (C::w, x - 6, y - 22, 12, 2); p (c, x - 6, y - 20, 12, 6); p (c, x - 4, y - 14, 8, 3); p (c, x - 2, y - 11, 5, 6); p (c, x - 4, y - 5, 9, 5); p (C::brass, x - 6, y - 17, 12, 1); }; goblet (358, 200, C::tile); goblet (376, 200, C::copper); goblet (356, 230, C::green); goblet (374, 230, C::red); goblet (334, 230, C::tileD);
    for (float x : { 288.0f, 306.0f }) { disc (g, C::woodL, x, 188, 8, 8); disc (g, C::w, x, 188, 6, 6); for (int i = 0; i < 6; ++i) p (C::brass, x + 7 * std::cos (i * 1.05f) - 1, 188 + 7 * std::sin (i * 1.05f) - 1, 2, 2); }
}

void OttoPicture::sky (pix::Graphics& g)
{
    // the old city across the water, as it gets later: each piece in the set turns the sky down a little
    const float late = std::clamp ((float) h->nth / 5, 0.0f, 1.0f), tt = (float) t; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; auto mix = [late] (uint32 a, uint32 b) { return pix::Colour (a).interpolatedWith (pix::Colour (b), late).getARGB(); }; static constexpr uint32 a[5] = { 0xff45467e, 0xff8a5584, 0xffcf6f72, 0xfff0a066, 0xfff8ca85 }, b[5] = { 0xff0a1030, 0xff0f173d, 0xff16204a, 0xff202c5a, 0xff2d3a6a }; for (int i = 0; i < 5; ++i) p (mix (a[i], b[i]), 0, (float) i * 7, 410, 8); p (mix (a[4], b[4]), 0, 34, 410, 180);
    if (late > 0.3f) for (int i = 0; i < 44; ++i) p (shade (std::sin (tt * 1.5f + i) > 0.6f ? 0xffffffff : 0xffaebadf, late), (float) ((i * 89) % 410), (float) ((i * 31) % 26), 1, 1); disc (g, 0xfffbeecb, 84, 10, 7, 7); disc (g, mix (a[0], b[0]), 87, 8, 6, 6);
    p (mix (0xffb9665a, C::sea), 0, 212, 410, 20); for (int i = 0; i < 16; ++i) for (float x : { 0.0f, 397.0f }) p (mix (0xffffc890, C::seaL), x + std::fmod (i * 5.0f + tt * 2, 13.0f), 213.0f + i, 4, 1); p (0xff7d7564, 0, 231, 410, 15); for (int i = 0; i < 34; ++i) p (0xff645d4e, (float) i * 12 + (i % 2) * 3, 231, 1, 15); p (0xff958c78, 0, 231, 410, 1);
    for (int i = 0; i < 3; ++i) { const float x = std::fmod (i * 170.0f + tt * (8 + i * 2), 460.0f) - 25, y = 6.0f + i * 4 + 2 * std::sin (tt * 0.7f + i), f = std::sin (tt * 5 + i * 2) > 0 ? 1.0f : -1.0f; p (C::w, x, y, 2, 1); p (C::w, x - 3, y - f, 3, 1); p (C::w, x + 2, y - f, 3, 1); }
    const float wx[3][3] = { { 30, 46, 24 }, { 358, 46, 24 }, { 30, 112, 24 } }; for (int k = 0; k < 3; ++k)
    {   // what's in each window: domes, minarets, lights, and a ferry going by
        const float x = wx[k][0], y = wx[k][1]; g.saveState(); g.reduceClipRegion ((int) x, (int) y, 24, 28); for (int i = 0; i < 4; ++i) p (mix (a[i + 1], b[i + 1]), x, y + i * 5, 24, 6); const uint32 town = mix (0xff5d3f5e, 0xff0c1230); disc (g, town, x + 10.0f + k * 2, y + 17, 6, 5); p (town, x, y + 17, 24, 4); p (town, x + 2.0f + k, y + 6, 1, 12); p (town, x + 19.0f - k, y + 8, 1, 10); p (town, x + 1.0f + k, y + 9, 3, 1); for (int i = 0; i < 5; ++i) p (late > 0.2f ? 0xffffd98a : 0xffe8a878, x + 2 + (i * 7 + k * 3) % 21, y + 18.0f + i % 3, 1, 1); p (mix (0xffb9665a, C::sea), x, y + 21, 24, 8); for (int i = 0; i < 5; ++i) p (mix (0xffffc890, C::seaL), x + std::fmod (i * 9.0f + tt * 2, 26.0f) - 2, y + 22.0f + i, 3, 1); const float f = std::fmod (tt * 2.4f + k * 40, 90.0f) - 14; p (C::w, x + f, y + 21, 11, 2); p (C::w, x + f + 2, y + 19, 6, 2); p (C::red, x + f + 4, y + 17, 2, 2); p (0xffffe9a0, x + f + 1, y + 21, 1, 1); p (0xffffe9a0, x + f + 5, y + 21, 1, 1); g.restoreState();
    }
}

void OttoPicture::kit (pix::Graphics& g, int i, bool held, float x, float foot)
{
    auto p = [&g] (uint32 c, float a, float b, float w, float h2) { px (g, c, a, b, w, h2); }; if (i == Yusuf)
    {
        const float bx = held ? x - 2 : x + 14, by = foot - (held ? 15.0f : 8.0f), tx = held ? x + 24 : x + 21, ty = foot - (held ? 25.0f : 36.0f); line (g, C::woodD, bx, by - 1, tx, ty, 3); disc (g, C::wood, bx - 1, by + 1, 10, 7); disc (g, C::honey, bx, by, 9, 6); disc (g, C::k, bx + 1, by, 3, 2); disc (g, C::woodL, bx + 1, by, 2, 1); p (C::woodD, bx - 6, by - 2, 2, 4); line (g, 0xfff3e6c0, bx - 4, by, tx, ty + 1); if (held) { line (g, C::woodD, tx + 1, ty, tx + 6, ty - 6, 3); for (int k = 0; k < 3; ++k) p (C::w, tx + 1.0f + k * 2, ty - 4.0f - k * 2, 1, 2); } else p (C::woodD, tx, ty - 1, 7, 3);
    }
    else if (i == Leyla) { if (held) { line (g, C::honey, x + 4, foot - 26, x + 22, foot - 8, 2); line (g, 0xffa06f2c, x + 4, foot - 25, x + 22, foot - 7); p (C::k, x + 3, foot - 27, 3, 2); for (int k = 0; k < 4; ++k) p (C::woodD, x + 11.0f + k * 3, foot - 19.0f + k * 3, 1, 1); } else { p (C::honey, x + 9, foot - 2, 26, 2); p (C::k, x + 8, foot - 2, 2, 2); } }
    else if (i == Samira) { p (C::woodD, x + 13, foot - 12, 2, 12); p (C::woodD, x + 41, foot - 12, 2, 12); p (C::wood, x + 10, foot - 15, 36, 3); p (C::woodL, x + 9, foot - 18, 38, 3); p (C::honey, x + 11, foot - 20, 34, 2); p (C::w, x + 40, foot - 19, 4, 1); for (int k = 0; k < 10; ++k) p (running && beat[Samira] > 0.2f && (k + (int) (t * 14)) % 3 == 0 ? 0xffffffff : 0xffe8d5a0, x + 12.0f + k * 3, foot - 21, 2, 1); p (C::brass, x + 9, foot - 20, 2, 4); }
    else if (held) { p (C::tile, x + 2, foot - 17, 13, 8); p (C::brass, x + 6, foot - 17, 1, 8); p (C::tileD, x - 3, foot - 15, 5, 5); p (C::tile, x - 8, foot - 17, 5, 9); p (C::w, x + 15, foot - 18, 2, 10); }
    else { p (C::w, x + 9, foot - 21, 12, 2); p (C::tile, x + 9, foot - 19, 12, 7); p (C::brass, x + 9, foot - 16, 12, 1); p (C::tileD, x + 13, foot - 12, 5, 7); p (C::tile, x + 10, foot - 5, 10, 5); }
}
void OttoPicture::people (pix::Graphics& g, const Person& r)
{
    const auto& c = kLook[r.id]; auto p = [&g] (uint32 a, float x, float y, float w, float h2) { px (g, a, x, y, w, h2); }; const float tt = (float) t; const auto q = person (g, r, c, false, r.id == Leyla || r.id == Samira); const float X = q.x - 5, Y = q.y, H = q.x - 4, hy = q.head; const bool R = q.right, on = running && h->sounding (r.id);
    if (r.id == Yusuf) { p (0xff5b5348, H - 1, hy - 3, 10, 4); p (0xff6f6658, H, hy - 4, 8, 2); p (0xff453e35, R ? H + 6 : H - 2, hy, 5, 1); p (c.hair, R ? H - 1 : H + 7, hy, 2, 5); p (c.hair, R ? H + 3 : H, hy + 5, 5, 2); p (C::w, X + 4, Y - 22, 2, 5); p (C::brass, X + 4, Y - 17, 2, 1); }
    if (r.id == Leyla) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 2 : H + 5, hy, 5, 13); p (C::brass, R ? H : H + 7, hy + 6, 1, 2); p (C::w, X, Y - 22, 10, 1); }
    if (r.id == Samira) { p (C::brass, H - 1, hy - 2, 10, 2); p (c.hair, H - 1, hy - 4, 10, 3); p (c.hair, R ? H - 2 : H + 6, hy, 4, 9); disc (g, c.hair, R ? H : H + 8, hy - 4, 4, 3); p (C::brass, R ? H + 1 : H + 6, hy + 6, 1, 3); p (C::brass, X, Y - 13, 10, 1); }
    if (r.id == Tarek) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 1 : H + 6, hy, 3, 5); p (c.hair, H, hy + 6, 8, 4); p (c.skin, R ? H + 4 : H + 1, hy + 6, 3, 1); p (C::red, X, Y - 13, 10, 2); p (0xff39506b, X, Y - 22, 3, 9); p (0xff39506b, X + 7, Y - 22, 3, 9); }
    if (! q.seated) { arms (g, r, c, q); return; } if (r.id != Samira) kit (g, r.id, true, q.x, q.foot); const float b = on ? std::round (beat[r.id] * 2) : 0;
    if (r.id == Yusuf) { hand (g, c, X, Y - 19, q.x - 5, q.foot - 16 + b); hand (g, c, X + 8, Y - 19, q.x + 14 + (on ? 4 * std::sin (tt * 1.1f) : 0), q.foot - 23 - (on ? 1.5f * std::sin (tt * 1.1f) : 0)); } else if (r.id == Leyla) { hand (g, c, X + 8, Y - 19, q.x + 10, q.foot - 21); hand (g, c, X + 7, Y - 17, q.x + 15, q.foot - 15 - b * 0.5f); }
    else if (r.id == Samira) { const float s = on ? 4 * std::sin (tt * 1.7f) : 0; hand (g, c, X + 8, Y - 19, q.x + 14 + s, q.foot - 22 + (b > 0 ? 0.0f : 1.0f)); hand (g, c, X + 8, Y - 17, q.x + 24 + s, q.foot - 23 + b * 0.5f); } else { const float u = on && h->metric() && beat[Tarek] < 0.55f ? 3.0f : 0.0f; hand (g, c, X + 1, Y - 19, q.x + 9, q.foot - 20); hand (g, c, X + 8, Y - 19, q.x + 16 + u, q.foot - 16); }
}

/** Simsim: a hoopoe, with a crest that goes up whenever anything interesting happens. */
void OttoPicture::bird (pix::Graphics& g)
{
    const auto& m = h->pet; const float tt = (float) t, X = std::round (at[4].x), Y = std::round (at[4].y); const bool u = m.dir > 0; if (m.act == bOut && ! m.going) return; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; auto q = [&] (uint32 c, float a, float b, float w, float h2) { p (c, u ? X + a : X - a - w, Y + b, w, h2); };
    auto head = [&] (float a, float b, bool up, bool shut) { q (C::buff, a, b, 5, 5); q (C::k, a + 3, b + 1, 1, shut ? 0.0f : 1.0f); if (shut) q (C::buffD, a + 3, b + 2, 1, 1); q (C::k, a + 5, b + 2, 4, 1); q (C::k, a + 9, b + 3, 2, 1); if (up) for (int i = 0; i < 5; ++i) { const float z = 0.5f + i * 0.42f, l = 6; for (int j = 1; j <= (int) l; ++j) q (j == (int) l ? C::k : C::buff, a + 2 + std::cos (z) * j * 0.95f, b + 1 - std::sin (z) * j, 1, 1); } else { q (C::buff, a - 4, b - 1, 6, 2); q (C::k, a - 6, b - 1, 2, 1); } };
    if (m.going)
    {   // flying, all wings
        const float f = std::sin (tt * 17), l = 7 + 3 * std::abs (f); q (C::buff, -5, -6, 10, 4); q (C::k, -10, -5, 5, 2); q (C::w, -8, -4, 1, 1); head (4, -9, false, false); for (int i = 0; i < (int) l; ++i) { const float y = f > 0 ? -7.0f - i : -3.0f + i; q (i % 3 == 1 ? C::w : C::k, -3 - i * 0.3f, y, 7 - i * 0.4f, 1); } if (m.carrying) q (C::brass, 14, -6, 3, 2); return;
    }
    const bool busy = m.act == bWalk, singing = m.act == bSing || m.act == bCall, asleep = m.act == bNap; const float hop = running && (busy || m.act == bCoffee) ? std::round (std::abs (std::sin (tt * (m.act == bCoffee ? 15 : 7)))) * 2 : 0, bob = singing && running ? std::round (std::sin (tt * 8)) : 0; const bool peck = (m.act == bFig || m.act == bSeeds) && std::fmod (tt, 1.4f) < 0.5f;
    q (C::buff, -4, -8 - hop, 8, 6); q (C::k, -5, -7 - hop, 6, 1); q (C::w, -5, -6 - hop, 6, 1); q (C::k, -5, -5 - hop, 6, 1); q (C::w, -5, -4 - hop, 5, 1); q (C::k, -10, -4 - hop, 6, 2); q (C::w, -8, -4 - hop, 1, 2); q (0xff5a4a40, -1, -2 - hop, 1, 2); q (0xff5a4a40, 2, -2 - hop, 1, 2);
    if (asleep) { head (0, -11, false, true); for (int i = 0; i < 2; ++i) { const float z = std::fmod (tt * 0.3f + i * 0.5f, 1.0f), x = X + 9 + z * 6, y = Y - 14 - z * 12; p (0xc0ffffff, x, y, 4, 1); p (0xc0ffffff, x + 1, y + 1, 2, 1); p (0xc0ffffff, x, y + 2, 4, 1); } return; } if (peck) { head (4, -6, false, false); return; } head (1, -13 - hop + bob, singing || m.act == bMirror || m.act == bCoffee || std::fmod (tt, 7.0f) < 1.2f, false); if (m.act == bFeather || m.carrying) { q (C::w, 9, -11 - hop, 8, 1); q (0xffd9cdb0, 10, -10 - hop, 6, 1); }
    if (singing && running) notes (g, C::brass, X + (u ? 12.0f : -12.0f), Y - 14, 3); if (busy && running) notes (g, C::brass, X, Y - 16, 2); if (m.act == bMirror) { p (C::buffD, 367, 118, 4, 4); p (C::k, 364, 120, 3, 1); for (int i = 0; i < 3; ++i) p (C::buffD, 368.0f + i * 2, 115, 1, 3); }
}

void OttoPicture::picture()
{
    pix::Graphics g (lo); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const float tt = (float) t; sky (g); for (size_t i = 0; i < bg.d.size(); i += 4) if (bg.d[i + 3]) for (int k = 0; k < 4; ++k) lo.d[i + (size_t) k] = bg.d[i + (size_t) k]; static constexpr float pane[3][2] = { { 30, 46 }, { 358, 46 }, { 30, 112 } }; for (auto& w : pane) { p (C::trim, w[0] + 11, w[1], 2, 28); p (C::trim, w[0], w[1] + 11, 24, 1); }
    wash (g, 0xff0b0d22, 0xffffe0a0); for (int i = 0; i < 6; ++i)
    {   // coloured glass lamps on chains
        static constexpr uint32 glass[4] = { 0xffe2574a, 0xff4fb0c4, 0xfff2b84a, 0xff63b07e }; const float x = kLamps[i][0], y = kLamps[i][1], top = y < 100 ? 39.0f : y < 170 ? 105.0f : 171.0f, f = 0.8f + 0.2f * std::sin (tt * 2 + i * 1.7f); for (float j = top; j < y - 6; j += 2) p (C::brassD, x, j, 1, 1); p (C::brass, x - 3, y - 7, 7, 1); disc (g, glass[i % 4], x + 0.5f, y - 1, 5, 5); for (int k = 0; k < 6; ++k) p (glass[(i + k + 1) % 4], x - 4 + (k * 3) % 9, y - 4.0f + (k * 5) % 7, 2, 1); p (0xfffff3c0, x, y - 2, 1, 3); p (C::brass, x - 1, y + 4, 3, 1); for (int k = 4; k > 0; --k) { g.setColour (pix::Colour (0xffffcf7a).withAlpha (0.04f * f)); g.fillEllipse (x - k * 6.0f, y - k * 5.5f, k * 12.0f, k * 11.0f); }
    }
    { const float z = 0.5f + 0.5f * std::sin (tt * 9); p (0xffff8a2a, 83, 221 - z, 10, 4 + z); p (0xffffd45a, 86, 223 - z, 4, 2); } const bool eaten = h->pet.act == bFig && ! h->pet.going; p (C::w, 122, 204, 13, 3); if (! eaten) p (0xff5b3a68, 124, 201, 4, 3); p (0xff5b3a68, 129, 201, 4, 3); p (C::copper, 138, 201, 4, 6); for (int i = 0; i < 4; ++i) { const float q = std::fmod (tt * 0.3f + i * 0.25f, 1.0f); p (shade (0xffffffff, 0.4f * (1 - q)), 300 + 2 * std::sin (tt + i * 2), 143 - q * 14, 2, 2); p (shade (0xffffffff, 0.35f * (1 - q)), 297 + std::sin (tt + i) * 2 + q * 8, 3 - q * 5, 4, 3); }
    kit (g, Samira, true, (float) kCast[Samira].homeX, 164); for (auto& r : h->p) if (! own (r) && r.id != Samira) kit (g, r.id, false, (float) kCast[r.id].homeX, (float) kFloorY[kRoom[kCast[r.id].room].floor]); for (auto& r : h->p) people (g, r); bird (g);
}
} // namespace otto

std::unique_ptr<mp::Picture> mp::ottoPicture() { return std::make_unique<otto::OttoPicture>(); }
