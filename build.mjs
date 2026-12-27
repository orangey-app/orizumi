// Puts src/ and the font together into one page, index.html, which needs nothing else to run.
//   node build.mjs           writes index.html
//   node build.mjs --check   says whether index.html is up to date with src/
import fs from 'node:fs';
const SITE = 'https://orangey-app.github.io/orizumi/';
const read = f => fs.readFileSync(new URL(f, import.meta.url), 'utf8').replace(/\r\n/g, '\n');
const font = w => fs.readFileSync(new URL(`assets/fonts/klee-one-latin-${w}-normal.woff2`, import.meta.url)).toString('base64');
const face = w => `@font-face{font-family:"Klee One";font-weight:${w};font-display:swap;src:url(data:font/woff2;base64,${font(w)}) format("woff2")}`;

// What a link to the game shows on social media.
const card = {
  title: 'Orizumi', description: 'Fold the sheet to match the shape.', type: 'website', url: SITE,
  image: SITE + 'preview.png', 'image:width': '1200', 'image:height': '630', 'image:alt': 'A folded paper shape on a warm white ground',
};
const parts = {
  '<!--META-->': Object.entries(card).map(([k, v]) => `<meta property="og:${k}" content="${v}">`).join('\n') + '\n<meta name="twitter:card" content="summary_large_image">',
  '/*FONTS*/': `\n${face(400)}\n${face(600)}\n`,
  '/*ENGINE*/': read('src/engine.js'), '/*CODEC*/': read('src/codec.js'), '/*SOUND*/': read('src/sound.js'), '/*PUZZLES*/': '\n' + read('src/puzzles.js'),
  '<!DOCTYPE html>': `<!DOCTYPE html>\n<!-- Built by build.mjs from src/. Edit the files there, not this one. -->\n<!-- The embedded font, Klee One:\n${read('assets/fonts/OFL-KleeOne.txt').replace(/-{2,}/g, '').trim()}\n-->`,
};
let page = read('src/page.html');
for (const [mark, text] of Object.entries(parts)) {
  if (page.split(mark).length !== 2) throw Error(`${mark} should be in src/page.html exactly once`);
  page = page.replace(mark, () => text);
}
const out = new URL('index.html', import.meta.url);
if (process.argv.includes('--check')) {
  const same = fs.existsSync(out) && read('index.html') === page;
  console.log(same ? 'index.html is up to date' : 'index.html is out of date: run node build.mjs');
  process.exitCode = same ? 0 : 1;
} else { fs.writeFileSync(out, page); console.log('index.html', fs.statSync(out).size, 'bytes'); }
