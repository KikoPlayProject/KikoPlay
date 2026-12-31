'use strict';
/* global $,prefs,KikoLAN,clock,ui,pref,message */
// Load this same versioned script as a disposable worker. Never evaluate user regex on the UI thread.
const rulesScript = typeof document === 'undefined' ? null : document.currentScript.src;
if (!rulesScript)
    self.onmessage = ({ data: { source, texts } }) => {
        const tests = [];
        for (const [i, line] of source.split('\n').entries()) {
            if (!line.trim()) continue;
            try {
                tests.push(new RegExp(line.trim(), 'iu'));
            } catch {
                return self.postMessage({ error: `第 ${i + 1} 行正则无效` });
            }
        }
        const mask = new Uint8Array(texts.length);
        for (let i = 0; i < texts.length; i++) mask[i] = tests.some((re) => re.test(texts[i]));
        self.postMessage({ mask }, [mask.buffer]);
    };
class Comments {
    constructor(video) {
        this.v = video;
        this.layer = $('#bullets');
        this.rows = [];
        this.lanes = [];
        this.rules = pref('dmRules') || '';
        this.blocked = new Set();
        const box = $('#dmrules');
        box.value = this.rules;
        box.addEventListener('input', () => {
            if (this.saving) this.stopRules();
            this.hint(box.value === this.rules ? '' : '修改待应用');
        });
        $('#dmquery').addEventListener('input', () => {
            clearTimeout(this.searchTimer);
            this.searchTimer = setTimeout(() => this.list(), 90);
        });
    }
    hint(error = '') {
        const label = $('#dmhint');
        label.textContent = error || this.warning || `已屏蔽 ${this.blocked.size} 条 · 列表保留原文`;
        label.classList.toggle('problem', !!(error || this.warning));
    }
    stopRules() {
        clearTimeout(this.timer);
        this.worker?.terminate();
        this.worker = null;
        this.saving = false;
    }
    filter(source, save) {
        if (save && (this.loading || this.checking)) return this.hint('弹幕加载中，请稍后应用');
        if (!source.trim()) source = '';
        this.stopRules();
        const finish = ({ mask, error }) => {
            this.stopRules();
            this.checking = false;
            if (error) {
                if (save) return this.hint(error + '，未更改原规则');
                this.warning = error + '，本集未屏蔽';
                message(this.warning);
            } else {
                this.warning = '';
                this.blocked.clear();
                mask?.forEach((hit, i) => {
                    if (hit) this.blocked.add(this.rows[i]);
                });
                if (save) {
                    this.rules = source;
                    $('#dmrules').value = source;
                    if (pref('dmRules', source || null) === null)
                        this.warning = '已应用，仅本次有效：无法写入本机存储';
                }
            }
            this.hint();
            this.list();
            this.reflow();
        };
        if (!source) return finish({});
        const lines = source.split('\n');
        if (source.length > 4096 || lines.length > 32 || lines.some((x) => x.length > 160))
            return finish({ error: '最多 32 行，每行 160 字符，总长 4096' });
        $('#dmhint').textContent = '正在检查规则…';
        this.saving = save;
        try {
            const w = (this.worker = new Worker(rulesScript));
            const done = (data) => {
                if (w === this.worker) finish(data);
            };
            w.onmessage = (e) => done(e.data);
            w.onerror = (e) => {
                e.preventDefault();
                done({ error: '浏览器无法执行规则' });
            };
            this.timer = setTimeout(() => done({ error: '匹配超时，请简化正则' }), 1200);
            w.postMessage({ source, texts: this.rows.map((r) => r[4]) });
        } catch {
            finish({ error: '浏览器不支持规则处理' });
        }
    }
    reset() {
        this.req?.abort();
        this.req = null;
        this.node = null;
        this.waiting = false;
        this.rows = [];
        this.name = '';
        this.stopRules();
        this.blocked.clear();
        this.checking = this.loading = false;
        this.warning = '';
        clearTimeout(this.searchTimer);
        $('#dmquery').value = '';
        $('#dmrules').value = this.rules;
        this.hint();
        this.sample = false;
        this.clear();
        this.list();
        this.preview();
    }
    async start(node) {
        this.reset();
        if (!node) return;
        this.node = node;
        const req = (this.req = new AbortController()),
            timer = setTimeout(() => req.abort(), 15000);
        this.loading = true;
        this.name = '弹幕加载中';
        this.list();
        let result;
        try {
            result = await KikoLAN.danmaku(node, prefs.source, req.signal);
        } catch {
            result = { name: '弹幕请求失败或超时', rows: [] };
        } finally {
            clearTimeout(timer);
        }
        if (req !== this.req) return;
        this.loading = false;
        this.rows = result.rows;
        this.name = result.name;
        this.checking = !!this.rules;
        this.filter(this.rules, false);
    }
    list(more = false) {
        $('#dmstate').textContent = this.name + (this.rows.length ? ` · ${this.rows.length} 条` : '');
        const box = $('#entries'),
            query = $('#dmquery').value.trim().toLowerCase();
        if (!more || query !== this.query) {
            this.query = query;
            box.replaceChildren();
            this.offset = 0;
            this.matches = query
                ? this.rows.filter(
                      (r) =>
                          r[4].toLowerCase().includes(query) ||
                          String(r[3] ?? '')
                              .toLowerCase()
                              .includes(query),
                  )
                : this.rows;
            $('#dmcount').textContent =
                `${this.name || ''} · ${this.matches.length} / ${this.rows.length} 条`;
        }
        for (const row of this.matches.slice(this.offset, this.offset + 80)) {
            const [time, , color, user, text] = row;
            const b = document.createElement('button');
            b.type = 'button';
            b.textContent = clock(time) + '　' + text;
            b.title = String(user ?? '');
            b.dataset.jump = String(time);
            if (this.blocked.has(row)) {
                b.className = 'filtered';
                b.textContent = '已屏蔽 · ' + b.textContent;
            }
            b.style.borderLeftColor = '#' + color.toString(16).padStart(6, '0');
            box.append(b);
            this.offset++;
        }
        $('#more').hidden = this.offset >= this.matches.length;
    }
    clear() {
        cancelAnimationFrame(this.raf);
        this.raf = 0;
        this.lanes = [];
        for (const anim of this.layer.getAnimations({ subtree: true })) anim.cancel();
        this.layer.replaceChildren();
    }
    style() {
        const p = prefs,
            el = this.layer;
        Object.assign(el.style, {
            font: `${p.bold ? 700 : 400} ${p.size}px/1.3 "${p.font}",sans-serif`,
            opacity: p.opacity / 100,
            height: Math.min(p.area, p.protect ? 80 : 100) + '%',
            textShadow: p.glow ? '0 0 5px #000' : '0 1px 2px #000',
            webkitTextStroke: p.stroke / 60 + 'px #000',
        });
    }
    duration(type) {
        return (type ? 6 : 1800 / prefs.speed) / prefs.dmRate;
    }
    after(t) {
        let l = 0,
            h = this.rows.length;
        while (l < h) {
            const mid = (h + l) >>> 1;
            if (this.rows[mid][0] <= t) l = mid + 1;
            else h = mid;
        }
        return l;
    }
    liveDuration(row, now) {
        const [time, type] = row,
            p = prefs,
            duration = this.duration(type);
        return now - time < duration && !this.blocked.has(row) && ![p.noRoll, p.noTop, p.noBottom][type]
            ? duration
            : 0;
    }
    reflow() {
        this.clear();
        this.style();
        const t = this.v.currentTime;
        // Expired or filtered rows must not consume the density budget for this frame.
        this.index = this.after(t);
        if (!this.checking && !prefs.hide && !this.v.seeking && this.layer.clientWidth) {
            const start = this.after(t - Math.max(this.duration(0), this.duration(1))),
                live = [];
            for (let i = this.index - 1; i >= start && live.length < 512; i--) {
                const row = this.rows[i];
                if (this.liveDuration(row, t)) live.push(row);
            }
            for (let i = live.length - 1; i >= 0; i--) this.draw(live[i], t);
        }
        this.preview();
        this.run();
    }
    preview() {
        const btn = $('[data-do=sample]');
        const type = [prefs.noRoll, prefs.noTop, prefs.noBottom].indexOf(false);
        btn.hidden = !(
            ui.panel === 'dm' &&
            this.node &&
            !this.loading &&
            !this.checking &&
            this.v.paused &&
            !this.v.seeking &&
            !prefs.hide &&
            prefs.source !== 'off' &&
            type >= 0 &&
            !this.layer.childElementCount
        );
        $('#sampleSlot').hidden = !(ui.panel === 'dm' && this.v.paused && this.node);
        $('#sampleInfo').hidden = !btn.hidden;
        $('#sampleInfo').textContent =
            this.loading || this.checking
                ? '正在加载弹幕'
                : prefs.hide || prefs.source === 'off' || type < 0
                  ? '弹幕显示已关闭'
                  : '已暂停 · 可对照画面调整';
        if (btn.hidden) this.sample = false;
        btn.textContent = this.sample ? '收起样例' : '此刻无弹幕 · 预览样例';
        if (!this.sample) return;
        const b = document.createElement('span');
        b.textContent = '样例 · 弹幕效果';
        b.className = 'sample';
        b.style.top =
            (type === 2 ? Math.max(0, this.layer.clientHeight - Math.ceil(prefs.size * 1.3)) : 0) + 'px';
        this.layer.append(b);
    }
    event(type) {
        if (type === 'seeking' || type === 'play') {
            this.sample = false;
            if (type === 'seeking') this.clear();
            else this.layer.querySelector('.sample')?.remove();
            this.preview();
            return;
        }
        if (type === 'waiting') this.waiting = true;
        if (type === 'playing' || type === 'seeked') this.waiting = false;
        if (['playing', 'pause', 'waiting', 'ended', 'seeked'].includes(type)) return this.reflow();
        if (type === 'ratechange')
            for (const anim of this.layer.getAnimations({ subtree: true }))
                anim.playbackRate = this.v.playbackRate;
    }
    run() {
        if (
            this.checking ||
            this.raf ||
            prefs.hide ||
            this.v.paused ||
            this.v.seeking ||
            this.waiting ||
            this.index >= this.rows.length
        )
            return;
        this.raf = requestAnimationFrame(() => {
            this.raf = 0;
            const t = this.v.currentTime;
            if (this.v.paused || this.waiting) return;
            let budget = 80;
            while (this.index < this.rows.length && this.rows[this.index][0] <= t) {
                if (!budget--) {
                    this.index = this.after(t);
                    break;
                }
                const item = this.rows[this.index++];
                if (item[0] >= t - 0.35) this.draw(item, t);
            }
            this.run();
        });
    }
    draw(row, now) {
        const [time, type, color, , text] = row,
            p = prefs,
            el = this.layer;
        const duration = this.liveDuration(row, now),
            elapsed = now - time;
        if (!duration) return;
        const line = Math.ceil(p.size * 1.3),
            count = Math.max(1, Math.floor(el.clientHeight / line));
        let lane = type === 2 ? count - 1 : 0;
        for (let i = 0; i < count && (this.lanes[lane] || 0) > time; i++) lane += type === 2 ? -1 : 1;
        if (lane < 0 || lane >= count) return;
        const b = document.createElement('span');
        b.textContent = text;
        b.style.color = '#' + color.toString(16).padStart(6, '0');
        b.style.top = lane * line + 'px';
        el.append(b);

        const track = type
            ? ['translateX(-50%)', 'translateX(-50%)']
            : [`translateX(${el.clientWidth}px)`, 'translateX(-100%)'];
        b.style.left = type ? '50%' : '0';
        const anim = b.animate({ transform: track }, { duration: duration * 1000, fill: 'both' });
        anim.playbackRate = this.v.playbackRate;
        if (this.v.paused || this.waiting) anim.pause();
        anim.currentTime = elapsed * 1000;
        anim.onfinish = () => b.remove();
        this.lanes[lane] =
            time + (type ? duration : (duration * (b.offsetWidth + 30)) / (el.clientWidth + b.offsetWidth));
    }
}
