// A recording of somebody playing one note, or hitting a drum once, moved about to be the note that's wanted. Slides, sways and shakes come from Line, as
// they do for the instruments that are worked out, so it's the same playing on a real instrument.
#pragma once
#include "takes.h"

namespace acoustic
{
struct Take
{
    const Zone* z = nullptr; const int16_t* d = nullptr; Line line; double pos = 0, inc = 1, to = 1; float ratio = 1, env = 0, up = 1, down = 0.999f, gain = 0, k1 = 1, l1 = 0, l2 = 0, mute = 1, muted = 1, scale = 1, pan = 0, bend = 0, bendT = 0.1f, t = 0, shift = 0, tilt = 0, tl = 0; int wait = 0 /* a hand's not a clock */, left = 0, age = 0, who = 0, ins = 0, group = 0, end = 0; bool on = false, drum = false; const int16_t* dr = nullptr; float yr = 0, r1 = 0, r2 = 0; /* the other channel, if there is one */
    /** Instruments that share somebody else's recording. */
    static int from (int i) { switch (i) { case iChikari: return iSitar; case iPipeDrone: return iPipes; case iBoxBass: return iBox; case iPrepared: return iPiano; default: return i; } }
    static bool held (int i) { return (i >= iFiddle && i <= iBoxBass) || i == iBansuri || i == iNay || i == iViola || i == iTenor || i == iHarp; }
    static bool struck (int i) { return i == iTabla || i == iDarbuka || i == iRiq || i == iBodhran || i == iBongo || i == iKit || i == iHard; }
    /** One thing at a time, for anybody with one mouth, one bow or one string in use. */
    static bool alone (int i) { return i == iBansuri || i == iNay || i == iWhistle || i == iFiddle || i == iPipes || i == iTenor || i == iSitar || i == iOud || i == iBass || i == iLowGuitar; }
    static float letGo (int i) { switch (i) { case iSitar: return 0.9f; case iChikari: return 2.5f; case iTanpura: return 4.0f; case iOud: return 0.35f; case iQanun: return 0.5f; case iBouzouki: return 0.35f; case iPiano: return 0.3f; case iPrepared: return 0.5f; case iBass: return 0.16f; case iGuitar: return 0.09f; case iLowGuitar: return 0.08f; case iBansuri: return 0.10f; case iNay: return 0.12f; case iWhistle: return 0.05f; case iFiddle: return 0.10f; case iViola: return 2.2f; case iPipes: return 0.03f; case iPipeDrone: return 0.15f; case iTenor: return 0.08f; default: return 0.06f; } }
    /** What each is turned up by, so that they sit where the worked-out ones did. */
    static float level (int i) { switch (i) { case iSitar: return 1.05f; case iChikari: return 0.36f; case iTanpura: return 0.4f; case iBansuri: return 1.1f; case iTabla: return 0.66f; case iOud: return 1.1f; case iQanun: return 1.0f; case iNay: return 0.87f; case iDarbuka: return 1.05f; case iRiq: return 0.85f; case iFiddle: return 0.68f; case iWhistle: return 0.9f; case iPipes: return 0.92f; case iPipeDrone: return 0.35f; case iBox: return 0.68f; case iBoxBass: return 0.44f; case iBouzouki: return 0.86f; case iBodhran: return 1.0f; case iViola: return 0.60f; case iPiano: return 0.78f; case iPrepared: return 0.42f; case iBongo: return 0.85f; case iTenor: return 1.1f; case iBass: return 0.86f; case iKit: return 2.1f; case iGuitar: return 0.76f; case iHarp: return 0.95f; case iLowGuitar: return 0.92f; case iHard: return 2.8f; default: return 0.5f; } }
    /** How loud each part of a kit is next to the rest of it. */
    static float part (int i, int k) { const bool hard = i == iHard; switch (k) { case kKick: return hard ? 1.25f : 1.15f; case kSnare: return hard ? 1.1f : 1.0f; case kRim: return 0.75f; case kRide: return hard ? 0.55f : 0.8f; case kCrash: return hard ? 0.75f : 0.8f; case kHatShut: return hard ? 0.55f : 0.6f; case kHatFoot: return 0.5f; case kBrush: return 0.45f; case kTap: return 0.6f; default: return 1.0f; } }
    void set (const Zone* q, const int16_t* pcm, float sr) { z = q; d = pcm + q->at; dr = q->right ? d + q->right : nullptr; r1 = r2 = yr = 0; ratio = 44100 / sr; scale = (q->pack == pViolin || q->pack == pViola ? 1.6f : 1.2f) / 32768; end = q->loop > 0 ? q->len - 8 : q->len - 4; on = true; age = 0; l1 = l2 = tl = t = 0; }
    static float fall (float secs, float sr) { return std::exp (-6.9f / (secs * sr)); }
    void tone (float vel, float dull, float sr)
    {
        float hz = 4200 * std::exp2 (2.3f * vel) * (1 - 0.86f * dull); if (ins == iViola) hz = std::min (hz, 5200.0f); if (ins == iPrepared) hz = 1500; if (ins == iPipeDrone) hz = 2200; if (ins == iBoxBass) hz = std::min (hz, 2600.0f); if (drum) hz = 5600 * std::exp2 (2.6f * vel) * (1 - 0.6f * dull); if (drum && z->vel > 0) hz = 19000 * std::min (1.0f, std::pow (vel * 127 / (float) z->vel, 0.8f)) * (1 - 0.6f * dull); /* it was played this softly, so there's little to take off */ if (ins == iHard || ins == iGuitar) hz *= 1.6f; k1 = hz > 0.33f * sr ? 1.0f : 1 - std::exp (-6.2831853f * hz / sr);
    }
    void start (const Event& e, const Zone* q, const int16_t* pcm, float secs, float sr, float cents, float jawari)
    {
        set (q, pcm, sr); drum = false; ins = e.ins; who = e.who; group = 0; const float v = e.vel / 127.0f; line.start (e, secs); shift = cents / 100 - q->root; turn (sr); inc = to; left = std::max (1, (int) (secs * sr)); gain = level (ins) * std::pow (v, 1.25f); tone (v, e.dull, sr); pan = 0; env = 1; up = 1; down = fall (letGo (ins) * 1.6f, sr); muted = mute = 1; pos = 0;
        if ((ins == iGuitar || ins == iLowGuitar) && e.dull > 0.5f) { mute = fall (0.42f - 0.34f * e.dull + 0.10f, sr); down = fall (0.05f, sr); } if (ins == iPrepared) mute = fall (0.9f, sr); tilt = ins == iSitar || ins == iChikari || ins == iTanpura ? std::clamp (0.9f * (jawari - 0.9f), -0.7f, 1.0f) : 0.0f; if (ins == iTanpura) { env = 0; up = 1 - std::exp (-1 / (0.006f * sr)); }
        if (held (ins)) { if (ins == iViola) { pos = q->speak; env = 0; up = 1 - std::exp (-1 / (0.55f * sr)); } else if (secs < 0.16f) { pos = std::max (0.0f, (float) q->speak - 0.012f * 44100); env = 0; up = 1 - std::exp (-1 / (0.003f * sr)); } else if (secs < 0.35f) pos = std::max (0.0f, (float) q->speak - 0.03f * 44100); }
    }
    /** On the same breath or bow, from a different recording: no new beginning, and the last one fades as this one comes. */
    void carry (const Take& was, const Event& e, const Zone* q, const int16_t* pcm, float secs, float sr)
    {
        start (e, q, pcm, secs, sr, 0, 0.9f); line = was.line; line.pull (e, secs); shift = -q->root; turn (sr); inc = to; pos = std::min ((float) q->speak + 0.11f * 44100, (float) (q->loop > 0 ? q->loop : q->len / 3)); env = 0; up = 1 - std::exp (-1 / (0.011f * sr)); tilt = was.tilt;
    }
    void pull (const Event& e, float secs, float sr) { line.pull (e, secs); left = std::max (1, (int) (secs * sr)); const float v = e.vel / 127.0f; gain += 0.6f * (level (ins) * std::pow (v, 1.25f) - gain); }
    void beat (const Event& e, const Zone* q, const int16_t* pcm, float sr, float sa, float wobble)
    {
        set (q, pcm, sr); drum = true; ins = e.ins; who = e.who; const float v = e.vel / 127.0f; const int k = e.note; bend = 0; bendT = 0.05f; shift = wobble; switch (ins)
        {
            case iTabla: { const bool low = k == tGe || k == tKe; group = low ? 2 : 1; pan = low ? -0.2f : 0.18f; if (k == tGe) { shift += sa - 21 - q->root; bend = e.slide; bendT = 0.10f + 0.2f * e.orn; } else shift += q->root > 0 ? sa - q->root : 0.3f * (sa - 63.2f); break; }
            case iDarbuka: group = 3; pan = k == dDum ? -0.08f : 0.08f; break; case iRiq: group = 4; pan = 0.1f; break; case iBodhran: group = 5; pan = 0.05f; shift += 0.8f * e.slide; break; case iBongo: group = 6; pan = k == 36 ? -0.1f : 0.12f; break; case iKit: case iHard: group = k == kHatShut || k == kHatFoot ? 7 : 0; shift = (k == kRide || k == kCrash ? 0.3f : 1.0f) * wobble + q->root; break;
            default: group = k == kHatShut || k == kHatFoot ? 7 : 0; shift += q->root; pan = k == kHatShut || k == kHatFoot ? -0.28f : k == kRide ? 0.32f : k == kCrash ? -0.3f : k == kLow ? 0.3f : k == kMid ? 0.1f : k == kHigh || k == kRim ? -0.12f : k == kBrush ? -0.15f : 0.0f; break;
        }
        gain = level (ins) * std::pow (v, 1.5f); if (ins == iKit || ins == iHard) gain *= part (ins, k); if (dr) pan = 0; tone (v, e.dull, sr); env = 1; up = 1; down = fall (0.1f, sr); left = 1 << 30; muted = mute = 1; tilt = 0; pos = 0; if (k == kBrush && ins == iKit) { env = 0; up = 1 - std::exp (-1 / ((0.02f + 0.06f * e.orn) * sr)); } turn (sr); inc = to;
    }
    void stop (float secs, float sr) { left = 0; down = std::min (down, fall (secs * 1.6f, sr)); }
    void turn (float sr) { float p; if (drum) { t += 16 / sr; p = shift + (bend != 0 ? bend * (1 - std::exp (-t / bendT)) : 0.0f); } else p = line.step (16 / sr) + shift; to = ratio * std::exp2 ((double) p / 12); }
    /** The left, or the only one. yr is the right. */
    float tick (float sr)
    {
        if (wait > 0) { --wait; return yr = 0; } if ((++age & 15) == 0) turn (sr); inc += (to - inc) * 0.08; if (left > 0) { --left; env += (1 - env) * up; } else { env *= down; if (env < 1e-4f) { on = false; return 0; } }
        const int i = (int) pos; const float f = (float) (pos - i); const float a = d[i > 0 ? i - 1 : 0], b = d[i], c = d[i + 1], e = d[i + 2]; float y = scale * (b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)))); if (dr) { const float a2 = dr[i > 0 ? i - 1 : 0], b2 = dr[i], c2 = dr[i + 1], e2 = dr[i + 2]; r1 += k1 * (scale * (b2 + 0.5f * f * (c2 - a2 + f * (2 * a2 - 5 * b2 + 4 * c2 - e2 + f * (3 * (b2 - c2) + e2 - a2)))) - r1); r2 += k1 * (r1 - r2); } pos += inc; if (pos >= end) { if (z->loop > 0) pos -= end - z->loop; else { on = false; return 0; } }
        l1 += k1 * (y - l1); l2 += k1 * (l1 - l2); y = l2; if (tilt != 0) { tl += 0.22f * (y - tl); y += tilt * (y - tl); } muted *= mute; const float g = gain * env * muted; yr = dr ? r2 * g : y * g; return y * g;
    }
};
} // namespace acoustic
