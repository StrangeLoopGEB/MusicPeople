// Ties the Dream house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& dreamInfo()
{
    static const Info i {
        "dream", "Dream", "Juniper, River, Marigold and Moss hold a chord for a very long time. There are beanbags, and chickens.", "Night", "The oscillators are off. Press Play first.",
        { "Juniper", "River", "Marigold", "Moss" }, { "Sine waves", "Piano", "Voice", "Viola and gong" }, nullptr, "",
        { "Juniper: sines", "River: piano", "Marigold: voice", "Dream room", "Kitchen", "Moss: viola" }, { "Room", "Juniper sine waves", "River piano", "Marigold voice", "Moss viola and gong", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the dream room." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 35, "Restless|Slow|Slower|Geological", "How long a chord lasts before it moves, and how long each held note is." },
            { "fire", "Fire", kKnob, inRules, 0, 100, 50, "Calm|Warm|Bold|Blazing", "How many notes are held at once, and how thick the piano's clouds get." },
            { "orn", "Ornament", kKnob, inRules, 0, 100, 55, "0:Plain|A little|Traditional|Rich|Florid", "How much the held notes waver and beat against each other." },
            { "buzz", "Prepared", kKnob, inRules, 0, 100, 30, "0:Clean|A bolt or two|Some|Lots|Full toolbox", "How many of the piano's strings have bolts and rubbers wedged between them. Those notes come out as gongs, knocks and rattles." },
            { "space", "Space", kKnob, inRules, 0, 100, 40, "Living room|Loft|Chapel|Cavern", "How large the room sounds, and how long it rings." },
            { "noises", "House noise", kKnob, inRules, 0, 100, 60, "db40", "Level of the chickens, the bongos, the visitors and the light in the kitchen. None of it is sent as MIDI, apart from what a chicken plays on the piano." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Chord", kPick, inTop, 0, dream::kFields, 0, "They choose|The hum|Open sky|Blue smoke|Telegraph wires|Slow sunrise|Under the hill", "Which notes are in use. All of them are whole-number ratios above one low hum. They move to a new chord gradually, each in their own time." },
            { "beat", "Piano", kPick, inTop, 0, dream::wWays, 0, "River chooses|A few notes|Clouds|Prepared", "What River does. Clouds are fast notes that blur into a chord. Prepared is one short figure on strings with bolts in them." },
            { "form", "Drift", kPick, inTop, 0, 1, 0, "Let it move|One chord all night", "Whether the chord changes by itself." },
            { "key", "Hum", kPick, inTop, 0, 11, 7, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B", "The low note everything is tuned to. If two of them take up a note you suggest, the house moves there by itself." },
            { "pet", "Chickens", kPick, inTop, 0, 2, 1, "Three|Five|Eight", "How many chickens there are to begin with. They lay eggs in the nest in Moss's room, and once there are more than 25 somebody chases the rest of them out. They bolt if anyone gets too close. Now and then one has a go at the plants on the kitchen table, and falls asleep. One of them likes the piano, and what she plays goes out as MIDI too." },
            { "bpm", "Tempo", kTempo, inTop, 50, 140, 60, "", "Tempo for Play. It sets how quickly the piano and the bongos go. The held notes follow it too. The DAW's tempo takes over when it gives one." },
            { "house", "Kind of night", kPick, inHidden, 0, 3, 0, "The chord is on|Clouds until morning|Toolbox|Everybody came", "" },
            { "lev0", "Juniper level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "River level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Marigold level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Moss level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Juniper mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "River mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Marigold mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Moss mute", kFlag, inMutes, 0, 1, 0, "", "" },
            { "guests", "Visitors", kKnob, inRules, 0, 100, 60, "guests", "How many hippies may drop in. They smoke, sway and play the bongos. When they've smoked too much they get hungry and make pizza, or nod off. Now and then they go and listen to the kitchen light. Nobody means nobody." },
        },
        {
            { "New chord", acoustic::qNew, 24, "Move to another chord. It takes two of them to agree." }, { "Livelier", acoustic::qLively, 26, "More notes, closer together, for a while." }, { "Calmer", acoustic::qCalm, 28, "Fewer notes, further apart, for a while." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to carry the tune, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the dream room or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Solo", acoustic::qSolo, 36, "Take the lead. The first one to say yes gets it." },
            { "Pass it on", acoustic::qRound, 27, "Everyone in the dream room has a smoke. This always works." }, { "Chickens", acoustic::qPet, 25, "Startles the chickens. You can also click one. Click the bongos to get someone to play them, or the kitchen light to get someone to listen to it." }
        },
        {}, -1, "", "Suggest notes. One note asks for a new hum. A few in a row are played back by whoever you ask, on the nearest notes of the chord.",
        { { "The chord is on", "obey=55,span=60,social=35,temper=15,patience=45,fire=45,orn=55,buzz=30,space=60,guests=60,piece=0,beat=0,form=0,key=7,bpm=60" }, { "Clouds until morning", "obey=60,span=85,social=15,temper=5,patience=80,fire=75,orn=45,buzz=0,space=80,guests=30,piece=3,beat=2,form=0,key=3,bpm=72" }, { "Toolbox", "obey=60,span=55,social=35,temper=20,patience=35,fire=60,orn=70,buzz=100,space=35,guests=45,piece=4,beat=3,form=0,key=2,bpm=84" }, { "Everybody came", "obey=20,span=20,social=95,temper=80,patience=15,fire=70,orn=80,buzz=50,space=50,guests=100,piece=2,beat=0,form=0,key=9,bpm=66" } },
        "Four kinds of night. Choosing one sets the chord, the hum, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> dreamPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<dream::House>>> (dreamInfo()); }
} // namespace mp
