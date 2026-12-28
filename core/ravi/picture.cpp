// The Ravi house as a picture: a merchant's old house above the river, with steps down to the water, everyone in it, and a monkey.
#include "../acoustic/picture.h"
#include "house.h"

namespace ravi
{
namespace C { enum : uint32 { w = 0xfffbf3df, k = 0xff1b1012, sand = 0xffd9a566, sandD = 0xffb98348, sandL = 0xffecc48a, teak = 0xff6e3b22, teakD = 0xff482413, teakL = 0xffa1633a, gold = 0xfff0b63a, goldD = 0xffb47c1e, pink = 0xffd9587a, teal = 0xff1f8a86, tealD = 0xff146561, red = 0xffc33a2c, saffron = 0xffef8a24, leaf = 0xff5d8f3f, steel = 0xffc9ccc8, steelD = 0xff8a9090, fur = 0xffa37d56, furD = 0xff7a5838, face = 0xffe3a88a, blue = 0xff2f4f94, gourd = 0xffc8813a, gourdD = 0xff98571f }; }
static constexpr Look kLook[4] = { { 0xff20140f, 0xffb87a50, 0xfff4ead2, 0xffd9c9a6, 0xfff0e4c8, 0xff7a4a28 }, { 0xff2a1a12, 0xffa86b45, C::saffron, 0xffc96b12, 0xfff4ead2, 0xff7a4a28 }, { 0xff1a100e, 0xffc48a60, 0xffc7365f, 0xff8f1f44, 0xffd84a72, C::gold }, { 0xff31302f, 0xff96603c, C::teal, C::tealD, 0xfff4ead2, 0xff5a3219 } };
static constexpr float kLamps[6][2] = { { 166, 50 }, { 282, 50 }, { 168, 116 }, { 372, 116 }, { 104, 182 }, { 246, 182 } };

class RaviPicture : public HousePicture<House>
{
public:
    RaviPicture() { h->reset (1, Memory(), Rules()); backdrop(); }
    pix::String key() const override { return "Sa is " + noteName (h->tonic); }
    pix::String title() const override { return pix::String (h->now().name) + ": " + (h->part == cAlap ? "alap" : h->part == cJor ? "jor" : h->part == cOver ? "that's the end of it" : (std::string (h->part == cSlow ? "slow gat in " : h->part == cMid ? "middle gat in " : h->part == cFast ? "fast gat in " : "jhala in ") + h->beat().name).c_str()); }
    pix::String aside() const override
    {
        pix::String s = pix::String (h->now().name) + ", a raga for " + h->now().when + ". "; switch (h->part) { case cAlap: return s + "The alap: no beat yet, just the notes, one by one"; case cJor: return s + "The jor: now there's a pulse"; case cOver: return s + "That's the end of it"; default: return s + (h->part == cSlow ? "Slow gat" : h->part == cMid ? "Middle gat" : h->part == cFast ? "Fast gat" : "Jhala") + " in " + h->beat().name + ", beat " + pix::String (h->beatNow() + 1) + " of " + pix::String (h->beat().beats); }
    }
    pix::String status (int i) const override
    {
        const auto s = doing (i, "Out on the terrace"); if (! s.isEmpty()) return s; if (h->part == cOver) return "Having a breather"; if (i == Meena) return "Keeping the drone going"; if (i == Dev) return ! h->metric() ? (h->part == cAlap ? "Listening. Not yet" : "Warming his hands up") : h->doing == wLehra ? "Tabla solo" : h->tihai >= 0 && h->n > h->tihai ? "Tihai: three times, then the one" : h->part == cSlow ? "Keeping time, slowly" : "Keeping time";
        if (h->part <= cJor) return i == h->lead ? "Playing the " + pix::String (kPart[h->part] == kPart[0] ? "alap" : "jor") : pix::String ("Listening"); if (h->doing == wLehra) return i == h->lead ? "Keeping the tune going for Dev" : "Counting"; if (i != h->lead) return h->p[i].nq ? "Playing the tune underneath" : "Counting"; if (h->tihai >= 0 && h->n > h->tihai) return "Tihai: three times, then the one"; return h->part == cJhala ? "Playing the jhala" : h->doing == wGat ? "Playing the tune" : h->doing == wAntara ? "Playing the high part of the tune" : h->doing == wTaan ? "Off on a fast run" : "Making it up";
    }
    mp::Strip strip (int i) const override
    {
        const int L = h->metric() ? h->cycleSteps() : 64, from = h->metric() ? h->sam : (h->n - 2) / 64 * 64; if (i < 2) { if (h->metric()) return score (i, from, from + L); const auto& r = h->p[i]; const int a = r.nq ? r.q[0].at : h->n; return score (i, a, std::max (a + 32, r.nq ? r.q[r.nq - 1].at + 14 : a)); }
        mp::Strip s; if (! h->sounding (i)) return s; if (i == Meena) { const int c = (h->n - 2) / 26 * 26; static constexpr int st[4] = { 0, 7, 12, 18 }; static constexpr float hy[4] = { 0.45f, 1, 1, 0 }; for (int k = 0; k < 4; ++k) { const float a = (float) st[k] / 26; s.marks.push_back ({ a, 1 - a, hy[k] - 0.06f * (float) (k == 2), k % 3, running && h->n - 2 - c >= st[k] && h->n - 2 - c < st[k] + 5 }); } s.marks.push_back ({ (float) (h->n - 2 - c) / 26, 0, 0.5f, 3, true }); return s; }
        const auto& T = h->beat(); const float w = 1.0f / (float) T.beats; const int now = h->beatNow(); for (int b = 0; b < T.beats; ++b) s.marks.push_back ({ (float) b * w, w * 0.8f, b == 0 ? 1.0f : (T.claps >> b) & 1 ? 0.75f : std::strchr ("DHG", T.bols[b]) ? 0.45f : 0.1f, b == 0 ? 0 : (T.claps >> b) & 1 ? 1 : 2, running && h->metric() && b == now }); return s;
    }
private:
    pix::String diaryText (const Diary& d) const override
    {
        const auto& A = kCast[std::clamp (d.a, 0, 3)]; const auto& B = kCast[std::clamp (d.b, 0, 3)]; const pix::String a (A.name), b (B.name); switch (d.line)
        {
            case dUp: return "Everyone's tuned up. More or less"; case dPiece: return pix::String ("Raga ") + kRaga[std::clamp (d.a, 0, kRagas - 1)].name + ", for " + kRaga[std::clamp (d.a, 0, kRagas - 1)].when; case dStage: return d.a == cJor ? "The jor: there's a pulse now" : d.a == cSlow ? "Here comes the tabla" : d.a == cMid ? "Twice as fast" : d.a == cFast ? "Twice as fast again" : d.a == cJhala ? "The jhala. Hold on to something" : "And that's it. Wah!";
            case dSolo: return d.a == Dev ? "A solo from Dev" : a + " has the floor"; case dVoted: return d.b == qEnd ? "Two agreed: time to finish" : "Two agreed: another raga"; case dKey: return "Two agreed: Sa will be " + noteName (d.a) + " next time";
            case dPet: switch (d.a) { case mHang: return "Chiku is swinging from the ceiling"; case mMango: return pix::String ("Chiku has stolen a ") + kFood[std::clamp (d.b, 0, kFoods - 1)]; case mEat: return pix::String ("Chiku is eating the ") + kFood[std::clamp (d.b, 0, kFoods - 1)] + " in peace"; case mDrum: return "Chiku is on the tabla"; case mPluck: return "Chiku is helping with the sitar"; case mClap: return "Chiku is keeping tala, quite well"; case mCopy: return "Chiku is being " + b; case mSleep: return "Chiku is asleep"; case mHammer: return "Chiku has got Dev's tuning hammer"; case mShawl: return "Chiku is wearing Meena's shawl"; case mBell: return "Chiku is ringing the bell"; case mFlute: return "Chiku has found the spare bansuri"; case kTricks: return b + " wants the tabla back"; default: return {}; }
            default: return usual (d, " is watching the river");
        }
    }
    pix::String sayText (int say, int pick) const override
    {
        static const std::vector<const char*> w[kSays] = { {}, { "Certainly", "Why not", "As you like", "Good idea" }, { "Not in this raga", "No, no, no", "My teacher would weep" }, { "After this cycle", "In a while", "Patience" }, { "My legs have gone to sleep", "I need some air", "Back before the jhala" }, { "Somebody has to stay" }, { "Look at the river", "There's a breeze at last", "So many kites" }, { "Chai?", "Who ate the jalebi?", "More ginger" },
            { "That note is FORBIDDEN!", "You rushed the tihai!", "I was on the one!", "Call that a meend?" }, { "Sorry. Have some chai", "You were on the one", "Friends" }, { "Hmph.", "I'll just count, then" }, { "Enough of that" }, { "I heard you from upstairs", "Show me that again" }, { "Kya baat hai!", "Wah!", "Do that again" }, { "Not NOW!" }, { "They said WHAT?" }, { "Leave us alone!" }, { "Shall we?", "Go on, let's", "Everyone?" }, { "All right then", "Fine by me" }, { "Wah! Wah!", "Kya baat hai!", "Beautiful", "Shabash!" },
            { "Off! Off my tabla!", "He's not bad, actually", "Those aren't bongos!" }, { "Put it back!", "Thief!", "Come back with that!", "I was saving that!", "Stop that monkey!" }, { "Not the high strings!", "Chiku, no!" }, { "Is that meant to be me?", "I don't look like that" }, { "Give me the hammer!", "I need that to tune!" }, { "He's on the beat!", "Even the monkey can count" }, { "My shawl!", "It suits him, sadly" }, { "That's the wrong end", "Don't lick it" } }; return choose (w[std::clamp (say, 0, (int) kSays - 1)], pick);
    }
    float petMiddle() const override { return h->pet.act == mHang && ! h->pet.going ? 8.0f : -7.0f; }
    int hour() const { static constexpr int of[kRagas] = { 0, 0, 1, 2, 2, 3, 3, 3, 3, 3, 4, 3 }; return of[h->raga]; }      // 0 dusk, 1 dawn, 2 morning, 3 night, 4 rain
    void backdrop(); void sky (pix::Graphics&); void river (pix::Graphics&); void kit (pix::Graphics&, int i, bool held, float x, float foot); void people (pix::Graphics&, const Person&); void monkey (pix::Graphics&); static void food (pix::Graphics&, int what, float x, float y); void picture() override;
};

void RaviPicture::backdrop()
{
    pix::Graphics g (bg); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    // the roof: a parapet, two small domed pavilions, flags. The sky is left clear
    p (C::sandD, 12, 28, 386, 7); p (C::sandL, 12, 27, 386, 2); for (int i = 0; i < 48; ++i) { p (C::sand, 14.0f + i * 8, 22, 5, 6); p (C::sandL, 15.0f + i * 8, 21, 3, 1); }
    for (float cx : { 60.0f, 350.0f }) { disc (g, C::sandL, cx, 11, 13, 8); p (C::sand, cx - 15, 11, 30, 3); for (float a : { -13.0f, -5.0f, 3.0f, 11.0f }) p (C::sandD, cx + a, 14, 2, 14); p (C::gold, cx - 1, 0, 2, 4); }
    p (C::sand, 14, 34, 382, 200); for (int y = 34, r = 0; y < 234; y += 9, ++r) for (int x = 14; x < 396; x += 16) { p (C::sandD, (float) x, (float) y, std::min (16.0f, 396.0f - x), 1); if (x + (r % 2 ? 8 : 0) < 395) p (C::sandD, x + (r % 2 ? 8.0f : 0.0f), (float) y, 1, 9); }
    auto room = [&] (float x, float y, uint32 wall, uint32 low, uint32 trim) { p (wall, x, y, 160, 62); p (low, x, y + 42, 160, 16); p (trim, x, y + 41, 160, 1); p (trim, x, y + 5, 160, 1); for (int i = 0; i < 20; ++i) { p (trim, x + 3 + i * 8, y + 1, 2, 2); p (trim, x + 4 + i * 8, y + 3, 1, 1); } p (0xffd8c7a0, x, y + 58, 160, 4); for (int i = 0; i < 10; ++i) p (0xffb39c70, x + i * 16 + (y > 100 ? 6 : 0), y + 58, 1, 4); };
    room (22, 36, 0xffd4785f, 0xffb75c48, 0xfff0b48a); room (228, 36, 0xff3c8f8a, 0xff2c7470, 0xff9ad3c4); room (22, 102, 0xffcf8fa0, 0xffb06f86, 0xfff3c9cf); room (22, 168, 0xffe0b354, 0xffc4923a, 0xfff7dd9a); room (228, 168, 0xff4b5f9c, 0xff3a4a80, 0xffa9b9e4);
    p (C::sandL, 186, 36, 38, 194); p (C::sandD, 186, 36, 2, 194); p (C::sandD, 222, 36, 2, 194); for (float y : { 98.0f, 164.0f }) { p (C::teakD, 18, y, 374, 4); p (C::teakL, 18, y, 374, 1); } p (C::sandD, 14, 230, 382, 4);
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 11; ++i) { p (C::sandL, 190.0f + i * 3, kFloorY[f] - 6.0f - i * 6, 6, 2); p (C::sandD, 190.0f + i * 3, kFloorY[f] - 4.0f - i * 6, 6, 4); }
    auto niche = [&] (float x, float y, float w, float h2, uint32 in, uint32 rim) { arch (g, rim, x - 2, y - 2, w + 4, h2 + 2, w * 0.6f); arch (g, in, x, y, w, h2, w * 0.55f); }; auto rug = [&] (float x, float y, float w, uint32 a, uint32 b) { p (a, x, y - 3, w, 3); p (b, x + 2, y - 2, w - 4, 1); for (float i = 0; i < w; i += 4) p (C::w, x + i, y - 1, 1, 1); };
    auto bolster = [&] (float x, float y, uint32 c) { disc (g, c, x, y - 5, 9, 4); p (C::gold, x - 9, y - 6, 1, 3); p (C::gold, x + 8, y - 6, 1, 3); };
    // Kiran: a window on the river, a second sitar on the wall
    niche (32, 46, 22, 28, 0, C::sandL); rug (58, 98, 84, C::red, C::gold); bolster (70, 95, C::teal); line (g, C::teakD, 152, 46, 158, 82, 2); disc (g, C::gourd, 159, 84, 6, 6); disc (g, C::gourdD, 159, 85, 3, 3); disc (g, C::gourd, 152, 50, 3, 3);
    // Arjun: shelves of flutes, a peacock feather in a jar, a niche
    niche (350, 46, 24, 28, 0, 0xff9ad3c4); p (C::teakD, 236, 56, 30, 2); p (C::teakD, 236, 68, 30, 2); for (int i = 0; i < 6; ++i) { p (i % 2 ? 0xffd9a860 : 0xffc38e44, 239, 52.0f + i % 3, 22.0f - i, 1); p (0xffd9a860, 238.0f + i * 4, 60, 2, 8); } p (C::blue, 368, 84, 8, 14); line (g, C::leaf, 372, 84, 378, 68); disc (g, C::teal, 379, 66, 4, 4); disc (g, C::blue, 379, 66, 2, 2); rug (268, 98, 74, C::blue, C::saffron); bolster (284, 95, C::saffron);
    // Meena: a carved screen, a shawl on a peg, garlands
    niche (30, 112, 22, 28, 0, 0xfff3c9cf); rug (58, 164, 84, C::tealD, C::pink); bolster (70, 161, C::gold); for (int i = 0; i < 6; ++i) for (int j = 0; j < 8; ++j) { p (0xffa4546c, 128.0f + i * 7, 112.0f + j * 4, 6, 3); p (0xfff3c9cf, 130.0f + i * 7, 113.0f + j * 4, 2, 1); } for (int i = 0; i < 26; ++i) p (i % 2 ? C::saffron : C::gold, 56.0f + i * 2.6f, 108 + 4 * std::sin (i * 0.4f), 2, 2);
    // the terrace is open to the river, so it's left clear; a rope bed and a carved rail go over it
    // the kitchen: a clay stove, brass pots, a table, a bell by the door
    p (0xffb0532f, 76, 212, 30, 18); p (C::k, 82, 219, 8, 11); p (0xffb0532f, 78, 208, 26, 4); disc (g, C::gold, 90, 204, 9, 5); p (C::goldD, 82, 203, 17, 1); p (C::teakL, 112, 208, 36, 3); p (C::teakD, 115, 211, 3, 19); p (C::teakD, 142, 211, 3, 19); p (C::teakD, 52, 184, 26, 2); for (int i = 0; i < 4; ++i) { disc (g, i % 2 ? C::gold : C::steel, 56.0f + i * 6, 181, 2, 3); } p (C::steel, 156, 206, 14, 24); p (C::steelD, 156, 212, 14, 1); p (C::steelD, 162, 200, 2, 6);
    arch (g, C::teakD, 13, 184, 10, 46, 8); p (C::gold, 20, 208, 2, 3); p (C::goldD, 34, 174, 1, 12); disc (g, C::gold, 34, 188, 4, 4); p (C::goldD, 30, 191, 9, 1); for (int i = 0; i < 5; ++i) disc (g, i % 2 ? C::red : C::leaf, 120.0f + i * 9, 176, 2, 3);
    // Dev: a wall of drums, a mirror-work hanging
    rug (262, 230, 100, C::saffron, C::red); bolster (292, 227, C::red); p (C::teakD, 352, 190, 34, 2); p (C::teakD, 352, 210, 34, 2); for (int i = 0; i < 3; ++i) { p (C::teakL, 354.0f + i * 11, 181, 8, 9); p (C::w, 354.0f + i * 11, 180, 8, 2); p (C::steel, 354.0f + i * 11, 201, 9, 9); p (C::w, 354.0f + i * 11, 200, 9, 2); } p (C::red, 262, 180, 26, 20); for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) p ((i + j) % 2 ? C::gold : C::w, 265.0f + i * 6, 183.0f + j * 6, 2, 2); for (int i = 0; i < 6; ++i) p (C::gold, 263.0f + i * 5, 200, 1, 3);
    for (int i = 0; i < 6; ++i) { const float x = kLamps[i][0], y = kLamps[i][1]; p (C::goldD, x, y - 13, 1, 9); p (C::gold, x - 4, y - 4, 9, 2); p (C::gold, x - 3, y + 5, 7, 2); }
}

void RaviPicture::sky (pix::Graphics& g)
{
    static constexpr uint32 air[5][6] = { { 0xff3d3566, 0xff6b4478, 0xffa65678, 0xffdf7a62, 0xfff3a25c, 0xfff7c57a }, { 0xff5d6fa6, 0xff8f8db8, 0xffc7a3b4, 0xfff0b8a0, 0xfff9cf9a, 0xfffbe2ae }, { 0xff4f96c9, 0xff6eacd6, 0xff8fc1df, 0xffb2d5e4, 0xffd3e5e2, 0xffe9edd6 }, { 0xff0b1030, 0xff10183f, 0xff18224f, 0xff222f60, 0xff2e3c6e, 0xff3b4a7a }, { 0xff4a5560, 0xff56626d, 0xff65727b, 0xff74828a, 0xff849298, 0xff93a1a5 } };
    const int H = hour(); const float tt = (float) t; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; for (int i = 0; i < 6; ++i) { p (air[H][i], 0, (float) i * 5, 410, 5); } p (air[H][5], 0, 30, 410, 202); p (0xffc9a26b, 0, 232, 410, 14); for (int i = 0; i < 4; ++i) p (i % 2 ? 0xffb58d56 : 0xffdab683, 0, 234.0f + i * 3, 410, 1); for (float x : { 0.0f, 396.0f }) for (int i = 0; i < 12; ++i) p (i % 2 ? C::sandD : C::sand, x, 172.0f + i * 5, 14, 5);
    if (H == 3) for (int i = 0; i < 40; ++i) p (std::sin (tt * 1.7f + i) > 0.7f ? 0xffffffff : 0xffaab3dd, (float) ((i * 97) % 410), (float) ((i * 37) % 27), 1, 1); if (H == 3) { disc (g, 0xfff4efd8, 206, 11, 7, 7); disc (g, 0xff131b45, 209, 9, 6, 6); } if (H < 3) disc (g, H == 2 ? 0xfffff3c0 : 0xffffd27a, H == 1 ? 120.0f : 206, H == 2 ? 9.0f : 16.0f, 7, 7);
    if (H != 3 && H != 4) for (int i = 0; i < 3; ++i) { const float x = 120 + i * 80 + 14 * std::sin (tt * 0.5f + i * 2), y = 9 + 5 * std::sin (tt * 0.8f + i); static constexpr uint32 kc[3] = { C::red, C::teal, C::pink }; for (int k = -3; k <= 3; ++k) p (kc[i], x - (3 - std::abs (k)), y + k, (float) (3 - std::abs (k)) * 2 + 1, 1); line (g, shade (0xffffffff, 0.35f), x, y + 3, x + 14, 27); }
}
/** The view from the terrace. */
void RaviPicture::river (pix::Graphics& g)
{
    static constexpr uint32 wet[5][2] = { { 0xffa85a5e, 0xfff0a56a }, { 0xffa99aa8, 0xfff6d7a8 }, { 0xff4f8fae, 0xffbfe0e4 }, { 0xff182450, 0xff5468a8 }, { 0xff5b6b72, 0xff93a4a8 } }; const int H = hour(); const float tt = (float) t; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; g.saveState(); g.reduceClipRegion (228, 102, 160, 62); static constexpr uint32 dusk[5][3] = { { 0xffb9607a, 0xffe58a62, 0xfff6b468 }, { 0xffc7a3b4, 0xfff0b8a0, 0xfff9cf9a }, { 0xff8fc1df, 0xffb2d5e4, 0xffd3e5e2 }, { 0xff18224f, 0xff222f60, 0xff2e3c6e }, { 0xff65727b, 0xff74828a, 0xff849298 } }; for (int i = 0; i < 3; ++i) p (dusk[H][i], 228, 102.0f + i * 8, 160, 9); p (H == 3 ? 0xff1d2650 : H == 4 ? 0xff76838a : 0xffa77c78, 228, 126, 160, 5); for (int i = 0; i < 14; ++i) p (H == 3 ? 0xff141b40 : 0xff8b6468, 230.0f + i * 12, 126.0f - (i * 5) % 7, 7, (float) ((i * 5) % 7)); p (wet[H][0], 228, 131, 160, 33);
    for (int i = 0; i < 24; ++i) { const float x = 228 + std::fmod (i * 41.0f + tt * (2 + i % 3), 166.0f) - 4; p (wet[H][1], x, 133.0f + (i * 7) % 19, 4.0f + i % 4, 1); } { const float x = 224 + std::fmod (tt * 3.2f, 190.0f) - 14; p (C::teakD, x, 140, 20, 3); p (C::teakD, x + 2, 143, 16, 1); p (C::teakD, x - 2, 139, 3, 1); p (C::teakD, x + 19, 139, 3, 1); p (C::k, x + 12, 133, 3, 7); p (C::k, x + 12, 130, 3, 3); line (g, C::teakD, x + 14, 134, x + 21, 146); }
    if (H == 0 || H == 3) for (int i = 0; i < 6; ++i) { const float x = 232 + std::fmod (i * 29.0f + tt * 1.5f, 156.0f), y = 146.0f + i % 3 * 3 + 0.8f * std::sin (tt * 2 + i); p (C::leaf, x, y + 1, 3, 1); p (0xffffd778, x + 1, y - 1, 1, 2); } if (H == 4) for (int i = 0; i < 60; ++i) { const float z = std::fmod (i * 0.137f + tt * 1.6f, 1.0f); p (shade (0xffdfe9ee, 0.5f), 228.0f + (i * 47) % 160 - z * 6, 102 + z * 62, 1, 4); }
    p (C::sandL, 228, 160, 160, 4); g.restoreState(); for (float x : { 228.0f, 306.0f, 384.0f }) { p (C::sandL, x, 102, 4, 62); p (C::sandD, x, 102, 1, 62); } for (int k = 0; k < 2; ++k) for (int i = 0; i < 74; ++i) { const float u = std::abs ((float) i - 37) / 37, y = 11 * u * u; p (C::sandL, 232.0f + k * 78 + i, 102, 1, 2 + y); }
    p (C::sandL, 228, 146, 160, 2); for (int i = 0; i < 26; ++i) { p (C::sandL, 230.0f + i * 6, 148, 2, 12); p (C::sandL, 232.0f + i * 6, 151.0f + (i % 2) * 4, 4, 1); } p (C::teakL, 316, 149, 62, 3); p (0xffe9dcc0, 318, 147, 58, 3); for (int i = 0; i < 9; ++i) p (C::red, 320.0f + i * 6, 148, 3, 1); p (C::teakL, 317, 146, 3, 18); p (C::teakL, 374, 146, 3, 18);
}

/** Somebody's instrument, in their hands or put down where they left it. */
void RaviPicture::kit (pix::Graphics& g, int i, bool held, float x, float foot)
{
    auto p = [&g] (uint32 c, float a, float b, float w, float h2) { px (g, c, a, b, w, h2); }; const float shake = held && running ? std::round (beat[i]) : 0; const float tt = (float) t;
    if (i == Kiran)
    {
        const float bx = held ? x - 6 : x + 2, by = foot - 9, tx = held ? x + 31 : x + 36, ty = foot - (held ? 30.0f : 34.0f); line (g, C::teakD, bx, by - 1, tx, ty - 1, 4); line (g, C::teakL, bx, by - 1, tx, ty - 1, 2); disc (g, C::gourd, tx - 5, ty + 8, 4, 4); disc (g, C::gourdD, tx - 5, ty + 9, 2, 2); disc (g, C::gourdD, bx, by, 8, 7); disc (g, C::gourd, bx, by - 1, 7, 6); disc (g, C::teakL, bx, by - 1, 4, 4); p (C::w, bx - 2, by - 1, 4, 1); for (int k = 0; k < 4; ++k) p (C::w, tx - 6 + k * 2, ty - 3 + k * -1 + 4, 1, 2); line (g, shake > 0 ? 0xffffffff : 0xffe8d9a8, bx, by - 2, tx, ty - 1);
        for (int k = 0; k < 7; ++k) { const float u = 0.3f + 0.09f * (float) k; p (C::gold, bx + (tx - bx) * u, by + (ty - by) * u - 1, 1, 3); }
    }
    else if (i == Arjun) { if (! held) { p (0xffd9a860, x + 6, foot - 4, 28, 2); return; } const float y = foot - 17 + shake * 0.4f; p (0xffd9a860, x - 1, y, 27, 2); p (0xffb57f3a, x - 1, y + 1, 27, 1); for (int k = 0; k < 6; ++k) p (C::teakD, x + 10 + k * 2.5f, y, 1, 1); p (C::red, x + 6, y, 1, 2); p (C::red, x + 23, y, 1, 2); }
    else if (i == Meena) { const float bx = x + 10, by = foot - 8, lean = held ? 0 : 5; line (g, C::teakD, bx - 1, by - 5, bx - 1 + lean, foot - 46, 4); line (g, C::teakL, bx, by - 5, bx + lean, foot - 46, 2); disc (g, C::gourdD, bx, by, 8, 8); disc (g, C::gourd, bx - 1, by - 1, 7, 7); disc (g, C::w, bx, by, 2, 2); line (g, 0xfff3e6bc, bx, by, bx + lean, foot - 45); for (int k = 0; k < 2; ++k) { p (C::w, bx - 4 + lean, foot - 45.0f + k * 4, 2, 2); p (C::w, bx + 4 + lean, foot - 43.0f + k * 4, 2, 2); } if (h->sounding (Meena) && running) for (int k = 0; k < 3; ++k) { const float z = std::fmod (tt * 0.6f + k * 0.33f, 1.0f); g.setColour (pix::Colour (C::gold).withAlpha (0.5f * (1 - z))); g.fillRect ((int) (bx + 9 + z * 12), (int) (by - 6 - z * 10), 2, 2); } }
    else
    {   // the wooden one for the right hand, the metal one for the left, each on a ring of cloth
        const float a = x + 18, b = x + 31; const float hop = running && beat[Dev] > 0.5f ? 1.0f : 0.0f; p (C::red, a - 6, foot - 3, 12, 3); p (C::pink, b - 7, foot - 3, 14, 3); for (int k = 0; k < 11; ++k) p (k % 3 ? C::teak : C::teakL, a - 5 - (k > 5 ? 1 : 0), foot - 14 + k, 10 + (k > 5 ? 2 : 0), 1); disc (g, C::steel, b, foot - 8, 7, 6); disc (g, C::steelD, b + 2, foot - 6, 4, 4); p (C::w, a - 5, foot - 16 + hop, 10, 2); p (C::k, a - 2, foot - 16 + hop, 4, 1); p (C::w, b - 6, foot - 15 + hop, 12, 2); p (C::k, b - 3, foot - 15 + hop, 4, 1); for (int k = 0; k < 4; ++k) p (0xffe8d9a8, a - 4.0f + k * 3, foot - 13, 1, 8);
    }
}
void RaviPicture::people (pix::Graphics& g, const Person& r)
{
    const auto& c = kLook[r.id]; auto p = [&g] (uint32 a, float x, float y, float w, float h2) { px (g, a, x, y, w, h2); }; const float tt = (float) t; const auto q = person (g, r, c, true, r.id == Meena); const float X = q.x - 5, Y = q.y, H = q.x - 4, hy = q.head; const bool R = q.right, on = running && h->sounding (r.id);
    if (r.id == Kiran) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 1 : H + 6, hy, 3, 6); p (c.hair, R ? H + 4 : H + 1, hy + 6, 4, 1); p (C::red, X, Y - 22, 10, 2); }
    if (r.id == Arjun) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 2 : H + 6, hy, 4, 11); p (C::red, R ? H + 6 : H + 1, hy + 1, 1, 2); }
    if (r.id == Meena) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 2 : H + 6, hy, 4, 7); disc (g, c.hair, R ? H - 2 : H + 10, hy + 5, 3, 3); p (C::w, R ? H - 4 : H + 9, hy + 2, 3, 2); p (C::red, R ? H + 5 : H + 2, hy + 1, 1, 1); p (C::gold, R ? H + 1 : H + 7, hy + 6, 1, 2); line (g, C::gold, R ? X : X + 9, Y - 22, R ? X + 9 : X, Y - 12, 2); }
    if (r.id == Dev) { p (C::red, H - 1, hy - 3, 10, 4); p (C::saffron, H - 1, hy - 1, 10, 1); disc (g, C::red, R ? H + 1 : H + 7, hy - 4, 4, 2); p (c.hair, R ? H + 3 : H, hy + 5, 5, 1); p (c.hair, R ? H + 2 : H + 5, hy + 7, 1, 2); p (0xff14504c, X, Y - 22, 3, 12); p (0xff14504c, X + 7, Y - 22, 3, 12); }
    if (! q.seated) { arms (g, r, c, q); return; } kit (g, r.id, true, q.x, q.foot); const float b = on ? std::round (beat[r.id] * 2) : 0;
    if (r.id == Kiran) { hand (g, c, X, Y - 20, q.x - 9 + b, q.foot - 12); hand (g, c, X + 8, Y - 20, q.x + 12 + 5 * std::sin (tt * 0.9f) * (on ? 1.0f : 0.0f), q.foot - 23 - 3 * std::sin (tt * 0.9f) * (on ? 1.0f : 0.0f)); } else if (r.id == Arjun) { const float f = q.foot - 17; hand (g, c, X + 8, Y - 19, q.x + 9, f); hand (g, c, X + 6, Y - 17, q.x + 16, f + 1 - b * 0.5f); }
    else if (r.id == Meena) { const float s = on ? std::sin (tt * 1.6f) : 0; hand (g, c, X + 7, Y - 19, q.x + 8, q.foot - 25 + s * 2); hand (g, c, X, Y - 19, q.x - 5, q.foot - 10); } else { const bool lively = on && h->metric(); const float u = lively && beat[Dev] < 0.55f ? 4.0f : 0.0f; hand (g, c, X + 7, Y - 19, q.x + 16, q.foot - 19 - u); hand (g, c, X + 8, Y - 20, q.x + 28, q.foot - 18 - (lively ? 4 - u : 0)); }
}

/** Something to eat. x is its middle and y what it stands on. */
void RaviPicture::food (pix::Graphics& g, int what, float x, float y)
{
    auto p = [&g] (uint32 c, float a, float b, float w, float h2) { px (g, c, a, b, w, h2); }; switch (what)
    {
        case fMango: p (C::saffron, x - 2, y - 5, 5, 5); p (0xffe0662a, x + 1, y - 4, 2, 3); p (C::leaf, x, y - 7, 2, 2); break; case fBanana: p (0xfff6d743, x - 3, y - 3, 6, 2); p (0xfff6d743, x - 4, y - 5, 2, 3); p (0xfff6d743, x + 2, y - 4, 2, 2); p (C::teakD, x - 4, y - 6, 1, 1); break;
        case fSamosa: for (int i = 0; i < 5; ++i) p (i == 4 ? 0xffa9702a : 0xffd99a44, x - (float) i * 0.7f, y - 5 + (float) i, 1 + (float) i * 1.4f, 1); break; case fLaddu: p (0xffffc24a, x - 2, y - 4, 5, 4); p (0xffffc24a, x - 1, y - 5, 3, 1); p (0xffd98a1c, x + 1, y - 2, 1, 1); p (0xffd98a1c, x - 1, y - 3, 1, 1); break;
        case fRoti: for (int i = 0; i < 3; ++i) p (i % 2 ? 0xffd9b070 : 0xfff0d29a, x - 4, y - 1 - (float) i, 8, 1); p (0xffb07a3a, x - 1, y - 3, 2, 1); break; default: break;
    }
}
void RaviPicture::monkey (pix::Graphics& g)
{
    const auto& m = h->pet; const float tt = (float) t, X = std::round (at[4].x), Y = std::round (at[4].y); const bool u = m.dir > 0; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; auto q = [&] (uint32 c, float a, float b, float w, float h2) { p (c, u ? X + a : X - a - w, Y + b, w, h2); };
    auto head = [&] (float a, float b, bool shut) { q (C::fur, a, b, 9, 7); q (C::furD, a + 1, b - 1, 7, 1); q (C::face, a - 1, b + 2, 2, 3); q (C::face, a + 9, b + 2, 1, 2); q (C::face, a + 3, b + 2, 6, 5); q (C::k, a + 4, b + 3, 1, shut ? 1.0f : 2.0f); q (C::k, a + 7, b + 3, 1, shut ? 1.0f : 2.0f); q (C::furD, a + 5, b + 6, 3, 1); }; auto limb = [&] (float a, float b, float c, float d) { line (g, C::fur, u ? X + a : X - a - 2, Y + b, u ? X + c : X - c - 2, Y + d, 2); }; auto tail = [&] (float a, float b, float s) { for (int i = 0; i < 14; ++i) { const float z = (float) i / 13; q (C::furD, a - 8 * std::sin (z * 2.6f), b - 12 * z + s * z, 2, 2); } };
    if (m.going)
    {   // leaping
        const float a = std::sin (tt * 14); tail (-6, -4, 3 * a); q (C::fur, -7, -10, 13, 6); limb (-6, -5, -9 - a * 3, 0); limb (-3, -5, -3 + a * 3, 0); limb (3, -5, 5 - a * 3, 0); limb (5, -6, 10 + a * 3, -2); head (4, -15, false); if (m.carrying) food (g, h->loot, X + (u ? 15.0f : -15.0f), Y - 5); return;
    }
    if (m.act == mHang) { const float s = std::round (3 * std::sin (tt * 2)); line (g, C::fur, X - 1, Y - 2, X - 3 + s, Y + 7, 2); line (g, C::fur, X + 2, Y - 2, X + 3 + s, Y + 7, 2); p (C::fur, X - 4 + s, Y + 10, 9, 9); p (C::face, X - 2 + s, Y + 12, 5, 6); p (C::fur, X - 4 + s, Y + 3, 9, 8); p (C::face, X - 3 + s, Y + 5, 7, 5); p (C::k, X - 2 + s, Y + 6, 1, 2); p (C::k, X + 2 + s, Y + 6, 1, 2); line (g, C::fur, X - 3 + s, Y + 18, X - 5 + s * 1.6f, Y + 24, 2); line (g, C::fur, X + 3 + s, Y + 18, X + 5 + s * 1.6f, Y + 24, 2); for (int i = 0; i < 10; ++i) p (C::furD, X + 4 + s + 4 * std::sin (i * 0.4f), Y + 18 + i, 2, 1); return; }
    if (m.act == mSleep) { const float b = std::round (0.5f + 0.5f * std::sin (tt * 1.4f)); q (C::fur, -8, -7 - b, 15, 7 + b); head (3, -8, true); for (int i = 0; i < 12; ++i) q (C::furD, -10.0f + i, -1, 1, 2); for (int i = 0; i < 2; ++i) { const float z = std::fmod (tt * 0.3f + i * 0.5f, 1.0f), x = X + 12 + z * 6, y = Y - 12 - z * 12; p (0xc0ffffff, x, y, 4, 1); p (0xc0ffffff, x + 1, y + 1, 2, 1); p (0xc0ffffff, x, y + 2, 4, 1); } return; }
    // sitting up, and busy
    const float bob = running ? std::round (std::abs (std::sin (tt * 4))) : 0; tail (-6, -2, 2 * std::sin (tt * 2)); q (C::fur, -5, -10, 10, 9); q (C::face, 0, -8, 4, 6); q (C::fur, -6, -4, 7, 4); q (C::furD, 2, -2, 6, 2); q (C::face, 6, -2, 3, 2); const bool beatNow = running && h->metric() && (h->beat().claps >> std::max (0, h->beatNow())) & 1;
    if (m.act == mShawl) { q (0xffc7365f, -7, -13, 12, 11); q (C::gold, -7, -3, 12, 1); q (0xffc7365f, -2, -20, 11, 5); q (C::gold, -2, -16, 3, 1); head (-1, -18 + bob, false); q (0xffc7365f, -2, -21 + bob, 10, 3); q (0xffc7365f, -3, -19 + bob, 3, 10); return; } head (-1, -18 + bob, m.act == mClap && std::fmod (tt, 3.0f) < 1.6f);
    switch (m.act)
    {
        case mMango: limb (2, -9, 8, -10); food (g, h->loot, X + (u ? 10.0f : -10.0f), Y - 8); break; case mEat: { const float c = running && std::sin (tt * 7) > 0 ? 1.0f : 0.0f; limb (2, -9, 9, -13 + c); limb (2, -7, 9, -11 + c); food (g, h->loot, X + (u ? 10.0f : -10.0f), Y - 9 + c); if (c > 0) { q (C::sandL, 12, -6, 1, 1); q (C::sandL, 8, -3, 1, 1); } break; } case mDrum: { const float s = running ? 4 * std::sin (tt * 16) : 0; const float d = X < 320 ? 1.0f : -1.0f; line (g, C::fur, X + d * 3, Y - 9, X + d * 13, Y - 18 + s, 2); line (g, C::fur, X + d * 3, Y - 7, X + d * 15, Y - 18 - s, 2); notes (g, C::gold, X, Y - 22, 2); break; } case mPluck: { const float s = running ? 2 * std::sin (tt * 9) : 0; line (g, C::fur, X - 3, Y - 9, X - 11, Y - 18 + s, 2); notes (g, C::gold, X - 8, Y - 22, 2); break; }
        case mClap: { const float s = beatNow ? 1.0f : 5.0f; limb (3, -10, 8, -10 - s); limb (3, -7, 8, -8 + s * 0.6f); if (beatNow) { q (C::gold, 12, -14, 2, 1); q (C::gold, 12, -8, 2, 1); q (C::gold, 13, -11, 3, 1); } break; } case mHammer: { const float s = running ? std::round (2 * std::sin (tt * 8)) : 0; limb (2, -9, 8, -13 + s); q (C::steelD, 8, -20 + s, 2, 9); q (C::steel, 6, -22 + s, 6, 3); break; } case mBell: { const float s = running ? 2 * std::sin (tt * 12) : 0; line (g, C::fur, X, Y - 10, 33 + s, 193, 2); break; }
        case mFlute: q (0xffd9a860, 5, -13 + bob, 18, 2); limb (2, -9, 10, -12); if (std::fmod (tt, 4.0f) < 2) notes (g, C::pink, X + (u ? 18.0f : -18.0f), Y - 16, 1); break; case mCopy: switch (m.mark) { case Kiran: line (g, C::teakL, X - 5, Y - 5, X + 17, Y - 19, 2); limb (2, -9, 9, -11); break; case Arjun: q (C::teakL, 5, -13 + bob, 14, 1); limb (2, -9, 10, -12); break; case Meena: q (C::leaf, 7, -24, 1, 24); limb (2, -9, 7, -12 + bob); break; default: { const float s = running ? 3 * std::sin (tt * 11) : 0; limb (3, -8, 9, -4 + s); limb (2, -7, 8, -4 - s); break; } } break; default: limb (2, -8, 5, -3); break;
    }
}

void RaviPicture::picture()
{
    pix::Graphics g (lo); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const float tt = (float) t; sky (g); for (size_t i = 0; i < bg.d.size(); i += 4) if (bg.d[i + 3]) for (int k = 0; k < 4; ++k) lo.d[i + (size_t) k] = bg.d[i + (size_t) k]; river (g);
    // the windows look out on the same sky
    static constexpr uint32 out[5] = { 0xffe88a62, 0xfff5c9a2, 0xff9fcbe0, 0xff18224f, 0xff74828a }; static constexpr float pane[3][3] = { { 32, 46, 22 }, { 350, 46, 24 }, { 30, 112, 22 } }; for (auto& w : pane) { arch (g, out[hour()], w[0], w[1], w[2], 28, w[2] * 0.55f); p (C::teakD, w[0] + w[2] / 2 - 1, w[1] + 1, 1, 27); for (int i = 1; i < 4; ++i) p (C::teakD, w[0], w[1] + 6 + i * 6, w[2], 1); if (hour() == 3) p (0xffffffff, w[0] + 6, w[1] + 9, 1, 1); if (hour() == 4) for (int i = 0; i < 5; ++i) p (0x80e8f0f4, w[0] + 2 + i * 4, w[1] + 8 + std::fmod (tt * 30 + i * 7, 18.0f), 1, 3); }
    wash (g, 0xff1a0d1c, 0xffffe2a0); const bool night = hour() == 3 || hour() == 0; for (int i = 0; i < 6; ++i) { const float x = kLamps[i][0], y = kLamps[i][1], f = 0.7f + 0.3f * std::sin (tt * 7 + i * 2.1f) * std::sin (tt * 3.1f + i); static constexpr uint32 glass[3] = { 0xffffc860, 0xffff8f70, 0xff8fe0c8 }; p (glass[i % 3], x - 3, y - 2, 7, 7); p (0xfffff4c8, x, y - 1 + (f < 0.7f ? 1 : 0), 1, 4); if (night) for (int k = 4; k > 0; --k) { g.setColour (pix::Colour (0xffffc860).withAlpha (0.045f * f)); g.fillEllipse (x - k * 6.0f, y - k * 5.0f, k * 12.0f, k * 10.0f); } }
    { const float z = 0.5f + 0.5f * std::sin (tt * 9); p (0xffff8a2a, 83, 224 - z, 6, 6 + z); p (0xffffd45a, 85, 227 - z, 2, 3); for (int i = 0; i < 3; ++i) { const float q = std::fmod (tt * 0.35f + i * 0.33f, 1.0f); p (shade (0xffffffff, 0.35f * (1 - q)), 89 + 2 * std::sin (tt + i * 2), 198 - q * 16, 3, 3); } } for (int i = 0; i < kFoods; ++i) if (h->gone[i] <= h->bar()) food (g, i, kFoodX[i], 208); p (C::teal, 137, 202, 5, 6);
    for (auto& q : kHang) { line (g, C::teakL, q[0], q[1] - 26, q[0], q[1] - 3); p (C::gold, q[0] - 4, q[1] - 3, 9, 2); }
    // incense, and the instruments nobody's holding
    for (int i = 0; i < 12; ++i) { const float z = std::fmod (tt * 0.12f + i / 12.0f, 1.0f); p (shade (0xffffffff, 0.3f * (1 - z)), 150 + 5 * std::sin (z * 7 + tt * 0.6f) * z, 160 - z * 42, 1, 2); } p (C::teakD, 150, 159, 1, 5); for (auto& r : h->p) if (! own (r)) kit (g, r.id, false, (float) kCast[r.id].homeX, (float) kFloorY[kRoom[kCast[r.id].room].floor]); if (! h->able (Meena)) { const float X = 58, Y = 164; p (C::teakD, X - 6, Y - 9, 14, 9); p (C::k, X - 4, Y - 7, 6, 5); p (running && std::fmod (tt, 1.0f) < 0.5f ? 0xffff5a4a : 0xff5a1a16, X + 4, Y - 7, 2, 2); }     // the little electric tanpura
    const bool inFront = h->pet.act != mDrum || h->pet.going; if (! inFront) monkey (g); for (auto& r : h->p) people (g, r); if (inFront) monkey (g); else if (! own (h->p[Dev])) kit (g, Dev, false, (float) kCast[Dev].homeX, 230);
}
} // namespace ravi

std::unique_ptr<mp::Picture> mp::raviPicture() { return std::make_unique<ravi::RaviPicture>(); }
