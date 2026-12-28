// Record stage: what happens to audio when it is sampled into the S950.
// Model (docs/MODEL_SPEC.md §2), all fitted to Test A / Test Z measurements:
//   input gain -> 1-pole high-pass 27.8 Hz (input coupling)
//   -> bandwidth 19200: measured table T(f) + 6-pole Butterworth at 24 kHz
//      other bandwidths: 3 resonant biquads scaled to the bandwidth (fitted to all data)
//   -> point sampling at 2.5 x bandwidth (no other anti-alias filtering)
//   -> scale (-0.4 dB at 1 kHz), noise 0.5 LSB rms, DC -8.6 LSB, hard clip, 12-bit.
#include "s950/S950.h"
#include "Dsp.h"
#include "Model.h"
#include <algorithm>
#include <cmath>

namespace s950 {

// Bandwidth 19200 only: measured response T(f) at this setting with a 6-pole
// Butterworth at 24 kHz divided out (analysis/record_T.json), minus the 27.8 Hz high-pass.
static const double kT[][2] = {
    {200, 0.0}, {500, 0.18}, {1000, 0.0}, {2000, 0.05}, {3000, 0.41}, {4000, 0.55}, {5000, 0.92},
    {6000, 1.23}, {7000, 1.56}, {8000, 2.11}, {9000, 2.59}, {10000, 3.15}, {11000, 3.71}, {12000, 4.08},
    {13000, 4.92}, {14000, 5.45}, {15000, 5.75}, {16000, 6.04}, {17000, 5.9}, {18000, 5.42},
    {19000, 5.09}, {20000, 4.77}, {30000, 4.77}, {200000, 4.77}};

static double residualDb(double f) {
    const int n = sizeof(kT) / sizeof(kT[0]);
    if (f <= kT[0][0]) return kT[0][1];
    for (int i = 1; i < n; i++)
        if (f <= kT[i][0]) {
            double a = (f - kT[i - 1][0]) / (kT[i][0] - kT[i - 1][0]);
            return kT[i - 1][1] + a * (kT[i][1] - kT[i - 1][1]);
        }
    return kT[n - 1][1];
}

// Linear-phase FIR from the magnitude table by frequency sampling (direct IDFT).
std::vector<double> recordEqFir(double fs, int taps) {
    const int M = 2048; std::vector<double> mag(M / 2 + 1);
    for (int k = 0; k <= M / 2; k++) mag[k] = std::pow(10.0, residualDb(k * fs / M) / 20.0);
    std::vector<double> h(taps); int c = taps / 2;
    for (int i = 0; i < taps; i++) {
        double t = i - c, s = mag[0];
        for (int k = 1; k < M / 2; k++) s += 2 * mag[k] * std::cos(2 * kPi * k * t / M);
        s += mag[M / 2] * std::cos(kPi * t);
        double w = 0.5 - 0.5 * std::cos(2 * kPi * (i + 0.5) / taps);   // Hann
        h[i] = s / M * w;
    }
    return h;
}

Sample recordSample(const float* in, size_t n, double inRate, const RecordSettings& rs, const std::string& name) {
    // 1) upsample to >= 176.4 kHz (zero-stuff + windowed-sinc) so the analogue
    //    filters and the sampling instant can be simulated.
    const int up = std::max(1, (int)std::ceil(176400.0 / inRate - 1e-9));
    const double R = inRate * up;
    std::vector<double> x((n + 64) * up, 0.0);
    {
        std::vector<double> h = designLowpassFir(32 * up + 1, 0.47 / up, 9.0);
        for (auto& v : h) v *= up;
        const int c = (int)h.size() / 2;
        for (size_t i = 0; i < n; i++) {
            double s = in[i];
            if (s == 0) continue;
            size_t base = i * up;
            for (size_t t = 0; t < h.size(); t++) {
                long j = (long)base + (long)t - c;
                if (j >= 0 && j < (long)x.size()) x[j] += s * h[t];
            }
        }
    }
    // 2) analogue chain
    const double gain = std::pow(10.0, rs.recLevelDb / 20.0);
    {   // input coupling high-pass 27.8 Hz (1st order)
        double a = std::exp(-2 * kPi * model::inputHpfHz / R), xm = 0, ym = 0;
        for (auto& v : x) { double y = a * (ym + v * gain - xm); xm = v * gain; ym = y; v = y; }
    }
    const int bw = std::clamp(rs.bandwidth, 1000, 19200);
    const double fs = 2.5 * bw;
    if (bw >= 19200) {   // maximum bandwidth: measured table T(f) + 6-pole Butterworth at 24 kHz
        std::vector<double> h = recordEqFir(R, 255);
        std::vector<double> y(x.size(), 0.0); const int c = 127;
        for (size_t i = 0; i < x.size(); i++) {
            double s = 0;
            for (int t = 0; t < 255; t++) { long j = (long)i - t + c; if (j >= 0 && j < (long)x.size()) s += h[t] * x[j]; }
            y[i] = s;
        }
        x.swap(y);
        Butterworth<6> f; f.set(model::maxBwButterHz, R);
        for (auto& v : x) v = f.tick(v);
    } else
    {    // lower bandwidths: anti-alias filter (MF6 as it behaves in the S950): three 2nd-order sections whose
        // corner frequencies scale with the bandwidth. Fitted to ALL Test A data (direct
        // response and alias levels at 7 bandwidths): rms error 1.8 dB direct, 3.2 dB alias.
        // The +6 dB "presence" rise seen at bandwidth 19200 is this filter's own peak.
        const double base = bw >= 19200 ? 24000.0 : (double)bw;
        const double* ratio = model::aaRatio; const double* q = model::aaQ;
        Biquad sec[3];
        for (int k = 0; k < 3; k++) sec[k].setLowpass(std::min(ratio[k] * base, 0.45 * R), R, q[k]);
        for (auto& v : x) { double y = v; for (auto& bq : sec) y = bq.tick(y); v = y; }
    }
    // 3) point sampling (sample-and-hold instant), scaling, noise, clip
    Sample s; s.name = name; s.rate = (int)std::lround(fs); s.pitch = 960; s.replay = 'O';
    const double scale = 2048.0 * std::pow(10.0, model::adcScaleDb / 20.0);
    Rng rng(rs.seed);
    const double dur = (double)n / inRate;
    size_t m = (size_t)std::floor(dur * fs);
    if (m % 2) m++;
    s.data.resize(m);
    for (size_t k = 0; k < m; k++) {
        double t = k / fs * R; size_t i = (size_t)t; double a = t - i;
        double v = (i + 1 < x.size()) ? x[i] * (1 - a) + x[i + 1] * a : 0.0;
        v *= scale;
        if (rs.addNoise) v += model::adcNoiseLsb * rng.gauss() + model::adcDcLsb;
        long q = std::lround(v);
        s.data[k] = (int16_t)std::clamp(q, -2048L, 2047L);
    }
    s.start = 0; s.end = (uint32_t)m; s.loopLen = std::min<uint32_t>(2000, (uint32_t)m);
    return s;
}

Sample digitalTransfer(const float* in, size_t n, double inRate, int outRate, const std::string& name) {
    Sample s; s.name = name; s.rate = outRate; s.pitch = 960; s.replay = 'O';
    const double ratio = outRate / inRate, fc = 0.47 * std::min(1.0, ratio);   // cutoff, cycles per input sample
    const int W = (int)std::ceil(12.0 / (2.0 * fc));                            // half length in input samples
    auto i0 = [](double x) { double a = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); a += t; } return a; };
    const double beta = 8.0, ib = i0(beta);
    std::vector<double> win(4097);                                  // Kaiser window table over |r| in [0,1]
    for (int i = 0; i <= 4096; i++) { double r = i / 4096.0; win[i] = i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / ib; }
    size_t m = (size_t)std::floor(n * ratio); if (m % 2) m++;
    s.data.resize(m);
    for (size_t k = 0; k < m; k++) {
        double t = k / ratio; long c = (long)std::floor(t); double acc = 0;
        for (long j = c - W + 1; j <= c + W; j++) {
            if (j < 0 || j >= (long)n) continue;
            double u = t - j, r = u / W;
            if (std::fabs(r) >= 1) continue;
            double x = 2 * kPi * fc * u;
            double sinc = (std::fabs(x) < 1e-9) ? 1.0 : std::sin(x) / x;
            acc += in[j] * 2 * fc * sinc * win[(int)(std::fabs(r) * 4096.0)];
        }
        s.data[k] = (int16_t)std::clamp(std::lround(acc * 2048.0), -2048L, 2047L);
    }
    s.start = 0; s.end = (uint32_t)m; s.loopLen = std::min<uint32_t>(2000, (uint32_t)m);
    return s;
}
} // namespace s950
