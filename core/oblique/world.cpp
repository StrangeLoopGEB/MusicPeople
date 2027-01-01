// Ties the Oblique house to the player, and describes it: its people, its controls and the help.
#include "../player.h"
#include "synth.h"

namespace mp
{
const Info& obliqueInfo()
{
    static const Info i {
        "oblique", "Oblique", "Hilda, Aidan, Nell and Wilf make slow, drifting music from loops, cards and a cat.", "Day", "They're all looking at the sea. Press Play first.",
        { "Hilda", "Aidan", "Nell", "Wilf" }, { "Felt piano", "Tape voices", "Glass and bells", "Drones" }, "Shore", "The sea outside and the cat's own noises. It isn't sent as MIDI.",
        { "Hilda: piano", "Aidan: tapes", "Nell: bells", "Sea room", "Kitchen", "Wilf: drones" }, { "Room and tape loop", "Hilda piano", "Aidan voices", "Nell bells", "Wilf drones", "Shore and cat" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 45, "bars", "How long someone stays at their instrument before they wander off. Their loop carries on without them for a while." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the sea. After a good visit, a piece of the visitor's tape is spliced into the host's." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "evolve", "Drift", kKnob, inRules, 0, 100, 40, "Still|Slow|Steady|Restless", "How quickly the harmony moves and the loops change." },
            { "fuller", "Fullness", kKnob, inRules, 0, 100, 45, "Bare|Sparse|Gentle|Busy", "How many loops each of them runs, and how often each comes round." },
            { "cards", "Cards", kKnob, inRules, 0, 100, 50, "0:Never|Rarely|Sometimes|Often|Constantly", "How often someone goes to the sea room to turn over a card, and changes what they're playing because of it." },
            { "wear", "Tape wear", kKnob, inRules, 0, 100, 30, "0:New|Good|Used|Tired|Falling apart", "How steady the tape machines are. Worn ones waver, lose their top and drop out." },
            { "loop", "Long tape", kKnob, inRules, 0, 100, 50, "0:Off|A little|Some|A lot|Endless", "Two machines share one long loop of tape, so what's played comes back several seconds later, and again after that." },
            { "space", "Space", kKnob, inRules, 0, 100, 50, "Cottage|Barn|Chapel|Cavern", "How large the room sounds, and how long it rings." },
            { "lev4", "Shore", kKnob, inRules, 0, 100, 60, "db40", "Level of the sea outside, and of the cat's own noises." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "mode", "Scale", kPick, inTop, 0, 6, 0, "Let it drift|Lydian|Major|Mixolydian|Dorian|Minor|Phrygian", "The scale they share. Let it drift changes it now and then, like weather." },
            { "key", "Key", kPick, inTop, 0, 11, 2, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B", "The note everything rests on. If two people take up a note you suggest, the house moves there by itself." },
            { "cat", "Cat", kPick, inTop, 0, 2, 1, "Dinah: good cat|Dinah: himself|Dinah: a menace", "Dinah the cat likes warm synthesizers. A good cat sits on top of them without touching anything. Himself sits on the keys, and what he plays goes out as MIDI too. A menace hardly ever gets down. They all go out for fish." },
            { "bpm", "Tempo", kTempo, inTop, 40, 120, 66, "", "Tempo for Play. The DAW's tempo takes over when it gives one." },
            { "house", "Kind of day", kPick, inHidden, 0, 3, 0, "Low tide, nobody about|Fog until teatime|Three in the morning|Nobody is speaking", "" },
            { "lev0", "Hilda level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Aidan level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Nell level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Wilf level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Hilda mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Aidan mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Nell mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Wilf mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute4", "Shore mute", kFlag, inHidden, 0, 1, 0, "", "" },
        },
        {
            { "New loop", oblique::qLoop, 24, "Wipe the tape and start another loop." }, { "Fuller", oblique::qFuller, 26, "More loops, coming round sooner, for a while." }, { "Sparser", oblique::qSparser, 28, "Fewer loops, further apart, for a while." }, { "Take five", oblique::qBreak, 29, "Go and look at the sea. The loop carries on by itself until it fades." },
            { "Back to it", oblique::qBack, 31, "Come back from the kitchen, the sea room or a visit." }, { "Stir", oblique::qStir, 33, "Start an argument. This always works." }, { "Peace", oblique::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Card", oblique::qCard, 36, "Go and turn over a card. The first one to say yes goes." },
            { "Deal", oblique::qDeal, 27, "Turn over a card yourself. Then click someone in the house to give it to them, or choose them above and press Deal again. They always take it. Press Deal with Everyone chosen for a different card." },
            { "Dinah", oblique::qCat, 25, "Gives the cat a nudge. Nobody can say what he'll do. You can also click him." }
        },
        {}, -1, "", "Suggest notes. One note asks for a key. A few in a row suggest the notes to use.",
        { { "Low tide, nobody about", "obey=55,span=45,social=40,temper=25,evolve=40,fuller=45,cards=50,wear=30,loop=50,space=50,mode=0,key=2,bpm=66" }, { "Fog until teatime", "obey=60,span=75,social=25,temper=8,evolve=18,fuller=22,cards=30,wear=22,loop=70,space=85,mode=1,key=5,bpm=54" },
          { "Three in the morning", "obey=50,span=60,social=30,temper=15,evolve=30,fuller=35,cards=45,wear=68,loop=65,space=60,mode=4,key=9,bpm=60" }, { "Nobody is speaking", "obey=20,span=20,social=90,temper=100,evolve=60,fuller=55,cards=80,wear=45,loop=45,space=45,mode=5,key=7,bpm=72" } },
        "Four kinds of day. Choosing one sets the scale, the key, the tempo for Play and all the house rules." };
    return i;
}

namespace
{
enum S { obey, span_, social, temper, evolve, fuller, cards, wear, loop_, space, lev4, outp, mode_, key_, cat_, bpm_, house_, lev0, mute0 = lev0 + 4 };
struct ObliqueTie
{
    using House = oblique::House; using Band = oblique::Band; using Memory = oblique::Memory; using Log = oblique::Log; using Event = oblique::Event; using Events = oblique::Events; using Request = oblique::Request; using Rules = oblique::Rules; static constexpr int kAsks = oblique::kAsks;
    static Rules rules (const Player& p, double) { Rules r; r.obey = p.get (obey); r.span = p.get (span_); r.social = p.get (social); r.temper = p.get (temper); r.evolve = p.get (evolve); r.fuller = p.get (fuller); r.cards = p.get (cards); r.key = p.pick (key_); r.mode = p.pick (mode_); r.cat = p.pick (cat_); return r; }
    static int choice (const Player& p) { return p.pick (mode_) * 12 + p.pick (key_); }
    static double at (const House& h) { return h.n; } static int next (const House& h) { return h.n; } static double rate (const House&) { return 1; }
    static double when (const Event& e) { return e.step + (double) e.off; } static float length (const Event& e) { return e.len; } static int note (const Event& e) { return e.note; }
    static double tempo (const House&, const Player&, double bpm, bool) { return bpm; } static int kindOf (int, uint8_t&) { return -2; }
    static void prepare (Band& b, const Player&, double rate) { b.prepare (rate); }
    static void dress (Band& b, const Player& p, const House& h)
    {
        for (int i = 0; i < 4; ++i) b.level[i] = p.get (mute0 + i) > 0.5f ? 0.0f : std::pow (p.get (lev0 + i) / 72, 2.0f); b.level[4] = p.get (mute0 + 4) > 0.5f ? 0.0f : std::pow (p.get (lev4) / 72, 2.0f);
        b.out = std::pow (p.get (outp) / 75, 1.5f); b.wear = p.get (wear) / 100; b.loop = p.get (loop_) / 100; b.room = p.get (space) / 100; b.up = h.inSpace() ? 1.0f : 0.0f; b.open = h.bar() < h.open ? 1.0f : 0.0f;
    }
    static void on (Band& b, const Event& e, float perStep) { b.on (e, perStep); } static void elsewhere (Band&, const Event&) {}
    static void pack (Writer& w, const Memory& m)
    {
        for (int i = 0; i < 4; ++i) { w.i8 (m.hasLoop[i]); w.f32 (m.warm[i]); const auto& l = m.loop[i]; w.i8 (l.n); w.i8 (l.patch); w.f32 (l.bright); for (auto& s : l.s) { w.i8 (s.n); w.i32 (s.period); w.i32 (s.phase); for (auto& t : s.t) { w.i32 (t.at); w.i8 (t.deg); w.f32 (t.off); w.f32 (t.v); w.f32 (t.len); } } }
    }
    static void unpack (Reader& r, Memory& m)
    {
        for (int i = 0; i < 4; ++i) { m.hasLoop[i] = r.i8() != 0; m.warm[i] = r.f32 (0, 1); auto& l = m.loop[i]; l.n = (int8_t) r.in8 (0, oblique::Loop::kStrands); m.hasLoop[i] &= l.n > 0; l.patch = (int8_t) r.in8 (0, 2); l.bright = r.f32 (0, 1); for (auto& s : l.s) { s.n = (int8_t) r.in8 (0, oblique::Strand::kTones); s.period = (int16_t) r.in32 (11, 400); s.phase = (int16_t) (r.in32 (0, 399) % s.period); for (auto& t : s.t) { t.at = (int16_t) r.in32 (0, 399); t.deg = (int8_t) r.in8 (-3, 28); t.off = r.f32 (0, 0.99f); t.v = r.f32 (0, 1); t.len = r.f32 (0.2f, 300); } } for (int j = 0; j < l.n; ++j) l.s[j].n = std::max<int8_t> (1, l.s[j].n); }
    }
};
}
std::unique_ptr<Player> obliquePlayer() { return std::make_unique<PlayerOf<ObliqueTie>> (obliqueInfo()); }
} // namespace mp
