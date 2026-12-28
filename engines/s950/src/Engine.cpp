// S950 playback engine. Signal path per voice (docs/MODEL_SPEC.md §3-6):
//   12-bit sample memory -> variable-clock zero-order-hold DAC (band-limited steps)
//   -> MF6 6-pole Butterworth (FILTER, key tracking, VCF envelope, velocity)
//      + switched-capacitor clock leakage
//   -> VCA (8-bit envelope DAC x loudness x velocity)
// Voices are summed, then the fixed output low-pass (4-pole, 21.85 kHz) and the
// output noise floor are applied. Everything runs at an internal rate of
// ~176-192 kHz and is decimated to the host rate.
#include "s950/S950.h"
#include "Dsp.h"
#include "Model.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace s950 {

// ------------------------------------------------------------- model numbers
namespace P {
// MF6 cutoff (Hz) by FILTER units, measured (B1, -20 dB point method, m3_filter.json)
static const double filterTable[][2] = {
    {0, 325}, {20, 327.5}, {30, 494}, {40, 1031}, {50, 2052}, {60, 4336}, {70, 8929}, {80, 21113}, {99, 21113}};
static const double fixedOutFc = model::fixedOutFc, mf6OpenFc = model::mf6OpenFc;  // split fit of FILTER 99 response
static const double keyTrackRefNote = 63;                   // B3 fit
static const double leakRatio = model::leakRatio;           // MF6-50: clock = 50 x cutoff
static const double leakAmp = model::leakAmp;               // -56.7 dB re full scale
static const double noiseRms = model::noiseRms;             // output hiss re full scale
static const double loudnessDbPerUnit = 5.96 / 50.0;
static const double rootCents = 2.0, upCents = -4.0;        // R / Q tests
static const double maxClock = 48000.0 * 3.0844;            // 48 kHz x 2^(19.5/12): +20..+24 fold an octave down
static const int voices = 8;
}

double playbackRatio(double semis, bool authentic, double sampleRate) {
    double r = std::pow(2.0, semis / 12.0);
    if (authentic) {
        r *= std::pow(2.0, ((semis > 0.5 ? P::upCents : P::rootCents) / 1200.0));
        while (sampleRate * r > P::maxClock) r *= 0.5;   // hypothesis: absolute DAC clock limit
    }
    return r;
}

double filterUnitsToHz(double u) {
    constexpr int n = sizeof(P::filterTable) / sizeof(P::filterTable[0]);
    static const struct Logs { double v[n]; Logs() { for (int i = 0; i < n; i++) v[i] = std::log(P::filterTable[i][1]); } } logs;
    if (u <= P::filterTable[0][0]) return P::filterTable[0][1];
    for (int i = 1; i < n; i++)
        if (u <= P::filterTable[i][0]) {
            const double u0 = P::filterTable[i - 1][0], u1 = P::filterTable[i][0];
            return std::exp(logs.v[i - 1] + (logs.v[i] - logs.v[i - 1]) * (u - u0) / (u1 - u0));
        }
    return P::filterTable[n - 1][1];
}

// PROVISIONAL envelope time laws, fitted to the points measured so far.
// stage 0: attack, seconds for a 10-90% rise: A0 ~6 ms, A30 ~0.164 s (quadratic up to 30),
// A72 1.40 s (the CELLO program: the hardware's rise matched within 0.01 s), log-linear above 30.
// stages 1 and 2: decay and release, seconds to -40 dB: R20 ~0.028 s, D50 ~0.155 s (quadratic up
// to 50), R99 10.7 s (the CELLO program on HD1: a steady 3.7 dB/s after note off), log-linear
// from 50 to 99.
double envelopeSeconds(int stage, int v) {
    v = std::clamp(v, 0, 99);
    if (stage == 0) {
        if (v <= 30) return 0.002 + 0.000183 * v * v;
        const double t30 = 0.1667, t72 = 1.40;
        return t30 * std::exp((v - 30) * std::log(t72 / t30) / 42.0);
    }
    if (v <= 50) return 0.005 + 0.00006 * v * v;
    const double t50 = 0.155, t99 = 10.7;
    return t50 * std::exp((v - 50) * std::log(t99 / t50) / 49.0);
}

// ---------------------------------------------------------------- envelope
struct Env {
    enum { Idle, Att, Dec, Rel } st = Idle;
    double level = 0, attStep = 1, decCoef = 0, relCoef = 0, sus = 1;
    void start(const Envelope& e, double ctrlRate) {
        attStep = 1.0 / std::max(1.0, envelopeSeconds(0, e.attack) / 0.8 * ctrlRate);
        decCoef = std::exp(-std::log(100.0) / std::max(1.0, envelopeSeconds(1, e.decay) * ctrlRate));
        relCoef = std::exp(-std::log(100.0) / std::max(1.0, envelopeSeconds(2, e.release) * ctrlRate));
        sus = std::clamp(e.sustain, 0, 99) / 99.0;
        st = Att; level = 0;
    }
    void release() { if (st != Idle) st = Rel; }
    double tick() {
        switch (st) {
        case Att: level += attStep; if (level >= 1) { level = 1; st = Dec; } break;
        case Dec: level = sus + (level - sus) * decCoef; break;
        case Rel: level *= relCoef; if (level < 1e-4) { level = 0; st = Idle; } break;
        default: break;
        }
        return level;
    }
};

// ------------------------------------------------------------------ voice
struct Voice {
    bool active = false, released = false, sampleEnded = false;
    int note = 0, vel = 0; uint64_t age = 0;
    const Sample* s = nullptr; Keygroup kg; int kgIndex = -1;   // kg = copy at note-on; live fields read via kgIndex
    uint32_t idx = 0; double frac = 0; int dir = 1; double inc = 0;
    bool rev = false;                         // live reverse: read backwards towards START
    bool through = false;                     // live play-through: END is the sample's throughEnd
    double baseInc = 0;                       // pitch increment without LFO
    // Aye Track: the region played. Copied from the sample at note-on, so several instruments can
    // play different parts of one sample. ownRev: this voice ignores EngineOptions::reverse.
    uint32_t rStart = 0, rEnd = 0, rLoop = 0; char rReplay = 'O'; bool ownRev = false;
    double lfoPhase = 0, lfoHeld = 0, lfoTime = 0;
    double value = 0, delayed = 0, pending = 0;   // BLEP: output delayed one tick
    Env amp, vcf; double ampGain = 0, baseGain = 1;
    Butterworth<6> mf6; double leakPhase = 0, leakInc = 0, leakAmp = 0;
    // clock leakage oscillator: a rotating phasor (same sine as sin(phase), no sin() per sample)
    double leakC = 1, leakS = 0, leakCr = 1, leakSr = 0, leakSetInc = -1;
    // cutoff caches (recomputed only when their inputs change)
    double ktKey = -1e9, ktMul = 1, ceilInc = -1, ceilFc = 0, lastUnits = -1e9, lastUnitsFc = 0, gainDb = -1e9, gainLin = 1;
    int ctrlCount = 0, tailTicks = 0;

    int sampleAt(uint32_t i) const { return (s && i < s->data.size()) ? s->data[i] : 0; }

    // Advance the read index by one source sample, applying loop / end rules.
    void advance() {
        const uint32_t end = (through && s->throughEnd > rEnd) ? std::min<uint32_t>(s->throughEnd, (uint32_t)s->data.size()) : rEnd;
        const uint32_t ls = (rLoop > 0 && rLoop <= end) ? end - rLoop : end;
        const bool loops = (rReplay == 'L' || rReplay == 'A') && rLoop > 0;
        if (rev) {
            // Reverse = playing the reversed sample: from where it is back to START; a looped
            // sample then loops its first loop-length (the reversed sample's loop).
            if (idx <= rStart) {
                if (!loops) { sampleEnded = true; return; }
                idx = std::min(end, rStart + rLoop) - 1;
            } else idx--;
            return;
        }
        if (dir > 0) {
            idx++;
            if (idx >= end) {
                if (!loops) { sampleEnded = true; idx = end; return; }
                if (rReplay == 'A') { dir = -1; idx = end >= 2 ? end - 2 : 0; if (idx < ls) idx = ls; }
                else idx = ls;
            }
        } else {
            if (idx <= ls) { dir = 1; idx = std::min(ls + 1, end - 1); }
            else idx--;
        }
    }
};

struct Engine::Impl {
    double host = 48000, R = 192000; int os = 4, maxBlock = 512;
    double noiseAmp = P::noiseRms;            // hiss rms at the host rate (same density at any rate)
    double dcA = 0.999, dcX = 0, dcY = 0;     // output coupling (DC blocker)
    double idleSamples = 0;                   // host samples since the last voice ended (idle fast path)
    EngineOptions opt;
    std::vector<Sample> samples; Program prog;
    Voice v[P::voices]; uint64_t ageCounter = 0;
    double bendSemis = 0; int modWheel = 0;
    double lfoPhaseG = 0, lfoHeldG = 0;       // the free-running LFO (key sync off)

    static double lfoShape(int wave, double ph, double held) {
        switch (wave) {
        case EngineOptions::Lfo::Sine: return std::sin(2 * kPi * ph);
        case EngineOptions::Lfo::Square: return ph < 0.5 ? 1.0 : -1.0;
        case EngineOptions::Lfo::SawUp: return 2.0 * ph - 1.0;
        case EngineOptions::Lfo::SawDown: return 1.0 - 2.0 * ph;
        case EngineOptions::Lfo::Random: return held;
        default: return ph < 0.25 ? 4 * ph : (ph < 0.75 ? 2 - 4 * ph : 4 * ph - 4);   // triangle, starts at 0 going up
        }
    }
    // LFO for a voice this control tick: the waveform value -1..1 (returned) and the effective
    // depth 0..1 (depth + wheel, times the delay fade) in `depthOut`.
    double lfoAmount(Voice& vc, double& depthOut) {
        depthOut = 0;
        const auto& L = opt.lfo;
        const double dt = ctrlDiv / R;
        vc.lfoTime += dt;
        const double depth = std::clamp(L.depth + L.wheel * modWheel / 127.0, 0.0, 99.0) / 99.0;
        if (depth <= 0) return 0.0;
        double val;
        if (L.keySync) {
            vc.lfoPhase += L.rateHz * dt;
            if (vc.lfoPhase >= 1.0) { vc.lfoPhase -= std::floor(vc.lfoPhase); vc.lfoHeld = 2 * rng.uniform() - 1; }
            val = lfoShape(L.wave, vc.lfoPhase, vc.lfoHeld);
        } else val = lfoShape(L.wave, lfoPhaseG, lfoHeldG);
        const double d = L.delay * 0.05, fade = d <= 0 ? 1.0 : std::clamp((vc.lfoTime - 0.5 * d) / (0.5 * d), 0.0, 1.0);
        depthOut = depth * fade;
        return val;
    }
    Butterworth<4> outLpf;
    std::vector<double> fir, hist; size_t histPos = 0;
    std::vector<double> buf;
    Rng rng{950};
    static const int ctrlDiv = 16;

    const Sample* find(const std::string& name) const {
        for (auto& s : samples) if (s.name == name) return &s;
        return nullptr;
    }

    // Keygroup values that may change while a note sounds (filter, loudness ...) are read
    // live from the program, so parameter moves are heard on held notes.
    const Keygroup& liveKg(const Voice& vc) const {
        return (vc.kgIndex >= 0 && vc.kgIndex < (int)prog.keygroups.size()) ? prog.keygroups[vc.kgIndex] : vc.kg;
    }
    double gainFor(Voice& vc) const {
        const Keygroup& k = liveKg(vc);
        double velDb = -k.velLoudness * 0.4 * (127 - vc.vel) / 127.0;          // PROVISIONAL
        const double db = k.loudness * P::loudnessDbPerUnit + velDb;
        if (db != vc.gainDb) { vc.gainDb = db; vc.gainLin = std::pow(10.0, db / 20.0); }   // changes only with LOUDNESS / VEL>LOUD
        return vc.gainLin;
    }

    double cutoffFor(Voice& vc, double vcfLevel, double extraUnits = 0) {
        const Keygroup& k = liveKg(vc);
        double units = k.filter + 2.0 * k.vcfAmount * vcfLevel + 0.5 * k.velFilter * (vc.vel / 127.0) + extraUnits;
        if (units != vc.lastUnits) { vc.lastUnits = units; vc.lastUnitsFc = units >= 80 ? P::mf6OpenFc : filterUnitsToHz(units); }
        double fc = vc.lastUnitsFc;
        const double kt = (k.keyFilter / 50.0) * (vc.note - P::keyTrackRefNote);   // key tracking: changes only with KEY-FILTER
        if (kt != vc.ktKey) { vc.ktKey = kt; vc.ktMul = std::exp2(kt / 12.0); }
        fc *= vc.ktMul;
        if (vc.inc != vc.ceilInc) {                                               // the playback rate's ceiling: changes with pitch
            vc.ceilInc = vc.inc; vc.ceilFc = P::mf6OpenFc * std::pow(vc.inc * R / model::ceilingRefRate, model::ceilingExponent);
        }
        fc = std::min(fc, vc.ceilFc);
        return std::clamp(fc, 20.0, P::mf6OpenFc);
    }

    void startVoice(Voice& vc, const Keygroup& kg, int kgIndex, const Sample* s, int note, int vel, const Region* rg = nullptr) {
        vc = Voice();
        vc.active = true; vc.note = note; vc.vel = vel; vc.kg = kg; vc.kgIndex = kgIndex; vc.s = s; vc.age = ++ageCounter;
        vc.rStart = rg ? rg->start : s->start; vc.rEnd = rg ? rg->end : s->end;
        vc.rLoop = rg ? rg->loopLen : s->loopLen; vc.rReplay = rg ? rg->replay : s->replay;
        vc.idx = vc.rStart; vc.frac = 0; vc.dir = 1;
        vc.ownRev = rg != nullptr;
        vc.rev = rg ? rg->reverse : opt.reverse;
        vc.through = opt.playThrough;
        if (vc.rev && vc.rEnd > vc.rStart) vc.idx = vc.rEnd - 1;      // reversed: start from END
        if (rg && rg->offset > 0 && vc.rEnd > vc.rStart) {              // start part-way in
            const uint32_t off = std::min(rg->offset, vc.rEnd - vc.rStart - 1);
            vc.idx = vc.rev ? vc.rEnd - 1 - off : vc.rStart + off;
        }
        vc.value = vc.sampleAt(vc.idx); vc.delayed = 0; vc.pending = 0;
        // amplitude: start from the first sample value with a band-limited step
        double ctrlRate = R / ctrlDiv;
        vc.amp.start(kg.amp, ctrlRate); vc.vcf.start(kg.vcf, ctrlRate);
        vc.baseGain = gainFor(vc);
        vc.mf6.reset();
        updatePitch(vc);
        vc.value = 0;  // the first sample enters as a step from 0
        vc.pending = vc.sampleAt(vc.idx);
    }

    void updatePitch(Voice& vc) {
        const Keygroup& k = vc.kg;
        double semis = k.constPitch ? 0.0 : (vc.note - vc.s->pitch / 16.0);
        semis += k.transpose + k.fine / 16.0 + bendSemis + opt.masterTune / 16.0;
        vc.baseInc = vc.s->rate * playbackRatio(semis, opt.authenticPitch, vc.s->rate) / R;
        vc.inc = vc.baseInc;
    }

    void renderVoice(Voice& vc, double* out, int n) {
        for (int i = 0; i < n; i++) {
            if (vc.ctrlCount-- <= 0) {
                vc.ctrlCount = ctrlDiv - 1;
                if (!vc.ownRev && vc.rev != opt.reverse) { vc.rev = opt.reverse; vc.dir = 1; }   // direction switched while playing
                vc.through = opt.playThrough;                                        // play-through switched while playing
                double a = vc.amp.tick(), f = vc.vcf.tick();
                double q8 = std::round(a * 255.0) / 255.0;                   // 8-bit envelope DAC
                vc.baseGain = gainFor(vc);
                vc.ampGain = q8 * vc.baseGain;
                double lfoDepth = 0;
                const double lfoVal = lfoAmount(vc, lfoDepth), lfo = lfoVal * lfoDepth;
                const int dest = opt.lfo.dest;
                // pitch: +-1 semitone at full depth; amp: gain dips to (1 - depth) at the waveform's bottom
                vc.inc = dest == EngineOptions::Lfo::Pitch && lfoDepth > 0 ? vc.baseInc * std::pow(2.0, lfo / 12.0) : vc.baseInc;
                if (dest == EngineOptions::Lfo::Amp && lfoDepth > 0) vc.ampGain *= 1.0 - lfoDepth * 0.5 * (1.0 - lfoVal);
                double fc = cutoffFor(vc, f, dest == EngineOptions::Lfo::Filter ? 40.0 * lfo : 0.0);
                vc.mf6.set(fc, R);
                double lf = fc * P::leakRatio;
                vc.leakInc = (opt.clockLeakage && lf < 0.45 * R) ? 2 * kPi * lf / R : 0;
                vc.leakAmp = P::leakAmp;
                if (vc.leakInc != vc.leakSetInc) { vc.leakSetInc = vc.leakInc; vc.leakCr = std::cos(vc.leakInc); vc.leakSr = std::sin(vc.leakInc); }
                { const double g = 1.5 - 0.5 * (vc.leakC * vc.leakC + vc.leakS * vc.leakS); vc.leakC *= g; vc.leakS *= g; }   // keep it on the unit circle
                if (vc.amp.st == Env::Idle) { vc.active = false; return; }
            }
            // --- zero-order-hold DAC with 2-point polyBLEP on each step
            double cur = vc.value, prevCorr = 0, curCorr = 0;
            if (vc.pending != 0) {                       // note-start step at t=0
                curCorr += vc.pending * -0.5; cur += vc.pending; vc.pending = 0;
            }
            if (!vc.sampleEnded) {
                vc.frac += vc.inc;
                while (vc.frac >= 1.0) {
                    vc.frac -= 1.0;
                    vc.advance();
                    double nv = vc.sampleEnded ? 0.0 : vc.sampleAt(vc.idx);
                    double h = nv - cur;
                    if (h != 0) {
                        double t = std::min(vc.frac / vc.inc, 0.999999);   // ticks since the step
                        curCorr += h * (-(1 - t) * (1 - t) * 0.5);
                        prevCorr += h * (t * t * 0.5);
                        cur = nv;
                    }
                    if (vc.sampleEnded) break;
                }
            }
            vc.value = cur;
            double outSample = vc.delayed + prevCorr;     // emit previous tick (corrected)
            vc.delayed = cur + curCorr;
            double x = outSample * (1.0 / 2048.0);
            if (vc.leakInc > 0) {                       // phase += leakInc; x += amp * sin(phase)
                const double c = vc.leakC * vc.leakCr - vc.leakS * vc.leakSr;
                vc.leakS = vc.leakC * vc.leakSr + vc.leakS * vc.leakCr; vc.leakC = c;
                x += vc.leakAmp * vc.leakS;
            }
            double y = vc.mf6.tick(x) * vc.ampGain;
            out[i] += y;
            if (vc.sampleEnded && ++vc.tailTicks > (int)(0.05 * R)) { vc.active = false; return; }
        }
    }
};

Engine::Engine() : d(new Impl) {
    d->samples.push_back(factoryTone());
    d->prog = factoryToneProgram();
}
Engine::~Engine() { delete d; }

void Engine::prepare(double hostRate, int maxBlock) {
    d->host = hostRate; d->maxBlock = maxBlock;
    d->noiseAmp = P::noiseRms * std::sqrt(hostRate / model::noiseRefRate);
    d->os = std::max(1, (int)std::lround(176400.0 / hostRate));
    d->R = hostRate * d->os;
    d->outLpf.reset(); d->outLpf.set(P::fixedOutFc, d->R);
    d->dcA = std::exp(-2.0 * kPi * model::outputDcBlockHz / hostRate); d->dcX = d->dcY = 0;
    if (d->os > 1) {
        d->fir = designLowpassFir(32 * d->os + 1, 0.46 / d->os, 9.0);
        d->hist.assign(d->fir.size() * 2, 0.0); d->histPos = 0;
    }
    d->buf.assign((size_t)maxBlock * d->os, 0.0);
    for (auto& v : d->v) v.active = false;
}
void Engine::setOptions(const EngineOptions& o) { d->opt = o; }
const EngineOptions& Engine::options() const { return d->opt; }
void Engine::setSamples(std::vector<Sample> s) { allNotesOff(); for (auto& v : d->v) v.active = false; d->samples = std::move(s); }
void Engine::setProgram(const Program& p) { for (auto& v : d->v) v.active = false; d->prog = p; }
const Program& Engine::program() const { return d->prog; }
const std::vector<Sample>& Engine::samples() const { return d->samples; }
Keygroup& Engine::editableKeygroup(size_t i) { return d->prog.keygroups.at(i); }

void Engine::noteOn(int note, int vel) {
    if (vel <= 0) { noteOff(note); return; }
    for (size_t ki = 0; ki < d->prog.keygroups.size(); ki++) {
        const auto& kg = d->prog.keygroups[ki];
        if (note < kg.loKey || note > kg.hiKey) continue;
        const std::string& nm = (vel >= kg.velSwitch && !kg.loudSample.empty()) ? kg.loudSample : kg.softSample;
        const Sample* s = d->find(nm);
        if (!s || s->data.empty()) continue;
        Voice* slot = nullptr;
        for (auto& v : d->v) if (!v.active) { slot = &v; break; }
        if (!slot) {                                   // steal the oldest voice
            slot = &d->v[0];
            for (auto& v : d->v) if (v.age < slot->age) slot = &v;
        }
        d->startVoice(*slot, kg, (int)ki, s, note, vel);
    }
}
// ---- Aye Track additions: play a sample directly, one sounding note at a time.
void Engine::playSample(const Sample* s, const Keygroup& kg, const Region& rg, int note, int vel) {
    choke();
    if (!s || s->data.empty() || rg.end <= rg.start || rg.end > s->data.size()) return;
    Voice* slot = &d->v[0];
    for (auto& v : d->v) { if (!v.active) { slot = &v; break; } if (v.age < slot->age) slot = &v; }
    d->startVoice(*slot, kg, -1, s, note, vel, &rg);
}
void Engine::choke() {
    // about 3 ms to silence: no click, and too short to hear as an overlap
    const double c = std::exp(-std::log(1e4) / (0.003 * d->R / Impl::ctrlDiv));
    for (auto& v : d->v) if (v.active) { v.released = true; v.amp.release(); v.amp.relCoef = std::min(v.amp.relCoef, c); }
}
void Engine::kill() { for (auto& v : d->v) { v.active = false; v.s = nullptr; } }
void Engine::pitchOffset(double semis) {
    if (semis == d->bendSemis) return;
    d->bendSemis = semis;
    for (auto& v : d->v) if (v.active && !v.released) d->updatePitch(v);
}
Keygroup* Engine::soundingKeygroup() {
    for (auto& v : d->v) if (v.active && !v.released) return &v.kg;
    return nullptr;
}
// ---- Junglizer additions
void Engine::turnRound(bool backwards) {
    for (auto& v : d->v) if (v.active && !v.released && !v.sampleEnded) { v.rev = backwards; v.dir = 1; }
}
bool Engine::soundingPosition(uint32_t& pos) const {
    for (auto& v : d->v) if (v.active && !v.released && !v.sampleEnded) { pos = v.idx; return true; }
    return false;
}
void Engine::noteOff(int note) {
    for (auto& v : d->v)
        if (v.active && v.note == note && !v.released && !v.kg.oneShot) {
            v.released = true; v.amp.release(); v.vcf.release();
        }
}
void Engine::allNotesOff() { for (auto& v : d->v) if (v.active) { v.released = true; v.amp.release(); v.vcf.release(); } }
void Engine::pitchBend(int v14) {
    d->bendSemis = (v14 - 8192) / 8192.0 * d->opt.pitchBendRange;
    for (auto& v : d->v) if (v.active) d->updatePitch(v);
}
void Engine::modWheel(int v) { d->modWheel = v; }
int Engine::latencySamples() const { return d->os > 1 ? (int)((d->fir.size() - 1) / 2 / d->os) : 0; }
int Engine::voiceStates(VoiceState* out, int max) const {
    int n = 0;
    for (auto& v : d->v) {
        if (!v.active || n >= max) continue;
        out[n].note = v.note; out[n].keygroup = v.kgIndex; out[n].position = v.idx; out[n].released = v.released;
        if (v.s) out[n].sample = v.s->name; else out[n].sample.clear();
        n++;
    }
    return n;
}
int Engine::activeVoices() const { int c = 0; for (auto& v : d->v) c += v.active; return c; }

void Engine::process(float* outL, float* outR, int n) {
    Impl& m = *d;
    const int N = n * m.os;
    if ((int)m.buf.size() < N) m.buf.assign(N, 0.0);
    std::fill(m.buf.begin(), m.buf.begin() + N, 0.0);
    if (!m.opt.lfo.keySync) {                     // the free-running LFO moves on once per block
        m.lfoPhaseG += m.opt.lfo.rateHz * n / m.host;
        if (m.lfoPhaseG >= 1.0) { m.lfoPhaseG -= std::floor(m.lfoPhaseG); m.lfoHeldG = 2 * m.rng.uniform() - 1; }
    }
    bool any = false;
    for (auto& v : m.v) if (v.active) { m.renderVoice(v, m.buf.data(), N); any = true; }
    const double g = 0.5 * std::pow(10.0, m.opt.outputGainDb / 20.0);
    // Idle: once no voice has played for 0.25 s the output filter and decimator have nothing
    // left in them (their tails are far below the noise floor), so only the hiss is produced.
    m.idleSamples = any ? 0 : m.idleSamples + n;
    if (m.idleSamples > 0.25 * m.host) {
        for (int j = 0; j < n; j++) {
            double y = 0;
            { const double hp = y - m.dcX + m.dcA * m.dcY; m.dcX = y; m.dcY = hp; y = hp; }
            if (m.opt.noiseFloor) y += m.noiseAmp * m.rng.gauss();
            const float o = (float)(y * g);
            outL[j] = o; if (outR) outR[j] = o;
        }
        return;
    }
    for (int i = 0; i < N; i++) m.buf[i] = m.outLpf.tick(m.buf[i]);
    for (int j = 0; j < n; j++) {
        double y;
        if (m.os == 1) y = m.buf[j];
        else {
            const size_t L = m.fir.size();
            for (int k = 0; k < m.os; k++) {      // push os samples into the double-length ring
                m.histPos = (m.histPos == 0 ? L : m.histPos) - 1;
                m.hist[m.histPos] = m.hist[m.histPos + L] = m.buf[j * m.os + k];
            }
            y = 0; const double* h = &m.hist[m.histPos];
            // the FIR is symmetric (odd length): pair the taps, half the multiplies
            const size_t half = L / 2;
            for (size_t t = 0; t < half; t++) y += m.fir[t] * (h[t] + h[L - 1 - t]);
            y += m.fir[half] * h[half];
        }
        { const double hp = y - m.dcX + m.dcA * m.dcY; m.dcX = y; m.dcY = hp; y = hp; }   // AC-coupled output
        if (m.opt.noiseFloor) y += m.noiseAmp * m.rng.gauss();
        float o = (float)(y * g);
        outL[j] = o; if (outR) outR[j] = o;
    }
}

std::vector<double> designLowpassFir(int taps, double fcNorm, double beta) {
    auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
    std::vector<double> h(taps); double sum = 0, M = taps - 1;
    for (int i = 0; i < taps; i++) {
        double x = i - M / 2;
        double sinc = (x == 0) ? 2 * fcNorm : std::sin(2 * kPi * fcNorm * x) / (kPi * x);
        double r = 2.0 * i / M - 1.0;
        h[i] = sinc * i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / i0(beta);
        sum += h[i];
    }
    for (auto& v : h) v /= sum;
    return h;
}
} // namespace s950
