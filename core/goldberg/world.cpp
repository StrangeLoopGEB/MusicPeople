// Ties the Goldberg house to the player, and describes it: its people, its controls and the help.
#include "../player.h"
#include "synth.h"

namespace mp
{
const Info& goldbergInfo()
{
    static const Info i {
        "goldberg", "Goldberg", "Lotte, Anton, Greta and Otto play canons by Bach and others, in about 1700.", "Evening", "They're still at supper. Press Play first.",
        { "Lotte", "Anton", "Greta", "Otto" }, { "First violin", "Second violin", "Viola", "Cello" }, nullptr, "",
        { "Lotte: violin", "Anton: violin", "Greta: viola", "Coffee room", "Kitchen", "Otto: cello" }, { "Room", "Lotte violin", "Anton violin", "Greta viola", "Otto cello", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 45, "bars", "How long someone plays before they get bored and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 50, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the coffee room." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 45, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "evolve", "Restless", kKnob, inRules, 0, 100, 50, "Patient|Settled|Curious|Fidgety", "How soon they turn the page to another canon, and how often each changes their bowing." },
            { "orn", "Ornament", kKnob, inRules, 0, 100, 35, "0:As written|Sparing|Tasteful|Florid|Rococo", "How many trills and mordents they add. At 0 you hear only what was written." },
            { "lean", "Unequal", kKnob, inRules, 0, 100, 0, "0:Even|Slightly|Lilting|French|Very French", "The French habit (notes inegales) of leaning on the first of each pair of sixteenths. It's swing, 1700s style. The MIDI leans too." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "low", "A = 415", kFlag, inRules, 0, 1, 0, "", "Baroque pitch: tuned a semitone low, as is usual for this music now. The MIDI doesn't change, so leave it off to play along with other instruments." },
            { "pace", "Pace", kPick, inRules, 0, 2, 1, "Half speed|As written|Double speed", "How the written notes fit the tempo. Half speed suits a fast project." },
            { "room", "Room", kPick, inRules, 0, 2, 1, "Parlour|Chamber|Church", "Where they're heard: a small parlour, a panelled chamber or a stone church." },
            { "dog", "Dog", kPick, inRules, 0, 2, 1, "Wurst: good dog|Wurst: himself|Wurst: a menace", "Wurst the dachshund. A good dog just potters about and sleeps, and makes no sound. Himself howls along, steals things and has a go on the harpsichord. A menace does it all the time. Neither of those two should be left alone with a sausage." },
            { "music", "Music", kPick, inTop, 0, 6, 0, "Goldberg ground|Goldberg Variations|The Musical Offering|Pachelbel's Canon|Fidelio quartet|More canons|Anything", "What's on the stands. They finish the phrase, close, and turn to the new music." },
            { "canon", "Piece", kPick, inTop, 0, 14, 0, "Their choice|Number 1|Number 2|Number 3|Number 4|Number 5|Number 6|Number 7|Number 8|Number 9|Number 10|Number 11|Number 12|Number 13|Number 14", "Which piece they play. Their choice lets them decide. A piece you pick comes in at the end of the phrase." },
            { "key", "Key", kPick, inTop, 0, 24, 24, "C major|C# major|D major|Eb major|E major|F major|F# major|G major|G# major|A major|Bb major|B major|C minor|C# minor|D minor|Eb minor|E minor|F minor|F# minor|G minor|G# minor|A minor|Bb minor|B minor|As written", "The key they start in. As written leaves each piece in its own key. If two people take up a note you suggest, they all move there. Pieces in the minor stay minor. Asking for the minor flattens the third and sixth of a major piece, which nobody wrote." },
            { "bpm", "Tempo", kTempo, inTop, 40, 160, 76, "", "Tempo for Play. The DAW's tempo takes over when it gives one." },
            { "house", "Kind of evening", kPick, inHidden, 0, 3, 0, "Leipzig, after supper|Coffee house, Friday|Candles burning low|Nobody is speaking", "" },
            { "lev0", "Lotte level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Anton level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Greta level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Otto level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Lotte mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Anton mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Greta mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Otto mute", kFlag, inMutes, 0, 1, 0, "", "" },
        },
        {
            { "Another", goldberg::qNew, 24, "Turn to another canon. Two of them have to agree, and they'll try to talk the others round." }, { "Ornate", goldberg::qOrnate, 26, "More trills and mordents, for a while." }, { "Plain", goldberg::qPlain, 28, "Just the notes, for a while." }, { "Take five", goldberg::qBreak, 29, "Go and have a break." },
            { "Back to it", goldberg::qBack, 31, "Come back from the kitchen, the coffee room or a visit." }, { "Stir", goldberg::qStir, 33, "Start an argument. This always works." }, { "Peace", goldberg::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Da capo", goldberg::qTop, 36, "Start this canon again, coming in one after another. Two of them have to agree." },
            { "Cembalo", goldberg::qKeys, 25, "Go and play your part on the harpsichord. There's only one stool." }, { "Wurst", goldberg::qDog, 27, "Sets the dog off. Nobody can say what he'll do. You can also click him." }
        },
        {}, -1, "", "Suggest a key. Follow it quickly with the note three semitones up and you're asking for the minor. Two of them have to agree.",
        { { "Leipzig, after supper", "obey=55,span=45,social=50,temper=45,evolve=50,orn=35,lean=0,key=24,bpm=76,room=1" }, { "Coffee house, Friday", "obey=40,span=60,social=70,temper=30,evolve=75,orn=65,lean=25,key=2,bpm=96,room=0" },
          { "Candles burning low", "obey=70,span=70,social=35,temper=10,evolve=25,orn=15,lean=0,key=19,bpm=56,room=2" }, { "Nobody is speaking", "obey=20,span=20,social=90,temper=100,evolve=60,orn=40,lean=0,key=9,bpm=84,room=1" } },
        "Four kinds of evening. Choosing one sets the key, the room, the tempo for Play and all the house rules." };
    return i;
}

std::vector<std::string> goldbergPieces (int music)
{
    const auto& w = goldberg::kSet[std::clamp (music, 0, goldberg::kSets - 1)]; auto name = [] (const goldberg::Canon& c) { return std::string (c.label) + ": " + c.title; };
    if (w.count == 1) return { name (goldberg::kCanon[w.first]) }; std::vector<std::string> v { "Their choice" }; if (music != goldberg::mAnything) for (int i = 0; i < w.count; ++i) v.push_back (name (goldberg::kCanon[w.first + i])); return v;
}

namespace
{
enum S { obey, span_, social, temper, evolve, orn, lean, outp, low, pace, room, dog, music, canon, key_, bpm_, house_, lev0, mute0 = lev0 + 4 };
std::shared_ptr<const goldberg::Bank> gBank;
struct GoldbergTie
{
    using House = goldberg::House; using Band = goldberg::Band; using Memory = goldberg::Memory; using Log = goldberg::Log; using Event = goldberg::Event; using Events = goldberg::Events; using Request = goldberg::Request; using Rules = goldberg::Rules; static constexpr int kAsks = goldberg::kAsks;
    static Rules rules (const Player& p, double)
    {
        Rules r; r.obey = p.get (obey); r.span = p.get (span_); r.social = p.get (social); r.temper = p.get (temper); r.evolve = p.get (evolve); r.orn = p.get (orn); r.swing = p.get (lean); r.key = p.pick (key_); r.house = p.pick (house_); r.canon = p.pick (canon); r.pace = p.pick (pace); r.music = p.pick (music); r.dog = p.pick (dog); return r;
    }
    static int choice (const Player& p) { return (p.pick (music) * 32 + p.pick (canon)) * 32 + p.pick (key_); }
    static double at (const House& h) { return h.n; } static int next (const House& h) { return h.n; } static double rate (const House&) { return 1; }
    static double when (const Event& e) { return e.step + (double) e.off; } static float length (const Event& e) { return e.len; } static int note (const Event& e) { return e.note; }
    static double tempo (const House&, const Player&, double bpm, bool) { return bpm; } static int kindOf (int, uint8_t&) { return -2; }
    static void prepare (Band& b, const Player& p, double rate) { b.room = p.pick (room); b.prepare (rate, gBank); }
    static void dress (Band& b, const Player& p, const House&) { for (int i = 0; i < 4; ++i) b.level[i] = p.get (mute0 + i) > 0.5f ? 0.0f : std::pow (p.get (lev0 + i) / 72, 2.0f); b.out = std::pow (p.get (outp) / 75, 1.5f); b.room = p.pick (room); b.low = p.get (low) > 0.5f; }
    static void on (Band& b, const Event& e, float perStep) { b.on (e, perStep); } static void elsewhere (Band&, const Event&) {}
    static void pack (Writer& w, const Memory& m) { for (int v : m.fav) w.i32 (v); } static void unpack (Reader& r, Memory& m) { for (int& v : m.fav) v = r.in32 (-1, goldberg::kCanons - 1); }
};
}
std::unique_ptr<Player> goldbergPlayer (const Recordings& r) { if (! gBank) gBank = goldberg::Bank::open (r.violin, r.violinBytes, r.viola, r.violaBytes, r.cello, r.celloBytes, r.keys, r.keysBytes); return std::make_unique<PlayerOf<GoldbergTie>> (goldbergInfo()); }
} // namespace mp
