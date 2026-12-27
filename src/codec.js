// Fold letters and names. Points are A to Y, row by row. A fold is two letters: going from the first point to the
// second, the paper on the right folds over. The two outermost points of a line are used, so each fold has one spelling.
// A name is Z plus the same letters shuffled, so that it does not show the folds. Z is never a point.
const Code = (() => {
  const F = typeof Fold !== 'undefined' ? Fold : require('./engine.js');
  const ch = i => String.fromCharCode(65 + i), pt = c => [(c.charCodeAt(0) - 65) % 5, (c.charCodeAt(0) - 65) / 5 | 0];
  const right = (p, q, l) => l[0] * (p[1] - q[1]) + l[1] * (q[0] - p[0]) > 0 ? 1 : -1; // side of l on the right of p->q
  const memo = {};
  function pair(l, s) {
    return memo[[l, s]] ||= (() => {
      const on = []; for (let i = 0; i < 25; i++) if (l[0] * (i % 5) + l[1] * (i / 5 | 0) === l[2]) on.push(i);
      const a = ch(on[0]), b = ch(on[on.length - 1]); return right(pt(a), pt(b), l) === s ? a + b : b + a;
    })();
  }
  const write = sol => sol.map(([l, s]) => pair(l, s)).join('');
  // letters -> folds, or null when the letters are not a sequence of legal folds
  function read(t) {
    if (!/^([A-Y]{2}){1,10}$/.test(t)) return null;
    const sol = []; let S = F.SQUARE;
    for (let i = 0; i < t.length; i += 2) {
      if (t[i] === t[i + 1]) return null;
      const p = pt(t[i]), q = pt(t[i + 1]), l = F.lineOf(p, q), s = right(p, q, l), r = F.fold(S, l, s);
      if (!r.ok) return null; S = r.shape; sol.push([l, s]);
    }
    return sol;
  }
  const turn = (sol, y) => sol.map(([l, s]) => { const [m, k] = F.lineSym(l, F.SYM[y]); return [m, s * k]; });
  const shapeOf = sol => sol.reduce((S, [l, s]) => F.fold(S, l, s).shape, F.SQUARE);
  // Shuffle: multiply, add, reverse the digits, three times over, in base 25. Every step can be undone exactly.
  const A = 7368787n, B = 104729n * 31337n, val = t => [...t].reduce((n, c) => n * 25n + BigInt(c.charCodeAt(0) - 65), 0n);
  const str = (n, k) => { let t = ''; while (k--) { t = ch(Number(n % 25n)) + t; n /= 25n; } return t; };
  const inv = (a, m) => { let [r, s, x, y] = [a % m, m, 1n, 0n]; while (s) { const q = r / s; [r, s, x, y] = [s, r - q * s, y, x - q * y]; } return (x % m + m) % m; };
  const flip = t => [...t].reverse().join('');
  function name(t) { const m = 25n ** BigInt(t.length); for (let i = 0; i < 3; i++) t = flip(str((val(t) * A + B) % m, t.length)); return 'Z' + t; }
  function unname(z) { let t = z.slice(1); const m = 25n ** BigInt(t.length), a = inv(A, m); for (let i = 0; i < 3; i++) t = str(((val(flip(t)) - B) % m + m) * a % m, t.length); return t; }
  // whatever was typed -> canonical fold letters, or null
  function parse(x) {
    const t = x.toUpperCase().replace(/[^A-Z]/g, ''); if (t.length > 21 || (t[0] === 'Z') !== (t.length % 2 === 1)) return null;
    const sol = read(t[0] === 'Z' ? unname(t) : t); return sol && write(sol);
  }
  // Shortest way to make a shape in at most `max` folds: search all shapes up to symmetry, then turn the answer to fit.
  function shortest(T, max) {
    const goal = F.canon(T), key = F.key(T), seen = new Set([F.canon(F.SQUARE)]); let front = [[F.SQUARE, []]];
    for (let d = 1; d <= max; d++) {
      const next = [];
      for (const [S, m] of front) for (const l of F.LINES) for (const s of [1, -1]) {
        const r = F.fold(S, l, s); if (!r.ok) continue; const k = F.canon(r.shape); if (seen.has(k)) continue; seen.add(k);
        const sol = [...m, [l, s]];
        if (k === goal) for (let y = 0; y < 8; y++) { const u = turn(sol, y); if (F.key(shapeOf(u)) === key) return u; }
        next.push([r.shape, sol]);
      }
      front = next;
    }
    return null;
  }
  return { write, read, turn, shapeOf, name, unname, parse, shortest };
})();
if (typeof module !== 'undefined') module.exports = Code;
