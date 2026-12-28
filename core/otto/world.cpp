// Ties the Otto house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& ottoInfo()
{
    static const Info i {
        "otto", "Otto", "Yusuf, Leyla, Samira and Tarek play the old songs of Istanbul, Cairo and Aleppo. A bird joins in.", "Evening", "They're still drinking their coffee. Press Play first.",
        { "Yusuf", "Leyla", "Samira", "Tarek" }, { "Oud", "Nay", "Qanun", "Darbuka and riq" }, nullptr, "",
        { "Yusuf: oud", "Leyla: nay", "Samira: qanun", "Coffee room", "Kitchen", "Tarek: drums" }, { "Room", "Yusuf oud", "Leyla nay", "Samira qanun", "Tarek drums", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the coffee room." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 25, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 35, "Brisk|Steady|Unhurried|All night", "How long the solo openings last, and how many verses a song has." },
            { "fire", "Fire", kKnob, inRules, 0, 100, 50, "Calm|Warm|Bold|Blazing", "How fast the solos run, and how many extra strokes the drums put in." },
            { "orn", "Ornament", kKnob, inRules, 0, 100, 55, "0:Plain|A little|Traditional|Rich|Florid", "How many trills, slides and rolled notes each of them adds to the tune." },
            { "buzz", "Heterophony", kKnob, inRules, 0, 100, 50, "0:Strict|Close|Loose|Freer|Each their own way", "How differently they play the same tune. At Strict they play it together, note for note. Higher up, each of them hurries, lags and leaves notes out in their own way." },
            { "space", "Space", kKnob, inRules, 0, 100, 40, "Small room|Courtyard|Hall|Bath house", "How large the room sounds, and how long it rings." },
            { "noises", "Bird song", kKnob, inRules, 0, 100, 60, "db40", "Level of Simsim's own noises. It doesn't change what she plays on other people's instruments." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Maqam", kPick, inTop, 0, otto::kMaqams, 0, "They choose|Rast|Bayati|Hijaz|Nahawand|Kurd|Saba|Suznak|Sikah|Huzam|Ajam", "The scale and mood of a whole set. Several have notes that lie between the piano's. While they're playing, a change waits for the next set. Ask for a New set to hear it sooner." },
            { "beat", "Rhythm", kPick, inTop, 0, otto::kIqas, 0, "They choose|Maqsum, 4/4|Baladi, 4/4|Saidi, 4/4|Masmudi, 8/4|Sama'i, 10/8|Aqsaq, 9/8|Dawr hindi, 7/8|Malfuf, 2/4|Ayyub, 2/4", "The rhythm of the drums. They choose picks one to suit each piece. A change waits for the next piece." },
            { "form", "Play", kPick, inTop, 0, 2, 0, "Whole set|Songs|Only solos", "A whole set starts with someone playing alone, with no beat, then has a piece in ten, some songs and a quick finish. Songs brings everyone in at once." },
            { "key", "Home", kPick, inTop, 0, 12, 12, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B|As usual", "The home note. As usual puts each maqam where it's normally played, such as Rast on C and Bayati on D. A change waits for the next set." },
            { "pet", "Bird", kPick, inTop, 0, 2, 1, "Simsim: good|Simsim: herself|Simsim: a menace", "Simsim the hoopoe sings back the ends of their tunes. When she's good, that's all she does. Otherwise she walks on the qanun, which goes out as MIDI too, and steals Yusuf's plectrum." },
            { "bpm", "Tempo", kTempo, inTop, 50, 140, 92, "", "Tempo for Play. They speed up for the last piece. The DAW's tempo takes over when it gives one, and then it stays put." },
            { "house", "Kind of evening", kPick, inHidden, 0, 3, 0, "An evening on the Bosphorus|Coffee and old songs|Alone after midnight|Three weddings at once", "" },
            { "lev0", "Yusuf level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Leyla level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Samira level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Tarek level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Yusuf mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Leyla mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Samira mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Tarek mute", kFlag, inMutes, 0, 1, 0, "", "" },
        },
        {
            { "New set", acoustic::qNew, 24, "Start another set, in another maqam. It takes two of them to agree." }, { "Livelier", acoustic::qLively, 26, "Play more notes, and move things along." }, { "Calmer", acoustic::qCalm, 28, "Play fewer notes, and linger." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to carry the tune, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the coffee room or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Solo", acoustic::qSolo, 36, "Take a solo. The first one to say yes gets it. For Tarek, it's a drum break." },
            { "Finish", acoustic::qEnd, 27, "Bring the set to an end. It takes two of them to agree." }, { "Simsim", acoustic::qPet, 25, "Gives the bird a prod. You can also click her." }
        },
        {}, -1, "", "Suggest notes. One note asks for a new home. A few in a row suggest the start of a tune, which they fit to the maqam.",
        { { "An evening on the Bosphorus", "obey=55,span=55,social=40,temper=25,patience=35,fire=50,orn=55,buzz=50,space=40,piece=0,beat=0,form=0,key=12,bpm=92" }, { "Coffee and old songs", "obey=60,span=70,social=30,temper=10,patience=45,fire=25,orn=50,buzz=45,space=30,piece=2,beat=1,form=1,key=12,bpm=80" }, { "Alone after midnight", "obey=60,span=85,social=15,temper=8,patience=90,fire=35,orn=80,buzz=40,space=70,piece=6,beat=0,form=2,key=12,bpm=70" }, { "Three weddings at once", "obey=20,span=20,social=95,temper=95,patience=10,fire=90,orn=65,buzz=80,space=35,piece=3,beat=3,form=1,key=12,bpm=116" } },
        "Four kinds of evening. Choosing one sets the maqam, the rhythm, the home note, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> ottoPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<otto::House>>> (ottoInfo()); }
} // namespace mp
