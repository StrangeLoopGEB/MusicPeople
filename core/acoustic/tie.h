// Ties the Ravi and Otto houses to the player. They have the same knobs in the same order, so one tie does for both.
#pragma once
#include "../player.h"
#include "band.h"

namespace acoustic
{
enum S { obey, span_, social, temper, patience, fire, orn, buzz, space, noises, outp, piece, beat_, form, key_, pet_, bpm_, house_, lev0, mute0 = lev0 + 4, guests = mute0 + 4 /* only where there are visitors */ };
template <typename H> struct Tie
{
    using House = H; using Band = acoustic::Band; using Memory = acoustic::Memory; using Log = acoustic::Log; using Event = acoustic::Event; using Events = acoustic::Events; using Request = acoustic::Request; using Rules = acoustic::Rules; static constexpr int kAsks = acoustic::kAsks;
    static Rules rules (const mp::Player& p, double) { Rules r; r.obey = p.get (obey); r.span = p.get (span_); r.social = p.get (social); r.temper = p.get (temper); r.patience = p.get (patience); r.fire = p.get (fire); r.orn = p.get (orn); r.loose = p.get (buzz); r.piece = p.pick (piece); r.beat = p.pick (beat_); r.form = p.pick (form); r.key = p.pick (key_); r.pet = p.pick (pet_); r.guests = p.info.settings.size() > guests ? p.get (guests) : 0; return r; }
    static int choice (const mp::Player& p) { return ((p.pick (piece) * 16 + p.pick (beat_)) * 4 + p.pick (form)) * 16 + p.pick (key_); }
    static double at (const House& h) { return h.n; } static int next (const House& h) { return h.n; } static double rate (const House&) { return 1; }
    static double when (const Event& e) { return e.step + (double) e.off; } static float length (const Event& e) { return e.len; } static int note (const Event& e) { return e.note; }
    /** How far the note is from the one it's sent as, in semitones. Drums have no pitch to bend. */
    static float fine (const Event& e) { return e.ins == iTabla || e.ins == iDarbuka || e.ins == iRiq ? 0.0f : e.fine; }
    static double tempo (const House& h, const mp::Player&, double bpm, bool own) { return own ? bpm * (double) h.push() : bpm; } static int kindOf (int, uint8_t&) { return -2; }
    static void prepare (Band& b, const mp::Player&, double rate) { b.prepare (rate, H::kRecorded); }
    static void dress (Band& b, const mp::Player& p, const House& h)
    {
        for (int i = 0; i < 4; ++i) b.level[i] = p.get (mute0 + i) > 0.5f ? 0.0f : std::pow (p.get (lev0 + i) / 72, 2.0f); b.out = std::pow (p.get (outp) / 75, 1.5f); b.buzz = p.get (buzz) / 100 * 1.6f; b.room = p.get (space) / 100; b.noises = std::pow (p.get (noises) / 72, 2.0f); H::dress (b, h);
    }
    static void on (Band& b, const Event& e, float perStep) { b.on (e, perStep); } static void elsewhere (Band&, const Event&) {}
    static void pack (mp::Writer& w, const Memory& m) { for (int i = 0; i < 4; ++i) { w.i8 (m.fav[i]); w.f32 (m.fond[i]); } }
    static void unpack (mp::Reader& r, Memory& m) { for (int i = 0; i < 4; ++i) { m.fav[i] = r.in8 (-1, 15); m.fond[i] = r.f32 (0, 1); } }
};
} // namespace acoustic
