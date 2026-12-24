#!/usr/bin/env python3
"""Loopback-only UI simulator; never connects to the physical device or providers."""
import argparse, json, secrets, subprocess, tempfile, time, hmac, os
from pathlib import Path
from http.server import BaseHTTPRequestHandler, HTTPServer
from http.cookies import SimpleCookie
ROOT=Path(__file__).resolve().parents[1]
SETTINGS=dict(city='Запоріжжя',latitude=47838000,longitude=35139000,territory=0,dayBrightness=80,nightBrightness=10,nightEnabled=True,nightStart=1320,nightEnd=420,rotate=False,reduceMotion=False,weatherCard=True,collegeCard=False,minuteOfSilence=True,rotationSeconds=30,face=0,nightFace=4,rotationSet=0)
REV=1; SESSIONS={}; FAILURES=[]
ASSETS={'college-logo.png':'design/renders/college-logo.png','analog.png':'design/renders/analog-day.png','modular.png':'design/renders/modular-day.png','clock.png':'design/renders/clock-unknown.png','night.png':'design/renders/night-unknown.png','weather-day.png':'design/weather-renders/weather-day.png','alert.png':'design/alert-renders/alert.png','alert-yellow.png':'design/alert-renders/alert-yellow.png','alert-red.png':'design/alert-renders/alert-red.png'}
LIMITS={'latitude':(-90000000,90000000),'longitude':(-180000000,180000000),'territory':(0,4095),'dayBrightness':(0,100),'nightBrightness':(0,100),'nightStart':(0,1439),'nightEnd':(0,1439),'rotationSeconds':(10,300),'face':(0,3),'nightFace':(0,4),'rotationSet':(0,1)}
def unique_object(pairs):
    result={}
    for key,value in pairs:
        if key in result: raise ValueError("duplicate JSON key")
        result[key]=value
    return result
def validate(s):
    if not isinstance(s,dict) or set(s)!=set(SETTINGS): return False
    if type(s['city']) is not str or '\x00' in s['city']: return False
    try:
        if len(s['city'].encode())>64: return False
    except UnicodeError: return False
    if any(type(s[k]) is not int or not lo<=s[k]<=hi for k,(lo,hi) in LIMITS.items()):return False
    if any(type(s[k]) is not bool for k in ('rotate','nightEnabled','reduceMotion','weatherCard','collegeCard','minuteOfSilence')):return False
    keys=('city','latitude','longitude','territory','dayBrightness','nightBrightness','nightEnabled','nightStart','nightEnd','rotate','rotationSeconds','face','nightFace','rotationSet')
    return subprocess.run([VALIDATOR,*[str(int(s[k])) if type(s[k]) is bool else str(s[k]) for k in keys]],check=False,timeout=2).returncode==0
class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def headers_base(self,status,mime,length,cookie=None):
        self.send_response(status);self.send_header('Content-Type',mime);self.send_header('Content-Length',str(length));self.send_header('Cache-Control','no-store');self.send_header('X-Content-Type-Options','nosniff');self.send_header('Referrer-Policy','no-referrer');self.send_header('X-Frame-Options','DENY');self.send_header('Content-Security-Policy',"default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; img-src 'self'; connect-src 'self'; form-action 'self'; frame-ancestors 'none'; base-uri 'none'")
        if cookie:self.send_header('Set-Cookie',cookie)
        self.end_headers()
    def reply(self,status,obj,cookie=None):
        data=json.dumps(obj,ensure_ascii=False).encode();self.headers_base(status,'application/json; charset=utf-8',len(data),cookie);self.wfile.write(data)
    def err(self,status,msg): self.reply(status,{'error':msg})
    def sid(self):
        try:
            c=SimpleCookie(self.headers.get('Cookie',''));return c['gd'].value if 'gd' in c else ''
        except Exception:return ''
    def session(self):
        s=SESSIONS.get(self.sid());return s if s and time.monotonic()<s[1] else None
    def state(self,s):return {'settings':SETTINGS,'revision':REV,'csrf':s[0]}
    def host_ok(self):return self.headers.get('Host')==f'127.0.0.1:{self.server.server_port}'
    def do_GET(self):
        if not self.host_ok():return self.err(403,'Недозволений хост')
        if self.path=='/api/settings':
            s=self.session();return self.reply(200,self.state(s)) if s else self.err(401,'Увійдіть')
        if self.path=='/api/status':
            if not self.session():return self.err(401,'Увійдіть')
            return self.reply(200,{'device':'Локальна демонстрація','firmware':'Демонстрація','wifi':False,'clockKnown':False,'alert':{'territory':0,'state':'unknown','fresh':False,'warning':False,'level':'unknown','lastKnown':'unknown','retained':False},'storageRecovered':False})
        if self.path=='/':path=ROOT/'web/index.html';mime='text/html; charset=utf-8'
        elif self.path.startswith('/assets/') and self.path[8:] in ASSETS:path=ROOT/ASSETS[self.path[8:]];mime='image/png'
        else:return self.err(404,'Не знайдено')
        data=path.read_bytes();self.headers_base(200,mime,len(data));self.wfile.write(data)
    def do_POST(self):
        global REV,SETTINGS
        if not self.host_ok() or self.headers.get('Origin')!=f'http://127.0.0.1:{self.server.server_port}':return self.err(403,'Недозволене джерело')
        try:
            length=int(self.headers.get('Content-Length','0'))
            if not 0<length<=4096 or self.headers.get('Content-Type')!='application/json': raise ValueError('invalid request')
            self.connection.settimeout(3)
            raw=self.rfile.read(length)
            if len(raw)!=length: raise ValueError('incomplete body')
            body=json.loads(raw,object_pairs_hook=unique_object)
            if type(body) is not dict: raise ValueError('invalid object')
        except Exception:return self.err(400,'Некоректний запит')
        if self.path=='/api/login':
            now=time.monotonic();FAILURES[:]=[t for t in FAILURES if now-t<60]
            if len(FAILURES)>=5:return self.err(429,'Забагато спроб. Повторіть пізніше.')
            p=body.get('password');ok=type(p) is str and hmac.compare_digest(p.encode('utf-8','surrogatepass'),PASSWORD.encode())
            if not ok:FAILURES.append(now);return self.err(401,'Неправильний пароль')
            SESSIONS.clear();sid=secrets.token_urlsafe(32);s=(secrets.token_urlsafe(32),now+3600);SESSIONS[sid]=s
            return self.reply(200,self.state(s),f'gd={sid}; HttpOnly; SameSite=Strict; Path=/; Max-Age=3600')
        s=self.session()
        if not s:return self.err(401,'Увійдіть')
        if not hmac.compare_digest(self.headers.get('X-CSRF-Token','').encode(),s[0].encode()):return self.err(403,'Недійсний сеанс')
        if self.path=='/api/logout':SESSIONS.pop(self.sid(),None);return self.reply(200,{'ok':True},'gd=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0')
        if self.path!='/api/settings':return self.err(404,'Не знайдено')
        if type(body.get('revision')) is not int or body['revision']!=REV:return self.err(409,'Налаштування змінилися. Оновіть сторінку.')
        new=body.get('settings')
        if not validate(new):return self.err(400,'Перевірте параметри, територію та час нічного режиму.')
        if new!=SETTINGS:SETTINGS=new;REV+=1
        return self.reply(200,self.state(s))
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--port',type=int,default=8765);args=parser.parse_args();PASSWORD=os.environ.get('GEEKDESK_DEMO_PASSWORD') or secrets.token_urlsafe(12)
    with tempfile.TemporaryDirectory() as d:
        VALIDATOR=str(Path(d)/'validate');subprocess.run(['c++','-std=c++11','-Wall','-Wextra','-Werror','-I'+str(ROOT/'include'),str(ROOT/'web/validate.cpp'),'-o',VALIDATOR],check=True)
        server=HTTPServer(('127.0.0.1',args.port),Handler);print(f'http://127.0.0.1:{args.port} | Пароль демо: {PASSWORD}',flush=True);server.serve_forever()
