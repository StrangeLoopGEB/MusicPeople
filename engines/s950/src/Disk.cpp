// S950 disk image / sample file / program file codecs. Format: docs/DISK_FORMAT.md
#include "s950/S950.h"
#include "ToneData.h"
#include "TonePrgrm.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>

namespace s950 {
static const size_t BLK = 8192;

static uint32_t rd16(const uint8_t* p) { return p[0] | (p[1] << 8); }
static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
static void wr16(uint8_t* p, uint32_t v) { p[0] = v & 255; p[1] = (v >> 8) & 255; }
static void wr32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (v >> (8 * i)) & 255; }
static std::string trimName(const uint8_t* p) {
    std::string s(reinterpret_cast<const char*>(p), 10);
    while (!s.empty() && (s.back() == ' ' || s.back() == 0)) s.pop_back();
    return s;
}

bool decodeSampleFile(const std::vector<uint8_t>& f, Sample& s) {
    if (f.size() < 60) return false;
    const uint8_t* h = f.data();
    uint32_t n = rd32(h + 16);
    if (f.size() < 60 + (size_t)n * 3 / 2) return false;
    s.name = trimName(h);
    s.rate = rd16(h + 20); s.pitch = rd16(h + 22); s.loudness = (int16_t)rd16(h + 24);
    s.replay = (char)h[26];
    s.end = rd32(h + 28); s.start = rd32(h + 32); s.loopLen = rd32(h + 36);
    s.data.assign(n, 0);
    const uint8_t* p = h + 60;
    uint32_t half = n / 2;
    for (uint32_t i = 0; i < half; i++) {                    // first half: 16-bit words
        uint32_t w = rd16(p + 2 * i);
        int v = w >> 4; if (v >= 2048) v -= 4096;
        s.data[i] = (int16_t)v;
    }
    const uint8_t* q = p + 2 * half;
    for (uint32_t k = 0; k < n - half; k++) {                 // second half: top byte + nibble
        uint32_t lo = (k < half) ? (rd16(p + 2 * k) & 0xF) : 0;
        int v = (q[k] << 4) | lo; if (v >= 2048) v -= 4096;
        s.data[half + k] = (int16_t)v;
    }
    if (s.end == 0 || s.end > n) s.end = n;
    if (s.start >= s.end) s.start = 0;
    if (s.loopLen > s.end) s.loopLen = s.end;
    if (s.rate <= 0) s.rate = 48000;
    return true;
}

std::vector<uint8_t> encodeSampleFile(const Sample& s0, int index, uint32_t dataPtr) {
    Sample s = s0;
    if (s.data.size() % 2) s.data.push_back(0);
    uint32_t n = (uint32_t)s.data.size(), half = n / 2;
    std::vector<uint8_t> f(60 + n / 2 * 3, 0);
    std::string nm = s.name; nm.resize(10, ' ');
    for (int i = 0; i < 10; i++) f[i] = (uint8_t)toupper((unsigned char)nm[i]);
    wr32(&f[16], n); wr16(&f[20], s.rate); wr16(&f[22], s.pitch); wr16(&f[24], 0);
    f[26] = (uint8_t)s.replay;
    wr32(&f[28], s.end ? s.end : n); wr32(&f[32], s.start); wr32(&f[36], s.loopLen);
    wr32(&f[40], 0x4E00B6F4u + 0x14u * index); wr32(&f[54], dataPtr);
    for (uint32_t i = 0; i < half; i++) {
        uint32_t a = s.data[i] & 0xFFF, b = s.data[half + i] & 0xFFF;
        wr16(&f[60 + 2 * i], (a << 4) | (b & 0xF));
        f[60 + 2 * half + i] = (uint8_t)(b >> 4);
    }
    return f;
}

// Program file: 38-byte header (byte 23 = number of keygroups) then 70 bytes per
// keygroup. Only fields confirmed by comparing real files are decoded; the rest
// keep S950 defaults. See docs/DISK_FORMAT.md §4.
bool decodeProgramFile(const std::vector<uint8_t>& f, Program& p) {
    if (f.size() < 108) return false;
    p.name = trimName(f.data());
    int nk = f[23];
    if (nk < 1 || 38 + 70 * (size_t)nk > f.size()) nk = (int)((f.size() - 38) / 70);
    p.keygroups.clear();
    for (int k = 0; k < nk; k++) {
        const uint8_t* g = &f[38 + 70 * k];
        Keygroup kg;
        kg.hiKey = g[0]; kg.loKey = g[1]; kg.velSwitch = g[2];
        kg.amp = {g[3], g[4], g[5], g[6]};
        kg.velFilter = g[7]; kg.keyFilter = g[8]; kg.velLoudness = g[11];
        kg.filter = g[14]; kg.loudness = (int)g[15] - 64;
        // Keygroups saved by an S900 have byte 38 = 0 (S950 writes 32 or 64) and no
        // filter value (byte 14 = 0). Play them open, at loudness 0 (ASSUMED).
        if (g[38] == 0) { kg.filter = 99; kg.loudness = 0; }
        kg.softSample = trimName(g + 24);
        kg.vcf = {g[34], g[35], g[36], g[37]};
        kg.vcfAmount = std::clamp((int)(int8_t)g[23], -50, 50);         // matches S1000 ENV2>FILT of the same programs
        int tune16 = (int16_t)(g[42] | (g[43] << 8));                     // transpose + fine, 1/16 semitone
        kg.transpose = tune16 / 16; kg.fine = tune16 % 16;
        kg.loudSample = trimName(g + 47);
        kg.loudSample.erase(0, kg.loudSample.find_first_not_of(' ') == std::string::npos ? kg.loudSample.size() : kg.loudSample.find_first_not_of(' '));
        if (kg.loudSample == "SAMPLE") kg.loudSample.clear();   // "  SAMPLE" placeholder = none
        if (kg.loKey > kg.hiKey) std::swap(kg.loKey, kg.hiKey);
        p.keygroups.push_back(kg);
    }
    return !p.keygroups.empty();
}

Sample factoryTone() {
    Sample s; s.name = "TONE"; s.rate = kToneRate; s.pitch = kTonePitch; s.replay = 'L';
    s.data.assign(kToneData, kToneData + kToneLen);
    s.start = 0; s.end = kToneLen; s.loopLen = kToneLoopLen;
    return s;
}

Program factoryToneProgram() {
    Program p;
    decodeProgramFile(std::vector<uint8_t>(kTonePrgrm, kTonePrgrm + 108), p);
    return p;
}
} // namespace s950
