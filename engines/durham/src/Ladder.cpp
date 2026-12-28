#include "sl/ajh/Ladder.h"
#include "sl/ajh/LadderModel.h"

#include <algorithm>
#include <cmath>

namespace sl::ajh
{
static constexpr double kPi = 3.14159265358979323846;


// ---------------------------------------------------------------- PCHIP (scipy rule)
double pchip (const double* x, const double* y, int n, double v)
{
    auto slope = [&] (int i) { return (y[i + 1] - y[i]) / (x[i + 1] - x[i]); };
    auto deriv = [&] (int i) -> double
    {
        if (n == 2) return slope (0);
        if (i == 0 || i == n - 1)
        {
            const bool first = i == 0;
            const double h0 = first ? x[1] - x[0] : x[n - 1] - x[n - 2];
            const double h1 = first ? x[2] - x[1] : x[n - 2] - x[n - 3];
            const double m0 = first ? slope (0) : slope (n - 2);
            const double m1 = first ? slope (1) : slope (n - 3);
            double d = ((2 * h0 + h1) * m0 - h0 * m1) / (h0 + h1);
            if ((d > 0) != (m0 > 0) || m0 == 0) d = 0;
            else if ((m0 > 0) != (m1 > 0) && std::abs (d) > 3 * std::abs (m0)) d = 3 * m0;
            return d;
        }
        const double m0 = slope (i - 1), m1 = slope (i);
        if (m0 == 0 || m1 == 0 || (m0 > 0) != (m1 > 0)) return 0.0;
        const double h0 = x[i] - x[i - 1], h1 = x[i + 1] - x[i];
        const double w1 = 2 * h1 + h0, w2 = h1 + 2 * h0;
        return (w1 + w2) / (w1 / m0 + w2 / m1);
    };
    if (v <= x[0]) return y[0] + (v - x[0]) * deriv (0);
    if (v >= x[n - 1]) return y[n - 1] + (v - x[n - 1]) * deriv (n - 1);
    int i = 0;
    while (v > x[i + 1]) ++i;
    const double h = x[i + 1] - x[i], t = (v - x[i]) / h;
    const double d0 = deriv (i), d1 = deriv (i + 1);
    const double t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * y[i] + (t3 - 2 * t2 + t) * h * d0
         + (-2 * t3 + 3 * t2) * y[i + 1] + (t3 - t2) * h * d1;
}

template <size_t N> constexpr int count (const double (&)[N]) { return (int) N; }

double cutoffHzFromCv (double volts)
{
    static double lg[sizeof (model::cutoffHz) / sizeof (double)];
    static bool init = false;
    if (! init) { for (int i = 0; i < count (model::cutoffHz); ++i) lg[i] = std::log2 (model::cutoffHz[i]); init = true; }
    return std::exp2 (pchip (model::cutoffCv, lg, count (model::cutoffCv), volts));
}

double cvFromCutoffHz (double hz)
{
    // monotone: bisect the forward map
    double lo = -6.0, hi = 14.0;
    for (int i = 0; i < 60; ++i)
    {
        const double mid = 0.5 * (lo + hi);
        (cutoffHzFromCv (mid) < hz ? lo : hi) = mid;
    }
    return 0.5 * (lo + hi);
}

double kFromEmpCv (double volts)
{
    const int n = count (model::empCv);
    volts = std::clamp (volts, model::empCv[0], model::empCv[n - 1]);
    return std::max (0.0, pchip (model::empCv, model::empK, n, volts));
}

double kFromEmphasisKnob (double knob) { return kFromEmpCv (0.4 * std::clamp (knob, 0.0, 10.0)); }

double input1GainDb (double knob)
{
    knob = std::clamp (knob, 0.0, 10.0);
    if (knob < 2.0) return 20.0 * std::log10 (std::max (knob, 1e-4) / 2.0);   // pot running out to silence
    return pchip (model::input1Knob, model::input1GainDb, count (model::input1Knob), knob);
}

// ---------------------------------------------------------------- LadderCore
static void hpCoefs (double f, double fs, double& b, double& a)
{
    const double K = std::tan (kPi * f / fs);
    b = 1.0 / (1.0 + K);
    a = (1.0 - K) / (1.0 + K);
}

void LadderCore::prepare (double internalRate)
{
    fs = internalRate;
    hpCoefs (model::inputHpHz, fs, bi, ai);
    setFeedbackHighpass (model::fbHpA);
    delay = std::clamp (model::loopDelaySec * fs, 1.0, 3.0);
    reset();
}

void LadderCore::reset()
{
    h1x = h1y = h2x = h2y = fbx = fby = 0.0;
    st.fill (0.0); yo.fill (0.0); tyo.fill (0.0);
    p1 = p2 = p3 = 0.0;
}

void LadderCore::setFeedbackHighpass (double hz) { hpCoefs (hz, fs, bh, ah); }

// ---------------------------------------------------------------- Oversampler
static double besselI0 (double x)
{
    double s = 1.0, t = 1.0;
    for (int k = 1; k < 60; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; if (t < 1e-14 * s) break; }
    return s;
}

void Oversampler::prepare (int factor, int maxBlock)
{
    (void) maxBlock;
    N = std::max (1, factor);
    if (N == 1) { taps = { 1.0 }; P = 1; reset(); return; }
    // passband 0.42, stopband 0.50 of the host rate, about 90 dB
    const double fpass = 0.42, fstop = 0.50;
    const double dw = 2.0 * kPi * (fstop - fpass) / N;           // at the internal rate
    const double A = 90.0, beta = 0.1102 * (A - 8.7);
    int L = (int) std::ceil ((A - 8.0) / (2.285 * dw)) + 1;
    P = (L + N - 1) / N;
    L = P * N;
    taps.assign ((size_t) L, 0.0);
    const double fc = 0.5 * (fpass + fstop) / N;                 // cycles per internal sample
    const double M = (L - 1) / 2.0;
    double sum = 0.0;
    for (int i = 0; i < L; ++i)
    {
        const double t = i - M;
        const double sinc = t == 0.0 ? 2.0 * fc : std::sin (2.0 * kPi * fc * t) / (kPi * t);
        const double r = (i - M) / M;
        const double w = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / besselI0 (beta);
        taps[(size_t) i] = sinc * w;
        sum += taps[(size_t) i];
    }
    for (auto& h : taps) h /= sum;                               // unity DC gain
    reset();
}

void Oversampler::reset()
{
    const int L = (int) taps.size();
    phaseTaps.assign ((size_t) (N * P), 0.0);
    for (int ph = 0; ph < N; ++ph)
        for (int k = 0; k < P; ++k)   // window[j] = sample (newest - (P-1-j)), so tap index k = P-1-j
            phaseTaps[(size_t) (ph * P + (P - 1 - k))] = taps[(size_t) (k * N + ph)] * N;
    revTaps.assign ((size_t) L, 0.0);
    for (int k = 0; k < L; ++k) revTaps[(size_t) (L - 1 - k)] = taps[(size_t) k];
    upHist.assign ((size_t) (2 * P), 0.0); upPos = 0;
    dnHist.assign ((size_t) (2 * L), 0.0); dnPos = 0;
}

static inline double dot (const double* a, const double* b, int n)
{
    double s0 = 0, s1 = 0, s2 = 0, s3 = 0;
    int i = 0;
    for (; i + 4 <= n; i += 4) { s0 += a[i] * b[i]; s1 += a[i + 1] * b[i + 1]; s2 += a[i + 2] * b[i + 2]; s3 += a[i + 3] * b[i + 3]; }
    for (; i < n; ++i) s0 += a[i] * b[i];
    return (s0 + s1) + (s2 + s3);
}

void Oversampler::up (const float* in, int n, double* out)
{
    if (N == 1) { for (int i = 0; i < n; ++i) out[i] = in[i]; return; }
    for (int i = 0; i < n; ++i)
    {
        // write the sample twice (pos and pos+P) so [pos+1 .. pos+P] is the last P samples, oldest first
        upPos = (upPos + 1) % P;
        upHist[(size_t) upPos] = upHist[(size_t) (upPos + P)] = in[i];
        const double* w = upHist.data() + upPos + 1;
        for (int ph = 0; ph < N; ++ph)
            out[(size_t) i * N + ph] = dot (phaseTaps.data() + (size_t) ph * P, w, P);
    }
}

void Oversampler::down (const double* in, int n, float* out)
{
    if (N == 1) { for (int i = 0; i < n; ++i) out[i] = (float) in[i]; return; }
    const int L = (int) taps.size();
    for (int i = 0; i < n; ++i)
    {
        for (int ph = 0; ph < N; ++ph)
        {
            dnPos = (dnPos + 1) % L;
            dnHist[(size_t) dnPos] = dnHist[(size_t) (dnPos + L)] = in[(size_t) i * N + ph];
        }
        out[i] = (float) dot (revTaps.data(), dnHist.data() + dnPos + 1, L);
    }
}

// ---------------------------------------------------------------- quality
int qualityFactor (double hostRate, int quality)
{
    const double target = quality >= 2 ? 340000.0 : (quality == 1 ? 170000.0 : 85000.0);
    int f = 2;
    while (hostRate * f < target && f < 8) f *= 2;
    return f;
}

void LoopDelayComp::prepare (double hostRate, int factor, int refFactor)
{
    on = factor < refFactor;
    const double rate = hostRate * factor, rRef = hostRate * refFactor, T = 1.0 / rate, Tr = 1.0 / rRef;
    const double fcMax = std::min (0.45 * rate, 30000.0);
    lo = std::log2 (5.0);
    const double hi = std::log2 (fcMax);
    invStep = (size - 1) / (hi - lo);
    tab.assign ((size_t) size, Point { 0, 0, 1, 1, 4 });
    const double dRef = std::clamp (model::loopDelaySec * rRef, 1.0, 3.0);
    const double d = std::clamp (model::loopDelaySec * rate, 1.0, 3.0);   // what LadderCore uses at this rate
    for (int i = 0; i < size; ++i)
    {
        const double fc = std::exp2 (lo + i / invStep);
        Point& p = tab[(size_t) i];
        const double g = std::tan (kPi * std::min (fc, 0.45 * rate) / rate);
        p.g0 = p.gFull = g;
        // where the reference (High) loop oscillates: four TPT poles plus its loop delay give -pi
        const double gRef = std::tan (kPi * std::min (fc, 0.45 * rRef) / rRef);
        auto phase = [&] (double w) { return 4.0 * std::atan (std::tan (0.5 * w * Tr) / gRef) + w * Tr * dRef - kPi; };
        double a = 1e-3, b = 0.98 * kPi * rRef;
        for (int it = 0; it < 60; ++it) { const double mid = 0.5 * (a + b); (phase (mid) > 0.0 ? b : a) = mid; }
        const double w0 = 0.5 * (a + b);
        const double ur = std::tan (0.5 * w0 * Tr) / gRef;
        p.kc = (1.0 + ur * ur) * (1.0 + ur * ur);
        if (! on) continue;
        {
            // the threshold of this rate's loop with the uncorrected g: scale k so k / threshold matches High
            auto ph0 = [&] (double w) { return 4.0 * std::atan (std::tan (0.5 * w * T) / g) + w * T * d - kPi; };
            double a0 = 1e-3, b0 = 0.98 * kPi * rate;
            for (int it = 0; it < 60; ++it) { const double mid = 0.5 * (a0 + b0); (ph0 (mid) > 0.0 ? b0 : a0) = mid; }
            const double u0 = std::tan (0.25 * (a0 + b0) * T) / g;
            p.kScale0 = (1.0 + u0 * u0) * (1.0 + u0 * u0) / p.kc;
        }
        const double phaseLeft = kPi - w0 * T * d;   // what the four poles must supply at this rate
        if (phaseLeft <= 0.05 || 0.5 * w0 * T >= 1.55) continue;   // beyond correction: leave as is
        const double uw = std::tan (0.5 * w0 * T);
        const double gNew = uw / std::tan (phaseLeft / 4.0);
        const double u = uw / gNew;
        p.gFull = gNew;
        p.kScale = (1.0 + u * u) * (1.0 + u * u) / p.kc;
    }
}

// ---------------------------------------------------------------- DurhamLadder
static int pickFactor (double hostRate)
{
    // keep the internal rate at about 350 kHz or more: the fitted 3.3 us loop delay needs >= 1 sample
    int f = 1;
    while (hostRate * f < 340000.0 && f < 8) f *= 2;
    return f;
}

void DurhamLadder::prepare (double hr, int maxBlock, int numChannels, int forceFactor)
{
    hostRate = hr;
    factor = forceFactor > 0 ? forceFactor : pickFactor (hr);
    rate = hostRate * factor;
    channels = std::max (1, numChannels);
    maxN = std::max (1, maxBlock);
    cores.assign ((size_t) channels, LadderCore());
    os.assign ((size_t) channels, Oversampler());
    for (int c = 0; c < channels; ++c)
    {
        cores[(size_t) c].prepare (rate);
        os[(size_t) c].prepare (factor, maxN);
    }
    buf.assign ((size_t) maxN * factor, 0.0);
    wet.assign ((size_t) maxN, 0.0f);
    fcRamp.assign ((size_t) maxN * factor, 0.0);
    const int lat = getLatencySamples();
    dryDelay.assign ((size_t) channels, std::vector<float> ((size_t) std::max (1, lat), 0.0f));
    dryPos.assign ((size_t) channels, 0);
    reset();
}

void DurhamLadder::reset()
{
    for (auto& c : cores) c.reset();
    for (auto& o : os) o.reset();
    logFcNow = std::log2 (std::clamp (target.cutoffHz, 10.0, 0.45 * rate));
    kNow = kFromEmphasisKnob (target.emphasis);
    for (auto& d : dryDelay) std::fill (d.begin(), d.end(), 0.0f);
    std::fill (dryPos.begin(), dryPos.end(), 0);
}

int DurhamLadder::getLatencySamples() const
{
    return os.empty() ? 0 : (int) std::lround (os[0].getLatencySamples());
}

void DurhamLadder::process (float* const* ch, int numCh, int n)
{
    numCh = std::min (numCh, channels);
    const Params p = target;
    // drive staging (see MODEL_SPEC: output = y4 * 10^(G/20) / a2, independent of the knob)
    const double a = model::driveScaleAt2 * std::pow (10.0, (input1GainDb (p.input) + (p.j1 ? model::j1GainDb : 0.0)) / 20.0);
    const double inGain = std::pow (10.0, p.levelDb / 20.0) * a;
    const double outGain = std::pow (10.0, (model::outputGainDbAt2 - model::interfaceLoopDb + p.outputDb) / 20.0) / model::driveScaleAt2
                         / std::pow (10.0, p.levelDb / 20.0);
    const double mix = std::clamp (p.mix, 0.0, 1.0);

    for (int start = 0; start < n; start += maxN)
    {
        const int m = std::min (maxN, n - start);
        const int M = m * factor;
        // cutoff: smooth in log2(Hz), 10 ms, then a linear ramp across the internal samples
        const double logTarget = std::log2 (std::clamp (p.cutoffHz, 10.0, 0.45 * rate));
        const double aFc = 1.0 - std::exp (-1.0 / (0.010 * hostRate));
        // vactrol: one-pole lag on k with separate rise and fall times
        const double kTarget = kFromEmphasisKnob (p.emphasis);
        for (int i = 0; i < m; ++i)
        {
            const double l0 = logFcNow;
            logFcNow += aFc * (logTarget - logFcNow);
            const double f0 = std::exp2 (l0), f1 = std::exp2 (logFcNow);
            for (int j = 0; j < factor; ++j)
            {
                const double f = f0 + (f1 - f0) * (double) (j + 1) / factor;
                fcRamp[(size_t) i * factor + j] = std::tan (kPi * std::min (f, 0.45 * rate) / rate);
            }
        }
        const double tauK = kTarget > kNow ? model::vactrolRiseSec : model::vactrolFallSec;
        const double kStart = kNow;
        kNow += (kTarget - kNow) * (1.0 - std::exp (-(double) m / (tauK * hostRate)));
        const double fh = model::fbHpA + model::fbHpB * kNow;

        for (int c = 0; c < numCh; ++c)
        {
            float* x = ch[c] + start;
            auto& core = cores[(size_t) c];
            core.setFeedbackHighpass (fh);
            // dry path, delayed to line up with the oversampler latency
            auto& dl = dryDelay[(size_t) c];
            int& dp = dryPos[(size_t) c];
            for (int i = 0; i < m; ++i) wet[(size_t) i] = (float) (x[i] * inGain);
            os[(size_t) c].up (wet.data(), m, buf.data());
            for (int i = 0; i < M; ++i)
            {
                const double kk = kStart + (kNow - kStart) * (double) (i + 1) / M;
                buf[(size_t) i] = core.tick (buf[(size_t) i], fcRamp[(size_t) i], kk);
            }
            os[(size_t) c].down (buf.data(), m, wet.data());
            const int L = (int) dl.size();
            for (int i = 0; i < m; ++i)
            {
                const float dry = dl[(size_t) dp];   // written L samples ago = the oversampler latency
                dl[(size_t) dp] = x[i];
                dp = (dp + 1) % L;
                x[i] = (float) (mix * wet[(size_t) i] * outGain + (1.0 - mix) * (getLatencySamples() > 0 ? dry : x[i]));
            }
        }
    }
}

double DurhamLadder::responseDb (double f, double fc, double k, double inputKnob, bool j1)
{
    // analog small-signal model (vcf_global): G * Hin * L / (1 + k Fh e^{-s tau} L), module levels
    const double w = 2 * kPi * f;
    auto cdiv = [] (double ar, double ai, double br, double bi, double& r, double& i)
    { const double d = br * br + bi * bi; r = (ar * br + ai * bi) / d; i = (ai * br - ar * bi) / d; };
    // one pole 1/(1 + jw/wc)
    double pr, pi; cdiv (1, 0, 1, w / (2 * kPi * fc), pr, pi);
    double l2r = pr * pr - pi * pi, l2i = 2 * pr * pi;          // P^2
    double Lr = l2r * l2r - l2i * l2i, Li = 2 * l2r * l2i;      // P^4
    const double fh = model::fbHpA + model::fbHpB * k;
    double hr, hi; cdiv (0, w, 2 * kPi * fh, w, hr, hi);        // jw/(jw + wh)
    const double ph = -w * model::loopDelaySec;
    const double er = std::cos (ph), ei = std::sin (ph);
    // T = k * Fh * e * L
    double tr = hr * er - hi * ei, ti = hr * ei + hi * er;
    double t2r = tr * Lr - ti * Li, t2i = tr * Li + ti * Lr;
    t2r *= k; t2i *= k;
    double Hr, Hi; cdiv (Lr, Li, 1 + t2r, t2i, Hr, Hi);
    double cr, ci; cdiv (0, w, 2 * kPi * model::inputHpHz, w, cr, ci);   // input coupling (x2)
    const double c2r = cr * cr - ci * ci, c2i = 2 * cr * ci;
    const double outR = Hr * c2r - Hi * c2i, outI = Hr * c2i + Hi * c2r;
    const double mag = std::sqrt (outR * outR + outI * outI);
    const double gDb = model::outputGainDbAt2 - model::interfaceLoopDb + input1GainDb (inputKnob) + (j1 ? model::j1GainDb : 0.0);
    return 20 * std::log10 (std::max (mag, 1e-12)) + gDb;
}
} // namespace sl::ajh
