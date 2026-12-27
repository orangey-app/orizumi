# Plays with the keyboard alone, and checks plain paper, Bolder and the page's accessibility (axe-core, if AXE names its file).
import os,pathlib
ROOT=pathlib.Path(__file__).resolve().parent.parent;OUT=ROOT/'tests'/'shots';OUT.mkdir(exist_ok=True)
BROWSER={'executable_path':os.environ['CHROME']} if os.environ.get('CHROME') else {}   # else Playwright's own Chromium
from playwright.sync_api import sync_playwright as P
URL=(ROOT/'index.html').as_uri();errs=[]
with P() as p:
    b=p.chromium.launch(**BROWSER)
    def new(w=1200,h=860,**k):
        c=b.new_context(viewport={'width':w,'height':h},**k);pg=c.new_page();pg.on('pageerror',lambda e:errs.append(str(e)));pg.goto(URL);pg.wait_for_timeout(1200);return pg
    for w in(1200,375):
        pg=new(w);key=pg.keyboard.press
        F=lambda:pg.evaluate("(e=>e.closest('.dot')?'dot '+e.closest('.dot').dataset.i:e.id||e.tagName)(document.activeElement)")
        S=lambda:pg.evaluate("()=>JSON.parse(localStorage.getItem('fold-to-match'))")
        def tab(to,back=False,n=40):
            for _ in range(n):
                if F().startswith(to):return
                key('Shift+Tab' if back else 'Tab')
            raise AssertionError(('cannot reach',to,F()))
        def go(q):
            i=int(F()[4:]);x,y=i%5,i//5
            for _ in range(abs(q[0]-x)):key('ArrowRight' if q[0]>x else 'ArrowLeft')
            for _ in range(abs(q[1]-y)):key('ArrowDown' if q[1]>y else 'ArrowUp')
            assert F()==f'dot {q[1]*5+q[0]}',(F(),q)
        flips=0;solved=0
        for lv in'bcdef'*(4 if w>999 else 1):
            if w>999:pg.focus('#l'+lv);key('Enter')
            else:
                pg.focus('#openmenu');key('Enter');pg.wait_for_timeout(100);pg.focus('#l'+lv);key('Enter');pg.wait_for_timeout(100)
                if pg.evaluate("document.getElementById('menu').open"):key('Escape')
            pg.wait_for_timeout(120)
            sol=pg.evaluate("s=>Code.turn(Code.read(PUZZLES[s.lv].split(' ')[s.id]),s.sy)",S());tab('dot')
            for i,(l,side) in enumerate(sol):
                q=[(x,y) for x in range(5) for y in range(5) if l[0]*x+l[1]*y==l[2]]
                go(q[0]);key('Enter');go(q[-1]);key('Enter');assert F()=='fold',F()
                probe="([mv,l])=>{let S=Fold.SQUARE;for(const[m,k]of mv)S=Fold.fold(S,m,k).shape;return[1,-1].map(k=>Fold.fold(S,l,k).ok)}"
                ok=pg.evaluate(probe,[S()['mv'] or [],l]);assert pg.is_visible('#flip')==all(ok)
                if all(ok) and side==-1:
                    said=pg.inner_text('#sr')
                    if flips%2:key('s')
                    else:tab('flip',True);key('Enter');tab('fold')
                    assert pg.inner_text('#sr')!=said and 'part will fold' in said;flips+=1
                key('Enter');pg.wait_for_timeout(760);assert S()['mv'][-1]==[l,side],(S()['mv'],l,side)
                assert F()==('fold' if i==len(sol)-1 else f'dot {q[-1][1]*5+q[-1][0]}'),F()
            assert 'Matched' in pg.inner_text('#sr');solved+=1
        key('Enter');pg.wait_for_timeout(300);assert F().startswith('dot'),F()       # Next shape leads back to the board
        key('Enter');key('ArrowRight');key('ArrowDown');key('Escape');assert F().startswith('dot')
        tab('undo') if pg.is_enabled('#undo') else None
        print(w,'keyboard only: solved',solved,'puzzles, switched sides',flips,'times')
    pg=new();pg.click('#ld');pg.wait_for_timeout(1500);assert not pg.is_checked('#plain')
    pg.click('#openmenu');assert not pg.is_visible('#plain');pg.click('#settings');pg.check('#plain');pg.click('#closemenu');pg.reload();pg.wait_for_timeout(1200);assert pg.evaluate("document.getElementById('plain').checked");pg.screenshot(path=OUT/'plain.png')
    n=pg.evaluate("()=>{const c=document.getElementById('art'),d=c.getContext('2d').getImageData(0,0,c.width,c.height).data,s={};for(let i=0;i<d.length;i+=4)if(d[i+3]>250){const k=[d[i],d[i+1],d[i+2]].join();s[k]=(s[k]||0)+1}return Object.values(s).filter(v=>v>900).length}")
    pg=new(contrast='more');assert pg.is_checked('#plain');pg=new(forced_colors='active');assert pg.is_checked('#plain')
    print('plain paper: remembered, large flat colours',n,'| on by itself with high contrast')
    # Bolder: larger text, nothing cut off or overlapping, remembered, on by itself with high contrast
    for w in(320,375,720,1024,1200):
        pg=new(w);size=lambda:float(pg.evaluate("parseFloat(getComputedStyle(document.getElementById('fold')).fontSize)"));was=size()
        pg.evaluate("document.getElementById('bolder').click()");assert size()>was*1.15
        for q in((0,0),(4,4)):pg.locator(f'.dot[data-i="{q[1]*5+q[0]}"]').focus();pg.keyboard.press('Enter')
        pg.wait_for_timeout(500);assert pg.is_visible('#flip')
        bad=pg.evaluate("()=>{const B=['undo','redo','flip','fold','share','openmenu','cnt','lb','lc','ld','le','lf'].map(i=>document.getElementById(i)).filter(e=>e.offsetParent).map(e=>[e.id,e.getBoundingClientRect(),e.scrollWidth-e.clientWidth]),o=[];for(const[a,p,x]of B){if(x>1||p.left<0||p.right>innerWidth+.5)o.push(a);for(const[b,q]of B)if(a<b&&p.left<q.right-1&&q.left<p.right-1&&p.top<q.bottom-1&&q.top<p.bottom-1)o.push(a+'/'+b)}return o}")
        assert not bad and pg.evaluate('document.documentElement.scrollWidth')<=w,(w,bad);pg.screenshot(path=OUT/f'bolder_{w}.png')
        pg.reload();pg.wait_for_timeout(700);assert pg.is_checked('#bolder') and size()>was*1.15
    pg=new(contrast='more');assert pg.is_checked('#bolder')
    print('bolder: fits at 320, 375, 720, 1024 and 1200 px, remembered | on by itself with high contrast')
    if os.environ.get('AXE'):
        for k in({},{'color_scheme':'dark'},{'w':375},{'contrast':'more'},{'contrast':'more','color_scheme':'dark'}):
            pg=new(**k);pg.focus('.dot');pg.evaluate(open(os.environ['AXE']).read())
            for q in((0,0),(4,4)):
                pg.locator(f'.dot[data-i="{q[1]*5+q[0]}"]').focus();pg.keyboard.press('Enter')
            pg.wait_for_timeout(700)   # let the buttons finish fading in
            print('axe',k,pg.evaluate("axe.run().then(r=>r.violations.map(v=>[v.id,v.nodes.map(n=>n.target[0])]))"))
    print('errors',errs);assert not errs
