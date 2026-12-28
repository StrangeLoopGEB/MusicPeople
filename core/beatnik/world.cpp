// Ties the Beatnik house to the player, and describes it: its people, its controls and the help.
#include "house.h"
#include "../acoustic/tie.h"

namespace mp
{
const Info& beatnikInfo()
{
    static const Info i {
        "beatnik", "Beatnik", "Miriam, Hollis, Clyde and Dot play jazz. There's a poetry room, and the birds come and go. Everyone is very serious.", "Night", "They're all out buying berets. Press Play first.",
        { "Miriam", "Hollis", "Clyde", "Dot" }, { "Tenor sax", "Piano", "Double bass", "Drums" }, nullptr, "",
        { "Miriam: tenor sax", "Hollis: piano", "Clyde: bass", "Poetry Room", "Kitchen", "Dot: drums" }, { "Room", "Miriam tenor sax", "Hollis piano", "Clyde double bass", "Dot drums", "" },
        {
            { "obey", "Obedience", kKnob, inRules, 0, 100, 55, "often", "How likely they are to do what you ask. At 0 they never do, at 100 they always do." },
            { "span", "Attention", kKnob, inRules, 0, 100, 55, "bars", "How long someone plays before they get restless and wander off." },
            { "social", "Sociable", kKnob, inRules, 0, 100, 40, "Hermits|Shy|Friendly|Nosy", "How often they visit each other instead of the kitchen or the Poetry Room." },
            { "temper", "Temper", kKnob, inRules, 0, 100, 30, "Saintly|Mild|Prickly|Feral", "How easily visits turn into rows. The rows are about cups, commas and what day it is." },
            { "patience", "Unfolding", kKnob, inRules, 0, 100, 40, "One chorus each|A couple|They stretch out|All night, man", "How many times round the tune each of them gets for a solo." },
            { "fire", "Fire", kKnob, inRules, 0, 100, 45, "Cool|Warm|Hot|Blazing", "How busy the solos are, and how much the drums and piano stir things up behind them." },
            { "orn", "Colour", kKnob, inRules, 0, 100, 45, "0:Plain|A little|Bop|Rich|Way out", "How far the solos stray from the plain notes of the chords." },
            { "buzz", "Swing", kKnob, inRules, 0, 100, 62, "0:Straight|A touch|Easy|Swinging|Hard", "How late the second of each pair of notes comes. Around two thirds, the pairs fall in triplets. Latin tunes are always played straight." },
            { "space", "Space", kKnob, inRules, 0, 100, 32, "Cupboard|Basement|Club|Loft", "How large the room sounds, and how long it rings." },
            { "noises", "House noise", kKnob, inRules, 0, 100, 60, "db40", "Level of the poet, the talk, the snapping fingers, the matches and the birds. None of it is sent as MIDI." },
            { "out", "Output", kKnob, inRules, 0, 100, 75, "db30", "Overall level." },
            { "piece", "Tune", kPick, inTop, 0, beatnik::kTunes, 0, "They choose|Nobody's Saucer|Wrong End of the Sofa|Tuesday, Man|A Small Plate|Rent's Due|Is It Still Raining|Goatee|Two Sugars|The Window's Open|Beret in the Wash", "The next tune. They finish the one they're on first. Press New tune to hear it sooner." },
            { "beat", "Feel", kPick, inTop, 0, 5, 0, "They choose|Medium swing|Up tempo|Ballad|Latin|Cool", "The kind of tune they pick next. If you've chosen a tune, that decides it instead." },
            { "form", "Play", kPick, inTop, 0, 2, 0, "Tune, solos, tune|Solos, forever|Just the tune, forever", "Tune, solos, tune is how it's usually done, then a break and another one. The other two go round until you ask for a new tune." },
            { "key", "Key", kPick, inTop, 0, 12, 12, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B|As written", "The key. As written gives each tune its own. A change waits for the next tune." },
            { "pet", "Birds", kPick, inTop, 0, 2, 1, "Two|Four|Six", "How many birds use the open window in the Poetry Room. They come in, sit on things and go when they like. People remark on this." },
            { "bpm", "Tempo", kTempo, inTop, 60, 200, 132, "", "Tempo for Play. Up tempo tunes are taken nearly half as fast again, and ballads at about half. The DAW's tempo takes over when it gives one, for every kind of tune." },
            { "house", "Kind of night", kPick, inHidden, 0, 3, 0, "Basement, Tuesday|After hours|Rain on the skylight|Everyone's a genius", "" },
            { "lev0", "Miriam level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev1", "Hollis level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev2", "Clyde level", kKnob, inLevels, 0, 100, 72, "db40", "" }, { "lev3", "Dot level", kKnob, inLevels, 0, 100, 72, "db40", "" },
            { "mute0", "Miriam mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute1", "Hollis mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute2", "Clyde mute", kFlag, inMutes, 0, 1, 0, "", "" }, { "mute3", "Dot mute", kFlag, inMutes, 0, 1, 0, "", "" },
            { "guests", "Visitors", kKnob, inRules, 0, 100, 70, "guests", "How many people may drop in to hang out. They smoke, listen, read their poems and argue about very little. With nobody visiting, the four read to each other." },
        },
        {
            { "New tune", acoustic::qNew, 24, "Finish where they are and start another tune. It takes two of them to agree." }, { "Hotter", acoustic::qLively, 26, "Put more into it for a while." }, { "Cooler", acoustic::qCalm, 28, "Ease off for a while." }, { "Take five", acoustic::qBreak, 29, "Go and have a break. Somebody has to carry the tune, so they can't all go at once." },
            { "Back to it", acoustic::qBack, 31, "Come back from the kitchen, the Poetry Room or a visit." }, { "Stir", acoustic::qStir, 33, "Start an argument about nothing. This always works." }, { "Peace", acoustic::qPeace, 35, "Try to end an argument, and calm everyone down." }, { "Blow", acoustic::qSolo, 36, "Take a solo. The first one to say yes gets it, within four bars or at the end of the tune's melody." },
            { "A poem", acoustic::qPot, 27, "Gets somebody up to read. This works if there's anyone in the Poetry Room. You can also click the microphone." }, { "Birds", acoustic::qPet, 25, "Claps, and they all leave by the window, or come in if they're out. You can also click a bird or the window." }
        },
        {}, -1, "", "Suggest notes. One note asks for a key. A few in a row are played back by whoever you ask.",
        { { "Basement, Tuesday", "obey=55,span=55,social=40,temper=30,patience=40,fire=45,orn=45,buzz=62,space=32,guests=70,piece=0,beat=0,form=0,key=12,bpm=132" }, { "After hours", "obey=40,span=75,social=30,temper=15,patience=70,fire=25,orn=55,buzz=60,space=42,guests=45,piece=9,beat=5,form=0,key=12,bpm=126" }, { "Rain on the skylight", "obey=65,span=80,social=20,temper=8,patience=20,fire=15,orn=40,buzz=66,space=55,guests=30,piece=6,beat=3,form=0,key=12,bpm=124" }, { "Everyone's a genius", "obey=15,span=25,social=90,temper=95,patience=85,fire=95,orn=85,buzz=55,space=38,guests=100,piece=3,beat=2,form=0,key=12,bpm=150" } },
        "Four kinds of night. Choosing one sets the tune, the key, the tempo for Play and all the house rules." };
    return i;
}
std::unique_ptr<Player> beatnikPlayer() { return std::make_unique<PlayerOf<acoustic::Tie<beatnik::House>>> (beatnikInfo()); }
} // namespace mp
