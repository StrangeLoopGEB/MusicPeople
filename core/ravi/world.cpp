// Ties the Ravi house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& raviInfo()
{
    static const Info i {
        "ravi", "Ravi", "Kiran, Arjun, Meena and Dev play Indian classical music. A monkey helps.", "Evening", "They're still tuning up. Press Play first.",
        { "Kiran", "Arjun", "Meena", "Dev" }, { "Sitar", "Bansuri", "Tanpura", "Tabla" }, nullptr, "",
        { "Kiran: sitar", "Arjun: bansuri", "Meena: tanpura", "Terrace", "Kitchen", "Dev: tabla" }, { "Room", "Kiran sitar", "Arjun bansuri", "Meena tanpura", "Dev tabla", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the terrace." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 35, "Brisk|Steady|Unhurried|All night", "How long a performance takes to unfold: the slow opening with no beat, and how many times round each stage goes." },
            { "fire", "Fire", kKnob, inRules, 0, 100, 50, "Calm|Warm|Bold|Blazing", "How soon and how often they break into fast runs, and how hard the tabla works." },
            { "orn", "Ornament", kKnob, inRules, 0, 100, 55, "0:Plain|A little|Traditional|Rich|Florid", "How much they slide, sway and shake between notes. Sliding between notes is part of a raga, so some is left even at Plain." },
            { "buzz", "Buzz", kKnob, inRules, 0, 100, 40, "0:None|Closed|Rounded|Open|Fierce", "The buzz of the sitar and tanpura. It comes from the string grazing a wide, almost flat bridge, called the jawari." },
            { "space", "Space", kKnob, inRules, 0, 100, 40, "Small room|Courtyard|Hall|Temple", "How large the room sounds, and how long it rings." },
            { "noises", "Monkey noise", kKnob, inRules, 0, 100, 60, "db40", "Level of Chiku's own noises. It doesn't change what he plays on other people's instruments." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Raga", kPick, inTop, 0, ravi::kRagas, 0, "They choose|Yaman|Bhupali|Bhairav|Ahir Bhairav|Todi|Bhairavi|Kafi|Bageshri|Malkauns|Khamaj|Des|Durga", "The raga: which notes, in what order, and which matter most. While they're playing, a change waits for the next performance. Ask for a New raga to hear it sooner." },
            { "beat", "Tala", kPick, inTop, 0, ravi::kTalas, 0, "They choose|Teental, 16|Jhaptal, 10|Rupak, 7|Ektal, 12|Keherwa, 8|Dadra, 6", "The cycle of beats that the tabla marks out. The number is how many beats it has. A change waits for the next performance." },
            { "form", "Play", kPick, inTop, 0, 2, 0, "Whole thing|Skip the alap|Only the alap", "Whole thing starts with the alap, which is slow and has no beat. The tabla joins later, usually within a minute or two. Skip the alap brings the tabla in at once." },
            { "key", "Sa", kPick, inTop, 0, 11, 2, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B", "The home note, called Sa. Everything is tuned to it. A change waits for the next performance." },
            { "pet", "Monkey", kPick, inTop, 0, 2, 1, "Chiku: good|Chiku: himself|Chiku: a menace", "Chiku the monkey. When he's good he claps the tala and leaves the instruments alone. Otherwise he plays them, and what he plays goes out as MIDI too." },
            { "bpm", "Tempo", kTempo, inTop, 50, 140, 84, "", "Tempo for Play. They speed up a little as a performance goes on. The DAW's tempo takes over when it gives one, and then it stays put." },
            { "house", "Kind of evening", kPick, inHidden, 0, 3, 0, "An evening on the ghats|All night long|Straight to the tabla|Family wedding", "" },
            { "lev0", "Kiran level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Arjun level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Meena level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Dev level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Kiran mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Arjun mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Meena mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Dev mute", kFlag, inMutes, 0, 1, 0, "", "" },
        },
        {
            { "New raga", acoustic::qNew, 24, "Start another performance, in another raga. It takes two of them to agree." }, { "Livelier", acoustic::qLively, 26, "Play faster runs and move things along." }, { "Calmer", acoustic::qCalm, 28, "Play fewer notes, and linger." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to carry the tune, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the terrace or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Solo", acoustic::qSolo, 36, "Take the lead. The first one to say yes gets it. Dev plays a tabla solo while someone keeps the tune going." },
            { "Finish", acoustic::qEnd, 27, "Bring the performance to an end. It takes two of them to agree." }, { "Chiku", acoustic::qPet, 25, "Gives the monkey a poke. You can also click him." }
        },
        {}, -1, "", "Suggest notes. One note asks for a new Sa. A few in a row suggest a phrase, which they fit to the raga.",
        { { "An evening on the ghats", "obey=55,span=55,social=40,temper=25,patience=35,fire=50,orn=55,buzz=40,space=40,piece=0,beat=0,form=0,key=2,bpm=84" }, { "All night long", "obey=60,span=85,social=20,temper=8,patience=85,fire=30,orn=75,buzz=60,space=65,piece=9,beat=4,form=0,key=1,bpm=66" }, { "Straight to the tabla", "obey=60,span=50,social=40,temper=30,patience=20,fire=85,orn=45,buzz=50,space=30,piece=10,beat=1,form=1,key=2,bpm=100" }, { "Family wedding", "obey=20,span=20,social=95,temper=95,patience=10,fire=75,orn=60,buzz=70,space=35,piece=7,beat=5,form=1,key=4,bpm=104" } },
        "Four kinds of evening. Choosing one sets the raga, the tala, Sa, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> raviPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<ravi::House>>> (raviInfo()); }
} // namespace mp
