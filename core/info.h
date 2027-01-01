// What a house is, in words: its people, its controls, the starting values and the help. One table for each house,
// used by the plug-in's window, the DAW's parameters and the web page alike, so a control is only ever described once.
#pragma once
#include "pix.h"
#include <cstdio>
#include <cstring>
#include <vector>

namespace mp
{
enum Kind { kKnob /* 0 to 100 */, kPick, kFlag, kTempo };
enum Place { inRules, inTop /* the row under the title, or Set-up on the page */, inLevels, inMutes, inHidden };

struct Setting
{
    const char* id; const char* name; Kind kind; Place place; float lo, hi, def;
    const char* words;      // kPick: the choices. kKnob: how to say the value, see valueText. Split by |
    const char* tip;
};
struct Ask { const char* name; int kind, key /* the MIDI note that asks for it */; const char* tip; };
struct Want { const char* name; const char* brief; };
struct Preset { const char* name; const char* values; };      // "obey=55,span=45"

struct Info
{
    const char* id; const char* name; const char* line /* one line about it */; const char* night; const char* asleep;
    const char* people[4]; const char* plays[4]; const char* fifth /* the fifth part, or null */; const char* fifthAbout;
    const char* rooms[6]; const char* outs[6];
    std::vector<Setting> settings; std::vector<Ask> asks; std::vector<Want> wants; int wantKind; const char* wantTip;
    const char* keysTip; std::vector<Preset> presets; const char* presetTip;

    int parts() const { return fifth ? 5 : 4; }
    int find (const char* id_) const { for (size_t i = 0; i < settings.size(); ++i) if (std::strcmp (settings[i].id, id_) == 0) return (int) i; return -1; }
};

inline std::vector<std::string> split (const char* s, char by = '|') { std::vector<std::string> v { "" }; for (; s && *s; ++s) if (*s == by) v.push_back (""); else v.back() += *s; return v; }

/** How a knob's value reads. words is one of: often, bars, %, db40, db30, guests, or names spread over the range, with an optional "0:name|" for nothing at all. */
inline std::string valueText (const Setting& s, float v)
{
    const std::string w (s.words); auto whole = [v] { return std::to_string ((int) std::lround (v)); };
    if (w == "often") return v <= 0 ? "Never" : v >= 100 ? "Always" : whole() + "%"; if (w == "%") return whole() + "%";
    if (w == "bars") return "~" + std::to_string ((int) std::lround (8 * std::exp2 (v / 100 * 3))) + " bars"; if (w == "guests") return v < 7 ? "Nobody" : "up to " + std::to_string ((int) std::lround (v / 100 * 8));
    if (w == "db40" || w == "db30") { if (v < 1) return "Off"; const double d = (w == "db40" ? 40 * std::log10 (v / 72.0) : 30 * std::log10 (v / 75.0)); char b[24]; std::snprintf (b, sizeof b, "%.1f dB", std::abs (d) < 0.05 ? 0.0 : d); return b; }
    auto n = split (s.words); if (n[0].rfind ("0:", 0) == 0) { if (v < 1) return n[0].substr (2); n.erase (n.begin()); }
    return n[(size_t) std::clamp ((int) (v / 100 * (float) n.size()), 0, (int) n.size() - 1)];
}

const Info& danceInfo(); const Info& goldbergInfo(); const Info& obliqueInfo(); const Info& raviInfo(); const Info& ottoInfo(); const Info& slainteInfo(); const Info& dreamInfo(); const Info& beatnikInfo(); const Info& vegaInfo(); const Info& mudInfo(); const Info& metalInfo();
/** What the Piece box lists for each choice of music. Just one entry means there's nothing to choose. */
std::vector<std::string> goldbergPieces (int music);
inline constexpr int kHouses = 11;
inline const Info& infoOf (int i) { return i == 0 ? danceInfo() : i == 1 ? goldbergInfo() : i == 2 ? obliqueInfo() : i == 3 ? raviInfo() : i == 4 ? ottoInfo() : i == 5 ? slainteInfo() : i == 6 ? dreamInfo() : i == 7 ? beatnikInfo() : i == 8 ? vegaInfo() : i == 9 ? mudInfo() : metalInfo(); }
} // namespace mp
