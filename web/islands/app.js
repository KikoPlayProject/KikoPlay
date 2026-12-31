'use strict';
/* global paths,KikoLAN,KikoPlayer,prefs,setupSettings,bindGestures,syncProfile,loadLibrary,library,shelf,renderHome,illuminate,dockFor,cancelGesture,wake,toggleFull,endFull,setPref,reflect,immersive */
const $ = (q) => document.querySelector(q),
    esc = KikoLAN.escape;
const stage = $('#stage'),
    app = $('#app'),
    video = $('video'),
    seek = $('#seek');
const ui = { panel: '', dock: false, max: false, kind: '', scroll: 0 };
const labels = {
    cc: '字幕设置',
    dm: '弹幕设置',
    entries: '弹幕列表',
    config: '播放设置',
    list: '选集',
    play: '播放',
    pause: '暂停',
    next: '下一集',
    prev: '上一集',
    sound: '静音',
    mute: '恢复声音',
    exit: '退出全屏',
    full: '全屏',
};
function clock(t) {
    t = Math.max(0, Math.floor(Number(t) || 0));
    const pad = (n) => String(n).padStart(2, '0');
    return (t >= 3600 ? Math.floor(t / 3600) + ':' : '') + pad(Math.floor(t / 60) % 60) + ':' + pad(t % 60);
}
function icon(k) {
    return `<svg viewBox="0 0 24 24" aria-hidden="true" fill="${['play', 'pause', 'next', 'prev'].includes(k) ? 'currentColor' : 'none'}" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="1.65"><path d="${paths[k]}"/></svg>`;
}
function button(k, label = labels[k], text = icon(k), cls = '') {
    return `<button type="button" class="${cls}" data-do="${k}" aria-label="${label}" title="${label}">${text}</button>`;
}
function fill(c) {
    c.style.setProperty('--percent', (100 * (c.value - c.min)) / (c.max - c.min || 1) + '%');
}
let notice;
function message(s) {
    clearTimeout(notice);
    $('.notice').textContent = s;
    notice = setTimeout(() => ($('.notice').textContent = ''), 2500);
}
setupSettings();
const player = new KikoPlayer(video);
function fit() {
    const box = $('.movie'),
        surface = $('#surface');
    if (!box.clientWidth || !box.clientHeight) return;
    const ar = video.videoWidth / video.videoHeight || 16 / 9,
        w = Math.min(box.clientWidth, box.clientHeight * ar);
    surface.style.width = w + 'px';
    surface.style.height = w / ar + 'px';
}
function mark(action, key) {
    const b = $(`[data-do="${action}"]`);
    if (!b || b.dataset.icon === key) return;
    b.dataset.icon = key;
    b.innerHTML = icon(key);
    b.title = labels[key];
    b.setAttribute('aria-label', labels[key]);
}
function paint() {
    if (!player.session) return;
    const n = player.session.node,
        i = n.group.indexOf(n);
    mark('play', video.paused ? 'play' : 'pause');
    mark('sound', video.muted || !video.volume ? 'mute' : 'sound');
    mark('full', ui.max ? 'exit' : 'full');
    for (const [k, on] of [
        ['prev', i > 0],
        ['next', i < n.group.length - 1],
    ]) {
        const b = $(`[data-do=${k}]`);
        if (b) b.disabled = !on;
    }
    const rate = $('.rate');
    if (rate) rate.textContent = Number(video.playbackRate.toFixed(2)) + '×';
    const auto = $('[data-do=auto]');
    auto.classList.toggle('on', prefs.auto);
    auto.setAttribute('aria-pressed', String(prefs.auto));
    auto.hidden = n.group.length < 2;
    seek.disabled = !Number.isFinite(video.duration);
    seek.max = seek.disabled ? 1 : video.duration;
    if (!seek.matches(':active')) seek.value = video.currentTime;
    fill(seek);
    $('.now').textContent = clock(video.currentTime);
    $('#end').textContent = seek.disabled ? '--:--' : clock(video.duration);
}
function layout() {
    const w = stage.clientWidth,
        h = stage.clientHeight;
    ui.kind = w < 540 || (w < 870 && w <= h) ? 'portrait' : h <= 510 || w < 870 ? 'wide' : 'desk';
    const n = player.session?.node,
        por = ui.kind === 'portrait',
        panel = !!ui.panel;
    if (!n) {
        app.className = 'home ' + ui.kind;
        return;
    }
    cancelGesture();
    wake();
    const many = n.group.length > 1;
    if (!many || (por && !ui.max)) ui.dock = false;
    const clear = immersive(),
        inline = por && !clear,
        dock = ui.dock && !panel && !inline,
        compact = panel && ui.kind === 'wide';
    stage.classList.toggle('max', ui.max);
    stage.classList.toggle('panels', panel || ui.dock);
    app.className = [ui.kind, panel ? 'withPanel' : '', dock ? 'docking' : ''].join(' ');
    const head = $('.headline');
    if (inline) $('.picture').after(head);
    else $('[data-do=back]').after(head);
    const rail = $('.rail'),
        solo = $('.solo'),
        controls = $('.controls'),
        transport = $('#transport'),
        pile = $('.pile');
    const tools =
            button('cc') +
            button('dm') +
            button('entries', labels.entries, icon('search')) +
            button('config'),
        full = button('full');
    rail.hidden = inline || panel;
    solo.hidden = !dock;
    controls.hidden = dock;
    rail.innerHTML = rail.hidden ? '' : (many ? button('list') : '') + tools + (dock ? full : '');
    solo.innerHTML = dock ? button('play') : '';
    transport.innerHTML = dock
        ? ''
        : (many && !compact ? button('prev') : '') +
          button('play') +
          (many && !compact ? button('next') : '');
    pile.innerHTML = dock
        ? ''
        : (inline ? tools : button('sound')) + button('rate', '播放速度', '1×', 'rate') + full;
    controls.classList.toggle('compact', compact);
    const tray = $('.dock');
    tray.hidden = !many || panel || (!inline && !dock);
    if (!tray.hidden) {
        const chosen = $('.frame.chosen');
        if (chosen) tray.scrollLeft = chosen.offsetLeft - (tray.clientWidth - chosen.offsetWidth) / 2;
    }
    $('.inspector').hidden = !panel;
    for (const el of document.querySelectorAll('[data-section]')) el.hidden = el.dataset.section !== ui.panel;
    $('.inspector h3 span').textContent = labels[ui.panel] || '';
    const swap = $('[data-do=swapDM]');
    swap.hidden = !['dm', 'entries'].includes(ui.panel);
    swap.textContent = ui.panel === 'dm' ? '弹幕列表' : '弹幕设置';
    $('#syncTools').hidden = ui.panel === 'entries';
    fit();
    paint();
}
function openPane(key) {
    const refresh = key === 'dm' || ui.panel === 'dm';
    ui.panel = key === 'list' ? '' : key;
    ui.dock = key === 'list';
    layout();
    if (refresh) player.comments.reflow();
    $('.inspector').scrollTop = 0;
    if (ui.panel) {
        $('[data-do=close]').focus({ preventScroll: true });
        if (ui.kind === 'portrait') $('.inspector').scrollIntoView({ block: 'nearest' });
    } else if (!key) {
        $('.player').scrollTop = 0;
        $('.movie').focus({ preventScroll: true });
    }
}
function enter(node, show) {
    if (!$('#home').hidden) {
        // Dock keys and the playing node must refer to the same library snapshot.
        library.req?.abort();
        library.req = null;
        ui.origin = document.activeElement;
        history.pushState({ islands: true }, '');
    }
    $('#home').hidden = true;
    $('.player').hidden = false;
    $('.player').scrollTop = 0;
    $('.headline').textContent = [node.animeName || node.ancestors.at(-1), node.text]
        .filter(Boolean)
        .join(' · ');
    document.title = node.text + ' · KikoPlay';
    illuminate(node);
    dockFor(node);
    openPane(show ? 'list' : '');
}
function leave(pop = false) {
    if (ui.max) endFull();
    if (!pop && history.state?.islands) history.back();
    player.release();
    ui.panel = '';
    ui.dock = false;
    stage.classList.remove('idle', 'panels', 'max');
    document.title = 'KikoPlay · 浮岛';
    $('.player').hidden = true;
    $('#home').hidden = false;
    const top = $('#home').scrollTop,
        expanded = [...document.querySelectorAll('.tree details[open]')].map((d) => d.dataset.branch);
    layout();
    renderHome();
    for (const id of expanded) {
        const d = $(`details[data-branch="${id}"]`);
        if (d) {
            d.open = true;
            d.dispatchEvent(new Event('toggle'));
        }
    }
    $('#home').scrollTop = top;
    const key = ui.origin?.dataset?.key;
    if (key) $('#shelf [data-key="' + key + '"]')?.focus({ preventScroll: true });
    else $('[data-do=' + library.tab + ']').focus({ preventScroll: true });
}
function tab(k) {
    library.tab = k;
    $('#query').value = '';
    $('#query').hidden = k !== 'lib';
    $('#home').scrollTop = 0;
    renderHome();
}
const actions = {
    home: () => tab('home'),
    lib: () => tab('lib'),
    refresh: loadLibrary,
    back: () => leave(),
    go: () => player.switchTo(library.recent[0] || library.all[0]),
    pick: () => player.switchTo(library.recent[0] || library.all[0], true),
    search: () => {
        tab('lib');
        $('#query').focus();
    },
    play: () => player.toggle(),
    prev: () => player.step(-1),
    next: () => player.step(1),
    sound: () => {
        video.muted = !video.muted;
    },
    rate: () => {
        openPane('config');
        $('[name=rate]').focus();
    },
    auto: () => setPref('auto', !prefs.auto),
    full: toggleFull,
    close: () => openPane(''),
    file: () => $('#local').click(),
    clear: () => player.tracks.clear(),
    reload: () => player.tracks.start(player.session.node),
    minus: () => setPref('delay', (prefs.delay - 0.1).toFixed(1)),
    plus: () => setPref('delay', (prefs.delay + 0.1).toFixed(1)),
    sample: () => {
        const c = player.comments;
        c.sample = !c.sample;
        c.reflow();
    },
    swapDM: () => openPane(ui.panel === 'dm' ? 'entries' : 'dm'),
    applyRules: () => player.comments.filter($('#dmrules').value, true),
    clearRules: () => player.comments.filter('', true),
    more: () => player.comments.list(true),
    reloadDM: () => player.comments.start(player.session.node),
    sync: () => syncProfile(true),
};
app.addEventListener('click', (e) => {
    const b = e.target.closest('button');
    if (!b) return;
    const { key, jump, do: k } = b.dataset;
    if (key !== undefined) {
        const n = library.all[key];
        if (n === player.session?.node) openPane('');
        else if (n) player.switchTo(n);
    } else if (jump !== undefined) {
        player.seek(Number(jump));
        openPane('');
    } else if (['list', 'cc', 'dm', 'entries', 'config'].includes(k))
        openPane(ui.panel === k || (k === 'list' && ui.dock) ? '' : k);
    else if (Object.hasOwn(actions, k)) actions[k]();
});
window.addEventListener('popstate', () => {
    if (!player.session) return;
    if (ui.panel || ui.dock || ui.max) {
        history.pushState({ islands: true }, '');
        if (ui.panel || ui.dock) openPane('');
        else endFull();
    } else leave(true);
});
video.addEventListener('volumechange', () => {
    prefs.volume = Math.round(video.volume * 100);
    reflect('volume');
});
video.addEventListener('resize', () => {
    fit();
    if (player.session) player.comments.reflow();
});
seek.addEventListener('input', () => {
    fill(seek);
    player.seek(Number(seek.value));
});
$('#query').addEventListener('input', shelf);
$('[data-do=search]').innerHTML = icon('search');
$('[data-do=refresh]').innerHTML = icon('sync');
bindGestures();
layout();
loadLibrary();
syncProfile(false);
new ResizeObserver(layout).observe(stage);
new ResizeObserver(() => {
    fit();
    if (player.session) player.comments.reflow();
}).observe($('.movie'));
