// Strange Loop: AJH MiniMod transistor ladder model ("Durham Ladder").
// Pure C++17, no JUCE, so the same code serves the Durham synth, the Durham Ladder
// effect and the per-voice filter option in Och Aye 950. See model/MODEL_SPEC.md.
#pragma once

#include "LadderModel.h"

#include <array>
#include <cstddef>
#include <vector>

namespace sl::ajh
{
// ---------------------------------------------------------------- fast tanh
/** Rational approximation (13/6), max error about 2e-7 on [-9, 9]; clamped outside.
    Inline: it runs five times per ladder sample at the internal rate. */
inline double fastTanh (double x)
{
    constexpr double clamp = 9.0;
    if (x > clamp) return 1.0;
    if (x < -clamp) return -1.0;
    const double x2 = x * x;
    double p = -2.76076847742355e-16;
    p = p * x2 + 2.00018790482477e-13;
    p = p * x2 - 8.60467152213735e-11;
    p = p * x2 + 5.12229709037114e-08;
    p = p * x2 + 1.48572235717979e-05;
    p = p * x2 + 6.37261928875436e-04;
    p = p * x2 + 4.89352455891786e-03;
    p = p * x;
    double q = 1.19825839466702e-06;
    q = q * x2 + 1.18534705686654e-04;
    q = q * x2 + 2.26843463243900e-03;
    q = q * x2 + 4.89352518554385e-03;
    return p / q;
}

// ---------------------------------------------------------------- mappings
/** Monotone cubic (PCHIP, same derivative rule as scipy's PchipInterpolator) inside
    the table; straight-line extrapolation with the end slope outside it. */
double pchip (const double* x, const double* y, int n, double v);

/** 1V/OCT CV (FREQUENCY knob fully anticlockwise) -> ladder cutoff in Hz. */
double cutoffHzFromCv (double volts);
/** Ladder cutoff in Hz -> the 1V/OCT CV that gives it (inverse of the above). */
double cvFromCutoffHz (double hz);
/** EMP CV (EMPHASIS knob 0, EMP-CV level at 10) -> feedback k (0 ... 7). */
double kFromEmpCv (double volts);
/** EMPHASIS knob 0..10 -> k. The knob is treated as an offset of 0.4 V per division on the
    EMP control (so 10 = 4 V, k = 6.5): high cutoffs start to self-oscillate around 7-8
    and low cutoffs (below about 160 Hz) never do, as on the module. */
double kFromEmphasisKnob (double knob);
/** INPUT 1 knob 0..10 -> gain into the core in dB, relative to the knob at 2 (measured at 2/5/8/10). */
double input1GainDb (double knob);

// ---------------------------------------------------------------- one ladder at the internal rate
/** One channel of the ladder, run at the internal (oversampled) rate, about 350-400 kHz.
    Input and output are in the capture's units: Fireface full-scale in, full-scale out
    (that includes the -7.2 dB interface loop, which DurhamLadder removes). */
class LadderCore
{
public:
    void prepare (double internalRate);
    void reset();

    /** u is already scaled into tanh units (input * drive scale). Returns the 4th stage output. */
    inline double tick (double u, double gainCoef /* tan(pi fc / fs) */, double k);

    void setFeedbackHighpass (double hz);   // depends on k: model::fbHpA + model::fbHpB * k
    double getRate() const { return fs; }

private:
    double fs = 384000.0;
    double bi = 1.0, ai = 0.0;        // input coupling HP (x2)
    double bh = 1.0, ah = 0.0;        // feedback HP
    double h1x = 0, h1y = 0, h2x = 0, h2y = 0, fbx = 0, fby = 0;
    std::array<double, 4> st {}, yo {}, tyo {};   // tyo = tanh(yo), reused as next sample's leak
    double p1 = 0, p2 = 0, p3 = 0;    // stage-4 output history for the fractional loop delay
    double delay = 1.26;              // samples, >= 1
    double tb = fastTanh (model::pairBias);   // the pair's standing offset, removed
};

// ---------------------------------------------------------------- quality
/** Oversampling for a quality mode: 2 = High (internal rate >= 340 kHz, as validated),
    1 = Standard (>= 170 kHz), 0 = Eco (>= 85 kHz). Never below 2x, so the oversampling
    filters (and the latency they set) are the same in every mode. High at 44.1/48 kHz = 8x. */
int qualityFactor (double hostRate, int quality);

/** Loop-delay compensation for Standard and Eco (the maths of Durham Ladder 0.1.3).
    Below about 340 kHz the measured 3.3 us feedback delay can't be fitted inside the loop: it
    becomes one whole internal sample, which pulls the resonance flat. For each cutoff this
    finds where the validated High engine oscillates, then the ladder coefficient (g) and
    feedback scale that put the lower-rate loop's oscillation there with the same threshold.
    Applied in full near self-oscillation and not at all with no feedback.
    Tabulated over log2(cutoff) at prepare(), so it costs two table reads per sample. */
class LoopDelayComp
{
public:
    void prepare (double hostRate, int factor, int refFactor);
    bool active() const { return on; }
    struct Point { double g0, gFull, kScale0, kScale, kc; };   // g0 = tan(pi fc / rate), gFull = fully corrected g;
                                                               // kScale0 / kScale: feedback scale that keeps k / threshold as High has it, at g0 / gFull
    Point at (double log2Hz) const
    {
        double x = (log2Hz - lo) * invStep;
        x = x < 0.0 ? 0.0 : (x > (double) (size - 1) - 1e-9 ? (double) (size - 1) - 1e-9 : x);
        const int i = (int) x;
        const double t = x - i;
        const Point& a = tab[(size_t) i]; const Point& b = tab[(size_t) i + 1];
        return { a.g0 + t * (b.g0 - a.g0), a.gFull + t * (b.gFull - a.gFull), a.kScale0 + t * (b.kScale0 - a.kScale0), a.kScale + t * (b.kScale - a.kScale), a.kc + t * (b.kc - a.kc) };
    }
    /** The coefficient and feedback for cutoff log2Hz and feedback k (before scaling). */
    void apply (double log2Hz, double k, double& g, double& kOut) const
    {
        const Point p = at (log2Hz);
        double w = k / p.kc; w = w < 0.0 ? 0.0 : (w > 1.0 ? 1.0 : w);
        g = p.g0 + w * (p.gFull - p.g0);
        kOut = k * (p.kScale0 + (p.kScale - p.kScale0) * w);
    }
    double minLog2() const { return lo; }
    double maxLog2() const { return lo + (size - 1) / invStep; }

private:
    bool on = false;
    static constexpr int size = 1024;
    double lo = 0.0, invStep = 1.0;
    std::vector<Point> tab;
};

// ---------------------------------------------------------------- oversampler
/** Linear-phase polyphase FIR oversampler (factor 1, 2, 4 or 8), Kaiser-windowed sinc:
    passband to 0.42 x host rate, about 90 dB stop band from 0.5 x host rate. */
class Oversampler
{
public:
    void prepare (int factor, int maxBlock);
    void reset();
    int getFactor() const { return N; }
    /** Latency of up + down at the host rate, in samples (whole and fractional part). */
    double getLatencySamples() const { return N == 1 ? 0.0 : (double) (taps.size() - 1) / (double) N; }

    /** in: n host samples -> out: n*N internal samples. */
    void up (const float* in, int n, double* out);
    /** in: n*N internal samples -> out: n host samples. */
    void down (const double* in, int n, float* out);

private:
    int N = 1;
    std::vector<double> taps;               // prototype, length L = N * P
    int P = 1;                              // taps per phase
    std::vector<double> phaseTaps;          // [phase][k] = taps[k*N + phase] * N, reversed for a forward dot product
    std::vector<double> upHist;             // 2*P long: newest P samples kept twice so a window is always contiguous
    int upPos = 0;
    std::vector<double> revTaps;            // taps reversed
    std::vector<double> dnHist;             // 2*L long, same trick
    int dnPos = 0;
};

// ---------------------------------------------------------------- the effect / voice filter
/** Multi-channel Durham Ladder at the host rate: oversampling, smoothing, the vactrol lag on
    emphasis, drive staging and output level. Mono-in-each-channel (independent ladders). */
class DurhamLadder
{
public:
    struct Params
    {
        double cutoffHz = 1000.0;   // ladder fc
        double emphasis = 0.0;      // EMPHASIS knob 0..10
        double input = 5.0;         // INPUT 1 knob 0..10
        bool   j1 = false;          // gain jumper removed (overdrive)
        double levelDb = 0.0;       // digital level into the module: 0 dB = Fireface full scale as captured
        double outputDb = 0.0;      // trim after the module
        double mix = 1.0;           // dry/wet
    };

    void prepare (double hostRate, int maxBlock, int numChannels, int forceFactor = 0);
    void reset();
    void setParams (const Params& p) { target = p; }
    /** Modulation in octaves added to the cutoff for this block (e.g. envelopes in a synth voice). */
    void process (float* const* channels, int numChannels, int n);

    int getOversampling() const { return factor; }
    int getLatencySamples() const;
    /** Current smoothed k (after the vactrol), for displays. */
    double getCurrentK() const { return kNow; }

    /** Small-signal magnitude (dB, module output re input) of the analog model, for UI curves. */
    static double responseDb (double f, double fc, double k, double inputKnob, bool j1);

private:
    double hostRate = 48000.0, rate = 384000.0;
    int factor = 8, channels = 2, maxN = 512;
    Params target;
    double logFcNow = 0.0, kNow = 0.0, kTargetPrev = 0.0;
    std::vector<LadderCore> cores;
    std::vector<Oversampler> os;
    std::vector<double> buf;              // internal-rate block
    std::vector<float> wet;
    std::vector<double> fcRamp;           // per internal sample
    std::vector<std::vector<float>> dryDelay;  // dry path delayed by the oversampler latency
    std::vector<int> dryPos;
    double gainSmooth = 1.0;
};

// ---------------------------------------------------------------- inline hot path

inline double LadderCore::tick (double u, double G, double k)
{
    // input coupling: two first-order high-passes
    const double o1 = bi * (u - h1x) + ai * h1y;  h1x = u;  h1y = o1;
    const double o2 = bi * (o1 - h2x) + ai * h2y; h2x = o1; h2y = o2;
    // feedback: stage-4 output delayed by the loop delay (fractional, >= 1 sample), then high-passed
    const double sd = delay < 2.0 ? p1 + (delay - 1.0) * (p2 - p1) : p2 + (delay - 2.0) * (p3 - p2);
    const double fb = bh * (sd - fbx) + ah * fby;  fbx = sd; fby = fb;
    double x = fastTanh (o2 - k * fb + model::pairBias) - tb;
    for (int j = 0; j < 4; ++j)
    {
        const double yp = yo[(size_t) j];
        const double c = (yp > 1e-6 || yp < -1e-6) ? tyo[(size_t) j] / yp : 1.0;
        const double y = (st[(size_t) j] + G * x) / (1.0 + G * c);
        st[(size_t) j] = 2.0 * y - st[(size_t) j];
        yo[(size_t) j] = y;
        x = tyo[(size_t) j] = fastTanh (y);
    }
    p3 = p2; p2 = p1; p1 = yo[3];
    return yo[3];
}
} // namespace sl::ajh
