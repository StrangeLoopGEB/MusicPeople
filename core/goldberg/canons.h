// The music: every canon the household knows, and how they're grouped. The notes themselves are in canons.cpp.
#pragma once
#include <cstdint>

namespace goldberg
{
/** Times are in ticks from the start of the canon: 32nd notes, or 64ths where `fine` is 2. */
struct Note { uint16_t on; uint8_t len, pitch; };
enum Role { rGround, rGroundInv, rGroundBack, rGroundBackInv, rLeads, rFollowsInv, rFollows, rHalfInv, rQuarter, rSlow, rSlowInv, rDoubles, rBass, rTheme, rBackwards, rVerse, rAnswers, rBelow };
struct Line { const Note* n; int count; int role; int lo, hi; /* near enough the lowest and highest notes */ };
struct Seat { int8_t line, octave, own; };
struct Canon
{
    const char* label; const char* title; const char* by;
    int lines, own;             // how many lines, and how many players it takes to cover them
    int loop, cycle, last;      // `loop` to `loop + cycle` comes round for as long as they like; notes from `last` on are the close
    int tail;                   // how long the close lasts
    int tonic; bool minor;      // the key it was written in
    int phrase;                 // people join, leave and turn the page at multiples of this
    int bar, beat, fine;        // the metre, in ticks
    int climb, laps;            // semitones higher each time round, and how many times round they'd naturally go (0: as they feel)
    Line line[6]; Seat seat[4][2];
};
inline constexpr int kCanons = 37;
extern const Canon kCanon[kCanons];

struct Set { const char* name; int first, count; };
enum Music { mGround, mVariations, mOffering, mPachelbel, mFidelio, mMore, mAnything, kSets };
inline constexpr Set kSet[kSets] = { { "Goldberg ground", 0, 14 }, { "Goldberg Variations", 14, 9 }, { "The Musical Offering", 23, 8 }, { "Pachelbel's Canon", 31, 1 }, { "Fidelio quartet", 32, 1 }, { "More canons", 33, 4 }, { "Anything", 0, 37 } };
} // namespace goldberg
