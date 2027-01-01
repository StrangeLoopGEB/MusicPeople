#include "studio.h"
#include "takes.h"
#include "../player.h"
#include <cstdlib>
#ifndef __wasm__
 #include <mutex>
#endif
extern "C" int stb_vorbis_decode_memory (const unsigned char* mem, int len, int* channels, int* sample_rate, short** output);

namespace acoustic
{
namespace { struct Tin { const void* ogg = nullptr; int bytes = 0; bool tried = false; std::vector<int16_t> pcm; }; Tin& tin (int i) { static Tin t[kPacks]; return t[i]; }
#ifndef __wasm__      // a page has one thread in here, and no mutexes
std::mutex& door() { static std::mutex m; return m; }
 #define ONE_AT_A_TIME const std::lock_guard<std::mutex> hold (door());
#else
 #define ONE_AT_A_TIME
#endif
}
void Studio::give (int i, const void* ogg, int bytes) { if (i < 0 || i >= kPacks) return; ONE_AT_A_TIME auto& t = tin (i); if (t.tried && ! t.pcm.empty()) return; t.ogg = ogg; t.bytes = bytes; t.tried = false; }
const int16_t* Studio::need (int i)
{
    if (i < 0 || i >= kPacks) return nullptr; ONE_AT_A_TIME auto& t = tin (i); if (! t.tried && t.ogg != nullptr && t.bytes > 0)
    {
        t.tried = true; int ch = 0, sr = 0; short* d = nullptr; const int n = stb_vorbis_decode_memory (static_cast<const unsigned char*> (t.ogg), t.bytes, &ch, &sr, &d); size_t want = 0; for (auto& z : kZone) if (z.pack == i) want = std::max (want, (size_t) (z.at + z.len) + 8);
        if (n > 0 && ch == 1) { t.pcm.assign (std::max (want, (size_t) n), 0); std::copy (d, d + n, t.pcm.begin()); } std::free (d);
    }
    return t.pcm.empty() ? nullptr : t.pcm.data();
}
} // namespace acoustic

void mp::shelve (const Recordings& r) { static_assert (acoustic::pViola == mp::Recordings::kPacks && acoustic::kPacks == mp::Recordings::kPacks + 2); for (int i = 0; i < mp::Recordings::kPacks; ++i) if (r.band[i].ogg) acoustic::Studio::give (i, r.band[i].ogg, r.band[i].bytes); if (r.viola) acoustic::Studio::give (acoustic::pViola, r.viola, r.violaBytes); if (r.violin) acoustic::Studio::give (acoustic::pViolin, r.violin, r.violinBytes); }
