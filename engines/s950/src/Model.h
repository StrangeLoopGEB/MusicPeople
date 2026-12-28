// Measured S950 model constants shared by the engine, the record stage and the
// streaming effect (docs/MODEL_SPEC.md). Change them here only.
#pragma once
namespace s950::model {
// record stage
inline constexpr double inputHpfHz = 27.8;                    // input coupling, 1st order
inline constexpr double aaRatio[3] = {0.5975, 0.7399, 1.0928}; // anti-alias sections x bandwidth
inline constexpr double aaQ[3] = {0.5845, 1.9808, 5.9026};
inline constexpr double maxBwButterHz = 24000.0;              // bandwidth 19200: 6-pole at 24 kHz + table
inline constexpr double adcScaleDb = -0.4;                    // at 1 kHz
inline constexpr double adcNoiseLsb = 0.5, adcDcLsb = -8.6;
// playback
inline constexpr double fixedOutFc = 22800, mf6OpenFc = 22000;
// The outputs are AC-coupled: a sample's DC (the record stage's -8.6 LSB offset is in every sample
// the S950 records) does not come out (hardware: DC -100 dB re the sound, ALIVE on HD1). A one-pole
// high-pass at the host rate. The corner is PROVISIONAL (not measured; 5 Hz is below anything
// validated, and the DC settles in ~30 ms).
inline constexpr double outputDcBlockHz = 5.0;
// PROVISIONAL: the MF6 cutoff is limited by the voice's playback rate, so a low-rate sample (or a
// sample transposed down) is filtered just below its own band and the 12-bit DAC's images go.
// Two hardware points: 48 kHz -> 22 kHz (the open FILTER 99 sweep fit) and 1562 Hz -> 619 Hz
// (the CELLO XONE sample at its root, 6-pole fit within 0.6 dB). The transposition takes (C1, Q)
// agree. Between them a power law: ceiling = 22 kHz x (rate / 48 kHz)^1.0425 (0.458 x rate at
// 48 kHz, 0.396 x rate at 1562 Hz). Measure SWEEP481..486 / NOISE481..486 (24 k .. 1.5 kHz) at C3
// to pin down the points between.
inline constexpr double ceilingRefRate = 48000, ceilingExponent = 1.0425;
inline constexpr double leakRatio = 50.0;                     // MF6-50: clock = 50 x cutoff
inline constexpr double leakAmp = 0.00146;                    // -56.7 dB re full scale
// Output hiss: white, 1.6e-5 rms re 12-bit full scale over 0-24 kHz (-96 dB). Scale the rms by
// sqrt(hostRate / 48000) so the hiss in the audio band is the same at every host rate.
// v0.4.6: was 3.7e-5. The idle recording (-106.9 dBFS at the RME) was mostly the RME's own
// floor (-107.9 dBFS in the loopback silence; its input was at Lo Gain); with that floor
// subtracted, the S950's own hiss is -117.3 dBFS over 200 Hz-24 kHz against -21.3 dBFS for a
// full-scale sine. The 50 Hz hum seen in the idle take (about -119 dBFS) is left out: it is
// most likely the test rig's ground loop, not the S950.
inline constexpr double noiseRms = 1.6e-5;
inline constexpr double noiseRefRate = 48000.0;
} // namespace s950::model
