// The deck on the table in the sea room. Every card here was written for this house, after the idea of Brian Eno and Peter Schmidt's
// Oblique Strategies: a remark that isn't quite an instruction. None of them is from that deck, whose wording belongs to its authors.
// To add one: put it at the end of both lists, and give it something to do in House::begin() or House::turnOver() in house.h.
#pragma once

namespace oblique
{
enum Card
{
    cdDoor, cdSea, cdHalf, cdFinish, cdFavourite, cdWinter, cdEnding, cdInteresting, cdMove, cdStairs, cdCat, cdMistake, cdOctaves, cdBury,
    cdWallpaper, cdGaps, cdChild, cdLight, cdBeam, cdDisagree, cdDark, cdTape, cdWeather, cdCup, cdKettle, cdChairs, cdCorners, cdOnce, cdShip, cdStrangers, kCards
};
struct CardInfo { const char* text; bool everyone; const char* doing; /* how it shows on somebody's card in the window */ };
inline constexpr CardInfo kCard[kCards] = {
    { "Leave the door open", true, "Letting everything ring" },
    { "Play what the sea just said", false, "Swelling and ebbing" },
    { "Half as much, twice as far apart", false, "Playing half as much" },
    { "Let someone else finish", false, "Finishing someone else's loop" },
    { "Hide your favourite note", false, "Avoiding a favourite note" },
    { "Pretend it is next winter", false, "Playing darker and slower" },
    { "Begin with the ending", false, "Playing the notes backwards" },
    { "Stay until it becomes interesting", false, "Staying on one note" },
    { "Move one thing and leave the room", false, "Moved one thing" },
    { "Climb the stairs without waking anyone", false, "Climbing, very quietly" },
    { "Agree with the cat", false, "Agreeing with the cat" },
    { "Keep the wrong one", false, "Keeping a wrong note" },
    { "Speak only in octaves", false, "Speaking in octaves" },
    { "Bury it and see what comes up", false, "Waiting for something to grow" },
    { "Be the wallpaper", false, "Being the wallpaper" },
    { "The gaps are the tune", false, "Playing the gaps" },
    { "Explain it to a small child", false, "Three notes, plainly" },
    { "Sit where the light falls", false, "Playing higher and brighter" },
    { "Only when the lamp comes round", false, "Waiting for the lighthouse" },
    { "Let the clocks disagree", true, "Changed how long the loop is" },
    { "Now with the lights off", true, "Playing in the dark" },
    { "Ask the tape what it remembers", false, "Playing something half remembered" },
    { "Change the weather", true, "Listening to the weather" },
    { "Everyone holds the same cup", true, "All on one note" },
    { "Put the kettle on", false, "Putting the kettle on" },
    { "Swap chairs", false, "Playing someone else's part" },
    { "Round off the corners", false, "Rounding off the corners" },
    { "Say it once and mean it", false, "Saying it once" },
    { "Make room for a ship", true, "Making room for a ship" },
    { "Be polite to strangers", false, "Echoing somebody else" }
};
} // namespace oblique
