'use strict';
/* global $,stage,video,player,prefs,setPref,layout,message,openPane,leave,ui */
const HOLD_MS = 400;
let idleTimer,
    tapTimer,
    holdTimer,
    point,
    lastTap,
    loan,
    right,
    dragging = false,
    fullRevision = 0;
function armHold(press) {
    if (!prefs.hold) return;
    holdTimer = setTimeout(() => {
        if (
            (press !== point && press !== right) ||
            !player.session ||
            !prefs.hold ||
            video.paused ||
            video.seeking ||
            video.ended ||
            video.error
        )
            return;
        const original = video.playbackRate,
            target = prefs.holdRate;
        if (!(original > 0 && target > original)) return;
        lastTap = null;
        loan = { original, target };
        clearTimeout(idleTimer);
        video.playbackRate = target;
        $('.boost').textContent = '▶▶  ' + target + '×';
        stage.classList.add('holding');
    }, HOLD_MS);
}
function immersive() {
    return ui.max && !ui.panel && !ui.dock;
}
function wake() {
    clearTimeout(idleTimer);
    stage.classList.remove('idle');
    if (immersive() && !video.paused && !dragging && !loan)
        idleTimer = setTimeout(() => {
            if (!dragging && !stage.querySelector('button:focus-visible,input:focus-visible'))
                stage.classList.add('idle');
        }, 2450);
}
function cancelGesture(keepTap = false) {
    clearTimeout(holdTimer);
    point = right = null;
    if (!keepTap) {
        lastTap = null;
        clearTimeout(tapTimer);
    }
    const old = loan;
    loan = null;
    stage.classList.remove('holding');
    if (old) {
        if (old.target > old.original && video.playbackRate === old.target) video.playbackRate = old.original;
        wake();
    }
}
function endFull() {
    ++fullRevision;
    cancelGesture();
    ui.max = false;
    try {
        screen.orientation?.unlock?.();
    } catch {
        /* 系统管理方向 */
    }
    if (document.fullscreenElement === stage)
        document.exitFullscreen().catch(() => {
            if (document.fullscreenElement === stage) fullChanged();
        });
    layout();
    $('.player').scrollTop = ui.scroll || 0;
    $('[data-do=full]')?.focus({ preventScroll: true });
}
async function fullChanged() {
    if (document.fullscreenElement !== stage) {
        if (ui.max) endFull();
        return;
    }
    if (!player.session) {
        endFull();
        return;
    }
    const rev = ++fullRevision;
    ui.max = true;
    layout();
    try {
        await screen.orientation.lock('landscape');
        if (rev !== fullRevision && !ui.max) screen.orientation.unlock();
    } catch {
        if (rev === fullRevision && stage.clientWidth < stage.clientHeight) message('请手动旋转屏幕');
    }
}
async function toggleFull() {
    if (ui.max) return endFull();
    ui.scroll = $('.player').scrollTop;
    openPane('');
    $('.player').scrollTop = 0;
    const rev = ++fullRevision;
    try {
        await stage.requestFullscreen();
    } catch {
        if (rev !== fullRevision || !player.session) return;
        ui.max = true;
        layout();
        message('已铺满网页，可手动旋转');
    }
}
function bindGestures() {
    const movie = $('.movie');
    document.addEventListener('fullscreenchange', fullChanged);
    stage.addEventListener('focusin', (e) => {
        if (e.target !== movie || (movie.matches(':focus-visible') && !point)) wake();
    });
    stage.addEventListener('pointermove', (e) => {
        if (point && Math.hypot(e.clientX - point.x, e.clientY - point.y) > 12) cancelGesture();
        if (e.pointerType === 'mouse' && !point && (e.movementX || e.movementY)) wake();
    });
    document.addEventListener(
        'pointerdown',
        (e) => {
            if (!e.isPrimary || point || e.button !== 0) {
                cancelGesture();
                return;
            }
            if (right) cancelGesture();
            if (e.target !== movie) {
                dragging = !!e.target.closest('input,button,select');
                cancelGesture();
                wake();
                return;
            }
            if (immersive()) e.preventDefault();
            movie.setPointerCapture(e.pointerId);
            const p = (point = {
                x: e.clientX,
                y: e.clientY,
                id: e.pointerId,
                t: performance.now(),
                mouse: e.pointerType === 'mouse',
            });
            clearTimeout(tapTimer);
            if (!p.mouse || immersive()) armHold(p);
        },
        true,
    );
    document.addEventListener('pointerup', (e) => {
        if (dragging) {
            dragging = false;
            wake();
        }
        const p = point;
        if (!p || p.id !== e.pointerId) return;
        const now = performance.now();
        if (loan || now - p.t >= HOLD_MS || Math.hypot(e.clientX - p.x, e.clientY - p.y) > 12)
            return cancelGesture();
        if (p.mouse) {
            cancelGesture();
            player.toggle();
            wake();
            return;
        }
        cancelGesture(true);
        if (lastTap && now - lastTap.t < 315 && Math.hypot(p.x - lastTap.x, p.y - lastTap.y) < 38) {
            lastTap = null;
            player.toggle();
            wake();
            return;
        }
        lastTap = { ...p, t: now };
        tapTimer = setTimeout(() => {
            lastTap = null;
            if (ui.panel || ui.dock) openPane('');
            else if (stage.classList.contains('idle')) wake();
            else {
                clearTimeout(idleTimer);
                stage.classList.add('idle');
            }
        }, 320);
    });
    const reset = () => {
        dragging = false;
        cancelGesture();
    };
    movie.addEventListener('lostpointercapture', () => {
        if (point) reset();
    });
    movie.addEventListener('contextmenu', (e) => {
        if (immersive() || (prefs.hold && point && !point.mouse)) e.preventDefault();
    });
    document.addEventListener('pointercancel', reset);
    window.addEventListener('blur', reset);
    document.addEventListener('visibilitychange', () => {
        if (document.hidden) {
            reset();
            player.flush(true);
        }
    });
    window.addEventListener('pagehide', () => {
        reset();
        player.release(true);
    });
    window.addEventListener('pageshow', (e) => {
        if (e.persisted) leave();
    });
    for (const type of ['pause', 'seeking', 'ended', 'error', 'emptied']) video.addEventListener(type, reset);
    video.addEventListener('ratechange', () => {
        if (loan && video.playbackRate !== loan.target) reset();
    });
    let ownedRight = false;
    const editing = (e) => e.target.closest?.('input,select,textarea,[contenteditable]');
    const plain = (e) => !e.altKey && !e.metaKey && !e.ctrlKey && !e.shiftKey && !e.isComposing;
    document.addEventListener('focusin', (e) => {
        if (right && editing(e)) cancelGesture();
    });
    document.addEventListener('keyup', (e) => {
        if (e.key !== 'ArrowRight') return;
        ownedRight = false;
        if (!right) return;
        const short = !loan && performance.now() - right.t < HOLD_MS && plain(e) && !editing(e);
        cancelGesture();
        e.preventDefault();
        if (short && player.session) player.seek(video.currentTime + 5);
    });
    document.addEventListener('keydown', (e) => {
        if (e.key === 'ArrowRight') {
            if (e.repeat && ownedRight) {
                e.preventDefault();
                return;
            }
            if (!e.repeat) ownedRight = false;
        }
        if (right && (!plain(e) || e.key !== 'ArrowRight')) cancelGesture();
        if (!player.session || e.altKey || e.metaKey || e.ctrlKey || e.isComposing) return;
        if (e.key === 'Escape') {
            if (ui.panel || ui.dock) openPane('');
            else if (ui.max) endFull();
            else leave();
            return;
        }
        if (editing(e) || (e.key === ' ' && e.target.closest?.('button'))) return;
        if (e.key === 'ArrowRight' && prefs.hold) {
            if (!plain(e)) return;
            e.preventDefault();
            // Ignore OS repeat even after focus loss, seek or episode change cancels the pending press.
            if (e.repeat || point || dragging) return;
            cancelGesture();
            wake();
            ownedRight = true;
            right = { t: performance.now() };
            armHold(right);
            return;
        }
        switch (e.key) {
            case ' ':
                if (!e.repeat) player.toggle();
                break;
            case 'ArrowRight':
            case 'ArrowLeft':
                player.seek(video.currentTime + (e.key === 'ArrowRight' ? 5 : -5));
                break;
            case 'ArrowUp':
            case 'ArrowDown':
                setPref(
                    'volume',
                    Math.min(
                        100,
                        Math.max(0, Math.round(video.volume * 100) + (e.key === 'ArrowUp' ? 5 : -5)),
                    ),
                );
                break;
            case 'f':
            case 'F':
                if (!e.repeat) toggleFull();
                break;
            case 'm':
            case 'M':
                if (!e.repeat) video.muted = !video.muted;
                break;
            default:
                return;
        }
        wake();
        e.preventDefault();
    });
}
