// S950 EDIT SAMPLE functions, reproduced from Test S measurements
// (docs/MODEL_SPEC.md §7 and docs/MEASUREMENT_REPORT.md §S).
#include "s950/S950.h"
#include <algorithm>
#include <cmath>

namespace s950 {
static int16_t clip12(long v) { return (int16_t)std::clamp(v, -2048L, 2047L); }

// "Resample at half bandwidth": average of pairs, rate halves (integer, rounds down).
// Measured: y[j] = (x[2j-1] + x[2j]) / 2 with x[-1] = 0, DC gain 1, no further
// anti-alias filtering. Generation 1 matches exactly with floor rounding; later
// generations differ by +-1 LSB in ~10% of samples on the real unit (hidden RAM bits).
// Refused ("ENOUGH ALREADY") when the new rate would be below 1500 Hz.
bool editHalfBandwidth(Sample& s) {
    int newRate = s.rate / 2;
    if (newRate < 1500) return false;
    const size_t n = s.data.size();
    size_t m = (n + 1) / 2; if (m % 2) m++;
    std::vector<int16_t> y(m, 0);
    for (size_t j = 0; j < m; j++) {
        long a = (2 * j >= 1 && 2 * j - 1 < n) ? s.data[2 * j - 1] : 0;
        long b = (2 * j < n) ? s.data[2 * j] : 0;
        y[j] = clip12((long)std::floor((a + b) / 2.0));
    }
    s.data.swap(y); s.rate = newRate;
    s.start /= 2; s.end = (s.end + 1) / 2; s.loopLen /= 2;
    if (s.end > s.data.size() || s.end == 0) s.end = (uint32_t)s.data.size();
    return true;
}

// Time direction REVERSE: y[0] = 0, y[i] = x[n-i] (one-sample offset measured).
void editReverse(Sample& s) {
    const size_t n = s.data.size();
    std::vector<int16_t> y(n, 0);
    for (size_t i = 1; i < n; i++) y[i] = s.data[n - i];
    s.data.swap(y);
}

// SPLICE: linear crossfade of `xf` samples; length = n1 + n2 - xf.
Sample editSplice(const Sample& a, const Sample& b, int xf) {
    Sample o = a; size_t n1 = a.data.size(), n2 = b.data.size();
    xf = (int)std::min<size_t>({(size_t)std::max(xf, 0), n1, n2});
    o.data.assign(n1 + n2 - xf, 0);
    for (size_t i = 0; i < n1 - xf; i++) o.data[i] = a.data[i];
    for (int i = 0; i < xf; i++) {
        double w = (double)i / xf;
        o.data[n1 - xf + i] = clip12(std::lround(a.data[n1 - xf + i] * (1 - w) + b.data[i] * w));
    }
    for (size_t i = xf; i < n2; i++) o.data[n1 - xf + i] = b.data[i];
    o.start = 0; o.end = (uint32_t)o.data.size(); o.loopLen = std::min<uint32_t>(o.loopLen, o.end);
    return o;
}

// TOGETHER: the two samples are summed (measured +1000 + +1000 = +2000), clipped.
Sample editTogether(const Sample& a, const Sample& b) {
    Sample o = a; size_t n = std::max(a.data.size(), b.data.size());
    o.data.assign(n, 0);
    for (size_t i = 0; i < n; i++) {
        long v = (i < a.data.size() ? a.data[i] : 0) + (i < b.data.size() ? b.data[i] : 0);
        o.data[i] = clip12(v);
    }
    o.end = (uint32_t)n;
    return o;
}

// CROSSFADE LOOP: the last X samples of the loop are blended linearly (0 -> 1)
// with the material X samples before the loop start, so the loop end flows into
// the loop start. X max/default 32000.
void editCrossfadeLoop(Sample& s, uint32_t X) {
    if (s.loopLen == 0 || s.end > s.data.size()) return;
    uint32_t ls = s.end - s.loopLen;
    X = std::min({X, s.loopLen, ls, 32000u});
    for (uint32_t i = 0; i < X; i++) {
        double w = (double)i / X;
        uint32_t p = s.end - X + i;
        s.data[p] = clip12(std::lround(s.data[p] * (1 - w) + s.data[p - s.loopLen] * w));
    }
}

// STRETCH (PROVISIONAL): granular time-stretch without pitch change. Measured
// traits: jump-back distance ~ D-time samples, grains ~2 x D with long linear
// crossfades, output ~1.5% shorter than the nominal ratio (200% -> 189000 from
// 96000). This is an approximation - see docs/STATUS_AND_NEXT_STEPS.md.
Sample editStretch(const Sample& s, double percent, int D) {
    Sample o = s;
    const double ratio = percent / 100.0;
    D = std::max(16, D);
    const size_t n = s.data.size();
    size_t m = (size_t)(n * ratio * 0.985); if (m % 2) m++;
    std::vector<double> acc(m + 2 * D, 0.0), wsum(m + 2 * D, 0.0);
    const int G = 2 * D;                       // grain length; hop D, triangular windows
    for (size_t o0 = 0; o0 < m; o0 += D) {
        long src = (long)std::lround(o0 / ratio);
        for (int k = 0; k < G; k++) {
            double w = k < D ? (double)k / D : (double)(G - k) / D;
            long si = src + k;
            double v = (si >= 0 && si < (long)n) ? s.data[si] : 0.0;
            acc[o0 + k] += v * w; wsum[o0 + k] += w;
        }
    }
    o.data.assign(m, 0);
    for (size_t i = 0; i < m; i++) o.data[i] = clip12(std::lround(wsum[i] > 1e-9 ? acc[i] / std::max(wsum[i], 1.0) : 0.0));
    o.start = 0; o.end = (uint32_t)m; o.loopLen = std::min<uint32_t>(s.loopLen, o.end);
    return o;
}
} // namespace s950
