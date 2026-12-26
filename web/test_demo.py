#!/usr/bin/env python3
"""Host Chromium and HTTP regression tests; requires playwright and chromium."""
import json, os, subprocess, sys, time, urllib.request, urllib.error, http.cookiejar, socket
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1]
with socket.socket() as sock: sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
base=f'http://127.0.0.1:{port}'; password='stage6-test-only'
proc=subprocess.Popen([sys.executable,str(ROOT/'web/demo.py'),'--port',str(port)],env={**os.environ,'GEEKDESK_DEMO_PASSWORD':password},stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
count=0
def check(ok,label):
    global count
    assert ok,label
    count+=1;print('PASS:',label,flush=True)
try:
    assert base in proc.stdout.readline()
    jar=http.cookiejar.CookieJar();opener=urllib.request.build_opener(urllib.request.HTTPCookieProcessor(jar))
    def request(path,body=None,csrf='',origin=base):
        headers={'Origin':origin,'Content-Type':'application/json','X-CSRF-Token':csrf}; req=urllib.request.Request(base+'/api/'+path,data=None if body is None else json.dumps(body).encode(),headers=headers)
        try:
            with opener.open(req,timeout=3) as r:return r.status,json.load(r)
        except urllib.error.HTTPError as e:return e.code,json.load(e)
    page=open('web/index.html',encoding='utf-8').read()
    check('loading="lazy" src="/assets/' not in page and 'finally{loadSamples()}' in page,'Sample images load only after settings')
    check(request('settings')[0]==401,'Unauthenticated read denied')
    check(request('status')[0]==401,'Unauthenticated status denied')
    check(request('settings',{})[0]==401,'Unauthenticated mutation denied')
    check(request('login',{'password':'wrong'})[0]==401,'Wrong password denied')
    check(request('login',{'password':password},origin='http://evil.invalid')[0]==403,'Foreign origin denied')
    status,state=request('login',{'password':password});check(status==200 and 'password' not in state['settings'],'Login and secret-free settings')
    _,device=request('status');check(device['alert']['state']=='unknown' and not device['alert']['fresh'],'Offline alert status remains unknown')
    s=state['settings']; token=state['csrf']; r=state['revision']; check(request('settings',{'settings':s,'revision':r})[0]==403,'Missing CSRF denied')
    check(request('settings',{'settings':{**s,'territory':564},'revision':r},token)[0]==400,'Unverified city UID rejected')
    check(request('settings',{'settings':{**s,'dayBrightness':256},'revision':r},token)[0]==400,'Out of range rejected before narrowing')
    check(request('settings',{'settings':{**s,'city':'a'*65},'revision':r},token)[0]==400,'UTF-8 byte cap')
    check(request('settings',{'settings':s,'revision':r-1},token)[0]==409,'Stale revision denied')
    code,new=request('settings',{'settings':s,'revision':r},token);check(code==200 and new['revision']==r,'No-op does not change revision')
    code,new=request('settings',{'settings':{**s,'dayBrightness':75},'revision':r},token);check(code==200 and new['revision']==r+1,'Validated update')
    for field,value in [('face',4),('nightFace',5),('rotationSet',2),('face',True)]:
        check(request('settings',{'settings':{**new['settings'],field:value},'revision':new['revision']},token)[0]==400,'Invalid face preference rejected: '+field)
    status,prefs=request('settings',{'settings':{**new['settings'],'face':2,'nightFace':3,'rotationSet':1},'revision':new['revision']},token)
    check(status==200 and prefs['settings']['face']==2 and prefs['settings']['nightFace']==3 and prefs['settings']['rotationSet']==1,'Preferences accepted and returned')
    check(request('settings')[1]['settings']==prefs['settings'],'Preferences round trip via demo API')
    check(request('logout',{},token)[0]==200 and request('settings')[0]==401,'Logout invalidates session')
    # Offline DOM smoke only. Direct browser navigation is blocked by environment policy.
    import base64
    html=(ROOT/'web/index.html').read_text()
    for name,rel in {'analog.png':'design/renders/analog-day.png','modular.png':'design/renders/modular-day.png','clock.png':'design/renders/clock-unknown.png','night.png':'design/renders/night-unknown.png','weather-day.png':'design/weather-renders/weather-day.png','alert.png':'design/alert-renders/alert.png','alert-yellow.png':'design/alert-renders/alert-yellow.png','alert-red.png':'design/alert-renders/alert-red.png'}.items():
        html=html.replace('/assets/'+name,'data:image/png;base64,'+base64.b64encode((ROOT/rel).read_bytes()).decode())
    with sync_playwright() as p:
        launch={'args':['--no-sandbox']}
        for candidate in (os.environ.get('CHROMIUM_PATH'),'/usr/bin/chromium','/usr/bin/chromium-browser'):
            if candidate and Path(candidate).is_file():launch['executable_path']=candidate;break
        browser=p.chromium.launch(**launch);page=browser.new_page(viewport={'width':1100,'height':1000},device_scale_factor=1,locale='uk-UA');errors=[];page.on('pageerror',lambda err:errors.append(str(err)))
        page.set_content(html);page.evaluate('(state)=>show(state)',new);check(page.locator('#dayBrightness').input_value()=='75','Offline DOM renders validated HTTP state')
        check(page.locator('#save').is_disabled() and page.locator('#reset').is_disabled(),'No-op actions disabled')
        before=page.evaluate('JSON.stringify(collect())');page.locator('[data-screen=weather]').click();check(page.evaluate('JSON.stringify(collect())')==before and page.locator('#save').is_disabled(),'Face preview does not mutate settings')
        for kind in ['analog','modular']:
            page.locator('[data-screen='+kind+']').click();page.locator('#preview').evaluate('(img)=>img.decode()');check(page.evaluate('JSON.stringify(collect())')==before,'New face preview independent: '+kind)
        page.locator('#face').select_option('2');page.locator('#nightFace').select_option('3');page.locator('#rotate').check();page.locator('#rotationSet').select_option('1');check(page.evaluate('collect().face===2 && collect().nightFace===3 && collect().rotationSet===1') and page.locator('#save').is_enabled(),'Face selectors produce validated settings');page.locator('#reset').click();check(page.evaluate('collect().face===0 && collect().nightFace===4 && collect().rotationSet===0'),'Reset restores all face preferences')
        page.locator('#dayBrightness').fill('60');check(page.locator('#save').is_enabled() and page.locator('#saveShortcut').is_visible(),'Dirty state enables save and shortcut')
        page.locator('#reset').click();check(page.locator('#save').is_disabled() and page.locator('#dayBrightness').input_value()=='75','Reset clears dirty state')
        page.locator('#rotate').check();check(page.locator('#rotationRow').is_visible(),'Rotation interval shown when enabled');page.locator('#reset').click();check(not page.locator('#rotationRow').is_visible(),'Rotation interval hidden when disabled')
        page.locator('#rotate').check();page.locator('#rotationSeconds').fill('5');page.locator('#rotate').uncheck();check(page.locator('#rotationRow').is_visible() and not page.locator('#rotationSeconds').evaluate('(e)=>e.validity.valid'),'Invalid rotation field never hidden');page.locator('#reset').click()
        page.locator('#nightStart').fill('23:30');check(page.evaluate('collect().nightStart')==1410 and page.locator('#nightStart').evaluate('(e)=>e.validity.valid'),'Night start accepts 24-hour text and maps to minutes')
        page.locator('#nightStart').fill('25:99');check(not page.locator('#nightStart').evaluate('(e)=>e.validity.valid'),'Night start rejects an impossible time')
        page.locator('#nightStart').fill('2200');check(not page.locator('#nightStart').evaluate('(e)=>e.validity.valid'),'Night start rejects a time without a colon');page.locator('#reset').click()
        check(page.locator('#nightStart').input_value()=='22:00' and page.locator('#nightEnd').input_value()=='07:00','Night times are shown in 24-hour format regardless of browser locale')
        # Explicit mock of the authenticated status response, not a live device.
        page.evaluate("""()=>{window.fetch=async()=>({ok:true,json:async()=>({device:'Демонстрація',firmware:'Демонстрація',wifi:false,alert:{state:'active',level:'yellow',fresh:true,warning:true}})})}""")
        page.evaluate('refreshStatus()');check(page.locator('#sourceStatus').inner_text()=='Жовтий рівень','Status snapshot shows explicit yellow level')
        page.evaluate("()=>{window.fetch=async()=>{throw new Error('offline')}}");page.evaluate('refreshStatus()');check(page.locator('#sourceStatus').inner_text()=='Тривога · дані неактуальні','Failed refresh retains prior warning')
        page.evaluate("""()=>{window.fetch=async()=>({ok:true,json:async()=>({device:'Демонстрація',firmware:'Демонстрація',wifi:false,alert:{state:'clear',level:'unknown',fresh:true,warning:false}})})}""");page.evaluate('refreshStatus()');check(page.locator('#sourceStatus').inner_text()=='Відбій підтверджено','Fresh explicit clear is allowed')
        page.evaluate("()=>{window.fetch=async()=>{throw new Error('offline')}}");page.evaluate('refreshStatus()');check(page.locator('#sourceStatus').inner_text()=='Стан невідомий','Failed refresh never retains clear')
        page.evaluate("""()=>{window.fetch=async()=>({ok:false,json:async()=>({error:'Налаштування змінилися. Оновіть сторінку.'})})}""");page.locator('#dayBrightness').fill('65');page.locator('#save').click();page.wait_for_function("!document.getElementById('save').disabled");check(page.locator('#dayBrightness').input_value()=='65' and 'змінилися' in page.locator('#status').inner_text(),'Conflict preserves draft and reports failure');page.locator('#reset').click()
        page.evaluate("""()=>{window.fetch=async(path,opts)=>({ok:true,json:async()=>path.endsWith('/settings')?{settings:JSON.parse(opts.body).settings,revision:3,csrf:'mock'}:{device:'Локальна демонстрація',firmware:'Демонстрація',wifi:false,alert:{state:'unknown',level:'unknown',fresh:false,warning:false}}})}""");page.locator('#dayBrightness').fill('70');page.locator('#save').click();page.wait_for_function("document.getElementById('status').textContent==='Налаштування збережено.'");check(page.locator('#save').is_disabled() and page.locator('#revision').text_content()=='3','Successful save updates baseline and revision')
        page.evaluate('(state)=>show(state)',new);page.evaluate('refreshStatus()');
        page.locator('[data-screen=night]').click();page.locator('#nightBrightness').fill('0');check(page.locator('#dim').evaluate('(el)=>Number(el.style.opacity)')==1,'Night preview can dim to zero')
        page.locator('[data-screen=alert]').click();page.locator('#dayBrightness').fill('0');check(abs(page.locator('#dim').evaluate('(el)=>Number(el.style.opacity)')-.65)<.001,'Alert preview preserves brightness floor')
        check(page.locator('#alertPreviewOptions').is_visible(),'Alert preview level control is visible')
        page.locator('#alertPreviewLevel').select_option('yellow');page.locator('#preview').evaluate('(img)=>img.decode()');check('жовтий рівень' in page.locator('#preview').get_attribute('alt'),'Yellow preview has explicit level label')
        page.locator('#alertPreviewLevel').select_option('red');page.locator('#preview').evaluate('(img)=>img.decode()');check('червоний рівень' in page.locator('#preview').get_attribute('alt'),'Red preview has explicit level label')
        check(abs(page.locator('#dim').evaluate('(el)=>Number(el.style.opacity)')-.65)<.001,'All alert preview levels preserve brightness floor')
        check(page.evaluate("alertStatusText({fresh:true,state:'partial',warning:true,level:'unknown'})")== 'Тривога · рівень невідомий · окремі райони / громади','Child scope is not a yellow threat')
        check(page.evaluate("alertStatusText({fresh:true,state:'active',warning:true,level:'yellow'})")== 'Жовтий рівень','Fresh yellow label')
        check(page.evaluate("alertStatusText({fresh:false,state:'unknown',warning:true,level:'red'})")== 'Тривога · дані неактуальні','Stale red not shown as current or clear')
        check(page.evaluate("alertStatusText({fresh:true,state:'partial',warning:true,level:'yellow',retained:true})")== 'Тривога · стан уточнюється','Retained warning not relabeled by child severity')
        page.locator('#reset').click();check(page.locator('#dayBrightness').input_value()=='75','Reset restores saved values')
        check(page.evaluate('collect().reduceMotion')==False and page.locator('#reduceMotion').is_visible(),'Reduce motion switch is visible and off by default');page.locator('#reduceMotion').check();check(page.evaluate('collect().reduceMotion')==True,'Reduce motion switch is serialized');page.locator('#reduceMotion').uncheck()
        check(page.evaluate('collect().weatherCard')==True and page.evaluate('collect().collegeCard')==False and page.evaluate('collect().minuteOfSilence')==True,'Weather and the minute of silence are on, the college card is off by default');page.locator('#weatherCard').uncheck();page.locator('#minuteOfSilence').uncheck();check(page.evaluate('collect().weatherCard')==False and page.evaluate('collect().minuteOfSilence')==False and page.evaluate('collect().collegeCard')==False,'Card switches serialize independently');page.locator('#weatherCard').check();page.locator('#minuteOfSilence').check()
        page.locator('#city').fill('Київ');page.locator('#latitude').fill('50.4501');page.locator('#longitude').fill('30.5234');check(page.evaluate('collect().latitude')==50450100 and page.evaluate('collect().city')=='Київ','Form serializes microdegrees and UTF-8 city');page.locator('#reset').click()
        check(page.locator('.preview-col').evaluate('(e)=>getComputedStyle(e).position')=='static','Long preview reachable at short desktop height')
        page.set_viewport_size({'width':1360,'height':1350});check(page.locator('.preview-col').evaluate('(e)=>getComputedStyle(e).position')=='sticky','Tall desktop retains sticky preview')
        page.set_viewport_size({'width':390,'height':844});check(page.locator('.content').evaluate('(e)=>e.getBoundingClientRect().top')<page.locator('.preview-col').evaluate('(e)=>e.getBoundingClientRect().top'),'Mobile visual order matches document order')
        page.locator('a[href="#faces-preview"]').click();check(page.locator('#faces-preview').evaluate('(e)=>Math.abs(e.getBoundingClientRect().top)<80'),'Mobile Faces anchor reaches preview')
        page.set_viewport_size({'width':1100,'height':1000});
        page.locator('[data-screen=clock]').click();page.locator('#preview').evaluate('(img)=>img.decode()');page.evaluate('window.scrollTo(0,0)');page.locator('#status').evaluate('(el)=>el.textContent=""');page.screenshot(path=str(ROOT/'design/control-desktop.png'),full_page=True)
        page.set_viewport_size({'width':390,'height':844});page.evaluate('window.scrollTo(0,0)');page.screenshot(path=str(ROOT/'design/control-mobile.png'),full_page=True);check(page.evaluate('document.documentElement.scrollWidth<=innerWidth'),'Mobile no horizontal overflow');page.set_viewport_size({'width':320,'height':740});check(page.evaluate('document.documentElement.scrollWidth<=innerWidth'),'320 px no horizontal overflow');page.set_viewport_size({'width':390,'height':844})
        page.emulate_media(color_scheme='dark');page.screenshot(path=str(ROOT/'design/control-dark.png'),full_page=True);page.set_viewport_size({'width':1100,'height':1000});page.evaluate('window.scrollTo(0,0)');page.screenshot(path=str(ROOT/'design/control-desktop-dark.png'),full_page=True);check(not errors,'No JavaScript page errors in offline DOM');browser.close()
    print(f'{count} HTTP/offline DOM checks passed')
finally:
    proc.terminate();proc.wait(timeout=5)
