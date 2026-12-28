// Start / end / loop / slice points of a sample, as edited in the wave display.
// Plain C++ (no JUCE) so the stage chain and its tests can use it.
// Positions are fractions of the sample length (0..1), so they survive edits that
// change the length (half bandwidth, stretch).
#pragma once
#include "s950/S950.h"
#include <cstddef>
#include <utility>
#include <array>
#include <string>
#include <vector>

namespace s950ui {

struct SamplePoints {
    double start = 0.0, end = 1.0;     // play region
    bool loopOn = false;
    double loop = 0.0;                 // loop start; as on the S950 the loop runs from here to END
    std::vector<double> slices;        // slice markers between start and end (sorted)

    // Points that reproduce a sample's own start/end/loop.
    static SamplePoints fromSample(const s950::Sample& s);
    bool isFull() const { return start <= 0 && end >= 1 && !loopOn && slices.empty(); }
};

size_t toIndex(double frac, size_t n);
// Regions [a, b) in samples: one per slice (empty if there are no slice markers).
std::vector<std::pair<size_t, size_t>> sliceRanges(const SamplePoints& p, size_t n);
// Apply start/end/loop to a sample. trimData = cut the data to start..end (the
// result then starts at 0); otherwise only the sample's start/end/loop fields change.
void applyPoints(const SamplePoints& p, s950::Sample& s, bool trimData);
// One sample per slice, named <base>01, <base>02 ... (max 10 characters).
std::vector<s950::Sample> makeSlices(const SamplePoints& p, const s950::Sample& s);
// Slice markers: n equal parts of start..end, or at detected transients.
std::vector<double> equalSlices(const SamplePoints& p, int parts);
std::vector<double> detectTransients(const SamplePoints& p, const s950::Sample& s, double sensitivity /*0..1*/);
// Pitch of the sample between start and end (YIN, on several windows after the attack).
// Returns the MIDI note as a fraction (60 = C3, 69 = A3 = 440 Hz), or -1 if there is no
// clear pitch (drums, noise). *clarity (optional): 0..1, how periodic the sound is.
double detectPitchNote(const SamplePoints& p, const s950::Sample& s, double* clarity = nullptr);
// What the sample is musically, between start and end:
//   Note  - one clear pitch (detectPitchNote)
//   Chord - one steady chord: root, type ("C minor 7"), root note with its octave and tuning
//   Key   - harmony that changes (a loop, a phrase): the most likely major or minor key
//   None  - no clear pitch or key (drums, noise)
// Method: a 12-bin chroma (how strong each note name is) from spectral peaks, with the
// sample's tuning measured first; chords by template matching, keys by correlation with
// the Krumhansl-Kessler key profiles.
struct HarmonyGuess {
    enum Kind { None, Note, Chord, Key } kind = None;
    double note = -1;          // Note: MIDI note (fraction); Chord: root with its octave; Key: tonic (pitch class)
    int rootPc = -1;           // 0 = C ... 11 = B
    std::string name;          // "C#3 +12 cents", "A minor 7", "D major"
    double confidence = 0;     // 0..1
    double tuningCents = 0;    // how far the sample is from A = 440 tuning
};
HarmonyGuess analyseHarmony(const SamplePoints& p, const s950::Sample& s);
std::array<double, 12> chromaOf(const SamplePoints& p, const s950::Sample& s, size_t from, size_t to, double tuningCents);

// Tempo of a loop lasting `seconds` with `beats` beats; beats <= 0 guesses 4/8/16/32...
// so that the tempo lands in 85..175 BPM (written to *used).
double loopTempo(double seconds, int beats, int* used);
// Nearest rising zero crossing within +-radius samples.
size_t snapToZero(const std::vector<int16_t>& d, size_t idx, size_t radius = 400);
} // namespace s950ui
