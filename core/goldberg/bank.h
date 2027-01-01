// The recordings: a violin and a harpsichord from Versilian Studios, a viola from the University of Iowa and a cello from Karoryfer Samples.
#pragma once
#include "keys.h"
#include <memory>
#include <vector>

namespace goldberg
{
struct Bank
{
    std::vector<float> pcm[4];      // violin, viola, cello, harpsichord
    bool ok() const { return ! pcm[0].empty() && ! pcm[1].empty() && ! pcm[2].empty() && ! pcm[3].empty(); }
    /** Decodes the Ogg files. Copies of the plug-in in one DAW share the result. */
    static std::shared_ptr<const Bank> open (const void* violin, int violinBytes, const void* viola, int violaBytes, const void* cello, int celloBytes, const void* keys, int keysBytes);
};
} // namespace goldberg
