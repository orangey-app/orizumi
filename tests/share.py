# Checks sharing: links, the share list, the picture, and that the page asks no other site for anything.
import os,pathlib
ROOT=pathlib.Path(__file__).resolve().parent.parent;OUT=ROOT/'tests'/'shots';OUT.mkdir(exist_ok=True)
BROWSER={'executable_path':os.environ['CHROME']} if os.environ.get('CHROME') else {}   # else Playwright's own Chromium
from playwright.sync_api import sync_playwright as P
import http.server,threading,functools,json,base64,urllib.parse as U
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s,*a):pass
threading.Thread(target=http.server.ThreadingHTTPServer(('127.0.0.1',8124),functools.partial(H,directory=str(ROOT))).serve_forever,daemon=True).start()
B='http://127.0.0.1:8124/';SITE='https://orangey-app.github.io/orizumi/#';errs=[]
STUB='''window.got=[];navigator.canShare=()=>true;navigator.share=async d=>{const f=d.files?.[0];got.push({title:d.title,text:d.text,url:d.url,file:f?.name,type:f?.type,active:navigator.userActivation.isActive,bytes:f?Array.from(new Uint8Array(await f.arrayBuffer())):null});if(window.fail)throw new DOMException('x',window.fail)}'''
NO='Object.defineProperty(navigator,"share",{value:undefined,configurable:true})'
S=lambda pg:pg.evaluate("()=>JSON.parse(localStorage.getItem('fold-to-match'))");T=lambda pg,i:pg.inner_text(i)
def key(pg,s):return pg.evaluate("s=>Fold.key(Code.shapeOf(Code.turn(Code.read(s.lv==='x'?s.id:PUZZLES[s.lv].split(' ')[s.id]),s.sy)))",s)
with P() as p:
    b=p.chromium.launch(**BROWSER)
    def new(w,h,init,phone=False,dark=False):
        c=b.new_context(viewport={'width':w,'height':h},permissions=['clipboard-read','clipboard-write'],has_touch=phone,is_mobile=phone,color_scheme='dark' if dark else 'light',accept_downloads=True);c.add_init_script(init);pg=c.new_page();pg.on('pageerror',lambda e:errs.append(str(e)));return pg
    # computer: the list, links, copy, saved picture
    pg=new(1200,860,STUB);pg.goto(B);pg.wait_for_timeout(1500);pg.click('#ld');pg.wait_for_timeout(1500)
    nm=T(pg,'#name');s0=S(pg);assert not pg.is_visible('#via');pg.click('#share');items=pg.locator('#via>*').all_inner_texts();print('computer list:',items)
    assert items==['Copy link','WhatsApp','Bluesky','Reddit','X','Save picture'] and pg.evaluate('got.length')==0
    for a in pg.locator('#via a').all():
        h=a.get_attribute('href');q=U.parse_qs(U.urlparse(h).query);print('  ',a.inner_text(),h);assert SITE+nm in ' '.join(v[0] for v in q.values()) and 'Can you fold this in 5?' in ' '.join(v[0] for v in q.values()) and a.get_attribute('rel')=='noopener noreferrer'
    pg.wait_for_timeout(300);pg.screenshot(path=OUT/('sh_wide.png'))
    with pg.expect_download() as d:pg.click('#via [data-do=save]')
    d.value.save_as(OUT/'sh_card.png');print('saved picture:',d.value.suggested_filename)
    pg.click('#via [data-do=copy]');assert pg.evaluate('navigator.clipboard.readText()')==SITE+nm and not pg.is_visible('#via') and T(pg,'#msg')=='Link copied'
    # a visitor opens the link: same puzzle, same orientation, tidy address; a reload keeps the folds
    v=new(1200,860,NO);v.goto(B+'#'+nm);v.wait_for_timeout(900);assert T(v,'#name')==nm and key(v,S(v))==key(pg,s0) and '#' not in v.url;print('link opens the same puzzle, address after:',v.url)
    def xy(q,x,y):r=q.locator('#bd').bounding_box();return r['x']+(x+.45)/4.9*r['width'],r['y']+(y+.45)/4.9*r['height']
    v.mouse.click(*xy(v,0,0));v.mouse.click(*xy(v,4,4));v.click('#fold');v.wait_for_timeout(800);n=T(v,'#cnt');assert n.startswith('1 of');v.reload();v.wait_for_timeout(600);assert T(v,'#cnt')==n
    v.goto(B+'#'+nm);v.wait_for_timeout(500);assert T(v,'#cnt')==n;print('reload and reopening the same link keep:',n)
    # a second link in the same tab, lower case, a broken link, folds as letters, a pasted link
    pg.click('#lb');n2=T(pg,'#name');v.evaluate('h=>{location.hash=h}',n2.lower());v.wait_for_timeout(500);assert T(v,'#name')==n2
    for bad in('ZQQQQ','%E0%A4%A','<img src=x>'):
        v.goto(B+'#'+U.quote(bad,safe='%'));v.wait_for_timeout(300);assert T(v,'#name')==n2 and T(v,'#msg')=='No such puzzle',bad
    v.click('#openmenu');v.click('#ask');v.fill('#code',SITE+nm);v.keyboard.press('Enter');assert T(v,'#name')==nm;print('second link, lower case, broken links, pasted link: ok')
    # own shape: share it, open it elsewhere
    pg.click('#openmenu');pg.click('#make');assert not pg.is_visible('#share')
    for q in(((0,0),(1,1)),((1,0),(1,4))):
        for z in q:pg.mouse.click(*xy(pg,*z))
        if not pg.is_disabled('#fold'):pg.click('#fold');pg.wait_for_timeout(760)
        else:pg.keyboard.press('Escape')
    mine=T(pg,'#name');k=pg.evaluate("n=>Fold.key(Code.shapeOf(Code.read(Code.parse(n))))",mine);pg.click('#share');assert 'fold%20this%3F' in pg.locator('#via a').first.get_attribute('href');pg.screenshot(path=OUT/('sh_make.png'))
    v.goto(B+'#'+mine);v.wait_for_timeout(500);assert T(v,'#name')==mine and key(v,S(v))==k;print('own shape',mine,'opens from its link')
    # phone: the system menu with the picture; closing it does nothing more; if it fails, the list appears
    for dark in(False,True):
        ph=new(375,780,STUB,True,dark);ph.goto(B+'#'+nm);ph.wait_for_timeout(1700);ph.tap('#openmenu');ph.wait_for_timeout(700);ph.tap('#share');ph.wait_for_timeout(500)
        g=ph.evaluate('got[0]');open(OUT/'sh_card_phone.png','wb').write(bytes(g.pop('bytes')));assert g['url']==SITE+nm and not ph.is_visible('#via')
        ph.evaluate("window.fail='AbortError'");ph.tap('#share');ph.wait_for_timeout(300);assert not ph.is_visible('#via')
        ph.evaluate("window.fail='NotAllowedError'");ph.tap('#share');ph.wait_for_timeout(300);assert ph.is_visible('#via');ph.wait_for_timeout(300);ph.screenshot(path=OUT/(f"sh_phone{'_dark' if dark else ''}.png"));ph.tap('#via [data-do=copy]');ph.wait_for_timeout(200);assert not ph.evaluate("document.getElementById('menu').open")
    print('phone share:',json.dumps(g))
    f=new(375,780,NO,True);f.goto(B);f.wait_for_timeout(700);f.tap('#openmenu');f.wait_for_timeout(600);f.tap('#share');f.wait_for_timeout(200);print('phone without a share menu:',f.locator('#via>*').all_inner_texts())
    print('errors',errs)
    q=b.new_page();out=[];q.on('request',lambda r:out.append(r.url));q.goto(B);q.wait_for_timeout(1200);out=[u for u in out if not u.startswith((B,'blob:','data:'))];print('requests to other sites',out);assert not out and not errs
