// Ties the Vega IX house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& vegaInfo()
{
    static const Info i {
        "vega", "Vega IX", "Mrs Pym, Skip, Zib and Dial make the soundtrack of a 1950s science fiction film, out of nothing but circuits. There's a tiger.", "Night", "All systems are off. Press Play first.",
        { "Mrs Pym", "Skip", "Zib", "Dial" }, { "Swoops", "Clangs", "Blips", "Generators" }, nullptr, "",
        { "Mrs Pym: swoops", "Skip: clangs", "Zib: blips", "Lounge", "Kitchen", "Dial: generators" }, { "Room and tape echo", "Mrs Pym swoops", "Skip clangs", "Zib blips", "Dial generators", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the Lounge." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows, which are bad for the circuits." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 40, "Trailer|Short reel|Feature|Double bill", "How long each scene lasts before everything surges and it changes to another." },
            { "fire", "Voltage", kKnob, inRules, 0, 100, 45, "Standby|Humming|Hot|Critical", "How much goes on at once, and how hard the generators are driven." },
            { "orn", "Drift", kKnob, inRules, 0, 100, 50, "0:Steady|A little|Unsettled|Adrift|Lost in space", "How far the pitches wander, and how much they waver." },
            { "buzz", "Tape echo", kKnob, inRules, 0, 100, 55, "0:Off|A little|Some|A lot|Endless", "Two heads on a loop of tape. What goes round comes back duller, and not quite steady." },
            { "space", "Space", kKnob, inRules, 0, 100, 60, "Capsule|Cabin|Cavern|Outer space", "How large everything sounds, and how long it rings." },
            { "noises", "House noise", kKnob, inRules, 0, 100, 60, "db40", "Level of the tiger, the pot, the broom, the scanners and the talk. None of it is sent as MIDI." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Scene", kPick, inTop, 0, vega::kScenes, 0, "They choose|Landfall|Empty desert|The machines below|Something outside|Two moons|Specimens|Red alert", "What's happening on the screen. Each scene has its own pitches, and its own idea of how busy everybody should be." },
            { "beat", "Circuits", kPick, inTop, 0, 3, 0, "They choose|Stable|Unstable|About to blow", "How the circuits behave: clean and well mannered, or driven until they shriek and die." },
            { "form", "Story", kPick, inTop, 0, 1, 0, "Scene after scene|Stay in this one", "Scene after scene moves on by itself. Stay in this one builds up and settles, but only changes when you ask." },
            { "key", "Home", kPick, inTop, 0, 11, 2, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B", "The pitch everything is measured from. None of the others are on a piano." },
            { "pet", "Tiger", kPick, inTop, 0, 2, 1, "Devoted|Himself|On the prowl", "He's always happiest with Mrs Pym, and follows her about. On the prowl, he gets round the rest of the house more." },
            { "bpm", "Tempo", kTempo, inTop, 40, 160, 84, "", "How fast time goes with Play. There's no beat as such. The DAW's tempo takes over when it gives one." },
            { "house", "Kind of night", kPick, inHidden, 0, 3, 0, "First landing|Long watch|The laboratory|Total meltdown", "" },
            { "lev0", "Mrs Pym level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Skip level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Zib level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Dial level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Mrs Pym mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Skip mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Zib mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Dial mute", kFlag, inMutes, 0, 1, 0, "", "" },
            { "guests", "Visitors", kKnob, inRules, 0, 100, 60, "guests", "How many of the rocket's crew may drop in. They mix cocktails, take readings, keep an eye on the tiger and go for the broom when it's needed." },
        },
        {
            { "New scene", acoustic::qNew, 24, "Surge, stop, and start another scene. It takes two of them to agree." }, { "Busier", acoustic::qLively, 26, "Do more, and get to the end of the scene sooner." }, { "Calmer", acoustic::qCalm, 28, "Ease off for a while." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to keep the circuits running, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the Lounge or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Overload", acoustic::qSolo, 36, "Turn everything up. The first one to say yes takes over for eight bars." },
            { "The pot", acoustic::qPot, 27, "Lets it have a go at getting out. You can also click the pot." }, { "Tiger", acoustic::qPet, 25, "Pulls his tail. You can also click him." }
        },
        {}, -1, "", "Suggest notes. One note asks for a new home pitch. A few in a row are played back by whoever you ask.",
        { { "First landing", "obey=55,span=60,social=40,temper=25,patience=40,fire=45,orn=50,buzz=55,space=60,guests=60,piece=0,beat=0,form=0,key=2,bpm=84" }, { "Long watch", "obey=45,span=80,social=25,temper=10,patience=80,fire=18,orn=40,buzz=65,space=80,guests=20,piece=2,beat=1,form=0,key=9,bpm=66" }, { "The laboratory", "obey=60,span=55,social=55,temper=25,patience=45,fire=55,orn=35,buzz=45,space=35,guests=70,piece=6,beat=2,form=0,key=4,bpm=104" }, { "Total meltdown", "obey=20,span=30,social=85,temper=90,patience=15,fire=95,orn=90,buzz=70,space=70,guests=100,piece=7,beat=3,form=0,key=1,bpm=120" } },
        "Four kinds of night. Choosing one sets the scene, the home pitch, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> vegaPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<vega::House>>> (vegaInfo()); }
} // namespace mp
