// Disk containers: S950 hard-disk images, S900/S950 floppy images (.AKAI) and
// S1000/S3000 hard disks / CD-ROM images (.iso). Plus the S1000 file decoders.
// Formats: docs/DISK_FORMAT.md.
#include "s950/S950.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>

namespace s950 {

static uint32_t rd16(const uint8_t* p) { return p[0] | (p[1] << 8); }
static uint32_t rd24(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16); }
static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

static std::string asciiName(const uint8_t* p, int n = 10) {
    std::string s(reinterpret_cast<const char*>(p), n);
    while (!s.empty() && (s.back() == ' ' || s.back() == 0)) s.pop_back();
    return s;
}
static bool isAsciiName(const uint8_t* p, int n = 10) {
    for (int i = 0; i < n; i++) if (p[i] != 0 && (p[i] < 32 || p[i] > 126)) return false;
    return p[0] >= 32;
}
// Akai S1000 character set: 0-9, space, A-Z, # + - .
static const char kAkaiChars[] = "0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ#+-.";
static bool isAkaiName(const uint8_t* p, int n = 12) {
    for (int i = 0; i < n; i++) if (p[i] > 40) return false;
    return true;
}
static std::string akaiName(const uint8_t* p, int n = 12) {
    std::string s;
    for (int i = 0; i < n; i++) s += p[i] <= 40 ? kAkaiChars[p[i]] : '?';
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

const char* diskKindName(DiskKind k) {
    switch (k) {
    case DiskKind::S950HardDisk: return "S950 hard disk";
    case DiskKind::S900Floppy: return "S900/S950 floppy";
    case DiskKind::S1000Disk: return "S1000/S3000 disk or CD";
    }
    return "?";
}

// Random-access reader (images can be several GB).
struct Image {
    std::ifstream f; uint64_t size = 0;
    bool open(const std::string& p) {
        f.open(p, std::ios::binary);
        if (!f) return false;
        f.seekg(0, std::ios::end); size = (uint64_t)f.tellg(); f.seekg(0);
        return true;
    }
    bool read(uint64_t off, void* dst, size_t n) {
        if (off + n > size) return false;
        f.seekg((std::streamoff)off); f.read(reinterpret_cast<char*>(dst), (std::streamsize)n);
        return (size_t)f.gcount() == n;
    }
    std::vector<uint8_t> read(uint64_t off, size_t n) {
        std::vector<uint8_t> v(n, 0);
        if (!read(off, v.data(), n)) v.clear();
        return v;
    }
};

// ----------------------------------------------------------- S950 hard disk
static bool tryS950HardDisk(Image& im, DiskLibrary& lib) {
    const size_t BLK = 8192;
    if (im.size < 4 * BLK || im.size % BLK) return false;
    auto b0 = im.read(0, BLK), fatRaw = im.read(BLK, 2 * BLK);
    if (b0.empty() || fatRaw.empty() || b0[0] == 0 || !isAsciiName(&b0[0])) return false;
    const uint64_t nb = im.size / BLK;
    auto fat = [&](uint64_t b) -> uint32_t { return 2 * b + 1 < fatRaw.size() ? rd16(&fatRaw[2 * b]) : 0x8000; };
    for (size_t j = 0; j + 12 <= BLK; j += 12) {
        const uint8_t* v = &b0[j];
        if (v[0] == 0) break;
        if (!isAsciiName(v)) return lib.volumes.size() > 0;
        uint64_t vb = rd16(v + 10);
        if (vb < 4 || vb >= nb) continue;
        DiskVolume vol; vol.name = asciiName(v);
        auto dir = im.read(vb * BLK, BLK);
        for (size_t i = 0; i + 24 <= BLK; i += 24) {
            const uint8_t* e = &dir[i];
            if (e[0] == 0 || !isAsciiName(e)) continue;
            DiskFile df; df.name = asciiName(e); df.type = (char)e[16]; df.size = rd24(e + 17);
            df.chunkSize = BLK; df.format = FileFormat::S900;
            uint64_t b = rd16(e + 20);
            for (uint64_t guard = 0; guard < nb && df.chunks.size() * BLK < df.size; guard++) {
                if (b < 4 || b >= nb) break;
                df.chunks.push_back(b * BLK);
                uint32_t nx = fat(b);
                if ((nx & 0x8000) || nx == 0) break;
                b = nx;
            }
            vol.files.push_back(std::move(df));
        }
        lib.volumes.push_back(std::move(vol));
    }
    return !lib.volumes.empty();
}

// ------------------------------------------------------------ S900 floppy
// 1 KB blocks; directory of 64 x 24-byte entries at 0; FAT (u16 per block) at 0x600.
static bool tryS900Floppy(Image& im, DiskLibrary& lib, const std::string& stem) {
    const size_t BLK = 1024;
    if (im.size != 819200 && im.size != 1638400) return false;
    const uint32_t nb = (uint32_t)(im.size / BLK);
    auto hdr = im.read(0, 0x600 + 2 * nb);
    if (hdr.empty()) return false;
    DiskVolume vol; vol.name = stem;
    int bad = 0;
    for (int i = 0; i < 64; i++) {
        const uint8_t* e = &hdr[24 * i];
        if (e[0] == 0) continue;
        if (!isAsciiName(e)) { bad++; continue; }
        DiskFile df; df.name = asciiName(e); df.type = (char)e[16]; df.size = rd24(e + 17);
        df.chunkSize = BLK; df.format = FileFormat::S900;
        if (df.type == 0) continue;                       // deleted entry
        uint32_t b = rd16(e + 20);
        for (uint32_t guard = 0; guard < nb && df.chunks.size() * BLK < df.size; guard++) {
            if (b < 4 || b >= nb) break;
            df.chunks.push_back((uint64_t)b * BLK);
            uint32_t nx = rd16(&hdr[0x600 + 2 * b]);
            if ((nx & 0x8000) || nx == 0) break;
            b = nx;
        }
        vol.files.push_back(std::move(df));
    }
    if (vol.files.empty() || bad > 4) return false;
    lib.volumes.push_back(std::move(vol));
    return true;
}

// ------------------------------------------------------- S1000 / S3000 disk
// Partitions of up to ~60 MB, 8 KB blocks. Partition header: u16 size in blocks,
// 100 volume entries of 16 bytes at 0xCA (name[12] Akai charset, u16 type, u16
// start block), FAT u16 per block at 0x70A (0x4000 = system, 0xC000 = end).
static const size_t S1K_BLK = 8192;
static bool validS1000Partition(const std::vector<uint8_t>& h, uint32_t& psz) {
    if (h.size() < 0x70A + 8) return false;
    psz = rd16(&h[0]);
    if (psz < 8 || psz > 30720) return false;
    static const uint8_t tag[] = {0x05, 0x0d, 0x0a, 0x1a, 0x0f, 0x27};
    bool tagged = std::memcmp(&h[4], tag, sizeof tag) == 0;
    int used = 0;
    for (int k = 0; k < 100; k++) {
        const uint8_t* e = &h[0xCA + 16 * k];
        uint32_t t = rd16(e + 12), st = rd16(e + 14);
        if (t == 0) continue;
        if (!isAkaiName(e) || st >= psz) return false;
        used++;
    }
    return tagged || used > 0;
}

static void readS1000Partition(Image& im, uint64_t off, uint32_t psz, char letter, DiskLibrary& lib) {
    auto h = im.read(off, 0x70A + 2 * (size_t)psz);
    if (h.empty()) return;
    auto fat = [&](uint32_t b) -> uint32_t { return rd16(&h[0x70A + 2 * b]); };
    for (int k = 0; k < 100; k++) {
        const uint8_t* e = &h[0xCA + 16 * k];
        uint32_t t = rd16(e + 12), st = rd16(e + 14);
        if (t == 0 || st == 0 || st >= psz) continue;
        DiskVolume vol; vol.name = std::string(1, letter) + ": " + akaiName(e);
        std::vector<uint8_t> dir = im.read(off + (uint64_t)st * S1K_BLK, S1K_BLK);
        uint32_t nxt = fat(st) & 0x3FFF;                      // S3000 volumes can use a second directory block
        if (nxt && nxt < psz && nxt != st) { auto d2 = im.read(off + (uint64_t)nxt * S1K_BLK, S1K_BLK); dir.insert(dir.end(), d2.begin(), d2.end()); }
        const size_t maxEntries = (t == 3) ? 510 : 126;
        for (size_t i = 0; i < maxEntries && 24 * i + 24 <= dir.size(); i++) {
            const uint8_t* fe = &dir[24 * i];
            uint8_t ty = fe[16];
            bool sample = (ty == 0x73 || ty == 0xF3), program = (ty == 0x70 || ty == 0xF0);
            if (!isAkaiName(fe) || ty == 0) continue;
            DiskFile df; df.name = akaiName(fe); df.size = rd24(fe + 17); df.format = FileFormat::S1000;
            df.type = sample ? 'S' : program ? 'P' : (char)ty; df.chunkSize = S1K_BLK;
            if (df.size == 0) continue;
            uint32_t b = rd16(fe + 20);
            for (uint32_t guard = 0; guard < psz && df.chunks.size() * S1K_BLK < df.size; guard++) {
                if (b == 0 || b >= psz) break;
                df.chunks.push_back(off + (uint64_t)b * S1K_BLK);
                uint32_t nx = fat(b);
                if ((nx & 0xC000) == 0xC000 || nx == 0) break;
                b = nx & 0x3FFF;
            }
            if (df.chunks.empty()) continue;
            vol.files.push_back(std::move(df));
        }
        lib.volumes.push_back(std::move(vol));
    }
}

static bool tryS1000Disk(Image& im, DiskLibrary& lib) {
    // Partitions normally follow each other from offset 0, but images can contain
    // gaps or several disks, so every 8 KB boundary is checked.
    std::vector<uint8_t> h(0x70A + 8);
    char letter = 'A'; int found = 0;
    for (uint64_t off = 0; off + h.size() <= im.size; ) {
        uint32_t psz = 0;
        if (im.read(off, h.data(), h.size()) && validS1000Partition(h, psz)) {
            size_t before = lib.volumes.size();
            readS1000Partition(im, off, psz, letter, lib);
            found++;
            letter = letter == 'Z' ? 'a' : (char)(letter + 1);
            (void)before;
            off += (uint64_t)psz * S1K_BLK;
            continue;
        }
        off += S1K_BLK;
    }
    return found > 0;
}

DiskLibrary openDisk(const std::string& path, std::string* error) {
    DiskLibrary lib; lib.path = path;
    Image im;
    if (!im.open(path)) { if (error) *error = "cannot open " + path; return lib; }
    std::string stem = path.substr(path.find_last_of("/\\") + 1);
    stem = stem.substr(0, stem.find_last_of('.'));
    if (tryS900Floppy(im, lib, stem)) { lib.kind = DiskKind::S900Floppy; return lib; }
    lib.volumes.clear();
    if (tryS950HardDisk(im, lib)) { lib.kind = DiskKind::S950HardDisk; return lib; }
    lib.volumes.clear();
    if (tryS1000Disk(im, lib)) { lib.kind = DiskKind::S1000Disk; return lib; }
    lib.volumes.clear();
    if (error) *error = "not a recognised Akai S900/S950/S1000 disk image";
    return lib;
}

bool loadFileBytes(const std::string& imagePath, DiskFile& f) {
    if (!f.bytes.empty() || f.size == 0) return !f.bytes.empty();
    Image im;
    if (!im.open(imagePath)) return false;
    f.bytes.reserve(f.size);
    for (uint64_t c : f.chunks) {
        size_t take = std::min<size_t>(f.chunkSize, f.size - f.bytes.size());
        auto part = im.read(c, take);
        if (part.size() != take) return false;
        f.bytes.insert(f.bytes.end(), part.begin(), part.end());
        if (f.bytes.size() >= f.size) break;
    }
    return f.bytes.size() == f.size;
}

std::vector<DiskVolume> readDiskImage(const std::string& path, std::string* error) {
    DiskLibrary lib = openDisk(path, error);
    for (auto& v : lib.volumes) for (auto& f : v.files) loadFileBytes(path, f);
    return lib.volumes;
}

// ------------------------------------------------------------ S1000 files
// Sample: 150-byte header (S3000: 192), then 16-bit little-endian signed data.
//   0 0x03, 1 bandwidth, 2 root key, 3 name[12], 15 0x80, 16 number of loops,
//   17 first loop, 19 play mode (0 loop in release, 1 loop until release, 2 no loop,
//   3 play to end), 20 tune (s16, 1/256 semitone; includes 12*log2(rate/44100)),
//   26 length u32, 30 start u32, 34 end u32, 38 loop 1 (at u32 = loop end, fine u16,
//   length u32, time u16) ... 8 loops of 12 bytes, 138 sample rate u16.
bool decodeS1000Sample(const std::vector<uint8_t>& f, Sample& s) {
    if (f.size() < 150 || f[0] != 0x03) return false;
    const size_t hdr = (f.size() >= 192 && rd32(&f[26]) * 2 + 192 == f.size()) ? 192 : 150;
    uint32_t n = rd32(&f[26]);
    if (hdr + (size_t)n * 2 > f.size()) n = (uint32_t)((f.size() - hdr) / 2);
    s.name = akaiName(&f[3]);
    s.rate = (int)rd16(&f[138]);
    if (s.rate < 1000) s.rate = f[1] ? 44100 : 22050;
    const int rkey = f[2];
    const int tune = (int16_t)rd16(&f[20]);
    // The S1000 plays everything as if at 44.1 kHz; the tune field carries the rate
    // difference. Pitch the S950 way: clock = rate x 2^((note - root)/12).
    double eff = 44100.0 * std::pow(2.0, tune / 3072.0);
    double rootSemis = rkey - 12.0 * std::log2(eff / s.rate);
    s.pitch = (int)std::lround(rootSemis * 16.0);
    s.data.resize(n + (n & 1));
    for (uint32_t i = 0; i < n; i++) {
        int16_t v = (int16_t)rd16(&f[hdr + 2 * i]);
        s.data[i] = (int16_t)(v >> 4);                    // top 12 bits, as the S950 loads them
    }
    if (n & 1) s.data[n] = 0;
    s.start = std::min<uint32_t>(rd32(&f[30]), n);
    uint32_t end = rd32(&f[34]); if (end == 0 || end > n) end = n;
    const int lnum = f[16], mode = f[19];
    const uint8_t* L = &f[38 + 12 * std::min<int>(f[17], 7)];
    uint32_t at = rd32(L), len = rd32(L + 6);
    if (lnum > 0 && (mode == 0 || mode == 1) && len > 0 && at <= n && len <= at) {
        s.replay = 'L'; s.end = at; s.loopLen = len;
    } else {
        s.replay = 'O'; s.end = end; s.loopLen = 0;
    }
    if (s.start >= s.end) s.start = 0;
    return true;
}

// Program: header (150 bytes; S3000 192) with byte 42 = number of keygroups and
// bytes 1-2 = address of the first keygroup; keygroups of 150 (192) bytes, each with
// up to 4 velocity zones. Translated to S950 keygroups (soft/loud sample).
bool decodeS1000Program(const std::vector<uint8_t>& f, Program& p) {
    if (f.size() < 150 || f[0] != 0x01) return false;
    p.name = akaiName(&f[3]);
    p.keygroups.clear();
    const int velLoud = std::clamp((int)f[26], 0, 99);
    int nk = f[42];
    // Keygroups follow the header back to back (the address fields are S1000 RAM
    // addresses, not file offsets). S3000 programs use 192-byte blocks.
    const size_t blk = (f.size() == 192 + 192 * (size_t)nk) ? 192 : 150;
    size_t addr = blk;
    for (int k = 0; k < nk && addr + 150 <= f.size() && f[addr] == 0x02; k++, addr += blk) {
        const uint8_t* g = &f[addr];
        Keygroup kg;
        kg.loKey = g[3]; kg.hiKey = g[4];
        double semis = (int8_t)g[6] + g[5] / 256.0;
        kg.filter = std::clamp((int)g[7], 0, 99);
        kg.keyFilter = std::clamp((int)std::lround(g[8] * 50.0 / 12.0), 0, 99);   // S1000 key follow 12 = 1:1 (ASSUMED)
        kg.velFilter = std::clamp((int)(int8_t)g[9], 0, 99);
        kg.vcfAmount = std::clamp((int)(int8_t)g[11], -50, 50);
        kg.amp = {g[12], g[13], g[14], g[15]};
        kg.vcf = {g[20], g[21], g[22], g[23]};
        kg.velLoudness = velLoud;
        // velocity zones: name[12], lo vel, hi vel, tune (2), loudness, filter, pan, mode ...
        struct Zone { std::string name; int lo, hi; double tune; int loud, filt; };
        std::vector<Zone> zones;
        for (int z = 0; z < 4; z++) {
            const uint8_t* zp = g + 34 + 24 * z;
            std::string nm = akaiName(zp);
            if (nm.empty()) continue;
            zones.push_back({nm, zp[12], zp[13], (int8_t)zp[15] + zp[14] / 256.0, (int8_t)zp[16], (int8_t)zp[17]});
        }
        if (!zones.empty()) {
            std::sort(zones.begin(), zones.end(), [](const Zone& a, const Zone& b) { return a.lo < b.lo; });
            kg.softSample = zones[0].name;
            semis += zones[0].tune;
            kg.loudness = std::clamp(zones[0].loud, -50, 50);
            kg.filter = std::clamp(kg.filter + zones[0].filt, 0, 99);
            if (zones.size() > 1) { kg.loudSample = zones[1].name; kg.velSwitch = std::clamp(zones[1].lo, 1, 128); }
            else { kg.loudSample.clear(); kg.velSwitch = 128; }
            double t16 = std::round(semis * 16.0);
            kg.transpose = (int)(t16 / 16); kg.fine = (int)t16 % 16;
            if (kg.loKey > kg.hiKey) std::swap(kg.loKey, kg.hiKey);
            p.keygroups.push_back(kg);
        }
    }
    return !p.keygroups.empty();
}

bool decodeSample(const DiskFile& f, Sample& s) {
    return f.format == FileFormat::S1000 ? decodeS1000Sample(f.bytes, s) : decodeSampleFile(f.bytes, s);
}
bool decodeProgram(const DiskFile& f, Program& p) {
    return f.format == FileFormat::S1000 ? decodeS1000Program(f.bytes, p) : decodeProgramFile(f.bytes, p);
}
} // namespace s950
