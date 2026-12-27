# Plays the built game at three sizes: every level, undo, history, names, own shapes, old saves.
# pip install playwright pillow; playwright install chromium; python tests/play.py
import os,pathlib
ROOT=pathlib.Path(__file__).resolve().parent.parent;OUT=ROOT/'tests'/'shots';OUT.mkdir(exist_ok=True)
BROWSER={'executable_path':os.environ['CHROME']} if os.environ.get('CHROME') else {}   # else Playwright's own Chromium
from playwright.sync_api import sync_playwright as P
import json,glob,math
from PIL import Image

with P() as p:
    b=p.chromium.launch(**BROWSER);errs=[]
    for name,w,h,dk in[('wide',1200,860,0),('pane',720,860,1),('phone',375,800,0)]:
        c=b.new_context(permissions=['clipboard-read','clipboard-write'],viewport={'width':w,'height':h},color_scheme='dark' if dk else 'light');pg=c.new_page();pg.on('pageerror',lambda e:errs.append(str(e)))
        pg.goto((ROOT/'index.html').as_uri());pg.wait_for_timeout(900)
        ck=pg.click
        def click(sel,**k):
            if any(sel.startswith(x) for x in(*(('#lb','#lc','#ld','#le','#lf') if w<660 else ()),'#next','#sol','#reset','#make','#ask','#name','#openlog')) and pg.is_visible('#openmenu') and not pg.evaluate("document.getElementById('menu').open"):ck('#openmenu');pg.wait_for_timeout(500)
            ck(sel,**k)
        pg.click=click
        LV=lambda s:pg.evaluate('s=>LEVELS[s.lv]?LEVELS[s.lv][s.id].toLowerCase():s.lv',s)
        S=lambda:pg.evaluate("()=>JSON.parse(localStorage.getItem('fold-to-match'))");T=lambda i:pg.inner_text(i)
        def xy(x,y):
            r=pg.locator('#bd').bounding_box();return r['x']+(x+.45)/4.9*r['width'],r['y']+(y+.45)/4.9*r['height']
        def sol():
            s=S();return pg.evaluate("s=>{const t=s.lv==='x'?s.own[s.id].best:PUZZLES[s.lv].split(' ')[s.id];return Code.turn(Code.read(t),s.sy)}",s)
        def choose(l,k):
            pg.locator('#bd').scroll_into_view_if_needed();q=[(x,y) for x in range(5) for y in range(5) if l[0]*x+l[1]*y==l[2]]
            for z in(q[0],q[-1]):pg.mouse.click(*xy(*z))
            o=max(((x/20,y/20) for x in range(1,80) for y in range(1,80) if math.hypot(x/20-round(x/20),y/20-round(y/20))>.37),key=lambda v:k*(l[0]*v[0]+l[1]*v[1]-l[2]));pg.mouse.click(*xy(*o))
        def solve(shot=None,upto=9):
            for i,(l,k) in enumerate(sol()[:upto]):
                choose(l,k)
                if shot and i==shot[0]:pg.wait_for_timeout(700);pg.screenshot(path=OUT/(shot[1]),full_page=True)
                pg.click('#fold');pg.wait_for_timeout(760)
        assert LV(S())=='b' and T('#msg')=='Pick two points.'
        for lv in'bcdef':
            pg.click('#l'+lv);solve((1,f'{name}_{lv}.png') if lv in'cde' else None);assert 'fewest possible' in T('#sr'),T('#sr');assert T('#fold')=='Next shape'
        pg.mouse.move(5,5);pg.wait_for_timeout(1600);pg.screenshot(path=OUT/(name+'_won.png'),full_page=True)
        # undo twice, redo twice: solved again, redo then empty
        for _ in(1,2):pg.click('#undo')
        x=T('#cnt');pg.reload();pg.wait_for_timeout(760);assert T('#cnt')==x
        for _ in(1,2):pg.click('#redo');pg.wait_for_timeout(760)
        assert 'fewest possible' in T('#sr') and pg.is_disabled('#redo')
        # keyboard, and a new fold clears redo
        pg.keyboard.press('Control+z');assert T('#cnt')=='4 of 5 folds';pg.keyboard.press('Control+y');pg.wait_for_timeout(760);assert T('#cnt')=='5 of 5 folds';pg.keyboard.press('Control+z')
        l,k=sol()[-1];choose(l,k);pg.click('#fold');pg.wait_for_timeout(760);assert pg.is_disabled('#redo')
        pg.click('#fold');assert T('#cnt')=='0 of 5 folds' and len(S()['log'])==5
        # solution is listed as unsolved, then replay it from history
        pg.click('#lb');pg.click('#sol');pg.wait_for_timeout(7000);assert 'solution' in T('#sr'),T('#sr');old=S();assert old['log'][-1][3]==0
        pg.click('#lb');pg.click('#openlog');pg.wait_for_timeout(1700);pg.screenshot(path=OUT/(name+'_hist.png'));assert 'Unsolved' in T('#log')
        pg.click('#log button:has-text("Unsolved")');n=S();assert [n['lv'],n['id'],n['sy']]==old['log'][-1][:3] and not pg.evaluate("document.getElementById('logs').open")
        solve();assert 'fewest possible' in T('#sr');assert S()['log'][5][3]==3 and len(S()['log'])==6
        pg.click('#le');pg.wait_for_timeout(900);solve(upto=3);pg.wait_for_timeout(600);pg.mouse.move(5,5);pg.locator('.board').screenshot(path=OUT/(name+'_met.png'));print(name,'all checks passed; page width',pg.evaluate('document.documentElement.scrollWidth'),'of',w)
        # names: letters only after solving, copy, open again in the same orientation
        pg.click('#lf');nm=T('#name');s0=S();assert nm[0]=='Z' and len(nm)==11 and T('#letters')==''
        pg.click('#name');assert pg.evaluate('navigator.clipboard.readText()')==nm
        def openc(v):pg.click('#ask');pg.fill('#code',v);pg.keyboard.press('Enter')
        ck('#openmenu');pg.wait_for_timeout(1600);pg.screenshot(path=OUT/(name+'_menu.png'))
        if w>=660:ck('#closemenu')
        pg.click('#lc');openc(nm.lower());s1=S();assert [s1['lv'],T('#name')]==['f',nm] and pg.evaluate("([a,b])=>{const g=s=>Fold.key(Code.shapeOf(Code.turn(Code.read(PUZZLES.f.split(' ')[s.id]),s.sy)));return g(a)===g(b)}",[s0,s1])
        openc('ZQQQQ');assert T('#ferr')=='No such puzzle' and S()['lv']=='f';pg.click('#ask')
        ck('#closemenu')
        solve();L=T('#letters');assert len(L)==14 and pg.evaluate('t=>Code.parse(t)',L) is not None
        # a hand-written wasteful shape: three folds that can be done in fewer, minimum found in the background
        waste=pg.evaluate('''()=>{for(const a of Fold.LINES)for(const b of Fold.LINES)for(const c of Fold.LINES)for(const s of [1,-1]){const m=[[a,1],[b,s],[c,1]];let S=Fold.SQUARE,ok=1;for(const[l,k]of m){const r=Fold.fold(S,l,k);if(!r.ok){ok=0;break}S=r.shape}if(ok&&Math.random()<.02){const r=Code.shortest(S,2);if(r&&r.length===2)return Code.write(m)}}}''')
        openc(waste);assert S()['lv']=='x' and T('#name')==pg.evaluate('t=>Code.name(t)',waste);pg.wait_for_function("document.getElementById('cnt').textContent==='0 of 2 folds'",timeout=20000);solve();assert 'fewest possible' in T('#sr'),T('#sr')
        # make a shape, copy its name, open it, find it in history
        pg.click('#make');assert T('#cnt')=='0 folds' and T('#name')=='' and pg.is_disabled('#sol')
        for q in(('A','G'),('E','Q'),('B','J')):
            for z in q:pg.mouse.click(*xy((ord(z)-65)%5,(ord(z)-65)//5))
            if not pg.is_disabled('#fold'):pg.click('#fold');pg.wait_for_timeout(760)
            else:pg.keyboard.press('Escape')
        mine=T('#name');assert mine[0]=='Z';pg.mouse.move(5,5);pg.screenshot(path=OUT/(name+'_make.png'),full_page=True);before=T('#cnt');pg.click('#name');assert pg.evaluate('navigator.clipboard.readText()')==mine
        pg.reload();pg.wait_for_timeout(700);assert T('#name')==mine and T('#cnt')==before
        openc(mine);assert T('#name')==mine and not S()['make'];pg.wait_for_timeout(300);pg.screenshot(path=OUT/(name+'_open.png'),full_page=True)
        pg.click('#openlog');assert mine in T('#log') and 'By name' in T('#log');pg.wait_for_timeout(700);pg.screenshot(path=OUT/(name+'_hist2.png'));pg.click('#closelog')
        pg.click('#next');assert LV(S())=='f'
        for k in 'bcdef':
            pg.click('#l'+k)
            for _ in range(12):
                s=S();assert pg.evaluate('s=>LEVELS[s.lv][s.id]',s)==k and pg.evaluate("k=>document.getElementById('l'+k).getAttribute('aria-pressed')",k)=='true';pg.click('#next')
        # every stored puzzle set loads from its first and last entry
        assert pg.evaluate("()=>Object.values(PUZZLES).every(v=>[v.split(' ')[0],v.split(' ').at(-1)].every(t=>Code.read(t)))")
        print(name,'names, own shapes: passed',nm,L,waste,mine)
        # first-version and later saves
        pg.evaluate("localStorage.setItem('fold-to-match',JSON.stringify({lv:'e',id:3,sy:2,mv:[],cr:[],done:false,seen:false,over:true,ink:'sabc',log:[[4,5,1,4],['a',2,0,3],['e',9,1,5]]}))");pg.reload();pg.wait_for_timeout(300)
        assert S()['lv']=='e' ;pg.click('#openlog');assert 'earlier' in T('#log').lower();pg.click('#log li:last-child button >> nth=-1');assert str(S()['lv']) not in 'bcdef';solve();assert 'fewest' in T('#sr');pg.click('#fold');assert LV(S())==LV({'lv':'e','id':3}),(S(),LV({'lv':'e','id':3}));print('  old saves load and replay')
    print('errors',errs)
