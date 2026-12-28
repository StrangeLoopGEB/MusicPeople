// The recordings: one solo violin, one double bass and one harpsichord, all from Versilian Studios (CC0).
#pragma once
#include "keys.h"
#include <memory>
#include <vector>

namespace goldberg
{
struct Bank
{
    std::vector<float> pcm[3];
    bool ok() const { return ! pcm[0].empty() && ! pcm[1].empty() && ! pcm[2].empty(); }
    /** Decodes the Ogg files. Copies of the plug-in in one DAW share the result. */
    static std::shared_ptr<const Bank> open (const void* violin, int violinBytes, const void* bass, int bassBytes, const void* keys, int keysBytes);
};
} // namespace goldberg
