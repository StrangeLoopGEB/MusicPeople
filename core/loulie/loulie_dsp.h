// loulie_dsp.h - Strange Loop Loulie Jean: MIDI-played singing voice and bagpipe engine.
// Portable C++17 with no JUCE dependency, so it can be tested on its own.
//
// Grown from the Singing Pedal engine (singer_dsp.h, v3): the FOF voice, the
// three singing styles and the hall are the pedal's. What is new is everything
// a keyboard needs (note handling, envelopes, polyphony, choir), more voices,
// the echo, and two sets of pipes (Highland and Northumbrian).
//
//   MIDI / XY pad -> note slots (mono: note stack, poly: 8 slots)
//     slot -> style engine (scale snap, glide, ornaments) at 1 kHz
//          -> 1..8 singers, each: FOF voice + breath   (sung voices)
//                             or: additive chanter     (bagpipes)
//   drones (2 tenors + bass) ----------+
//   sum -> stereo echo -> hall -> volume -> out
#pragma once
#include <cmath>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <vector>
#include "voices.h"

namespace loulie {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float Clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float MidiToHz(float m) { return 440.0f * exp2f((m - 69.0f) * (1.0f / 12.0f)); }
inline float HzToMidi(float f) { return 69.0f + 12.0f * log2f(f * (1.0f / 440.0f)); }
inline float DbToAmp(float db) { return powf(10.0f, db * 0.05f); }
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float Coef(float tau, float rate) { return tau <= 0.0f ? 1.0f : 1.0f - expf(-1.0f / (tau * rate)); }
inline float SmoothStep(float x) { x = Clamp(x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }

struct Rng {
  uint32_t s = 0x12345678u;
  float Next() {  // uniform -1..1
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(int32_t)s * 4.656612873e-10f;
  }
};

// Smooth random curve in -1..1: cosine interpolation between random points
struct SmoothRandom {
  float a = 0, b = 0, t = 0, inc = 0;
  Rng rng;
  void Init(float period_s, float rate, uint32_t seed) {
    inc = 1.0f / (period_s * rate);
    rng.s = seed ? seed : 1u;
    a = 0; t = 0; b = rng.Next();
  }
  float Process() {
    t += inc;
    if (t >= 1.0f) { t -= 1.0f; a = b; b = rng.Next(); }
    return a + (b - a) * (0.5f - 0.5f * cosf(kPi * t));
  }
};

struct Biquad {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void LowPass(float f, float q, float sr) {
    f = fminf(f, 0.45f * sr);
    float w = kTwoPi * f / sr, c = cosf(w), al = sinf(w) / (2 * q), a0 = 1 + al;
    b0 = (1 - c) * 0.5f / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  void HighPass(float f, float q, float sr) {
    float w = kTwoPi * f / sr, c = cosf(w), al = sinf(w) / (2 * q), a0 = 1 + al;
    b0 = (1 + c) * 0.5f / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  float Process(float x) {
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

// ------------------------------------------------------------------ FOF voice
// Formant-wave-function synthesis, adapted from MonkSynth by Jonathan Taylor
// (MIT licence), after Rodet's CHANT, by way of the Singing Pedal: one short
// grain per pitch period, started at the exact fractional sample position.
class FofVoice {
 public:
  static constexpr int kNumF = 6, kLanes = 8;

  void Init(float sr) {
    sr_ = sr;
    int maxLen = (int)(0.050f * sr) + 8;
    int size = 256;
    while (size < maxLen + 8) size <<= 1;
    mask_ = size - 1;
    buf_.assign((size_t)size, 0.0f);
    g_.assign((size_t)maxLen, 0.0f);
    rel_win_.assign((size_t)maxLen, 1.0f);
    att_win_.assign((size_t)maxLen, 1.0f);
    len_ = 0; tex_ = -1; ph_ = 0; rp_ = 0;
    SetGrain(0.016f);
    SetAttack(0.003f);
    for (int i = 0; i < kLanes; i++) { f_[i] = 1000; bw_[i] = 100; a_[i] = 0; }
  }
  void SetGrain(float seconds) {
    int len = (int)(seconds * sr_);
    if (len == len_) return;
    len_ = len;
    int start = (int)(0.625f * len);
    for (int k = 0; k < len_; k++)
      rel_win_[(size_t)k] = k < start ? 1.0f : 0.5f + 0.5f * cosf(kPi * (float)(k - start) / (float)(len - start));
  }
  // Attack: shorter = wider formant skirts = brighter, more pressed
  void SetAttack(float tex) {
    if (fabsf(tex - tex_) < 0.00005f) return;
    tex_ = tex;
    att_len_ = std::max(2, std::min((int)(tex * sr_), len_ / 2));
    for (int k = 0; k < att_len_; k++) att_win_[(size_t)k] = 0.5f - 0.5f * cosf(kPi * (float)k / (float)att_len_);
  }
  void SetFormant(int i, float f, float bw, float amp) {
    f_[i] = Clamp(f, 50.0f, sr_ * 0.45f);
    bw_[i] = Clamp(bw, 15.0f, 2000.0f);
    a_[i] = amp;
  }
  float Process(float f0, float amp) {
    float inc = f0 / sr_;
    ph_ += inc;
    if (ph_ >= 1.0f) {
      ph_ -= 1.0f;
      odd_ = !odd_;
      if (amp > 1e-6f) AddGrain(ph_ / inc, odd_ ? amp * (1.0f - sub_) : amp);
    }
    float y = buf_[(size_t)rp_];
    buf_[(size_t)rp_] = 0.0f;
    rp_ = (rp_ + 1) & mask_;
    return y;
  }
  // Growl: every other pulse weaker, which adds a pitch one octave down. It is what
  // the false vocal folds do in kargyraa throat singing.
  void SetSub(float s) { sub_ = s; }
  void SetPhase(float p) { ph_ = p; }
  float Phase() const { return ph_; }

 private:
  void AddGrain(float frac, float amp) {
    // exact complex rotators, one lane per formant
    alignas(32) float mr[kLanes] = {}, mi[kLanes] = {}, zr[kLanes] = {}, zi[kLanes] = {};
    for (int i = 0; i < kNumF; i++) {
      if (fabsf(a_[i]) < 0.002f) continue;
      float w = kTwoPi * f_[i] / sr_, alpha = kPi * bw_[i] / sr_, d = expf(-alpha);
      mr[i] = d * cosf(w); mi[i] = d * sinf(w);
      float d0 = a_[i] * expf(-alpha * frac);
      zr[i] = d0 * cosf(w * frac); zi[i] = d0 * sinf(w * frac);
    }
    for (int k = 0; k < len_; k++) {
      float s = 0;
      for (int i = 0; i < kLanes; i++) s += zi[i];
      for (int i = 0; i < kLanes; i++) {
        float nr = zr[i] * mr[i] - zi[i] * mi[i];
        zi[i] = zr[i] * mi[i] + zi[i] * mr[i];
        zr[i] = nr;
      }
      g_[(size_t)k] = s * rel_win_[(size_t)k] * amp;
    }
    for (int k = 0; k < att_len_; k++) g_[(size_t)k] *= att_win_[(size_t)k];
    for (int k = 0, p = rp_; k < len_; k++, p = (p + 1) & mask_) buf_[(size_t)p] += g_[(size_t)k];
  }

  float sr_ = 48000, ph_ = 0, tex_ = -1, sub_ = 0;
  bool odd_ = false;
  int len_ = 0, att_len_ = 2, rp_ = 0, mask_ = 0;
  float f_[kLanes], bw_[kLanes], a_[kLanes];
  std::vector<float> buf_, g_, att_win_, rel_win_;
};

// ------------------------------------------------------------- reed pipe tone
// Exact, alias-free sum of up to 72 harmonics. Amplitudes ramp linearly over
// a control period; phases are fixed and slightly dispersed (keeps the reed's
// buzz without a towering peak).
class PipeTone {
 public:
  static constexpr int kMax = 72, L = 8;
  void Init(float sr) {
    sr_ = sr; ph_ = 0; n_ = 0;
    for (int k = 0; k < kMax; k++) {
      float th = -0.09f * (float)((k + 1) * (k + 1));
      cs_[k] = cosf(th); sn_[k] = sinf(th);
      c_[k] = s_[k] = dc_[k] = ds_[k] = 0;
    }
  }
  void SetAmps(const float* a, int count, float ramp) {
    for (int k = 0; k < kMax; k++) {
      float t = k < count ? a[k] : 0.0f;
      dc_[k] = (t * cs_[k] - c_[k]) / ramp;
      ds_[k] = (t * sn_[k] - s_[k]) / ramp;
    }
    n_ = std::max(n_target_, count);
    n_ = std::min(kMax, (n_ + L - 1) / L * L);
    n_target_ = count;
    left_ = (int)ramp;
  }
  float Process(float f0) {
    ph_ += f0 / sr_;
    if (ph_ >= 1.0f) ph_ -= 1.0f;
    float w = kTwoPi * ph_, r1 = cosf(w), i1 = sinf(w);
    alignas(32) float zr[L], zi[L];
    zr[0] = r1; zi[0] = i1;
    for (int j = 1; j < L; j++) { zr[j] = zr[j - 1] * r1 - zi[j - 1] * i1; zi[j] = zr[j - 1] * i1 + zi[j - 1] * r1; }
    const float r8 = zr[L - 1], i8 = zi[L - 1];
    if (left_ > 0) left_--; else if (left_ == 0) { left_ = -1; for (int k = 0; k < kMax; k++) dc_[k] = ds_[k] = 0; }
    float y = 0;
    for (int k = 0; k < n_ && (float)(k + 1) * f0 < 0.5f * sr_; k += L) {  // never past Nyquist, even mid-jump
      float* c = c_ + k; float* s = s_ + k; const float* dc = dc_ + k; const float* ds = ds_ + k;
      float acc = 0;
      for (int j = 0; j < L; j++) {
        c[j] += dc[j]; s[j] += ds[j];
        acc += zi[j] * c[j] + zr[j] * s[j];
        float nr = zr[j] * r8 - zi[j] * i8;
        zi[j] = zr[j] * i8 + zi[j] * r8;
        zr[j] = nr;
      }
      y += acc;
    }
    return y;
  }
 private:
  float sr_ = 48000, ph_ = 0;
  int n_ = 0, n_target_ = 0, left_ = -1;
  alignas(32) float c_[kMax], s_[kMax], dc_[kMax], ds_[kMax], cs_[kMax], sn_[kMax];
};

// Spectral envelopes, dB against Hz. These are voiced by design (see
// docs/HANDOVER.md), not fitted to a recording of a real set of pipes.
inline float EnvDb(const float (*pts)[2], int n, float f) {
  if (f <= pts[0][0]) return pts[0][1];
  for (int i = 1; i < n; i++)
    if (f < pts[i][0]) {
      float t = log2f(f / pts[i - 1][0]) / log2f(pts[i][0] / pts[i - 1][0]);
      return Lerp(pts[i - 1][1], pts[i][1], t);
    }
  return pts[n - 1][1] - 30.0f * log2f(f / pts[n - 1][0]);
}
// Conical-bore chanter with a hard double reed: weak fundamental, strong
// harmonics 2-6, fierce between 1 and 4 kHz.
static const float kChanterEnv[][2] = {
    {380, -13}, {480, -10}, {720, -6}, {950, -3}, {1300, -1}, {1900, 0}, {2500, -2},
    {3300, -4}, {4300, -9}, {5600, -16}, {7500, -25}, {10000, -36}, {14000, -50}};
// Cylindrical drones with single reeds: strong fundamental, odd harmonics ahead of even.
static const float kDroneEnv[][2] = {
    {100, -2}, {240, 0}, {500, -4}, {800, -5}, {1300, -9}, {2000, -14},
    {3000, -22}, {4500, -33}, {7000, -48}};

inline int ChanterAmps(float f0, float reed, float sr, float* a) {
  const float top = fminf(0.45f * sr, 17000.0f);
  static const float ripple[8] = {0, 1.5f, -1, 1.5f, 0.5f, -2, 1, -1};
  float tilt = (reed - 0.5f) * 10.0f, e = 0;
  int n = 0;
  for (int k = 1; k <= PipeTone::kMax && f0 * k < top; k++) {
    float f = f0 * (float)k;
    float db = EnvDb(kChanterEnv, 13, f) + ripple[(k - 1) & 7] + tilt * Clamp(log2f(f / 1400.0f), -1.5f, 2.0f);
    a[n] = DbToAmp(db);
    e += a[n] * a[n];
    n++;
  }
  float g = 1.0f / sqrtf(0.5f * e + 1e-9f);
  for (int k = 0; k < n; k++) a[k] *= g;
  return n;
}
// Northumbrian smallpipes chanter: a narrow cylindrical bore stopped at the end, so the odd
// harmonics lead by a long way. Sweeter and quieter than the Highland chanter.
static const float kSmallEnv[][2] = {
    {290, 0}, {500, -1}, {900, -2}, {1500, -3}, {2300, -6}, {3300, -11}, {4500, -18}, {6500, -29}, {9000, -42}};
inline int SmallpipeAmps(float f0, float reed, float sr, float* a) {
  const float top = fminf(0.45f * sr, 14000.0f);
  const float tilt = (reed - 0.5f) * 9.0f;
  float e = 0; int n = 0;
  for (int k = 1; k <= PipeTone::kMax && f0 * k < top; k++) {
    float f = f0 * (float)k;
    float even = (k & 1) ? 0.0f : fminf(-6.0f, -17.0f + 1.2f * (float)k);  // the bore's grip loosens higher up
    a[n] = DbToAmp(EnvDb(kSmallEnv, 9, f) + even + tilt * Clamp(log2f(f / 1000.0f), -1.0f, 2.2f));
    e += a[n] * a[n]; n++;
  }
  float g = 1.0f / sqrtf(0.5f * e + 1e-9f);
  for (int k = 0; k < n; k++) a[k] *= g;
  return n;
}
inline int DroneAmps(float f0, float sr, float* a) {
  const float top = fminf(0.45f * sr, 9000.0f);
  float e = 0; int n = 0;
  for (int k = 1; k <= PipeTone::kMax && f0 * k < top; k++) {
    float even = (k & 1) ? 0.0f : (k <= 8 ? -7.0f : -3.0f);
    a[n] = DbToAmp(EnvDb(kDroneEnv, 9, f0 * (float)k) + even);
    e += a[n] * a[n]; n++;
  }
  float g = 1.0f / sqrtf(0.5f * e + 1e-9f);
  for (int k = 0; k < n; k++) a[k] *= g;
  return n;
}

// ---------------------------------------------------------- per-style colour
struct StyleTimbre { float fmul[5], dbadd[5], bwmul, nasal_db, tex; };
static const StyleTimbre kTimbre[3] = {
    {{1.0f, 0.96f, 0.97f, 0.93f, 1.0f}, {0, 0, 6, 5, 0}, 1.0f, -60.0f, 1.0f},
    {{1.0f, 1.05f, 1.0f, 1.0f, 1.0f}, {-1, 1, 2, 0, 0}, 0.9f, -14.0f, 0.85f},
    {{0.97f, 1.03f, 0.92f, 1.0f, 1.0f}, {0, 1, 8, 2, 0}, 0.8f, -10.0f, 0.6f},
};

// Throat singing: which harmonic of the drone the vowel picks out. Only the ones singers
// use for tunes (they make a pentatonic scale), and only where a mouth can reach them.
inline float Whistle(float vowel, float f0) {
  static const int tune[] = {4, 5, 6, 8, 9, 10, 12, 16, 18, 20, 24};
  int lo = -1, hi = 0;
  for (int i = 0; i < 11; i++) {
    float f = f0 * (float)tune[i];
    if (lo < 0 && f >= 700.0f) lo = i;
    if (f <= 2000.0f) hi = i;
  }
  if (lo < 0) lo = 0;
  hi = std::max(hi, lo);
  return (float)tune[lo + (int)lrintf(Clamp(vowel, 0.0f, 1.0f) * (float)(hi - lo))];
}

// ---------------------------------------------------------------- vowel LFO
enum LfoShape { LFO_SINE, LFO_TRI, LFO_UP, LFO_DOWN, LFO_SQUARE, LFO_STEPS, LFO_DRIFT };
class Lfo {
 public:
  void Reset() { rng_ = Rng(); ph_ = 0; prev_ = 0; next_ = rng_.Next(); }
  // Follow the song position. A big jump backwards is the start of a new cycle.
  void SetPhase(float p) { if (p < ph_ - 0.5f) Wrap(); ph_ = p; }
  float Process(int shape, float inc) {
    ph_ += inc;
    while (ph_ >= 1.0f) { ph_ -= 1.0f; Wrap(); }
    switch (shape) {
      case LFO_SINE: return sinf(kTwoPi * ph_);
      case LFO_TRI: return ph_ < 0.25f ? 4 * ph_ : (ph_ < 0.75f ? 2 - 4 * ph_ : 4 * ph_ - 4);
      case LFO_UP: return 2 * ph_ - 1;
      case LFO_DOWN: return 1 - 2 * ph_;
      case LFO_SQUARE: return ph_ < 0.5f ? 1.0f : -1.0f;
      case LFO_STEPS: return next_;
      default: return prev_ + (next_ - prev_) * (0.5f - 0.5f * cosf(kPi * ph_));
    }
  }
 private:
  void Wrap() { prev_ = next_; next_ = rng_.Next(); }
  float ph_ = 0, prev_ = 0, next_ = 0;
  Rng rng_;
};

inline void ComputeFormants(float vowel, int voice, int style, float size, float f0, float bright,
                            float F[6], float B[6], float A[6]) {
  const VoiceDef& vd = kVoices[voice];
  float scale = vd.size * size;
  if (voice == V_THROAT) {
    // F[0] is the whistle (its frequency is set by the caller, see Whistle()); the rest
    // is the pressed, buzzing drone it rides on.
    const float ff[6] = {f0 * Whistle(vowel, f0), 170 * scale, 430 * scale, 2200 * scale, 3300 * scale, 800 * scale};
    const float bb[6] = {24, 140, 190, 260, 300, 300};
    const float dd[6] = {-14.0f + 5.0f * Clamp(log2f(110.0f / f0), 0.0f, 1.0f), 0, -1, 0, -3, 0};
    const float sg[6] = {1, 1, -1, -1, 1, 1};  // alternate signs, so neighbours don't cancel between peaks
    for (int k = 0; k < 6; k++) { F[k] = ff[k]; B[k] = bb[k]; A[k] = sg[k] * DbToAmp(dd[k]); }
    return;
  }
  float pos = Clamp(vowel, 0.0f, 1.0f) * 4.0f;
  int i0 = std::min((int)pos, 3);
  float t = pos - (float)i0;
  const StyleTimbre& st = kTimbre[style];
  const VowelData &a = vd.v[i0], &b = vd.v[i0 + 1];
  float amt = style == STYLE_WESTERN ? vd.female : 1.0f;
  for (int k = 0; k < 5; k++) {
    F[k] = Lerp(a.f[k], b.f[k], t) * scale * Lerp(1.0f, st.fmul[k], amt);
    A[k] = DbToAmp(Lerp(a.db[k], b.db[k], t) + st.dbadd[k] * amt + (k >= 2 ? 4.0f * bright : 0.0f));
    B[k] = Lerp(a.bw[k], b.bw[k], t) * st.bwmul;
  }
  // Singers tune F1 to the fundamental on high notes
  F[0] = fmaxf(F[0], f0 * 1.05f);
  F[1] = fmaxf(F[1], F[0] * 1.3f);
  F[5] = 270.0f * scale; B[5] = 60.0f; A[5] = DbToAmp(st.nasal_db);
}

// Loudness of the harmonic series those formants will produce at pitch f0, per
// unit of grain amplitude. Used to keep notes and vowels at an even level.
inline float FormantLevel(float f0, const float F[6], const float B[6], const float A[6]) {
  float e = 0;
  int kmax = std::max(3, std::min(48, (int)(5200.0f / f0)));
  for (int k = 1; k <= kmax; k++) {
    float f = f0 * (float)k, w = f / (f + 130.0f);
    float p = 0;
    for (int i = 0; i < 6; i++) {
      float al = kPi * (B[i] + 25.0f), d = kTwoPi * (f - F[i]);
      p += A[i] * A[i] / (al * al + d * d);
    }
    e += p * w * w;
  }
  return f0 * sqrtf(0.5f * e);
}

// ----------------------------------------------------------------------- hall
// The pedal's 8-line feedback delay network, sized for any sample rate.
class Hall {
 public:
  static constexpr int kN = 8;
  void Init(float sr) {
    sr_ = sr;
    static const int lens[kN] = {1931, 2213, 2477, 2741, 3011, 3301, 3583, 3889};
    static const int aps[4] = {142, 107, 379, 277};
    float scale = sr / 48000.0f;
    for (int i = 0; i < kN; i++) { lines_[i].assign((size_t)std::max(8, (int)(lens[i] * scale)), 0.0f); pos_[i] = 0; lp_[i] = 0; }
    for (int i = 0; i < 4; i++) { ap_[i].assign((size_t)std::max(4, (int)(aps[i] * scale)), 0.0f); appos_[i] = 0; }
    pre_.assign((size_t)(0.028f * sr) + 1, 0.0f); prepos_ = 0;
    damp_ = 1.0f - powf(0.62f, 48000.0f / sr);
    rt_ = -1; SetDecay(3.0f);
  }
  void SetDecay(float rt60) {
    if (fabsf(rt60 - rt_) < 0.005f) return;
    rt_ = rt60;
    for (int i = 0; i < kN; i++) g_[i] = powf(10.0f, -3.0f * (float)lines_[i].size() / (sr_ * rt60));
  }
  void Process(float in, float* l, float* r) {
    float x = pre_[prepos_]; pre_[prepos_] = in;
    if (++prepos_ >= pre_.size()) prepos_ = 0;
    for (int i = 0; i < 4; i++) {
      float d = ap_[i][appos_[i]], y = -0.7f * x + d;
      ap_[i][appos_[i]] = x + 0.7f * y;
      if (++appos_[i] >= ap_[i].size()) appos_[i] = 0;
      x = y;
    }
    float o[kN];
    for (int i = 0; i < kN; i++) o[i] = lines_[i][pos_[i]];
    *l = 0.3f * (o[0] - o[2] + o[4] - o[6]);
    *r = 0.3f * (o[1] - o[3] + o[5] - o[7]);
    for (int h = 1; h < kN; h <<= 1)
      for (int i = 0; i < kN; i += h * 2)
        for (int j = i; j < i + h; j++) { float a = o[j], b = o[j + h]; o[j] = a + b; o[j + h] = a - b; }
    for (int i = 0; i < kN; i++) {
      float v = o[i] * 0.35355339f * g_[i];
      lp_[i] += damp_ * (v - lp_[i]) + 1e-20f;
      lines_[i][pos_[i]] = lp_[i] + ((i & 1) ? -x : x);
      if (++pos_[i] >= lines_[i].size()) pos_[i] = 0;
    }
  }
 private:
  float sr_ = 48000, damp_ = 0.38f, rt_ = -1;
  std::vector<float> lines_[kN], ap_[4], pre_;
  size_t pos_[kN], appos_[4], prepos_ = 0;
  float lp_[kN], g_[kN];
};

// Two echoes at different times, left and right (after MonkSynth's delay)
class Echo {
 public:
  void Init(float sr) {
    sr_ = sr;
    for (auto& b : b_) b.assign((size_t)(4.1f * sr), 0.0f);
    w_ = 0; lp_[0] = lp_[1] = 0; d_[0] = d_[1] = 0.3f * sr; k_ = Coef(0.08f, sr); c_ = Coef(1.0f / (kTwoPi * 5000.0f), sr);
  }
  void Set(float tl, float tr, float fb) { t_[0] = Clamp(tl, 0.01f, 4.0f) * sr_; t_[1] = Clamp(tr, 0.01f, 4.0f) * sr_; fb_ = Clamp(fb, 0.0f, 0.95f); }
  void Process(float inl, float inr, float* l, float* r) {
    float in[2] = {inl, inr}, out[2];
    const float n = (float)b_[0].size();
    for (int c = 0; c < 2; c++) {
      d_[c] += (t_[c] - d_[c]) * k_;
      float p = (float)w_ - d_[c];
      if (p < 0) p += n;
      size_t i0 = (size_t)p; float fr = p - (float)i0;
      if (i0 >= b_[c].size()) i0 = 0;
      size_t i1 = i0 + 1 >= b_[c].size() ? 0 : i0 + 1;
      float y = b_[c][i0] * (1 - fr) + b_[c][i1] * fr;
      lp_[c] += (y - lp_[c]) * c_ + 1e-20f;
      b_[c][w_] = in[c] + lp_[c] * fb_;
      out[c] = lp_[c];
    }
    if (++w_ >= b_[0].size()) w_ = 0;
    *l = out[0]; *r = out[1];
  }
 private:
  std::vector<float> b_[2];
  float sr_ = 48000, d_[2] = {}, t_[2] = {10000, 13000}, lp_[2] = {}, fb_ = 0.4f, k_ = 0, c_ = 0;
  size_t w_ = 0;
};

// --------------------------------------------------------------------- scales
struct Scale { int n; float deg[7]; };
// Raga Bhairav, just intonation, with extra-flat re and dha
static const Scale kBhairav = {7, {0.0f, 0.90f, 3.86f, 4.98f, 7.02f, 7.90f, 10.88f}};
// Maqam Bayati: neutral (quarter-tone) second
static const Scale kBayati = {7, {0.0f, 1.50f, 3.00f, 5.00f, 7.00f, 8.00f, 10.00f}};
// The chanter: just ratios 1, 9/8, 5/4, 4/3, 3/2, 5/3, 7/4 above low A
// (low G, below low A, comes out as 7/8). Ratios as listed by E. Macpherson.
static const Scale kChanter = {7, {0.0f, 2.039f, 3.863f, 4.980f, 7.020f, 8.844f, 9.688f}};
// Where the keys between the chanter's own notes go if Snap is off
static const float kChanterChromatic[12] = {0, 1.117f, 2.039f, 3.156f, 3.863f, 4.980f, 5.902f, 7.020f, 8.137f, 8.844f, 9.688f, 10.883f};

// Smallpipes: a major scale on the tonic (the chanter's G), just against the drones
static const Scale kSmallpipe = {7, {0.0f, 2.039f, 3.863f, 4.980f, 7.020f, 8.844f, 10.883f}};
static const float kSmallpipeChromatic[12] = {0, 1.117f, 2.039f, 3.156f, 3.863f, 4.980f, 5.902f, 7.020f, 8.137f, 8.844f, 9.961f, 10.883f};

// --------------------------------------------------------------------- params
enum DroneMode { DRONES_AUTO = 0, DRONES_ON = 1, DRONES_OFF = 2 };
struct Params {
  int voice = V_SOPRANO, style = STYLE_WESTERN;
  bool snap = true;
  int tonic = 9;           // pitch class, 9 = A
  bool poly = false;
  int singers = 1;         // 1..8 per note
  float detune = 14.0f;    // cents, spread between singers
  float width = 0.7f;
  float vowel = 0.5f, size = 1.0f, breath = 0.2f;
  float lfo_hz = 0.5f, lfo_depth = 0.0f;  // vowel LFO; full depth sweeps the whole knob
  int lfo_shape = LFO_SINE;
  // Vowel envelope, one per note: added to the Vowel knob, amount -1..1
  float venv_amt = 0.0f, venv_a = 0.01f, venv_d = 0.6f, venv_s = 0.0f, venv_r = 0.3f;
  float depth = 0.5f, rate = 0.5f, glide = 0.3f;
  float attack = 0.12f, decay = 1.0f, sustain = 1.0f, release = 0.35f;
  int octave = 0;
  float tune = 0.0f;       // cents
  float bend_range = 2.0f; // semitones
  bool wheel_vowel = false;
  float vel_sens = 0.5f;
  int drone_mode = DRONES_AUTO;
  float drone_level = 0.6f;
  bool hold = false;
  float echo = 0.0f, echo_time_l = 0.31f, echo_time_r = 0.398f, echo_fb = 0.4f;
  float space = 0.35f, hall_decay = 3.0f;
  float volume_db = 0.0f;
};

constexpr int kPadKey = 200;  // key number the XY pad plays as

// --------------------------------------------------------------------- engine
class Engine {
 public:
  static constexpr int kSlots = 8, kSingers = 8;

  void Init(float sr) {
    sr_ = sr;
    ctrl_ = std::max(1, (int)lrintf(sr / 1000.0f));
    cr_ = sr / (float)ctrl_;
    slots_.clear();
    for (int s = 0; s < kSlots; s++) {
      slots_.push_back(std::make_unique<Slot>());
      for (int i = 0; i < kSingers; i++) InitSinger(slots_.back()->singer[i], (uint32_t)(s * 131 + i * 7919 + 17));
    }
    for (int i = 0; i < 3; i++) drone_[i].tone.Init(sr);
    pressure_wob_.Init(0.9f, cr_, 424242u);
    tenor_wob_.Init(2.3f, cr_, 1717u);
    echo_.Init(sr); hall_.Init(sr);
    stack_n_ = 0; count_ = 0; drone_p_ = 0; drone_idle_ = 10; drone_amp_ = 0; drone_note_ = -100;
    pitch_smooth_ = Coef(0.003f, sr); amp_smooth_ = Coef(0.002f, sr); pipe_pitch_smooth_ = Coef(0.0008f, sr);
    mix_smooth_ = Coef(0.02f, sr);
    bend_ = mod_ = touch_ = 0; expr_ = 1; cc_vol_ = 1; pedal_ = false;
    latched_mono_ = false; first_ = true; lfo_.Reset();
  }
  void SetParams(const Params& p) {
    if (p.poly != p_.poly) AllOff();
    if (p_.hold && !p.hold) { p_.hold = false; DropLatched(); }
    p_ = p;
  }
  const Params& GetParams() const { return p_; }

  // ---- playing
  void NoteOn(int key, float vel) {
    if (vel <= 0) { NoteOff(key); return; }
    if (p_.poly) {
      if (p_.hold && !AnyKeyDown()) for (auto& s : slots_) if (s->latched) Release(*s);  // new chord replaces the held one
      Slot* t = nullptr;
      for (auto& s : slots_) if (s->key == key && s->stage != Idle) t = s.get();
      if (!t) for (auto& s : slots_) if (s->stage == Idle && s->tail <= 0) { t = s.get(); break; }
      if (!t) for (auto& s : slots_) if (!t || Rank(*s) < Rank(*t)) t = s.get();
      Start(*t, key, vel);
    } else {
      RemoveKey(key);
      if (stack_n_ < 128) { stack_[stack_n_].key = key; stack_[stack_n_++].vel = vel; }
      latched_mono_ = false;
      Start(*slots_[0], key, vel);
    }
  }
  void NoteOff(int key) {
    if (p_.poly) {
      for (auto& s : slots_)
        if (s->key == key && s->down) {
          s->down = false;
          if (pedal_ || p_.hold) s->latched = true; else Release(*s);
        }
    } else {
      bool was_top = stack_n_ > 0 && stack_[stack_n_ - 1].key == key;
      RemoveKey(key);
      if (stack_n_ > 0) {
        if (was_top) Start(*slots_[0], stack_[stack_n_ - 1].key, stack_[stack_n_ - 1].vel);
      } else if (was_top) {
        slots_[0]->down = false;
        if (pedal_ || p_.hold) latched_mono_ = true; else Release(*slots_[0]);
      }
    }
  }
  void Pedal(bool on) { bool was = pedal_; pedal_ = on; if (was && !on && !p_.hold) DropLatched(); }
  void AllOff() { stack_n_ = 0; latched_mono_ = false; for (auto& s : slots_) { s->down = s->latched = false; if (s->stage != Idle) Release(*s); } }
  // XY pad: pitch is a fractional MIDI note
  void PadDown(float pitch) { pad_pitch_ = pitch; NoteOn(kPadKey, 0.8f); }
  void PadMove(float pitch) { pad_pitch_ = pitch; }
  void PadUp() { NoteOff(kPadKey); }
  void Bend(float v) { bend_ = v; }            // -1..1
  void Mod(float v) { mod_ = v; }              // 0..1
  void Touch(float v) { touch_ = v; }          // 0..1
  void SetLfoPhase(float p) { lfo_.SetPhase(p); }  // 0..1, for song sync
  void Expression(float v) { expr_ = v; }
  void CcVolume(float v) { cc_vol_ = v; }
  void ResetControllers() { bend_ = mod_ = touch_ = 0; expr_ = 1; cc_vol_ = 1; Pedal(false); }

  // ---- state for displays and tests
  bool Sounding() const { for (auto& s : slots_) if (s->stage != Idle) return true; return false; }
  float ShownPitch() const { return shown_pitch_; }
  float ShownLevel() const { return shown_level_; }
  float ShownVowel() const { return shown_vowel_; }
  float DronePressure() const { return drone_p_; }

  void Process(float* outl, float* outr, int n) {
    for (int i = 0; i < n; i++) {
      if (count_ == 0) ControlTick();
      if (++count_ >= ctrl_) count_ = 0;
      float l = 0, r = 0;
      for (auto& sp : slots_) {
        Slot& s = *sp;
        if (s.stage == Idle && s.tail <= 0) continue;
        for (int v = 0; v < kSingers; v++) if (s.singer[v].live) ProcessSinger(s.singer[v], &l, &r);
      }
      if (drone_p_ > 0.001f || drone_amp_ > 1e-6f) {
        drone_amp_ += (drone_target_ - drone_amp_) * amp_smooth_;
        for (int d = 0; d < 3; d++) {
          float y = drone_[d].tone.Process(drone_[d].hz) * drone_[d].gain * drone_amp_;
          l += y * drone_[d].pl; r += y * drone_[d].pr;
        }
      }
      dry_ += (dry_t_ - dry_) * mix_smooth_; wet_ += (wet_t_ - wet_) * mix_smooth_;
      echo_mix_ += (p_.echo - echo_mix_) * mix_smooth_; vol_ += (vol_t_ - vol_) * mix_smooth_;
      float el, er;
      echo_.Process(l * echo_mix_, r * echo_mix_, &el, &er);
      l += el; r += er;
      float hl, hr;
      hall_.Process(0.5f * (l + r) * 1.2f, &hl, &hr);
      outl[i] = (l * dry_ + hl * wet_) * vol_;
      outr[i] = (r * dry_ + hr * wet_) * vol_;
    }
  }

 private:
  enum Stage { Idle, Attack, Decay, Rel };
  struct Singer {
    FofVoice fof; PipeTone pipe;
    Biquad hp, lp; Rng rng;
    SmoothRandom drift, jitter, wobble, shimmer;
    float unit = 0, pl = 0.707f, pr = 0.707f, size = 1, delay = 0;
    float vib = 0, f0_t = 220, f0 = 220, fof_t = 0, fof_a = 0, pipe_t = 0, pipe_a = 0, noise = 0, grain_gain = 1;
    float last_pipe_hz = -1, last_reed = -1;
    bool live = false, pipe_on = false;
  };
  struct Slot {
    int key = -1; float vel = 0;
    bool down = false, latched = false;
    Stage stage = Idle; float env = 0; int tail = 0; uint32_t age = 0;
    float target = 60, glide = 60, since = 0, upper = 1, prev_target = -100;
    float gap = 0;  // smallpipes: silence before this note sounds
    bool scoop = false, ornament = false, repeat = false, snap_norm = true;
    int q_idx = 0, q_deg = 0; bool q_valid = false;
    float norm = 1, whistle = 0;
    float venv = 0, vowel = 0.5f; bool venv_rise = false;
    Singer singer[kSingers];
  };
  struct Drone { PipeTone tone; float hz = 110, gain = 0, pl = 0.707f, pr = 0.707f; };
  struct Held { int key; float vel; };

  void InitSinger(Singer& v, uint32_t seed) {
    v.fof.Init(sr_); v.pipe.Init(sr_);
    v.hp.HighPass(1200.0f, 0.707f, sr_); v.lp.LowPass(6000.0f, 0.707f, sr_);
    v.hp.z1 = v.hp.z2 = v.lp.z1 = v.lp.z2 = 0;
    v.rng.s = seed * 2654435761u + 1u;
    v.fof.SetPhase(0.5f + 0.5f * v.rng.Next());
    v.drift.Init(0.45f, cr_, seed * 31u + 1234567u);
    v.jitter.Init(0.012f, cr_, seed * 37u + 7654321u);
    v.wobble.Init(0.7f, cr_, seed * 41u + 1928374u);
    v.shimmer.Init(0.01f, cr_, seed * 43u + 5647382u);
    v.vib = kPi * v.rng.Next();
    v.live = false; v.fof_a = v.pipe_a = v.fof_t = v.pipe_t = 0; v.last_pipe_hz = -1;
  }
  float KeyPitch(int key) const { return key == kPadKey ? pad_pitch_ : (float)key; }
  void RemoveKey(int key) {
    int j = 0;
    for (int i = 0; i < stack_n_; i++) if (stack_[i].key != key) stack_[j++] = stack_[i];
    stack_n_ = j;
  }
  bool AnyKeyDown() const { for (auto& s : slots_) if (s->down) return true; return false; }
  float Rank(const Slot& s) const { return (s.stage == Rel ? 0.0f : 1e9f) + (float)(s.age); }
  void DropLatched() {
    if (latched_mono_) { latched_mono_ = false; if (stack_n_ == 0) Release(*slots_[0]); }
    for (auto& s : slots_) if (s->latched) Release(*s);
  }
  void Release(Slot& s) { s.latched = s.down = false; if (s.stage != Idle) s.stage = Rel; }

  void Start(Slot& s, int key, float vel) {
    bool fresh = s.stage == Idle || s.env < 0.05f || (p_.poly && s.key != key);
    s.repeat = !fresh && s.key == key;
    s.key = key; s.vel = vel; s.down = true; s.latched = false; s.age = ++clock_;
    if (fresh) { s.q_valid = false; s.snap_norm = true; }
    if (s.env < 0.05f) s.venv = 0;
    s.venv_rise = true;  // every new note opens the vowel again, slurred or not
    s.stage = Attack;
    UpdateTarget(s, true, fresh);
    // Stopped chanter: a new note can only follow a closed, silent moment
    s.gap = p_.voice == V_SMALLPIPES && !fresh ? 0.010f + 0.045f * p_.glide : 0.0f;
  }

  // ---- scales
  const Scale& CurScale() const { return p_.voice == V_SMALLPIPES ? kSmallpipe : p_.voice == V_BAGPIPES ? kChanter : (p_.style == STYLE_MIDEAST ? kBayati : kBhairav); }
  float DegreeValue(int idx) const {
    const Scale& s = CurScale();
    int oct = idx >= 0 ? idx / s.n : -((-idx + s.n - 1) / s.n);
    return (float)p_.tonic + 12.0f * (float)oct + s.deg[idx - oct * s.n];
  }
  int NearestIndex(float m) const {
    const Scale& s = CurScale();
    int oct = (int)floorf((m - (float)p_.tonic) / 12.0f), best = oct * s.n;
    float bd = 1e9f;
    for (int idx = oct * s.n - 1; idx <= (oct + 1) * s.n; idx++) {
      float d = fabsf(DegreeValue(idx) - m);
      if (d < bd) { bd = d; best = idx; }
    }
    return best;
  }

  void UpdateTarget(Slot& s, bool note_on, bool fresh) {
    float raw = KeyPitch(s.key) + 12.0f * (float)p_.octave + (float)kVoices[p_.voice].transpose;
    const float prev = s.target;
    const bool pipes = IsPipes(p_.voice), scaled = pipes || p_.style != STYLE_WESTERN;
    bool changed = false;
    if (!scaled) {
      s.target = raw;
      changed = fabsf(raw - s.prev_target) > 0.75f;
    } else {
      int cand = NearestIndex(raw);
      if (s.q_valid && cand != s.q_idx && s.key == kPadKey) {  // hysteresis on the pad
        float cur = DegreeValue(s.q_idx), cv = DegreeValue(cand);
        if (fabsf(raw - cur) < fabsf(cv - cur) * 0.5f + 0.2f) cand = s.q_idx;
      }
      changed = !s.q_valid || cand != s.q_idx;
      s.q_idx = cand; s.q_valid = true;
      s.q_deg = ((cand % CurScale().n) + CurScale().n) % CurScale().n;
      if (p_.snap) {
        s.target = DegreeValue(cand);
      } else if (pipes && s.key != kPadKey) {
        int m = (int)lrintf(raw) - p_.tonic, o = (int)floorf((float)m / 12.0f);
        s.target = (float)p_.tonic + 12.0f * (float)o + (p_.voice == V_SMALLPIPES ? kSmallpipeChromatic : kChanterChromatic)[m - 12 * o];
      } else {
        s.target = raw;
      }
      if (!p_.snap && fabsf(raw - s.prev_target) > 0.75f) changed = true;
      s.upper = DegreeValue(cand + 1) - s.target;
      if (s.upper < 0.4f) s.upper = DegreeValue(cand + 2) - s.target;
    }
    if (fresh) s.glide = s.target;
    if (note_on || changed) {
      float jump = fresh ? 0.0f : s.target - prev;
      s.since = 0;
      s.scoop = fresh || fabsf(jump) > 2.0f;
      s.ornament = fresh || s.repeat || fabsf(jump) > 0.1f;
      s.prev_target = scaled && p_.snap ? s.target : raw;
      if (note_on) s.prev_target = raw;
    }
  }

  // Style ornaments for one singer, in semitones. t = time since the note changed.
  float Ornament(const Slot& s, Singer& v, float t, float dt) {
    if (p_.voice == V_BAGPIPES) return PipeGrace(s, t);
    if (p_.voice == V_SMALLPIPES) {  // finger vibrato from the mod wheel or aftertouch
      v.vib += kTwoPi * (4.5f + 2.5f * p_.rate) * dt;
      if (v.vib > kTwoPi) v.vib -= kTwoPi;
      return SmallGrace(s, nullptr) + 0.3f * Clamp(mod_ + touch_, 0.0f, 1.0f) * sinf(v.vib);
    }
    const float d = Clamp(p_.depth + 0.7f * mod_ + 0.4f * touch_, 0.0f, 1.0f), r = p_.rate;
    const float wob = 1.0f + 0.05f * v.wobble.Process(), vs = kVoices[p_.voice].vib;
    float off = 0;
    switch (p_.style) {
      case STYLE_WESTERN: {
        v.vib += kTwoPi * (4.6f + 2.4f * r) * wob * dt;
        off += 0.9f * d * vs * SmoothStep((t - 0.12f) / 0.35f) * sinf(v.vib);
        if (s.scoop) off -= (0.3f * fminf(1.0f, 4.0f * p_.depth) + 0.5f * p_.depth) * expf(-t / 0.07f);
        break;
      }
      case STYLE_INDIAN: {
        v.vib += kTwoPi * (0.6f + 2.2f * r) * wob * dt;
        float ramp = SmoothStep((t - 0.2f) / 0.4f);
        if (s.q_deg == 1 || s.q_deg == 5) off -= 0.8f * d * ramp * 0.5f * (1.0f - cosf(v.vib));
        else off += 0.12f * d * ramp * sinf(v.vib);
        if (s.ornament) off += s.upper * Clamp(d * 2.0f, 0.0f, 1.0f) * expf(-t / (0.025f + 0.06f * (1.0f - r)));
        break;
      }
      default: {
        float tr = 6.0f + 6.0f * r, tdur = 2.0f / tr;
        if (s.ornament && t < tdur) off += s.upper * Clamp(d * 2.0f, 0.0f, 1.0f) * 0.5f * (1.0f - cosf(kTwoPi * tr * t));
        v.vib += kTwoPi * (5.8f + 2.2f * r) * wob * dt;
        off += 0.4f * d * vs * SmoothStep((t - tdur) / 0.25f) * sinf(v.vib);
      }
    }
    if (v.vib > kTwoPi) v.vib -= kTwoPi;
    return off;
  }

  // A chanter can't stop or be tongued, so notes are separated with grace
  // notes: a high G flick on every note, and at higher settings a doubling
  // (G flick, note, second flick, note).
  float PipeGrace(const Slot& s, float t) const {
    const float d = p_.depth;
    if (d < 0.05f || !s.ornament || t < 0) return 0;
    const float g = 0.055f - 0.033f * p_.rate;
    const float base = LowA();
    float hiG = base + kChanter.deg[6], hiA = base + 12.0f;
    while (s.target > base + 12.5f && hiA < s.target + 1.0f) { hiG += 12; hiA += 12; }
    float first = s.target < hiG - 0.3f ? hiG : hiA;
    if (first <= s.target + 0.2f) first = s.target - 2.3f;  // from high A: flick down
    if (t < g) return first - s.target;
    if (d > 0.5f || s.repeat) {
      float second = s.target < base + 4.5f ? base + 4.98f : (s.target < base + 7.5f ? base + 8.844f : first);
      float a = g * 2.6f;
      if (t >= a && t < a + g) return second - s.target;
    }
    return 0;
  }
  // Smallpipes grace notes: one quick upper note, or a short shake above 50%. Fingering is
  // closed, so the chanter falls silent between them as well: *cut says when.
  float SmallGrace(const Slot& s, bool* cut) const {
    if (cut) *cut = false;
    const float t = s.since - s.gap;
    if (p_.depth < 0.05f || !s.ornament || t < 0) return 0;
    const float g = 0.060f - 0.030f * p_.rate;
    const int parts = p_.depth > 0.5f ? 3 : 1, at = (int)(t / g);
    if (cut) *cut = at >= 1 && at <= parts && t - g * (float)at < 0.006f;
    return at < parts && !(at & 1) ? s.upper : 0.0f;
  }
  float LowA() const { return 60.0f + (float)p_.tonic + 12.0f * (float)p_.octave; }  // chanter low A: the tonic from C4 up

  void ControlTick() {
    const float dt = 1.0f / cr_;
    vowel_s_ += (Clamp(p_.vowel + 0.5f * p_.lfo_depth * lfo_.Process(p_.lfo_shape, p_.lfo_hz * dt) + (p_.wheel_vowel ? 0.5f * bend_ : 0.0f), 0.0f, 1.0f) - vowel_s_) * (first_ ? 1.0f : Coef(0.02f, cr_));
    shown_vowel_ = vowel_s_;
    const bool pipes = IsPipes(p_.voice), small = p_.voice == V_SMALLPIPES;
    const VoiceDef& vd = kVoices[p_.voice];
    const float bend = p_.wheel_vowel ? 0.0f : bend_ * p_.bend_range;
    const float bright = 1.0f - p_.breath;
    const float wob = pressure_wob_.Process();
    const int ns = std::max(1, std::min(kSingers, p_.singers));
    const float sum_gain = 1.0f / sqrtf((float)ns);
    bool playing = false;
    float shown = 0;
    ++norm_div_;

    for (auto& sp : slots_) {
      Slot& s = *sp;
      if (s.stage == Idle) {
        if (s.tail > 0 && --s.tail == 0) for (auto& v : s.singer) v.live = false;
        for (auto& v : s.singer) v.fof_t = v.pipe_t = 0;
        continue;
      }
      if (s.stage != Rel) playing = true;
      s.since += dt;
      if (s.key == kPadKey) UpdateTarget(s, false, false);
      else if (scale_sig_ != ScaleSig()) UpdateTarget(s, false, false);

      // ---- envelope. A bag has no dynamics: fixed quick on, fixed quick off.
      float A = small ? 0.006f : pipes ? 0.02f : p_.attack, R = small ? 0.02f : pipes ? 0.10f : p_.release;
      switch ((int)s.stage) {
        case Attack:
          s.env += (1.05f - s.env) * Coef(A / 3.0f, cr_);
          if (s.env >= 1.0f) { s.env = 1.0f; s.stage = Decay; }
          break;
        case Decay: s.env += ((pipes ? 1.0f : p_.sustain) - s.env) * Coef(p_.decay / 3.0f, cr_); break;
        default:
          s.env -= s.env * Coef(R / 4.6f, cr_);
          if (s.env < 0.0002f) { s.env = 0; s.stage = Idle; s.down = false; s.tail = 60; }
      }

      // ---- vowel envelope
      if (s.stage == Rel) s.venv -= s.venv * Coef(p_.venv_r / 4.6f, cr_);
      else if (s.venv_rise) {
        s.venv += (1.05f - s.venv) * Coef(p_.venv_a / 3.0f, cr_);
        if (s.venv >= 1.0f) { s.venv = 1.0f; s.venv_rise = false; }
      } else s.venv += (p_.venv_s - s.venv) * Coef(p_.venv_d / 3.0f, cr_);
      s.vowel = Clamp(vowel_s_ + p_.venv_amt * s.venv, 0.0f, 1.0f);

      // ---- glide
      float tau;
      if (small) tau = s.since < 0.7f * s.gap ? 1e6f : 0.0f;  // change pitch while closed
      else if (pipes) { float g = fmaxf(0.0f, p_.glide - 0.4f); tau = g * g * 0.3f; }
      else tau = p_.glide * p_.glide * 0.4f * (p_.style == STYLE_INDIAN ? 1.6f : 1.0f) + 0.002f;
      s.glide += (s.target - s.glide) * Coef(tau, cr_);

      // ---- timbre and level, shared by the singers of this note
      const float base_hz = MidiToHz(s.glide + bend + p_.tune * 0.01f);
      float F[6], B[6], Amp[6];
      const float vel_gain = pipes ? 1.0f : Lerp(1.0f, 0.12f + 0.88f * s.vel * s.vel, p_.vel_sens) ;
      const float vel_bright = Lerp(1.0f, 0.5f + 0.7f * s.vel, p_.vel_sens);
      if (!pipes) {
        ComputeFormants(s.vowel, p_.voice, p_.style, p_.size, base_hz, bright * vel_bright, F, B, Amp);
        if (p_.voice == V_THROAT) {  // the tongue takes a moment to move between overtones
          float h = F[0] / base_hz;
          s.whistle = s.whistle <= 0 || s.snap_norm ? h : s.whistle + (h - s.whistle) * Coef(0.022f, cr_);
          F[0] = s.whistle * base_hz;
        }
        if (s.snap_norm || (norm_div_ & 3) == 0) {
          float want = 1.0f / fmaxf(FormantLevel(base_hz, F, B, Amp), 1e-3f);
          s.norm = s.snap_norm ? want : s.norm + (want - s.norm) * Coef(0.03f, cr_ / 4.0f);
          s.snap_norm = false;
        }
      }
      bool cut = false;
      if (small) { SmallGrace(s, &cut); cut = cut || s.since < s.gap; }
      const float level = (cut ? 0.0f : kNoteRms) * s.env * vel_gain * sum_gain * expr_ * cc_vol_ *
          DbToAmp(vd.trim_db + (p_.voice < V_MONK ? 4.0f * (1.0f - fabsf(2.0f * s.vowel - 1.0f)) : 0.0f));  // an open "ah" is louder than "oo"

      for (int i = 0; i < kSingers; i++) {
        Singer& v = s.singer[i];
        if (i >= ns) { v.fof_t = v.pipe_t = 0; if (v.live && v.fof_a < 1e-5f && v.pipe_a < 1e-5f) v.live = false; continue; }
        // place this singer in the group
        float u = ns > 1 ? 2.0f * (float)i / (float)(ns - 1) - 1.0f : 0.0f;
        float place = ns > 1 ? ((i & 1) ? -1.0f : 1.0f) * ((float)(i / 2 * 2 + 1) / (float)ns) : 0.0f;
        if (ns == 1 && p_.poly) place = Clamp((s.target - 60.0f) / 24.0f, -0.6f, 0.6f);
        float ang = (1.0f + place * p_.width) * kPi * 0.25f;
        v.pl = cosf(ang); v.pr = sinf(ang);
        float late = ns > 1 ? 0.028f * (float)((i * 5) % ns) / (float)ns : 0.0f;
        float t = s.since - late;
        if (!v.live) { v.live = true; v.f0 = 0; v.fof_a = v.pipe_a = 0; }

        float drift = v.drift.Process(), jit = v.jitter.Process(), shim = v.shimmer.Process();
        float off = Ornament(s, v, fmaxf(t, 0.0f), dt) + u * p_.detune * 0.01f;
        off += small ? 0.018f * wob + 0.010f * drift : pipes ? 0.045f * wob + 0.012f * drift : 0.07f * drift + 0.035f * jit;
        float hz = Clamp(MidiToHz(s.glide + bend + p_.tune * 0.01f + off), 16.0f, 0.4f * sr_);
        v.f0_t = hz;
        if (v.f0 <= 0) v.f0 = hz;
        float lvl = t < 0 && s.env < 1.0f && s.stage == Attack ? level * 0.3f : level;
        if (pipes) {
          v.fof_t = 0;
          v.pipe_t = lvl * (1.0f + 0.02f * shim);
          v.pipe_on = true;
          float reed = Clamp(s.vowel - 0.25f * (p_.breath - 0.2f), 0.0f, 1.0f);
          float a[PipeTone::kMax];
          int cnt = small ? SmallpipeAmps(hz, reed, sr_, a) : ChanterAmps(hz, reed, sr_, a);
          v.pipe.SetAmps(a, cnt, (float)ctrl_);
          v.noise = 0.02f + 0.12f * p_.breath * p_.breath;
        } else {
          v.pipe_t = 0;
          if (v.pipe_a < 1e-6f) v.pipe_on = false;
          v.fof_t = lvl * (1.0f + 0.035f * shim);
          v.grain_gain = s.norm;
          const bool throat = p_.voice == V_THROAT;
          v.noise = throat ? 0.03f : 0.35f * powf(p_.breath, 1.5f);
          // On the throat singer the Breath knob is the growl
          v.fof.SetSub(throat ? Clamp(0.75f * sqrtf(p_.breath) * (1.0f + 0.25f * shim + 0.2f * drift), 0.0f, 0.9f) : 0.0f);
          v.fof.SetGrain(vd.grain);
          v.fof.SetAttack(throat ? 0.0007f : (0.0018f + 0.0035f * p_.breath) * kTimbre[p_.style].tex);
          float sz = 1.0f + 0.035f * u * (ns > 1 ? 1.0f : 0.0f);  // no two throats alike
          for (int k = 0; k < 6; k++) v.fof.SetFormant(k, throat ? (k == 0 ? F[k] * hz / base_hz : F[k] * sz) : F[k] * sz, B[k], Amp[k]);
        }
        if (i == 0 && s.env > shown) { shown = s.env * (pipes ? 1.0f : vel_gain); shown_vowel_ = s.vowel; shown_pitch_ = HzToMidi(hz) - (float)vd.transpose; }
      }
    }
    scale_sig_ = ScaleSig();
    shown_level_ = shown;

    // ---- drones. They sound while anything is played, run on for a moment
    // between notes, strike in from below pitch and sag as the bag empties.
    bool want = (p_.drone_mode == DRONES_ON || (p_.drone_mode == DRONES_AUTO && pipes)) && p_.drone_level > 0.001f;
    drone_idle_ = playing ? 0.0f : drone_idle_ + dt;
    bool blow = want && drone_idle_ < 0.35f;
    drone_p_ += ((blow ? 1.0f : 0.0f) - drone_p_) * Coef(blow ? 0.12f : 0.16f, cr_);
    drone_target_ = kNoteRms * p_.drone_level * drone_p_ * drone_p_ * expr_ * cc_vol_;
    if (drone_p_ > 0.001f) {
      float sag = 2.5f * (1.0f - drone_p_) * (1.0f - drone_p_), tw = tenor_wob_.Process();
      float low = 60.0f + (float)p_.tonic + p_.tune * 0.01f + 0.015f * wob - sag;
      // Highland: two tenors an octave below low A, bass two octaves below.
      // Smallpipes: tenor in unison with the chanter's G, bass an octave below, baritone a fifth above the bass.
      const float hi[3] = {-12, -12, -24}, sm[3] = {0.0f, -4.98f, -12.0f}, hg[3] = {0.55f, 0.55f, 0.75f}, sg[3] = {0.34f, 0.42f, 0.60f};
      const float *oct = small ? sm : hi, *gain = small ? sg : hg;
      const float det[3] = {0.0f, small ? 0.0f : 0.018f, 0.0f}, pan[3] = {-0.45f, 0.45f, 0.0f};
      bool retune = fabsf(low - drone_note_) > 0.03f || small != drone_small_;
      drone_small_ = small;
      for (int d = 0; d < 3; d++) {
        drone_[d].hz = MidiToHz(low + oct[d] + det[d] + (d == 1 ? 0.012f * tw : 0.0f));
        drone_[d].gain = gain[d];
        float ang = (1.0f + pan[d] * p_.width) * kPi * 0.25f;
        drone_[d].pl = cosf(ang); drone_[d].pr = sinf(ang);
        if (retune || drone_settle_ > 0) {
          float a[PipeTone::kMax];
          int cnt = DroneAmps(drone_[d].hz, sr_, a);
          drone_[d].tone.SetAmps(a, cnt, (float)ctrl_);
        }
      }
      if (retune) { drone_note_ = low; drone_settle_ = 2; } else if (drone_settle_ > 0) drone_settle_--;
    }

    // ---- effects
    echo_.Set(p_.echo_time_l, p_.echo_time_r, p_.echo_fb);
    hall_.SetDecay(p_.hall_decay);
    wet_t_ = 0.75f * p_.space; dry_t_ = 1.0f - 0.45f * p_.space; vol_t_ = DbToAmp(p_.volume_db);
    if (first_) { wet_ = wet_t_; dry_ = dry_t_; vol_ = vol_t_; echo_mix_ = p_.echo; first_ = false; }
  }
  int ScaleSig() const { return p_.voice + 16 * p_.style + 64 * p_.tonic + 1024 * (int)p_.snap + 4096 * (p_.octave + 4); }

  void ProcessSinger(Singer& v, float* l, float* r) {
    v.f0 += (v.f0_t - v.f0) * (v.pipe_on ? pipe_pitch_smooth_ : pitch_smooth_);
    v.fof_a += (v.fof_t - v.fof_a) * amp_smooth_;
    float y = v.fof.Process(v.f0, v.fof_a * v.grain_gain);
    float n = 0;
    if (v.noise > 0) n = v.lp.Process(v.hp.Process(v.rng.Next()));
    if (v.fof_a > 1e-6f && v.noise > 0) {  // breath, pulsed with the glottal cycle
      float b = 1.0f - v.fof.Phase();
      y += n * v.noise * (0.35f + b * b) * v.fof_a * 2.2f;
    }
    if (v.pipe_on) {
      v.pipe_a += (v.pipe_t - v.pipe_a) * amp_smooth_;
      y += (v.pipe.Process(v.f0) + n * v.noise * 1.5f) * v.pipe_a;
    }
    *l += y * v.pl; *r += y * v.pr;
  }

 public:
  static constexpr float kNoteRms = 0.10f;  // one note, dry, both channels: about -20 dBFS

 private:
  float sr_ = 48000, cr_ = 1000;
  int ctrl_ = 48, count_ = 0;
  bool drone_small_ = false;
  Params p_;
  std::vector<std::unique_ptr<Slot>> slots_;
  Drone drone_[3];
  SmoothRandom pressure_wob_, tenor_wob_;
  Echo echo_; Hall hall_; Lfo lfo_;
  Held stack_[129]; int stack_n_ = 0;
  uint32_t clock_ = 0;
  bool latched_mono_ = false, pedal_ = false, first_ = true;
  float pad_pitch_ = 60, bend_ = 0, mod_ = 0, touch_ = 0, expr_ = 1, cc_vol_ = 1;
  uint32_t norm_div_ = 0;
  int scale_sig_ = -1, drone_settle_ = 0;
  float shown_vowel_ = 0.5f, vowel_s_ = 0.5f, shown_pitch_ = 60, shown_level_ = 0;
  float drone_p_ = 0, drone_idle_ = 10, drone_amp_ = 0, drone_target_ = 0, drone_note_ = -100;
  float dry_ = 1, wet_ = 0, dry_t_ = 1, wet_t_ = 0, vol_ = 1, vol_t_ = 1, echo_mix_ = 0;
  float pitch_smooth_ = 0, amp_smooth_ = 0, pipe_pitch_smooth_ = 0, mix_smooth_ = 0;
};

}  // namespace loulie
