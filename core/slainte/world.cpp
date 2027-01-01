// Ties the Slàinte house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& slainteInfo()
{
    static const Info i {
        "slainte", "Slàinte", "Nuala, Declan, Maeve and Colm have a session, and there's a bar where the television was.", "Night", "They're still at the bar. Press Play first.",
        { "Nuala", "Declan", "Maeve", "Colm" }, { "Fiddle", "Pipes and whistle", "Accordion", "Bodhran and bouzouki" }, nullptr, "",
        { "Nuala: fiddle", "Declan: pipes", "Maeve: box", "Bar", "Kitchen", "Colm: bodhran" }, { "Room", "Nuala fiddle", "Declan pipes and whistle", "Maeve accordion", "Colm bodhran and bouzouki", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the bar." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 35, "Once each|Twice|Three times|Till they drop", "How many times round they play each tune before moving on to the next." },
            { "fire", "Fire", kKnob, inRules, 0, 100, 50, "Calm|Warm|Bold|Blazing", "How hard the bodhran is driven, and how many extra strokes go in." },
            { "orn", "Ornament", kKnob, inRules, 0, 100, 55, "0:Plain|A little|Traditional|Rich|Florid", "How many cuts, rolls and triplets they put into the tunes." },
            { "buzz", "Lilt", kKnob, inRules, 0, 100, 50, "0:Straight|A touch|Easy|Strong|Rolling", "How unevenly the notes are timed. Jigs lean on the first of every three, and hornpipes on the first of every two." },
            { "space", "Space", kKnob, inRules, 0, 100, 40, "Snug|Front room|Pub|Parish hall", "How large the room sounds, and how long it rings." },
            { "noises", "Pub noise", kKnob, inRules, 0, 100, 60, "db40", "Level of the bar: talk, glasses, cheering, feet, snoring, the dog and the pot. None of it is sent as MIDI." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Tune", kPick, inTop, 0, slainte::kTunes, 0, "They choose|The Kesh|The Swallowtail|The Irish Washerwoman|Morrison's|Tripping Up the Stairs|Cooley's|Drowsy Maggie|The Wind That Shakes the Barley|Egan's Polka|John Ryan's Polka|The Harvest Home|The Derry Air", "The tune that starts the next set. The rest of the set is up to them. While they're playing, a change waits. Press New set to hear it sooner." },
            { "beat", "Type", kPick, inTop, 0, 5, 0, "They choose|Jigs|Reels|Polkas|Hornpipes|Slow airs", "The kind of tunes in the next set. If you've picked a tune of another kind, it's played on its own." },
            { "form", "Play", kPick, inTop, 0, 2, 0, "Sets of three|Sets of two|One tune, forever", "How many tunes are run together before they stop for a drink. One tune, forever, goes round and round until you ask for a new set." },
            { "key", "Key", kPick, inTop, 0, 12, 12, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B|As usual", "The key. As usual puts each tune where it's normally played, which is mostly D, G or E minor. A change waits for the next tune." },
            { "pet", "Dog", kPick, inTop, 0, 2, 1, "Fly: good dog|Fly: herself|Fly: a menace", "Fly the sheepdog. There are no sheep, so she rounds up the visitors. A good dog mostly lies by the stove. A menace steals sausages and Colm's beater." },
            { "bpm", "Tempo", kTempo, inTop, 50, 140, 112, "", "Tempo for Play. Hornpipes are taken slower and polkas a little faster. The DAW's tempo takes over when it gives one." },
            { "house", "Kind of night", kPick, inHidden, 0, 3, 0, "A quiet Tuesday|Lock-in|Rain all day|Two families, one wedding", "" },
            { "lev0", "Nuala level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Declan level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Maeve level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Colm level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Nuala mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Declan mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Maeve mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Colm mute", kFlag, inMutes, 0, 1, 0, "", "" },
            { "guests", "Visitors", kKnob, inRules, 0, 100, 60, "guests", "How many people may drop in. They dance and listen, and drink whiskey or whatever Podge the barman has left to settle, and anyone who drinks too much falls asleep in the bar. Nobody means nobody." },
        },
        {
            { "New set", acoustic::qNew, 24, "Stop at the end of this part and start another set. It takes two of them to agree." }, { "Livelier", acoustic::qLively, 26, "Put more into it for a while." }, { "Calmer", acoustic::qCalm, 28, "Ease off for a while." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to carry the tune, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the bar or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Solo", acoustic::qSolo, 36, "Take the lead. The first one to say yes gets it. The others sit out for a while." },
            { "A round", acoustic::qRound, 27, "Drinks for everyone in the bar. This always works." }, { "Fly", acoustic::qPet, 25, "Whistles for the dog. Nobody can say what she'll do. You can also click her. Click the pot in the kitchen to turn the heat up." }
        },
        {}, -1, "", "Suggest notes. One note asks for a key. A few in a row are played back by whoever you ask.",
        { { "A quiet Tuesday", "obey=55,span=55,social=40,temper=25,patience=35,fire=45,orn=55,buzz=50,space=35,guests=60,piece=0,beat=0,form=0,key=12,bpm=112" }, { "Lock-in", "obey=30,span=35,social=70,temper=45,patience=60,fire=85,orn=70,buzz=60,space=45,guests=100,piece=6,beat=2,form=0,key=12,bpm=118" }, { "Rain all day", "obey=60,span=75,social=25,temper=8,patience=45,fire=20,orn=60,buzz=45,space=60,guests=30,piece=12,beat=5,form=1,key=12,bpm=100" }, { "Two families, one wedding", "obey=15,span=20,social=95,temper=100,patience=20,fire=95,orn=50,buzz=70,space=50,guests=100,piece=9,beat=3,form=1,key=12,bpm=124" } },
        "Four kinds of night. Choosing one sets the tunes, the key, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> slaintePlayer() { return std::make_unique<PlayerOf<acoustic::Tie<slainte::House>>> (slainteInfo()); }
} // namespace mp
