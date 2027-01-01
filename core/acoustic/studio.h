// The shelf the recordings are on. Somebody hands them over still packed, and a house unpacks the ones it needs when it's getting ready.
#pragma once
#include <cstdint>
#include <vector>

namespace acoustic
{
struct Studio
{
    /** The data has to stay where it is. Nothing's copied or unpacked until somebody asks for it. */
    static void give (int pack, const void* ogg, int bytes);
    /** Takes a moment the first time, so never ask while you're playing. Every copy of the plug-in in one DAW shares them. Null if nobody gave it one. */
    static const int16_t* need (int pack);
};
} // namespace acoustic
