// Ties the Metal house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& metalInfo()
{
    static const Info i {
        "metal", "Metal", "Kev, Morgana, Nigel and Big Dave play heavy metal in a house that's falling to bits. There's a microphone in the kitchen, and no food. The cat's lovely.", "Night", "They've sat down. Press Play first.",
        { "Kev", "Morgana", "Nigel", "Big Dave" }, { "Rhythm guitar", "Lead guitar", "Bass", "Drums" }, nullptr, "",
        { "Kev: rhythm guitar", "Morgana: lead guitar", "Nigel: bass", "Lounge", "Kitchen", "Big Dave: drums" }, { "Room", "Kev rhythm guitar", "Morgana lead guitar", "Nigel bass", "Big Dave drums", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 60, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 35, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the Lounge." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows. The rows are about the washing up." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 45, "Short|Two of each|Epic|Endless", "How many verses, choruses and solos there are in a song." },
            { "fire", "Fury", kKnob, inRules, 0, 100, 60, "Cross|Angry|Furious|The end of days", "How busy the drums are. Past about 70, the verses of the fast songs are as fast as he can go." },
            { "orn", "Gain", kKnob, inRules, 0, 100, 55, "Loud|Louder|Too loud|Far too loud", "How hard the amplifiers are driven." },
            { "buzz", "Slop", kKnob, inRules, 0, 100, 20, "0:Tight|Nearly together|Loose|Rehearsal", "How far apart they land when they ought to land together." },
            { "space", "Space", kKnob, inRules, 0, 100, 30, "Cupboard|Garage|Hall|Crypt", "How large the room sounds, and how long it rings." },
            { "noises", "House noise", kKnob, inRules, 0, 100, 60, "db40", "Level of the shouting, the talk, the snoring and Diablo. None of it is sent as MIDI." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Song", kPick, inTop, 0, metal::kSongs, 0, "They choose|Unholy Tuesday|Wrath of the Landlord|Crypt of the Unwashed Dishes|The Eternal Queue|Toaster of Doom|Hammer of the Bus Stop|No Milk, Part II|Goblin Overdraft|Low Blood Sugar|Beneath the Duvet of Night|Damp Beyond Death|Skeleton Key Deposit", "The next song. The riffs are new every time, whatever it's called. They finish the one they're on, unless you ask for a new one." },
            { "beat", "Style", kPick, inTop, 0, 4, 0, "They choose|Thrash|Gallop|Doom|Groove", "The kind of song they pick next. If you've chosen a song, that decides it instead." },
            { "form", "Play", kPick, inTop, 0, 2, 0, "Song after song|Two riffs, forever|This one, forever", "Song after song is how it's usually done, with a very large ending on each. The other two go round until you ask for a new song." },
            { "key", "Key", kPick, inTop, 0, 12, 12, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B|As written", "The key, which is always a miserable one. As written gives each song its own. A change waits for the next song." },
            { "pet", "Cat", kPick, inTop, 0, 2, 1, "Sleepy|Friendly|Very friendly", "How often Diablo looks for somebody to love. He isn't choosy." },
            { "bpm", "Tempo", kTempo, inTop, 80, 220, 144, "", "Tempo for Play. Thrash is taken faster than this, and doom at half of it. The DAW's tempo takes over when it gives one, for every kind of song." },
            { "house", "Kind of night", kPick, inHidden, 0, 3, 0, "Friday night|Very slow and very sad|The neighbours are away|Just the band", "" },
            { "lev0", "Kev level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Morgana level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Nigel level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Big Dave level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Kev mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Morgana mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Nigel mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Big Dave mute", kFlag, inMutes, 0, 1, 0, "", "" },
            { "guests", "Visitors", kKnob, inRules, 0, 100, 60, "guests", "How many people may drop in. They nod, stare at the wall, and look for something to eat. There isn't anything." },
        },
        {
            { "New song", acoustic::qNew, 24, "Finish this one off, and start another. It takes two of them to agree." }, { "Heavier", acoustic::qLively, 26, "Play harder." }, { "Cool it", acoustic::qCalm, 28, "Ease off for a while." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. They'll look in the cupboard." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the Lounge or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Solo", acoustic::qSolo, 36, "Take eight bars. The first one to say yes gets them." },
            { "Shout", acoustic::qPot, 27, "Send somebody to the microphone in the kitchen. You can also click it." }, { "Diablo", acoustic::qPet, 25, "Tickle him. You can also click him." }
        },
        {}, -1, "", "Suggest notes. One note asks for a new key. A few in a row are played back by whoever you ask.",
        { { "Friday night", "obey=55,span=60,social=35,temper=25,patience=45,fire=60,orn=55,buzz=20,space=30,guests=60,piece=0,beat=0,form=0,key=12,bpm=144" }, { "Very slow and very sad", "obey=50,span=80,social=20,temper=15,patience=60,fire=30,orn=75,buzz=35,space=65,guests=40,piece=0,beat=3,form=0,key=12,bpm=130" }, { "The neighbours are away", "obey=35,span=40,social=60,temper=50,patience=30,fire=95,orn=85,buzz=35,space=35,guests=100,piece=0,beat=1,form=0,key=12,bpm=164" }, { "Just the band", "obey=60,span=85,social=25,temper=10,patience=70,fire=55,orn=50,buzz=10,space=25,guests=0,piece=0,beat=2,form=0,key=4,bpm=144" } },
        "Four kinds of night. Choosing one sets the style, the key, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> metalPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<metal::House>>> (metalInfo()); }
} // namespace mp
