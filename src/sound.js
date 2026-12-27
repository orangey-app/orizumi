// Orizumi sounds, all generated. No wave or fold is ever repeated: each is made fresh when it is needed.
function Soundscape(ctx, onWave = () => {}) {
  const R = (a = 0, b = 1) => a + Math.random() * (b - a), SR = 24000, now = () => ctx.currentTime;
  const out = ctx.createGain(), limit = ctx.createDynamicsCompressor();
  limit.threshold.value = -8; limit.ratio.value = 12; limit.attack.value = .003; out.connect(limit).connect(ctx.destination);
  const bus = () => { const g = ctx.createGain(); g.connect(out); return g; };
  const sea = bus(), paper = bus(), swell = ctx.createGain(); swell.gain.value = 0; swell.connect(sea);
  // raw material: long stretches of noise, always entered at a random place. k: how bright
  const noise = (sec, k, grain) => {
    const n = SR * sec | 0, m = 4800, b = ctx.createBuffer(2, n, SR);
    for (let c = 0; c < 2; c++) {
      const x = new Float32Array(n + m); let a = 0, s = 0, e = .5, to = .5;
      for (let i = 0; i < n + m; i++) { a += k * ((Math.random() * 2 - 1) - a); s += .003 * (a - s); if (grain) { if (i % 160 === 0) to = Math.pow(Math.random(), 2.2); e += .03 * (to - e); } x[i] = (a - s) * (grain ? .25 + 1.5 * e : 1); }
      const d = b.getChannelData(c); for (let i = 0; i < n; i++) { const t = i / m; d[i] = i < m ? x[i] * Math.sqrt(t) + x[n + i] * Math.sqrt(1 - t) : x[i]; }
    }
    return b;
  };
  let body, foam, bed = null, until = 0, timer = null, pace = 1, bright = 1;
  const ready = () => { body ||= noise(19, .12); foam ||= noise(13, .5, true); };
  const source = (buf, t, end) => { const s = ctx.createBufferSource(); s.buffer = buf; s.loop = true; s.start(t, R(0, buf.duration)); if (end) s.stop(end); return s; };
  const curve = (p, t, pts) => { p.setValueAtTime(pts[0][1], t); for (const [u, v] of pts.slice(1)) p.exponentialRampToValueAtTime(v, t + u); };
  // One wave: it gathers, opens up as it breaks, then draws back over the sand for much longer than it took to arrive.
  function wave(t, size, to = swell) {
    const open = bright * brightTide(t);
    const up = R(2.6, 3.8), back = R(6, 8.5) * (.8 + size * .4), pan = R(-.45, .45), p = ctx.createStereoPanner(), end = t + up + back + .1;
    p.pan.setValueAtTime(pan, t); p.pan.linearRampToValueAtTime(pan * -.4, end); p.connect(to);
    const layer = (buf, peak, low, high, rest, late) => {
      const s = source(buf, t, end), f = ctx.createBiquadFilter(), g = ctx.createGain(); f.type = 'lowpass'; f.Q.value = .2;
      curve(f.frequency, t, [[0, low], [up + late, high * open], [up + late + back * .35, (high * .55 + rest * .45) * open], [up + back, rest]]);
      curve(g.gain, t, [[0, .0004], [up * .55, peak * .16], [up + late, peak], [up + late + back * .3, peak * .36], [up + back * .75, peak * .06], [up + back, .0004]]);
      s.connect(f).connect(g).connect(p);
    };
    layer(body, .95 * size, 260, 1250 + 500 * size, 300, 0);
    layer(foam, .085 * size, 700, 3100, 900, .55); // the fizz of foam, arriving just after the break
    onWave({ t, up, back, size, pan });
  }
  // Pace and brightness wander by about a third either way. Each follows two slow tides whose periods (roughly 20 and
  // 45 minutes) never line up, starting from the middle.
  const tide = () => { const a = R(40, 55) * 60, b = R(18, 25) * 60, p = R() < .5 ? 1 : -1, q = R() < .5 ? 1 : -1; return t => 2 ** (.3 * p * Math.sin(6.2832 * t / a) + .14 * q * Math.sin(6.2832 * t / b)); };
  const paceTide = tide(), brightTide = tide();
  function fill(to) { while (until < to) { const size = Math.pow(R(), .8) * .6 + .4; wave(until, size); until += R(7, 11.5) / (pace * paceTide(until)); } }
  function play(on) {
    const t = now(); clearInterval(timer); swell.gain.cancelScheduledValues(t);
    if (!on) { swell.gain.setTargetAtTime(0, t, .5); return; }
    ready(); swell.gain.setTargetAtTime(.5, t, .8); until = Math.max(until, t + .1);
    if (!bed) { // the far sea: a low murmur that wanders slowly
      const s = source(body, t), f = ctx.createBiquadFilter(), g = ctx.createGain(), w = source(noise(17, .0002), t), d = ctx.createGain();
      f.type = 'lowpass'; f.frequency.value = 340; g.gain.value = .12; d.gain.value = 1.2; s.connect(f).connect(g).connect(swell); w.connect(d).connect(g.gain); bed = s;
    }
    const tick = () => fill(now() + 14); tick(); timer = setInterval(tick, 4000);
  }
  // Paper: fibres sliding as the flap turns over. It swells, then only fades; nothing closes it.
  function fold() {
    const t = now() + .01, peak = R(.24, .32), tail = R(.2, .26), n = SR * 1.5 | 0, b = ctx.createBuffer(1, n, SR), d = b.getChannelData(0), soft = R(.18, .26); let y = 0, rough = .6, to = .6, tick = 0;
    for (let i = 0; i < n; i++) {
      const u = i / SR, env = (u < peak ? Math.pow(Math.sin(1.5708 * u / peak), 1.6) : Math.exp(-Math.pow((u - peak) / tail, 1.25))) * Math.min(1, (1.5 - u) / .3);
      if (i % 110 === 0) to = R(.4, 1); rough += .02 * (to - rough); if (Math.random() < .0013 * env * env) tick = R(.3, .8) * env; tick *= .92;
      const w = Math.random() * 2 - 1; y += soft * (w - y); d[i] = ((w - y) * rough * .2 + w * tick * .2) * env;
    }
    const s = ctx.createBufferSource(), lp = ctx.createBiquadFilter(), hp = ctx.createBiquadFilter(), p = ctx.createStereoPanner(), g = ctx.createGain(), dir = R() < .5 ? -1 : 1;
    s.buffer = b; s.playbackRate.value = R(.9, 1.08); lp.type = 'lowpass'; lp.frequency.setValueAtTime(R(4600, 5400), t); lp.frequency.exponentialRampToValueAtTime(1800, t + 1.1); hp.type = 'highpass'; hp.frequency.value = 280;
    p.pan.setValueAtTime(-.25 * dir, t); p.pan.linearRampToValueAtTime(.2 * dir, t + .8); g.gain.value = 1.2; s.connect(hp).connect(lp).connect(p).connect(g).connect(paper); s.start(t);
  }
  return { play, fill, fold, set pace(v) { pace = v; }, set bright(v) { bright = v; }, level(k, v) { ({ sea, paper, out })[k].gain.setTargetAtTime(v, now(), .08); } };
}
