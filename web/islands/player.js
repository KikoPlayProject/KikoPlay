'use strict';
class KikoPlayer {
    constructor(video) {
        this.video = video;
        this.tracks = new Tracks(video);
        this.comments = new Comments(video);
        this.serial = 0;
        this.writes = new Map();
    }
    async play() {
        const s = this.session;
        if (!s) return;
        try {
            await this.video.play();
        } catch (e) {
            if (this.session === s && e.name !== 'AbortError' && !this.video.error)
                message('播放未获允许，点播放重试');
        }
    }
    toggle() {
        const v = this.video;
        if (v.error && this.session) return this.switchTo(this.session.node);
        v.paused ? this.play() : v.pause();
    }
    seek(t) {
        const v = this.video;
        if (Number.isFinite(v.duration)) v.currentTime = Math.max(0, Math.min(v.duration, t));
    }
    step(n) {
        const s = this.session,
            item = s?.node.group[s.node.group.indexOf(s.node) + n];
        if (item) this.switchTo(item);
    }
    switchTo(node, showList = false) {
        this.release();
        const v = this.video,
            ctrl = new AbortController();
        const s = (this.session = {
            node,
            ctrl,
            epoch: ++this.serial,
            last: '',
            postedAt: performance.now(),
            ready: false,
        });
        const on = (type, fn) =>
            v.addEventListener(
                type,
                () => {
                    if (s === this.session) fn();
                },
                { signal: ctrl.signal },
            );
        enter(node, showList);
        const url = new URL('/media/' + encodeURIComponent(node.mediaId), location.href).href;
        on('loadedmetadata', () => {
            if (v.currentSrc !== url || !v.readyState || s.ready) return;
            s.ready = true;
            if (node.playTimeState === 1 && node.playTime > 0 && node.playTime < v.duration)
                this.seek(node.playTime);
            v.playbackRate = prefs.rate;
            fit();
            paint();
        });
        on('timeupdate', () => {
            paint();
            if (!v.paused && performance.now() - s.postedAt >= 15000) {
                s.postedAt = performance.now();
                this.flush();
            }
        });
        on('pause', () => {
            if (v.paused && !v.ended) this.flush();
        });
        on('ended', () => {
            if (!v.ended || !s.ready) return;
            this.flush();
            if (prefs.auto) this.step(1);
        });
        on('error', () => {
            if (!v.error) return;
            this.tracks.reset();
            this.comments.reset();
            $('#failure').textContent =
                v.error.code === 2
                    ? '视频网络错误 · 点播放重试'
                    : '视频地址或编码不受支持（含部分 MKV / 音轨）· 点播放重试';
        });
        for (const type of [
            'volumechange',
            'ratechange',
            'play',
            'pause',
            'playing',
            'seeking',
            'seeked',
            'ended',
            'error',
            'waiting',
            'durationchange',
        ])
            on(type, () => {
                if (type === 'playing') $('#failure').textContent = '';
                if (type === 'play') s.postedAt = performance.now();
                if (type === 'pause' || type === 'play') wake();
                this.comments.event(type);
                this.tracks.tick();
                paint();
            });
        v.defaultPlaybackRate = prefs.rate;
        v.src = url;
        v.load();
        v.playbackRate = prefs.rate;
        this.tracks.start(node);
        this.comments.start(node);
        this.play();
    }
    flush(final = false) {
        const s = this.session,
            v = this.video;
        if (!s?.ready || !Number.isFinite(v.duration) || v.error || v.seeking) return;
        const playTime = v.ended ? 0 : v.currentTime;
        const playTimeState =
            v.ended || (v.duration > 15 && playTime >= v.duration - 15) ? 2 : playTime > 15 ? 1 : 0;
        const token = playTimeState + ':' + Math.floor(playTime * 10);
        if (!playTimeState || token === s.last) return;
        s.last = token;
        const mediaId = s.node.mediaId,
            body = JSON.stringify({ mediaId, playTime, playTimeState });
        remember(s.node, playTime, playTimeState, v.duration);
        const post = async () => {
            const ctrl = new AbortController(),
                timer = setTimeout(() => ctrl.abort(), 6000);
            try {
                const r = await fetch('/api/updateTime', {
                    method: 'POST',
                    body,
                    headers: { 'Content-Type': 'application/json' },
                    keepalive: true,
                    signal: ctrl.signal,
                });
                if (!r.ok) throw Error();
            } catch {
                if (s.last === token) {
                    s.last = '';
                    if (this.session === s) message('进度未同步到电脑');
                }
            } finally {
                clearTimeout(timer);
            }
        };
        const prev = this.writes.get(mediaId);
        if (
            final &&
            !prev &&
            navigator.sendBeacon?.('/api/updateTime', new Blob([body], { type: 'application/json' }))
        )
            return;
        const task = prev ? prev.then(post) : post();
        this.writes.set(mediaId, task);
        task.finally(() => {
            if (this.writes.get(mediaId) === task) this.writes.delete(mediaId);
        });
    }
    release(final = false) {
        cancelGesture();
        this.flush(final);
        this.session?.ctrl.abort();
        this.session = null;
        this.tracks.reset();
        this.comments.reset();
        const v = this.video;
        v.pause();
        v.removeAttribute('src');
        v.load();
        $('#failure').textContent = '';
    }
}
