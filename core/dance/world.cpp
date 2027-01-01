// Ties the Dance house to the player, and describes it: its people, its controls and the help.
#include "../player.h"
#include "synth.h"

namespace mp
{
int gLadderQuality = 1;
const Info& danceInfo()
{
    static const Info i {
        "dance", "Dance", "Morag, Eck, Isla and Shug make techno and nine other genres.", "Night", "They're asleep. Press Play first.",
        { "Morag", "Eck", "Isla", "Shug" }, { "Hex drums", "Bass synth", "Synth pads", "Acid box" }, "Mic", "The kitchen mic. Each word has its own note, from C3 up.",
        { "Pads", "Acid", "Drums", "TV lounge", "Kitchen", "Bass" }, { "Room and echoes", "Morag drums", "Eck bass", "Isla pads", "Shug acid", "Kitchen mic" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 45, "bars", "How long someone plays before they get bored and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 50, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the telly." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 45, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "evolve", "Evolve", kKnob, inRules, 0, 100, 50, "Stuck|Slow|Steady|Restless", "How quickly the patterns change while someone keeps playing." },
            { "busy", "Busyness", kKnob, inRules, 0, 100, 55, "Sparse|Light|Full|Packed", "How full the patterns are when they think of a new one." },
            { "swing", "Swing", kKnob, inRules, 0, 100, 10, "%", "Delays every second sixteenth. The MIDI swings too." },
            { "drift", "Genre drift", kKnob, inRules, 0, 100, 50, "Loyal|Slow|Restless|Fickle", "How soon someone gets bored of the genre and talks the others into another. At 0 they stick to the one you set." },
            { "guests", "Guests", kKnob, inRules, 0, 100, 50, "guests", "How many people come to the front door. At 0 nobody does. A few of them end up asleep on the sofa. The pizza comes whether anyone's visiting or not." },
            { "lev4", "Mic", kKnob, inRules, 0, 100, 72, "db40", "Level of the kitchen mic." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "genre", "Starting genre", kPick, inTop, 0, 9, 0, "Techno|House|Trance|Hard Dance|Drum and Bass|Jungle|Dubstep|Ambient|Trip Hop|IDM", "The genre the night starts in. Changing it moves everyone over at the next four bars. After that they get bored and change by themselves: see Genre drift." },
            { "key", "Key", kPick, inTop, 0, 11, 9, "C minor|C# minor|D minor|D# minor|E minor|F minor|F# minor|G minor|G# minor|A minor|A# minor|B minor", "The key the house starts in. If two people take up a note you suggest, the house moves there by itself." },
            { "speed", "Genre speed", kFlag, inTop, 0, 1, 1, "", "On: each genre runs near its own tempo. Beside a DAW that's two thirds, four thirds, half or double its tempo, which still meets the bar line every four bars. Off: everything stays at the tempo it's given." },
            { "bpm", "Tempo", kTempo, inTop, 70, 180, 132, "", "Tempo for Play when Genre speed is off. The DAW's tempo takes over when it gives one." },
            { "house", "Kind of house", kPick, inHidden, 0, 3, 0, "Shared flat, Friday|Warehouse, 4 am|Sunday, curtains shut|Nobody is speaking", "" },
            { "lev0", "Morag level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Eck level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Isla level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Shug level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Morag mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Eck mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Isla mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Shug mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute4", "Mic mute", kFlag, inHidden, 0, 1, 0, "", "" },
        },
        {
            { "New idea", dance::qIdea, 24, "Play something else." }, { "Busier", dance::qBusy, 26, "More notes, for a while." }, { "Calmer", dance::qCalm, 28, "Fewer notes, for a while." }, { "Take five", dance::qBreak, 29, "Go and have a break." },
            { "Back to it", dance::qBack, 31, "Come back from the kitchen, the telly or a visit." }, { "Stir", dance::qStir, 33, "Start an argument. This always works." }, { "Peace", dance::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Drop", dance::qDrop, 36, "Drums and bass stop, then come back in on the next phrase." },
            { "Lights", dance::qLights, 25, "The mirror ball in the kitchen. The people switch it on and off too. You can also click the ball." }
        },
        { { "Techno", "Techno" }, { "House", "House" }, { "Trance", "Trance" }, { "Hard Dance", "Hard" }, { "Drum and Bass", "D&B" }, { "Jungle", "Jungle" }, { "Dubstep", "Dubstep" }, { "Ambient", "Ambient" }, { "Trip Hop", "Trip Hop" }, { "IDM", "IDM" } }, dance::qGenre,
        "Someone has to agree to it first, then the rest come round.",
        "Suggest notes. One note asks for a key. A few in a row suggest the notes to use.",
        { { "Shared flat, Friday", "obey=55,span=45,social=50,temper=45,evolve=50,busy=55,swing=10,drift=50,guests=50,key=9,genre=0,bpm=132" }, { "Warehouse, 4 am", "obey=40,span=80,social=30,temper=30,evolve=70,busy=85,swing=0,drift=40,guests=100,key=4,genre=3,bpm=150" },
          { "Sunday, curtains shut", "obey=70,span=70,social=40,temper=8,evolve=35,busy=30,swing=24,drift=35,guests=20,key=5,genre=8,bpm=90" }, { "Nobody is speaking", "obey=20,span=20,social=90,temper=100,evolve=60,busy=60,swing=8,drift=60,guests=60,key=7,genre=4,bpm=160" } },
        "Four kinds of house. Choosing one sets the genre, the key and all the house rules." };
    return i;
}

namespace
{
enum S { obey, span_, social, temper, evolve, busy, swing_, drift, guests, lev4, outp, genre_, key_, speed, bpm_, house_, lev0, mute0 = lev0 + 4 };
struct DanceTie
{
    using House = dance::House; using Band = dance::Band; using Memory = dance::Memory; using Log = dance::Log; using Event = dance::Event; using Events = dance::Events; using Request = dance::Request; using Rules = dance::Rules; static constexpr int kAsks = dance::kAsks;
    static Rules rules (const Player& p, double bpm)
    {
        Rules r; r.obey = p.get (obey); r.span = p.get (span_); r.social = p.get (social); r.temper = p.get (temper); r.evolve = p.get (evolve); r.busy = p.get (busy); r.swing = p.get (swing_); r.drift = p.get (drift); r.guests = p.get (guests);
        r.key = p.pick (key_); r.house = p.pick (house_); r.genre = p.pick (genre_); r.bpm = p.get (speed) > 0.5f ? bpm : 0; return r;
    }
    static int choice (const Player& p) { return p.pick (genre_) * 12 + p.pick (key_); }
    static double at (const House& h) { return (double) h.tick / 12; } static int next (const House& h) { return h.asked + 1; } static double rate (const House& h) { return 12.0 / h.dur; }
    static double when (const Event& e) { return e.at; } static float length (const Event& e) { return e.len * e.scale; }
    static int note (const Event& e) { return e.who == dance::Mic ? 60 + e.note : e.note; }   // each word has a note of its own, from C3 up
    static double tempo (const House& h, const Player& p, double bpm, bool own) { return own && p.get (speed) > 0.5f ? h.tempo() : bpm; }   // with no DAW to fit in with, each genre has its real tempo
    static int kindOf (int n, uint8_t& data) { if (n >= 12 && n < 12 + dance::kGenres) { data = (uint8_t) (n - 12); return dance::qGenre; } return -2; }
    static void prepare (Band& b, const Player&, double rate) { b.prepare (rate); }
    static void dress (Band& b, const Player& p, const House& h) { for (int i = 0; i < 4; ++i) b.level[i] = p.get (mute0 + i) > 0.5f ? 0.0f : std::pow (p.get (lev0 + i) / 72, 2.0f); b.level[4] = p.get (mute0 + 4) > 0.5f ? 0.0f : std::pow (p.get (lev4) / 72, 2.0f); b.out = std::pow (p.get (outp) / 75, 1.5f); b.space = dance::kGenre[h.genre].space; b.punch = dance::kGenre[h.genre].punch; }
    static void on (Band& b, const Event& e, float perStep) { b.on (e, perStep * e.scale); } static void elsewhere (Band& b, const Event& e) { b.duckOnly (e); }
    static void pack (Writer& w, const Memory& m)
    {
        for (int i = 0; i < 4; ++i) { w.i8 (m.hasTune[i]); const auto& q = m.tune[i]; for (auto& r : q.drum) for (float v : r) w.f32 (v); for (auto& c : q.cell) { for (int v : { (int) c.on, (int) c.d, (int) c.o, (int) c.a, (int) c.s }) w.i8 (v); w.f32 (c.v); w.f32 (c.len); } for (int v : { q.style, q.tone, (int) q.moves, (int) q.nine, (int) q.square, q.genre, q.patch, q.order }) w.i8 (v); w.f32 (q.phase); w.f32 (q.roll); }
        for (float v : m.fond) w.f32 (v);
    }
    static void unpack (Reader& r, Memory& m)
    {
        for (int i = 0; i < 4; ++i) { m.hasTune[i] = r.i8() != 0; auto& q = m.tune[i]; for (auto& d : q.drum) for (float& v : d) v = r.f32 (0, 1); for (auto& c : q.cell) { c.on = (int8_t) r.in8 (0, 1); c.d = (int8_t) r.in8 (0, 13); c.o = (int8_t) r.in8 (0, 4); c.a = (int8_t) r.in8 (0, 1); c.s = (int8_t) r.in8 (0, 1); c.v = r.f32 (0, 1); c.len = r.f32 (0.05f, 32); } q.style = r.in8 (0, dance::stPulse); q.tone = r.in8 (0, 11); q.moves = r.i8() != 0; q.nine = r.i8() != 0; q.square = r.i8() != 0; q.genre = r.in8 (0, dance::kGenres - 1); q.patch = r.in8 (0, 3); q.order = r.in8 (0, 23); q.phase = r.f32 (0, 1); q.roll = r.f32 (0, 0.5f); }
        for (float& v : m.fond) v = r.f32 (-1, 1);
    }
};
}
std::unique_ptr<Player> dancePlayer() { return std::make_unique<PlayerOf<DanceTie>> (danceInfo()); }
} // namespace mp
