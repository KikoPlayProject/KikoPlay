'use strict';
/* global $,esc,button,icon,clock,player,stage,KikoAPI */
const library = {
    recent: [],
    all: [],
    byId: new Map(),
    local: new Map(),
    folders: [],
    tab: 'home',
    errors: [],
};
function remember(item, playTime, playTimeState, duration) {
    const id = item.mediaId,
        update = { playTime, playTimeState, duration };
    library.local.set(id, update);
    for (const n of library.all) if (n.mediaId === id) Object.assign(n, update);
    Object.assign(item, update);
    library.recent = [item, ...library.recent.filter((n) => n.mediaId !== id)];
}
function cover(n) {
    const s = n?.cover;
    return typeof s === 'string' && /^[a-z0-9+/]+={0,2}$/i.test(s) ? 'data:image/jpeg;base64,' + s : '';
}
let washVersion = 0;
function illuminate(item) {
    const id = ++washVersion,
        src = cover(item);
    function apply(mix) {
        if (washVersion !== id) return;
        const warm = mix > 0.5;
        stage.style.setProperty('--warm', warm ? '#e6855070' : '#486dca44');
        stage.style.setProperty('--cool', warm ? '#98619477' : '#1461ad77');
        const old = stage.querySelector('.aurora:not(.old)'),
            bg = document.createElement('div');
        stage.querySelector('.aurora.old')?.remove();
        bg.className = 'aurora';
        // Use only the cover's average colour balance, not the image itself.
        const h = Math.round(224 + mix * 148);
        const wash = `radial-gradient(ellipse at 82% 22%, hsla(${h},63%,64%,.52), transparent 65%),
                      radial-gradient(ellipse at 12% 24%, #255e8e, transparent 68%),
                      radial-gradient(ellipse at 75% 92%, #493666, transparent 62%), #0d1425`;
        bg.style.setProperty('--wash', wash);
        stage.prepend(bg);
        if (old) {
            old.classList.add('old');
            old.style.zIndex = -1;
            old.style.opacity = 0;
            setTimeout(() => old.remove(), 450);
        }
    }
    if (!src) return apply(0.36);
    const img = new Image();
    img.onload = () => {
        if (id !== washVersion) return;
        try {
            const c = document.createElement('canvas');
            c.width = 12;
            c.height = 8;
            const ctx = c.getContext('2d');
            ctx.drawImage(img, 0, 0, 12, 8);
            const bytes = ctx.getImageData(0, 0, 12, 8).data;
            let bias = 0;
            for (let i = 0; i < bytes.length; i += 4) bias += bytes[i] - bytes[i + 2];
            apply(Math.min(1, Math.max(0, 0.5 + bias / 9600)));
        } catch {
            apply(0.36);
        }
    };
    img.onerror = () => apply(0.36);
    img.src = src;
}
function art(el, n) {
    const uri = cover(n);
    if (!uri) return;
    if (el.classList.contains('hero')) el.style.setProperty('--image', `url(${uri})`);
    else {
        const img = new Image();
        img.alt = '';
        img.loading = 'lazy';
        img.src = uri;
        img.onerror = () => img.remove();
        el.prepend(img);
    }
}
function indexLibrary(tree, recent) {
    const l = library;
    l.all = [];
    l.byId.clear();
    l.folders = [];
    function walk(nodes, ancestors) {
        const group = [],
            result = [];
        for (const raw of nodes) {
            if (!raw) continue;
            if (Array.isArray(raw.nodes)) {
                const folder = { name: String(raw.text || '目录'), marker: raw.marker, id: l.folders.length };
                l.folders.push(folder);
                folder.items = walk(raw.nodes, ancestors.concat(folder.name));
                result.push(folder);
                continue;
            }
            if (!raw.mediaId || /[\\/?#]/.test(raw.mediaId) || ['.', '..'].includes(raw.mediaId)) continue;
            const n = {
                ...raw,
                ...l.local.get(raw.mediaId),
                text: String(raw.text || raw.mediaId),
                group,
                ancestors,
                key: l.all.length,
            };
            l.all.push(n);
            group.push(n);
            result.push(n);
            if (!l.byId.has(n.mediaId)) l.byId.set(n.mediaId, n);
        }
        return result;
    }
    l.tree = walk(tree, []);
    l.recent = [];
    for (const item of recent) {
        if (!item?.mediaId) continue;
        const n = l.byId.get(item.mediaId) || walk([item], [])[0];
        if (!n || !n.group) continue;
        if (item.cover) n.cover = item.cover;
        if (!l.local.has(n.mediaId))
            for (const k of ['playTime', 'playTimeState', 'animeName']) if (item[k] != null) n[k] = item[k];
        l.recent.push(n);
    }
}
async function loadLibrary() {
    library.req?.abort();
    const ctrl = (library.req = new AbortController());
    $('#status').textContent = '正在连接…';
    $('.online span').textContent = '连接中';
    const timer = setTimeout(() => ctrl.abort(), 9000);
    const results = await Promise.allSettled(
        ['playlist', 'recent'].map(async (k) => {
            const items = await KikoAPI.readJSON('/api/' + k, ctrl.signal);
            if (!Array.isArray(items)) throw Error();
            return items;
        }),
    );
    clearTimeout(timer);
    if (ctrl !== library.req) return;
    library.req = null;
    library.errors = results.flatMap((r, i) =>
        r.status === 'rejected' ? [i ? '最近播放读取失败' : '片库读取失败'] : [],
    );
    indexLibrary(...results.map((r) => r.value || []));
    renderHome();
}
function state(n) {
    return n.playTimeState === 2 ? '已看完' : n.playTimeState === 1 ? '看到 ' + clock(n.playTime) : '未观看';
}
function tile(n, tree = false) {
    const b = document.createElement('button');
    b.className = tree ? 'leaf' : 'tile';
    b.dataset.key = n.key;
    b.title = [...n.ancestors, n.text].join(' / ');
    if (!tree) {
        const i = document.createElement('i');
        art(i, n);
        b.append(i);
    }
    const span = document.createElement('span');
    span.textContent = n.text;
    b.append(span);
    const note = document.createElement('small');
    note.textContent = [n.animeName || n.ancestors.at(-1), state(n)].filter(Boolean).join(' · ');
    b.append(note);
    if (tree && /^[0-9a-f]{6}$/i.test(n.color)) span.style.color = '#' + n.color;
    if (n.marker != null) b.dataset.marker = n.marker;
    return b;
}
function shelf() {
    const l = library,
        query = $('#query').value.trim().toLowerCase(),
        box = $('#shelf');
    box.replaceChildren();
    const lib = l.tab === 'lib';
    box.className = lib && !query ? 'tree' : 'tiles';
    function branch(items, dst) {
        for (const n of items) {
            if (n.items) {
                const d = document.createElement('details'),
                    s = document.createElement('summary');
                d.dataset.branch = n.id;
                if (n.marker != null) s.dataset.marker = n.marker;
                s.textContent = n.name + ' · ' + n.items.length;
                d.append(s);
                dst.append(d);
                d.addEventListener('toggle', () => {
                    if (d.open && d.childElementCount === 1) branch(n.items, d);
                });
            } else dst.append(tile(n, true));
        }
    }
    if (lib && !query) branch(l.tree || [], box);
    else
        for (const n of query
            ? l.all.filter((x) =>
                  [x.text, x.animeName, ...x.ancestors].join(' ').toLowerCase().includes(query),
              )
            : l.recent)
            box.append(tile(n));
    $('#empty').textContent = box.childElementCount
        ? ''
        : query
          ? '没有匹配的影片'
          : lib
            ? '片库为空'
            : '暂无最近播放';
}
function renderHome() {
    const l = library,
        lib = l.tab === 'lib',
        n = l.recent[0] || l.all[0],
        hero = $('#hero');
    $('#status').textContent = l.errors.join(' · ') || '已连接';
    $('#retry').hidden = !l.errors.length;
    $('.online').classList.toggle('error', !!l.errors.length);
    $('.online span').innerHTML = '<i></i>' + (l.errors.length ? '连接异常' : '已连接');
    $('#home').classList.toggle('biglib', lib);
    $('#heading').textContent = lib ? '播放列表' : '最近播放';
    for (const b of document.querySelectorAll('.tabs button'))
        b.className = b.dataset.do === l.tab ? 'glass sel' : '';
    hero.hidden = lib || !n;
    if (n) {
        hero.style.removeProperty('--image');
        art(hero, n);
        if (!player.session) illuminate(n);
        const resume = n.playTimeState === 1 && n.playTime > 0;
        const title = n.animeName || n.ancestors.at(-1) || n.text;
        hero.innerHTML = `<div class="copy"><h1>${esc(title)}</h1><div class="episode">${esc(title === n.text ? '' : n.text)}</div><div class="actions flex">${button('go', resume ? '继续观看' : '开始观看', icon('play') + (resume ? '继续观看' : '开始观看'), 'primary action')}${button(n.group.length > 1 ? 'pick' : 'lib', '浏览', icon('grid') + (n.group.length > 1 ? '选集' : '播放列表'), 'glass action')}</div><div class="resume flex">${n.duration ? `<i style="--pct:${Math.min(100, (n.playTime / n.duration) * 100)}%"></i>` : ''}${state(n)}</div></div>`;
    } else if (!player.session) illuminate(null);
    shelf();
}
function dockFor(node) {
    const el = $('.dock');
    el.replaceChildren();
    if (node.group.length < 2) return;
    const group = node.group,
        chunk = 48,
        index = group.indexOf(node);
    function frame(n, i) {
        const b = document.createElement('button');
        b.className = 'frame' + (n === node ? ' chosen' : '');
        b.dataset.key = n.key;
        b.title = n.text;
        b.setAttribute('aria-label', `${i + 1} ${n.text}`);
        art(b, n);
        const label = document.createElement('span');
        label.textContent = String(i + 1).padStart(2, '0');
        const extra = document.createElement('em');
        extra.textContent = ' ' + n.text;
        label.append(extra);
        b.append(label);
        return b;
    }
    function extend(start, end, prepend) {
        const fragment = document.createDocumentFragment();
        function more(back) {
            const b = document.createElement('button');
            b.type = 'button';
            b.className = 'frame';
            b.textContent = back ? '前面集数' : '后面集数';
            b.addEventListener(
                'click',
                () => {
                    const neighbor = back ? b.nextElementSibling : b.previousElementSibling;
                    b.remove();
                    if (back) extend(Math.max(0, start - chunk), start, true);
                    else extend(end, Math.min(end + chunk, group.length), false);
                    const next = back ? neighbor.previousElementSibling : neighbor.nextElementSibling;
                    next.focus({ preventScroll: true });
                    next.scrollIntoView({ block: 'nearest', inline: 'nearest' });
                },
                { once: true },
            );
            fragment.append(b);
        }
        if (start > 0 && prepend !== false) more(true);
        for (let i = start; i < end; i++) fragment.append(frame(group[i], i));
        if (end < group.length && prepend !== true) more(false);
        if (prepend) el.prepend(fragment);
        else el.append(fragment);
    }
    const start = Math.max(0, Math.min(index - chunk / 2, group.length - chunk));
    extend(start, Math.min(start + chunk, group.length));
}
