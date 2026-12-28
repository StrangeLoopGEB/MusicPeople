// What the Beatnik house plays: ten tunes, written for it. Chords are written out bar by bar in the tune's own key; the melodies are in a kind of ABC,
// counted in eighths (C is middle C, c the one above, ^ sharp, _ flat, z a rest, a comma down an octave).
#pragma once
#include <cstdint>

namespace beatnik
{
enum Feel { fSwing, fUp, fBallad, fLatin, fCool, kFeels };
inline constexpr const char* const kFeel[kFeels] = { "medium swing", "up tempo", "a ballad", "Latin", "cool" };
struct Tune { const char* name; int feel, home; bool minor; const char* form; const char* chords[3]; const char* head[3]; };
inline constexpr int kTunes = 10;
inline constexpr Tune kTune[kTunes] = {
    { "Nobody's Saucer", fSwing, 5, false, "A", { "F7|Bb7|F7|Cm7 F7|Bb7|Bo|F7|Amb5 Dalt|Gm7|C7|F7 Dalt|Gm7 C7" },
        { "zFAc z_A F2|z2 d_B z4|zFAc z_A F2|z2 _E F z4|zF_Ac z_B F2|z2 d_A z4|zFAc z_A F2|z2 _ec A2 ^F2|zG_Bd f2 d_B|zEG_B _d2 cG|A2 zF z4|z8" } },
    { "Wrong End of the Sofa", fSwing, 0, false, "ABAC", { "Dm7|G7|CM7|Aalt|Dm7|G7|Em7 Aalt|Dm7 G7", "Gm7|C7|FM7|FM7|Fm7|Bb7|Em7 Aalt|Dm7 G7", "Gm7|C7|FM7|Bb7|CM7 Aalt|Dm7 G7|CM7|Dm7 G7" },
        { "A2 d3 fec|B3 G z4|G2 c3 edB|^c3 A z4|zfzed cAF|E3 D z4|G2 B2 _B2 G2|F4 z4", "_B2 d3 f d_B|c3 A z4|A2 c3 e cA|G6 z2|_A2 c3 _e c_A|G3 F z4|zGBd ^c_BGE|D4 z4", "_B2 d3 f d_B|c3 A z4|A2 c3 e cA|_A2 F2 z4|zGce ^cA_BG|FAdc B2 G2|c3 G z4|z8" } },
    { "Tuesday, Man", fUp, 10, false, "AABA", { "BbM7 Galt|Cm7 F7|Dm7 Galt|Cm7 F7|Bb7|EbM7 Ebm6|Dm7 Galt|Cm7 F7", "D7|D7|G7|G7|C7|C7|F7|F7" },
        { "z2 F_B z2 df|_ecAF z4|z2 F_B z2 df|fd_ec z4|z2 F_A z2 _Bd|_e2 zG _G2 _E2|F2 D2 z2 B_A|G_ECA, _B,2 z2", "^F4 A4|c2 zc A2 ^F2|F4 B4|d2 zd B2 G2|E4 _B4|d2 zc _B2 G2|_E4 A4|c2 z_e dcAF" } },
    { "A Small Plate", fUp, 9, true, "AB", { "Am7|Am7|Dm7|Dm7|Am7|Am7|Bmb5 Ealt|Am7", "Dm7 G7|CM7 FM7|Bmb5 Ealt|Am7|Dm7 G7|CM7 FM7|Bmb5 Ealt|Am6" },
        { "A2 ze z2 cA|BczA z4|A2 zf z2 dA|cdzA z4|A2 ze z2 cA|BczA z4|d2 BF E2 ^G2|A2 zE A,2 z2", "fedc B2 G2|edcB A2 F2|dcBA ^G2 E2|A3 E z4|f2 zd B2 zG|e2 zc A2 zF|d2 zB ^GFED|E3 A z4" } },
    { "Rent's Due", fBallad, 3, false, "AB", { "EbM7|Cm7|Fm7|Bb7|Gm7 Calt|Fm7|Bb7|EbM7 Bb7", "AbM7|Db7|Gm7|Calt|Fm7|Bb7|EbM7 Calt|Fm7 Bb7" },
        { "G6 F_E|_B4 zGF_E|c6 _B_A|F6 z2|_B3 A _B2 _d2|c4 _A4|G3 F D2 F2|_E6 z2", "c3 _B c2 _e2|_e4 B2 _A2|_B6 G2|G3 E _D2 E2|_A3 G _A2 c2|_B4 _A2 F2|G4 E4|F4 z4" } },
    { "Is It Still Raining", fBallad, 0, true, "AB", { "Cm7|Cm7|Fm7|Fm7|Dmb5|Galt|Cm7|Dmb5 Galt", "Fm7|Bb7|EbM7|AbM7|Dmb5|Galt|Cm6|Dmb5 Galt" },
        { "_e6 dc|G6 z2|_A4 c4|f6 _ec|d4 c2 _A2|B6 _AG|_e4 d2 c2|_A4 F4", "z2 F2 _A2 c2|_B6 _AF|G4 _B4|c6 z2|z2 D2 F2 _A2|G4 B4|c8|z8" } },
    { "Goatee", fLatin, 7, true, "AB", { "Gm7|Gm7|Cm7|Cm7|Amb5|Dalt|Gm7|Gm7", "Cm7|F7|BbM7|EbM7|Amb5|Dalt|Gm6|Amb5 Dalt" },
        { "d3 d2 c_BA|_B3 G z4|_e3 _e2 dc_B|c3 G z4|c3 c2 _BAG|^F3 _E D4|_B3 A2 G2 D|G4 z4", "zC_EG _B3 A|A3 F2 _E C2|z_B,DF A3 G|G3 F2 D _B,2|zA,C_E G3 _E|^F3 A2 c _e2|d3 _B2 G D2|D4 z4" } },
    { "Two Sugars", fLatin, 0, true, "A", { "Cm7|Fm7|Cm7|Cm7|Fm7|Fm7|Cm7|Cm7|Ab7|Galt|Cm7|Galt" },
        { "zGc_e zd c2|z_Ac_e z4|zGc_e zd c2|_BG z6|z_Acf z_e c2|_AF z6|zGc_e zd c2|_BG z6|_e3 c _G2 _A2|F3 _A G2 F2|_E3 C z4|z8" } },
    { "The Window's Open", fCool, 2, true, "AABA", { "Dm7|Dm7|Dm7|Dm7|Dm7|Dm7|Dm7|Dm7", "Fm7|Fm7|Fm7|Fm7|Fm7|Fm7|Fm7|Fm7" },
        { "z2 DE G2 A2|c4 z4|z2 BA G2 E2|F4 z4|z2 DE G2 A2|e4 d4|z2 cB AG E2|D4 z4", "z2 FG _B2 c2|_e4 z4|z2 dc _B2 G2|_A4 z4|z2 FG _B2 c2|f4 _e4|z2 _ed c_B G2|F4 z4" } },
    { "Beret in the Wash", fCool, 7, false, "AB", { "G7|G7|F7|F7|G7|G7|F7|F7", "Eb7|Eb7|F7|F7|G7|G7|D7|D7" },
        { "G2 zB d2 z2|fdzB z4|F2 zA c2 z2|_eczA z4|G2 zB d2 z2|f2 e2 d2 B2|F2 zA c2 z2|AGF_E C2 z2", "_E4 G4|_B4 z_d _B2|F4 A4|c4 z_e c2|zdBG z2 fd|BG z6|^F2 A2 c2 z2|A^F D2 z4" } },
};
} // namespace beatnik
