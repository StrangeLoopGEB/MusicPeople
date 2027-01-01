// The band's own thread. It runs the house and the sound a little ahead, and sends both on: sound to the audio thread, the house to the page.
'use strict';
const CHUNK = 1024; let mods, ogg, rate = 48000, port = null, W = {}, cur = null, playing = false, active = false;
let sent = 0, eaten = 0, lead = 0.18, dry = 0, tail = 0, quality = 1, old = null, oldLeft = 0, load = 0, slowFor = 0, told = false, mute = 0, was = [0, 0];
const OLD = 24000;
let X = null, ready = null, freely = 0; const ORDER = ['dance', 'goldberg', 'oblique', 'ravi', 'otto', 'slainte', 'dream', 'beatnik', 'vega', 'mud', 'metal'];
/** Every house lives in one module. `on` points it at one of them. */
async function start() {
  if (X) return X; if (ready) return ready; const none = () => 0;
  return ready = WebAssembly.instantiate(mods, { wasi_snapshot_preview1: { fd_close: none, fd_seek: none, fd_write: none } }).then(i => { const x = i.exports; x.__wasm_call_ctors(); const put = b => { const p = x.mp_alloc(b.byteLength); new Uint8Array(x.memory.buffer, p, b.byteLength).set(new Uint8Array(b)); return [p, b.byteLength]; }; x.mp_bank(...put(ogg[0]), ...put(ogg[1]), ...put(ogg[2]), ...put(ogg[3])); for (let k = 4; k < ogg.length; ++k) x.mp_pack(k - 4, ...put(ogg[k])); x.mp_quality(quality); x.mp_rate(rate); x.mp_free(freely); return X = x; });
}
async function world(name) {
  if (W[name]) return W[name]; const x = await start(), i = ORDER.indexOf(name);
  const w = { name, i, get x() { x.mp_use(i); return x; }, serial: -1, parts: ['dance', 'oblique'].includes(name) ? 6 : 5, f32: (p, n) => new Float32Array(x.memory.buffer, p, n), u8: (p, n) => new Uint8Array(x.memory.buffer, p, n) };
  w.params = p => { const at = w.x.mp_params(); w.f32(at, p.length).set(p); }; w.load = b => { const u = w.x, p = u.mp_room(b.byteLength); w.u8(p, b.byteLength).set(new Uint8Array(b)); return u.mp_load(b.byteLength); };
  return W[name] = w;
}
function look(w, frame) {
  const x = w.x, at = x.mp_info(), info = new Float64Array(x.memory.buffer, at, 16).slice(), m = { t: 'look', w: w.name, frame, info }, tr = [];
  if (info[4] !== w.serial) { w.serial = info[4]; const h = x.mp_house(), n = x.mp_house_size(); m.house = w.u8(h, n).slice().buffer; tr.push(m.house); }
  postMessage(m, tr);
}
function state(w) { const n = w.x.mp_save(), p = w.x.mp_saved(), b = w.u8(p, n).slice().buffer; postMessage({ t: 'state', w: w.name, b }, [b]); }
/** Nothing is sounding, so a change has to be put on the screen directly. */
function still(w) { if (!active) { w.serial = -1; w.x.mp_render(64, 0, 0); look(w, -1); } }
function chunk() {
  const t = performance.now(), w = cur; w.x.mp_render(CHUNK, playing ? 1 : 0, 0);
  const l = w.f32(w.x.mp_out(0, 0), CHUNK).slice(), r = w.f32(w.x.mp_out(0, 1), CHUNK).slice();
  if (old) { const o = old.x; o.mp_render(CHUNK, 0, 0); const a = old.f32(o.mp_out(0, 0), CHUNK), b = old.f32(o.mp_out(0, 1), CHUNK); for (let i = 0; i < CHUNK; ++i) { const g = Math.max(0, oldLeft - i) / OLD; l[i] += g * a[i]; r[i] += g * b[i]; } if ((oldLeft -= CHUNK) <= 0) old = null; }
  look(w, sent); if (!mute) port.postMessage({ l, r }, [l.buffer, r.buffer]); sent += CHUNK;
  load += ((performance.now() - t) / 1000 * rate / CHUNK - load) * 0.03;
  if (!playing && (tail -= CHUNK) <= 0 && !old) { active = false; postMessage({ t: 'idle', frame: sent }); }
}
function fill() { let n = 0; while (active && sent - eaten < lead * rate && n++ < 40) chunk(); }
function heard(m) {
  eaten = m.eaten; if (m.dry !== dry) { if (active && playing) { lead = Math.min(0.7, lead + 0.08); slowFor++; } dry = m.dry; }
  if (playing && !told && (load > 0.75 || slowFor > 6) && quality) { told = true; postMessage({ t: 'slow' }); }
  fill();
}
const ops = {
  async boot(m) { mods = m.mods; ogg = m.ogg; quality = m.quality; },
  /** Playing to nobody, by the clock on the wall, until the page is allowed to make a sound. */
  mime(m) { if (!mute) was = [sent, eaten]; clearInterval(mute); if (!m.on) return; playing = active = true; tail = rate * 14; sent = eaten = 0; const t = performance.now(); mute = setInterval(() => { eaten = (performance.now() - t) / 1000 * rate; fill(); }, 40); fill(); },
  port(m) { clearInterval(mute); mute = 0; port = m.port; rate = m.rate; port.onmessage = e => heard(e.data); sent = eaten = dry = 0; if (X) X.mp_rate(rate); },
  async world(m) {
    const w = await world(m.w);
    if (!w.ready) { w.params(m.params); let ok = 0; if (m.saved) ok = w.load(m.saved); if (!ok) w.x.mp_seed(m.seed); w.ready = true; }
    if (cur && cur !== w && active) { if (playing) cur.x.mp_hold(); old = cur; oldLeft = OLD; }
    if (old === w) old = null; cur = w; w.serial = -1; still(w); state(w); postMessage({ t: 'ready', w: m.w }); fill();
  },
  set(m) { const w = W[m.w]; if (!w) return; const at = w.x.mp_params(); w.f32(at, 48)[m.i] = m.v; still(w); },
  free(m) { freely = m.on; if (X) X.mp_free(freely); },
  params(m) { const w = W[m.w]; if (!w) return; w.params(m.p); if (m.rebuild) w.x.mp_rebuild(); still(w); },
  play(m) { if (mute) { clearInterval(mute); mute = 0; [sent, eaten] = was; } playing = m.on; if (playing) { tail = rate * 14; active = true; fill(); } else tail = rate * (cur && cur.name === 'oblique' ? 14 : cur.name === 'ravi' || cur.name === 'dream' ? 10 : 6); },
  ask(m) { if (playing) { cur.x.mp_ask(m.kind, m.who, m.note, m.vel); setTimeout(() => state(cur), 700); } },
  seed(m) { cur.x.mp_seed(m.v); still(cur); state(cur); }, next() { cur.x.mp_next_night(); still(cur); state(cur); }, wipe() { cur.x.mp_wipe(); still(cur); state(cur); }, forget() { cur.x.mp_forget(); still(cur); state(cur); },
  jump(m) { cur.x.mp_jump(m.bar - 1); cur.serial = -1; if (!active) look(cur, -1); },
  quality(m) { quality = m.q; told = false; slowFor = 0; load = 0; if (X) X.mp_quality(m.q); },
  kept(m) { const x = cur.x, n = x.mp_kept(), p = x.mp_kept_data(), d = new DataView(x.memory.buffer), out = []; for (let i = 0; i < n; ++i) { const o = p + i * 32; out.push([d.getFloat64(o, true), d.getFloat32(o + 8, true), d.getInt32(o + 12, true), d.getInt32(o + 16, true), d.getInt32(o + 20, true), d.getInt32(o + 24, true)]); } postMessage({ t: 'kept', w: cur.name, list: out }); },
  /** The night again from its seed, as fast as it will go. Runs in a worker of its own. */
  async save(m) {
    rate = m.rate; const w = await world(m.w), x = w.x; w.params(m.params); w.load(m.saved); x.mp_split(m.each ? 1 : 0); x.mp_jump(m.from - 1);
    const end = (m.from - 1 + m.bars) * 16, info = () => new Float64Array(x.memory.buffer, x.mp_info(), 16).slice() /* the memory can grow, and a view of it goes dead when it does */, parts = m.each ? w.parts : 1, stereo = Array.from({ length: parts }, (_, i) => i === 0 || ['oblique', 'ravi', 'otto', 'slainte', 'dream', 'beatnik', 'vega', 'mud', 'metal'].includes(m.w) || (m.w === 'dance' && i === 3)), bits = stereo.map(() => []); let last = -1, left = Math.round((m.w === 'oblique' ? 12 : 4) * rate), frames = 0;
    for (;;) {
      const i = info(), per = i[1] / 15 / rate, todo = Math.round((end - i[14]) / per), run = todo > 0; if (!run && left <= 0) break; const n = run ? Math.min(512, todo) : Math.min(512, left); if (!run) left -= n;
      x.mp_render(n, run ? 1 : 0, m.each ? 1 : 0); frames += n;
      for (let p = 0; p < parts; ++p) { const l = w.f32(x.mp_out(p, 0), n), r = w.f32(x.mp_out(p, 1), n), c = stereo[p] ? 2 : 1, o = new Int16Array(n * c); for (let k = 0; k < n; ++k) for (let q = 0; q < c; ++q) { const v = Math.round((q ? r : l)[k] * 32767); o[k * c + q] = v > 32767 ? 32767 : v < -32768 ? -32768 : v; } bits[p].push(o); }
      const done = Math.floor(100 * (1 - Math.max(0, end - i[14]) / (m.bars * 16))); if (done !== last) { last = done; postMessage({ t: 'progress', v: done }); }
    }
    const files = bits.map((b, p) => { const c = stereo[p] ? 2 : 1, h = new DataView(new ArrayBuffer(44)), s = (o, t) => [...t].forEach((q, k) => h.setUint8(o + k, q.charCodeAt(0))), size = frames * c * 2; s(0, 'RIFF'); h.setUint32(4, 36 + size, true); s(8, 'WAVEfmt '); h.setUint32(16, 16, true); h.setUint16(20, 1, true); h.setUint16(22, c, true); h.setUint32(24, rate, true); h.setUint32(28, rate * c * 2, true); h.setUint16(32, c * 2, true); h.setUint16(34, 16, true); s(36, 'data'); h.setUint32(40, size, true); return new Blob([h.buffer, ...b], { type: 'audio/wav' }); });
    postMessage({ t: 'saved', files });
  }
};
let line = Promise.resolve(); onmessage = e => { line = line.then(() => ops[e.data.t](e.data)).catch(x => postMessage({ t: 'error', m: String(x && x.message || x) })); };
