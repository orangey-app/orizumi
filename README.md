# Orizumi

A calm paper-folding puzzle. Fold a square sheet along lines through a grid of
5 × 5 points until it matches the shape, in the fewest folds.

![A folded shape beside the name Orizumi](preview.png)

**Play it:** <https://orangey-app.github.io/orizumi/>

- **Fold:** pick two points for the line, then the side to fold. Every fold goes
  through all layers, and the paper must stay on the sheet's original square.
- **Five levels**, from Easy (3 folds) to Master (5 folds, with an edge that has
  been mirrored three times or more).
- **Make a shape** of your own, and share any puzzle with a link that opens it.
- **Hint** (in the Menu, or H) dots the next fold line on the paper. If no way is left
  in the fewest folds, it says how many to undo first.
- Undone folds leave a faint crease, as paper does.
- Sound is optional: waves, and paper when you fold.
- **By keyboard:** the board is one Tab stop. Arrow keys move between the points,
  Enter picks one, S (or *Other side*) switches the side that folds, and Enter folds.
- **For low vision**, Menu → Settings has *Plain paper*, which leaves the marbling out, and
  *Bolder*, with larger, heavier text, thicker lines and bigger points. Both are on by
  themselves when the system asks for more contrast.

One self-contained HTML file: no libraries, no server, nothing sent anywhere.
Results stay in your browser. Part of the
[Orangey](https://orangey-app.github.io/orangey/) family.

## How a puzzle is written

The points are A to Y, row by row. A fold is two letters: going from the first
point to the second, the paper on the right folds over. A puzzle's name is Z plus
the same letters shuffled, so the name does not show the folds. It hides them from
a glance, not from someone who reads `src/codec.js`.

## The code

| | |
|---|---|
| `index.html` | the built game, the page that is published |
| `src/page.html` | layout, drawing and play |
| `src/engine.js` | folding, and comparing outlines |
| `src/codec.js` | fold letters, names, and the solvers behind hints and shapes players make |
| `src/sound.js` | the waves and the paper |
| `src/puzzles.js` | the puzzles and their levels |
| `tools/` | finding new puzzles and rating how hard they are |
| `tests/` | plays the built game in a browser |

Edit the files in `src/`, then:

```
node build.mjs                  puts everything into index.html
python tests/play.py            plays every level at three screen sizes
python tests/share.py           checks links and sharing
python tests/hint.py            follows hints from good and bad positions
python tests/access.py          plays by keyboard alone, checks plain paper and Bolder
python tools/levels.py          rates every puzzle again (takes several minutes)
```

The build needs only Node. The tests need `pip install playwright pillow` and
`playwright install chromium`; the tools need gcc and numpy.

`puzzles.js` keeps puzzles that are no longer dealt, and the order never changes,
so saved results still find theirs. Add new ones at the end of a set.

## Publishing

GitHub Pages serves `index.html` from the root of `main`: **Settings → Pages →
Deploy from a branch → `main`, `/ (root)`**. Every push then updates the site.

## Licence

MIT, see [LICENSE](LICENSE). The font, Klee One, is under the SIL Open Font
License, see [OFL-KleeOne.txt](assets/fonts/OFL-KleeOne.txt).
