'use strict';
/* global KikoLAN,KikoAPI,$,pref,prefs,message */
/* exported Tracks */
class Tracks {
    constructor(video) {
        this.v = video;
        this.menu = $('[name=track]');
        this.out = $('#substate');
        this.label = $('#caption');
    }
    stop() {
        this.req?.abort();
        this.req = null;
        this.engine?.stop();
        this.engine = null;
        this.label.textContent = '';
        this.cues = null;
        this.data = null;
        this.style();
        if (this.frame) this.v.cancelVideoFrameCallback(this.frame);
        this.frame = 0;
    }
    reset() {
        this.catalog?.abort();
        this.stop();
        this.node = null;
        this.local = null;
        this.list = [];
        this.menu.replaceChildren();
        this.out.textContent = '';
        $('#clear').disabled = true;
    }
    async start(node) {
        this.reset();
        this.node = node;
        this.manual = pref('track:' + node.mediaId) || 'auto';
        this.select(this.manual);
        this.out.textContent = '检查内封轨…';
        const c = (this.catalog = new AbortController()),
            timer = setTimeout(() => c.abort(), 3000);
        let items;
        try {
            if (/^[a-f0-9]{32}$/i.test(node.mediaId))
                items = await KikoAPI.readJSON(`/lan2-cache/${node.mediaId}/tracks.json`, c.signal);
        } catch {
            /* 缓存可选 */
        } finally {
            clearTimeout(timer);
        }
        if (this.catalog !== c || this.node !== node) return;
        this.list = Array.isArray(items) ? items.filter((t) => Number.isSafeInteger(t?.id) && t.id >= 0) : [];
        this.select(this.menu.value === 'file' ? 'file' : this.manual);
        this.load();
    }
    select(key) {
        const m = this.menu;
        m.replaceChildren(new Option('自动 · 外挂优先', 'auto'), new Option('Kiko 外挂', 'external'));
        for (const t of this.list) {
            const o = new Option(
                [`#${t.id}`, t.lang, t.title, t.codec, t.default ? '默认' : ''].filter(Boolean).join(' · '),
                String(t.id),
            );
            o.disabled = !['ass', 'srt', 'ssa'].includes(t.type);
            if (o.disabled) o.text += ' · 暂不支持';
            m.add(o);
        }
        if (this.local) m.add(new Option('本地 · ' + this.local.name, 'file'));
        $('#clear').disabled = !this.local;
        m.value = key;
        if (!m.value || m.selectedOptions[0].disabled) m.value = 'auto';
    }
    choose(file) {
        if (!this.node) return;
        if (file) {
            if (file.size > 16777216 || !/\.(ass|srt|ssa)$/i.test(file.name))
                return message('请选择 16 MiB 内 ASS、SSA 或 SRT');
            this.local = file;
            this.select('file');
        } else if (this.menu.value !== 'file') {
            this.manual = this.menu.value;
            pref('track:' + this.node.mediaId, this.manual === 'auto' ? null : this.manual);
        }
        if (prefs.subtitle === 'off') {
            $('[name=subtitle]').value = prefs.subtitle = 'auto';
            pref('subtitle', 'auto');
        }
        this.load();
    }
    clear() {
        const current = this.menu.value;
        this.local = null;
        this.select(this.manual);
        if (current === 'file') this.load();
    }
    async dataFor(key, signal) {
        const id = this.node.mediaId;
        const usable = this.list.filter((t) => ['ass', 'ssa', 'srt'].includes(t.type));
        if (key === 'external') return KikoLAN.subtitle(id, signal);
        if (key === 'auto') {
            try {
                const data = await KikoLAN.subtitle(id, signal);
                if (data?.cues.length) return data;
            } catch (e) {
                if (signal.aborted || !usable.length) throw e;
            }
            const rank = (t) =>
                (t.forced ? 10 : 0) +
                (/simplified|hans|简体|简中/i.test(t.title + ' ' + t.lang)
                    ? 0
                    : /^(zho|chi|zh|cmn)\b/i.test(t.lang) || /中文|繁體|繁体|chinese/i.test(t.title)
                      ? 1
                      : t.default
                        ? 2
                        : 3);
            key = String(usable.sort((a, b) => rank(a) - rank(b))[0]?.id);
        }
        if (signal.aborted) return null;
        const t = usable.find((t) => String(t.id) === key),
            local = key === 'file' && this.local;
        if (!local && !t) return null;
        const r = local || (await fetch(`/lan2-cache/${id}/${t.id}.txt`, { signal, cache: 'no-store' }));
        if (!local && !r.ok) throw Error();
        const type = local ? local.name.split('.').pop().toLowerCase() : t.type;
        const text = KikoLAN.decode(await r.arrayBuffer()).replace(/\r\n?/g, '\n');
        return {
            type,
            text,
            cues: type === 'srt' ? KikoLAN.srt(text) : KikoLAN.assCues(text),
            origin: local ? '本地' : `内封 #${t.id}`,
        };
    }
    async load() {
        this.stop();
        if (!this.node) return;
        if (prefs.subtitle === 'off') {
            this.out.textContent = '字幕已关';
            return;
        }
        const req = (this.req = new AbortController()),
            timer = setTimeout(() => req.abort(), 15000);
        this.out.textContent = '读取中…';
        let d;
        try {
            d = await this.dataFor(this.menu.value, req.signal);
            if (req.signal.aborted) throw Error();
        } catch {
            if (req === this.req) this.out.textContent = '字幕请求失败或超时';
            return;
        } finally {
            clearTimeout(timer);
        }
        if (req !== this.req) return;
        if (!d) {
            this.out.textContent = '未找到字幕 · 可添加本地文件';
            return;
        }
        if (!d.cues.length && !/^Dialogue:/im.test(d.text)) {
            this.out.textContent = '没有可读字幕';
            return;
        }
        this.data = d;
        const title = (d.origin || 'Kiko 外挂') + ' · ' + d.type.toUpperCase();
        const text = (fallback = false) => {
            if (req !== this.req) return;
            this.engine = null;
            this.cues = d.cues.sort((a, b) => a.start - b.start);
            let end = 0;
            for (const c of this.cues) {
                end = Math.max(end, c.end);
                c.until = end;
            }
            this.out.textContent = this.cues.length
                ? title + (fallback ? ' · 已降级文字' : ' · 纯文字')
                : '没有可读字幕';
            this.style();
            this.tick();
        };
        if (d.type === 'srt' || prefs.subtitle === 'text') return text();
        this.out.textContent = title + ' · 初始化';
        try {
            this.engine = KikoLAN.renderer(this.v, d.text, prefs.delay * 1000, (ok) => {
                if (req !== this.req) return;
                if (ok) this.out.textContent = title + ' · 样式';
                else text(true);
            });
        } catch {
            text(true);
        }
    }
    style() {
        this.label.style.setProperty('--pos', prefs.pos + '%');
        $('#typeStyle').disabled = !this.cues;
        $('#styleHint').hidden = !!this.cues;
        Object.assign(this.label.style, {
            top: prefs.pos + '%',
            color: prefs.color,
            fontSize: `clamp(12px,${prefs.fontScale * 0.042}cqw,92px)`,
            webkitTextStroke: `${prefs.outline}px #111`,
        });
    }
    tick() {
        if (!this.cues) return;
        const a = this.cues,
            t = (this.v.currentTime - prefs.delay) * 1000;
        let l = 0,
            h = a.length;
        while (l < h) {
            const mid = (l + h) >> 1;
            if (a[mid].until <= t) l = mid + 1;
            else h = mid;
        }
        const active = [];
        for (; l < a.length && a[l].start <= t; l++) if (a[l].end > t) active.push(a[l].text);
        const text = active.join('\n');
        if (this.label.textContent !== text) this.label.textContent = text;
        if (!this.frame && !this.v.paused && this.v.requestVideoFrameCallback)
            this.frame = this.v.requestVideoFrameCallback(() => {
                this.frame = 0;
                this.tick();
            });
    }
}
