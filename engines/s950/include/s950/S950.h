// S950 emulation core — public API.
// Portable C++17, no dependencies. Used by the VST3 plugin (plugin/) and the
// command-line renderer (tools/s950render.cpp).
//
// Every number used by the model is documented in docs/MODEL_SPEC.md and comes
// from model/s950_model_params.json (measurements of a real S950, firmware 1.2).
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace s950 {

// ---------------------------------------------------------------- data model
struct Sample {
    std::string name;            // up to 10 chars, S950 character set
    std::vector<int16_t> data;   // 12-bit values, -2048..+2047
    int rate = 48000;            // Hz (S950 stores an integer)
    int pitch = 960;             // root pitch, 1/16 semitone units, 960 = C3 = MIDI 60
    char replay = 'O';           // 'O' one-shot, 'L' loop, 'A' alternating loop
    uint32_t start = 0;          // play start (samples)
    uint32_t end = 0;            // play end (exclusive)
    uint32_t loopLen = 0;        // loop = [end-loopLen, end)
    int loudness = 0;            // header loudness offset (not yet decoded, kept)
    uint32_t throughEnd = 0;     // plugin only, not saved: with EngineOptions::playThrough on, play on
                                 // past `end` up to here (a slice continuing into the rest of the break)
};

struct Envelope { int attack = 0, decay = 80, sustain = 99, release = 30; }; // S950 0..99 units

struct Keygroup {
    int loKey = 24, hiKey = 127;      // MIDI notes (S950 C0 = 24, G8 = 127)
    int velSwitch = 128;              // velocity >= this plays the loud sample (128 = never)
    std::string softSample = "TONE", loudSample;
    int filter = 99;                  // FILTER 0..99
    int keyFilter = 50;               // key tracking 0..99 (50 = 1 oct per oct)
    int velFilter = 10;               // velocity -> filter 0..99 (PROVISIONAL mapping)
    int velLoudness = 30;             // velocity -> loudness 0..99 (PROVISIONAL mapping)
    int loudness = 0;                 // -50..+50
    int transpose = 0;                // semitones
    int fine = 0;                     // 1/16 semitone
    Envelope amp{0, 80, 99, 30};
    Envelope vcf{20, 20, 20, 20};
    int vcfAmount = 0;                // -50..+50
    bool constPitch = false, oneShot = false;
};

struct Program {
    std::string name = "TONE#PRGRM";
    std::vector<Keygroup> keygroups{Keygroup{}};
};

// ------------------------------------------------------------- disk images
// Three container formats are read (docs/DISK_FORMAT.md):
//   S950HardDisk  ZuluSCSI / S950 hard-disk image (8 KB blocks, S900 file formats)
//   S900Floppy    S900/S950 floppy image, e.g. ".AKAI" files (1 KB blocks, 800 or 1600 blocks)
//   S1000Disk     S1000/S3000 hard disk, CD-ROM .iso or raw image: partitions A, B, ...
//                 holding volumes of S1000 (16-bit) samples and programs
// Opening a disk only lists it; file contents are read on demand (CD images are large).
enum class FileFormat { S900, S1000 };
enum class DiskKind { S950HardDisk, S900Floppy, S1000Disk };

struct DiskFile {
    std::string name;
    char type = 0;                       // 'S' sample, 'P' program, anything else = other file
    FileFormat format = FileFormat::S900;
    uint32_t size = 0;
    std::vector<uint64_t> chunks;        // byte offsets of the file's blocks in the image
    uint32_t chunkSize = 0;
    std::vector<uint8_t> bytes;          // filled by loadFileBytes()
};
struct DiskVolume { std::string name; std::vector<DiskFile> files; };
struct DiskLibrary { std::string path; DiskKind kind = DiskKind::S950HardDisk; std::vector<DiskVolume> volumes; };

DiskLibrary openDisk(const std::string& path, std::string* error = nullptr);
bool loadFileBytes(const std::string& imagePath, DiskFile& f);
const char* diskKindName(DiskKind k);

// Convenience: open and read every file (fine for 64 MB S950 images and floppies).
std::vector<DiskVolume> readDiskImage(const std::string& path, std::string* error = nullptr);

// Decode a file of either format into the S950 data model. S1000 samples are reduced
// to 12 bits (top 12 bits, as the S950 does when it loads them); S1000 programs are
// translated approximately (see docs/DISK_FORMAT.md section 6).
bool decodeSample(const DiskFile& f, Sample& out);
bool decodeProgram(const DiskFile& f, Program& out);
bool decodeSampleFile(const std::vector<uint8_t>& file, Sample& out);      // S900/S950 format
bool decodeProgramFile(const std::vector<uint8_t>& file, Program& out);    // S900/S950 format
bool decodeS1000Sample(const std::vector<uint8_t>& file, Sample& out);
bool decodeS1000Program(const std::vector<uint8_t>& file, Program& out);
std::vector<uint8_t> encodeSampleFile(const Sample& s, int indexInVolume, uint32_t dataPtr);

// The factory TONE sound and TONE#PRGRM (embedded, captured from the user's S950).
Sample factoryTone();
Program factoryToneProgram();

// ------------------------------------------------------------ record stage
// Simulates sampling audio into the S950 (offline). `in` is mono float audio at
// `inRate` with 1.0 = 0 dBFS at the sampler input as measured through the RME
// interface. recLevelDb: gain relative to the REC LEVEL 1.5 reference used for
// all measurements (+5.6 at "3", ~+32 fully up).
struct RecordSettings {
    int bandwidth = 10000;      // Hz, S950 RECORD page (S950 default 10000, max 19200); rate = 2.5 x bandwidth
    double recLevelDb = 0.0;
    bool addNoise = true;       // 0.5 LSB rms + DC offset as measured
    uint32_t seed = 950;
};
Sample recordSample(const float* in, size_t n, double inRate, const RecordSettings& rs,
                    const std::string& name = "SAMPLE");

// Digital transfer (no S950 record stage): band-limited resample to `outRate`
// and quantise to 12 bits with clipping, as if the audio had been converted on a
// computer and loaded from disk. 1.0 = 12-bit full scale.
Sample digitalTransfer(const float* in, size_t n, double inRate, int outRate,
                       const std::string& name = "SAMPLE");

// ------------------------------------------------------------ sample edits
// All match measured S950 behaviour (docs/MODEL_SPEC.md §7). Return false if the
// S950 would refuse ("ENOUGH ALREADY").
bool editHalfBandwidth(Sample& s);
void editReverse(Sample& s);
Sample editSplice(const Sample& a, const Sample& b, int crossfade = 1000);
Sample editTogether(const Sample& a, const Sample& b);
void editCrossfadeLoop(Sample& s, uint32_t xfade = 32000);
Sample editStretch(const Sample& s, double percent, int dTime = 1000); // PROVISIONAL

// ------------------------------------------------------------ the engine
struct EngineOptions {
    bool authenticPitch = true;     // +2 c root, -4 c above root, octave fold above +19
    bool clockLeakage = true;       // MF6 clock tone at low cutoff
    bool noiseFloor = true;         // analogue hiss at the output
    double outputGainDb = 0.0;      // plugin trim; 0 dB => 12-bit full scale = -6 dBFS
    int pitchBendRange = 7;         // semitones (S950 MIDI page default)
    int masterTune = 0;             // MASTER TUNE, 1/16 semitone steps (PROVISIONAL range +-16)
    bool reverse = false;           // play backwards (not an S950 feature: a live control of
                                    // the plugin); can change while notes sound
    bool playThrough = false;       // samples with throughEnd play on past END (slices: into the
                                    // rest of the break); can change while notes sound
    // LFO (PROVISIONAL: shape, ranges and delay law are placeholders until the S950's own LFO
    // is measured; the S950 LFO is a triangle on pitch with speed, depth and delay).
    struct Lfo {
        enum Wave { Triangle, Sine, Square, SawUp, SawDown, Random } wave = Triangle;
        enum Dest { Pitch, Filter, Amp } dest = Pitch;
        double rateHz = 5.0;        // 0.05 .. 30 Hz
        int depth = 0;              // 0..99: pitch +-1 semitone, filter +-40 FILTER units, amp to -inf at 99
        int delay = 0;              // 0..99: wait then fade in, 0.05 s per unit (0..5 s)
        int wheel = 0;              // 0..99: added to depth by the mod wheel (CC 1) fully up
        bool keySync = true;        // restart with each note (off: one free-running LFO for all voices)
    } lfo;
};

// ---------------------------------------------------------------- effect
// "Through an S950", live: the record stage (input high-pass, anti-alias filter of the
// chosen bandwidth, 12-bit converter at 2.5 x bandwidth), optional half-bandwidth
// resampling, then playback at the original pitch through the zero-order-hold DAC, the
// MF6 filter (FILTER, with its clock leakage) and the fixed output filter.
// One instance per channel. Not part of the S950 itself: a convenience built from the
// same measured model (used by the Och Aye 950 FX plugin).
struct EffectSettings {
    double recLevelDb = 0.0;        // REC LEVEL re the knob at 1.5; 0 dBFS in = 12-bit full scale
    int bandwidth = 10000;          // 3000..19200 Hz (sample rate 2.5 x)
    int halfBand = 0;               // 0..3 times EDIT SAMPLE "half bandwidth" after sampling
    int filter = 99;                // MF6 FILTER 0..99
    bool converterNoise = true;     // ADC noise and DC offset
    bool clockLeakage = true;
    bool noiseFloor = true;
    double outputGainDb = 0.0;      // 0 dB: 12-bit full scale comes out at 0 dBFS
    double mix = 1.0;               // 0 = dry .. 1 = all S950
};

class Effect {
public:
    Effect();
    ~Effect();
    Effect(const Effect&) = delete;
    Effect& operator=(const Effect&) = delete;
    void prepare(double hostRate, int maxBlock);
    void reset();
    void set(const EffectSettings& s);
    void process(const float* in, float* out, int n);   // in and out may be the same buffer
    int latencySamples() const;                          // at the host rate
    double sampleRate() const;                           // the emulated S950 sample rate
private:
    struct Impl; Impl* d;
};

class Engine {
public:
    Engine();
    ~Engine();
    Engine(const Engine&) = delete; Engine& operator=(const Engine&) = delete;

    void prepare(double hostRate, int maxBlock);
    void setOptions(const EngineOptions& o);
    const EngineOptions& options() const;

    // Sample memory and current program. setSamples/setProgram are not realtime
    // safe; call them from the message thread with audio stopped or use the
    // plugin's double-buffer swap.
    void setSamples(std::vector<Sample> samples);
    void setProgram(const Program& p);
    const Program& program() const;
    const std::vector<Sample>& samples() const;
    Keygroup& editableKeygroup(size_t i);   // for parameter changes (applies on next note)

    void noteOn(int note, int velocity);
    void noteOff(int note);

    // Aye Track additions (realtime safe; the caller keeps the sample alive until kill() or the
    // note has ended). playSample fades out whatever this engine was playing and starts `s`.
    struct Region { uint32_t start = 0, end = 0, loopLen = 0, offset = 0; char replay = 'O'; bool reverse = false; };
    void playSample(const Sample* s, const Keygroup& kg, const Region& rg, int note, int velocity);
    void choke();                           // 3 ms fade of everything sounding
    void kill();                            // immediate silence, forgets the samples
    void pitchOffset(double semis);         // slides, arpeggios and glide on the sounding note
    Keygroup* soundingKeygroup();           // live parameters of the sounding note, or nullptr
    // Junglizer additions: turn the sounding note round, and find out where it is (false = silent).
    void turnRound(bool backwards);
    bool soundingPosition(uint32_t& pos) const;
    void allNotesOff();
    void pitchBend(int value14);            // 0..16383, 8192 centre
    void modWheel(int value7);              // stored (LFO not yet modelled)

    // Renders `n` frames, adding into nothing: overwrites outL/outR. Mono source,
    // duplicated to both channels. n <= maxBlock.
    void process(float* outL, float* outR, int n);

    int activeVoices() const;
    // Snapshot of the voices for displays (call from the audio thread, e.g. after process()).
    struct VoiceState { int note; int keygroup; std::string sample; uint32_t position; bool released; };
    int voiceStates(VoiceState* out, int max) const;
    int latencySamples() const;   // host-rate delay of the output (decimation filter)
private:
    struct Impl; Impl* d;
};

// Version of this build: "0.2.0 (build 2026-12-16 22:05)". The time is stamped on every build.
const char* versionString();

// helpers used by tools/tests
double filterUnitsToHz(double units);            // measured FILTER -> MF6 cutoff
// Playback speed relative to the sample's rate for a transposition of `semis`
// semitones from the root, including the measured pitch quirks when `authentic`.
double playbackRatio(double semis, bool authentic, double sampleRate);
double envelopeSeconds(int stage, int value);    // stage 0 A,1 D,2 R (PROVISIONAL)

} // namespace s950
