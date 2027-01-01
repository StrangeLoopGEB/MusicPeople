// Every recording there is, from Resources/samples, for the tests to use.
#pragma once
#include "player.h"
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
inline const mp::Recordings& shelf()
{
    static std::vector<char> d[12]; static mp::Recordings r {}; if (r.violin) return r; static const char* const name[12] = { "violin", "viola", "cello", "keys", "ravi", "otto", "slainte", "piano", "bass", "jazz", "mud", "metal" };
    for (int i = 0; i < 12; ++i) { std::ifstream f (std::string (SAMPLE_DIR) + "/" + name[i] + ".ogg", std::ios::binary); d[i].assign (std::istreambuf_iterator<char> (f), {}); } r.violin = d[0].data(); r.violinBytes = (int) d[0].size(); r.viola = d[1].data(); r.violaBytes = (int) d[1].size(); r.cello = d[2].data(); r.celloBytes = (int) d[2].size(); r.keys = d[3].data(); r.keysBytes = (int) d[3].size();
    for (int i = 0; i < mp::Recordings::kPacks; ++i) r.band[i] = { d[i + 4].data(), (int) d[i + 4].size() }; mp::shelve (r); return r;
}
