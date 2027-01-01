#include "bank.h"
#include <cstdlib>
#ifndef __wasm__
 #include <mutex>
#endif
extern "C" int stb_vorbis_decode_memory (const unsigned char* mem, int len, int* channels, int* sample_rate, short** output);

namespace goldberg
{
std::shared_ptr<const Bank> Bank::open (const void* v, int vn, const void* a_, int an, const void* c, int cn, const void* k, int kn)
{
   #ifndef __wasm__   // a page has one thread in here, and no mutexes
    static std::mutex m; const std::lock_guard<std::mutex> g (m);
   #endif
    static std::weak_ptr<const Bank> had; if (auto h = had.lock()) return h;
    auto out = std::make_shared<Bank>(); const void* src[4] = { v, a_, c, k }; const int size[4] = { vn, an, cn, kn };
    for (int i = 0; i < 4; ++i)
    {
        int ch = 0, sr = 0; short* d = nullptr; const int n = stb_vorbis_decode_memory (static_cast<const unsigned char*> (src[i]), size[i], &ch, &sr, &d); if (n <= 0 || ch != 1) { std::free (d); continue; }
        size_t need = 0; for (auto& z : kZone) if (z.bank == i && (size_t) (z.at + z.len) > need) need = (size_t) (z.at + z.len); for (auto& z : kKeyZone) if (z.bank == i && (size_t) (z.at + z.len) > need) need = (size_t) (z.at + z.len);
        auto& p = out->pcm[i]; p.assign (need + 8 > (size_t) n ? need + 8 : (size_t) n, 0.0f); for (int a = 0; a < n; ++a) p[(size_t) a] = (float) d[a] * (1.6f / 32768); std::free (d);
    }
    had = out; return out;
}
} // namespace goldberg
