// Small DSP building blocks shared by the engine and the record stage.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

namespace s950 {
static const double kPi = 3.14159265358979323846;

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double tick(double x) {           // transposed direct form II
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
    // 2nd-order low-pass section with quality q, bilinear with pre-warp.
    void setLowpass(double fc, double fs, double q) {
        double w = std::tan(kPi * fc / fs);
        double w2 = w * w, n = 1.0 / (1.0 + w / q + w2);
        b0 = w2 * n; b1 = 2 * b0; b2 = b0;
        a1 = 2 * (w2 - 1) * n; a2 = (1 - w / q + w2) * n;
    }
};

// Butterworth low-pass of even order as a cascade of biquads.
template <int ORDER> struct Butterworth {
    Biquad s[ORDER / 2];
    double lastFc = -1;
    static const double* qs() {                 // section Qs: fixed for the order, computed once
        static const struct Q { double v[ORDER / 2]; Q() { for (int k = 0; k < ORDER / 2; k++) v[k] = 1.0 / (2.0 * std::sin(kPi * (2 * k + 1) / (2.0 * ORDER))); } } q;
        return q.v;
    }
    void set(double fc, double fs) {
        fc = std::fmin(fc, 0.45 * fs);
        if (std::fabs(fc - lastFc) < 1e-6) return;
        lastFc = fc;
        const double* q = qs();
        for (int k = 0; k < ORDER / 2; k++) s[k].setLowpass(fc, fs, q[k]);
    }
    inline double tick(double x) { for (auto& b : s) x = b.tick(x); return x; }
    void reset() { for (auto& b : s) b.reset(); lastFc = -1; }
};

struct Rng {               // small fast PRNG (xorshift32), deterministic
    uint32_t s = 2463534242u;
    explicit Rng(uint32_t seed = 2463534242u) : s(seed ? seed : 1) {}
    inline uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    inline double uniform() { return (next() >> 8) * (1.0 / 16777216.0); }
    inline double gauss() {   // sum of 4 uniforms, variance 1
        return (uniform() + uniform() + uniform() + uniform() - 2.0) * 1.7320508;
    }
};

// Bandwidth-19200 record response T(f) as a linear-phase FIR at rate fs (Record.cpp).
std::vector<double> recordEqFir(double fs, int taps);

// Windowed-sinc low-pass FIR (Kaiser window).
std::vector<double> designLowpassFir(int taps, double cutoffNorm /*0..0.5 of fs*/, double beta = 9.0);
} // namespace s950
