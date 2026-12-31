import base64, io, json, re, subprocess, time, threading
from contextlib import contextmanager
from functools import partial
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from pathlib import Path
from urllib.parse import urlsplit,parse_qs
from PIL import Image
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[2]
A='a'*32
B='b'*32
C='c'*32
ASS='''[Script Info]
ScriptType: v4.00+
PlayResX: 640
PlayResY: 360
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Default,Source Han Sans CN Medium,32,&H00FFFFFF,&H0000FFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,18,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
Dialogue: 0,0:00:00.10,0:00:09.00,Default,,0,0,0,,简体测试
'''
SRT='1\n00:00:00,100 --> 00:00:09,000\nEnglish test\n'
PROFILE=dict(opacity=57,size=22,speed=180,protect=True,bold=True,stroke=20)
def leaf(i,title,**kw):return dict(mediaId=i,text=title,danmuPool=i,playTimeState=0,**kw)
class Fixture:
    def __init__(self):
        self.posts=[];self.requests=[];self.profile=PROFILE.copy();self.failed=set();self.slow={};self.ranges=0
        episodes=[leaf(k,'同名' if n<2 else '第三话',animeName='回环') for n,k in enumerate([A,B,C])]
        self.items=[dict(text='分组',nodes=episodes)]+[leaf(x,x) for x in ['none','slow','bad','srt','timeout','broken']]+[leaf('long','<i>长标题</i>'+'字'*90)]
        self.recent=[episodes[0]]
        for item,c in zip(episodes,['#e68452','#4452af','#8ea0ba']):
            dest=io.BytesIO();Image.new('RGB',(48,28),c).save(dest,'JPEG');item['cover']=base64.b64encode(dest.getvalue()).decode()
        self.video=subprocess.check_output(['ffmpeg','-nostdin','-loglevel','error','-f','lavfi','-i','color=c=0x234557:s=640x360:r=15:d=50','-an','-c:v','libx264','-g','15','-movflags','frag_keyframe+empty_moov+default_base_moof','-f','mp4','pipe:1'],timeout=25)

@contextmanager
def serve(root):
    f=Fixture()
    class Handler(SimpleHTTPRequestHandler):
        def log_message(self,*a):pass
        def reply(self,obj,status=200,mime='application/json',headers=None):
            b=obj if isinstance(obj,bytes) else json.dumps(obj).encode()
            self.send_response(status);self.send_header('Content-Type',mime);self.send_header('Content-Length',str(len(b)))
            for k,v in (headers or {}).items():self.send_header(k,v)
            self.end_headers();self.wfile.write(b)
        def do_POST(self):
            if self.path!='/api/updateTime':return self.reply({},404)
            f.posts.append(json.loads(self.rfile.read(int(self.headers['Content-Length']))));self.reply({})
        def do_GET(self):
            try:self.get()
            except ConnectionError:pass
        def get(self):
            u=urlsplit(self.path);p=u.path;q=parse_qs(u.query);i=q.get('id',q.get('mediaId',['']))[0];f.requests.append(self.path)
            if p in f.slow:time.sleep(f.slow[p])
            if p in f.failed or i=='bad':return self.reply({},503)
            if p=='/api/playlist':return self.reply(f.items)
            if p=='/api/recent':return self.reply(f.recent)
            if p.startswith('/media/'):
                if p.endswith('broken'):return self.reply(b'bad',200,'video/x-matroska')
                if p.endswith('slow'):time.sleep(.7)
                b=f.video;h={'Accept-Ranges':'bytes'};r=self.headers.get('Range')
                if r:
                    f.ranges+=1;s,e=r[6:].split('-');lo=int(s or 0);hi=min(len(b)-1,int(e) if e else len(b)-1)
                    if lo>hi:return self.reply({},416)
                    h['Content-Range']=f'bytes {lo}-{hi}/{len(b)}';b=b[lo:hi+1]
                return self.reply(b,206 if r else 200,'video/mp4',h)
            if i=='slow':time.sleep(.8)
            if p=='/api/subtitle':return self.reply({'type':{'slow':'ass','srt':'srt'}.get(i,'')})
            if p.startswith('/sub/'):return self.reply((SRT.replace('English test','简体外挂').encode('gb18030') if 'srt' in p else ASS.encode()),200,'text/plain')
            if p=='/api/danmu/v3/':
                if i=='timeout':time.sleep(6)
                return self.reply({'data':[[.25,0,16777215,'p','池样本']] if i==B else []})
            if p=='/api/danmu/local/':return self.reply({'comment':[] if i=='none' else [[.35,0,16777215,'s','第一条'],[3,1,12345,'s','上'],[6,2,16777215,'s','下']]})
            if p=='/lan2-cache/profile.json':return self.reply(f.profile)
            if p.startswith('/lan2-cache/'):
                if p.endswith('tracks.json'):return self.reply([dict(id=n,title=t,type='srt' if n==3 else 'ass') for n,t in enumerate(['English','简体','繁體','English SRT','坏轨'],0)])
                text={'0.txt':ASS.replace('简体测试','English test'),'2.txt':ASS.replace('简体测试','繁體測試'),'3.txt':SRT,'4.txt':'bad'}.get(p.split('/')[-1],ASS)
                return self.reply(text.encode(),200,'text/plain')
            super().do_GET()
    with ThreadingHTTPServer(('127.0.0.1',0),partial(Handler,directory=str(root))) as http,sync_playwright() as pw:
        t=threading.Thread(target=http.serve_forever,daemon=True);t.start()
        browser=pw.chromium.launch(channel='msedge',headless=True)
        try:
            f.url=f'http://127.0.0.1:{http.server_port}/';f.browser=browser;f.errors=[];f.remote=[]
            def page(w=1280,h=800,mobile=False):
                p=browser.new_page(viewport=dict(width=w,height=h),has_touch=mobile,is_mobile=mobile)
                p.set_default_timeout(8000);p.on('pageerror',lambda e:f.errors.append(str(e)))
                def route(r):
                    if r.request.url.startswith(f.url):return r.continue_()
                    f.remote.append(r.request.url[:80]);r.abort()
                p.route(re.compile(r'^(?!'+re.escape(f.url)+r')https?://'),route);p.goto(f.url);return p
            f.page=page;yield f
            assert not f.remote and not f.errors,(f.remote,f.errors)
        finally:browser.close();http.shutdown();t.join(3)
