// What gets said in the Beatnik house: the poems, which are all terrible, and the disputes, which are all about nothing.
#pragma once
#include "house.h"
#include <string>
#include <vector>

namespace beatnik
{
struct Poem { const char* name; const char* line[kLines]; };
inline constexpr Poem kPoem[kPoems] = {
    { "Toaster", { "O toaster.", "You have two slots. I have two eyes.", "Coincidence?", "The bread goes down.", "The bread comes up.", "Like Kevin.", "Kevin owes me four dollars.", "Toast." } },
    { "Moon Plate", { "The moon is a plate.", "A plate with nothing on it.", "I, too, am a plate.", "Wash me, society.", "Wash me, but do not dry me.", "I will drip.", "Drip.", "Drip." } },
    { "Tuesday", { "Tuesday. You again.", "You are just Monday in a hat.", "I took off your hat.", "It was Wednesday.", "I screamed.", "The bus did not scream.", "The bus was early.", "That is the tragedy." } },
    { "Left Shoe", { "Left shoe. Left. Shoe.", "You were never right.", "Right was the other one.", "I walk in a circle called Life.", "My sock has a secret.", "The secret is a hole.", "The hole is also my foot.", "Lace. Lace. Lace." } },
    { "Pigeon", { "Pigeon! Pigeon! Pigeon!", "You have no job and no trousers.", "I have a job.", "I have most trousers.", "Which of us is free?", "It is you. It's the trousers.", "Take me with you, pigeon.", "I can carry my own sandwich." } },
    { "Soup", { "Soup is a wet plate.", "My father was a spoon.", "My mother was, broadly, a spoon.", "I am a fork.", "I am a fork in a world of soup.", "Stab. Stab. Nothing.", "Stab.", "Crouton." } },
    { "City", { "City! You big... city.", "Your streets are long, like string.", "Your string is long, like streets.", "A taxi honks. I honk back.", "We are married now.", "Honk.", "The meter is running.", "I got out at the lights." } },
    { "Beige", { "Black. Black. Black. Beige.", "Who let beige in?", "Get out, beige.", "Beige will not get out.", "Beige has a key.", "I gave beige the key.", "I...", "I am the beige." } },
    { "Love Poem", { "Baby, your eyes are like eyes.", "Your nose is in the middle.", "I counted your elbows. Two.", "Do not ask me for a third.", "I gazed at you for nine hours.", "You were a coat.", "Somebody's coat.", "I still have it." } },
    { "Nothing", { "Nothing.", "Nothing, part two.", "Still nothing.", "A small cough.", "That was the chorus.", "Nothing, reprise.", "Something! No. Sorry.", "Nothing. By me." } },
};
/** Two people, turn and turn about. */
inline constexpr const char* const kTiff[kTiffs][4] = {
    { "That's a cup, man", "It's a mug, man", "A mug has walls, man", "A cup has walls too, man!" }, { "It's quarter past, man", "It's sixteen minutes past", "That's what I said, man", "It is NOT what you said, man" }, { "You're in my chair, man", "It's a stool, man", "A stool is a chair, man", "Say that to a stool, man!" },
    { "He snapped on one, man", "He snapped on two, man", "One of us was there, man", "We were BOTH there, man!" }, { "That's black, man", "It's very dark navy, man", "Navy is a compromise, man", "Navy is a CHOICE, man!" }, { "The lamp was on the left, man", "Your left or my left?", "There's only one left, man", "Then you have it, man!" },
    { "Nobody says 'nobody', man", "You just said it, man", "I was quoting, man", "Quoting WHO, man?" }, { "That wasn't a comma, man", "It was a pause, man", "A pause IS a comma, man", "A pause is a DOOR, man!" }, { "It's pronounced 'beret'", "I said 'beret', man", "You said 'beret'", "I said 'BERET', man!" }, { "You took the big biscuit", "They're the same size, man", "Then swap, man", "It's the principle, man!" },
};
inline const std::vector<const char*>& aboutBirds()
{
    static const std::vector<const char*> w = { "That bird is free, man", "He doesn't pay rent, man", "No cage, man. No cage", "Maybe we're in the cage, man", "He just... goes, man", "He came back. Is that freedom?", "Fly, man. Fly for all of us", "That bird never had a boss, man", "He has no idea it's Sunday, man", "He's got the whole sky, man", "She's free. We've got a lease", "He could leave. He chose us, man", "You can't own a bird, man", "The window's open for all of us, man" }; return w;
}
/** They say "man" three times in ten. The lists are written with it in; here it's taken out, then sometimes put back at the end. */
inline std::string hip (std::string s, int pick)
{
    for (size_t i; (i = s.find (", man")) != std::string::npos;) s.erase (i, 5); const uint32_t dice = ((uint32_t) pick * 2654435761u) >> 12; if (s.empty() || dice % 100 >= 30) return s;
    size_t end = s.size(); while (end > 0 && std::strchr (".!?", s[end - 1])) --end; if (end == 0) return s; return s.substr (0, end) + ", man" + s.substr (end);
}
} // namespace beatnik
