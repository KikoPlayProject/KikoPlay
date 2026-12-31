"""Only synthetic media and the loopback fixture."""
import re

from fixture import ROOT, serve, B


def action(p, key):
    p.locator(f'button[data-do="{key}"]:visible').first.click()


def start(p):
    p.evaluate('setPref("subtitle","off")')
    action(p, 'go')
    p.wait_for_function('player.session.ready && video.readyState>=2 && !video.paused && player.comments.rows.length===3 && !player.comments.checking')
    p.wait_for_timeout(300)


def keyboard(f):
    p=f.page(); ev=p.evaluate; wait=p.wait_for_timeout; until=p.wait_for_function
    start(p)
    p.click('.movie'); until('video.paused'); p.focus('.movie')
    ev('window.jumps=[]; const seek0=player.seek.bind(player); player.seek=t=>{jumps.push(t);seek0(t)};video.currentTime=2')
    until('!video.seeking')
    def down():p.keyboard.down('ArrowRight')
    def up():p.keyboard.up('ArrowRight')
    down();down();assert ev('!jumps.length && video.currentTime===2');up();until('!video.seeking')
    assert ev('jumps.length===1 && video.currentTime===7')
    ev('setPref("hold",false);jumps.length=0');down();down();down();up();until('!video.seeking')
    assert ev('jumps.length===3 && video.currentTime===22')
    ev('setPref("hold",true);setPref("rate",1.25);video.currentTime=1;jumps.length=0;window.seeks=0')
    until('!video.seeking');p.click('.movie');until('!video.paused');wait(150)
    ev('video.addEventListener("seeking",()=>seeks++)')
    for rate in (1.5,2,3):
        ev('r=>setPref("holdRate",r)',rate); t=ev('video.currentTime');down();wait(170);down()
        assert ev('video.playbackRate===1.25')
        wait(310);down();wait(120);down()
        assert ev('video.playbackRate')==rate and ev('video.currentTime')>t and p.is_visible('.boost')
        up();assert ev('video.playbackRate===1.25 && prefs.rate===1.25 && !video.paused')
    for cancel in ('window.dispatchEvent(new Event("blur"))','setPref("hold",false)','video.playbackRate=1.5'):
        down();wait(490);assert ev('video.playbackRate===3');ev(cancel);wait(80);down();up()
        assert ev('!loan && !right && !stage.classList.contains("holding")')
        assert ev('video.playbackRate')==(1.5 if cancel.startswith('video.') else 1.25)
        ev('setPref("hold",true);video.playbackRate=1.25')
    assert ev('!jumps.length && !seeks')
    down();wait(480);ev('player.step(1)');until('id=>player.session.ready && player.session.node.mediaId===id',arg=B)
    down();up();assert ev('!jumps.length && !loan && video.playbackRate===1.25')
    p.close();print('mouse / short +5 / off +15 / on 3 rates zero seeks / blur, switch, external rate, episode PASS',flush=True)


def touch(f):
    p=f.page(390,844,True);ev=p.evaluate;wait=p.wait_for_timeout;until=p.wait_for_function
    start(p);movie=p.locator('.movie');cdp=p.context.new_cdp_session(p)
    movie.tap();wait(380);assert ev('stage.classList.contains("idle") && !video.paused')
    movie.tap();wait(380);assert ev('!stage.classList.contains("idle") && !video.paused')
    movie.tap();movie.tap();until('video.paused');movie.tap();movie.tap();until('!video.paused')
    def send(kind,dx=0):
        points=[] if kind=='End' else [dict(x=x+dx,y=y,id=1)]
        cdp.send('Input.dispatchTouchEvent',dict(type='touch'+kind,touchPoints=points))
    for full in (False,True):
        if full:
            p.set_viewport_size(dict(width=844,height=390));wait(270);action(p,'full');until('document.fullscreenElement===stage')
        wait(380);r=movie.bounding_box();x=r['x']+r['width']/2;y=r['y']+r['height']/2
        send('Start');wait(480);assert ev('video.playbackRate===2 && !video.paused');send('End');assert ev('video.playbackRate===1')
        for delay in (100,480):
            send('Start');wait(delay);send('Move',45);wait(450);send('End');assert ev('video.playbackRate===1 && !video.paused && !loan')
        ev('setPref("hold",false)');send('Start');wait(485);assert ev('video.playbackRate===1');send('End');ev('setPref("hold",true)')
    p.close();print('touch single/double / inline + fullscreen hold, slide before/after, disabled PASS',flush=True)


def comments(f):
    p=f.page(844,390,True);ev=p.evaluate;wait=p.wait_for_timeout;until=p.wait_for_function
    def do(key):action(p,key)
    def at(t):
        ev('t=>{video.pause();video.currentTime=t}',t);until('!video.seeking');wait(90)
    def visible():
        assert ev('''()=>{const b=$('#bullets span');if(!b||b.textContent!=='第一条')return false;
          const r=b.getBoundingClientRect(),v=$('#surface').getBoundingClientRect();
          return r.right>v.left && r.left<v.right && r.top>=v.top-1 && r.top>=0 && r.bottom<=Math.min(innerHeight,v.bottom)+1 && +getComputedStyle(b.parentElement).opacity>0 && b.getAnimations()[0].playState==='paused'}'''),ev('[$("#bullets").innerHTML,$(".movie").getBoundingClientRect().toJSON()]')
    start(p);at(2);visible();do('dm');wait(340);visible()
    for k,v in [('opacity',68),('size',26),('speed',200),('stroke',38),('area',75)]:
        p.fill('[name='+k+']',str(v));wait(90);assert ev('k=>prefs[k]',k)==v;visible()
    x=ev('$("#bullets span").getBoundingClientRect().x');wait(350);assert abs(ev('$("#bullets span").getBoundingClientRect().x')-x)<1
    for w,h in [(390,844),(320,568),(844,390)]:
        p.set_viewport_size(dict(width=w,height=h));wait(350);p.locator('[name=size]').scroll_into_view_if_needed();wait(100);visible()
    at(25);assert not p.locator('#bullets span').count();do('sample');assert '样例' in p.inner_text('#bullets');do('swapDM');assert not p.locator('#bullets span').count()
    do('swapDM');do('sample');ev('player.play()');until('!video.paused && !$("#bullets .sample")');at(2);visible()
    do('swapDM');assert ev('ui.panel==="entries" && $("#syncTools").hidden')
    for q,n in [('一',1),('S',3),('.*',0),('上',1)]:
        p.fill('#dmquery',q);wait(170);assert p.locator('#entries button').count()==n
    p.press('#dmquery','ArrowRight');assert ev('video.currentTime===2')
    p.click('#entries button');until('!video.seeking && !ui.panel && video.currentTime===3')
    do('entries');p.fill('#dmquery','');wait(180);p.click('.rules summary')
    def apply(s):p.fill('#dmrules',s);do('applyRules')
    apply('^第.条$\n^下$');until('player.comments.blocked.size===2 && !player.comments.worker')
    assert p.locator('#entries .filtered').count()==2 and '第一条' not in p.inner_text('#bullets')
    old=ev('localStorage.getItem("kiko-lan2:dmRules")');assert old=='^第.条$\n^下$'
    apply('上\n[');until('$("#dmhint").textContent.includes("第 2 行")')
    # Stall dispatch deterministically, not by running an expensive expression.
    ev('()=>{window.RealWorker=Worker;window.Worker=class extends RealWorker {postMessage(){}}}')
    apply('上');until('$("#dmhint").textContent.includes("超时")');assert ev('!player.comments.worker && player.comments.blocked.size===2 && pref("dmRules")')==old
    apply('新');ev('window.Worker=RealWorker;player.comments.start(player.session.node)');until('!player.comments.loading && !player.comments.checking && player.comments.blocked.size===2')
    wait(1300);assert ev('!player.comments.worker && !player.comments.warning && pref("dmRules")')==old
    p.reload();start(p);at(2);assert ev('player.comments.blocked.size===2 && !$("#bullets span")')
    do('entries');p.click('.rules summary');do('clearRules');wait(150);visible();assert ev('localStorage.getItem("kiko-lan2:dmRules")===null')
    ev('()=>{const c=player.comments; c.rows=Array.from({length:163},(_,i)=>[i/5,0,1,"Sender"+i,"文本"+i]);c.list()}')
    for n in (80,160,163):
        if n>80:do('more')
        assert p.locator('#entries button').count()==n
    assert not p.is_visible('#more') and not p.workers
    p.close();print('paused visible bounds / controls / empty sample / search + seek / regex invalid, timeout, reset, persist / 163 rows PASS',flush=True)


def dense_paused_comments(f):
    p=f.page();ev=p.evaluate;until=p.wait_for_function
    rows=[[.5,0,16777215,'s','Long-lived rolling line']]
    rows.extend([1+i/1000,1,16777215,'s',f'Expired {i}'] for i in range(512))
    local=re.compile(re.escape(f.url)+'api/danmu/local/.*')
    p.route(local,lambda r:r.fulfill(json={'comment':rows}))
    ev('setPref("subtitle","off");setPref("speed",20);setPref("dmRate",1)')
    action(p,'go');until('player.session.ready && !video.paused && player.comments.rows.length===513')
    p.click('.movie');until('video.paused');ev('video.currentTime=25');until('!video.seeking && video.currentTime===25')
    action(p,'dm');until('ui.panel==="dm"')
    p.fill('[name=size]','26');until('prefs.size===26')
    assert ev('''()=>{const layer=$('#bullets'), b=layer.firstElementChild;
      if(!b||b.textContent!=='Long-lived rolling line'||layer.childElementCount!==1)return false;
      const r=layer.getBoundingClientRect(),a=b.getBoundingClientRect();
      return a.right>r.left && a.left<r.right && a.top>=r.top && a.bottom<=r.bottom
        && video.paused && video.currentTime===25 && b.getAnimations()[0].playState==='paused';}'''),ev('[$("#bullets").innerHTML,video.currentTime]')
    assert not p.is_visible('[data-do=sample]')
    p.close();print('dense pause / 512 expired rows do not erase a live rolling comment PASS',flush=True)


if __name__=='__main__':
    with serve(ROOT/'web') as f:
        print('Edge',f.browser.version,flush=True)
        keyboard(f);touch(f);comments(f);dense_paused_comments(f)
        print('loopback only',f.ranges,'ranges; errors',f.errors,'external',f.remote)
