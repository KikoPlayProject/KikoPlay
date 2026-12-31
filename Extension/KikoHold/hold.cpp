// SPDX-License-Identifier: GPL-3.0-or-later
// KikoPlay 2.2.0 / Qt 6.6.3 MSVC. No host-private ABI, no global listener.
#include <QtWidgets>
#include <memory>
#include <mutex>
#include <atomic>
#include <QtCore/qt_windows.h>
#define MPV_CPLUGIN_DYNAMIC_SYM
#include <mpv/client.h>
#include "binding.h"
#include "tracks.h"
namespace
{
// Only the mpv worker reads/writes properties. GUI publishes the latest intent.
struct Shared {
    // Read once on the plugin thread, before publishing the shared state.
    const bool preferSimplified =
        QSettings(tracks::prefs(), QSettings::IniFormat).value("preferSimplified", false).toBool();
    std::atomic<unsigned> epoch{1};
    std::atomic<bool> ready{false};
    std::atomic<double> shown{0};
    std::mutex mutex;
    mpv_handle *wake = nullptr;
    tracks::Choice file, pending;
    void save(int index)
    {
        if (!preferSimplified)
            return;
        std::lock_guard lock(mutex);
        if (!wake || file.file.isEmpty())
            return;
        pending = file;
        pending.index = index;
        mpv_wakeup(wake);
    }
    void flush()
    {
        tracks::Choice c;
        {
            std::lock_guard lock(mutex);
            std::swap(c, pending);
        }
        if (!c.file.isEmpty())
            tracks::manual(c);
    }
    unsigned wanted = 0, generation = 0;
    double target = 0;
    void request(unsigned id, unsigned gen, double rate)
    {
        std::lock_guard lock(mutex);
        wanted = id;
        generation = gen;
        target = rate;
        if (wake)
            mpv_wakeup(wake);
    }
};
using Link = std::shared_ptr<Shared>;
struct Worker {
    mpv_handle *h;
    Link link;
    double prior = 0, target = 0;
    unsigned owned = 0;
    bool loaded = false, paused = true, eof = false;
    double speed()
    {
        double v = 0;
        return mpv_get_property(h, "speed", MPV_FORMAT_DOUBLE, &v) < 0 ? 0 : v;
    }
    bool off(const char *k)
    {
        int v = 1;
        return mpv_get_property(h, k, MPV_FORMAT_FLAG, &v) >= 0 && !v;
    }
    void release()
    {
        if (!owned)
            return;
        owned = 0;
        link->shown = 0;
        if (prior < target && qFuzzyCompare(speed(), target))
            mpv_set_property(h, "speed", MPV_FORMAT_DOUBLE, &prior);
    }
    void cancel()
    {
        link->ready = false;
        ++link->epoch;
        release();
    }
    void apply()
    {
        unsigned id, gen;
        double rate;
        {
            std::lock_guard lock(link->mutex);
            id = link->wanted;
            gen = link->generation;
            rate = link->target;
        }
        if (owned && (id != owned || gen != link->epoch))
            release();
        if (!id || owned || gen != link->epoch || !link->ready)
            return;
        prior = speed();
        target = qMax(prior, rate);
        if (!(prior > 0) || !off("pause") || !off("idle-active") || !off("eof-reached") ||
            (prior < target && mpv_set_property(h, "speed", MPV_FORMAT_DOUBLE, &target) < 0)) {
            ++link->epoch;
            return;
        }
        owned = id;
        link->shown = target;
    }
    void run()
    {
        mpv_observe_property(h, 1, "pause", MPV_FORMAT_FLAG);
        mpv_observe_property(h, 2, "eof-reached", MPV_FORMAT_FLAG);
        mpv_observe_property(h, 3, "speed", MPV_FORMAT_DOUBLE);
        if (link->preferSimplified && mpv_hook_add && mpv_hook_continue && mpv_get_property_string &&
            mpv_set_property_string && mpv_free)
            mpv_hook_add(h, 4, "on_preloaded", 50);
        for (;;) {
            auto e = mpv_wait_event(h, -1);
            link->flush();
            switch (e->event_id) {
            case MPV_EVENT_SHUTDOWN: {
                cancel();
                std::lock_guard lock(link->mutex);
                link->wake = nullptr;
                return;
            }
            case MPV_EVENT_START_FILE:
            case MPV_EVENT_END_FILE: {
                loaded = false;
                cancel();
                std::lock_guard lock(link->mutex);
                link->file = {};
                break;
            }
            case MPV_EVENT_HOOK: {
                const auto id = static_cast<mpv_event_hook *>(e->data)->id;
                try {
                    auto token = tracks::preload(h);
                    std::lock_guard lock(link->mutex);
                    link->file = token;
                } catch (...) {
                }
                mpv_hook_continue(h, id);
                break;
            }
            case MPV_EVENT_FILE_LOADED:
                loaded = true;
                break;
            case MPV_EVENT_PROPERTY_CHANGE: {
                auto p = static_cast<mpv_event_property *>(e->data);
                if (e->reply_userdata == 3) {
                    if (owned && !qFuzzyCompare(speed(), target)) {
                        owned = 0;
                        link->shown = 0;
                        ++link->epoch;
                    }
                } else {
                    bool stopped =
                        p->format != MPV_FORMAT_FLAG || !p->data || *static_cast<int *>(p->data);
                    (e->reply_userdata == 1 ? paused : eof) = stopped;
                    if (stopped)
                        cancel();
                }
                break;
            }
            case MPV_EVENT_QUEUE_OVERFLOW:
                loaded = false;
                cancel();
                break;
            default:
                break;
            }
            link->ready = loaded && !paused && !eof;
            apply();
        }
    }
};

class Gesture final : public QObject
{
    Q_OBJECT
  private:
    Link link;
    QWidget *player;
    QPointer<QLabel> badge;
    QPointer<QStackedWidget> menu;
    QSettings prefs{tracks::prefs(), QSettings::IniFormat};
    QTimer delay, guard;
    QElapsedTimer age;
    QPoint origin;
    enum Source { Idle, Key, Mouse } owner = Idle;
    bool enabled = true, mini = false, replaying = false, heldKey = false, swallowMouse = false,
         physical = false, submitted = false;
    double rate = 2;
    unsigned gen = 0, seq = 0;
    bool valid() const
    {
        return enabled && !mini && player->isVisible() && player->isActiveWindow() &&
               !QApplication::activeModalWidget() && !QApplication::activePopupWidget() && link->ready &&
               (!menu || !menu->isVisible());
    }
    bool keyFocus() const
    {
        auto f = QApplication::focusWidget();
        return f == player || (f && player->isAncestorOf(f) && f->inherits("MPVPlayer"));
    }
    bool surface(QWidget *w) const
    {
        for (; w && w != player; w = w->parentWidget()) {
            auto name = w->objectName();
            if (w->inherits("OptionMenu") || name == "widgetPlayControl" || name == "widgetPlayInfo" ||
                name == "widgetPlayerSidePanel")
                return true;
        }
        return false;
    }
    bool picture(QWidget *w) const
    {
        if (surface(w))
            return false;
        for (; w && w != player; w = w->parentWidget())
            if (qobject_cast<QAbstractButton *>(w) || qobject_cast<QAbstractItemView *>(w) ||
                qobject_cast<QAbstractSlider *>(w) || qobject_cast<QLineEdit *>(w))
                return false;
        for (auto m : player->findChildren<QStackedWidget *>())
            if (m->inherits("OptionMenu") && m->isVisible())
                return false;
        return true;
    }
    void stop()
    {
        if (owner == Mouse)
            swallowMouse = true;
        delay.stop();
        guard.stop();
        if (badge)
            badge->hide();
        if (submitted)
            link->request(0, 0, 0);
        submitted = false;
        owner = Idle;
    }
    void arm(Source s)
    {
        owner = s;
        gen = link->epoch;
        age.start();
        delay.start(400);
        guard.start(40);
    }
    bool current() const
    {
        return owner != Idle && valid() && gen == link->epoch && (owner != Key || keyFocus());
    }
    void tick()
    {
        if (!current() || (owner == Mouse && QApplication::mouseButtons() != Qt::LeftButton) ||
            (owner == Key && physical && !(GetKeyState(VK_RIGHT) & 0x8000))) {
            stop();
            return;
        }
        if (!submitted || !badge)
            return;
        double value = link->shown;
        if (!(value > 0))
            return;
        badge->setText(QStringLiteral("▸▸ %1×").arg(value));
        badge->adjustSize();
        int y = 12;
        if (auto info = player->findChild<QWidget *>("widgetPlayInfo"); info && info->isVisible())
            y = qMax(y, info->mapTo(player, QPoint(0, info->height())).y() + 6);
        badge->move(qMax(0, player->width() - badge->width() - 14),
                    qBound(0, y, qMax(0, player->height() - badge->height())));
        if (!badge->isVisible()) {
            badge->raise();
            badge->show();
        }
    }
    void begin()
    {
        tick();
        if (owner == Idle)
            return;
        if (owner == Mouse)
            swallowMouse = true;
        if (++seq == 0)
            ++seq;
        submitted = true;
        link->request(seq, gen, rate);
    }
    bool keyboard(QKeyEvent *e)
    {
        if (replaying || e->key() != Qt::Key_Right)
            return false;
        bool press = e->type() == QEvent::KeyPress;
        if (heldKey && (e->isAutoRepeat() || !press)) {
            if (e->isAutoRepeat())
                return true;
            heldKey = false;
            if (owner == Key) {
                const bool shortTap = current() && !submitted && age.elapsed() < 400 &&
                                      e->modifiers() == Qt::NoModifier && binding::nativeRight();
                stop();
                if (shortTap) {
                    QScopedValueRollback<bool> replay(replaying, true);
                    QKeyEvent down(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
                    QKeyEvent up(QEvent::KeyRelease, Qt::Key_Right, Qt::NoModifier);
                    QApplication::sendEvent(player, &down);
                    QApplication::sendEvent(player, &up);
                }
            }
            return true;
        }
        if (!press || e->isAutoRepeat())
            return false;
        if (owner == Key)
            stop();
        heldKey = false;
        if (e->modifiers() != Qt::NoModifier || !valid() || !keyFocus() || !binding::nativeRight())
            return false;
        heldKey = true;
        physical = e->spontaneous();
        if (owner == Idle)
            arm(Key);
        return true;
    }
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        if (obj != player) {
            if (event->type() == QEvent::Show || event->type() == QEvent::ChildAdded)
                QTimer::singleShot(0, this, &Gesture::watchTracks);
            return false;
        }
        switch (event->type()) {
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
            if (keyboard(static_cast<QKeyEvent *>(event))) {
                event->accept();
                return true;
            }
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick: {
            auto e = static_cast<QMouseEvent *>(event);
            if (e->button() != Qt::LeftButton)
                break;
            auto hit = player->childAt(e->position().toPoint());
            bool blank = surface(hit);
            if (event->type() == QEvent::MouseButtonRelease) {
                bool block = swallowMouse || blank || (owner == Mouse && age.elapsed() >= 400);
                if (owner == Mouse)
                    stop();
                swallowMouse = false;
                if (block) {
                    event->accept();
                    return true;
                }
                break;
            }
            if (owner == Mouse)
                stop();
            swallowMouse = blank;
            if (blank) {
                event->accept();
                return true;
            }
            if (event->type() == QEvent::MouseButtonDblClick)
                break;
            if (valid() && e->buttons() == Qt::LeftButton && !e->modifiers() && picture(hit)) {
                if (owner == Key)
                    swallowMouse = true;
                else {
                    origin = e->globalPosition().toPoint();
                    arm(Mouse);
                }
            }
            break;
        }
        case QEvent::MouseMove:
            if (owner == Mouse &&
                (static_cast<QMouseEvent *>(event)->globalPosition().toPoint() - origin)
                        .manhattanLength() > 12) {
                swallowMouse = true;
                stop();
            }
            break;
        case QEvent::Leave:
        case QEvent::UngrabMouse:
            if (owner == Mouse)
                stop();
            break;
        case QEvent::FocusOut:
            if (owner == Key)
                stop();
            break;
        case QEvent::Hide:
        case QEvent::Close:
        case QEvent::WindowDeactivate:
        case QEvent::WindowStateChange:
            stop();
            break;
        default:
            break;
        }
        return false;
    }
    // KikoPlay 2.2: title, separator, delay, hide, clear, then one row per subtitle.
    void watchTracks()
    {
        if (!link->preferSimplified || !menu || menu->count() < 5)
            return;
        auto sub = qobject_cast<QScrollArea *>(menu->widget(2));
        if (!sub || !sub->widget())
            return;
        auto l = sub->widget()->layout();
        if (!l || l->count() < 2)
            return;
        auto rows = l->itemAt(1)->layout();
        if (!rows)
            return;
        for (int i = 0; i < rows->count(); i++) {
            auto row = rows->itemAt(i)->widget();
            if (!row || !row->inherits("OptionMenuItem") || (i < 5 && i != 3))
                continue;
            row->setProperty("holdSubIndex", i - 5);
            connect(row, SIGNAL(click()), this, SLOT(manualTrack()), Qt::UniqueConnection);
        }
    }
    // Check the 2.2 panel shape before touching the native speed menu.
    void installPage()
    {
        stop();
        for (auto m : player->findChildren<QStackedWidget *>()) {
            if (!m->inherits("OptionMenu") || m->count() < 5 || !m->isVisible())
                continue;
            auto panel = qobject_cast<QScrollArea *>(m->widget(3));
            if (!panel || !panel->widget())
                continue;
            bool match = false;
            for (auto s : m->widget(4)->findChildren<QSlider *>())
                if (s->minimum() == 0 && s->maximum() == 198)
                    match = true;
            if (!match || !m->widget(2)->findChild<QWidget *>("DelaySpinLineEdit"))
                continue;
            menu = m;
            if (m->findChild<QWidget *>("HoldPreferences"))
                return;
            auto layout = qobject_cast<QVBoxLayout *>(panel->widget()->layout());
            if (!layout || layout->count() < 2)
                return;
            auto rows = qobject_cast<QVBoxLayout *>(layout->itemAt(1)->layout());
            if (!rows)
                return;
            auto box = new QWidget(panel->widget());
            box->setObjectName("HoldPreferences");
            auto row = new QHBoxLayout(box);
            row->setContentsMargins(10, 3, 10, 3);
            auto on = new QCheckBox(QStringLiteral("长按加速"), box);
            on->setChecked(enabled);
            on->setObjectName("HoldEnabled");
            on->setToolTip(QStringLiteral("按住画面或快进右键 0.4 秒，松开恢复"));
            auto rates = new QComboBox(box);
            rates->setObjectName("HoldRate");
            rates->setAccessibleName(QStringLiteral("长按倍率"));
            for (double v : {1.5, 2., 3.})
                rates->addItem(QStringLiteral("%1×").arg(v), v);
            rates->setStyleSheet(
                "QComboBox#HoldRate{color:#eeeeee;background:#252525;border:1px solid "
                "#626262;border-radius:5px;padding:3px 8px;min-width:54px;} "
                "QComboBox#HoldRate:disabled{color:#aaaaaa;background:#191919;} QComboBox#HoldRate "
                "QAbstractItemView{color:#eeeeee;background:#252525;selection-color:#ffffff;selection-"
                "background-color:#505050;}");
            rates->setCurrentIndex(rates->findData(rate));
            rates->setEnabled(enabled);
            auto palette = on->palette();
            palette.setColor(QPalette::WindowText, QColor(220, 220, 220));
            on->setPalette(palette);
            row->addWidget(on);
            row->addStretch();
            row->addWidget(rates);
            box->setMinimumHeight(40);
            rows->insertWidget(1, box);
            connect(on, &QCheckBox::toggled, this, [this, rates](bool v) {
                stop();
                enabled = v;
                rates->setEnabled(v);
                prefs.setValue("enabled", v);
                prefs.sync();
            });
            connect(rates, &QComboBox::currentIndexChanged, this, [this, rates](int) {
                stop();
                rate = rates->currentData().toDouble();
                prefs.setValue("rate", rate);
                prefs.sync();
            });
            if (auto sub = qobject_cast<QScrollArea *>(m->widget(2)); sub && sub->widget()) {
                sub->installEventFilter(this);
                sub->widget()->installEventFilter(this);
                watchTracks();
            }
            return;
        }
    }
  private slots:
    void miniChanged(bool v)
    {
        stop();
        mini = v;
    }
    void fullChanged(bool) { stop(); }
    void manualTrack()
    {
        if (auto row = sender())
            link->save(row->property("holdSubIndex").toInt());
    }

  public:
    Gesture(Link c, QWidget *w, QPushButton *gear) : QObject(w), link(c), player(w), badge(new QLabel(w))
    {
        setObjectName("KikoHoldSpeed");
        badge->setObjectName("HoldBadge");
        badge->setAttribute(Qt::WA_TransparentForMouseEvents);
        badge->setStyleSheet("QLabel#HoldBadge{color:#f5f7fa;background:rgba(18,22,28,196);border-"
                             "radius:8px;padding:3px 8px;}");
        badge->hide();
        enabled = prefs.value("enabled", true).toBool();
        rate = prefs.value("rate", 2).toDouble();
        if (rate != 1.5 && rate != 3)
            rate = 2;
        delay.setSingleShot(true);
        delay.setTimerType(Qt::PreciseTimer);
        connect(&delay, &QTimer::timeout, this, &Gesture::begin);
        connect(&guard, &QTimer::timeout, this, &Gesture::tick);
        connect(w, SIGNAL(miniMode(bool)), this, SLOT(miniChanged(bool)));
        connect(w, SIGNAL(enterFullScreen(bool)), this, SLOT(fullChanged(bool)));
        connect(gear, &QPushButton::clicked, this, &Gesture::installPage);
        w->installEventFilter(this);
        installPage();
    }
    ~Gesture() override { stop(); }
};
void attach(Link link, int tries)
{
    for (auto w : QApplication::allWidgets())
        if (w->inherits("PlayerWindow")) {
            if (w->findChild<QObject *>("KikoHoldSpeed"))
                return;
            auto bar = w->findChild<QWidget *>("widgetPlayControl");
            if (!bar)
                continue;
            for (auto b : bar->findChildren<QPushButton *>())
                if (b->text() == QString(QChar(0xe625))) {
                    new Gesture(link, w, b);
                    return;
                }
        }
    if (tries > 0)
        QTimer::singleShot(125, qApp, [link, tries] { attach(link, tries - 1); });
}
} // namespace
extern "C" __declspec(dllexport) int mpv_open_cplugin(mpv_handle *h)
{
    auto app = QCoreApplication::instance();
    if (!app || !mpv_wait_event || !mpv_get_property || !mpv_set_property || !mpv_observe_property ||
        !mpv_wakeup)
        return -1;
    auto link = std::make_shared<Shared>();
    link->wake = h;
    QMetaObject::invokeMethod(app, [link] { attach(link, 80); }, Qt::QueuedConnection);
    Worker{h, link}.run();
    return 0;
}
#include "hold.moc"
