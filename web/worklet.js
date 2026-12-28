// The audio thread only plays what it's handed, so a slow moment on the page can't make it stutter.
class Feed extends AudioWorkletProcessor {
  constructor() { super(); this.q = []; this.at = 0; this.eaten = 0; this.dry = 0; this.was = false; this.n = 0; this.port.onmessage = e => { this.up = e.data.port; this.up.onmessage = m => this.q.push(m.data); }; }
  process(_, out) {
    const [l, r] = out[0], n = l.length; let i = 0;
    while (i < n && this.q.length) { const c = this.q[0], k = Math.min(n - i, c.l.length - this.at); l.set(c.l.subarray(this.at, this.at + k), i); (r || l).set(c.r.subarray(this.at, this.at + k), i); i += k; this.at += k; this.eaten += k; if (this.at >= c.l.length) { this.q.shift(); this.at = 0; } }
    if (i < n && this.was) this.dry++; this.was = i === n;
    if (this.up && ++this.n % 6 === 0) { const m = { eaten: this.eaten, dry: this.dry }; this.up.postMessage(m); this.port.postMessage({ eaten: this.eaten, time: currentTime }); }
    return true;
  }
}
registerProcessor('feed', Feed);
