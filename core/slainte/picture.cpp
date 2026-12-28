// The Slàinte house as a picture: a pub on a wet street, with a session going on in every room, and a sheepdog.
#include "../acoustic/company.h"
#include "house.h"

namespace slainte
{
namespace C { enum : uint32 { w = 0xfff6f0e0, k = 0xff17120f, wall = 0xffe9dfc6, wallD = 0xffd2c5a4, green = 0xff1f5a43, greenD = 0xff153f30, greenL = 0xff3c8264, wood = 0xff6a3f24, woodD = 0xff42260f, woodL = 0xffa06a3a, brass = 0xffe3b44c, brassD = 0xffa57a28, slate = 0xff3f4753, slateD = 0xff313844, red = 0xffa9322b, redD = 0xff7d211d, blue = 0xff2f5f86, stout = 0xff20120d, cream = 0xfff3e6c4, ale = 0xffc9772b, steel = 0xffb8bfc2, steelD = 0xff7d868a, fire = 0xffff8a2a, fireL = 0xffffd45a, fid = 0xffb5652d, honey = 0xffd39a50 }; }
static constexpr Look kLook[4] = { { 0xffb8472a, 0xfff2c9a8, 0xff2f6f57, 0xff225040, 0xff3a3f55, C::k }, { 0xff8f8a84, 0xffe9b995, 0xff6d5a45, 0xff54442f, 0xff4b4a48, C::woodD }, { 0xff1f1512, 0xffe8b994, 0xff8f2f4f, 0xff6c2039, 0xff8f2f4f, C::k }, { 0xff5a3a20, 0xffefc3a0, 0xffe7dfcb, 0xffc4b99d, 0xff32465f, C::woodD } };
static constexpr Look kFolk[House::kNames] = { { 0xffd8a24a, 0xfff2c9a8, 0xffb23a34, 0xff8a2a26, 0xff39415a, C::k }, { 0xff2a1c16, 0xffc58a60, 0xffe0b13e, 0xffb3882a, 0xff4a3a5c, C::k }, { 0xffc9c5bd, 0xffecc0a0, 0xff3d5a80, 0xff2c4360, 0xff55504a, C::woodD }, { 0xffa3431f, 0xfff4cdb0, 0xff6b8f4e, 0xff4f6d38, 0xff6b8f4e, C::k }, { 0xff1b1412, 0xff7d4e33, 0xffe07b4a, 0xffb25a30, 0xff2f3b4f, C::w }, { 0xff6b4a2a, 0xffefc3a0, 0xff7a6aa8, 0xff5c4f84, 0xff3b3b3b, C::k }, { 0xffe2c27a, 0xfff5d2b6, 0xffd96a86, 0xffaf4c66, 0xffd96a86, C::red }, { 0xff3a2a22, 0xffd9a27c, 0xff4f8a8b, 0xff386667, 0xff6b563c, C::woodD }, { 0xffe9e6de, 0xffe7b898, 0xff8a3b2f, 0xff672a21, 0xff3f4753, C::k }, { 0xff120e0c, 0xffb87850, 0xfff0ead8, 0xffcbc3ab, 0xff2b5a45, C::k }, { 0xffc0582c, 0xfff2c9a8, 0xff31415e, 0xff232f45, 0xff8a7a5c, C::woodD }, { 0xff4b2f1e, 0xffeabf9c, 0xffc9b18a, 0xffa38c66, 0xff5a2f3a, C::k } };
static constexpr const char* const kName[House::kNames] = { "Orla", "Imran", "Old Mick", "Brid", "Tunde", "Fergus", "Shauna", "Kasia", "Pat", "Lin", "Cathal", "Grainne" };
static constexpr bool kSkirt[House::kNames] = { false, false, false, true, false, false, true, false, false, true, false, true };

class SlaintePicture : public CompanyPicture<House, 1>
{
public:
    SlaintePicture() { h->reset (1, Memory(), Rules()); backdrop(); }
    pix::String key() const override { return "Key: " + noteName (h->nowKey()) + (h->now().minor ? " minor" : ""); }
    pix::String title() const override { if (! h->playing()) return "Between tunes"; return pix::String (h->now().name) + " (" + kKind[h->kind()] + ")"; }
    pix::String aside() const override
    {
        if (h->pot.over) return h->pot.by >= 0 && h->pot.by < 4 ? "The pot's boiling over! " + pix::String (kCast[h->pot.by].name) + " is on the way" : h->pot.by >= 10 ? pix::String ("The pot's boiling over! One of the visitors has gone to see to it") : pix::String ("The pot's boiling over! Somebody had better see to it"); const int c = h->company(); pix::String s; if (! h->playing()) s = "Between tunes. "; else s = pix::String (h->now().name) + ", a " + kKind[h->kind()] + ". " + (h->tunes > 1 ? "Tune " + pix::String (h->at + 1) + " of " + pix::String (h->tunes) + ". " : pix::String()); return s + (c == 0 ? pix::String ("Nobody else is in") : c == 1 ? pix::String ("One visitor") : pix::String (c) + " visitors");
    }
    pix::String status (int i) const override
    {
        if (h->pot.over && h->pot.by == i) return h->p[i].act == aWalk ? "Running to see to the pot" : "Seeing to the pot"; const auto s = doing (i, "At the bar"); if (! s.isEmpty()) return s; if (! h->playing()) return "Having a sup"; if (! h->in[i]) return "Trying to place the tune"; if (h->soloist >= 0 && h->soloist != i && h->able (h->soloist)) return "Leaving the floor to " + pix::String (kCast[h->soloist].name); if (h->soloist == i) return "Has the floor"; if (i == Colm) return h->picking ? "Backing on the bouzouki" : "Driving it on the bodhran"; if (i == Declan) return h->piping ? "Playing the tune on the pipes" : "Playing the tune on the whistle"; return i == h->starter ? "Leading the tune" : "Playing the tune";
    }
    pix::String plays (int i) const override { return i == Declan ? (h->piping ? "Uilleann pipes" : "Tin whistle") : i == Colm ? (h->picking ? "Bouzouki" : "Bodhran") : kCast[i].ins; }
    mp::Strip strip (int i) const override
    {
        if (i != Colm || h->picking) return score (i, h->partAt, h->partAt + h->partLen); mp::Strip s; if (! h->sounding (i) || ! h->in[i] || ! h->playing()) return s; const bool jig = h->kind() == tJig; const int m = jig ? 6 : 8, now = std::max (0, h->n - 2 - h->partAt) % 8; for (int b = 0; b < m; ++b) { const float a = (float) b / (float) m; const bool big = jig ? b % 3 == 0 : b % 4 == 0; s.marks.push_back ({ a, 0.8f / (float) m, big ? 0.0f : b % 2 ? 1.0f : 0.6f, big ? 0 : 1, running && (int) (a * 8) == now }); } s.marks.push_back ({ (float) now / 8, 0, 0.5f, 3, true }); return s;
    }
    int click (float x, float y) const override { if (std::hypot (more[kGuests].x - x, (more[kGuests].y - 7 - y) * 1.2f) < 13) return qPet; return std::abs (x - 91) < 12 && std::abs (y - 196) < 12 ? (int) qPot : -1; }
private:
    const Body& animal (int) const override { return h->dog; }
    static pix::String who (int i) { return i >= 10 ? pix::String ("A visitor") : pix::String (kCast[std::clamp (i, 0, 3)].name); }
    pix::String diaryText (const Diary& d) const override
    {
        const auto& A = kCast[std::clamp (d.a, 0, 3)]; const pix::String a (A.name), v (kName[std::clamp (d.a, 0, House::kNames - 1)]); switch (d.line)
        {
            case dUp: return "The door's open and the pot's on"; case lSet: return a + " has started a set of " + (d.b == tAir ? "one: a slow air" : d.b == tReel ? "reels" : d.b == tJig ? "jigs" : d.b == tPolka ? "polkas" : "hornpipes"); case lTune: return pix::String ("Into ") + kTune[std::clamp (d.a, 0, kTunes - 1)].name; case dSolo: return a + " has the floor"; case dVoted: return "Two agreed: another set"; case dKey: return "Two agreed: the next tune's in " + noteName (d.a);
            case lIn: return v + " has come in out of the rain"; case lOut: return v + " is away home"; case lDance: return v + " is up dancing"; case lAsleep: return v + " has had enough, and is asleep"; case lAwake: return v + " has woken up, and is grand"; case lPot: return "The pot is boiling over!"; case lSee: return who (d.a) + " has gone to see to the pot"; case lFixed: return who (d.a) + " has saved the dinner";
            case lDog + fHerd - fSit: return "Fly is rounding up the visitors"; case lDog + fHowl - fSit: return "Fly is singing along with " + a; case lDog + fSausage - fSit: return "Fly has had the sausages"; case lDog + fTail - fSit: return "Fly is after her own tail"; case lDog + fLick - fSit: return "Fly is waking somebody up, with her tongue"; case lDog + fDoor - fSit: return "Fly is minding the door"; case lDog + fStick - fSit: return "Fly has got Colm's beater"; case lDog + fPint - fSit: return "Fly has found a spilt pint"; case lDog + fFire - fSit: return "Fly is lying by the stove"; case lDog + fPaw - fSit: return "Fly has given " + a + " her paw";
            default: return usual (d, " is at the bar");
        }
    }
    pix::String sayText (int say, int pick) const override
    {
        static const std::vector<const char*> w[kSays] = { {}, { "Go on so", "Right you are", "Grand", "Sure, why not" }, { "I will not", "Not a chance", "Ask me nicely" }, { "After this one", "In a minute", "Let me finish my pint" }, { "I've a thirst on me", "Back in a minute", "My arm's falling off" }, { "Somebody has to stay" }, { "Same again, please", "Is it still raining?", "That's a good pint" }, { "Is there any stew?", "Tea?", "Who's minding the pot?" },
            { "That's not how it goes!", "It's in G! G!", "You're rushing it!", "My granny played it slower!" }, { "Sorry. Your round or mine?", "Ah, it was a grand tune", "Friends" }, { "Hmph.", "I'll just listen, so" }, { "That's enough of that" }, { "I heard you through the floor", "What's that one called?" }, { "Lovely!", "Do you know the third part?", "Again!" }, { "Not NOW!" }, { "They said WHAT?" }, { "Mind your own business!" }, { "Will we?", "Ah, come on", "Everyone?" }, { "Go on, then", "I will if you will" }, { "Good man yourself!", "Hup!", "Lovely stuff", "Mighty!" },
            { "Fly! Give me that!", "That's not a stick!" }, { "She's a bit flat", "She knows this one" }, { "Those were for the stew!", "Ah, Fly!" }, { "Good girl", "Who's a good dog?" }, { "THE POT!", "Is something burning?", "Hold my place!" }, { "It's only a bit burnt", "That'll scrub off", "Dinner's saved" }, {}, {} }; return choose (w[std::clamp (say, 0, (int) kSays - 1)], pick);
    }
    pix::String guestText (int say, int pick) const override
    {
        static const std::vector<const char*> w[hKinds] = { {}, { "Hello, the house!", "Desperate weather", "Is there a session?", "Evening, all" }, { "Good health!", "Same again!", "One more won't hurt", "Whose round is it?" }, { "Hup!", "Mind your toes!", "Yeeow!", "I know this one!" }, { "I'll just rest my eyes", "Grand... just grand..." }, { "I wasn't asleep", "What time is it?", "Did I miss my bus?" }, { "I'm away home", "Safe home, all", "Mind yourselves" }, { "Lovely playing", "Do you do requests?", "Give us an air!" }, { "I'll get it!", "The POT!" }, {}, {}, {}, {}, {}, { "I'm not a sheep!", "All right, all right!", "Where are we going?" } }; return choose (w[std::clamp (say, 0, (int) hKinds - 1)], pick);
    }
    bool wet() const { return h->bar() / 48 % 3 != 2; }
    void backdrop(); void sky (pix::Graphics&); void kit (pix::Graphics&, int i, bool held, float x, float foot); void people (pix::Graphics&, const Person&); void folk (pix::Graphics&, int i); void fly (pix::Graphics&); void kitchen (pix::Graphics&); void picture() override;
};

void SlaintePicture::backdrop()
{
    pix::Graphics g (bg); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); };
    for (int y = 0; y < 24; ++y) { const float i = std::floor (8 + (24 - y) * 3.2f); p (y % 5 == 4 ? C::slateD : C::slate, i, 8.0f + y, 410 - 2 * i, 1); if (y % 5 == 1) for (float x = i + (y % 10 < 5 ? 2.0f : 7.0f); x < 408 - i; x += 10) p (C::slateD, x, 8.0f + y, 1, 3); } p (C::red, 96, 0, 14, 22); p (C::redD, 94, 0, 18, 3); p (C::red, 300, 0, 14, 22); p (C::redD, 298, 0, 18, 3);
    p (C::wall, 14, 32, 382, 202); for (int y = 40; y < 234; y += 17) for (int x = 14 + (y % 2) * 9; x < 390; x += 31) p (C::wallD, (float) x, (float) y, 5, 1); p (C::green, 10, 30, 390, 5); p (C::brass, 10, 34, 390, 1); for (float x : { 14.0f, 389.0f }) p (C::green, x, 35, 7, 199);
    auto room = [&] (float x, float y, uint32 wall, uint32 low, uint32 trim) { p (wall, x, y, 160, 62); p (low, x, y + 38, 160, 20); p (trim, x, y + 37, 160, 2); for (int i = 0; i < 14; ++i) p (trim, x + 5 + i * 11.5f, y + 42, 1, 14); p (C::woodD, x, y, 160, 2); p (C::woodL, x, y + 58, 160, 4); for (int i = 0; i < 9; ++i) p (C::wood, x + 8 + i * 18, y + 58, 1, 4); };
    room (22, 36, 0xffd8b56c, 0xff8a5a34, 0xffb98048); room (228, 36, 0xff5f8f74, 0xff3e6a53, 0xff86b498); room (22, 102, 0xffc27f6c, 0xff8a4b3d, 0xffe0a892); room (228, 102, 0xff5a2f22, 0xff3d1f14, 0xff8a5334); room (22, 168, 0xffe6dcbd, 0xff7fa08c, 0xffb9cdb8); room (228, 168, 0xff51698a, 0xff3a4e6b, 0xff8aa2c0);
    p (C::cream, 186, 36, 38, 194); p (0xffd8caa2, 186, 36, 2, 194); p (0xffd8caa2, 222, 36, 2, 194); for (float y : { 98.0f, 164.0f }) { p (C::woodD, 18, y, 374, 4); p (C::woodL, 18, y, 374, 1); } p (0xff77705f, 14, 230, 382, 4);
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 11; ++i) { p (C::greenL, 190.0f + i * 3, kFloorY[f] - 6.0f - i * 6, 6, 2); p (C::woodD, 190.0f + i * 3, kFloorY[f] - 4.0f - i * 6, 6, 2); p (C::woodD, 192.0f + i * 3, kFloorY[f] - 18.0f - i * 6, 1, 12); p (C::woodL, 191.0f + i * 3, kFloorY[f] - 19.0f - i * 6, 4, 1); }
    auto window = [&] (float x, float y) { p (C::w, x - 2, y - 2, 26, 30); for (int j = 0; j < 26; ++j) for (int i = 0; i < 22; ++i) bg.d[(size_t) ((((int) y + j) * 410 + (int) x + i) * 4 + 3)] = 0; }; auto stool = [&] (float x, float y) { p (C::woodL, x - 7, y - 9, 13, 2); p (C::woodD, x - 6, y - 7, 2, 7); p (C::woodD, x + 3, y - 7, 2, 7); }; auto table = [&] (float x, float y) { p (C::wood, x - 11, y - 14, 22, 3); p (C::woodD, x - 1, y - 11, 3, 9); p (C::woodD, x - 6, y - 2, 13, 2); };
    // Nuala: a dresser with plates, a second fiddle on the wall
    window (30, 46); stool (92, 98); p (C::woodD, 140, 56, 38, 42); p (C::wood, 142, 58, 34, 18); for (int i = 0; i < 4; ++i) { disc (g, C::w, 147.0f + i * 8, 66, 3, 4); disc (g, C::blue, 147.0f + i * 8, 66, 1, 2); } p (C::wood, 142, 78, 16, 18); p (C::wood, 160, 78, 16, 18); p (C::brass, 156, 86, 1, 2); p (C::brass, 161, 86, 1, 2); disc (g, C::fid, 120, 62, 4, 4); disc (g, C::fid, 120, 69, 5, 4); p (C::k, 119, 48, 2, 14); p (C::k, 119, 62, 2, 8);
    // Declan: records, a wireless, sheet music
    window (358, 46); stool (300, 98); p (C::woodD, 234, 70, 30, 28); p (C::wood, 236, 72, 26, 12); p (0xffd9c79a, 239, 74, 12, 8); p (C::brass, 254, 75, 3, 3); p (C::brass, 254, 79, 3, 3); for (int i = 0; i < 7; ++i) { static constexpr uint32 b[4] = { C::red, C::w, C::blue, C::brass }; p (b[i % 4], 237.0f + i * 3.5f, 86, 2, 11); } p (C::w, 272, 46, 14, 18); for (int i = 0; i < 4; ++i) p (0xffa09a8a, 274, 49.0f + i * 4, 10, 1); p (C::woodD, 326, 48, 20, 14); p (0xff7fae94, 327, 49, 18, 12); p (0xff4f7a4a, 327, 56, 18, 5);
    // Maeve: a clock, a lamp, a settle
    window (30, 112); stool (92, 164); p (C::woodD, 146, 144, 34, 20); p (C::wood, 146, 132, 34, 13); for (int i = 0; i < 4; ++i) p (C::woodD, 149.0f + i * 8, 134, 1, 10); p (C::redD, 148, 142, 30, 3); disc (g, C::woodD, 124, 120, 8, 8); disc (g, C::w, 124, 120, 6, 6); p (C::k, 124, 115, 1, 5); p (C::k, 124, 120, 4, 1);
    // the bar: bottles, a mirror, taps, a counter with stools in front of it, a dartboard
    p (C::woodD, 316, 104, 70, 36); p (0xff8fb0ae, 336, 107, 30, 14); p (0xffb8d2cd, 338, 108, 8, 12); for (int r = 0; r < 2; ++r) { p (C::woodL, 318, 121.0f + r * 15, 66, 2); for (int i = 0; i < 12; ++i) { static constexpr uint32 b[5] = { 0xff3d7a4d, C::ale, 0xff7fae94, C::redD, C::brass }; if (r == 0 && i > 2 && i < 9) continue; p (b[(i * 3 + r) % 5], 320.0f + i * 5.3f, 113.0f + r * 15, 3, 8); p (C::w, 320.0f + i * 5.3f, 116.0f + r * 15, 3, 2); p (C::k, 321.0f + i * 5.3f, 111.0f + r * 15, 1, 2); } }
    p (C::wood, 344, 142, 44, 22); p (C::woodL, 341, 140, 47, 3); for (int i = 0; i < 4; ++i) p (C::woodD, 347.0f + i * 11, 146, 8, 15); p (C::brass, 343, 161, 45, 1); for (int i = 0; i < 3; ++i) { p (C::brass, 352.0f + i * 9, 131, 2, 9); static constexpr uint32 b[3] = { C::k, C::red, C::green }; p (b[i], 351.0f + i * 9, 127, 4, 5); }
    disc (g, C::k, 247, 123, 9, 9); disc (g, 0xffd9cfa8, 247, 123, 7, 7); disc (g, C::red, 247, 123, 5, 5); disc (g, 0xffd9cfa8, 247, 123, 4, 4); disc (g, C::green, 247, 123, 1, 1); for (int i = 0; i < 14; ++i) { static constexpr uint32 b[3] = { C::greenL, C::w, C::ale }; const float x = 262.0f + i * 4, y = 106 + 3 * std::sin (i * 0.48f); for (int k = 0; k < 3; ++k) p (b[i % 3], x + k * 0.5f, y + k, 3.0f - k, 1); }
    // the kitchen: a range with a pot on it, a table, a sink, the front door
    p (0xff34403b, 76, 205, 32, 25); p (0xff25302b, 76, 205, 32, 2); p (0xff1a221e, 81, 212, 12, 9); p (C::steelD, 96, 212, 8, 6); p (0xff25302b, 79, 224, 26, 1); p (0xff34403b, 96, 170, 6, 35); table (128, 230); p (C::wood, 113, 214, 32, 3); p (C::w, 156, 208, 24, 22); p (C::steel, 158, 206, 20, 3); p (C::steelD, 167, 198, 1, 8); p (C::steelD, 163, 198, 5, 1); p (C::woodD, 40, 182, 28, 2); for (int i = 0; i < 4; ++i) { p (i % 2 ? C::blue : C::w, 42.0f + i * 6, 176, 4, 6); } p (C::green, 13, 186, 10, 44); p (C::brass, 20, 208, 2, 3); p (C::greenL, 15, 190, 6, 12); for (int i = 0; i < 3; ++i) p (C::steelD, 120.0f + i * 9, 172, 1, 4 + i * 2.0f), disc (g, C::brassD, 120.0f + i * 9, 180.0f + i * 2, 3, 3);
    // Colm: hurleys on the wall, a trophy shelf, drums
    stool (312, 230); p (C::woodD, 344, 194, 40, 2); for (int i = 0; i < 3; ++i) { p (C::brass, 349.0f + i * 12, 184, 6, 6); p (C::brassD, 351.0f + i * 12, 190, 2, 4); } line (g, C::woodL, 240, 186, 262, 210, 2); disc (g, C::woodL, 263, 212, 3, 4); line (g, 0xffc99a5e, 262, 186, 240, 210, 2); disc (g, 0xffc99a5e, 239, 212, 3, 4); disc (g, C::w, 251, 190, 2, 2);
}

void SlaintePicture::sky (pix::Graphics& g)
{
    const float tt = (float) t; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const bool rain = wet(); static constexpr uint32 a[2][4] = { { 0xff1b2438, 0xff2a3650, 0xff3d4a64, 0xff566178 }, { 0xff2b3142, 0xff3a4152, 0xff4c5362, 0xff626976 } }; for (int i = 0; i < 4; ++i) p (a[rain][i], 0, (float) i * 9, 410, 10); p (a[rain][3], 0, 34, 410, 200); if (! rain) { for (int i = 0; i < 26; ++i) p (std::sin (tt * 1.6f + i) > 0.5f ? 0xffffffff : 0xff9fa9c4, (float) ((i * 97) % 410), (float) ((i * 41) % 22), 1, 1); disc (g, 0xfff4ecd2, 205, 5, 5, 5); }
    p (0xff4b4a48, 0, 232, 410, 14); for (int i = 0; i < 52; ++i) p (i % 2 ? 0xff5d5c58 : 0xff3d3c3a, (float) i * 8 + (i % 3), 234.0f + (i % 3) * 4, 6, 2); for (int i = 0; i < 9; ++i) p (shade (0xffffd98a, 0.18f), 30.0f + i * 43, 237.0f + i % 2 * 3, 14, 1); if (rain) for (int i = 0; i < 80; ++i) { const float z = std::fmod (i * 0.137f + tt * 1.9f, 1.0f), x = std::fmod (i * 53.0f, 410.0f); if (x > 12 && x < 398 && z > 0.13f && z < 0.93f) continue; p (0x90c9d6e6, x - z * 5, z * 240, 1, 5); }
    const float wx[3][2] = { { 30, 46 }, { 358, 46 }, { 30, 112 } }; for (auto& w : wx) { p (a[rain][1], w[0], w[1], 22, 26); p (a[rain][2], w[0], w[1] + 14, 22, 12); p (0xff1a2030, w[0], w[1] + 18, 22, 8); for (int i = 0; i < 3; ++i) p (0xffffcf7a, w[0] + 3 + i * 7, w[1] + 20, 3, 3); if (rain) for (int i = 0; i < 6; ++i) p (0x90c9d6e6, w[0] + 1 + (i * 9) % 20, w[1] + std::fmod (tt * 36 + i * 11, 23.0f), 1, 3); }
}

void SlaintePicture::kit (pix::Graphics& g, int i, bool held, float x, float foot)
{
    auto p = [&g] (uint32 c, float a, float b, float w, float h2) { px (g, c, a, b, w, h2); }; const float tt = (float) t, s = held && running && h->sounding (i) && h->playing() ? std::sin (tt * 9) : 0.3f; if (i == Nuala)
    {
        if (! held) { p (C::k, x + 8, foot - 5, 28, 5); p (C::brass, x + 21, foot - 4, 2, 2); return; } const float y = foot - 24; disc (g, C::fid, x + 7, y + 1, 4, 3); disc (g, C::fid, x + 12, y, 4, 3); line (g, C::k, x + 10, y, x + 24, y - 4, 2); p (C::k, x + 24, y - 6, 3, 3); line (g, 0xffe9dcc0, x + 6 + s * 5, y - 11, x + 15 + s * 5, y + 9);
    }
    else if (i == Declan)
    {
        if (! held) { disc (g, C::redD, x + 14, foot - 4, 7, 4); line (g, C::k, x + 16, foot - 5, x + 32, foot - 2, 2); return; } if (! h->piping) { line (g, 0xffd9dfe0, x + 5, foot - 25, x + 17, foot - 14, 2); p (0xff2f5f86, x + 4, foot - 26, 3, 3); return; } const float b = running ? std::round (beat[Declan]) : 0; disc (g, C::redD, x - 5, foot - 15, 6, 5 + b); disc (g, C::red, x - 5, foot - 16, 4, 3); line (g, C::k, x - 1, foot - 15, x + 9, foot - 5, 2); p (C::brass, x + 3, foot - 11, 2, 2); for (int k = 0; k < 3; ++k) { line (g, C::woodD, x + 2, foot - 13.0f + k * 2, x + 21.0f - k * 3, foot - 13.0f + k * 2, 1); p (C::brass, x + 20.0f - k * 3, foot - 13.0f + k * 2, 2, 1); }
    }
    else if (i == Maeve)
    {
        const float open = held ? std::round (3 + 3 * s) : 0, X = held ? x + 3 : x + 12, Y = held ? foot - 23 : foot - 12; p (C::redD, X, Y, 5, 12); p (C::brass, X + 1, Y + 1, 1, 10); for (float k = 0; k < 5 + open; ++k) p ((int) k % 2 ? C::k : 0xffe8dcc0, X + 5 + k, Y + 1, 1, 10); p (C::redD, X + 10 + open, Y, 5, 12); for (int k = 0; k < 5; ++k) p (C::w, X + 12 + open, Y + 1.0f + k * 2, 1, 1);
    }
    else
    {
        const bool pick = h->picking; if (! held || pick) { const float a = held ? x + 18 : x + 12; if (! held || pick) { disc (g, C::woodD, held ? x - 18 : a, foot - 9, 9, 9); disc (g, 0xffe9d9b4, held ? x - 18 : a, foot - 9, 7, 7); } } else { disc (g, C::woodD, x + 9, foot - 18, 9, 10); disc (g, 0xfff0e2c0, x + 9, foot - 18, 7, 8); disc (g, 0xffdcc89a, x + 9, foot - 18, 3, 3); }
        if (pick && held) { disc (g, C::woodD, x - 1, foot - 14, 8, 6); disc (g, C::honey, x - 1, foot - 14, 7, 5); disc (g, C::k, x + 1, foot - 14, 2, 2); line (g, C::woodD, x + 5, foot - 16, x + 27, foot - 27, 2); p (C::k, x + 26, foot - 30, 5, 3); } else { line (g, C::honey, 332, 228, 340, 206, 2); disc (g, C::honey, 332, 224, 5, 6); }
    }
}
void SlaintePicture::people (pix::Graphics& g, const Person& r)
{
    const auto& c = kLook[r.id]; auto p = [&g] (uint32 a, float x, float y, float w, float h2) { px (g, a, x, y, w, h2); }; const float tt = (float) t; const auto q = person (g, r, c, false, r.id == Maeve); const float X = q.x - 5, Y = q.y, H = q.x - 4, hy = q.head; const bool R = q.right, on = running && h->sounding (r.id) && h->playing() && h->in[r.id];
    if (r.id == Nuala) { p (c.hair, H - 1, hy - 3, 10, 5); p (c.hair, R ? H - 2 : H + 6, hy - 1, 4, 11); for (int i = 0; i < 4; ++i) p (c.hair, H - 1.0f + i * 3, hy - 4.0f + i % 2, 2, 2); p (C::brass, X, Y - 13, 10, 1); } if (r.id == Declan) { p (0xff4b4238, H - 1, hy - 3, 10, 4); p (0xff5f5548, H, hy - 4, 8, 2); p (0xff383026, R ? H + 6 : H - 2, hy, 5, 1); p (c.hair, R ? H - 1 : H + 7, hy + 1, 2, 5); p (c.hair, R ? H + 4 : H, hy + 6, 4, 1); p (0xff8a7558, X + 4, Y - 22, 1, 10); }
    if (r.id == Maeve) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 2 : H + 6, hy, 4, 8); p (C::greenL, H - 1, hy - 1, 10, 1); p (C::w, X, Y - 22, 10, 1); } if (r.id == Colm) { p (c.hair, H - 1, hy - 2, 10, 4); p (c.hair, R ? H - 1 : H + 6, hy, 3, 5); p (c.hair, H, hy + 6, 8, 3); p (c.skin, R ? H + 4 : H + 1, hy + 6, 3, 1); p (C::greenL, X, Y - 18, 10, 2); p (C::ale, X, Y - 15, 10, 1); }
    const bool pot = h->pot.over && h->pot.by == r.id && r.act == aKitchen; if (pot) { hand (g, c, X + 8, Y - 20, 100, 197 - std::round (std::abs (std::sin (tt * 10)) * 3)); hand (g, c, X, Y - 19, 104, 203); return; }
    if (! q.seated) { arms (g, r, c, q); if (! q.walk && r.act == aLounge) { p (C::stout, R ? X + 11 : X - 4, Y - 17, 4, 5); p (C::cream, R ? X + 11 : X - 4, Y - 18, 4, 1); } return; } kit (g, r.id, true, q.x, q.foot); const float s = on ? std::sin (tt * 9) : 0.3f, b = on ? std::round (beat[r.id] * 2) : 0;
    if (r.id == Nuala) { hand (g, c, X + 7, Y - 19, q.x + 18, q.foot - 25 + b); hand (g, c, X + 6, Y - 18, q.x + 9 + s * 4, q.foot - 16); } else if (r.id == Declan) { if (h->piping) { hand (g, c, X + 7, Y - 18, q.x + 3, q.foot - 11 + b * 0.5f); hand (g, c, X + 7, Y - 17, q.x + 6, q.foot - 8); } else { hand (g, c, X + 8, Y - 19, q.x + 8, q.foot - 21); hand (g, c, X + 7, Y - 17, q.x + 12, q.foot - 17 - b * 0.5f); } } else if (r.id == Maeve) { hand (g, c, X, Y - 19, q.x + 2, q.foot - 17); hand (g, c, X + 8, Y - 19, q.x + 17 + std::round (3 * s), q.foot - 17); } else if (h->picking) { hand (g, c, X, Y - 19, q.x - 3, q.foot - 14 + b); hand (g, c, X + 8, Y - 19, q.x + 18, q.foot - 23); } else { const float z = on ? 5 * std::sin (tt * 20) : 0; line (g, C::honey, q.x + 13, q.foot - 18 + z, q.x + 18, q.foot - 23 + z, 2); hand (g, c, X + 8, Y - 18, q.x + 15, q.foot - 21 + z * 0.7f); }
}
void SlaintePicture::folk (pix::Graphics& g, int i)
{
    const auto& r = h->guest[i]; if (! r.here()) return; const auto& c = kFolk[r.name]; auto p = [&g] (uint32 a, float x, float y, float w, float h2) { px (g, a, x, y, w, h2); }; const auto s = visitor (g, r, i, c, std::clamp (r.merry, 0.0f, 1.0f), false, kSkirt[r.name]); if (r.act == gSleep) { p (C::stout, s.x + 21, s.foot - 2, 5, 2); return; } if (kSkirt[r.name]) p (c.hair, s.right ? s.x - 6 : s.x + 2, s.head + 1, 4, 9); if (r.act == gDance) return;
    if (r.act == gFix) { hand (g, c, s.x - 4, s.y - 20, 100, 198); return; } const float X = s.x - 5, side = s.right ? 1.0f : -1.0f; const bool sup = running && std::fmod ((float) t + (float) i * 1.7f, 5.0f) < 0.9f && r.act == gStand; const float hx = s.x + side * 7 - 2, hy2 = s.y - (sup ? 27.0f : 18.0f); hand (g, c, s.right ? X + 7 : X, s.y - 20, hx, hy2); hand (g, c, s.right ? X - 1 : X + 8, s.y - 20, s.right ? X - 2 : X + 9, s.y - 14); if (r.act != aWalk || r.had > 0) { const bool dark = i % 3 != 1; p (dark ? C::stout : C::ale, hx + side * 2, hy2 - 3, 4, 6); p (C::cream, hx + side * 2, hy2 - 4, 4, 2); }
}

/** Fly, who is black and white, and has one ear up. */
void SlaintePicture::fly (pix::Graphics& g)
{
    const auto& d = h->dog; const float tt = (float) t, X = std::round (more[kGuests].x), Y = std::round (more[kGuests].y); const bool u = d.dir > 0, run = running && (d.act == aWalk || d.act == fHerd); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; auto q = [&] (uint32 c, float a, float b, float w, float h2) { p (c, u ? X + a : X - a - w, Y + b, w, h2); }; constexpr uint32 fur = 0xff221d1f, wh = C::w;
    auto head = [&] (float a, float b, bool shut, bool open) { q (fur, a, b, 9, 6); q (wh, a + 4, b, 2, 6); q (wh, a + 7, b + 3, 5, 3); q (C::k, a + 11, b + 3, 2, 2); q (fur, a, b - 3, 3, 4); q (fur, a + 4, b - 2, 3, 2); q (shut ? 0xff5a5052 : 0xff9fd0e8, a + 6, b + 2, 1, shut ? 1.0f : 2.0f); if (open) q (0xffe07a7a, a + 8, b + 6, 3, 2); };
    if (d.act == fFire) { const float b = std::round (0.5f + 0.5f * std::sin (tt * 1.3f)); q (fur, -11, -7 - b, 18, 7 + b); q (wh, 2, -5, 5, 5); q (fur, -16, -3, 6, 3); q (wh, -17, -2, 2, 2); head (5, -7, true, false); return; }
    if (d.act == fTail) { const float a = tt * 9; for (int i = 0; i < 12; ++i) { const float z = a - (float) i * 0.4f; p (i < 3 ? wh : fur, X + 8 * std::cos (z) - 2, Y - 6 + 2.5f * std::sin (z) - 2, 5, 5); } return; }
    if (run) { const float s = std::sin (tt * 16) * 3; q (fur, -9, -11, 17, 6); q (wh, 4, -9, 5, 5); q (fur, -8 + s, -5, 2, 5); q (wh, -5 - s, -5, 2, 5); q (wh, 3 + s, -5, 2, 5); q (fur, 6 - s, -5, 2, 5); q (fur, -14, -12, 6, 3); q (wh, -16, -12, 3, 2); head (7, -15, false, d.act == fHerd); if (h->dogHas) q (C::red, 16, -9, 8, 2); return; }
    const bool howl = d.act == fHowl && running && h->playing(), eat = d.act == fPint || d.act == fSausage || d.act == fLick; const float wag = std::round (2 * std::sin (tt * 8)); q (fur, -8, -9, 11, 9); q (fur, -2, -13, 7, 9); q (wh, 2, -11, 4, 9); q (wh, 3, -2, 4, 2); q (fur, -8, -2, 6, 2); q (fur, -14, -3 + std::min (0.0f, wag), 6, 3); q (wh, -16, -3 + std::min (0.0f, wag), 3, 2); if (d.act == fPaw) q (wh, 5, -9 - std::abs (wag), 6, 2);
    if (howl) { q (fur, 0, -20, 7, 6); q (wh, 5, -25, 3, 7); q (C::k, 5, -27, 3, 2); q (fur, -2, -18, 3, 4); q (0xff9fd0e8, 4, -18, 1, 1); notes (g, C::brass, X + (u ? 8.0f : -8.0f), Y - 26, 2); return; } head (0, eat ? -8 + std::abs (wag) * 0.5f : -19, false, d.act == fDoor || eat); if (h->dogHas) { if (d.act == fSausage) for (int k = 0; k < 3; ++k) q (0xffb8573a, 10.0f + k * 4, -4 + (k % 2), 4, 3); else line (g, C::woodL, X + (u ? 8 : -16), Y - 13, X + (u ? 18 : -6), Y - 11, 2); } if (d.act == fPint) { p (C::stout, X + (u ? 8 : -20), Y - 1, 13, 2); }
}

void SlaintePicture::kitchen (pix::Graphics& g)
{
    const float tt = (float) t; auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const float z = 0.5f + 0.5f * std::sin (tt * 9); p (C::fire, 82, 217 - z, 10, 4 + z); p (C::fireL, 85, 219 - z, 4, 2); const float heat = std::min (1.0f, h->pot.heat); const bool over = h->pot.over, held = over && h->pot.by >= 0 && h->fixedAt >= 0; const float rattle = over && running ? std::round (std::abs (std::sin (tt * 22)) * 3) : heat > 0.7f && running ? std::round (std::abs (std::sin (tt * 14)) * 1.4f) : 0; p (C::steelD, 82, 194, 19, 11); p (C::steel, 82, 194, 19, 2); p (0xff93999b, 83, 197, 3, 7); p (C::steelD, 79, 196, 3, 2); p (C::steelD, 101, 196, 3, 2); if (! held) { p (C::steel, 82, 191 - rattle, 19, 2); p (C::k, 90, 189 - rattle, 3, 2); }
    for (int i = 0; i < 3 + (int) (heat * 5); ++i) { const float q = std::fmod (tt * (0.3f + 0.4f * heat) + (float) i * 0.17f, 1.0f); p (shade (0xffffffff, (0.18f + 0.35f * heat) * (1 - q)), 84 + (float) ((i * 7) % 15) + 2 * std::sin (tt * 2 + i), 188 - q * 18, 3, 3); }
    if (over) { for (int i = 0; i < 13; ++i) { const float q = std::fmod (tt * 0.8f + i * 0.31f, 1.0f); p (i % 3 ? 0xfff4efdc : 0xffd9cfae, 80.0f + (i * 5) % 22, 192 + q * 13, 3, 3); } const float w = std::min (26.0f, 6 + 3.0f * (float) (h->bar() - h->pot.since)); p (0xffe9e1c6, 91 - w / 2, 204, w, 2); p (0xffe9e1c6, 80, 206, 3, 8); p (0xffe9e1c6, 99, 206, 2, 12); const float thick = std::clamp (0.1f + 0.05f * (float) (h->bar() - h->pot.since), 0.0f, 0.5f); g.setColour (pix::Colour (0xff8f8f8c).withAlpha (thick * 0.7f)); g.fillRect (22, 168, 160, 26); for (int i = 0; i < 9; ++i) { const float q = std::fmod (tt * 0.25f + i * 0.113f, 1.0f); disc (g, shade (0xffa3a29c, thick), 60 + (i * 31) % 100 + 6 * std::sin (tt + i), 194 - q * 20, 7, 4); } }
}
void SlaintePicture::picture()
{
    pix::Graphics g (lo); auto p = [&g] (uint32 c, float x, float y, float w, float h2) { px (g, c, x, y, w, h2); }; const float tt = (float) t; sky (g); for (size_t i = 0; i < bg.d.size(); i += 4) if (bg.d[i + 3]) for (int k = 0; k < 4; ++k) lo.d[i + (size_t) k] = bg.d[i + (size_t) k]; static constexpr float pane[3][2] = { { 30, 46 }, { 358, 46 }, { 30, 112 } }; for (auto& w : pane) { p (C::w, w[0] + 10, w[1], 2, 26); p (C::w, w[0], w[1] + 12, 22, 1); }
    wash (g, 0xff120c10, 0xffffe0a0); static constexpr float lamp[6][2] = { { 108, 44 }, { 312, 44 }, { 104, 110 }, { 290, 116 }, { 150, 178 }, { 312, 176 } }; for (int i = 0; i < 6; ++i) { const float x = lamp[i][0], y = lamp[i][1]; p (C::brassD, x, y - 6, 1, 5); p (C::brass, x - 4, y - 1, 9, 2); p (0xfffff0b8, x - 3, y + 1, 7, 3); for (int k = 4; k > 0; --k) { g.setColour (pix::Colour (0xffffd27a).withAlpha (0.045f)); g.fillEllipse (x - k * 7.0f, y - k * 5.0f, k * 14.0f, k * 11.0f); } }
    { for (int i = 0; i < 3; ++i) { p (C::stout, 366.0f + i * 7, 134, 4, 6); p (C::cream, 366.0f + i * 7, 133, 4, 2); } } for (int i = 0; i < 3; ++i) { const float q = std::fmod (tt * 0.25f + i * 0.33f, 1.0f); p (shade (0xffc9c4ba, 0.4f * (1 - q)), 102 + std::sin (tt + i) * 2 + q * 9, 2 - q * 4, 4, 3); }
    if (! (h->dog.act == fSausage)) for (int k = 0; k < 4; ++k) p (0xffb8573a, 118.0f + k * 5, 211.0f + k % 2, 5, 3); kitchen (g);
    for (auto& r : h->p) if (! own (r)) kit (g, r.id, false, (float) kCast[r.id].homeX, (float) kFloorY[kRoom[kCast[r.id].room].floor]); if (h->dog.act == fFire) fly (g); for (int i = 0; i < kGuests; ++i) if (h->guest[i].act != gSleep) folk (g, i); for (auto& r : h->p) people (g, r); for (int i = 0; i < kGuests; ++i) if (h->guest[i].act == gSleep) folk (g, i); if (h->dog.act != fFire) fly (g);
}
} // namespace slainte

std::unique_ptr<mp::Picture> mp::slaintePicture() { return std::make_unique<slainte::SlaintePicture>(); }
