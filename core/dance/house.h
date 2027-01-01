// The Dance house: the people in it, and what they decide to play. (Little Computer Techno People until it moved in here.)
//
// Nothing here knows about audio, JUCE or real time. The house moves on one sixteenth at a time, and everything
// that happens follows from four things: the seed, the memory it started the night with, the house rules (the knobs)
// and the log of requests. Same four things, same night, so a bounce matches what you heard.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <type_traits>

namespace dance
{
enum Who { Morag, Eck, Isla, Shug, kPeople, Mic = kPeople, kParts };   // the kitchen mic is a fifth part, sung by whoever is at it
enum Room { rPads, rAcid, rDrums, rTv, rKitchen, rBass, kRooms, rNowhere = -1 };
enum Act { aPlay, aSulk, aArgue, aReady, aWalk, aTv, aKitchen, aVisit, aSit, aHide, aDance, aChat, aTell, aSing, aSwitch, aGone, aFridge, aFetch /* the dog, after a can */, aBin, aEat, aAsleep };
enum Plan { pNone, pJam, pArgue, pFiddle };
enum Ask { qNote, qIdea, qBusy, qCalm, qBreak, qBack, qStir, qPeace, qDrop, qLights, qGenre, kAsks };
enum Say { sNone, sYes, sNo, sLater, sBored, sStay, sTv, sKitchen, sRow, sSorry, sSulk, sDone, sVisit, sLike, sNotNow, sWhat, sStayOut, sHello, sBye, sWoo, sChat, sTell, sGenre, sOut, sMeh, sLights, sSing, sBeer, sPack, sNoBeer, sRider, sYum, sSleepy, sWoke, kSays };
enum Line { dUp, dKettle, dTelly, dFiddle, dDropIn, dOffToSee, dBored, dRow, dMadeUp, dStormed, dSulkOver, dBack, dOldTune, dRhythm, dMoves, dYes, dArrive, dGone, dGoneHome, dThrown, dTold, dNewGenre, dAllGenre, dLightsOn, dLightsOff, dSings, dPals, dPack, dBeer, dTidy, dDry, dPizza, dDogPizza, dSpark, dWoke, dNoPizza };

inline constexpr int kFloorY[3] = { 230, 164, 98 };
struct RoomInfo { int floor, side; };
inline constexpr RoomInfo kRoom[kRooms] = { { 2, 0 }, { 2, 1 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } };
struct Cast { const char* name; const char* ins; const char* kit; int room, homeX; float stub, temper, span; };
inline constexpr Cast kCast[kPeople] = {
    { "Morag", "Hex drums", "the drums", rDrums, 92, 0.35f, 0.6f, 1.35f },
    { "Eck", "Bass synth", "the bass", rBass, 312, 0.2f, 0.3f, 1.2f },
    { "Isla", "Synth pads", "the pads", rPads, 92, 0.45f, 0.35f, 0.9f },
    { "Shug", "Acid box", "the 303", rAcid, 312, 0.75f, 0.8f, 0.8f }
};
// ---------------------------------------------------------------- what they can play
enum Genre { gTechno, gHouse, gTrance, gHard, gDnb, gJungle, gDubstep, gAmbient, gTripHop, gIdm, kGenres };
struct GenreInfo { const char* name; const char* brief; float bpm, swing, duck, space, open, punch; int kit; bool four; int prog[4]; };
inline constexpr GenreInfo kGenre[kGenres] = {   // swing in sixteenths; duck = how far the kick pushes the rest down; space = echo and reverb; open = how bright the pads are; punch = drum level; kit = which kick
    { "Techno", "Techno", 132, 0, 0.62f, 1, 1, 1, 0, true, { 0, 1, 2, 3 } }, { "House", "House", 124, 0.14f, 0.5f, 0.9f, 0.95f, 1.2f, 0, true, { 1, 2, 4, 6 } }, { "Trance", "Trance", 138, 0, 0.62f, 1.5f, 1.2f, 1.3f, 0, true, { 5, 5, 1, 6 } }, { "Hard Dance", "Hard", 150, 0, 0.7f, 0.8f, 1.15f, 0.85f, 1, true, { 0, 0, 5, 1 } },
    { "Drum and Bass", "D&B", 174, 0, 0.3f, 1, 0.9f, 1.6f, 2, false, { 0, 1, 5, 2 } }, { "Jungle", "Jungle", 166, 0.06f, 0.25f, 1.2f, 0.85f, 1.6f, 2, false, { 0, 1, 2, 3 } }, { "Dubstep", "Dubstep", 140, 0.05f, 0.3f, 1.3f, 0.7f, 1.6f, 3, false, { 0, 0, 1, 3 } }, { "Ambient", "Ambient", 92, 0, 0, 2, 0.75f, 1.6f, 3, false, { 1, 5, 2, 6 } },
    { "Trip Hop", "Trip Hop", 86, 0.2f, 0.2f, 1.2f, 0.65f, 1.35f, 2, false, { 0, 2, 1, 3 } }, { "IDM", "IDM", 126, 0.04f, 0.2f, 1.3f, 0.95f, 1.5f, 3, false, { 1, 5, 6, 2 } } };
inline constexpr float kTaste[kPeople][kGenres] = {   // how much each person fancies each one
    { 1, 0.8f, 0.5f, 0.7f, 1.2f, 1.4f, 0.8f, 0.1f, 0.9f, 0.8f }, { 0.9f, 1.3f, 0.4f, 0.4f, 1.2f, 1, 1.5f, 0.3f, 1.1f, 0.4f }, { 0.6f, 1, 1.4f, 0.3f, 0.7f, 0.6f, 0.4f, 1.6f, 1.1f, 0.9f }, { 1.5f, 0.6f, 0.9f, 1.3f, 0.6f, 0.9f, 0.6f, 0.3f, 0.3f, 1.4f } };

// ---------------------------------------------------------------- who comes through the front door
struct GuestCast { const char* name; int taste, voice, pitch, style; uint32_t hair, top, leg; };   // voice: 0 Scottish man, 1 man, 2 woman; pitch in semitones
inline constexpr int kGuestCast = 14, kGuests = 8;
inline constexpr GuestCast kGuest[kGuestCast] = {
    { "Dougie", gTechno, 0, 0, 0, 0xff3a2a1a, 0xff56ac4d, 0xff2e2c9b }, { "Senga", gHouse, 2, 0, 1, 0xffd9b44a, 0xffc46c71, 0xff4a4a4a }, { "Priti", gJungle, 2, 2, 1, 0xff1c1420, 0xffedf171, 0xff2e2c9b }, { "Big Tam", gHard, 0, -3, 2, 0xff7b7b7b, 0xff813338, 0xff222222 }, { "Kelpie", gAmbient, 2, 1, 1, 0xff75cec8, 0xffe6e6e6, 0xff706deb },
    { "Wee Ross", gDnb, 0, 3, 3, 0xffc4552f, 0xff706deb, 0xff553800 }, { "Fiona", gTrance, 2, -1, 1, 0xff8e5029, 0xffc65fd0, 0xffe6e6e6 }, { "Magnus", gIdm, 1, -1, 0, 0xffe8d9a0, 0xff4a4a4a, 0xff56ac4d }, { "Ailsa", gTripHop, 2, -2, 1, 0xff5e1010, 0xff75cec8, 0xff222222 }, { "Hamish", gDubstep, 0, -5, 2, 0xff553800, 0xffb2b2b2, 0xff17351a },
    { "Yusuf", gHouse, 1, 0, 0, 0xff111111, 0xff8e5029, 0xffb2b2b2 }, { "Mairi", gTechno, 2, 3, 3, 0xffc65fd0, 0xff222222, 0xff813338 }, { "Lachie", gTrance, 0, 1, 3, 0xff56ac4d, 0xffedf171, 0xff4a4a4a }, { "Bo", gJungle, 1, 2, 2, 0xff1c1420, 0xffd8433a, 0xff2e2c9b } };
inline constexpr int kWords = 20;
inline constexpr const char* kWord[kWords] = { "Yeah!", "Hey!", "Come on!", "Higher!", "Louder!", "Again!", "Bass!", "Move!", "Rave!", "Jungle!", "Acid!", "Love", "Dream", "Breathe", "Listen", "Massive!", "Rewind!", "House!", "Now!", "Dance!" };
inline constexpr float kMicX = 64, kSwitchX = 174;

inline constexpr int kMinor[7] = { 0, 2, 3, 5, 7, 8, 10 };

struct Rng
{
    uint64_t s = 1;
    void seed (uint64_t v) { v = (v ^ (v >> 31) ^ 0x5DEECE66Dull) * 0xD6E8FEB86659FD93ull; v = (v ^ (v >> 32)) * 0xD6E8FEB86659FD93ull; s = v ^ (v >> 32); }   // scrambled, or seeds 7 and 8 would be the same numbers one place along
    uint32_t next() { s += 0x9E3779B97F4A7C15ull; uint64_t z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (uint32_t) ((z ^ (z >> 31)) >> 32); }
    float f() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float in (float a, float b) { return a + f() * (b - a); }
    int i (int a, int b) { return a + (int) (next() % (uint32_t) (b - a + 1)); }
    bool chance (float p) { return f() < p; }
    int one (std::initializer_list<int> a) { return *(a.begin() + next() % (uint32_t) a.size()); }
};

struct Cell { int8_t on = 0, d = 0, o = 0, a = 0, s = 0; float v = 0, len = 0.85f; };
enum DrumRow { kKick, kClap, kHat, kOpen, kTom, kSnare, kRide, kRim, kShake, kDrumRows };
enum BassPatch { bRound, bSub, bReese, bWobble }; enum LeadPatch { lAcid, lPluck };
enum Style { stRoll, stGallop, stOff, stDub, stHeld, stStab, stPulse };
struct Pattern
{
    float drum[kDrumRows][16] = {};
    Cell cell[16];
    int style = 0, tone = 0, genre = 0, patch = 0, order = 0;   // order: how the quarters of the bar get shuffled when a break is chopped
    float roll = 0;                                             // how often a hit turns into a roll
    bool moves = false, nine = false, square = false;
    float phase = 0;
};

/** What the people carry over from one night to the next. Saved with the project. */
struct Memory
{
    int night = 1;
    float bond[kPeople][kPeople] = {};   // -1 not speaking, +1 best pals; kept symmetrical
    float cross[kPeople] = { 0.1f, 0.1f, 0.1f, 0.1f };
    bool hasTune[kPeople] = {};
    Pattern tune[kPeople];               // the last thing each played that went down well
    float fond[kGuestCast] = {};         // what each guest thinks of the place, -1 to +1
};

struct Rules { float obey = 55, span = 45, social = 50, temper = 45, evolve = 50, busy = 55, swing = 10; int key = 9; int house = 0; int genre = gTechno; float drift = 50, guests = 50; double bpm = 0; /* the DAW's tempo, or 0 to stay on its grid */ };

struct Request { int32_t step = 0; uint8_t kind = 0, who = 0 /* bit per person */, note = 0, vel = 100, fromMidi = 0; };
struct Log
{
    static constexpr int kMax = 2048;
    Request r[kMax]; int n = 0;
    int find (int step) const { int a = 0, b = n; while (a < b) { const int m = (a + b) / 2; if (r[m].step < step) a = m + 1; else b = m; } return a; }
    bool add (const Request& q) { if (n >= kMax) return false; const int i = find (q.step + 1); std::memmove (r + i + 1, r + i, sizeof (Request) * (size_t) (n - i)); r[i] = q; ++n; return true; }
    /** A clip that plays again brings its own requests again, so last time's have to go. */
    bool dropMidi (int step) { bool any = false; for (int i = find (step); i < n && r[i].step == step;) if (r[i].fromMidi) { std::memmove (r + i, r + i + 1, sizeof (Request) * (size_t) (n - i - 1)); --n; any = true; } else ++i; return any; }
};

/** One thing played. Times are in sixteenths, so tempo never matters here. */
struct Event
{
    int32_t step = 0; float off = 0, len = 1;
    uint8_t who = 0, note = 60, vel = 100;
    bool accent = false, slide = false, square = false, stab = false, first = true, fx = false;
    float cut = 800, reso = 0.6f, bend = 0, decay = 7.5f, lfo = 0, duck = 0; int8_t patch = 0, kit = 0;
    double at = 0; float scale = 1;                                   // when it starts and how long a step is, in the DAW's sixteenths
};
struct Events { static constexpr int kMax = 192; Event e[kMax]; int n = 0; void add (const Event& x) { if (n < kMax) e[n++] = x; } };
enum DrumNote { nKick = 36, nClap = 39, nRim = 37, nSnare = 38, nHat = 42, nTom = 45, nRide = 51, nShake = 70, nOpen = 46, nCrash = 49, nSlam = 0 };

struct Way { int16_t x = 0; int8_t climb = 0; };
struct Body
{
    float x = 130, cl = 0; int f = 0, act = aSit, then = aSit, at = rKitchen, to = rKitchen, dir = 1, nw = 0; bool flick = false; Way w[8];
    void shift() { for (int i = 1; i < nw; ++i) w[i - 1] = w[i]; --nw; }
    float drawX() const { return cl > 0 && nw ? (w[0].climb > 0 ? 191 + 28 * cl : 219 - 28 * cl) : x; }
    float drawY() const { return (float) kFloorY[f] - (cl > 0 && nw ? 66 * cl * w[0].climb : 0); }
};
/** An empty, on the floor until the dog gets to it. */
struct Can { float x = 0; int f = 0, room = 0, colour = 0; bool on = false; };
inline constexpr int kCans = 16; inline constexpr float kFridgeX = 50, kBinX = 146, kTableX = 122, kSofa[2] = { 268, 310 };
struct Person : Body
{
    int beer = 0;       // the bar it runs out, or 0
    int food = 0 /* a slice, until this bar */, nap = 0 /* asleep in front of the telly until this bar */;
    int id = 0, since = 0, until = 0, follow = 0, host = 0, plan = pNone, hold = 0;
    float bored = 0, cross = 0, extra = 0;
    bool forced = false, sulky = false, took = false;
    int key = -1, nTones = 0, tones[6] = {}, nPhrase = 0, phrase[8] = {}, phraseStep = -999;
    int laterBar = 0, laterKind = -1, laterNote = 0;
    int say = sNone, sayPick = 0, sayUntil = 0;
    int genre = 0, genreSince = 0, nextGenre = -1, nextAt = 0, laterData = 0;
    Pattern pat;
};
struct Guest : Body
{
    int beer = 0, pack = 0 /* brought, and not in the fridge yet */, food = 0, bunk = 0;
    int who = -1, until = 0, stay = 0, pal = -1, host = 0, wish = 0, wishKind = 0; float fun = 0.6f;
    int say = sNone, sayPick = 0, sayUntil = 0;
};
struct Row { int a = -1, b = -1, until = 0; bool on = false; };
struct Diary { int bar = 0, line = -1, a = 0, b = 0; };

class House
{
public:
    static constexpr int kDiary = 6;
    Rng rng; int n = 0, key = 9, prog = 0, nDiary = 0;
    Person p[kPeople]; Guest guest[kGuests]; Body dog; Row row[2]; Diary diary[kDiary]; Memory mem;

    int64_t tick = 0; int dur = 12, asked = -1;           // where this step starts and how long it is: 12 ticks to one of the DAW's sixteenths
    int genre = gTechno; bool lights = false; int singer = -1, word = 0;   // singer: 0-3 the four, 4 up the guests

    Rng thirst; Can can[kCans]; int fridge = 4, open = 0 /* the fridge door, until this step */, bin = 0, mouth = 0, after = -1 /* which can the dog's going for */, brought = 0, drunk = 0, dropped = 0, tidied = 0;    // beer has dice of its own
    Rng hunger; Guest rider; int riderNext = 10, riding = 0 /* 1 on his way in, 2 putting them down, 3 on his way out */, boxes = 0, slices = 0, delivered = 0, eaten = 0, dogEats = 0 /* until this bar */, dogAte = 0, slept = 0;    // and so have pizza and sleep

    int bar() const { return n >> 4; }
    int songBar() const { return (int) (tick / 192); }
    double tempo() const { return kGenre[genre].bpm; }
    int dancers() const { int c = 0; for (auto& g : guest) c += g.who >= 0 && g.act == aDance; return c; }
    int guests() const { int c = 0; for (auto& g : guest) c += g.who >= 0; return c; }
    bool sounding (int i) const { return p[i].act == aPlay || p[i].act == aSulk || p[i].act == aArgue; }
    bool mad (int i) const { return p[i].act == aArgue; }

    void reset (uint32_t seed, const Memory& m, const Rules& k)
    {
        *this = House(); mem = m; rng.seed (seed); thirst.seed (seed * 37u + 5u); hunger.seed (seed * 41u + 9u); riderNext = hunger.i (6, 16); key = k.key; genre = genreKnob = k.genre; setSpeed (k); prog = kGenre[genre].prog[0];
        for (int i = 0; i < kPeople; ++i)
        {
            auto& r = p[i]; r.id = i; r.x = (float) kCast[i].homeX; r.at = kCast[i].room; r.f = kRoom[r.at].floor; r.act = aPlay; r.cross = m.cross[i]; r.genre = genre; r.bored = i ? 0.2f : 0.0f;
            if (m.hasTune[i] && m.tune[i].genre == genre && rng.chance (0.35f)) r.pat = m.tune[i]; else fresh (r, k);
        }
        // The night starts with drums and bass. The others are still finishing their tea.
        place (p[Isla], rKitchen, aKitchen); p[Isla].until = rng.i (3, 6);
        place (p[Shug], rTv, aTv); p[Shug].until = rng.i (8, 13);
        note (dUp, 0, 0);
    }

    /** Hand over to the next night: feelings settle a little but nobody forgets. */
    Memory remember() const
    {
        Memory m = mem; ++m.night;
        for (int i = 0; i < kPeople; ++i) { m.cross[i] = p[i].cross * 0.5f; for (int j = 0; j < kPeople; ++j) m.bond[i][j] *= 0.9f; }
        return m;
    }

    void step (const Rules& k, const Log& log, Events& out)
    {
        const int at = (int) (tick / 12);                 // requests are timed on the DAW's grid, whatever speed the house is at
        for (int i = log.find (asked + 1); i < log.n && log.r[i].step <= at; ++i) ask (log.r[i], k);
        asked = at; walkAll();
        if ((n & 15) == 0) onBar (k, out);
        play (k, out);
        for (int i = 0; i < out.n; ++i) { auto& e = out.e[i]; e.scale = (float) dur / 12; e.at = ((double) tick + (double) e.off * dur) / 12; }
        ++n; tick += dur;
    }

    // how hard each step is hit, for the picture
    void view (int i, float (&v)[16]) const
    {
        const auto& q = p[i].pat;
        for (int s = 0; s < 16; ++s)
        {
            if (i == Morag) v[s] = std::max ({ q.drum[kKick][s], q.drum[kClap][s] * 0.9f, q.drum[kOpen][s] * 0.6f, q.drum[kTom][s] * 0.55f, q.drum[kHat][s] * 0.45f, q.drum[kSnare][s] * 0.95f, q.drum[kRide][s] * 0.5f, q.drum[kRim][s] * 0.5f, q.drum[kShake][s] * 0.35f });
            else if (i == Isla && q.style == stHeld) v[s] = 0.6f;
            else { const auto& c = q.cell[s]; v[s] = c.on ? (i == Isla ? 0.8f : i == Eck ? 0.45f + c.d * 0.07f : 0.3f + c.d * 0.05f + c.o * 0.3f) : 0.0f; }
        }
    }

private:
    void note (int line, int a, int b) { if (nDiary == kDiary) { for (int i = 1; i < kDiary; ++i) diary[i - 1] = diary[i]; --nDiary; } diary[nDiary++] = { songBar() + 1, line, a, b }; }
    template <typename T> void speak (T& r, int what, int steps = 22) { r.say = what; r.sayPick = (int) (rng.next() & 0xffff); r.sayUntil = n + steps; }
    void bond (int a, int b, float d) { const float v = std::clamp (mem.bond[a][b] + d, -1.0f, 1.0f); mem.bond[a][b] = mem.bond[b][a] = v; }
    float dens (const Person& r, const Rules& k) const { return std::clamp (k.busy / 100 + r.extra, 0.05f, 1.0f); }
    static float seat (int room, int id) { constexpr float kit[4] = { 60, 84, 148, 168 }; return room == rTv ? 268.0f + id * 18 : kit[id]; }
    void place (Person& r, int room, int act) { r.at = room; r.f = kRoom[room].floor; r.x = seat (room, r.id); r.act = act; }

    // ---- what each of them would play, left alone
    void fresh (Person& r, const Rules& k)
    {
        const float d = dens (r, k); const int G = r.genre; Pattern q; q.genre = G; auto& g = rng;
        auto gate = [&q] (unsigned mask) { for (int i = 0; i < 16; ++i) q.cell[i].on = (mask >> i) & 1; };
        if (r.id == Morag) freshDrums (q, G, d); else if (r.id == Eck) freshBass (q, G, d);
        else if (r.id == Isla)
        {
            auto mask = [&] (std::initializer_list<int> m) { gate ((unsigned) g.one (m)); }; float len = 1.4f; q.style = stHeld; q.nine = g.chance (0.5f); gate (1);
            switch (G)
            {
                case gHouse: q.style = stStab; q.nine = true; mask ({ 0x2448, 0x0049, 0x0424, 0x2109 }); break;
                case gTrance: if (g.chance (0.65f)) { q.style = stPulse; mask ({ 0xDB6D, 0xB6DB, 0xEEEE }); len = 0.8f; } break;
                case gHard: q.style = stStab; mask ({ 0x4444, 0x4448, 0x1244 }); break;
                case gDnb: case gJungle: if (g.chance (0.3f)) { q.style = stStab; mask ({ 0x0001, 0x0401, 0x0048 }); len = 3; } break;
                case gDubstep: if (g.chance (0.5f)) { q.style = stStab; mask ({ 0x0010, 0x1000, 0x0440 }); } break;
                case gAmbient: q.nine = true; break;
                case gTripHop: q.style = g.chance (0.6f) ? stStab : stHeld; if (q.style == stStab) { mask ({ 0x0401, 0x0081, 0x4001 }); len = 5; } q.nine = true; break;
                case gIdm: if (g.chance (0.6f)) { q.style = stStab; gate (0); for (int i = 0; i < 4; ++i) q.cell[g.i (0, 15)].on = 1; len = g.in (0.5f, 3); } q.nine = true; break;
                default: q.style = k.house == 2 && g.chance (0.6f) ? (int) stStab : g.one ({ stHeld, stStab, stHeld, stPulse }); gate (q.style == stHeld ? 1u : q.style == stPulse ? 0x1249u : (unsigned) g.one ({ 0x0408, 0x0049, 0x0204, 0x4040 }));
            }
            for (auto& c : q.cell) c.len = len;
        }
        else freshLead (q, G, d);
        r.pat = q;
    }
    static void put (Pattern& q, int row, std::initializer_list<int> at, float v) { for (int i : at) q.drum[row][i] = v; }
    void freshDrums (Pattern& q, int G, float d)
    {
        auto& g = rng; const bool four = kGenre[G].four;
        auto hats = [&] (float p, float on, float off) { for (int i = 0; i < 16; ++i) if (g.chance (i % 2 ? p * off : p * on)) q.drum[kHat][i] = i % 2 ? g.in (0.2f, 0.45f) : g.in (0.45f, 0.7f); };
        auto ghosts = [&] (float p) { for (int i : { 7, 9, 15 }) if (g.chance (p)) q.drum[kSnare][i] = g.in (0.18f, 0.35f); };
        q.tone = g.one ({ 0, 3, 7 }); q.order = g.i (0, 23);
        if (four)
        {
            put (q, kKick, { 0, 4, 8, 12 }, 1); put (q, kClap, { 4, 12 }, G == gTrance ? 0.8f : 1.0f); put (q, kOpen, { 2, 6, 10, 14 }, G == gHard ? 1.0f : 0.85f);
            hats (0.35f + d * 0.6f, 1, 1);
            if (G == gTechno) { if (g.chance (0.35f)) q.drum[kKick][g.one ({ 7, 10, 14 })] = 0.6f; if (g.chance (0.3f)) q.drum[kClap][g.one ({ 7, 15, 9 })] = 0.35f; const int pulses = g.one ({ 3, 5, 7 }), rot = g.i (0, 3); for (int i = 0; i < 16; ++i) if ((i * pulses) % 16 < pulses) q.drum[kTom][(i + rot) % 16] = g.in (0.4f, 0.8f); }
            if (G == gHouse) { for (int i = 0; i < 16; ++i) if (i % 2 || g.chance (d)) q.drum[kShake][i] = i % 4 == 2 ? 0.6f : 0.35f; for (int i = 0; i < 3; ++i) q.drum[kRim][g.one ({ 3, 6, 7, 10, 11, 14 })] = g.in (0.4f, 0.7f); }
            if (G == gTrance || G == gHard) { for (int i = 2; i < 16; i += 4) q.drum[kRide][i] = 0.5f; if (G == gHard && d > 0.4f) for (int i = 0; i < 16; i += 2) q.drum[kRide][i] = 0.45f; if (g.chance (0.4f)) q.drum[kSnare][15] = 0.4f; }
            return;
        }
        switch (G)
        {
            case gDnb: put (q, kKick, { 0, 10 }, 1); if (g.chance (0.5f)) q.drum[kKick][g.one ({ 2, 11, 6 })] = 0.7f; put (q, kSnare, { 4, 12 }, 1); ghosts (0.3f + 0.3f * d); hats (1, 1, d * 0.6f); if (g.chance (0.6f)) put (q, kRide, { 0, 2, 4, 6, 8, 10, 12, 14 }, 0.4f); q.roll = 0.02f; break;
            case gJungle: put (q, kKick, { 0, 2, 10 }, 0.95f); if (g.chance (0.6f)) q.drum[kKick][11] = 0.8f; put (q, kSnare, { 4, 12 }, 1); ghosts (0.75f); hats (1, 1, 0.3f + d * 0.4f); put (q, kRide, { 0, 4, 8, 12 }, 0.3f); q.roll = 0.05f + 0.08f * d; break;
            case gDubstep: q.drum[kKick][0] = 1; q.drum[kKick][g.one ({ 3, 6, 10, 11 })] = 0.8f; put (q, kSnare, { 8 }, 1); if (g.chance (0.4f)) q.drum[kSnare][15] = 0.3f; hats (0.25f + d * 0.4f, 1, 0.5f); q.drum[kRim][g.one ({ 5, 13, 14 })] = 0.6f; q.roll = 0.04f; break;
            case gAmbient: for (int i = 0; i < 2; ++i) q.drum[kRim][g.i (0, 15)] = g.in (0.2f, 0.35f); if (g.chance (d)) for (int i = 0; i < 16; i += 2) q.drum[kShake][i] = 0.2f; if (g.chance (d * 0.7f)) q.drum[kKick][0] = 0.4f; break;
            case gTripHop: put (q, kKick, { 0, 10 }, 1); q.drum[kKick][g.one ({ 7, 3, 11 })] = 0.75f; put (q, kSnare, { 4, 12 }, 1); ghosts (0.3f); hats (1, 1, 0.15f + d * 0.3f); if (g.chance (0.4f)) q.drum[kOpen][g.one ({ 6, 14 })] = 0.5f; break;
            default:   // IDM: the hits are familiar, the places aren't
            {
                q.drum[kKick][0] = 1; for (int i = 0; i < 3; ++i) q.drum[kKick][g.i (1, 15)] = g.in (0.5f, 0.9f); q.drum[kSnare][g.one ({ 4, 5, 3 })] = 1; q.drum[kSnare][g.one ({ 12, 11, 13, 10 })] = 0.9f; ghosts (0.4f);
                for (int i = 0; i < 16; ++i) { if (g.chance (0.3f + d * 0.5f)) q.drum[kHat][i] = g.in (0.15f, 0.7f); if (g.chance (0.2f + d * 0.2f)) q.drum[kRim][i] = g.in (0.2f, 0.7f); if (g.chance (0.12f)) q.drum[kTom][i] = g.in (0.3f, 0.6f); } q.roll = 0.08f + 0.12f * d;
            }
        }
    }
    void freshBass (Pattern& q, int G, float d)
    {
        auto& g = rng; auto note = [&] (int i, float len, int deg, float v = 1) { auto& c = q.cell[i]; c = Cell(); c.on = 1; c.len = len; c.d = (int8_t) deg; c.v = v; };
        auto other = [&] (float root) { return g.chance (root) ? 0 : g.one ({ 7, 6, 4, 2 }); };
        switch (G)
        {
            case gHouse: { static constexpr int m[4] = { 0x2449, 0x4444, 0x4909, 0x2489 }; const int k = m[g.i (0, 3)]; for (int i = 0; i < 16; ++i) if ((k >> i) & 1) note (i, 0.9f, other (0.55f)); q.moves = true; return; }
            case gTrance: { const int k = g.one ({ 0xCCCC, 0x4444, 0xEEEE }); for (int i = 0; i < 16; ++i) if ((k >> i) & 1) note (i, 0.7f, g.chance (0.85f) ? 0 : 7, i % 4 == 2 ? 1.0f : 0.75f); q.moves = true; return; }
            case gHard: { const int k = g.one ({ 0x4444, 0xEEEE, 0x4444 }); for (int i = 0; i < 16; ++i) if ((k >> i) & 1) note (i, k == 0x4444 ? 1.5f : 0.7f, g.chance (0.8f) ? 0 : g.one ({ 7, 2 })); return; }
            case gDnb: q.patch = bReese; q.moves = g.chance (0.7f); if (g.chance (0.5f)) { note (0, 9, 0); note (10, 5.5f, other (0.4f)); } else { note (0, 5.5f, 0); note (6, 3.5f, other (0.4f)); note (10, 5.5f, other (0.5f)); } return;
            case gJungle: q.patch = bSub; q.moves = g.chance (0.4f); note (0, 2.6f, 0); note (3, 2.6f, other (0.5f)); if (g.chance (0.7f)) note (6, 2.6f, other (0.5f)); note (g.one ({ 10, 11 }), 3.5f, other (0.4f)); return;
            case gDubstep: q.patch = bWobble; note (0, 7.5f, 0); note (8, g.chance (0.5f) ? 7.5f : 3.5f, other (0.6f)); if (g.chance (0.4f + d * 0.3f)) note (12, 3.5f, g.one ({ 0, 1, 2, 7 })); for (auto& c : q.cell) c.o = (int8_t) g.i (0, 4); return;   // o picks the wobble speed
            case gAmbient: q.patch = bSub; q.moves = true; note (0, 15, 0, 0.55f); return;
            case gTripHop: q.patch = g.chance (0.5f) ? bRound : bSub; q.moves = g.chance (0.5f); note (0, 2.8f, 0); note (3, 1.6f, other (0.6f), 0.8f); note (g.one ({ 7, 8, 6 }), 1.6f, other (0.5f), 0.8f); note (10, 3.2f, other (0.6f)); if (g.chance (0.5f)) note (14, 1.4f, g.one ({ 6, 4, 2 }), 0.7f); return;
            case gIdm: q.patch = g.one ({ bSub, bReese, bRound }); q.moves = g.chance (0.5f); note (0, 2, 0); for (int i = 0; i < 4; ++i) note (g.i (1, 15), g.in (0.4f, 3), g.one ({ 0, 0, 2, 4, 6, 7 }), g.in (0.6f, 1)); return;
            default: break;
        }
        q.style = d > 0.55f ? g.one ({ stRoll, stRoll, stGallop, stOff }) : g.one ({ stOff, stDub, stOff, stRoll });
        const int k = q.style == stRoll ? 0xEEEE : q.style == stGallop ? 0xCCCC : q.style == stOff ? 0x4444 : 0x0849; static constexpr float roll[4] = { 0, 0.62f, 1, 0.75f };
        for (int i = 0; i < 16; ++i) if ((k >> i) & 1) note (i, q.style == stDub ? 1.7f : 0.85f, other (0.8f), q.style == stRoll ? roll[i % 4] : 1.0f);
        q.moves = q.style != stRoll && g.chance (0.6f);
    }
    void freshLead (Pattern& q, int G, float d)
    {
        auto& g = rng; q.square = g.chance (0.35f); q.phase = g.f(); float p = 0.4f + d * 0.5f, len = 0.55f; int pool[7] = {}, np = 0; auto use = [&] (std::initializer_list<int> a) { np = 0; for (int x : a) pool[np++] = x; }; if (g.chance (0.5f)) use ({ 0, 0, 0, 2, 6 }); else use ({ 0, 0, 7, 4, 3 });
        if (G == gTrance)
        {
            static constexpr int arps[4][4] = { { 0, 2, 4, 7 }, { 7, 4, 2, 0 }, { 0, 4, 2, 7 }, { 0, 7, 4, 7 } }; const auto& a = arps[g.i (0, 3)]; q.patch = lPluck; q.moves = true; q.square = false;
            for (int i = 0; i < 16; ++i) { auto& c = q.cell[i]; c.on = g.chance (0.75f + d * 0.25f); c.d = (int8_t) a[i % 4]; c.o = 1; c.a = i % 4 == 0; c.len = 0.6f; } return;
        }
        switch (G)
        {
            case gHouse: q.patch = lPluck; p = 0.2f + d * 0.2f; use ({ 0, 2, 4, 6, 7 }); break;
            case gHard: p = 0.55f + d * 0.4f; break;
            case gDnb: q.patch = g.chance (0.5f) ? lPluck : lAcid; p = 0.1f + d * 0.12f; use ({ 0, 4, 6, 7 }); len = 1; break;
            case gJungle: q.patch = lPluck; q.square = true; p = 0.1f + d * 0.15f; use ({ 0, 0, 2, 7 }); len = 1.2f; break;
            case gDubstep: p = 0.12f + d * 0.15f; use ({ 0, 1, 7, 2 }); len = 1; break;
            case gAmbient: q.patch = lPluck; p = 0.08f + d * 0.12f; use ({ 0, 2, 4, 6, 7 }); len = 3; break;
            case gTripHop: q.patch = lPluck; q.square = true; p = 0.12f + d * 0.12f; use ({ 0, 2, 3, 4, 6 }); len = 2; break;
            case gIdm: q.patch = g.chance (0.6f) ? lPluck : lAcid; p = 0.3f + d * 0.4f; use ({ 0, 2, 3, 4, 6, 7, 9 }); q.roll = 0.15f; break;
            default: break;
        }
        for (auto& c : q.cell) if (g.chance (p)) { c.on = 1; c.d = (int8_t) pool[g.i (0, np - 1)]; c.o = g.chance (q.patch == lPluck ? 0.45f : 0.2f); c.a = g.chance (0.3f); c.s = q.patch == lAcid && g.chance (0.28f); c.len = c.s ? 1.1f : len; }
        if (q.patch == lAcid && kGenre[G].four && ! q.cell[0].on) { q.cell[0] = Cell(); q.cell[0].on = q.cell[0].a = 1; q.cell[0].len = 0.55f; }
        bool any = false; for (auto& c : q.cell) any |= c.on != 0; if (! any) { q.cell[6].on = 1; q.cell[6].len = len; }
    }
    void mutate (Person& r, int times, const Rules& k)
    {
        auto& g = rng; auto& q = r.pat;
        while (times-- > 0)
        {
            const int i = g.i (0, 15); auto& c = q.cell[i];
            if (r.id == Morag) { const bool four = kGenre[q.genre].four; const int w = four ? g.one ({ kHat, kHat, q.genre == gTechno ? kTom : kShake, kRim, kClap }) : g.one ({ kHat, kHat, kRim, kSnare }); if (w == kSnare) { const int j = g.one ({ 7, 9, 15, 6 }); q.drum[kSnare][j] = q.drum[kSnare][j] > 0 ? 0.0f : 0.3f; } else if (w == kClap) q.drum[kClap][g.one ({ 7, 9, 15 })] = g.chance (0.5f) ? 0.35f : 0.0f; else q.drum[w][i] = q.drum[w][i] > 0 ? 0.0f : g.in (0.3f, 0.7f); }
            else if (r.id == Eck) { if (c.on) c.d = (int8_t) (g.chance (0.6f) ? 0 : g.one ({ 7, 6, 4, 2 })); else if (kGenre[q.genre].four && i % 4 && g.chance (dens (r, k))) { c = Cell(); c.on = 1; c.v = 0.7f; } }
            else if (r.id == Isla) { if (q.style == stHeld) q.nine = ! q.nine; else for (int a = 0; a < 16; ++a) if (q.cell[a].on) { q.cell[a].on = 0; q.cell[(a + g.one ({ 1, 2, 3, 15 })) % 16].on = 1; break; } }
            else if (q.genre == gTrance) c.d = (int8_t) g.one ({ 0, 2, 4, 7 });
            else if (c.on && g.chance (0.4f)) { if (i) c.on = 0; }
            else if (q.patch == lPluck && g.chance (0.6f)) { if (c.on) c.d = (int8_t) g.one ({ 0, 2, 4, 6, 7 }); }
            else { c = Cell(); c.on = 1; c.d = (int8_t) g.one ({ 0, 0, 2, 3, 4, 6, 7 }); c.o = g.chance (0.2f); c.a = g.chance (0.35f); c.s = q.patch == lAcid && g.chance (0.3f); c.len = c.s ? 1.1f : 0.55f; }
        }
    }
    /** A friendly visit: the host picks up the visitor's rhythm. */
    void borrow (Person& h, const Person& v, const Rules& k)
    {
        float hit[16]; view (v.id, hit); auto& g = rng; auto& q = h.pat; int used = 0;
        for (int i = 0; i < 16; ++i)
        {
            const bool x = hit[i] > 0.3f; auto& c = q.cell[i];
            if (h.id == Morag) q.drum[kTom][i] = x && i % 4 ? g.in (0.5f, 0.8f) : 0.0f;
            else if (h.id == Eck) { c = Cell(); if (x && i % 4) { c.on = 1; c.v = 0.9f; c.d = g.chance (0.7f) ? 0 : 7; } }
            else if (h.id == Isla) { q.style = stStab; c = Cell(); c.len = 1.4f; if (x && used < 3) { c.on = 1; ++used; } }
            else { c = Cell(); if (x) { c.on = 1; c.d = (int8_t) g.one ({ 0, 0, 2, 6 }); c.o = g.chance (0.25f); c.a = g.chance (0.3f); c.s = q.patch == lAcid && g.chance (0.25f); c.len = c.s ? 1.1f : 0.55f; } }
        }
        float now[16]; view (h.id, now); if (std::none_of (now, now + 16, [] (float a) { return a > 0; })) fresh (h, k);
        mem.tune[h.id] = h.pat; mem.hasTune[h.id] = true;
    }

    // ---- getting about. Speeds are per sixteenth, so they walk in time.
    static void go (Body& r, int room, float x, int then)
    {
        const bool keep = r.cl > 0 && r.nw > 0; const Way first = r.w[0]; int f = r.f; r.nw = 0;
        if (keep) { r.w[r.nw++] = first; f += first.climb; }
        while (f != kRoom[room].floor) { const int d = kRoom[room].floor > f ? 1 : -1; r.w[r.nw++] = { (int16_t) (d > 0 ? 191 : 219), 0 }; r.w[r.nw++] = { 0, (int8_t) d }; f += d; }
        r.w[r.nw++] = { (int16_t) x, 0 }; r.act = aWalk; r.then = then; r.to = room; r.at = rNowhere;
    }
    void home (Person& r) { go (r, kCast[r.id].room, (float) kCast[r.id].homeX, aReady); }
    static bool walk (Body& r, float speed)
    {
        if (r.act != aWalk) return false;
        if (r.nw)
        {
            const Way w = r.w[0];
            if (w.climb) { r.cl += 1.0f / 13; r.dir = w.climb; if (r.cl >= 0.999f) { r.f += w.climb; r.x = w.climb > 0 ? 219.0f : 191.0f; r.cl = 0; r.shift(); } }
            else { const float d = w.x - r.x; if (std::abs (d) > 0.01f) r.dir = d > 0 ? 1 : -1; if (std::abs (d) <= speed) { r.x = w.x; r.shift(); } else r.x += d > 0 ? speed : -speed; }
        }
        if (r.nw) return false;
        r.at = r.to; r.act = r.then; return true;
    }
    void walkAll() { for (auto& r : p) if (walk (r, 4.2f)) { if (r.flick) flick (r, r.id, false); else arrive (r); } for (auto& q : guest) if (q.who >= 0 && walk (q, 4.2f)) guestArrive (q); if (walk (dog, 6.0f)) dogArrive(); if (riding && walk (rider, 5.4f)) riderArrive(); }

    // ---- pizza, and what comes after it
    template <typename T> bool slice (T& q) { if (slices <= 0) return false; --slices; ++eaten; q.food = bar() + 3; if (hunger.chance (0.4f)) { q.say = sYum; q.sayPick = hunger.i (0, 999); q.sayUntil = n + 22; } if (slices == 0) note (dNoPizza, 0, 0); return true; }
    int asleep() const { int c = 0; for (auto& q : guest) c += q.who >= 0 && (q.act == aAsleep || (q.act == aWalk && q.then == aAsleep)); return c; }
    void riderArrive() { if (riding == 1) { riding = 2; rider.until = bar() + 1; rider.dir = 1; const int m = hunger.i (2, 3); boxes = m; slices = m * 6; ++delivered; note (dPizza, m, 0); rider.say = sRider; rider.sayPick = hunger.i (0, 999); rider.sayUntil = n + 30; for (auto& q : guest) if (q.who >= 0 && q.act == aDance && ! q.food && hunger.chance (0.5f)) go (q, rKitchen, plate (slot (q)), aEat); } else { riding = 0; riderNext = bar() + hunger.i (26, 52); } }
    static float plate (int i) { return i % 2 ? kTableX + 14.0f + (float) i * 2 : kTableX - 14.0f - (float) i * 2; }
    void pizzaBar()
    {
        const int b = bar(); if (riding == 0 && b >= riderNext && slices == 0) { rider = Guest(); rider.who = 0; rider.x = -14; rider.f = 0; riding = 1; go (rider, rKitchen, kTableX - 13, aEat); } if (riding == 2 && b > rider.until) { riding = 3; go (rider, rKitchen, -14, aGone); }
        for (auto& r : p) { if (r.food && b >= r.food) r.food = 0; if (r.act == aKitchen && ! r.food && slices > 0 && b + 2 < r.until && hunger.chance (0.6f)) { const int until = r.until; go (r, rKitchen, plate (r.id), aEat); r.until = until; } if (r.nap && (r.act != aTv || b >= r.nap)) r.nap = 0; if (r.act == aTv && ! r.nap && b + 3 < r.until && b > r.since && hunger.chance (0.14f)) { r.nap = r.until - 1; ++slept; r.say = sSleepy; r.sayPick = hunger.i (0, 999); r.sayUntil = n + 16; note (dSpark, r.id, 0); } } for (auto& q : guest) if (q.food && b >= q.food) q.food = 0;
        if (dogEats && b >= dogEats) dogEats = 0; if (! dogEats && slices > 0 && ! mouth && dog.act == aSit && hunger.chance (0.12f)) go (dog, rKitchen, kTableX - 24, aEat);
    }

    // ---- beer
    int empties() const { int c = 0; for (auto& q : can) c += q.on; return c; }
    template <typename T> bool take (T& q) { open = n + 14; if (fridge <= 0) { if (thirst.chance (0.5f)) { q.say = sNoBeer; q.sayPick = thirst.i (0, 999); q.sayUntil = n + 22; note (dDry, 0, 0); } return false; } --fridge; ++drunk; q.beer = bar() + thirst.i (5, 11); if (thirst.chance (0.4f)) { q.say = sBeer; q.sayPick = thirst.i (0, 999); q.sayUntil = n + 22; } return true; }
    /** Finished. It goes on the floor, wherever they are. */
    template <typename T> void drop (T& q) { if (! q.beer || bar() < q.beer || q.at == rNowhere || q.act == aWalk || q.cl > 0) return; q.beer = 0; for (auto& c : can) if (! c.on) { c.on = true; c.x = std::clamp (q.x + (float) thirst.i (-7, 7), 26.0f, 378.0f); if (q.at == rKitchen && std::abs (c.x - kBinX) < 9) c.x -= 16; c.f = q.f; c.room = q.at; c.colour = thirst.i (0, 2); ++dropped; return; } }
    void dogArrive()
    {
        if (dog.act == aEat) { dog.act = aSit; dog.dir = 1; if (slices > 0) { --slices; ++dogAte; dogEats = bar() + 3; note (dDogPizza, 0, 0); if (slices == 0) note (dNoPizza, 0, 0); } }
        else if (dog.act == aFetch) { dog.act = aSit; if (after >= 0 && can[after].on && ! mouth) { can[after].on = false; mouth = 1 + can[after].colour; go (dog, rKitchen, kBinX + 13, aBin); } after = -1; }
        else if (dog.act == aBin) { dog.act = aSit; dog.dir = -1; if (mouth) { mouth = 0; ++bin; ++tidied; if (tidied == 1 || thirst.chance (0.35f)) note (dTidy, 0, 0); } }
    }
    void drinks()
    {
        for (auto& q : guest) if (q.who >= 0) drop (q); for (auto& r : p) { drop (r); if (r.act == aKitchen && ! r.beer && bar() + 2 < r.until && fridge > 0 && thirst.chance (0.10f)) { const int until = r.until; go (r, rKitchen, kFridgeX + 4, aFridge); r.until = until; } }
        if (dog.act == aWalk || dogEats) return; for (auto& w : row) if (w.on) return; if (mouth) { go (dog, rKitchen, kBinX + 13, aBin); return; } if (! thirst.chance (0.6f)) return;
        float best = 1e9f; after = -1; for (int i = 0; i < kCans; ++i) if (can[i].on) { const float d = std::abs (can[i].x - dog.x) + 200.0f * (float) std::abs (can[i].f - dog.f); if (d < best) { best = d; after = i; } } if (after >= 0) go (dog, can[after].room, can[after].x, aFetch);
    }
    void arrive (Person& r)
    {
        const int b = bar();
        if (r.act == aTv || r.act == aKitchen) { r.until = b + rng.i (5, 12); speak (r, r.act == aTv ? sTv : sKitchen); r.dir = r.act == aTv || r.id < 2 ? 1 : -1; note (r.act == aTv ? dTelly : dKettle, r.id, 0); }
        else if (r.act == aVisit)
        {
            auto& h = p[r.host]; r.dir = kCast[h.id].homeX > r.x ? 1 : -1;
            if (h.at != kCast[h.id].room) { r.plan = pFiddle; r.until = b + 3; note (dFiddle, r.id, h.id); return; }
            if (r.plan != pArgue) r.plan = rng.chance (temperNow * (0.25f + 0.5f * kCast[r.id].temper + (r.cross + h.cross) * 0.6f) * (1 - mem.bond[r.id][h.id])) ? pArgue : pJam;
            r.until = b + (r.forced ? 1 : rng.i (3, 6)); r.forced = false; speak (r, sVisit); note (dDropIn, r.id, h.id);
        }
        else if (r.act == aFridge) { take (r); r.act = aKitchen; r.dir = -1; } else if (r.act == aEat) { slice (r); r.act = aKitchen; r.dir = r.x < kTableX ? 1 : -1; }
        else if (r.act == aSing) { if (singer >= 0) { r.act = aKitchen; return; } singer = r.id; word = rng.i (0, kWords - 1); r.dir = -1; note (dSings, 99, r.id); }
        else r.dir = 1;
    }
    void visit (Person& r, Person& h, bool angry)
    {
        r.host = h.id; r.plan = angry ? pArgue : pNone; r.forced = angry; const int s = kRoom[kCast[h.id].room].side;
        go (r, kCast[h.id].room, (float) (kCast[h.id].homeX + (s ? -30 - r.id * 5 : 30 + r.id * 5)), aVisit);
    }
    /** Playing, and not about to have to walk home first: somebody rowing in the kitchen will. */
    bool settled (int j) const { return sounding (j) && (p[j].act != aArgue || p[j].at == kCast[j].room); }
    bool canGo (int i) const { int c = 0; bool rhythm = false; for (int j = 0; j < kPeople; ++j) if (j != i && settled (j)) { ++c; rhythm |= j < 2; } return c >= 2 && rhythm; }
    void leave (Person& r, const Rules& k, int where = rNowhere)
    {
        speak (r, sBored);
        if (where == rNowhere && rng.chance (0.1f + 0.8f * k.social / 100))
        {
            float w[kPeople] = {}, sum = 0; for (int j = 0; j < kPeople; ++j) if (j != r.id && (p[j].act == aPlay || p[j].act == aSulk)) sum += w[j] = 1.05f + 0.8f * mem.bond[r.id][j];
            if (sum > 0) { float x = rng.f() * sum; int j = 0, last = 0; for (; j < kPeople; ++j) { if (w[j] <= 0) continue; last = j; if ((x -= w[j]) <= 0) break; } note (dOffToSee, r.id, last); visit (r, p[last], false); return; }
        }
        const int w = where == rNowhere ? rng.one ({ rTv, rKitchen }) : where; note (dBored, r.id, 0); go (r, w, seat (w, r.id), w == rTv ? aTv : aKitchen);
    }
    void fight (Person& a, Person& b)
    {
        for (auto* r : { &a, &b }) { r->act = aArgue; r->nw = 0; r->cl = 0; r->follow = 0; r->hold = 0; r->cross = 1; }
        a.dir = b.x >= a.x ? 1 : -1; b.dir = -a.dir; bond (a.id, b.id, -0.1f);
        for (auto& q : row) if (! q.on) { q = { a.id, b.id, bar() + rng.i (4, 7), true }; break; }
        note (dRow, a.id, b.id); go (dog, rKitchen, 164, aHide);
    }
    void settle (Row& w, bool peace, const Rules& k, Events* out)
    {
        w.on = false; auto& a = p[w.a]; auto& b = p[w.b]; const bool ok = peace || rng.chance (std::clamp (0.45f + 0.3f * mem.bond[a.id][b.id], 0.1f, 0.9f));
        bond (a.id, b.id, ok ? 0.25f : -0.2f);
        if (ok) { for (auto* r : { &a, &b }) { r->cross = 0.1f; speak (*r, sSorry); } borrow (b, a, k); note (dMadeUp, a.id, b.id); }
        else { if (out) { Event e; e.step = n; e.who = Morag; e.note = nSlam; e.fx = true; e.vel = 110; out->add (e); } note (dStormed, a.id, b.id); }
        for (auto* r : { &a, &b })
        {
            r->bored = 0.15f; if (! ok) { r->sulky = true; speak (*r, sSulk); }
            if (r->at == kCast[r->id].room) { r->act = ok ? aPlay : aSulk; r->until = bar() + 8; r->sulky = false; } else home (*r);
        }
    }

    // ---- the front door, the dance floor, the mic and the lights
    template <typename T> void flick (T& r, int who, bool guestly)
    {
        r.flick = false; lights = ! lights; speak (r, sLights); note (lights ? dLightsOn : dLightsOff, who, guestly);
        if constexpr (std::is_same_v<T, Guest>) dance (r); else { r.act = aKitchen; r.dir = -1; }
    }
    int slot (const Guest& q) const { return (int) (&q - guest); }
    float floorX (int room, int i) const { return room == rTv ? 246.0f + i * 13 : 78.0f + i * 12; }
    void dance (Guest& q, int room = rNowhere) { if (room == rNowhere) room = rng.one ({ rKitchen, rKitchen, rTv }); q.pal = -1; q.until = bar() + rng.i (4, 10); go (q, room, floorX (room, slot (q)), aDance); }
    void goHome (Guest& q, int say) { if (singer == 4 + slot (q)) singer = -1; speak (q, say); go (q, rKitchen, -14, aGone); }
    void guestArrive (Guest& q)
    {
        const int b = bar(); auto& g = rng;
        if (q.act == aGone) { q.who = -1; q.act = aSit; q.x = -14; q.f = 0; return; }
        if (q.act == aSwitch) { flick (q, q.who, true); return; }
        if (q.act == aFridge) { q.dir = -1; q.until = b + 1; if (q.pack) { fridge += q.pack; ++brought; q.pack = 0; note (dPack, q.who, 0); } if (! q.beer) take (q); return; }
        if (q.act == aEat) { q.dir = q.x < kTableX ? 1 : -1; q.until = b + 2; slice (q); return; } if (q.act == aAsleep) { q.dir = 1; q.until = b + hunger.i (8, 18); ++slept; q.say = sSleepy; q.sayPick = hunger.i (0, 999); q.sayUntil = n + 14; note (dSpark, q.who, 1); return; }
        if (q.act == aDance) { q.dir = g.chance (0.5f) ? 1 : -1; if (g.chance (0.3f)) speak (q, sWoo); }
        if (q.act == aSing) { if (singer >= 0) { dance (q, rKitchen); return; } singer = 4 + slot (q); word = pickWord (q.who); q.dir = -1; q.until = b + g.i (2, 6); note (dSings, q.who, 0); }
        if (q.act == aChat)
        {
            auto& o = guest[q.pal]; if (o.who < 0 || o.act != aDance || o.at != q.at) { dance (q); return; }
            q.dir = o.x > q.x ? 1 : -1; o.dir = -q.dir; o.act = aChat; o.pal = slot (q); o.until = q.until = b + g.i (2, 4); speak (q, sChat, 26);
        }
        if (q.act == aTell) { q.dir = kCast[q.host].homeX > q.x ? 1 : -1; q.until = b + 1; if (p[q.host].at == kCast[q.host].room && sounding (q.host)) speak (q, q.wishKind == qGenre ? sGenre : sTell, 28); q.sayPick = q.wishKind == qGenre ? q.wish : q.wishKind; }
    }
    int pickWord (int who) { constexpr int own[kGenres] = { 10, 17, 3, 7, 6, 9, 6, 13, 14, 15 }; return rng.chance (0.3f) ? own[genre] : rng.chance (0.2f) ? own[kGuest[who].taste] : genre == gAmbient || genre == gTripHop ? rng.one ({ 11, 12, 13, 14, 0 }) : rng.i (0, kWords - 1); }
    void onGuests (const Rules& k)
    {
        const int b = bar(); auto& g = rng; int playing = 0; for (int i = 0; i < kPeople; ++i) playing += sounding (i);
        const int want = (int) std::lround (k.guests / 100 * kGuests * std::min (1.0f, 0.25f + b / 24.0f));
        if (guests() < want && g.chance (0.5f))
        {
            float w[kGuestCast], sum = 0; for (int i = 0; i < kGuestCast; ++i) { w[i] = 1.05f + mem.fond[i] + (kGuest[i].taste == genre ? 0.6f : 0.0f); for (auto& q : guest) if (q.who == i) w[i] = 0; sum += w[i]; }
            float x = g.f() * sum; int c = 0; for (int i = 0; i < kGuestCast; ++i) if (w[i] > 0) { c = i; if ((x -= w[i]) <= 0) break; }
            for (auto& q : guest) if (q.who < 0) { q = Guest(); q.who = c; q.x = -14; q.f = 0; q.stay = b + g.i (24, 72); q.fun = 0.6f + 0.2f * mem.fond[c]; speak (q, sHello, 30); dance (q, rKitchen); note (dArrive, c, 0); if (thirst.chance (0.85f)) { q.pack = thirst.one ({ 4, 4, 6 }); if (thirst.chance (0.6f)) { q.say = sPack; q.sayPick = thirst.i (0, 999); } go (q, rKitchen, kFridgeX, aFridge); } break; }
        }
        for (auto& q : guest)
        {
            if (q.who < 0 || q.act == aWalk) continue;
            const bool mine = kGuest[q.who].taste == genre; q.fun = std::clamp (q.fun + (playing < 2 ? -0.03f : mine ? 0.025f : -0.008f) + (lights && q.at == rKitchen ? 0.008f : 0.0f), 0.0f, 1.0f);
            if (q.act == aChat && (q.pal < 0 || guest[q.pal].who < 0 || guest[q.pal].act != aChat)) { dance (q); continue; }
            if (q.act == aChat && g.chance (0.6f)) speak (q, sChat, 20);
            if (q.act == aDance && g.chance (0.06f)) speak (q, sWoo);
            if ((b >= q.stay || q.fun < 0.12f || guests() > want + 1) && q.act == aDance) { const bool happy = q.fun > 0.4f; float& f = mem.fond[q.who]; f = std::clamp (f + (happy ? 0.25f : -0.25f), -1.0f, 1.0f); note (happy ? dGoneHome : dGone, q.who, 0); goHome (q, happy ? sBye : sMeh); continue; }
            if (b < q.until) continue;
            if (q.act == aFridge) { if (thirst.chance (0.12f) && q.beer) note (dBeer, q.who, 0); dance (q, rKitchen); continue; }
            if (q.act == aEat) { dance (q, rKitchen); continue; } if (q.act == aAsleep) { q.say = sWoke; q.sayPick = hunger.i (0, 999); q.sayUntil = n + 24; note (dWoke, q.who, 1); q.fun = std::max (q.fun, 0.5f); q.stay = std::max (q.stay, b + 10); dance (q, rTv); continue; }
            if (q.act == aTell) { tell (q, k); continue; }
            if (q.act == aSing) singer = -1;
            if (q.act == aChat) { auto& o = guest[q.pal]; if (g.chance (0.75f)) { q.fun = std::min (1.0f, q.fun + 0.15f); o.fun = std::min (1.0f, o.fun + 0.15f); if (g.chance (0.4f)) note (dPals, q.who, o.who); const int room = o.at; dance (o, room); dance (q, room); } else { speak (o, sMeh); o.fun *= 0.7f; dance (o, q.at == rTv ? rKitchen : rTv); dance (q); } continue; }
            // bored of dancing, so what next?
            if (! q.beer && b + 4 < q.stay && thirst.chance (fridge > 0 ? 0.40f : 0.05f)) { go (q, rKitchen, kFridgeX + (float) (slot (q) % 3) * 5, aFridge); continue; }
            if (slices > 0 && ! q.food && hunger.chance (0.4f)) { go (q, rKitchen, plate (slot (q)), aEat); continue; }
            if (b + 6 < q.stay && hunger.chance (q.at == rTv ? 0.50f : 0.16f) && asleep() < 2) { int spot = hunger.i (0, 1); for (auto& o : guest) if (&o != &q && o.who >= 0 && o.bunk == spot + 1 && (o.act == aAsleep || o.then == aAsleep)) spot = 1 - spot; q.bunk = spot + 1; go (q, rTv, kSofa[spot], aAsleep); continue; }
            const float x = g.f();
            if (x < 0.22f + (mine ? 0.0f : 0.14f) && playing) { int c[kPeople], m = 0; for (int i = 0; i < kPeople; ++i) if (sounding (i) && p[i].act != aArgue) c[m++] = i; if (m) { q.host = c[g.i (0, m - 1)]; q.wishKind = ! mine && g.chance (0.65f) ? (int) qGenre : g.one ({ qIdea, qBusy, qCalm, qDrop }); q.wish = kGuest[q.who].taste; const auto& h = kCast[q.host]; go (q, h.room, (float) (h.homeX + (kRoom[h.room].side ? -46 + slot (q) * 2 : 46 - slot (q) * 2)), aTell); continue; } }
            if (x < 0.5f && singer < 0) { go (q, rKitchen, kMicX + 8, aSing); continue; }
            if (x < (lights ? 0.56f : 0.66f)) { q.flick = true; go (q, rKitchen, kSwitchX - 4, aSwitch); continue; }
            if (x < 0.85f) { int c[kGuests], m = 0; for (int i = 0; i < kGuests; ++i) if (&guest[i] != &q && guest[i].who >= 0 && guest[i].act == aDance) c[m++] = i; if (m) { q.pal = c[g.i (0, m - 1)]; const auto& o = guest[q.pal]; go (q, o.at, o.x + (o.x > (o.at == rTv ? 300 : 120) ? -13 : 13), aChat); continue; } }
            dance (q, q.at == rTv ? rKitchen : rTv);
        }
        // whoever of the four is in the kitchen might have a go at the mic, or the switch
        for (auto& r : p)
        {
            if (r.act == aSing && b >= r.until) { r.act = aKitchen; singer = -1; r.until = b + g.i (1, 4); }
            else if (r.act == aKitchen && r.until > b + 1) { if (singer < 0 && g.chance (0.08f)) { r.sulky = false; r.until = b + g.i (2, 4); go (r, rKitchen, kMicX + 8, aSing); } else if (g.chance (lights ? 0.03f : 0.08f)) { r.flick = true; go (r, rKitchen, kSwitchX - 4, aKitchen); } }
        }
    }
    /** A guest telling one of the four what to play. */
    void tell (Guest& q, const Rules& k)
    {
        auto& r = p[q.host]; auto& g = rng; if (r.at != kCast[r.id].room || ! sounding (r.id) || r.act == aArgue) { dance (q); return; }
        Request x; x.kind = (uint8_t) q.wishKind; x.who = (uint8_t) (1 << r.id); x.note = (uint8_t) q.wish; x.vel = 84; const bool yes = askOne (r, x, k); note (dTold, q.who, r.id);
        if (yes) { q.fun = std::min (1.0f, q.fun + 0.3f); r.bored = std::max (0.0f, r.bored - 0.2f); dance (q); return; }
        q.fun = std::max (0.0f, q.fun - 0.12f); r.cross = std::min (1.0f, r.cross + 0.12f);
        if (r.cross > 0.6f && g.chance (temperNow)) { speak (r, sOut); mem.fond[q.who] = std::max (-1.0f, mem.fond[q.who] - 0.3f); note (dThrown, r.id, q.who); goHome (q, sMeh); } else dance (q);
    }

    // ---- changing what the house plays
    void setSpeed (const Rules& k)
    {
        // Two thirds, four thirds, half or double: all of them land back on the DAW's bar lines after four bars of either.
        dur = 12; if (k.bpm < 20) return; double best = 1e9; for (int d : { 12, 9, 18, 6, 24 }) { const double off = std::abs (std::log2 (k.bpm * 12 / d / kGenre[genre].bpm)) + (d == 12 ? 0.0 : 0.03); if (off < best - 1e-9) { best = off; dur = d; } }
    }
    void switchTo (Person& r, int G, const Rules& k) { r.genre = G; r.genreSince = bar(); r.nextGenre = -1; if (r.act != aArgue) { r.follow = 0; r.extra = 0; fresh (r, k); r.since = std::min (r.since, bar() - 4); } }
    void propose (Person& r, int G, bool asked)
    {
        if (G == r.genre) { r.genreSince = bar(); return; }
        const int b = bar(); note (dNewGenre, r.id, G); r.nextGenre = G; r.nextAt = (b + 3) / 4 * 4; speak (r, sGenre, 30); r.sayPick = G; auto& g = rng;
        for (auto& o : p) if (&o != &r) { const bool keen = g.chance (std::clamp (0.45f + 0.25f * kTaste[o.id][G] + (asked ? 0.25f : 0.0f) + 0.25f * mem.bond[r.id][o.id] - 0.3f * kCast[o.id].stub, 0.1f, 0.95f)); o.nextGenre = G; o.nextAt = r.nextAt + 4 * (keen ? 1 : g.i (2, 3)); if (! keen) { o.cross = std::min (1.0f, o.cross + 0.15f); if (sounding (o.id)) speak (o, sNo); } }
    }
    void onGenre (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; if (b % 4) return;
        if (k.genre != genreKnob) { genreKnob = k.genre; for (auto& r : p) { r.nextGenre = k.genre; r.nextAt = b; } }
        for (auto& r : p) if (r.nextGenre >= 0 && b >= r.nextAt) { if (r.nextGenre != r.genre) switchTo (r, r.nextGenre, k); r.nextGenre = -1; }
        int count[kGenres] = {}, top = genre; for (int i = 0; i < kPeople; ++i) if (sounding (i)) ++count[p[i].genre]; for (int i = 0; i < kGenres; ++i) if (count[i] > count[top] || (count[i] && count[i] == count[top] && i != genre)) top = i;
        if (top != genre) { genre = top; setSpeed (k); prog = kGenre[genre].prog[g.i (0, 3)]; for (auto& r : p) if (! sounding (r.id)) { r.genre = genre; r.nextGenre = -1; } if (b) crash (out); note (dAllGenre, genre, 0); }
        else setSpeed (k);
        if (b % 8 == 0 && k.drift > 0) for (auto& r : p)
        {
            if (r.act != aPlay || r.nextGenre >= 0 || b - r.genreSince < 12) continue;
            if (! g.chance (k.drift / 100 * 0.11f * std::min (2.5f, (b - r.genreSince) / 28.0f))) continue;
            float w[kGenres], sum = 0; for (int i = 0; i < kGenres; ++i) sum += w[i] = i == genre ? 0.0f : kTaste[r.id][i] * kTaste[r.id][i]; float x = g.f() * sum; int c = 0; for (int i = 0; i < kGenres; ++i) if (w[i] > 0) { c = i; if ((x -= w[i]) <= 0) break; }
            propose (r, c, false); break;
        }
    }

    // ---- decisions, once a bar
    void onBar (const Rules& k, Events& out)
    {
        const int b = bar(); auto& g = rng; temperNow = k.temper / 100;
        if (key != k.key && ! moved) key = k.key;
        if (moved && k.key != keyKnob) { moved = false; key = k.key; }
        keyKnob = k.key;
        onGenre (k, out); if (b && b % 32 == 0) prog = kGenre[genre].prog[g.i (0, 3)];
        for (auto& w : row) if (w.on) { if (b >= w.until) settle (w, false, k, &out); else speak (p[g.chance (0.5f) ? w.a : w.b], sRow, 15); }
        for (auto& r : p)
        {
            if (r.act != aArgue) r.cross = std::max (0.0f, r.cross - 0.012f);
            if (r.laterKind >= 0 && b >= r.laterBar) { const int kind = r.laterKind; r.laterKind = -1; if (kind == qGenre) propose (r, r.laterData, true); else carry (r, kind, false, k); }
            if (r.follow && b >= r.follow) unfollow (r, k);
            if (r.act == aPlay)
            {
                r.bored = std::min (1.0f, r.bored + g.in (0.6f, 1.4f) / (8 * std::exp2 (k.span / 100 * 3) * kCast[r.id].span) * (1 - 0.05f * (float) std::min (6, dancers())));   // a dance floor keeps them at it
                if (r.bored >= 1 && b % 4 == 0) { if (canGo (r.id)) leave (r, k); else { r.bored = 0.75f; speak (r, sStay); mutate (r, 3, k); } }
                else if (b > r.since && (b - r.since) % 4 == 0 && g.chance (k.evolve / 100)) mutate (r, g.i (1, 1 + (int) std::lround (k.evolve / 34)), k);
            }
            else if (r.act == aSulk) { if (b >= r.until && b % 4 == 0) { r.act = aPlay; r.since = b; fresh (r, k); note (dSulkOver, r.id, 0); } }
            else if (r.act == aReady)
            {
                if (b % 4 == 0)
                {
                    if (r.sulky) { r.act = aSulk; r.sulky = false; r.until = b + 8; }
                    else
                    {
                        r.genre = genre; r.nextGenre = -1; r.genreSince = b; const bool old = mem.hasTune[r.id] && mem.tune[r.id].genre == genre && ! r.follow && g.chance (0.3f);
                        r.act = aPlay; if (old) r.pat = mem.tune[r.id]; else if (! r.follow) fresh (r, k);
                        r.since = b; r.bored = 0; if (r.id == Morag) crash (out); note (old ? dOldTune : dBack, r.id, 0);
                    }
                }
            }
            else if (r.act == aTv || r.act == aKitchen)
            {
                r.bored = std::max (0.0f, r.bored - 0.12f); Person* m = nullptr; for (auto& q : p) if (&q != &r && q.act == r.act) m = &q;
                if (m) bond (r.id, m->id, 0.01f);
                if (m && g.chance (temperNow * 0.1f * (0.5f + kCast[r.id].temper + r.cross) * (1 - mem.bond[r.id][m->id]))) fight (r, *m);
                else if (b >= r.until) home (r); else if (g.chance (0.14f)) speak (r, r.act == aTv ? sTv : sKitchen);
            }
            else if (r.act == aVisit && b >= r.until)
            {
                auto& h = p[r.host];
                if (r.plan == pArgue && (h.act == aPlay || h.act == aSulk) && h.at == kCast[h.id].room) { fight (r, h); continue; }
                if (r.plan == pFiddle) { mutate (h, 6, k); h.cross = std::min (1.0f, h.cross + 0.35f); bond (r.id, h.id, -0.1f); }
                else if (h.act == aPlay) { borrow (h, r, k); h.bored *= 0.5f; bond (r.id, h.id, 0.15f); note (dRhythm, h.id, r.id); speak (h, sLike); }
                r.bored = 0.1f; home (r);
            }
        }
        onGuests (k); drinks(); pizzaBar();
        int c = 0; for (int i = 0; i < kPeople; ++i) c += sounding (i);
        if (c < 2 && b > 3) for (auto& r : p)
        {
            const int a = r.act == aWalk ? r.then : r.act; if (a == aSing && singer == r.id) singer = -1;
            if (a == aTv || a == aKitchen || a == aSing || (a == aVisit && r.plan != pArgue)) { r.flick = false; home (r); }
            if (r.act == aReady && c == 0) { r.act = r.sulky ? aSulk : aPlay; r.sulky = false; r.until = b + 8; r.genre = genre; fresh (r, k); r.since = b; r.bored = 0; ++c; }   // no waiting for the phrase if nobody's playing
        }
        if (dog.act != aWalk && ! dogEats && b % 8 == 5) { const auto& q = p[g.i (0, 3)]; if (q.at != rNowhere && q.act != aArgue && ! mouth) go (dog, q.at, std::clamp (q.x + 22, 40.0f, 372.0f), aSit); }
    }
    void crash (Events& out) { Event e; e.step = n; e.who = Morag; e.note = nCrash; e.vel = 96; e.len = 4; out.add (e); }

    // ---- being told what to do
    void unfollow (Person& r, const Rules& k)
    {
        int same = 0; for (int i = 1; i < kPeople; ++i) same += r.key >= 0 && p[i].key == r.key;
        if (same >= 2 && key != r.key) { key = r.key; moved = true; note (dMoves, key, 0); }
        r.follow = 0; r.key = -1; r.nTones = 0; r.extra = 0; if (r.act == aPlay) { fresh (r, k); speak (r, sDone); }
    }
    void ask (const Request& q, const Rules& k)
    {
        const int b = bar(); auto& g = rng;
        auto listed = [&q] (int i) { return ((q.who >> i) & 1) != 0; };
        if (q.kind == qStir)
        {
            int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i) && p[i].act != aArgue) from[c++] = i; if (! c) return;
            auto& a = p[from[g.i (0, c - 1)]]; c = 0; for (int i = 0; i < kPeople; ++i) if (i != a.id && p[i].act == aPlay && p[i].at == kCast[i].room) from[c++] = i;
            if (c) { a.cross = 1; speak (a, sWhat); visit (a, p[from[g.i (0, c - 1)]], true); }
            return;
        }
        if (q.kind == qPeace)
        {
            for (auto& r : p) if (listed (r.id)) { r.cross *= 0.3f; if (r.act == aSulk) r.until = b; }
            for (auto& w : row) if (w.on && (listed (w.a) || listed (w.b))) { if (g.chance (0.35f + k.obey / 200)) settle (w, true, k, nullptr); else speak (p[w.a], sStayOut); }
            return;
        }
        if (q.kind == qLights) { lights = ! lights; note (lights ? dLightsOn : dLightsOff, 99, 0); return; }
        if (q.kind == qGenre)
        {   // ask the whole house and it only takes one of them to say yes
            int from[kPeople], c = 0; for (int i = 0; i < kPeople; ++i) if (listed (i)) from[c++] = i; while (c) { const int j = g.i (0, c - 1); if (askOne (p[from[j]], q, k)) return; from[j] = from[--c]; } return;
        }
        for (auto& r : p) if (listed (r.id)) askOne (r, q, k);
    }
    bool askOne (Person& r, const Request& q, const Rules& k)
    {
        const int b = bar(); auto& g = rng; const float firm = q.vel / 127.0f;
        {
            if (q.kind == qNote && r.nPhrase && n - r.phraseStep < 22) { r.phraseStep = n; if (r.took && r.nPhrase < 8) { r.phrase[r.nPhrase++] = q.note; carry (r, qNote, true, k); } return r.took; }
            if (r.act == aArgue) { speak (r, sNotNow); return false; }
            const float c = std::clamp (k.obey / 100 * 1.05f + (firm - 0.6f) * 0.5f - kCast[r.id].stub * 0.35f - r.cross * 0.4f - (r.act == aSulk ? 0.4f : 0.0f), k.obey <= 0 ? 0.0f : 0.03f, k.obey >= 100 ? 1.0f : 0.98f);
            if (firm > 0.75f) r.cross = std::min (1.0f, r.cross + 0.1f);
            const float x = g.f(); const bool yes = x < c || k.obey >= 100;
            if (q.kind == qNote) { r.nPhrase = 1; r.phrase[0] = q.note; r.phraseStep = n; r.took = yes; }
            if (yes) { speak (r, sYes); if (q.kind == qGenre) propose (r, std::min ((int) q.note, kGenres - 1), true); else carry (r, q.kind, false, k); }
            else if (x < c + 0.2f && q.kind != qNote) { speak (r, sLater); r.laterBar = b + g.i (2, 5); r.laterKind = q.kind; r.laterData = std::min ((int) q.note, kGenres - 1); }
            else speak (r, sNo);
            return yes;
        }
    }
    void carry (Person& r, int kind, bool more, const Rules& k)
    {
        const int b = bar(); auto& g = rng;
        if (r.act == aArgue) return;
        if (kind == qBreak) { if (r.act == aPlay || r.act == aSulk) { if (canGo (r.id)) leave (r, k, g.one ({ rTv, rKitchen })); else speak (r, sStay); } return; }
        if (kind == qBack) { if (r.act == aSing) singer = -1; if (r.act == aSing || r.act == aTv || r.act == aKitchen || r.act == aVisit) home (r); else r.bored *= 0.4f; return; }
        if (kind == qDrop) { if (r.id < 2 && r.act == aPlay) r.hold = ((b + 2) / 4 + 1) * 4; return; }
        if (! more) r.follow = b + g.i (4, 6 + (int) std::lround (10 * (1 - kCast[r.id].stub)));
        if (kind == qIdea) fresh (r, k);
        if (kind == qBusy || kind == qCalm) { r.extra = kind == qBusy ? 0.35f : -0.35f; fresh (r, k); }
        if (kind == qNote)
        {
            r.key = r.phrase[0] % 12; r.nTones = 0;
            for (int i = 0; i < r.nPhrase; ++i) { const int t = (r.phrase[i] % 12 - r.key + 12) % 12; bool had = false; for (int j = 0; j < r.nTones; ++j) had |= r.tones[j] == t; if (! had && r.nTones < 5) r.tones[r.nTones++] = t; }
            if (r.id == Morag) for (int i = 1; i < 16; ++i) if (i % 4 && g.chance (0.2f)) r.pat.drum[kTom][i] = 0.8f;
        }
        if (! more) note (dYes, r.id, r.follow - b);
    }

    // ---- one sixteenth of music
    void play (const Rules& k, Events& out)
    {
        constexpr int progs[7][4] = { { 0, 0, 0, 0 }, { 0, 0, 5, 5 }, { 0, 0, 3, 3 }, { 0, 0, 6, 5 }, { 0, 5, 0, 3 }, { 0, 5, 2, 6 }, { 0, 3, 5, 6 } };
        const int s = n & 15, b = bar(), deg = progs[prog][b & 3]; auto& g = rng; float sw = 0;
        auto ev = [&] (int who, int nt, float v, float len) { Event e; e.step = n; e.off = sw; e.who = (uint8_t) who; e.note = (uint8_t) std::clamp (nt, 0, 127); e.vel = (uint8_t) std::clamp ((int) std::lround (v * 127), 1, 127); e.len = len; return e; };
        for (auto& r : p)
        {
            if (! sounding (r.id)) continue;
            const auto& G = kGenre[r.genre]; sw = (s & 1) ? std::min (0.5f, k.swing / 100 * 0.5f + G.swing) : 0.0f;
            const bool crazy = r.act == aArgue, sulk = r.act == aSulk; const int age = b - r.since, pc = r.key < 0 ? key : r.key, base = 28 + (pc + 8) % 12; const auto& q = r.pat;
            if (r.hold && ! crazy) { if (b < r.hold) continue; r.hold = 0; if (r.id == Morag) crash (out); }
            auto pitch = [&] (int d) { if (r.nTones > 1) return r.tones[d % r.nTones] + (d >= 7 ? 12 : 0); return kMinor[d % 7] + 12 * (d / 7); };
            const int c = r.key < 0 ? deg : 0, chordRoot = kMinor[c] - (c > 3 ? 12 : 0);
            if (r.id == Morag)
            {
                auto hit = [&] (int nt, float v, float bend = 0, float off = 0) { auto e = ev (Morag, nt, v, 0.5f); e.bend = bend; e.off += off; e.kit = (int8_t) G.kit; e.duck = nt == nKick ? G.duck : 0; out.add (e); };
                if (crazy)
                {
                    if (s == 0 || g.chance (0.25f)) hit (nKick, 0.9f, g.chance (0.4f) ? g.in (-8, 14) : 0.0f);
                    if (g.chance (0.45f)) { const int m = g.i (1, 4), w = g.one ({ nHat, nClap, nTom, nTom, nOpen }); for (int i = 0; i < m; ++i) hit (w, g.in (0.3f, 0.8f), w == nTom ? (float) g.i (-12, 24) : 0.0f, (float) i / (float) m); }
                    continue;
                }
                const bool last = (b & 7) == 7 && age > 3, fill = last && s >= 12 && G.four; int c = s;
                if (! G.four && q.genre != gAmbient && (b & 3) == 3 && q.genre != gTripHop)   // the break gets chopped: its four quarters in another order
                { int o[4] = { 0, 1, 2, 3 }, z = q.order; for (int i = 3; i > 0; --i) { std::swap (o[i], o[z % (i + 1)]); z /= i + 1; } if (q.genre == gJungle || q.genre == gIdm || s >= 8) c = o[s / 4] * 4 + s % 4; }
                auto roll = [&] (int nt, float v, float up) { if (q.roll > 0 && g.chance (q.roll)) { const int m = g.i (2, 4); for (int i = 0; i < m; ++i) hit (nt, v * (0.5f + 0.5f * (float) (i + 1) / (float) m), up * (float) i, (float) i / (float) m); } else hit (nt, v); };
                if (q.drum[kKick][c] > 0 && ! fill) hit (nKick, q.drum[kKick][c]);
                if (sulk) continue;
                const int in = G.four ? 1 : 0;   // four to the floor builds up in layers; a break comes in whole
                if (q.drum[kSnare][c] > 0) roll (nSnare, q.drum[kSnare][c], 2);
                if (age >= in && q.drum[kHat][c] > 0) roll (nHat, q.drum[kHat][c], 0);
                if (age >= in * 2 && q.drum[kOpen][c] > 0 && dens (r, k) > 0.2f) hit (nOpen, q.drum[kOpen][c]);
                if (age >= in * 2 && q.drum[kShake][c] > 0) hit (nShake, q.drum[kShake][c]);
                if (age >= in * 4 && q.drum[kClap][c] > 0) hit (nClap, q.drum[kClap][c]);
                if (age >= in * 4 && q.drum[kRim][c] > 0) hit (nRim, q.drum[kRim][c], (float) (q.genre == gIdm ? (c * 5) % 9 - 4 : 0));
                if (age >= 8 && q.drum[kRide][c] > 0) hit (nRide, q.drum[kRide][c]);
                if (age >= in * 8 && q.drum[kTom][c] > 0 && ((b & 15) > 3 || ! G.four)) hit (nTom, q.drum[kTom][c] * 0.7f, (float) ((pc + q.tone) % 12));
                if (fill) hit (r.genre == gTechno || r.genre == gHouse ? nClap : nSnare, 0.25f + (s - 12) * 0.15f, r.genre == gHard || r.genre == gTrance ? (float) (s - 12) : 0.0f);
            }
            else if (r.id == Eck)
            {
                if (crazy) { if (g.chance (0.7f)) { auto e = ev (Eck, base + g.i (-2, 25), g.in (0.5f, 1), g.in (0.4f, 2.2f)); e.cut = g.in (200, 2600); e.bend = g.in (-0.6f, 0.6f); out.add (e); } continue; }
                if (sulk) { if (s % 4 == 2) { auto e = ev (Eck, base, 0.8f, 1); e.cut = 200; out.add (e); } continue; }
                const auto& x = q.cell[s]; if (! x.on) continue;
                auto e = ev (Eck, base + (q.moves ? chordRoot : 0) + (x.d ? pitch (x.d) : 0), x.v, x.len); e.patch = (int8_t) q.patch; if (q.patch == bWobble) { constexpr float speed[5] = { 0.125f, 0.25f, 0.3333333f, 0.5f, 0.75f }; e.lfo = speed[(x.o + (b & 1) * 2) % 5]; }
                if (q.genre == gAmbient && b % 2) continue;
                if (q.genre == gAmbient) e.len = 31;
                e.cut = 240 + 560 * (0.5f - 0.5f * std::cos ((float) (n % 256) / 256 * 6.2831853f)) * std::min (1.0f, age / 8.0f + 0.2f); if (q.patch == bReese) e.cut = 260 + e.cut * 0.8f; if (q.patch == bWobble) e.cut = 180; if (q.genre == gHard) e.cut *= 1.6f; out.add (e);
            }
            else if (r.id == Isla)
            {
                const float open = std::clamp (0.25f + age / 24.0f, 0.25f, 0.8f) * (0.75f + 0.25f * std::sin ((float) (n % 384) / 384 * 6.2831853f)) * G.open;
                auto chord = [&] (const int* nt, int cnt, float len, float op, bool stab, float bend) { for (int i = 0; i < cnt; ++i) { auto e = ev (Isla, nt[i], stab ? 0.8f : 0.6f, len); e.first = i == 0; e.stab = stab; e.cut = 300 * std::exp2 (op * 3.6f); e.bend = bend; out.add (e); } };
                if (crazy) { if (s % 3 == 0 && g.chance (0.6f)) { const int m = g.i (48, 66), nt[4] = { m, m + 1, m + 6, m + g.i (8, 14) }; chord (nt, 4, g.in (1, 5), 0.8f, true, g.in (-5, 5)); } continue; }
                int nt[5], cnt = 0;
                if (r.nTones > 2) for (int i = 0; i < r.nTones; ++i) nt[cnt++] = base + 24 + r.tones[i];
                else for (int x : { 0, 2, 4, 6, 8 }) if (x < 8 || q.nine) nt[cnt++] = base + 24 + kMinor[(c + x) % 7] + 12 * ((c + x) / 7) - (c > 3 ? 12 : 0);
                if (sulk) { const int one = base + 24 + chordRoot; if (s == 0 && b % 2 == 0) chord (&one, 1, 30, 0.25f, false, 0); continue; }
                if (q.style == stHeld) { if (s == 0 && (b % 2 == 0 || age == 0)) chord (nt, cnt, b % 2 ? 16.0f : 32.0f, open, false, 0); }
                else if (q.cell[s].on) chord (nt, cnt, q.cell[s].len, open, true, 0);
            }
            else
            {
                const float wob = 0.5f - 0.5f * std::cos (((float) (n % 256) / 256 + q.phase) * 6.2831853f);
                auto note303 = [&] (int nt, float len, float cut, float reso, bool acc, bool sl, bool sq) { auto e = ev (Shug, nt, acc ? 0.95f : 0.68f, len); e.accent = acc; e.slide = sl; e.square = sq; e.cut = cut; e.reso = reso; out.add (e); };
                if (crazy) { note303 (base + 12 + g.i (-5, 31), 0.8f, g.in (200, 5200), 0.98f, g.chance (0.5f), g.chance (0.5f), true); continue; }
                if (sulk) { if (s % 2 == 0) note303 (base + 12, 0.5f, 260, 0.5f, false, false, false); continue; }
                const auto& x = q.cell[s]; if (! x.on) continue;
                const int lift = q.moves ? chordRoot : 0, top = base + 12 + lift + pitch (x.d) + 12 * x.o;
                if (q.patch == lPluck)
                {
                    auto e = ev (Shug, top + (q.genre == gHouse || q.genre == gTripHop ? 12 : 0), x.a ? 0.85f : 0.62f, x.len); e.patch = lPluck; e.square = q.square; e.accent = false; e.decay = q.genre == gAmbient ? 2.5f : 9.0f; e.reso = 0.22f; e.cut = (q.genre == gTripHop ? 320 : 480) * std::exp2 (wob * 1.8f + std::clamp (age / 16.0f, 0.0f, 1.0f) * 0.7f);
                    if (q.roll > 0 && g.chance (q.roll)) { for (int i = 0; i < 3; ++i) { auto z = e; z.off += (float) i / 3; z.len = 0.25f; z.note = (uint8_t) std::min (127, z.note + i * 5); out.add (z); } } else out.add (e);
                }
                else { note303 (top, x.len, 180 * std::exp2 (std::clamp (age / 16.0f, 0.1f, 1.0f) * 1.2f + wob * 3), (q.genre == gHard ? 0.82f : 0.72f) + wob * 0.2f, x.a, x.s, q.square); }
            }
        }
        if (singer >= 0)
        {   // one word at a time, usually on a beat, and often the same one again
            const bool own = singer >= kPeople; const int who = own ? guest[singer - kPeople].who : -1; const int act = own ? guest[singer - kPeople].act : p[singer].act;
            if (act == aSing && who < kGuestCast && (s % 4 == 0 || s == 6 || s == 14) && g.chance (s % 8 == 0 ? 0.3f : 0.1f))
            {
                if (g.chance (0.35f)) word = own ? pickWord (who) : g.i (0, kWords - 1);
                auto e = ev (Mic, word, 0.8f, 3); e.patch = (int8_t) (own ? kGuest[who].voice : singer == Morag || singer == Isla ? 2 : 0); e.bend = own ? (float) kGuest[who].pitch : singer == Eck ? -4.0f : singer == Isla ? 1.0f : 0.0f; const int m = g.chance (genre == gJungle || genre == gHard ? 0.3f : 0.1f) ? 3 : 1;
                for (int i = 0; i < m; ++i) { auto z = e; z.off += (float) i; z.len = m > 1 ? 1.0f : 3.0f; out.add (z); }
                if (own) { speak (guest[singer - kPeople], sSing, 10); guest[singer - kPeople].sayPick = word; } else { speak (p[singer], sSing, 10); p[singer].sayPick = word; }
            }
        }
    }
    float temperNow = 0.45f; bool moved = false; int keyKnob = 9, genreKnob = 0;
};
} // namespace dance
