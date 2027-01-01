// Plays each house in the page's own module and keeps what came out, for native.py to compare. node tests/web/engine.mjs [seconds] [quality]
import fs from 'fs'; const SECS = +process.argv[2] || 60, Q = +(process.argv[3] ?? 1), stub = () => 0, B = 'build_web';
const { instance } = await WebAssembly.instantiate(fs.readFileSync(`${B}/music.wasm`), { wasi_snapshot_preview1: { fd_close: stub, fd_seek: stub, fd_write: stub } }), x = instance.exports; x.__wasm_call_ctors(); const f32 = (p, l) => new Float32Array(x.memory.buffer, p, l);
const put = f => { const b = fs.readFileSync(`Resources/samples/${f}.ogg`), p = x.mp_alloc(b.length); new Uint8Array(x.memory.buffer).set(b, p); return [p, b.length]; }; x.mp_bank(...put('violin'), ...put('viola'), ...put('cello'), ...put('keys')); ['ravi', 'otto', 'slainte', 'piano', 'bass', 'jazz', 'mud', 'metal'].forEach((n, i) => x.mp_pack(i, ...put(n))); x.mp_quality(Q);
['dance', 'goldberg', 'oblique', 'ravi', 'otto', 'slainte', 'dream', 'beatnik', 'vega', 'mud', 'metal'].forEach((n, w) => {
  let t = performance.now(); x.mp_use(w); console.log(n, 'ready in', performance.now() - t | 0, 'ms; a house is', x.mp_house_size(), 'bytes');
  for (const seed of [21, 777, 40404]) {
    x.mp_wipe(); x.mp_seed(seed); x.mp_render(1024, 0, 0); const N = Math.floor(SECS * 48000 / 1024), pcm = new Float32Array(N * 2048); let worst = 0, peak = 0, sum = 0; t = performance.now();
    for (let i = 0; i < N; i++) { if (i % 200 === 50) x.mp_ask((i / 200 | 0) % 9, 15, 60, 80); const s = performance.now(); x.mp_render(1024, 1, 0); worst = Math.max(worst, performance.now() - s); for (let c = 0; c < 2; c++) pcm.set(f32(x.mp_out(0, c), 1024), (c * N + i) * 1024); }
    const ms = performance.now() - t; for (const v of pcm) { sum += v * v; peak = Math.max(peak, Math.abs(v)); } const k = x.mp_kept(), at = x.mp_kept_data();
    console.log(n, seed, 'load', (ms / SECS / 10).toFixed(1) + '%', 'worst block', worst.toFixed(1), 'ms of 21.3, rms', (10 * Math.log10(sum / pcm.length)).toFixed(1), 'peak', peak.toFixed(2), 'notes', k); fs.writeFileSync(`${B}/${n}-${seed}.kept`, Buffer.from(x.memory.buffer.slice(at, at + k * 32))); fs.writeFileSync(`${B}/${n}-${seed}.pcm`, Buffer.from(pcm.buffer)); x.mp_render(1024, 0, 0);
  }
  t = performance.now(); x.mp_jump(1000); console.log(n, 'jump to bar 1000', performance.now() - t | 0, 'ms');
});
