# Rates every puzzle in src/puzzles.js and sorts it into a level. Needs gcc, node and numpy; about 1 GB of memory.
#   python tools/levels.py           rates them all and says whether LEVELS in src/puzzles.js agrees
#   python tools/levels.py --write   writes the result into src/puzzles.js
#   python tools/levels.py --list    only prints the puzzles, one per line: set, number, folds
#
# The rule: the number of folds, then the most times an edge of the outline was mirrored after it was made, taken
# over the easiest solution. Surprise is how far down a simple best-first ranking the right folds sit, in bits.
import json,os,re,subprocess,sys,tempfile,pathlib
import numpy as np
HERE=pathlib.Path(__file__).resolve().parent;FILE=HERE.parent/'src'/'puzzles.js';text=FILE.read_text(encoding='utf8')
sets={k:v.split() for k,v in re.findall(r'"([b-f])":"([A-Y ]+)"',text.split('const LEVELS')[0])}
now=json.loads(re.search(r'const LEVELS=(\{.*\});',text)[1])
listing=''.join(f'{k} {i} {c}\n' for k in 'bcdef' for i,c in enumerate(sets[k]))
if '--list' in sys.argv:sys.stdout.write(listing);sys.exit()

def level(n,deepest,hidden,surprise):
    if n==2:return 'B'                                                   # a capital: between levels, not dealt
    if n==3:return 'b' if hidden==0 and deepest==1 and surprise<=3 else 'B'     # Easy
    if n==4:return 'c' if deepest==1 and 3<=surprise<=13 else 'C'               # Medium
    if deepest==1:return 'd' if 2<=surprise<=14 else 'D'                        # Hard
    if deepest==2:return 'e' if 4<=surprise<=17 else 'E'                        # Expert
    return 'f' if surprise>=6 else 'F'                                          # Master

with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);(d/'in.txt').write_text(listing)
    subprocess.run(['gcc','-O3','-march=native','-ffast-math','-fno-finite-math-only','-fopenmp','-w',HERE/'score.c','-o',d/'score','-lm'],check=True)
    subprocess.run(['bash','-c','ulimit -s unlimited; exec ./score in.txt out.json'],cwd=d,env={**os.environ,'OMP_STACKSIZE':'64M'},check=True)
    rows=[json.loads(l) for l in open(d/'out.json')]
new={k:['']*len(v) for k,v in sets.items()}
for r in rows:
    s=np.array(r['s'],float);new[r['k']][r['id']]=level(r['n'],int(s[:,4].min()),int(s[:,1].min()),-np.log2((2.0**-s[:,0]).sum()))
new={k:''.join(v) for k,v in new.items()}
every=''.join(new.values());print({n:every.count(k) for k,n in zip('bcdef',('Easy','Medium','Hard','Expert','Master'))},'not dealt',sum(c.isupper() for c in every))
print('puzzles whose level differs from src/puzzles.js:',sum(a!=b for k in new for a,b in zip(new[k],now[k])))
if '--write' in sys.argv:
    FILE.write_text(re.sub(r'const LEVELS=\{.*\};',lambda m:'const LEVELS='+json.dumps(new,separators=(',',':'))+';',text),encoding='utf8',newline='\n');print('written; now run node build.mjs')
