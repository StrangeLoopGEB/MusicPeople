// voices.h - the voices Loulie Jean can sing with.
//
// Formant tables for the human voices are the CHANT / Csound FOF data, in the
// vowel order of the Vowel knob: oo oh ah eh ee. The Monk table is MonkSynth's
// (MIT licence, see LICENSE-monksynth.txt): three equal formants with narrow
// bandwidths, plus its two high "breath" partials.
#pragma once
namespace loulie {

enum VoiceId {
  V_SOPRANO, V_MEZZO, V_ALTO, V_TREBLE, V_COUNTERTENOR, V_TENOR, V_BASS,
  V_MONK, V_THROAT, V_BAGPIPES, V_SMALLPIPES, V_COUNT  // add new voices at the end: songs store the number
};
inline bool IsPipes(int voice) { return voice == V_BAGPIPES || voice == V_SMALLPIPES; }
enum Style { STYLE_WESTERN = 0, STYLE_INDIAN = 1, STYLE_MIDEAST = 2 };

struct VowelData { float f[5], db[5], bw[5]; };

struct VoiceDef {
  const char* name;
  VowelData v[5];      // oo oh ah eh ee
  float size;          // formant frequency multiplier
  float female;        // 0..1: how much of the "singer's formant" lift the Western style adds
  float grain;         // FOF grain length, seconds (long for low voices)
  float trim_db;       // loudness matching between voices, measured with tests/loulie_test
  float vib;           // vibrato depth multiplier
  int transpose;       // semitones added to the key played
  int pad_low;         // lowest MIDI note of the XY pad (it spans two octaves)
};

#define LOULIE_SOPRANO { \
    {{325, 700, 2700, 3800, 4950}, {0, -16, -35, -40, -60}, {50, 60, 170, 180, 200}}, \
    {{450, 800, 2830, 3800, 4950}, {0, -11, -22, -22, -50}, {70, 80, 100, 130, 135}}, \
    {{800, 1150, 2900, 3900, 4950}, {0, -6, -32, -20, -50}, {80, 90, 120, 130, 140}}, \
    {{350, 2000, 2800, 3600, 4950}, {0, -20, -15, -40, -56}, {60, 100, 120, 150, 200}}, \
    {{270, 2140, 2950, 3900, 4950}, {0, -12, -26, -26, -44}, {60, 90, 100, 120, 120}}}
// Halfway between the soprano and alto tables, as on the pedal
#define LOULIE_MEZZO { \
    {{325, 700, 2615, 3650, 4950}, {0, -14, -32.5f, -40, -62}, {50, 60, 170, 180, 200}}, \
    {{450, 800, 2830, 3650, 4950}, {0, -10, -19, -25, -52.5f}, {70, 80, 100, 130, 135}}, \
    {{800, 1150, 2850, 3700, 4950}, {0, -5, -26, -28, -55}, {80, 90, 120, 130, 140}}, \
    {{375, 1800, 2750, 3450, 4950}, {0, -22, -22.5f, -37.5f, -58}, {60, 90, 120, 150, 200}}, \
    {{310, 1920, 2825, 3800, 4950}, {0, -16, -28, -31, -52}, {55, 95, 110, 135, 160}}}
#define LOULIE_ALTO { \
    {{325, 700, 2530, 3500, 4950}, {0, -12, -30, -40, -64}, {50, 60, 170, 180, 200}}, \
    {{450, 800, 2830, 3500, 4950}, {0, -9, -16, -28, -55}, {70, 80, 100, 130, 135}}, \
    {{800, 1150, 2800, 3500, 4950}, {0, -4, -20, -36, -60}, {80, 90, 120, 130, 140}}, \
    {{400, 1600, 2700, 3300, 4950}, {0, -24, -30, -35, -60}, {60, 80, 120, 150, 200}}, \
    {{350, 1700, 2700, 3700, 4950}, {0, -20, -30, -36, -60}, {50, 100, 120, 150, 200}}}
#define LOULIE_COUNTERTENOR { \
    {{370, 630, 2750, 3000, 3400}, {0, -20, -23, -30, -34}, {40, 60, 100, 120, 120}}, \
    {{430, 820, 2700, 3000, 3300}, {0, -10, -26, -22, -34}, {40, 80, 100, 120, 120}}, \
    {{660, 1120, 2750, 3000, 3350}, {0, -6, -23, -24, -38}, {80, 90, 120, 130, 140}}, \
    {{440, 1800, 2700, 3000, 3300}, {0, -14, -18, -20, -20}, {70, 80, 100, 120, 120}}, \
    {{270, 1850, 2900, 3350, 3590}, {0, -24, -24, -36, -36}, {40, 90, 100, 120, 120}}}
#define LOULIE_TENOR { \
    {{350, 600, 2700, 2900, 3300}, {0, -20, -17, -14, -26}, {40, 60, 100, 120, 120}}, \
    {{400, 800, 2600, 2800, 3000}, {0, -10, -12, -12, -26}, {40, 80, 100, 120, 120}}, \
    {{650, 1080, 2650, 2900, 3250}, {0, -6, -7, -8, -22}, {80, 90, 120, 130, 140}}, \
    {{400, 1700, 2600, 3200, 3580}, {0, -14, -12, -14, -20}, {70, 80, 100, 120, 120}}, \
    {{290, 1870, 2800, 3250, 3540}, {0, -15, -18, -20, -30}, {40, 90, 100, 120, 120}}}
#define LOULIE_BASS { \
    {{350, 600, 2400, 2675, 2950}, {0, -20, -32, -28, -36}, {40, 80, 100, 120, 120}}, \
    {{400, 750, 2400, 2600, 2900}, {0, -11, -21, -20, -40}, {40, 80, 100, 120, 120}}, \
    {{600, 1040, 2250, 2450, 2750}, {0, -7, -9, -9, -20}, {60, 70, 110, 120, 130}}, \
    {{400, 1620, 2400, 2800, 3100}, {0, -12, -9, -12, -18}, {40, 80, 100, 120, 120}}, \
    {{250, 1750, 2600, 3050, 3340}, {0, -30, -16, -22, -28}, {60, 90, 100, 120, 120}}}
#define LOULIE_MONK { \
    {{280, 600, 2240, 3802, 4951}, {0, 0, 0, -6, -6}, {33, 48, 63, 175, 150}}, \
    {{450, 800, 2830, 3802, 4951}, {0, 0, 0, -6, -6}, {33, 48, 63, 175, 150}}, \
    {{800, 1150, 2900, 3802, 4951}, {0, 0, 0, -6, -6}, {33, 48, 63, 175, 150}}, \
    {{350, 2000, 2800, 3802, 4951}, {0, 0, 0, -6, -6}, {33, 48, 63, 175, 150}}, \
    {{270, 2140, 2950, 3802, 4951}, {0, 0, 0, -6, -6}, {33, 48, 63, 175, 150}}}

static const VoiceDef kVoices[V_COUNT] = {
    {"Soprano", LOULIE_SOPRANO, 1.0f, 1.0f, 0.016f, 0.0f, 1.0f, 0, 60},
    {"Mezzo", LOULIE_MEZZO, 1.0f, 1.0f, 0.016f, 0.0f, 1.0f, 0, 57},
    {"Alto", LOULIE_ALTO, 1.0f, 0.8f, 0.016f, 0.0f, 1.0f, 0, 53},
    {"Treble", LOULIE_SOPRANO, 1.1f, 0.0f, 0.016f, 0.0f, 0.45f, 0, 60},
    {"Countertenor", LOULIE_COUNTERTENOR, 1.0f, 0.0f, 0.018f, 0.0f, 0.9f, 0, 53},
    {"Tenor", LOULIE_TENOR, 1.0f, 0.0f, 0.020f, 0.0f, 1.0f, 0, 48},
    {"Bass", LOULIE_BASS, 1.0f, 0.0f, 0.024f, 0.0f, 0.9f, 0, 36},
    {"Monk", LOULIE_MONK, 1.0f, 0.0f, 0.020f, -1.5f, 0.8f, 0, 36},
    {"Throat Singer", LOULIE_BASS, 1.0f, 0.0f, 0.045f, 0.0f, 0.25f, -12, 48},
    {"Highland Pipes", LOULIE_BASS, 1.0f, 0.0f, 0.016f, -2.5f, 0.0f, 0, 65},
    {"Smallpipes", LOULIE_BASS, 1.0f, 0.0f, 0.016f, -1.5f, 0.0f, 0, 62},
};

}  // namespace loulie
