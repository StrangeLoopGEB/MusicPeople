#include "SamplePoints.h"
#include <algorithm>
#include <cmath>
#include <array>
#include <complex>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace s950ui {

SamplePoints SamplePoints::fromSample(const s950::Sample& s) {
    SamplePoints p;
    const double n = (double)std::max<size_t>(1, s.data.size());
    p.start = s.start / n;
    p.end = (s.end ? s.end : s.data.size()) / n;
    p.loopOn = (s.replay == 'L' || s.replay == 'A') && s.loopLen > 0 && s.loopLen <= s.end;
    p.loop = p.loopOn ? (s.end - s.loopLen) / n : p.start;
    return p;
}

size_t toIndex(double f, size_t n) { return (size_t)std::llround(std::clamp(f, 0.0, 1.0) * (double)n); }

std::vector<std::pair<size_t, size_t>> sliceRanges(const SamplePoints& p, size_t n) {
    std::vector<std::pair<size_t, size_t>> r;
    if (p.slices.empty() || n == 0) return r;
    std::vector<size_t> cuts{toIndex(p.start, n)};
    for (double f : p.slices) { size_t i = toIndex(f, n); if (i > cuts.back() && i < toIndex(p.end, n)) cuts.push_back(i); }
    cuts.push_back(toIndex(p.end, n));
    for (size_t i = 0; i + 1 < cuts.size(); i++) if (cuts[i + 1] > cuts[i] + 1) r.push_back({cuts[i], cuts[i + 1]});
    return r;
}

void applyPoints(const SamplePoints& p, s950::Sample& s, bool trimData) {
    const size_t n = s.data.size();
    if (n < 2) return;
    size_t a = std::min(toIndex(p.start, n), n - 2), b = std::max(toIndex(p.end, n), a + 2);
    b = std::min(b, n);
    size_t L = std::clamp(toIndex(p.loop, n), a, b - 1);
    if (trimData) {
        s.data = std::vector<int16_t>(s.data.begin() + (long)a, s.data.begin() + (long)b);
        if (s.data.size() % 2) s.data.push_back(0);
        b -= a; L -= a; a = 0;
    }
    s.start = (uint32_t)a; s.end = (uint32_t)b;
    if (p.loopOn) { s.replay = (s.replay == 'A') ? 'A' : 'L'; s.loopLen = (uint32_t)(b - L); }
    else { s.replay = 'O'; s.loopLen = 0; }
}

std::vector<s950::Sample> makeSlices(const SamplePoints& p, const s950::Sample& s) {
    std::vector<s950::Sample> out;
    auto ranges = sliceRanges(p, s.data.size());
    std::string base = s.name.substr(0, 8);
    for (size_t i = 0; i < ranges.size(); i++) {
        s950::Sample c = s;
        c.data.assign(s.data.begin() + (long)ranges[i].first, s.data.begin() + (long)ranges[i].second);
        if (c.data.size() % 2) c.data.push_back(0);
        char nm[16]; std::snprintf(nm, sizeof nm, "%s%02d", base.c_str(), (int)(i + 1) % 100);
        c.name = nm; c.start = 0; c.end = (uint32_t)c.data.size(); c.replay = 'O'; c.loopLen = 0;
        out.push_back(std::move(c));
    }
    return out;
}

std::vector<double> equalSlices(const SamplePoints& p, int parts) {
    std::vector<double> v;
    for (int i = 1; i < parts; i++) v.push_back(p.start + (p.end - p.start) * i / parts);
    return v;
}

// Energy-rise onset detector on 5 ms frames; sensitivity 0..1 (higher = more slices).
// In-place radix-2 FFT (n a power of two).
static void fft(std::vector<std::complex<double>>& x) {
    const size_t n = x.size();
    for (size_t i = 1, j = 0; i < n; i++) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(x[i], x[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * 3.14159265358979323846 / (double)len;
        const std::complex<double> wl(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (size_t k = 0; k < len / 2; k++) {
                auto u = x[i + k], v = x[i + k + len / 2] * w;
                x[i + k] = u + v; x[i + k + len / 2] = u - v; w *= wl;
            }
        }
    }
}

// Onset detection (version 2):
//  1. Onset strength = spectral flux of the log-compressed magnitude spectrum (rises in
//     any frequency band, so hi-hats and snares count as well as loud kicks), ~23 ms
//     frames with 75 % overlap.
//  2. Adaptive threshold = local median of the flux + a margin set by the sensitivity.
//  3. Peaks must be local maxima and at least 45 ms apart (the stronger one wins).
//  4. Each onset is moved back to where its energy starts to rise (2 ms resolution),
//     so the slice starts just before the hit, not in the middle of it.
std::vector<double> detectTransients(const SamplePoints& p, const s950::Sample& s, double sens) {
    std::vector<double> v;
    const size_t n = s.data.size();
    if (n < 256 || s.rate <= 0) return v;
    sens = std::clamp(sens, 0.0, 1.0);
    const size_t a = toIndex(p.start, n), b = toIndex(p.end, n);
    if (b <= a + 256) return v;
    size_t N = 256;
    while (N < (size_t)(s.rate * 0.012)) N <<= 1;
    const size_t hop = N / 4;
    std::vector<double> win(N);
    for (size_t i = 0; i < N; i++) win[i] = 0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * (double)i / (double)N);

    // band edges (Hz): each band's log energy is compared with the previous frame, so a kick
    // (few low bins) counts as much as a hat (many high bins), and noise averages out
    const double edges[] = {0, 150, 400, 1000, 2500, 6000, 1e9};
    const int nb = 6;
    std::vector<int> bandOf(N / 2 + 1);
    for (size_t k = 0; k <= N / 2; k++) {
        const double hz = (double)k * s.rate / (double)N; int bnd = 0;
        while (bnd < nb - 1 && hz >= edges[bnd + 1]) bnd++;
        bandOf[k] = bnd;
    }
    std::vector<double> flux, E(nb), total;
    std::vector<std::array<double, 3>> hist((size_t)nb);      // last 3 frames per band
    int frames = 0;
    std::vector<std::complex<double>> buf(N);
    for (size_t pos = a; pos + hop <= b; pos += hop) {         // frame centred on pos
        for (size_t i = 0; i < N; i++) {
            const long j = (long)pos + (long)i - (long)(N / 2);
            const double x = (j >= (long)a && j < (long)b) ? s.data[(size_t)j] / 2048.0 : 0.0;
            buf[i] = {x * win[i], 0.0};
        }
        fft(buf);
        std::fill(E.begin(), E.end(), 1e-7);
        for (size_t k = 1; k <= N / 2; k++) E[(size_t)bandOf[k]] += std::norm(buf[k]);
        // rise against the loudest of the last 3 frames: a low note whose energy wobbles from
        // frame to frame (one cycle of a 50 Hz kick is longer than a frame) is not a new hit
        double f = 0;
        for (int bnd = 0; bnd < nb; bnd++) {
            const double L = std::log(E[(size_t)bnd]);
            auto& h = hist[(size_t)bnd];
            if (frames > 0) {
                double ref = h[0];
                for (int q = 1; q < std::min(frames, 3); q++) ref = std::max(ref, h[(size_t)q]);
                f += std::max(0.0, L - ref);
            }
            h[2] = h[1]; h[1] = h[0]; h[0] = L;
        }
        frames++;
        flux.push_back(f);
        double tot = 0; for (double e : E) tot += e;
        total.push_back(tot);
    }
    if (flux.size() < 4) return v;
    // normalise by a high percentile (not the maximum: the very first frame after silence
    // would otherwise dwarf everything else)
    std::vector<double> sorted(flux.begin() + 1, flux.end());
    std::sort(sorted.begin(), sorted.end());
    const double fref = sorted[(size_t)(0.97 * (double)(sorted.size() - 1))];
    if (fref <= 0) return v;
    for (auto& f : flux) f /= fref;


    std::vector<double> ts(total); std::sort(ts.begin(), ts.end());
    const double totalRef = std::max(1e-9, ts[(size_t)(0.95 * (double)(ts.size() - 1))]);
    const size_t W = (size_t)std::max(4.0, 0.05 * s.rate / (double)hop);   // median over about +-50 ms
    const double margin = 0.02 + (1.0 - sens) * 0.30;
    const size_t minGap = std::max<size_t>(1, (size_t)(0.045 * s.rate / hop));
    std::vector<size_t> peaks;
    for (size_t k = 1; k + 1 < flux.size(); k++) {
        const size_t lo = k > W ? k - W : 0, hi = std::min(flux.size(), k + W + 1);
        std::vector<double> w(flux.begin() + (long)lo, flux.begin() + (long)hi);
        std::nth_element(w.begin(), w.begin() + (long)w.size() / 2, w.end());
        const double thr = w[w.size() / 2] * 1.1 + margin;
        bool isMax = true;                                        // largest within +-2 frames
        for (size_t j = (k >= 2 ? k - 2 : 0); isMax && j <= std::min(flux.size() - 1, k + 2); j++)
            if (j != k && (j < k ? flux[j] > flux[k] : flux[j] >= flux[k])) isMax = false;
        if (!isMax || flux[k] < thr) continue;
        // a real hit is loud enough (not converter noise in a gap) and makes the level rise
        double after = 0, before = 1e30;
        for (size_t j = k; j < std::min(total.size(), k + 3); j++) after = std::max(after, total[j]);
        for (size_t j = (k >= 3 ? k - 3 : 0); j < k; j++) before = std::min(before, total[j]);
        if (k == 0) before = 1e-12;
        if (10.0 * std::log10(after / totalRef) < -(35.0 + 25.0 * sens)) continue;
        if (flux[k] < 1.0 && 10.0 * std::log10(after / before) < 1.5 - 1.5 * sens) continue;   // weak and no level rise
        if (!peaks.empty() && k - peaks.back() < minGap) {
            if (flux[k] > flux[peaks.back()]) peaks.back() = k;
            continue;
        }
        peaks.push_back(k);
    }

    // refine: back to the start of the energy rise (2 ms RMS steps)
    // energy of the first difference (it favours the new sound over the low tail of the old one)
    const size_t step = std::max<size_t>(8, (size_t)(s.rate * 0.001));
    auto rms = [&](size_t i) {
        double acc = 0; size_t e = std::min(b, i + 2 * step);
        for (size_t j = std::max<size_t>(i, 1); j < e; j++) { const double d = (double)s.data[j] - s.data[j - 1]; acc += d * d; }
        return std::sqrt(acc / (double)std::max<size_t>(1, e - i));
    };
    const size_t skip = (size_t)(0.010 * s.rate);                // the start point is already a boundary
    for (size_t k : peaks) {
        const size_t centre = a + k * hop;
        // the flux peaks when the hit is a little after the frame centre
        const size_t from = centre > hop + a ? centre - hop : a;
        const size_t to = std::min(b, centre + N / 2 + hop);
        size_t best = from; double peakE = 0;
        for (size_t i = from; i + step <= to; i += step) { double e = rms(i); if (e > peakE) { peakE = e; best = i; } }
        double floorE = peakE;                                    // quietest point before the peak
        for (size_t i = from; i + step <= best; i += step) floorE = std::min(floorE, rms(i));
        const double level = floorE + 0.2 * (peakE - floorE);
        size_t on = best;                                         // back to where the rise crosses 20 %
        while (on >= from + step && rms(on - step) > level) on -= step;
        if (on < a + skip || on + skip > b) continue;
        const double f = (double)on / (double)n;
        if (v.empty() || f > v.back()) v.push_back(f);
    }
    return v;
}

// YIN (de Cheveigne & Kawahara 2002): cumulative-mean-normalised difference, absolute
// threshold, parabolic interpolation. Windows are taken from 10 % to 70 % of start..end
// (past the attack); the median of the confident windows is the answer.
double detectPitchNote(const SamplePoints& p, const s950::Sample& s, double* clarity) {
    if (clarity) *clarity = 0;
    const size_t n = s.data.size();
    if (n < 512 || s.rate <= 0) return -1;
    const size_t a = toIndex(p.start, n), b = toIndex(p.end, n);
    if (b <= a + 512) return -1;
    const double fmin = 30.0, fmax = std::min(2000.0, s.rate / 4.0);
    const size_t maxLag = (size_t)(s.rate / fmin), minLag = std::max<size_t>(2, (size_t)(s.rate / fmax));
    const size_t W = std::max<size_t>(maxLag, (size_t)(0.03 * s.rate));        // integration window
    if (b - a < W + maxLag + 2) return -1;
    std::vector<double> x(s.data.begin() + (long)a, s.data.begin() + (long)b);
    std::vector<double> est, clar;
    std::vector<double> d(maxLag + 1);
    const int windows = 9;
    for (int w = 0; w < windows; w++) {
        const double at = 0.10 + 0.60 * w / (windows - 1);
        size_t t0 = (size_t)(at * (double)x.size());
        if (t0 + W + maxLag >= x.size()) t0 = x.size() - W - maxLag - 1;
        double energy = 0; for (size_t j = 0; j < W; j++) energy += x[t0 + j] * x[t0 + j];
        if (energy / (double)W < 4.0) continue;                                  // silence (< 2 LSB rms)
        d[0] = 0;
        for (size_t tau = 1; tau <= maxLag; tau++) {
            double acc = 0;
            for (size_t j = 0; j < W; j++) { const double e = x[t0 + j] - x[t0 + j + tau]; acc += e * e; }
            d[tau] = acc;
        }
        double run = 0; std::vector<double> dn(maxLag + 1, 1.0);
        for (size_t tau = 1; tau <= maxLag; tau++) { run += d[tau]; dn[tau] = run > 0 ? d[tau] * (double)tau / run : 1.0; }
        size_t best = 0;
        for (size_t tau = minLag; tau < maxLag; tau++)
            if (dn[tau] < 0.15) { while (tau + 1 < maxLag && dn[tau + 1] < dn[tau]) tau++; best = tau; break; }
        if (!best) continue;
        double shift = 0;                                                        // parabolic interpolation
        const double y0 = dn[best - 1], y1 = dn[best], y2 = dn[best + 1], den = y0 - 2 * y1 + y2;
        if (std::fabs(den) > 1e-12) shift = 0.5 * (y0 - y2) / den;
        const double period = (double)best + std::clamp(shift, -1.0, 1.0);
        est.push_back(69.0 + 12.0 * std::log2(s.rate / period / 440.0));
        clar.push_back(1.0 - y1);
    }
    if (est.size() < 3) return -1;
    std::vector<double> e2 = est; std::sort(e2.begin(), e2.end());
    const double med = e2[e2.size() / 2];
    double sum = 0, cs = 0; int k = 0;                                           // mean of those near the median
    for (size_t i = 0; i < est.size(); i++) if (std::fabs(est[i] - med) < 0.5) { sum += est[i]; cs += clar[i]; k++; }
    if (k < 3) return -1;
    if (clarity) *clarity = cs / k;
    return sum / k;
}

// ------------------------------------------------------------------ harmony
static const char* kPcName[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

namespace {
struct Peak { double midi, weight, freq; };
// Spectral peaks 50 Hz - 5 kHz of frames across [from, to), as fractional MIDI notes.
std::vector<Peak> spectralPeaks(const s950::Sample& s, size_t from, size_t to) {
    std::vector<Peak> out;
    size_t N = 1024; while (N < (size_t)(s.rate * 0.18)) N <<= 1;         // ~3 Hz bins at 25 kHz
    if (to <= from + N / 2) return out;
    std::vector<double> win(N); for (size_t i = 0; i < N; i++) win[i] = 0.5 - 0.5 * std::cos(2 * 3.14159265358979323846 * i / N);
    std::vector<std::complex<double>> buf(N);
    const size_t hop = N / 2;
    const double fmax = std::min(5000.0, s.rate * 0.45);
    for (size_t pos = from; pos + N / 2 <= to; pos += hop) {
        for (size_t i = 0; i < N; i++) { const size_t j = pos + i; buf[i] = {(j < to ? s.data[j] / 2048.0 : 0.0) * win[i], 0.0}; }
        fft(buf);
        std::vector<double> mag(N / 2);
        double mx = 0; for (size_t k = 0; k < N / 2; k++) { mag[k] = std::abs(buf[k]); mx = std::max(mx, mag[k]); }
        if (mx < 1e-4) continue;                                           // silence
        for (size_t k = 2; k + 2 < N / 2; k++) {
            const double f = (double)k * s.rate / N;
            if (f < 50 || f > fmax) continue;
            if (mag[k] < mx * 0.02 || mag[k] < mag[k - 1] || mag[k] <= mag[k + 1] || mag[k] < mag[k - 2] || mag[k] < mag[k + 2]) continue;
            const double a = std::log(mag[k - 1] + 1e-12), b = std::log(mag[k]), c = std::log(mag[k + 1] + 1e-12);
            const double d = 0.5 * (a - c) / (a - 2 * b + c);               // parabolic interpolation
            const double fp = (k + std::clamp(d, -0.5, 0.5)) * s.rate / N;
            out.push_back({69.0 + 12.0 * std::log2(fp / 440.0), std::sqrt(mag[k] / mx), fp});
        }
    }
    return out;
}
double tuningOf(const std::vector<Peak>& pk) {                        // cents, circular mean of the deviations
    double x = 0, y = 0;
    for (auto& p : pk) { const double a = 2 * 3.14159265358979323846 * (p.midi - std::floor(p.midi)); x += p.weight * std::cos(a); y += p.weight * std::sin(a); }
    if (x == 0 && y == 0) return 0;
    double c = std::atan2(y, x) / (2 * 3.14159265358979323846) * 100.0;
    if (c > 50) c -= 100; if (c < -50) c += 100;
    return c;
}
std::array<double, 12> chromaFromPeaks(const std::vector<Peak>& pk, double tuning) {
    std::array<double, 12> c{};
    for (auto& p : pk) {
        const double m = p.midi - tuning / 100.0;
        const int n = (int)std::lround(m);
        const double off = std::fabs(m - n);
        if (off > 0.35) continue;                                          // between notes: not a musical partial
        // upper partials count less, so a note's own 3rd / 5th harmonics do not look like a chord
        const double w = p.weight * (1.0 - off) / (1.0 + p.freq / 1500.0);
        c[(size_t)(((n % 12) + 12) % 12)] += w;
    }
    double mx = 0; for (double v : c) mx = std::max(mx, v);
    if (mx > 0) for (double& v : c) v /= mx;
    return c;
}
struct ChordType { const char* name; std::vector<int> iv; };
const std::vector<ChordType>& chordTypes() {
    static const std::vector<ChordType> t = {
        {"major", {0, 4, 7}}, {"minor", {0, 3, 7}}, {"7", {0, 4, 7, 10}}, {"major 7", {0, 4, 7, 11}},
        {"minor 7", {0, 3, 7, 10}}, {"diminished", {0, 3, 6}}, {"augmented", {0, 4, 8}},
        {"sus2", {0, 2, 7}}, {"sus4", {0, 5, 7}}, {"5 (power chord)", {0, 7}}, {"minor 7 flat 5", {0, 3, 6, 10}}};
    return t;
}
// Best chord for a chroma: cosine similarity with weighted templates, small penalty per note
// so a triad wins over a seventh chord unless the seventh is really there.
double bestChord(const std::array<double, 12>& c, int& root, int& type) {
    double best = -1; root = 0; type = 0;
    double cn = 0; for (double v : c) cn += v * v; cn = std::sqrt(cn) + 1e-12;
    for (int r = 0; r < 12; r++)
        for (int t = 0; t < (int)chordTypes().size(); t++) {
            std::array<double, 12> tp{};
            const auto& iv = chordTypes()[(size_t)t].iv;
            for (size_t i = 0; i < iv.size(); i++) tp[(size_t)((r + iv[i]) % 12)] = i == 0 ? 1.2 : 1.0;
            double dot = 0, tn = 0; for (int k = 0; k < 12; k++) { dot += c[(size_t)k] * tp[(size_t)k]; tn += tp[(size_t)k] * tp[(size_t)k]; }
            double sc = dot / (cn * std::sqrt(tn)) - 0.025 * (double)iv.size();
            if (sc > best) { best = sc; root = r; type = t; }
        }
    return best;
}
}

std::array<double, 12> chromaOf(const SamplePoints& p, const s950::Sample& s, size_t from, size_t to, double tuning) {
    (void)p; return chromaFromPeaks(spectralPeaks(s, from, to), tuning);
}

HarmonyGuess analyseHarmony(const SamplePoints& p, const s950::Sample& s) {
    HarmonyGuess g;
    const size_t n = s.data.size();
    if (n < 2048 || s.rate <= 0) return g;
    const size_t a = toIndex(p.start, n), b = toIndex(p.end, n);
    if (b <= a + 2048) return g;
    // 1. one clear note?
    double clarity = 0;
    const double note = detectPitchNote(p, s, &clarity);
    // 2. chroma over the whole region, and over four parts to see whether the harmony changes
    const size_t skip = (b - a) / 20;                                      // past the attack
    auto all = spectralPeaks(s, a + skip, b);
    if (all.empty()) return g;
    const double tuning = tuningOf(all);
    const auto chroma = chromaFromPeaks(all, tuning);
    int root = 0, type = 0;
    const double score = bestChord(chroma, root, type);
    int same = 0, parts = 0;
    for (int q = 0; q < 4; q++) {
        const size_t qa = a + skip + (b - a - skip) * (size_t)q / 4, qb = a + skip + (b - a - skip) * (size_t)(q + 1) / 4;
        auto pk = spectralPeaks(s, qa, qb);
        if (pk.empty()) continue;
        int r2, t2; bestChord(chromaFromPeaks(pk, tuning), r2, t2);
        parts++; same += (r2 == root);
    }
    // how many note names are clearly present
    int strong = 0; for (double v : chroma) strong += v > 0.35;
    g.tuningCents = tuning;
    if (note >= 0 && clarity > 0.8 && strong <= 3) {                        // a single note (its harmonics look like a chord)
        g.kind = HarmonyGuess::Note; g.note = note; g.confidence = clarity;
        g.rootPc = (((int)std::lround(note)) % 12 + 12) % 12;
        const int semi = (int)std::lround(note), cents = (int)std::lround((note - semi) * 100.0);
        g.name = std::string(kPcName[g.rootPc]) + std::to_string(semi / 12 - 2) + (cents ? (cents > 0 ? " +" : " ") + std::to_string(cents) + " cents" : "");
        return g;
    }
    if (score > 0.78 && parts > 0 && same * 4 >= parts * 3) {              // one steady chord
        g.kind = HarmonyGuess::Chord; g.rootPc = root; g.confidence = std::min(1.0, score);
        g.name = std::string(kPcName[root]) + " " + chordTypes()[(size_t)type].name;
        // octave: the lowest strong partial with the root's note name
        double low = 1e9;
        for (auto& pk : all) {
            const double m = pk.midi - tuning / 100.0; const int nn = (int)std::lround(m);
            if ((nn % 12 + 12) % 12 == root && pk.weight > 0.3 && std::fabs(m - nn) < 0.3) low = std::min(low, (double)nn);
        }
        if (low > 200) low = 48 + root;
        g.note = low + tuning / 100.0;
        return g;
    }
    // 3. changing harmony: key by Krumhansl-Kessler profiles
    static const double maj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
    static const double mnr[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
    auto corr = [&](const double* prof, int k) {
        double mx = 0, my = 0; for (int i = 0; i < 12; i++) { mx += chroma[(size_t)i]; my += prof[i]; } mx /= 12; my /= 12;
        double sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; i++) { const double x = chroma[(size_t)((i + k) % 12)] - mx, y = prof[i] - my; sxy += x * y; sxx += x * x; syy += y * y; }
        return sxy / std::sqrt(sxx * syy + 1e-12);
    };
    double bestR = -2, second = -2; int bk = 0; bool minor = false;
    for (int k = 0; k < 12; k++)
        for (int m = 0; m < 2; m++) {
            const double r = corr(m ? mnr : maj, k);
            if (r > bestR) { second = bestR; bestR = r; bk = k; minor = m; } else if (r > second) second = r;
        }
    if (bestR < 0.55 || strong >= 10) return g;                            // drums / noise: no key
    g.kind = HarmonyGuess::Key; g.rootPc = bk; g.note = bk; g.confidence = bestR;
    g.name = std::string(kPcName[bk]) + (minor ? " minor" : " major");
    return g;
}

double loopTempo(double seconds, int beats, int* used) {
    if (seconds <= 0) return 0;
    if (beats <= 0) {
        beats = 4;
        for (int b : {4, 8, 16, 32, 2, 64, 1}) { const double t = b * 60.0 / seconds; if (t >= 85 && t < 175) { beats = b; break; } }
    }
    if (used) *used = beats;
    return beats * 60.0 / seconds;
}

size_t snapToZero(const std::vector<int16_t>& d, size_t idx, size_t radius) {
    if (d.size() < 2) return idx;
    idx = std::min(idx, d.size() - 1);
    for (size_t r = 0; r <= radius; r++) {
        for (int sgn : {-1, 1}) {
            long j = (long)idx + sgn * (long)r;
            if (j < 1 || j >= (long)d.size()) continue;
            if (d[j - 1] < 0 && d[j] >= 0) return (size_t)j;
        }
    }
    return idx;
}
} // namespace s950ui
