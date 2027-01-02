import subprocess,time,shutil,io,sys
from playwright.sync_api import sync_playwright
from PIL import Image,ImageDraw
import random
D='/tmp/door-sign-run'; shutil.rmtree(D,ignore_errors=True)
srv=subprocess.Popen(['/tmp/door-sign-host','serve',D,'8099'],stdout=subprocess.PIPE,text=True); code=srv.stdout.readline().strip(); U='http://127.0.0.1:8099'
# a photo with real shading
im=Image.new('RGB',(900,1200)); px=im.load()
for y in range(1200):
    for x in range(900): px[x,y]=(int(255*x/900),int(255*y/1200),150)
d=ImageDraw.Draw(im); d.ellipse((200,350,700,850),fill=(250,240,220)); d.ellipse((320,500,380,560),fill=(20,20,20)); d.ellipse((520,500,580,560),fill=(20,20,20)); d.arc((320,560,580,740),20,160,fill=(20,20,20),width=18); im.save('/tmp/photo.jpg')
ok=0
def check(c,t):
    global ok
    print(('ok   ' if c else 'FAIL ')+t); ok+=bool(c)
def door(): time.sleep(.3); return Image.open(D+'/door.pbm').convert('L')
def same(p): # the page's preview and what reached the door
    a=p.evaluate("()=>{let s='';for(const v of bits)s+=String.fromCharCode(v);return btoa(s)}"); import base64
    raw=open(D+'/door.pbm','rb').read()[-48000:]; return base64.b64decode(a)==raw
with sync_playwright() as pw:
    b=pw.chromium.launch(); ctx=b.new_context(**pw.devices['Pixel 7']); p=ctx.new_page(); errs=[]; p.on('pageerror',lambda e:errs.append(str(e))); p.on('console',lambda m:errs.append(m.text) if m.type=='error' and '401' not in m.text and '403' not in m.text and '409' not in m.text else None)
    p.goto(U+'/'); p.wait_for_selector('#cForm'); check(p.inner_text('#cTitle')=='Type the code','asks for the code'); p.fill('#cIn','zzzzzz'); p.click('#cForm .go'); p.wait_for_function("cErr.textContent!=''"); check('isn' in p.inner_text('#cErr'),'refuses a wrong code'); p.fill('#cIn',code.lower()); p.click('#cForm .go'); p.wait_for_selector('.tile'); check(p.locator('.tile').count()==4,'lets the right code in')
    p.goto(U+'/?k='+code); p.wait_for_selector('.tile'); check(p.url==U+'/','scanning opens it, and the code leaves the address'); p.wait_for_function('pics.size===4'); p.wait_for_timeout(300); p.screenshot(path='/tmp/p1.png',full_page=True)
    def idle(): p.wait_for_function('state&&!state.busy',timeout=15000)
    p.locator('.tile').nth(2).click(); p.click('#show'); p.wait_for_function('state.current===3'); idle(); check(same(p),'a saved sign reaches the door')
    p.click('[data-tab=status]'); p.click('text=Do not disturb'); p.fill('#stName','Sam'); p.fill('#stNote','Back at 5:30'); p.wait_for_timeout(200); p.screenshot(path='/tmp/p2.png',full_page=True); p.click('#show'); p.wait_for_function('state.signs.length===5'); idle(); check(same(p) and p.evaluate('state.signs[4].name')=='Do not disturb','a status reaches the door'); door().save('/tmp/d1.png')
    p.click('[data-tab=words]'); p.fill('#wText','Gone to get snacks.\nWant anything? Text me!'); p.click('#fonts >> text=Book'); p.click('#align >> text=Left'); p.check('#swap'); p.wait_for_timeout(200); p.screenshot(path='/tmp/p3.png',full_page=True); p.click('#show'); p.wait_for_function('state.signs.length===6'); idle(); check(same(p),'a message reaches the door'); door().save('/tmp/d2.png'); p.uncheck('#swap')
    p.click('[data-tab=photo]'); check(p.is_disabled('#show'),"can't send before choosing a photo"); p.set_input_files('#file','/tmp/photo.jpg'); p.wait_for_selector('#zoom'); p.evaluate("zoom.value=130;zoom.oninput()"); bx=p.locator('#screen').bounding_box(); y0=p.evaluate('photo.y'); p.mouse.move(bx['x']+100,bx['y']+50); p.mouse.down(); p.mouse.move(bx['x']+100,bx['y']+90,steps=4); p.mouse.up(); check(p.evaluate('photo.y')>y0+50,'dragging moves the photo'); p.wait_for_timeout(200); p.screenshot(path='/tmp/p4.png',full_page=True); p.click('#show'); p.wait_for_function('state.signs.length===7'); idle(); check(same(p),'a photo reaches the door'); door().save('/tmp/d3.png')
    p.click('[data-tab=draw]'); p.evaluate('scrollTo(0,0)'); bx=p.locator('#screen').bounding_box()
    def line(*pts):
        p.mouse.move(bx['x']+pts[0][0]*bx['width'],bx['y']+pts[0][1]*bx['height']); p.mouse.down()
        for a in pts[1:]: p.mouse.move(bx['x']+a[0]*bx['width'],bx['y']+a[1]*bx['height'],steps=6)
        p.mouse.up()
    line((.2,.8),(.2,.4),(.35,.2),(.5,.4),(.5,.8),(.2,.8)); line((.6,.3),(.9,.3)); n=p.evaluate('bits.reduce((a,v)=>a+(v?1:0),0)'); line((.6,.6),(.9,.6)); p.wait_for_timeout(100); m=p.evaluate('bits.reduce((a,v)=>a+(v?1:0),0)'); p.click('#undo'); p.wait_for_timeout(100); check(m>n and p.evaluate('bits.reduce((a,v)=>a+(v?1:0),0)')==n,'drawing and undo'); p.screenshot(path='/tmp/p5.png',full_page=True); p.click('#keep'); p.wait_for_function('state.signs.length===8'); check(p.evaluate('state.current')==7,'save for later leaves the door alone')
    p.click('[data-tab=saved]'); p.wait_for_function('pics.size===8'); p.fill('#rename','My house <b>"1"'); p.click('#doRename'); p.wait_for_function("state.signs[7].name.startsWith('My house')"); check(p.evaluate('state.signs[7].name')=='My house <b>"1"' and p.locator('.tile b').count()==0,'rename, with odd characters'); p.click('#earlier'); p.wait_for_function("state.signs[6].id===8"); check(True,'move earlier'); p.click('#del'); check(p.evaluate('state.signs.length')==8,'delete asks twice'); p.click('#del'); p.wait_for_function('state.signs.length===7'); check(True,'delete'); p.wait_for_timeout(300); p.screenshot(path='/tmp/p6.png',full_page=True)
    p.locator('.tile').nth(0).click(); p.click('#drawOn'); check(p.evaluate('view.tab')=='draw' and p.evaluate('bits.reduce((a,v)=>a+(v?1:0),0)')>1000,'draw on a saved sign')
    p.click('#gear'); p.click('#scan'); p.wait_for_selector('#nets2 button'); check(p.locator('#nets2 button').nth(1).inner_text()=='Cafe "5"','finds Wi-Fi'); p.fill('#ssid','Nope'); p.fill('#wpass','12345678'); p.click('#join'); p.wait_for_function("wifiErr.textContent.includes('connect.')",timeout=15000); check(True,'says when Wi-Fi fails'); p.screenshot(path='/tmp/p7.png',full_page=True)
    p.click('#nets2 >> text=Home Wi-Fi'); p.click('#join'); p.wait_for_function("wifiErr.textContent.includes('Connected')",timeout=15000); check(True,'says when Wi-Fi works')
    p.fill('#pin','2468'); p.click('#savePin'); p.wait_for_function("pinErr.textContent=='PIN saved.'"); p.wait_for_timeout(5500); check(p.is_hidden('#cover'),'whoever sets the PIN stays in')
    q=b.new_context(**pw.devices['iPhone 13']).new_page(); q.goto(U+'/?k='+code); q.wait_for_function("cTitle.textContent=='Enter your PIN'"); q.screenshot(path='/tmp/p8.png'); q.fill('#cIn','1111'); q.click('#cForm .go'); q.wait_for_function("cErr.textContent!=''"); q.fill('#cIn','2468'); q.click('#cForm .go'); q.wait_for_selector('.tile'); check(True,'another phone needs the PIN')
    for w in (320,390): q.set_viewport_size({'width':w,'height':700}); 
    q.set_viewport_size({'width':320,'height':700}); over=[]
    for t in ('saved','status','words','photo','draw'): q.click(f'[data-tab={t}]'); over.append(q.evaluate('document.documentElement.scrollWidth'))
    q.click('#gear'); over.append(q.evaluate('document.documentElement.scrollWidth')); check(max(over)<=320,f'fits a small phone {over}')
    p.click('#done'); p.wait_for_function("cTitle.textContent=='All done'"); check(True,'done'); srv.kill(); q.wait_for_function("cTitle.textContent.includes('asleep')",timeout=40000); check(True,'says when the sign is asleep')
    print('page errors:',[e for e in errs if 'ERR_CONNECTION' not in e]); b.close()
print(ok,'passed')
