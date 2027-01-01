'use strict';
// ---------------------------------------------------------------- the houses. INFO comes from core/<house>/world.cpp, so the plug-in and the page can't disagree
const THEME = { dance: '#25227d', goldberg: '#2a1913', oblique: '#17323a', ravi: '#3a1b4a', otto: '#3a1219', slainte: '#123a2c', dream: '#2a1040', beatnik: '#242029', vega: '#17323c', mud: '#33221a', metal: '#1c191f' }, FACE = { dance: 'Rubik', goldberg: 'Alegreya', oblique: 'Rubik', ravi: 'Rubik', otto: 'Rubik', slainte: 'Rubik', dream: 'Rubik', beatnik: 'Rubik', vega: 'Rubik', mud: 'Rubik', metal: 'Rubik' };
const WORLDS = Object.fromEntries(INFO.map(n => [n.id, { ...n, order: n.settings.map(s => s.id), init: Object.fromEntries(n.settings.map(s => [s.id, s.def])), get: Object.fromEntries(n.settings.map(s => [s.id, s])) }]));
/** The same as valueText in core/info.h. */
function valueText(s, v) {
  const w = s.words; if (w === 'often') return v <= 0 ? 'Never' : v >= 100 ? 'Always' : Math.round(v) + '%'; if (w === '%') return Math.round(v) + '%'; if (w === 'bars') return '~' + Math.round(8 * 2 ** (v / 100 * 3)) + ' bars'; if (w === 'guests') return v < 7 ? 'Nobody' : 'up to ' + Math.round(v / 100 * 8);
  if (w === 'db40' || w === 'db30') return v < 1 ? 'Off' : (w === 'db40' ? 40 * Math.log10(v / 72) : 30 * Math.log10(v / 75)).toFixed(1).replace('-0.0', '0.0') + ' dB'; let n = w.split('|'); if (n[0].startsWith('0:')) { if (v < 1) return n[0].slice(2); n = n.slice(1); } return n[Math.min(n.length - 1, Math.floor(v / 100 * n.length))];
}
const $ = s => document.querySelector(s), $$ = s => [...document.querySelectorAll(s)], big = matchMedia('(min-width:1080px)'), still = matchMedia('(prefers-reduced-motion:reduce)');
const el = (tag, o = {}, ...kids) => { const e = document.createElement(tag); for (const k in o) { const v = o[k]; if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else if (k === 'text') e.textContent = v; else if (k === 'tip') { e.dataset.tip = v; e.title = v; } else if (v !== false && v != null) e.setAttribute(k, v === true ? '' : v); } e.append(...kids.filter(k => k != null)); return e; };
const press = (b, on) => b.setAttribute('aria-pressed', !!on), clamp = (v, a, b) => Math.min(b, Math.max(a, v));
const un64 = s => { const t = atob(s), b = new Uint8Array(t.length); for (let i = 0; i < t.length; ++i) b[i] = t.charCodeAt(i); return b; }, to64 = b => { let t = ''; for (let i = 0; i < b.length; i += 8192) t += String.fromCharCode(...b.subarray(i, i + 8192)); return btoa(t); };
const blobOf = id => { const e = document.getElementById(id), t = e.textContent; e.remove(); return t; };

// ---------------------------------------------------------------- what's remembered in this browser
const STORE = 'strange-loop-music-people-2', S = { world: 'dance', tab: 'music', light: 'auto', awake: true, free: 0, params: {}, saved: {} };
try { const o = JSON.parse(localStorage.getItem(STORE) || '{}'); for (const k in S) if (typeof o[k] === typeof S[k]) S[k] = o[k]; } catch {}
if (!WORLDS[S.world]) S.world = 'dance'; if (!['music', 'people', 'ask', 'rules', 'setup'].includes(S.tab)) S.tab = 'music';
for (const w in WORLDS) { const p = { ...WORLDS[w].init }, o = S.params[w] || {}; for (const k in p) if (Number.isFinite(o[k])) p[k] = clamp(o[k], WORLDS[w].get[k].lo, WORLDS[w].get[k].hi); S.params[w] = p; }
let keepAt = 0; const keep = () => { clearTimeout(keepAt); keepAt = setTimeout(() => { try { localStorage.setItem(STORE, JSON.stringify(S)); } catch {} }, 250); };

// ---------------------------------------------------------------- state
let D = WORLDS[S.world], P = S.params[S.world], chosen = 4, firm = 80, playing = false, night = 1, seed = 1, asksKept = 0, helping = false;
let ctx = null, node = null, clock = { eaten: 0, time: 0 }, looks = [], info = null, infoAt = 0, V = {}, view = null, worker, workerURL, mods, ogg, lamp = null, sleepAt = 0, message = '', messageUntil = 0, booted = false, miming = 0 /* playing, but silently: when it began */, touched = 0;

function toast(t, ms) { const b = $('#toast'); b.textContent = t; b.classList.add('up'); clearTimeout(toast.t); toast.t = setTimeout(() => b.classList.remove('up'), ms || 2600 + t.length * 35); }
const list = w => WORLDS[w].order.map(k => S.params[w][k]);
function set(k, v) { P[k] = v; worker.postMessage({ t: 'set', w: S.world, i: D.order.indexOf(k), v }); if (k === 'pace' && view) view.x.vw_pace(v); if (k === 'music') { set('canon', 0); build(); } keep(); }
const random = () => 1 + Math.floor(Math.random() * 99999);

// ---------------------------------------------------------------- the picture: each house's own drawing code, on this thread
let module = null;
async function viewer(name) {
  if (V[name]) return V[name]; const none = () => 0;
  if (!module) { const { exports: x } = await WebAssembly.instantiate(mods, { wasi_snapshot_preview1: { fd_close: none, fd_seek: none, fd_write: none } }); x.__wasm_call_ctors(); module = x; }
  const m = module, i = INFO.findIndex(n => n.id === name), dec = new TextDecoder(), v = { get x() { m.vw_use(i); return m; }, glow: [0, 0, 0, 0, 0], text: n => n ? dec.decode(new Uint8Array(m.memory.buffer, m.vw_text(), n)) : '', f: (p, n) => new Float32Array(m.memory.buffer, p, n), awake: false };
  v.house = v.x.vw_house(); v.size = v.x.vw_house_size(); if (name === 'goldberg') v.x.vw_pace(S.params[name].pace); return V[name] = v;
}
const small = el('canvas', { width: 410, height: 246 }), sg = small.getContext('2d'), canvas = $('#view'), g = canvas.getContext('2d'); let K = 0, U = 1, wipe = null, spots = [];
function sized() { const w = $('#house').clientWidth || 390, k = clamp(Math.ceil(w * Math.min(3, devicePixelRatio || 1) / 410), 1, 5); if (k !== K) { canvas.width = 410 * k; canvas.height = 246 * k; K = k; } U = w / 410; }
const FLOOR = [230, 164, 98], ROOM = [[2, 0], [2, 1], [1, 0], [1, 1], [0, 0], [0, 1]];

function wrap(t, w) { const out = ['']; for (const p of t.split(' ')) { const l = out[out.length - 1], n = l ? l + ' ' + p : p; if (l && g.measureText(n).width > w) out.push(p); else out[out.length - 1] = n; } return out; }
function draw(v, now) {
  const x = v.x, run = playing && info, step = run ? info[0] + Math.max(0, played() - infoAt) / rate() * info[1] / 15 : info ? info[0] : 0, W = S.world, pixels = W === 'dance';
  v.f(x.vw_glows(), 5).set(v.glow); v.glow.fill(0); const p = x.vw_frame(now, run ? 1 : 0, step / 4 * (info ? info[3] : 1));
  sg.putImageData(new ImageData(new Uint8ClampedArray(x.memory.buffer, p, 410 * 246 * 4), 410, 246), 0, 0); g.imageSmoothingEnabled = false; g.drawImage(small, 0, 0, canvas.width, canvas.height);
  // words over the picture, in sizes a phone can show
  const css = canvas.width / (410 * U), font = (s, f) => { g.font = `${f} ${s * css}px ${pixels || f === '400' ? 'Pixelify' : FACE[W]}`; }, dark = { dance: '#080628', goldberg: '#180c08', oblique: '#08161b', ravi: '#1a0a24', otto: '#1a070b', slainte: '#071a13', dream: '#12061e', beatnik: '#0f0c12', vega: '#081a20', mud: '#160d09', metal: '#0a080b' }[W], ink = { dance: '#fff', goldberg: '#f8eed8', oblique: '#f1f5ee', ravi: '#fff3e2', otto: '#fbf0df', slainte: '#f6f0e0', dream: '#fdeefb', beatnik: '#f5ecdb', vega: '#eefaf2', mud: '#fbeed6', metal: '#f2eeee' }[W]; g.textBaseline = 'middle'; g.textAlign = 'center';
  const cs = Math.max(10.5, 8 * U) * (W === 'goldberg' ? 1.06 : W !== 'dance' ? .92 : 1); font(cs, pixels ? '400' : '700'); const cap = (t, a, b, side, h) => { const w = g.measureText(t).width + 8 * css, l = side === 1 ? a - w : side === 2 ? a - w / 2 : a; g.fillStyle = dark + 'c0'; g.fillRect(l, b, w, h); g.fillStyle = ink; g.fillText(t, l + w / 2, b + h / 2 + css * .5); };
  D.rooms.forEach((t, i) => cap(t, ROOM[i][1] ? 386 * K : 24 * K, (FLOOR[ROOM[i][0]] - 61) * K, ROOM[i][1], (cs + 4) * css)); const title = v.text(x.vw_title()); if (title && !pixels) { let t = title; while (t.length > 12 && g.measureText(t).width > 330 * K) t = t.slice(0, -2).trimEnd().replace(/…$/, '') + '…'; cap(t, 205 * K, 22 * K, 2, (cs + 5) * css); }
  const n = x.vw_figures(), b = v.f(x.vw_data(), n * 7).slice(), used = []; spots = []; for (let i = 0; i < 4; ++i) spots.push([b[i * 7], b[i * 7 + 1]]); const gold = getComputedStyle(document.body).getPropertyValue('--gold');
  if (chosen < 4) { const o = chosen * 7, a = Math.round(b[o]) * K, c = (b[o + 1] - b[o + 5] - 7) * K; g.fillStyle = gold; g.fillRect(a - 3 * K, c, 6 * K, 2 * K); g.fillRect(a - K, c + 2 * K, 2 * K, 2 * K); }
  const bs = Math.max(12.5, 8.5 * U); font(bs, '400');
  for (let i = 0; i < n; ++i) {
    const [bx, by, here, talks, mad, head, kind] = b.subarray(i * 7, i * 7 + 7); if (!here || !talks) continue; const t = v.text(x.vw_say(i)); if (!t) continue;
    const pad = 6 * css, w = g.measureText(t).width + pad * 2, h = (bs + 5) * css, edge = 2 * css; let r = { x: clamp(bx * K - w / 2, edge * 2, canvas.width - w - edge * 2), y: (by - head) * K - h - 5 * css, w, h };
    for (let k = 0; k < 6; ++k) for (const o of used) if (r.x < o.x + o.w + edge && o.x < r.x + r.w + edge && r.y < o.y + o.h + edge * 2 && o.y < r.y + r.h + edge * 2) r.y = o.y - h - edge * 3;
    r.y = Math.max(edge * 2, r.y); used.push(r); g.fillStyle = dark; g.fillRect(r.x - edge, r.y - edge, r.w + edge * 2, r.h + edge * 2); g.fillStyle = mad ? '#ffd2c6' : kind > 1 ? gold : kind === 1 ? '#d9f3ff' : '#fff'; g.fillRect(r.x, r.y, r.w, r.h); g.fillRect(clamp(bx * K - 2 * css, r.x + 3 * css, r.x + r.w - 7 * css), r.y + r.h, 4 * css, 5 * css); g.fillStyle = dark; g.fillText(t, r.x + r.w / 2, r.y + r.h / 2 + css * .5);
  }
  const held = run ? v.text(x.vw_offered()) : ''; if (held) { font(cs, pixels ? '400' : '700'); const q = (cs + 6) * css, b0 = canvas.height - 2 * q - 6 * css; cap(held, 205 * K, b0, 2, q); cap('Tap someone to give them this card', 205 * K, b0 + q + 3 * css, 2, q); }
  const cn = x.vw_card(), [on, px, py, size, turn, fx, fy] = v.f(x.vw_data(), cn).slice(); if (on && run)
  {   // a card that's just been turned over: out of somebody's hand, round, and large enough to read from across the room
    const sz = Math.max(17, 11.5 * U) * css, hs = Math.max(12, 8 * U) * css, w = Math.min(canvas.width * .72, 178 * K); g.save(); g.font = `400 ${sz}px Rubik`; const l = wrap(v.text(x.vw_card_text()), w - 2.4 * sz), h = Math.max(w * .36, l.length * sz * 1.3 + 3.2 * hs), sx = Math.max(.02, Math.abs(turn)) * size, X = clamp(px * K, w * sx / 2 + 4, canvas.width - w * sx / 2 - 4), Y = clamp(py * K, h * size / 2 + 4, canvas.height - h * size / 2 - 4), paper = '#fbfaf4';
    if (size > .3) { const s = fy > py ? 1 : -1, ex = clamp(fx * K, X - w * sx * .38, X + w * sx * .38), ey = Y + s * (h * size / 2 - 2 * css); g.fillStyle = paper + 'eb'; g.beginPath(); g.moveTo(ex - 5.5 * K, ey); g.lineTo(ex + 5.5 * K, ey); g.lineTo(fx * K, fy * K); g.fill(); }
    g.translate(X, Y); g.scale(sx, size); const box = (d, r) => { g.beginPath(); g.roundRect ? g.roundRect(-w / 2 + d, -h / 2 + d, w - 2 * d, h - 2 * d, r) : g.rect(-w / 2 + d, -h / 2 + d, w - 2 * d, h - 2 * d); }; g.save(); g.translate(2.5 * K, 3 * K); g.fillStyle = '#0006'; box(0, 4.5 * K); g.fill(); g.restore();
    if (turn < 0) { g.fillStyle = '#15191c'; box(0, 4.5 * K); g.fill(); g.strokeStyle = paper; g.lineWidth = 1.5 * K; box(4.5 * K, 2.5 * K); g.stroke(); g.beginPath(); g.arc(0, 0, 11 * K, 0, 7); g.stroke(); }
    else { g.fillStyle = paper; box(0, 4.5 * K); g.fill(); g.fillStyle = '#2f7a76'; g.font = `600 ${hs}px Rubik`; g.fillText(v.text(x.vw_card_head()), 0, -h / 2 + 1.25 * hs); g.fillRect(-15 * K, -h / 2 + 2.2 * hs, 30 * K, K * .7); g.fillStyle = '#15191c'; g.font = `400 ${sz}px Rubik`; l.forEach((t, i) => g.fillText(t, 0, 1.1 * hs + (i - (l.length - 1) / 2) * sz * 1.3)); } g.restore();
  }
  if (wipe) { const t = (now - wipe.t) / 600; if (t >= 1) wipe = null; else { const cw = canvas.width / 20, ch = canvas.height / 12; for (let i = 0; i < 240; ++i) if (wipe.o[i] > t) { const a = i % 20 * cw, c = Math.floor(i / 20) * ch; g.drawImage(wipe.c, a, c, cw + 1, ch + 1, a, c, cw + 1, ch + 1); } } }
}

// ---------------------------------------------------------------- time: which sixteenth is coming out of the speaker now
const rate = () => ctx ? ctx.sampleRate : 48000, played = () => miming ? (performance.now() - miming) * 48 : ctx ? clock.eaten + (ctx.currentTime - clock.time - (ctx.outputLatency || ctx.baseLatency || 0)) * ctx.sampleRate : 0;
function take(m) { info = m.info; infoAt = m.frame; seed = info[5]; night = info[6]; asksKept = info[7]; if (m.house && view) new Uint8Array(module.memory.buffer, view.house, view.size).set(new Uint8Array(m.house)); if (view) { for (let i = 0; i < 5; ++i) view.glow[i] = Math.max(view.glow[i], info[8 + i]); view.awake = true; } }
let lastDraw = 0, lastWords = 0;
function frame(now) {
  requestAnimationFrame(frame); if (!view || now - lastDraw < 23) return; lastDraw = now; const t = played(); while (looks.length && (looks[0].frame < 0 || looks[0].frame <= t)) take(looks.shift());
  if (!view.awake) return; draw(view, now); if (now - lastWords > 90) { lastWords = now; wordsNow(); }
}

// ---------------------------------------------------------------- the words and meters
let UI = {}; const put = (e, t) => { if (e.textContent !== t) e.textContent = t; }, shown = p => big.matches || S.tab === p;
function wordsNow() {
  const v = view, x = v.x, bar = Math.max(1, x.vw_bar());
  { const t = v.text(x.vw_title()); put($('#where'), `Bar ${bar} · ${v.text(x.vw_key())}` + (S.world === 'dance' ? ` · ${t}, ${Math.round(info[2])} BPM` : t && !big.matches ? ` · ${t}` : '')); }   // on a wide screen the title is already over the house
  const dn = x.vw_diary_count(); if (performance.now() > messageUntil) message = ''; put($('#news'), message || (dn ? v.text(x.vw_diary(dn - 1)) : ''));
  put($('#play'), miming ? 'Sound on' : playing ? 'Stop' : 'Play'); press($('#play'), playing && !miming);
  if (shown('ask')) { const to = chosen === 4 ? "They'll each make up their own mind." : D.people[chosen] + ' will make up their own mind.'; put(UI.hint, big.matches && message ? message : firm > 95 ? 'Shouting gets more of a yes, but it makes them cross.' : to); UI.asks.forEach((b, i) => press(b, x.vw_lit(D.asks[i].kind))); }
  UI.want.forEach((b, i) => press(b, i === x.vw_want())); UI.aside.forEach(a => put(a, v.text(x.vw_aside())));
  if (shown('people')) {
    const m = v.f(x.vw_moods(), 16).slice(), css = getComputedStyle(document.body), col = n => css.getPropertyValue(n); UI.cards.forEach((c, i) => {
      const on = m[i * 4 + 2], mad = m[i * 4 + 3]; c.box.classList.toggle('on', chosen === i); c.box.classList.toggle('mad', !!mad); put(c.state, v.text(x.vw_status(i))); put(c.ins, v.text(x.vw_plays(i))); c.bored.style.width = clamp(m[i * 4] * 100, 0, 100) + '%'; c.cross.style.width = clamp(m[i * 4 + 1] * 100, 0, 100) + '%';
      const cv = c.canvas, d = Math.min(3, devicePixelRatio || 1), w = Math.round(cv.clientWidth * d), h = Math.round(cv.clientHeight * d); if (!w) return; if (cv.width !== w || cv.height !== h) { cv.width = w; cv.height = h; } const q = cv.getContext('2d'); q.clearRect(0, 0, w, h);
      const len = x.vw_strip(i), s = v.f(x.vw_data(), len).slice();
      if (s[0]) { const now = s[1], sw = w / 16, st = x.vw_step(); for (let k = 0; k < 16; ++k) { q.fillStyle = col(big.matches ? '--ground' : '--panel'); q.fillRect(k * sw, 0, sw - 2 * d, h); const z = mad ? Math.abs(Math.sin(k * 7.3 + st * 2.1)) : s[2 + k]; if (z > 0) { q.fillStyle = !on ? col('--line') : mad ? col('--hot') : k === now && playing ? '#fff' : col('--p' + i); q.fillRect(k * sw, h - h * z, sw - 2 * d, h * z); } else if (on && playing && k === now) { q.fillStyle = col('--faded'); q.fillRect(k * sw, h - 2 * d, sw - 2 * d, 2 * d); } } return; }
      q.fillStyle = col('--deep'); q.fillRect(0, 0, w, h); if (S.world === 'goldberg') { q.globalAlpha = .35; q.fillStyle = col('--line'); for (let k = 1; k < 6; ++k) q.fillRect(0, k * h / 6, w, d); q.globalAlpha = 1; }
      if (mad) { q.strokeStyle = col('--hot'); q.lineWidth = 1.5 * d; q.beginPath(); for (let k = 0; k <= 44; ++k) q.lineTo(w * k / 44, h / 2 + Math.sin(k * 7.3 + x.vw_step() * 2.1) * h * .42); q.stroke(); return; }
      const th = 3 * d; for (let k = 2; k < len; k += 5) { const a = s[k] * w, y = h - th - d - s[k + 2] * (h - th - 2 * d); if (s[k + 3] === 3) { q.fillStyle = col('--gold'); q.fillRect(a, y - 1.5 * d, 1.5 * d, th + 3 * d); continue; } q.fillStyle = !on ? col('--line') : s[k + 4] ? '#fff' : col('--p' + i); q.globalAlpha = !on || s[k + 4] ? 1 : [1, .75, .55][s[k + 3]]; q.fillRect(a, y, Math.max(1.5 * d, s[k + 1] * w - d), th); q.globalAlpha = 1; } if (s[1] >= 0) { q.fillStyle = col('--gold'); q.fillRect(clamp(s[1] * w, 0, w - d), 0, d, h); }
    });
    const lines = []; for (let i = Math.max(0, dn - (big.matches ? clamp(Math.floor(UI.diary.clientHeight / 20), 1, 6) : 6)); i < dn; ++i) { const z = x.vw_diary_info(i); lines.push([z >> 1, z & 1, v.text(x.vw_diary(i))]); } const key = JSON.stringify(lines); if (key !== UI.diaryKey) { UI.diaryKey = key; UI.diary.replaceChildren(...lines.map(l => el('li', { class: l[1] ? 'row-row' : null }, el('b', { text: l[0] }), el('span', { text: l[2] })))); }
  }
  if (shown('music')) { if (document.activeElement !== UI.seed) UI.seed.value = seed; put(UI.nightB, `${D.night} ${night}`); }
  if ($('#nights').open) { put(UI.night, `${D.night} ${night}`); let k = 0; for (let i = 0; i < 4; ++i) for (let j = i + 1; j < 4; ++j) put(UI.bonds[k++], `${D.people[i]} and ${D.people[j]}: ` + v.text(x.vw_bond(i, j))); }
  if (shown('setup')) {
    put(UI.forget, asksKept ? `Forget ${asksKept} request${asksKept === 1 ? '' : 's'}` : 'No requests kept'); UI.forget.disabled = !asksKept;
  }
}
function say(t) { message = t; messageUntil = performance.now() + 5000; }

// ---------------------------------------------------------------- the controls
function ask(kind, note = 0, who) { if (!playing) { say(D.asleep); toast(D.asleep); return; } worker.postMessage({ t: 'ask', kind, who: who ?? (chosen === 4 ? 15 : 1 << chosen), note, vel: firm }); }
function choose(i) { chosen = i; UI.who.forEach((b, j) => press(b, j === (i === 4 ? 0 : i + 1))); }
const fillSlider = r => r.style.setProperty('--v', (r.value - r.min) / (r.max - r.min) * 100 + '%');
function slider(k, tip, label, after) { const r = el('input', { type: 'range', min: 0, max: 100, step: 1, value: P[k], 'aria-label': label, tip }); const go = () => { fillSlider(r); set(k, +r.value); after && after(+r.value); }; r.addEventListener('input', go); r.addEventListener('dblclick', () => { r.value = D.init[k]; go(); }); fillSlider(r); return r; }
function keys() {
  const n = big.matches ? 2 : 1, box = el('div', { class: 'keys', tip: D.keysTip, role: 'group', 'aria-label': 'Suggest notes' }), white = [0, 2, 4, 5, 7, 9, 11], names = ['C', '', 'D', '', 'E', 'F', '', 'G', '', 'A', '', 'B']; let down = null;
  for (let o = 0; o < n; ++o) for (const w of white) box.append(el('div', { class: 'w', 'data-n': 48 + o * 12 + w, text: n === 1 || !w ? names[w] : '' }));
  for (let o = 0; o < n; ++o) for (const i of [0, 1, 3, 4, 5]) box.append(el('div', { class: 'b', 'data-n': 49 + o * 12 + white[i], style: `left:${(o * 7 + i + 1 - .33) / (7 * n) * 100}%;width:${.66 / (7 * n) * 100}%` }));
  const at = e => { const k = document.elementFromPoint(e.clientX, e.clientY); return k && k.dataset.n && box.contains(k) ? k : null; }, hit = k => { if (k === down) return; down && down.classList.remove('down'); down = k; if (k) { k.classList.add('down'); ask(0, +k.dataset.n); } };
  box.addEventListener('pointerdown', e => { if (helping) return; e.preventDefault(); try { box.setPointerCapture(e.pointerId); } catch {} hit(at(e)); }); box.addEventListener('pointermove', e => { if (down) { const k = at(e); if (k) hit(k); } }); for (const t of ['pointerup', 'pointercancel']) box.addEventListener(t, () => hit(null)); return box;
}
function build() {
  document.body.dataset.world = S.world; document.body.dataset.tab = S.tab; $('meta[name=theme-color]').content = THEME[S.world]; $$('.seg button').forEach(b => press(b, b.dataset.go === S.world)); $$('nav button').forEach(b => b.setAttribute('aria-selected', b.dataset.tab === S.tab)); UI = {};
  // on a wide screen Play is at the start of the top row, as it is in the plug-in, and the bar and key are over the picture
  { const play = $('#play'), now = $('#now'); if (big.matches) $('#house').append(now); else $('#bar').append(play, now); }
  // ask
  UI.who = ['Everyone', ...D.people].map((n, i) => el('button', { text: n, tip: i ? `Requests go to ${n}. You can also tap ${n} in the house.` : 'Requests go to the whole house.', onclick: () => choose(i ? i - 1 : 4) }));
  UI.hint = el('p', { class: 'hint' }); const f = el('input', { type: 'range', min: 1, max: 127, value: firm, 'aria-label': 'Firmness', tip: 'How firmly you ask. Near the top gets more of a yes, but it makes them cross.', oninput: e => { firm = +e.target.value; fillSlider(e.target); } }); fillSlider(f);
  UI.asks = D.asks.map(a => el('button', { text: a.name, tip: a.tip, onclick: () => ask(a.kind) })); UI.want = D.wants.map(([n, s], i) => el('button', { text: s, tip: `Ask for ${n}. ${D.wantTip}`, onclick: () => ask(D.wantKind, i) })); UI.aside = S.world === 'dance' ? [] : [0, 1].map(() => el('p', { class: 'aside' }));
  const kids = [el('div', { class: 'who' }, ...UI.who), el('div', { class: 'asks' + (D.asks.length > 8 ? ' five' : '') }, ...UI.asks), el('div', { class: 'row' }, el('span', { class: 'lab', text: 'Firmness' }), f)]; if (UI.aside.length) kids.push(UI.aside[1]);
  $('#ask').replaceChildren(...kids, UI.hint, keys());
  // people
  UI.cards = D.people.map((n, i) => { const m = el('button', { class: 'mute', text: 'M', 'aria-label': 'Mute ' + n, tip: `Mutes ${n}.`, onclick: () => { set('mute' + i, P['mute' + i] ? 0 : 1); press(m, P['mute' + i]); } }); press(m, P['mute' + i]); const c = { ins: el('span', { class: 'ins', text: D.plays[i] }), state: el('p', { class: 'state' }), canvas: el('canvas', { 'aria-hidden': 'true' }), bored: el('b'), cross: el('b') };
    c.box = el('div', { class: 'card' }, el('div', { class: 'top' }, el('button', { class: 'name', style: `color:var(--p${i})`, text: n, tip: `Talk to just ${n}. Tap again to talk to everyone.`, onclick: () => choose(chosen === i ? 4 : i) }), c.ins, slider('lev' + i, `${n}'s level.`, n + ' level'), m), c.state, el('div', { class: 'low' }, c.canvas, el('div', { class: 'mood' }, el('div', {}, el('span', { text: 'Bored' }), el('i', {}, c.bored)), el('div', { class: 'x' }, el('span', { text: 'Cross' }), el('i', {}, c.cross))))); return c; });
  UI.diary = el('ul', { class: 'diary' }); $('#people').replaceChildren(...UI.cards.map(c => c.box), el('div', { class: 'diarybox' }, el('h2', { text: 'House diary' }), UI.diary));
  // rules
  $('#rules').replaceChildren(el('h2', { text: 'House rules' }), el('div', { class: 'sliders' }, ...D.settings.filter(r => r.place === 0 && r.kind === 0).map(r => { const v = el('span', { text: valueText(r, P[r.id]) }); return el('div', { tip: r.tip }, el('div', { class: 'cap' }, el('b', { text: r.name }), v), slider(r.id, r.tip, r.name, x => v.textContent = valueText(r, x))); })));
  // the music, and what's left
  const pick = (k, opts, tip, go) => el('select', { tip, 'aria-label': tip.split('.')[0], onchange: e => go(+e.target.value) }, ...opts.map((o, i) => el('option', { value: i, text: o, selected: i === P[k] }))), field = (n, c, wide) => el('label', { class: 'f' + (wide ? ' wide' : '') }, el('span', { class: 'lab', text: n }), c);
  const flag = (n, tip, on, go) => { const b = el('button', { text: n, tip, onclick: () => { on = !on; press(b, on); go(on); } }); press(b, on); return b; };
  const house = pick('house', D.presets.map(h => h[0]), D.presetTip, i => { Object.assign(P, Object.fromEntries(D.presets[i][1].split(',').map(q => { const [k, v] = q.split('='); return [k, k === 'key' && S.world === 'goldberg' && P.music ? 24 : +v]; })), { house: i }); worker.postMessage({ t: 'params', w: S.world, p: list(S.world), rebuild: true }); keep(); const y = $('#music').scrollTop; build(); $('#music').scrollTop = y; });
  const made = Object.fromEntries(D.settings.filter(r => r.kind !== 0 && r.place < 2).map(r => { const k = r.id, t = r.tip, n = r.name;
    if (r.kind === 1) { const o = k === 'canon' ? D.pieces[P.music] : r.words.split('|'), e = pick(k, o, t, v => set(k, v)); e.disabled = o.length < 2; return [k, field(n, e, k === 'canon')]; }
    if (r.kind === 2) { const b = flag(n, t, P[k], v => { set(k, v ? 1 : 0); if (k === 'speed') UI.bpm.disabled = v; }); return [k, el('div', { class: 'f' }, el('span', { class: 'lab', text: k === 'low' ? 'Pitch' : 'Tempo follows' }), b)]; }
    const e = el('input', { type: 'number', inputmode: 'numeric', min: r.lo, max: r.hi, step: 1, value: Math.round(P[k]), tip: t, disabled: !!P.speed, onchange: () => { e.value = clamp(Math.round(+e.value) || r.def, r.lo, r.hi); set(k, +e.value); } }); UI.bpm = e; return [k, field('BPM', e)]; }));
  UI.seed = el('input', { type: 'text', inputmode: 'numeric', 'aria-label': 'Seed', tip: `The seed. The same seed and settings always give the same ${D.night.toLowerCase()}. Type one to go back to it.`, onchange: () => { const v = parseInt(UI.seed.value.replace(/\D/g, ''), 10); if (v > 0) worker.postMessage({ t: 'seed', v: Math.min(v, 2147483647) }); UI.seed.blur(); } }); const go = el('input', { type: 'number', inputmode: 'numeric', min: 1, max: 5000, placeholder: 'Bar', 'aria-label': 'Go to bar', tip: `Go to any bar of the ${D.night.toLowerCase()}.` }), jump = () => { const b = clamp(Math.round(+go.value) || 1, 1, 5000); worker.postMessage({ t: 'jump', bar: b }); go.value = ''; go.blur(); };
  UI.night = el('h2'); UI.bonds = Array.from({ length: 6 }, () => el('p')); UI.forget = el('button', { tip: 'Everything you asked for is kept, so it happens again at the same bar. This clears it.', onclick: () => worker.postMessage({ t: 'forget' }) }); const ngt = D.night.toLowerCase();
  let sure = 0; const wipeB = el('button', { text: 'Wipe their memories', tip: 'They forget each other, and everything you asked for. You tap it twice.', onclick: () => { if (Date.now() - sure < 4000) { sure = 0; wipeB.textContent = 'Wipe their memories'; worker.postMessage({ t: 'wipe' }); $('#nights').close(); say("They've just met."); } else { sure = Date.now(); wipeB.textContent = 'Tap again to wipe'; setTimeout(() => { wipeB.textContent = 'Wipe their memories'; }, 4000); } } });
  // the same order as the plug-in: a row for the night, then a row for what they're playing. On a phone the second one comes first, because that's what people reach for
  const firstRow = ['key', 'bpm'], rest = D.settings.filter(r => r.place === 1 && made[r.id] && !firstRow.includes(r.id)).map(r => made[r.id]); made.key.classList.add('key'); made.bpm.classList.add('bpm');
  UI.nightB = el('button', { class: 'nightb', tip: `What they remember. Go on to the next ${ngt}, see who gets on with whom, or wipe their memories.`, onclick: () => { $('#nights').showModal(); wordsNow(); } });
  const seedF = el('div', { class: 'f seed' }, el('span', { class: 'lab', text: 'Seed' }), el('div', { class: 'two' }, UI.seed, el('button', { class: 'small', text: 'New', tip: `Rolls a new seed: a different ${ngt} with the same people, memories and requests.`, onclick: () => worker.postMessage({ t: 'seed', v: random() }) })));
  const night_ = el('div', { class: 'f nf' }, el('span', { class: 'lab', text: 'Memories' }), UI.nightB), kind = field('Kind', house, true); kind.classList.add('kind');
  $('#music').replaceChildren(el('div', { class: 'line first' }, big.matches ? $('#play') : null, made.bpm, kind, made.key, seedF, night_), el('div', { class: 'line song' }, ...rest, UI.want.length ? el('div', { class: 'f wide askfor' }, el('span', { class: 'lab', text: 'Ask for' }), el('div', { class: 'genres' }, ...UI.want)) : null, UI.aside[0]));
  const inRules = D.settings.filter(r => r.place === 0 && made[r.id]).map(r => made[r.id]); if (inRules.length) $('#rules').append(el('div', { class: 'set' }, ...inRules));
  $('#nights').replaceChildren(UI.night, el('div', { class: 'bonds' }, ...UI.bonds), el('div', { class: 'set' }, el('button', { text: 'Next ' + ngt, title: `On to the next ${ngt}: a new seed, but they remember this one.`, onclick: () => { worker.postMessage({ t: 'next' }); $('#nights').close(); say(`A new ${ngt}. They remember the last one.`); } }), wipeB, el('button', { class: 'main', text: 'Close', onclick: () => $('#nights').close() })));
  $('#setup').replaceChildren(el('div', { class: 'set out' }, el('button', { text: 'Audio…', tip: 'Makes WAV files: everyone together, or a file for each person.', onclick: bounce }), el('button', { text: 'Last 64 bars as MIDI', tip: 'A MIDI file of what they just played, with a track for each person.' + (['ravi', 'otto', 'dream', 'vega', 'mud'].includes(S.world) ? ' Notes that lie between the piano\'s have pitch bend: set your synth\'s bend range to 2 semitones.' : ''), onclick: () => worker.postMessage({ t: 'kept' }) }),
      flag('Run on freely', 'Off: Play always starts from bar 1, and bar 33 is always the same bar 33. On: Play carries on from where they stopped.', S.free, v => { S.free = v ? 1 : 0; worker.postMessage({ t: 'free', on: S.free }); keep(); }), UI.forget,
      el('div', { class: 'f wide' }, el('span', { class: 'lab', text: 'Go to bar' }), el('div', { class: 'two' }, go, el('button', { class: 'small', text: 'Go', tip: `Go to any bar of the ${ngt}.`, onclick: jump }))),
      flag('Lighter sound', 'Simpler filters on the bass and acid box in the Dance house, for a phone that crackles or gets hot. It comes on by itself if the phone falls behind.', S.light === true || S.light === 'on', v => { S.light = v ? 'on' : 'off'; worker.postMessage({ t: 'quality', q: v ? 0 : 1 }); keep(); }), 'wakeLock' in navigator ? flag('Keep screen awake', 'Stops the screen going off while they play. Phones often silence a page when they lock.', S.awake, v => { S.awake = v; awake(); keep(); }) : null),
    el('div', { class: 'foot' }, el('span', { text: 'Strange Loop' }), el('button', { text: 'About and licences', onclick: () => $('#about').showModal() })));
  choose(chosen); if (view && view.awake && info) wordsNow();
}

// ---------------------------------------------------------------- playing
async function awake() { try { if (playing && S.awake && !document.hidden) lamp = lamp || await navigator.wakeLock.request('screen'); else { lamp && lamp.release(); lamp = null; } if (lamp) lamp.onrelease = () => { lamp = null; }; } catch { lamp = null; } }
async function audio() {
  if (ctx) return; try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch {}
  const A = window.AudioContext || window.webkitAudioContext; ctx = new A({ latencyHint: 'playback' }); const { port1, port2 } = new MessageChannel(); worker.postMessage({ t: 'port', port: port1, rate: ctx.sampleRate }, [port1]);
  let modern = !!ctx.audioWorklet; if (modern) { const u = URL.createObjectURL(new Blob([workletText], { type: 'text/javascript' })); try { await ctx.audioWorklet.addModule(u); } catch { modern = false; } URL.revokeObjectURL(u); }
  if (modern) { node = new AudioWorkletNode(ctx, 'feed', { numberOfInputs: 0, outputChannelCount: [2] }); node.port.onmessage = e => { clock = e.data; }; node.port.postMessage({ port: port2 }, [port2]); }
  else {   // opened from disk, or without https: the older way
    node = ctx.createScriptProcessor(2048, 0, 2); const q = []; let at = 0, eaten = 0, dry = 0, was = false; port2.onmessage = m => q.push(m.data);
    node.onaudioprocess = e => { const l = e.outputBuffer.getChannelData(0), r = e.outputBuffer.getChannelData(1); let i = 0; while (i < l.length && q.length) { const c = q[0], k = Math.min(l.length - i, c.l.length - at); l.set(c.l.subarray(at, at + k), i); r.set(c.r.subarray(at, at + k), i); i += k; at += k; eaten += k; if (at >= c.l.length) { q.shift(); at = 0; } } l.fill(0, i); r.fill(0, i); if (i < l.length && was) dry++; was = i === l.length; clock = { eaten, time: ctx.currentTime }; port2.postMessage({ eaten, dry }); }; }
  node.connect(ctx.destination); ctx.onstatechange = () => { if (ctx.state === 'interrupted' && !document.hidden && playing) ctx.resume(); };
}
/** They start by themselves. A browser won't let a page make a sound until it's been touched, so until then they play in silence, and the first tap or key anywhere turns the sound on. */
function mime(on) { if (on) looks = []; miming = on ? performance.now() : 0; worker.postMessage({ t: 'mime', on }); }
async function begin() {
  const heard = navigator.userActivation && navigator.userActivation.hasBeenActive; let free = heard; if (!free) try { const A = window.AudioContext || window.webkitAudioContext, c = new A(); await new Promise(r => setTimeout(r, 150)); free = c.state === 'running'; c.close(); } catch {}
  if (playing || touched) return play(true); if (free) return play(true); playing = true; mime(true); $('#sound').hidden = false; if (view && view.awake) wordsNow();
}
const touch = () => { if (!miming) { if (!booted) touched = performance.now(); return; } touched = performance.now(); miming = 0; looks = []; $('#sound').hidden = true; play(true); setTimeout(() => { if (playing && ctx && ctx.state !== 'running' && ctx.state !== 'interrupted' && !document.hidden) { mime(true); $('#sound').hidden = false; } }, 900); };
for (const t of ['pointerup', 'click', 'keydown']) document.addEventListener(t, touch, { capture: true, passive: true });
/** The tap that turned the sound on has been used, if it was on the Play button. */
const toggle = () => { if (performance.now() - touched < 500 && playing) return; play(!playing); };
async function play(on) {
  if (!booted) return; playing = on; if (on) { clearTimeout(sleepAt); try { const a = audio(); if (ctx.state !== 'running') ctx.resume(); await a; } catch (e) { playing = false; toast("This browser couldn't start the sound: " + e.message); return; } }
  worker.postMessage({ t: 'play', on: playing }); awake(); if (view && view.awake) wordsNow();
}
async function go(w) {
  if (w === S.world && booted) return; if (!still.matches && view && view.awake) { const c = el('canvas', { width: canvas.width, height: canvas.height }); c.getContext('2d').drawImage(canvas, 0, 0); wipe = { c, t: performance.now(), o: Array.from({ length: 240 }, Math.random) }; }
  S.world = w; D = WORLDS[w]; P = S.params[w]; chosen = 4; looks = []; message = ''; const v = await viewer(w); if (S.world !== w) return; view = v; view.awake = false; build(); keep();
  worker.postMessage({ t: 'world', w, params: list(w), saved: S.saved[w] ? un64(S.saved[w]).buffer : null, seed: random() });
}

// ---------------------------------------------------------------- saving files
const give = (b, name) => { const a = el('a', { href: URL.createObjectURL(b), download: name }); document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 60000); };
function midi(all, w) {
  const W = WORLDS[w], now = Math.floor(info ? info[0] : 0), k = all.filter(e => e[0] < now + 1 && e[0] >= now - 1023); if (!k.length) { toast('Nothing to save yet. Let them play first.'); return; }
  const from = Math.max(0, Math.floor((now + 16) / 16) * 16 - 1024), first = Math.max(from, Math.floor(k[0][0] / 16) * 16), out = [], vlq = n => { const b = [n & 127]; while (n >>= 7) b.unshift(n & 127 | 128); return b; }, chunk = (id, d) => [...id].map(c => c.charCodeAt(0)).concat([d.length >>> 24, d.length >>> 16 & 255, d.length >>> 8 & 255, d.length & 255], d);
  const us = Math.round(6e7 / info[1]), tracks = [[0, 255, 81, 3, us >> 16, us >> 8 & 255, us & 255, 0, 255, 88, 4, 4, 2, 24, 8, 0, 255, 47, 0]];
  [...W.people, ...(w === 'dance' ? [W.fifth] : [])].forEach((name, who) => {
    const notes = [], open = {}, bends = []; let was = 0; for (const [at, len, p, n0, vel, bend] of k) { if (p !== who || at < first) continue; const n = n0, a = (at - first) * 240, b = a + Math.max(.05, len) * 240, o = open[n]; if (o && o[1] > a) o[1] = a - 1; notes.push(open[n] = [a, b, n, vel]); if (bend !== was) { was = bend; const v = bend + 8192; bends.push([Math.max(0, Math.round(a) - 1), .5, [0xe1 + who, v & 127, v >> 7]]); } }
    const ev = bends; for (const [a, b, n, vel] of notes) if (b > a) { ev.push([Math.round(a), 1, [0x91 + who, n, vel]], [Math.round(Math.max(a + 1, b)), 0, [0x81 + who, n, 64]]); } ev.sort((a, b) => a[0] - b[0] || a[1] - b[1]); const d = [0, 255, 3, name.length, ...[...name].map(c => c.charCodeAt(0))]; let t = 0; for (const [at, , m] of ev) { d.push(...vlq(at - t), ...m); t = at; } d.push(0, 255, 47, 0); tracks.push(d); });
  const head = chunk('MThd', [0, 1, 0, tracks.length, 960 >> 8, 960 & 255]); give(new Blob([new Uint8Array(head.concat(...tracks.map(t => chunk('MTrk', t))))], { type: 'audio/midi' }), `Music People ${W.name} seed ${seed} bars ${first / 16 + 1} to ${Math.floor(now / 16) + 1}.mid`);
}
let crcT; const crc = (c, b) => { if (!crcT) crcT = Uint32Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; ++k) n = n & 1 ? 0xedb88320 ^ n >>> 1 : n >>> 1; return n; }); for (let i = 0; i < b.length; ++i) c = crcT[(c ^ b[i]) & 255] ^ c >>> 8; return c; };
async function zip(files) {   // stored, not squashed: audio wouldn't shrink
  const parts = [], dir = []; let at = 0; for (const [name, blob] of files) { let c = -1; for (let o = 0; o < blob.size; o += 1 << 22) c = crc(c, new Uint8Array(await blob.slice(o, o + (1 << 22)).arrayBuffer())); c = ~c >>> 0; const n = new TextEncoder().encode(name), h = (sig, len, extra) => { const d = new DataView(new ArrayBuffer(len)); d.setUint32(0, sig, true); let p = 4; if (extra) { d.setUint16(4, 20, true); p = 6; } d.setUint16(p, 20, true); d.setUint16(p + 2, 0x800, true); d.setUint16(p + 8, 0x5d9a, true); d.setUint32(p + 10, c, true); d.setUint32(p + 14, blob.size, true); d.setUint32(p + 18, blob.size, true); d.setUint16(p + 22, n.length, true); if (extra) d.setUint32(42, at, true); return d.buffer; };
    parts.push(h(0x04034b50, 30), n, blob); dir.push(h(0x02014b50, 46, true), n); at += 30 + n.length + blob.size; }
  const cd = new Blob(dir), e = new DataView(new ArrayBuffer(22)); e.setUint32(0, 0x06054b50, true); e.setUint16(8, files.length, true); e.setUint16(10, files.length, true); e.setUint32(12, cd.size, true); e.setUint32(16, at, true); return new Blob([...parts, cd, e.buffer], { type: 'application/zip' });
}
function bounce() {
  const d = $('#bounce'), num = v => el('input', { type: 'number', inputmode: 'numeric', min: 1, max: 5000, value: v, 'aria-label': 'From bar' }), from = num(1), pickN = el('select', { 'aria-label': 'How many bars' }, ...[8, 16, 32, 64].map(n => el('option', { value: n, text: n + ' bars', selected: n === 16 }))), how = el('select', { 'aria-label': 'Files' }, el('option', { value: 0, text: 'Everyone together (WAV)' }), el('option', { value: 1, text: 'A WAV for each person, and one for the ' + D.outs[0].toLowerCase() + ' (zip)' })), bar = el('progress', { max: 100, value: 0, hidden: true }), note = el('p', { text: `Plays the ${D.night.toLowerCase()} again from its seed, with your requests and the settings as they are now. The echoes are left to ring at the end.` }); let w = null;
  const close = () => { w && w.terminate(); w = null; d.close(); }, start = el('button', { class: 'main', text: 'Make it', onclick: () => {
    const b = +pickN.value, a = clamp(Math.round(+from.value) || 1, 1, 5000), each = how.value === '1', name = S.world, W = WORLDS[name], sd = seed; from.value = a; start.disabled = true; bar.hidden = false; w = new Worker(workerURL); const fail = m => { note.textContent = "It didn't work: " + m; start.disabled = false; bar.hidden = true; w && w.terminate(); w = null; };
    w.onerror = e => fail(e.message); w.onmessage = async e => { const m = e.data; if (m.t === 'progress') bar.value = m.v; else if (m.t === 'error') fail(m.m); else if (m.t === 'saved') { const base = `Music People ${W.name} seed ${sd} bars ${a} to ${a + b - 1}`; try { give(each ? await zip(m.files.map((f, i) => [`${W.outs[i]}.wav`, f])) : m.files[0], base + (each ? '.zip' : '.wav')); note.textContent = 'Saved to your downloads: ' + base; } catch (x) { fail(x.message); return; } start.disabled = false; bar.hidden = true; w && w.terminate(); w = null; } };
    w.postMessage({ t: 'boot', mods, ogg, quality: 1 }); w.postMessage({ t: 'save', w: name, params: list(name), saved: un64(S.saved[name]).buffer, rate: ctx ? ctx.sampleRate : 48000, from: a, bars: b, each }); } });
  d.replaceChildren(el('h2', { text: 'Save as audio' }), note, el('div', { class: 'set' }, el('label', { class: 'f' }, el('span', { class: 'lab', text: 'From bar' }), from), el('label', { class: 'f' }, el('span', { class: 'lab', text: 'How long' }), pickN), el('label', { class: 'f wide' }, el('span', { class: 'lab', text: 'Files' }), how)), el('p', {}, bar), el('div', { class: 'set' }, el('button', { text: 'Close', onclick: close }), start)); d.oncancel = close; d.showModal();
}

// ---------------------------------------------------------------- hands
$('#play').onclick = toggle; $$('.seg button').forEach(b => { b.dataset.tip = b.title = WORLDS[b.dataset.go].line; b.onclick = () => go(b.dataset.go); }); $$('nav button').forEach(b => { b.onclick = () => { S.tab = b.dataset.tab; document.body.dataset.tab = S.tab; $$('nav button').forEach(c => c.setAttribute('aria-selected', c === b)); if (view && view.awake) wordsNow(); keep(); }; });
$('#play').title = $('#play').dataset.tip;
const helpOn = on => { helping = on; press($('#help'), on); document.body.classList.toggle('helping', on); if (on) toast('Tap any control to read what it does. Tap ? again to finish.'); }; $('#help').onclick = () => helpOn(!helping);
for (const t of ['pointerdown', 'mousedown', 'click', 'touchstart']) document.addEventListener(t, e => { if (!helping || e.target.closest('#help') || e.target.closest('nav')) return; const c = e.target.closest('[data-tip]'); if (t !== 'touchstart' || c) { if (c || e.target.closest('button,select,input,canvas')) { if (e.cancelable && t !== 'touchstart') e.preventDefault(); e.stopPropagation(); } } if (t === 'click' && c) toast(c.dataset.tip, 6000); }, { capture: true, passive: t === 'touchstart' });
canvas.dataset.tip = 'Tap someone to talk to just them. Tap them again to talk to everyone. Animals and mirror balls can be tapped too.'; canvas.title = canvas.dataset.tip;
canvas.addEventListener('click', e => { if (!view || !view.awake) return; const r = canvas.getBoundingClientRect(), x = (e.clientX - r.left) / r.width * 410, y = (e.clientY - r.top) / r.height * 246; const thing = view.x.vw_click(x, y); if (thing >= 0) { ask(thing, 0, 15); return; } let best = 4, d = 26; spots.forEach(([a, b], i) => { const q = Math.hypot(a - x, b - 16 - y); if (q < d) { d = q; best = i; } }); const give = playing ? view.x.vw_offer() : -1; if (give >= 0 && best < 4) { ask(give, 0, 1 << best); return; } choose(best === chosen ? 4 : best); });
document.addEventListener('keydown', e => { if (e.code === 'Space' && !e.target.closest('button,input,select,dialog,summary')) { e.preventDefault(); toggle(); } if (e.key === 'Escape' && helping) helpOn(false); });
document.addEventListener('visibilitychange', () => { if (miming) worker.postMessage({ t: 'mime', on: false }); if (!document.hidden) { if (miming) mime(true); if (playing && ctx && ctx.state !== 'running') ctx.resume(); awake(); } }); addEventListener('pagehide', () => { try { localStorage.setItem(STORE, JSON.stringify(S)); } catch {} });
new ResizeObserver(sized).observe($('#house')); big.addEventListener('change', build);

// ---------------------------------------------------------------- start
let workletText; setTimeout(() => { if (!booted && /^Waking/.test($('#wait').textContent)) $('#wait').textContent = "They're taking a long time to wake. Try reloading the page, or another browser."; }, 20000); (async () => {
  try {
    build(); sized(); workletText = blobOf('j-worklet'); workerURL = URL.createObjectURL(new Blob([blobOf('j-worker')], { type: 'text/javascript' }));
    mods = await WebAssembly.compile(un64(blobOf('w-music'))); ogg = ['violin', 'viola', 'cello', 'keys', 'ravi', 'otto', 'slainte', 'piano', 'bass', 'jazz', 'mud', 'metal'].map(n => un64(blobOf('s-' + n)).buffer);
    worker = new Worker(workerURL); worker.onerror = e => toast('Something went wrong: ' + e.message, 9000);
    worker.onmessage = e => { const m = e.data; if (m.t === 'look') { if (m.w !== S.world) return; if (m.frame < 0) looks = []; looks.push(m); if (looks.length > 400) take(looks.shift()); } else if (m.t === 'state') { S.saved[m.w] = to64(new Uint8Array(m.b)); keep(); } else if (m.t === 'ready') { booted = true; $('#wait').hidden = true; $('#wait').style.display = 'none'; } else if (m.t === 'idle') { sleepAt = setTimeout(() => { if (!playing && ctx) ctx.suspend(); }, 800); } else if (m.t === 'slow') { if (S.light === 'auto' && S.world === 'dance') { worker.postMessage({ t: 'quality', q: 0 }); S.light = 'on'; keep(); build(); toast('Switched to the lighter sound, because this device was falling behind. You can change it back under More.'); } } else if (m.t === 'kept') midi(m.list, m.w); else if (m.t === 'error') toast('Something went wrong: ' + m.m, 9000); };
    worker.postMessage({ t: 'boot', mods, ogg, quality: S.light === 'on' ? 0 : 1 }); worker.postMessage({ t: 'free', on: S.free }); await document.fonts.ready; await go(S.world); requestAnimationFrame(frame); const up = setInterval(() => { if (booted) { clearInterval(up); begin(); } }, 40);
  } catch (e) { $('#wait').textContent = typeof WebAssembly === 'undefined' || /compile|simd|wasm/i.test(e.message || '') ? 'This browser is too old to run Music People. It needs one from 2023 or later.' : 'It didn\'t start: ' + e.message; }
})();
