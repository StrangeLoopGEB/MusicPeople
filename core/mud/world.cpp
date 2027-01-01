// Ties the Mud house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& mudInfo()
{
    static const Info i {
        "mud", "Mud", "Catfish, Biscuit, Two-Ton and No Shoes play electric blues in a shack by a swamp. Somebody's cooking. There's a wolf, and a moon.", "Night", "They've gone fishing. Press Play first.",
        { "Catfish", "Biscuit", "Two-Ton", "No Shoes" }, { "Slide guitar", "Harmonica", "Double bass", "Drums" }, nullptr, "",
        { "Catfish: slide guitar", "Biscuit: harmonica", "Two-Ton: bass", "Lounge", "Kitchen", "No Shoes: drums" }, { "Room", "Catfish slide guitar", "Biscuit harmonica", "Two-Ton double bass", "No Shoes drums", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 45, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the Lounge." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 35, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows. The rows are about money, hats and whose dog it was." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 40, "Short|A few verses|They stretch out|Till sunup", "How many verses and solos there are in a song." },
            { "fire", "Fire", kKnob, inRules, 0, 100, 50, "Porch|Warm|Hot|Barn's alight", "How busy the solos are, and how hard the drums push." },
            { "orn", "Grit", kKnob, inRules, 0, 100, 50, "0:Clean|A little|Gravel|Dirty|Broken amp", "How hard the guitar and the harmonica drive their amplifiers." },
            { "buzz", "Shuffle", kKnob, inRules, 0, 100, 80, "0:Straight|A touch|Easy|Shuffling|Hard", "How late the second of each pair of notes comes. Around 80 they fall in threes. The slow ones are always in threes." },
            { "space", "Space", kKnob, inRules, 0, 100, 30, "Outhouse|Shack|Juke joint|Church", "How large the room sounds, and how long it rings." },
            { "noises", "House noise", kKnob, inRules, 0, 100, 60, "db40", "Level of the wolf, the frying, the talk and the dancing feet. None of it is sent as MIDI." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Song", kPick, inTop, 0, mud::kSongs, 0, "They choose|Left My Boots in the Levee|Eviction Notice Stomp|Nobody Touched My Gumbo|The Truck Took the Dog|Water Up to Here|Possum on the Porch|I'm a Reasonably Big Man|Rent Man's Got a Ladder|Mosquito Got My Number|Tuesday Wasn't Any Better|Two Flat Tyres and a Hymn|Moon Won't Mind Its Business", "The next song. They finish the one they're on, unless you ask for a new one." },
            { "beat", "Feel", kPick, inTop, 0, 4, 0, "They choose|Shuffle|Slow blues|Stop-time|Boogie", "The kind of song they pick next. If you've chosen a song, that decides it instead." },
            { "form", "Play", kPick, inTop, 0, 2, 0, "Song after song|Solos, forever|This one, forever", "Song after song is how it's usually done, with a break between. The other two go round until you ask for a new song." },
            { "key", "Key", kPick, inTop, 0, 12, 12, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B|As written", "The key. As written gives each song its own. A change waits for the next song." },
            { "pet", "Wolf", kPick, inTop, 0, 2, 1, "Drowsy|Himself|Moonstruck", "How often Lonesome goes to the Lounge window to howl at the moon. He howls in key, more or less." },
            { "bpm", "Tempo", kTempo, inTop, 60, 180, 112, "", "Tempo for Play. Slow blues are taken at a little over half of it, and boogies faster. The DAW's tempo takes over when it gives one, for every kind of song." },
            { "house", "Kind of night", kPick, inHidden, 0, 3, 0, "Saturday night|Low and slow|Rent party|Just the four of them", "" },
            { "lev0", "Catfish level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Biscuit level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Two-Ton level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "No Shoes level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Catfish mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Biscuit mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Two-Ton mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "No Shoes mute", kFlag, inMutes, 0, 1, 0, "", "" },
            { "guests", "Visitors", kKnob, inRules, 0, 100, 60, "guests", "How many people may drop in. They dance, talk about each other, and cook. When they call out what's ready, everybody goes to get some." },
        },
        {
            { "New song", acoustic::qNew, 24, "Finish this one off, and start another. It takes two of them to agree." }, { "Hotter", acoustic::qLively, 26, "Play harder." }, { "Cooler", acoustic::qCalm, 28, "Ease off for a while." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to carry the tune, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the Lounge or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Solo", acoustic::qSolo, 36, "Take twelve bars. The first one to say yes gets them." },
            { "Supper", acoustic::qPot, 27, "Somebody ought to cook something. You can also click the stove." }, { "Wolf", acoustic::qPet, 25, "Sends Lonesome to the window for a howl. You can also click him." }
        },
        {}, -1, "", "Suggest notes. One note asks for a new key. A few in a row are played back by whoever you ask.",
        { { "Saturday night", "obey=55,span=55,social=45,temper=35,patience=40,fire=50,orn=50,buzz=80,space=30,guests=60,piece=0,beat=0,form=0,key=12,bpm=112" }, { "Low and slow", "obey=50,span=75,social=30,temper=20,patience=60,fire=30,orn=40,buzz=80,space=45,guests=30,piece=0,beat=2,form=0,key=12,bpm=104" }, { "Rent party", "obey=35,span=35,social=70,temper=60,patience=30,fire=85,orn=75,buzz=85,space=25,guests=100,piece=0,beat=4,form=0,key=12,bpm=126" }, { "Just the four of them", "obey=60,span=80,social=35,temper=15,patience=70,fire=45,orn=30,buzz=75,space=25,guests=0,piece=0,beat=1,form=0,key=4,bpm=108" } },
        "Four kinds of night. Choosing one sets the feel, the key, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> mudPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<mud::House>>> (mudInfo()); }
} // namespace mp
