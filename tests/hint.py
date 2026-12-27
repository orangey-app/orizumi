# Asks for hints from good and bad positions, follows them, and checks that they always lead to the fewest folds.
import os,pathlib,random
ROOT=pathlib.Path(__file__).resolve().parent.parent;OUT=ROOT/'tests'/'shots';OUT.mkdir(exist_ok=True)
BROWSER={'executable_path':os.environ['CHROME']} if os.environ.get('CHROME') else {}   # else Playwright's own Chromium
from playwright.sync_api import sync_playwright as P
random.seed(5);errs=[];INIT='localStorage.length||0'
with P() as p:
    b=p.chromium.launch(**BROWSER)
    pg=b.new_page(viewport={'width':1200,'height':860},reduced_motion='reduce');pg.on('pageerror',lambda e:errs.append(str(e)));pg.goto((ROOT/'index.html').as_uri());pg.wait_for_timeout(900)
    S=lambda:pg.evaluate("()=>JSON.parse(localStorage.getItem('fold-to-match'))");T=lambda q:pg.inner_text(q)
    def dot(q):pg.locator(f'.dot[data-i="{q[1]*5+q[0]}"]').focus();pg.keyboard.press('Enter')
    def fold(q,r,other=False):
        dot(q);dot(r)
        if other:
            if not pg.is_visible('#flip'):return False
            pg.click('#flip')
        if pg.is_disabled('#fold'):pg.keyboard.press('Escape');return False
        pg.click('#fold');pg.wait_for_timeout(60);return True
    def ask():
        pg.keyboard.press('Escape');pg.click('#openmenu');assert pg.is_enabled('#hint');pg.click('#hint');assert not pg.evaluate("document.getElementById('menu').open")
        pg.wait_for_function("!document.getElementById('sr').textContent.startsWith('Looking')",timeout=60000);return T('#sr')
    def line(t):n=[int(c) for c in t if c.isdigit()];return(n[0]-1,n[1]-1),(n[2]-1,n[3]-1)
    legal="([mv,q,r])=>{let S=Fold.SQUARE;for(const[l,s]of mv)S=Fold.fold(S,l,s).shape;return[1,-1].map(s=>Fold.fold(S,Fold.lineOf(q,r),s).ok)}"
    left="([mv,k,s])=>{const S=mv.reduce((S,[l,z])=>Fold.fold(S,l,z).shape,Fold.SQUARE);const T=Code.shapeOf(Code.turn(Code.read(PUZZLES[s.lv].split(' ')[s.id]),s.sy));return k<1?Fold.key(S)===Fold.key(T):!!Code.finish(S,T,k)}"
    solved=undone=0;slow=0
    for lv in'bcdef'*3:
        pg.click('#l'+lv);par=int(T('#cnt').split()[2]);wrong=random.randrange(3);guard=0
        while 'Matched' not in T('#sr'):
            guard+=1;assert guard<40;mv=S()['mv'] or []
            if wrong and len(mv)<par-1 and random.random()<.6:      # wander off
                q,r=random.sample([(x,y) for x in range(5) for y in range(5)],2)
                if fold(q,r):wrong-=1
                continue
            t0=pg.evaluate('performance.now()');t=ask();slow=max(slow,pg.evaluate('performance.now()')-t0)
            if 'Undo' in t:
                n=int(T('#msg').split()[1]);undone+=1;assert not pg.evaluate(left,[mv,par-len(mv),S()]);
                for _ in range(n):pg.click('#undo')
                t=T('#sr');mv=S()['mv']
            assert t.startswith('Fold along') and T('#msg')=='Fold along the dotted line.',t
            q,r=line(t);ok=pg.evaluate(legal,[mv,q,r]);s=S()
            keep=[pg.evaluate("([mv,q,r,s])=>[...mv,[Fold.lineOf(q,r),s]]",[mv,q,r,z]) for z in(1,-1)]
            good=[o and pg.evaluate(left,[m,par-len(m),s]) for o,m in zip(ok,keep)];assert any(good),(t,ok,good)
            assert fold(q,r,other=ok[0] and not good[0] and ok[1])
        assert T('#cnt').startswith(f'{par} of {par}'),T('#cnt');e=S()['log'][-1];assert e[3]==par and e[4]==1,e;solved+=1
    print('hints led to the fewest folds in',solved,'puzzles, asked to undo first',undone,'times, slowest answer',round(slow),'ms')
    pg.click('#openmenu');assert pg.is_disabled('#hint');pg.click('#openlog');assert 'with a hint' in T('#log')
    # solving it again without a hint clears the mark
    pg.click('#log button >> nth=0');s=S();sol=pg.evaluate("s=>Code.turn(Code.read(PUZZLES[s.lv].split(' ')[s.id]),s.sy)",s)
    for l,z in sol:
        g=[(x,y) for x in range(5) for y in range(5) if l[0]*x+l[1]*y==l[2]];mv=S()['mv'] or [];ok=pg.evaluate(legal,[mv,g[0],g[-1]]);assert fold(g[0],g[-1],other=ok[0] and z==-1)
    assert 'Matched' in T('#sr');e=[x for x in S()['log'] if x[:3]==[s['lv'],s['id'],s['sy']]][0];assert len(e)==4,e
    # H on the keyboard, the line on the paper, and none left on the next puzzle
    pg.click('#lf');pg.wait_for_timeout(1300);dot((2,2));pg.keyboard.press('h');pg.wait_for_timeout(300);assert T('#sr').startswith('Fold along');pg.wait_for_timeout(300);pg.screenshot(path=OUT/'hint.png');pg.click('#le');assert 'dotted' not in T('#msg')
    # a hint along an edge of the target has to show on top of its outline
    pg.click('#openmenu');pg.click('#ask');pg.fill('#code','PYUNJF');pg.keyboard.press('Enter');pg.wait_for_timeout(1300)
    for _ in range(2):
        q,r=line(ask());mv=S()['mv'] or [];want=pg.evaluate("n=>Code.read('PYUNJF')[n][1]",len(mv));ok=pg.evaluate(legal,[mv,q,r]);assert fold(q,r,other=ok[0] and want==-1)
    look="()=>{const c=document.getElementById('art'),k=c.width/4.9,y=Math.round(1.45*k),d=c.getContext('2d').getImageData(Math.round(.6*k),y,Math.round(3.6*k),1).data;let n=0,on=false;for(let i=0;i<d.length;i+=4){const w=d[i+3]>200&&d[i]>200&&d[i+2]>180;if(w&&!on)n++;on=w}return n}"
    was=pg.evaluate(look);t=ask();pg.wait_for_timeout(300);now=pg.evaluate(look);assert line(t)==((0,1),(4,1)),t;assert now>was+10,(was,now);pg.screenshot(path=OUT/'hint_edge.png')
    # a shape of the player's own
    pg.click('#openmenu');pg.click('#ask');pg.fill('#code','ZHWWK');pg.keyboard.press('Enter');pg.wait_for_timeout(300);assert ask().startswith('Fold along')
    print('mark cleared by a clean solve, H key, own shape: ok');print('errors',errs);assert not errs
