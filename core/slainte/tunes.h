// The tunes the session knows. All traditional: none has a known composer, or a copyright. They're in ABC, as players write them down for each other:
// a letter is an eighth note, small letters are the octave above, a comma is the octave below, a number is how many eighths. Bar lines are only for reading.
// To add one, put it at the end, with its name at the end of the list in world.cpp. The tests check that every part adds up.
#pragma once
#include <cstdint>

namespace slainte
{
enum Kind { tJig, tReel, tPolka, tHornpipe, tAir };
struct Tune { const char* name; int kind; int home /* the note it comes to rest on, C = 0 */; int sharps; bool minor; const char* part[2]; };
inline constexpr int kTunes = 12;
inline constexpr Tune kTune[kTunes] = {
    { "The Kesh", tJig, 7, 1, false, { "G3 GAB|A3 ABd|edd gdd|edB dBA|G3 GAB|A3 ABd|edd gdB|AGF G3", "B3 dBd|ege dBG|B3 dBG|ABA AGA|BAB dBd|ege dBd|gfg aga|bgg g3" } },
    { "The Swallowtail", tJig, 4, 2, true, { "GEE BEE|GEG BAG|FDD ADD|dcd AFD|GEE BEE|GEG B2c|dcd AGF|GEE E3", "Bcd e2f|e2f edB|Bcd e2f|edB d3|Bcd e2f|e2f edB|dcd AGF|GEE E3" } },
    { "The Irish Washerwoman", tJig, 7, 1, false, { "BGG DGG|BGB dcB|cAA EAA|cAc edc|BGG DGG|BGB dcB|cBc Adc|BGG G3", "gdd Bdd|gdg bag|fdd Add|fdf agf|egg dgg|cgg Bgg|cBc Adc|BGG G3" } },
    { "Morrison's", tJig, 4, 2, true, { "E3 B3|EBE AFD|E3 B3|dcB AFD|E3 B3|EBE AFD|G3 FGA|dAG FED", "Bee fee|aee fed|Bee fee|a2g fed|Bee fee|aee fed|gfe d2A|BAG FED" } },
    { "Tripping Up the Stairs", tJig, 2, 2, false, { "FAA GBB|FAd fed|cBc ABc|dfe dAG|FAA GBB|FAd fed|cBc ABc|dfd d3", "dBB fBB|fgf fed|cAA eAA|efe edc|dBB fBB|fgf fed|cBc ABc|dfd d3" } },
    { "Cooley's", tReel, 4, 2, true, { "EBBA B2EB|B2AB dBAG|FDAD BDAD|FDAD dAFD|EBBA B2EB|B2AB defg|afec dBAF|DEFD E4", "eBB2 efge|eBB2 gedB|A2FA DAFA|A2FA defg|eBB2 eBgB|eBB2 defg|afec dBAF|DEFD E4" } },
    { "Drowsy Maggie", tReel, 4, 2, true, { "E2BE dEBE|E2BE AFDF|E2BE dEBE|BABc dAFD|E2BE dEBE|E2BE AFDF|E2BE dEBE|BABc dAFD", "d2fd c2ec|defg afge|d2fd c2ec|BABc dAFA|d2fd c2ec|defg afge|afge fdec|BABc dAFD" } },
    { "The Wind That Shakes the Barley", tReel, 2, 2, false, { "A2AB AFED|B2BA BcdB|A2AB AFED|gfed BcdB|A2AB AFED|B2BA BcdB|A2AB AFED|gfed Bcde", "f2fd g2ge|f2fd Bcde|f2fd g2fg|afed Bcde|f2fd g2ge|f2fd Bcde|f2fd g2fg|afed Bcde" } },
    { "Egan's Polka", tPolka, 2, 2, false, { "fABA|fABA|d2ef|edBA|fABA|fABA|d2ef|e2d2", "faab|afef|d2ef|edBA|faab|afef|d2ef|e2d2" } },
    { "John Ryan's Polka", tPolka, 2, 2, false, { "d2Bd|A2F2|d2Bd|A2D2|d2Bd|A2de|fdec|d4", "f2df|g2ed|c2Ac|d2BA|f2df|g2ed|cABc|e2d2" } },
    { "The Harvest Home", tHornpipe, 2, 2, false, { "DAFA DAFA|defe dcBA|eAfA gAfA|edcB AGFE|DAFA DAFA|defe dcBA|eAfA gece|d2f2 d4", "eAAA fAAA|gAAA fAAA|eAfA gAfA|edcB AGFE|DAFA DAFA|defe dcBA|eAfA gece|d2f2 d4" } },
    { "The Derry Air", tAir, 0, 0, false, { "E3D EAGE|DCA,3 CEF|G3A GECE|D5 B,CD|E3D EAGE|DCA,3 B,CD|E3F EDCD|C5 GAB", "c3B BAGA|GEC3 GAB|c3B BAGE|D5 GGG|e3d dcAc|GEC3 B,CD|EAGE DCA,B,|C5 B,CD" } } };
} // namespace slainte
