// Folding engine. A shape is a list of convex pieces (each a CCW list of [x,y]).
// Paper lives in [0,N]^2. A fold goes through all layers.
const Fold = (() => {
  const N = 4, E = 1e-7;
  const SQUARE = [[[0, 0], [N, 0], [N, N], [0, N]]];
  const gcd = (a, b) => (b ? gcd(b, a % b) : Math.abs(a));

  // Line through two grid points as primitive integers a*x + b*y = c.
  function lineOf(p, q) {
    let a = q[1] - p[1], b = p[0] - q[0];
    const g = gcd(a, b); a /= g; b /= g;
    if (a < 0 || (a === 0 && b < 0)) { a = -a; b = -b; }
    return [a, b, a * p[0] + b * p[1]];
  }
  const LINES = (() => {
    const m = new Map();
    for (let i = 0; i < 25; i++) for (let j = i + 1; j < 25; j++) {
      const l = lineOf([i % 5, (i / 5) | 0], [j % 5, (j / 5) | 0]);
      m.set(l.join(), l);
    }
    return [...m.values()];
  })();

  const area = P => {
    let s = 0;
    for (let i = 0, n = P.length; i < n; i++) {
      const p = P[i], q = P[(i + 1) % n]; s += p[0] * q[1] - q[0] * p[1];
    }
    return s / 2;
  };
  // Part of convex P where s*(ax+by-c) >= 0.
  function clip(P, l, s) {
    const out = [], n = P.length, h = Math.hypot(l[0], l[1]);
    const d = P.map(p => { const v = s * (l[0] * p[0] + l[1] * p[1] - l[2]) / h; return Math.abs(v) < E ? 0 : v; });
    for (let i = 0; i < n; i++) {
      const j = (i + 1) % n;
      if (d[i] >= 0) out.push(P[i]);
      if ((d[i] > 0 && d[j] < 0) || (d[i] < 0 && d[j] > 0)) {
        const t = d[i] / (d[i] - d[j]);
        out.push([P[i][0] + t * (P[j][0] - P[i][0]), P[i][1] + t * (P[j][1] - P[i][1])]);
      }
    }
    return out.length >= 3 && area(out) > E ? out : null;
  }
  function reflectPt(p, l) {
    const k = 2 * (l[0] * p[0] + l[1] * p[1] - l[2]) / (l[0] * l[0] + l[1] * l[1]);
    return [p[0] - k * l[0], p[1] - k * l[1]];
  }
  const reflect = (P, l) => P.map(p => reflectPt(p, l)).reverse();
  const inside = (p, Q) => {
    for (let i = 0, n = Q.length; i < n; i++) {
      const a = Q[i], b = Q[(i + 1) % n];
      if ((b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0]) < -E * 4) return false;
    }
    return true;
  };

  // Fold the side with sign s over the line. Returns {ok, reason, keep, flap, shape}.
  function fold(shape, l, s) {
    const keep = [], flap = [];
    for (const P of shape) {
      const k = clip(P, l, -s), f = clip(P, l, s);
      if (k) keep.push(k);
      if (f) flap.push(reflect(f, l));
    }
    if (!flap.length || !keep.length) return { ok: false, reason: 'miss', keep, flap };
    for (const P of flap) for (const p of P)
      if (p[0] < -E || p[0] > N + E || p[1] < -E || p[1] > N + E) return { ok: false, reason: 'outside', keep, flap };
    return { ok: true, keep, flap, shape: prune(keep.concat(flap)) };
  }
  // Drop pieces hidden entirely inside another piece.
  function prune(S) {
    const out = [];
    const o = S.map(P => [area(P), P]).sort((a, b) => b[0] - a[0]);
    for (const [, P] of o) if (!out.some(Q => P.every(p => inside(p, Q)))) out.push(P);
    return out;
  }

  // Outline of the union, as merged directed segments (region on the left).
  function outline(S) {
    const groups = new Map();
    for (let i = 0; i < S.length; i++) {
      const P = S[i];
      for (let e = 0; e < P.length; e++) {
        const a = P[e], b = P[(e + 1) % P.length];
        const L = Math.hypot(b[0] - a[0], b[1] - a[1]);
        if (L < E) continue;
        const ux = (b[0] - a[0]) / L, uy = (b[1] - a[1]) / L;
        let iv = [[0, L]];
        for (let j = 0; j < S.length && iv.length; j++) if (j !== i) {
          const c = cover(a, ux, uy, L, S[j]);
          if (c) iv = iv.flatMap(([x, y]) => {
            const r = [];
            if (c[0] - x > E) r.push([x, Math.min(y, c[0])]);
            if (y - c[1] > E) r.push([Math.max(x, c[1]), y]);
            return r;
          });
        }
        if (!iv.length) continue;
        const off = ux * a[1] - uy * a[0], t0 = ux * a[0] + uy * a[1];
        let g = null;
        for (const [k, v] of groups) if (Math.abs(k[0] - ux) < 1e-6 && Math.abs(k[1] - uy) < 1e-6 && Math.abs(k[2] - off) < 1e-6) { g = v; break; }
        if (!g) groups.set([ux, uy, off], g = []);
        for (const [x, y] of iv) g.push([t0 + x, t0 + y]);
      }
    }
    const segs = [];
    for (const [[ux, uy, off], g] of groups) {
      g.sort((p, q) => p[0] - q[0]);
      let cur = null; const m = [];
      for (const v of g) { if (cur && v[0] <= cur[1] + 1e-6) cur[1] = Math.max(cur[1], v[1]); else m.push(cur = v.slice()); }
      for (const [x, y] of m) segs.push([[ux * x - uy * off, uy * x + ux * off], [ux * y - uy * off, uy * y + ux * off]]);
    }
    return segs;
  }
  // Interval of the edge a + t*u that is covered by convex Q (so is not outline).
  function cover(a, ux, uy, L, Q) {
    let lo = 0, hi = L;
    for (let i = 0, n = Q.length; i < n; i++) {
      const p = Q[i], q = Q[(i + 1) % n];
      const ex = q[0] - p[0], ey = q[1] - p[1], h = Math.hypot(ex, ey);
      if (h < E) continue;
      const d0 = (ex * (a[1] - p[1]) - ey * (a[0] - p[0])) / h, dd = (ex * uy - ey * ux) / h;
      if (Math.abs(dd) < 1e-9) {
        if (d0 < -E) return null;
        // running along an edge of Q: covered only if Q lies on the outer side
        if (d0 < E && (ex * ux + ey * uy) > 0) return null;
      } else {
        const t = -d0 / dd;
        if (dd > 0) lo = Math.max(lo, t); else hi = Math.min(hi, t);
      }
      if (hi - lo < E) return null;
    }
    return [lo, hi];
  }

  const SYM = [p => p, ([x, y]) => [N - y, x], ([x, y]) => [N - x, N - y], ([x, y]) => [y, N - x],
    ([x, y]) => [N - x, y], ([x, y]) => [x, N - y], ([x, y]) => [y, x], ([x, y]) => [N - y, N - x]];
  const K = 123456.789; // odd scale so that simple fractions never sit on a rounding edge
  const r = v => Math.round((v + 0.0123) * K);
  // Corner set with edges, orientation-free, so mirrored copies compare equal.
  function keyOf(segs, g) {
    const a = [];
    for (const [p, q] of segs) {
      const P = g(p), Q = g(q);
      const u = r(P[0]) * 1e6 + r(P[1]), v = r(Q[0]) * 1e6 + r(Q[1]);
      a.push(u < v ? u + '_' + v : v + '_' + u);
    }
    return a.sort().join('|');
  }
  const key = S => keyOf(outline(S), SYM[0]);
  function canon(S) {
    const o = outline(S); let best = null;
    for (const g of SYM) { const k = keyOf(o, g); if (best === null || k < best) best = k; }
    return best;
  }
  // Stretches where two outlines coincide, with the paper on the same side of both.
  function shared(S, T) {
    const A = outline(S), out = [];
    for (const [p, q] of outline(T)) {
      const L = Math.hypot(q[0] - p[0], q[1] - p[1]), ux = (q[0] - p[0]) / L, uy = (q[1] - p[1]) / L;
      const along = v => ux * (v[0] - p[0]) + uy * (v[1] - p[1]), away = v => Math.abs(ux * (v[1] - p[1]) - uy * (v[0] - p[0]));
      for (const [a, b] of A) {
        if (away(a) > 1e-6 || away(b) > 1e-6) continue;
        const lo = Math.max(0, along(a)), hi = Math.min(L, along(b)); // opposite direction gives hi < lo
        if (hi - lo > 1e-3) out.push([[p[0] + ux * lo, p[1] + uy * lo], [p[0] + ux * hi, p[1] + uy * hi]]);
      }
    }
    return out;
  }
  const lineSym = (l, g) => { // image of a line and of its + side under a symmetry
    const n2 = l[0] * l[0] + l[1] * l[1], p = [l[0] * l[2] / n2, l[1] * l[2] / n2];
    const A = g(p), B = g([p[0] - l[1], p[1] + l[0]]), C = g([p[0] + l[0], p[1] + l[1]]);
    let a = Math.round(B[1] - A[1]), b = Math.round(A[0] - B[0]);
    if (a < 0 || (a === 0 && b < 0)) { a = -a; b = -b; }
    const c = Math.round(a * A[0] + b * A[1]);
    return [[a, b, c], a * C[0] + b * C[1] > c ? 1 : -1];
  };
  return { N, SQUARE, LINES, SYM, lineOf, lineSym, fold, outline, shared, key, canon, area, reflectPt };
})();
if (typeof module !== 'undefined') module.exports = Fold;
