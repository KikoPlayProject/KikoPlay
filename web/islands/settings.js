'use strict';
/* global $,stage,icon,button,player,video,paint,fill,message,KikoAPI,cancelGesture */
const memory = new Map();
function pref(name, value) {
    const key = ['accent', 'theme'].includes(name) ? 'kiko-' + name : 'kiko-lan2:' + name;
    if (value !== undefined) memory.set(key, value === null ? null : String(value));
    else if (memory.has(key)) return memory.get(key);
    try {
        if (value === undefined) return localStorage.getItem(key);
        if (value === null) localStorage.removeItem(key);
        else localStorage.setItem(key, value);
    } catch {
        return null;
    }
}
const prefs = {
    auto: true,
    hold: true,
    holdRate: 2,
    rate: 1,
    volume: 100,
    theme: 'dark',
    accent: '#b38afc',
    subtitle: 'auto',
    delay: 0,
    pos: 88,
    fontScale: 65,
    outline: 1,
    color: '#ffffff',
    source: 'auto',
    size: 22,
    opacity: 100,
    hide: false,
    protect: true,
    bold: false,
    glow: false,
    noBottom: false,
    noTop: false,
    noRoll: false,
    stroke: 20,
    speed: 180,
    area: 100,
    dmRate: innerWidth < 768 ? 1.5 : 1,
    font: 'sans-serif',
};
const specs = {
    hold: ['长按加速'],
    holdRate: ['长按倍率', [1.5, 2, 3]],
    rate: ['播放速度', [0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3]],
    volume: ['音量', 0, 100],
    theme: ['外观', ['dark', 'light'], ['深色', '浅色']],
    accent: ['强调色', 'color'],
    subtitle: ['显示', ['auto', 'text', 'off'], ['保留样式', '纯文字', '关闭']],
    delay: ['延后 (秒)', -60, 60, 0.1],
    pos: ['垂直位置', 5, 96],
    fontScale: ['文字大小', 32, 150],
    outline: ['描边', 0, 5, 0.5],
    color: ['文字颜色', 'color'],
    source: ['来源', ['auto', 'local', 'off'], ['自动 · 池优先', '本地 XML', '关闭']],
    hide: ['隐藏弹幕'],
    size: ['字号', 12, 56],
    opacity: ['不透明度', 0, 100],
    speed: ['滚动基速', 20, 800],
    dmRate: ['弹幕倍率', [0.5, 0.75, 1, 1.25, 1.5, 2]],
    area: ['显示区域', 20, 100],
    protect: ['保护字幕'],
    bold: ['加粗'],
    glow: ['发光'],
    stroke: ['描边', 0, 100],
    noTop: ['屏蔽顶部'],
    noBottom: ['屏蔽底部'],
    noRoll: ['屏蔽滚动'],
};
function field(k) {
    const [label, a, b, step = 1] = specs[k];
    let input;
    if (Array.isArray(a))
        input = `<select name="${k}">${a.map((v, i) => `<option value="${v}">${b ? b[i] : v + '×'}</option>`).join('')}</select>`;
    else if (a === undefined) input = `<input type="checkbox" name="${k}">`;
    else if (a === 'color') input = `<input type="color" name="${k}">`;
    else if (k === 'delay')
        return `<div class="field"><span>${label}</span><div class="seg">${button('minus', '提前 0.1 秒', '−')}<input aria-label="延后秒数" name="delay" type="number" min="-60" max="60" step="0.1">${button('plus', '延后 0.1 秒', '＋')}</div></div>`;
    else input = `<input type="range" name="${k}" min="${a}" max="${b}" step="${step}"><output></output>`;
    return `<label class="field"><span>${label}</span>${input}</label>`;
}
const fields = (keys) => keys.split(' ').map(field).join('');
function setupSettings() {
    const box = $('.inspector');
    box.innerHTML = `<h3><span></span><button type="button" data-do="swapDM" hidden></button>${button('close', '关闭面板', icon('x'))}</h3>
    <section data-section="config">${fields('volume rate hold holdRate')}
    <small>开启后，按住 → 或长按触屏画面 0.4 秒加速，松开恢复。短按 → 快进 5 秒；关闭后按住 → 连续快进。</small>${fields('theme accent')}
    ${button('cc', '字幕设置', '字幕设置' + icon('right'), 'goto')}${button('dm', '弹幕设置', '弹幕设置' + icon('right'), 'goto')}</section>
    <section data-section="cc"><label class="field"><span>字幕轨</span><select name="track"></select></label><small id="substate" role="status"></small>
    ${fields('subtitle delay')}<fieldset id="typeStyle">${fields('fontScale pos color outline')}</fieldset>
    <small id="styleHint">切到纯文字后可调整字号、位置、颜色和描边。</small>
    <input type="file" id="local" accept=".ass,.ssa,.srt" hidden><div class="seg">${button('file', '添加本地字幕', '本地文件')}${button('clear', '清除本地字幕', '移除').replace('<button', '<button id="clear"')}${button('reload', '重新加载字幕', '重载')}</div></section>
    <section data-section="dm"><div id="sampleSlot" hidden><button type="button" data-do="sample" class="goto" hidden>预览样例</button><small id="sampleInfo"></small></div>
    ${fields('source hide opacity size speed dmRate area protect stroke bold glow noRoll noTop noBottom')}
    <div class="field"><span id="dmstate"></span>${button('reloadDM', '刷新弹幕', '刷新', 'sync')}</div>
    </section>
    <section data-section="entries">
    <label class="dmsearch">${icon('search')}<input type="search" id="dmquery" aria-label="搜索弹幕或发送者" placeholder="搜索弹幕或发送者" maxlength="128"></label>
    <details class="rules"><summary>正则屏蔽</summary>
    <small id="dmtip">每行一条，不加斜杠，不区分大小写。只过滤画面正文，保存在本浏览器。</small>
    <textarea id="dmrules" rows="3" maxlength="4096" spellcheck="false" aria-label="弹幕屏蔽正则" aria-describedby="dmtip dmhint" placeholder="例如：剧透|广告"></textarea>
    <div class="rulebar">${button('clearRules', '清空屏蔽规则', '清空')}${button('applyRules', '应用屏蔽规则', '应用规则', 'sync')}</div></details>
    <small id="dmhint" role="status"></small><small id="dmcount" role="status"></small>
    <div id="entries"></div><button id="more" data-do="more">加载更多</button></section>
    <div id="syncTools">
    ${button('sync', '同步桌面设置', icon('sync') + '同步桌面设置', 'sync')}<small>仅同步已导出的弹幕样式与过滤。新片或桌面改动需先在电脑更新缓存。</small></div>`;
    for (const k of Object.keys(prefs)) {
        let raw = pref(k);
        if (k === 'dmRate' && raw === null) {
            try {
                raw = localStorage.getItem('kiko-danmaku-speed');
            } catch {
                /* memory-only */
            }
        }
        if (raw !== null) {
            const v = parseValue(k, raw);
            if (v !== undefined) prefs[k] = v;
        }
        reflect(k);
    }
    theme();
    video.volume = prefs.volume / 100;
    function handle(e) {
        const c = e.target,
            k = c.name;
        if (c.id === 'local') {
            const file = c.files[0];
            if (file) player.tracks.choose(file);
            c.value = '';
            return;
        }
        if (k === 'track') return player.tracks.choose();
        if (!Object.hasOwn(specs, k)) return;
        setPref(k, c.type === 'checkbox' ? String(c.checked) : c.value);
    }
    box.addEventListener('input', (e) => {
        if (e.target.matches('[type=range],[type=color]')) handle(e);
    });
    box.addEventListener('change', (e) => {
        if (!e.target.matches('[type=range],[type=color]')) handle(e);
    });
}
function theme() {
    stage.classList.toggle('bright', prefs.theme === 'light');
    stage.style.setProperty('--accent', prefs.accent);
}
function parseValue(k, raw) {
    if (k === 'font') return /^[\w\u3400-\u9fff -]{1,48}$/.test(raw) ? raw : undefined;
    const [, a, b, s = 1] = specs[k] || [];
    if (Array.isArray(a)) return a.find((x) => String(x) === raw);
    if (a === 'color') return /^#[0-9a-f]{6}$/i.test(raw) ? raw : undefined;
    if (a === undefined) return raw === 'true' ? true : raw === 'false' ? false : undefined;
    const n = Number(raw);
    if (raw.trim() && n >= a && n <= b && Math.abs(n / s - Math.round(n / s)) < 1e-6) return n;
}
function reflect(k) {
    const c = $(`[name="${k}"]`);
    if (!c) return;
    if (c.type === 'checkbox') c.checked = prefs[k];
    else c.value = prefs[k];
    if (c.type === 'range') {
        fill(c);
        c.nextElementSibling.value = c.value;
    }
    if (k === 'hold') $('[name=holdRate]').disabled = !prefs.hold;
}
let revision = 0;
function setPref(k, raw) {
    const value = parseValue(k, String(raw));
    if (value === undefined) return reflect(k);
    cancelGesture();
    revision++;
    prefs[k] = value;
    pref(k, value);
    reflect(k);
    switch (k) {
        case 'theme':
        case 'accent':
            theme();
            break;
        case 'volume':
            video.muted = false;
            video.volume = value / 100;
            break;
        case 'rate':
            video.playbackRate = value;
            break;
        case 'hold':
        case 'holdRate':
        case 'auto':
            break;
        case 'source':
            player.comments.start(player.session?.node);
            break;
        case 'subtitle':
            player.tracks.load();
            break;
        case 'delay':
            player.tracks.engine?.delay(value * 1000);
            player.tracks.tick();
            break;
        case 'color':
        case 'outline':
        case 'fontScale':
        case 'pos':
            player.tracks.style();
            break;
        case 'opacity':
        case 'stroke':
        case 'glow':
            player.comments.style();
            break;
        default:
            player.comments.reflow();
    }
    paint();
}
let syncRequest;
async function syncProfile(explicit) {
    syncRequest?.abort();
    const req = (syncRequest = new AbortController()),
        timer = setTimeout(() => req.abort(), 4500),
        rev = revision;
    try {
        const obj = await KikoAPI.readJSON('/lan2-cache/profile.json', req.signal);
        if (req !== syncRequest) return;
        if (rev !== revision) {
            if (explicit) message('设置已变化，请重新同步');
            return;
        }
        const patch = {};
        for (const k of 'opacity size speed stroke hide bold glow protect noBottom noTop font'.split(' ')) {
            if (!Object.hasOwn(obj, k)) continue;
            const v = parseValue(k, String(obj[k]));
            if (v === undefined || v !== obj[k]) throw Error();
            patch[k] = v;
        }
        if (!Object.keys(patch).length) throw Error();
        for (const [k, v] of Object.entries(patch))
            if (explicit || pref(k) === null) {
                prefs[k] = v;
                reflect(k);
                if (explicit) pref(k, null);
            }
        player.comments.reflow();
        if (explicit) message('已同步桌面弹幕设置');
    } catch {
        if (explicit && req === syncRequest) message('同步失败，已保留本机设置');
    } finally {
        clearTimeout(timer);
    }
}
