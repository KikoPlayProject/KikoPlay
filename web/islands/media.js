const KikoAPI = {
    async readJSON(url, signal) {
        const res = await fetch(url, { signal, cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        return res.json();
    },
    getSubtitle(mediaId, signal) {
        return this.readJSON('/api/subtitle?id=' + encodeURIComponent(mediaId), signal);
    },
    getDanmakuV3(pool, signal) {
        return this.readJSON('/api/danmu/v3/?id=' + encodeURIComponent(pool), signal);
    },
    getDanmakuLocal(id, signal) {
        return this.readJSON('/api/danmu/local/?mediaId=' + encodeURIComponent(id), signal);
    },

    getSubtitleUrl(format, id) {
        return `/sub/${format}/${encodeURIComponent(id)}`;
    },
};
/* global KikoAPI */
window.KikoLAN = (() => {
    const asset = (name) => new URL('js/lan-lib/' + name, document.baseURI).href;
    const escape = (value) =>
        String(value).replace(
            /[&<>"']/g,
            (ch) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[ch],
        );
    const clock = (value) => {
        const m = String(value)
            .trim()
            .match(/^(?:(\d{1,3}):)?([0-5]?\d):([0-5]?\d)[,.](\d{1,3})$/);
        return m
            ? ((Number(m[1] || 0) * 60 + Number(m[2])) * 60 + Number(m[3])) * 1000 +
                  Number(m[4].padEnd(3, '0'))
            : NaN;
    };
    const cue = (start, end, text) =>
        Number.isFinite(start) && end > start && text.trim() ? { start, end, text } : null;
    function srt(text) {
        return text
            .trim()
            .split(/\n[\t ]*\n+/)
            .map((block) => {
                const lines = block.split('\n');
                const i = /^\s*\d+\s*$/.test(lines[0]) ? 1 : 0;
                const match = (lines[i] || '').match(/^\s*(\S+)\s+-->\s+(\S+)/);
                return match && cue(clock(match[1]), clock(match[2]), lines.slice(i + 1).join('\n'));
            })
            .filter(Boolean);
    }
    function assText(text) {
        let drawing = false;
        return text
            .split(/(\{[^}]*\})/)
            .map((part) => {
                if (!part.startsWith('{')) return drawing ? '' : part;
                for (const m of part.matchAll(/\\p(\d+)/g)) drawing = Number(m[1]) > 0;
                if (/\\r(?:[^\\}]*)/.test(part) && !/\\p\d+/.test(part)) drawing = false;
                return '';
            })
            .join('')
            .replace(/\\[Nn]/g, '\n')
            .replace(/\\h/g, '\u00a0');
    }
    function assCues(text) {
        let events = false,
            format = [];
        const cues = [];
        for (const line of text.split('\n')) {
            if (/^\s*\[/.test(line)) {
                events = /^\s*\[Events\]\s*$/i.test(line);
                continue;
            }
            if (!events) continue;
            if (/^\s*Format:/i.test(line)) {
                format = line
                    .split(':')[1]
                    .toLowerCase()
                    .split(',')
                    .map((s) => s.trim());
                continue;
            }
            if (!/^\s*Dialogue:/i.test(line) || format[format.length - 1] !== 'text') continue;
            const fields = line.slice(line.indexOf(':') + 1).split(',');
            const row = cue(
                clock(fields[format.indexOf('start')]),
                clock(fields[format.indexOf('end')]),
                assText(fields.slice(format.length - 1).join(',')),
            );
            if (row) cues.push(row);
        }
        return cues;
    }
    function normalize(rows) {
        if (!Array.isArray(rows)) return [];
        return rows
            .filter(
                (r) =>
                    Array.isArray(r) &&
                    Number.isFinite(r[0]) &&
                    r[0] >= 0 &&
                    typeof r[4] === 'string' &&
                    r[4].trim(),
            )
            .map(([time, type, color, sender, text]) => [
                time,
                [0, 1, 2].includes(type) ? type : 0,
                Number.isInteger(color) && color >= 0 && color <= 0xffffff ? color : 0xffffff,
                sender,
                text,
            ])
            .sort((a, b) => a[0] - b[0]);
    }
    async function danmaku(node, source, signal) {
        let failed = false;
        if (source === 'off') return { name: '关闭', rows: [] };
        if (node.danmuPool && source !== 'local') {
            const pool = new AbortController();
            const cancel = () => pool.abort();
            signal.addEventListener('abort', cancel, { once: true });
            const timer = setTimeout(cancel, 5000);
            try {
                const rows = normalize((await KikoAPI.getDanmakuV3(node.danmuPool, pool.signal)).data);
                if (rows.length) return { name: '弹幕池', rows };
            } catch (e) {
                if (signal.aborted) throw e;
                failed = true;
            } finally {
                clearTimeout(timer);
                signal.removeEventListener('abort', cancel);
            }
        }
        try {
            const rows = normalize((await KikoAPI.getDanmakuLocal(node.mediaId, signal)).comment);
            if (rows.length) return { name: '本地 XML', rows };
        } catch (e) {
            if (signal.aborted) throw e;
            failed = true;
        }
        return { name: failed ? '弹幕接口加载失败' : '没有可用弹幕', rows: [] };
    }
    function decode(data) {
        const bytes = new Uint8Array(data);
        if (bytes[0] === 0xff && bytes[1] === 0xfe) return new TextDecoder('utf-16le').decode(bytes);
        if (bytes[0] === 0xfe && bytes[1] === 0xff) return new TextDecoder('utf-16be').decode(bytes);
        try {
            return new TextDecoder('utf-8', { fatal: true }).decode(bytes);
        } catch {
            return new TextDecoder('gb18030').decode(bytes);
        }
    }
    async function subtitle(mediaId, signal) {
        const info = await KikoAPI.getSubtitle(mediaId, signal);
        const type = String(info.type || '').toLowerCase();
        if (!type) return null;
        if (!['srt', 'ass', 'ssa'].includes(type)) throw new Error('不支持的字幕格式');
        const res = await fetch(KikoAPI.getSubtitleUrl(type, mediaId), { signal });
        if (!res.ok) throw new Error('字幕 HTTP ' + res.status);
        const text = decode(await res.arrayBuffer()).replace(/\r\n?/g, '\n');
        return { type, text, cues: type === 'srt' ? srt(text) : assCues(text) };
    }
    function renderer(video, text, delay, onState) {
        let current,
            stopped = false;
        if (!window.WebAssembly || !window.Worker || !window.SubtitlesOctopus)
            throw new Error('ASS 渲染器不可用');
        const stop = () => {
            if (stopped) return;
            stopped = true;
            clearTimeout(timer);
            if (!current || !current.worker) return;
            current.worker.removeEventListener('message', probe);
            current.worker.removeEventListener('error', fail, true);
            current.dispose();
        };
        const fail = (event) => {
            if (event) {
                event.preventDefault();
                event.stopImmediatePropagation();
            }
            if (stopped) return;
            stop();
            onState(false);
        };
        // Worker-init alone does not guarantee that libass has parsed the track.
        const probe = ({ data }) => {
            if (stopped) return;
            if (data.target === 'ready') current.worker.postMessage({ target: 'get-styles' });
            if (data.target !== 'get-styles') return;
            if (!data.styles || !data.styles.length) return fail();
            clearTimeout(timer);
            current.worker.removeEventListener('message', probe);
            current.setIsPaused(video.paused, video.currentTime + current.timeOffset);
            onState(true);
        };
        const timer = setTimeout(fail, 12000);
        try {
            current = new window.SubtitlesOctopus({
                video,
                subContent: text,
                workerUrl: asset('subtitles-octopus-worker.js'),
                fallbackFont: asset('han.otf'),
                timeOffset: -delay / 1000,
                targetFps: 24,
                maxRenderHeight: 720,
            });
            const resize = current.resize.bind(current);
            current.resize = (...args) => {
                if (!stopped && current.worker) resize(...args);
            };
            // Octopus 4.1.0 disposes and rethrows by default. Own this worker's failure path.
            current.worker.removeEventListener('error', current.workerError);
            current.worker.addEventListener('error', fail, true);
            current.worker.addEventListener('message', probe);
        } catch (e) {
            stop();
            throw e;
        }
        return {
            stop,
            delay(ms) {
                if (stopped) return;
                current.timeOffset = -ms / 1000;
                current.setCurrentTime(video.currentTime + current.timeOffset);
            },
        };
    }
    return { danmaku, subtitle, renderer, decode, escape, srt, assCues, normalize };
})();
