#pragma once
#include <QWidget>
#include <QPushButton>
#include <QToolButton>
#include <QColor>
class QPainter;
namespace Islands {
constexpr auto key = "Style/DesktopSkin";
enum class Plate { Card, Popup, Bar, Selected, Strip };
enum class Glyph { Previous, Play, Pause, Next, Stop, Expand, Collapse, Sound, Muted,
                   Gear, Comments, HiddenComments, Info, Capture, Mini, List, Captions,
                   Tune, PlayPause, Check, Chevron, Search, Close, Back, Edit, Plus, Download, Calendar, Sort, SourceFrame, Clip, LoopClip, Shelf };
class TabButton final : public QToolButton {
public:
    using QToolButton::QToolButton;
protected:
    void paintEvent(QPaintEvent *) override;
};
void keycap(QPainter &p, QRectF box, bool enabled, bool hover, bool down, bool selected, bool focus, bool primary = false);
constexpr int behaviorGlyphRole = Qt::UserRole + 813;
bool active();
void init();
void choose(bool on);
QString sheet(const QString &base);
void refresh();
QColor accent();
int warmth(const QImage &image);
void field(QPainter &p, QRectF box, int temp = 0, bool overlay = false);
void glass(QPainter &p, QRectF box, Plate kind, int temp = 0, bool focus = false);
void glyph(QPainter &p, QRectF box, Glyph icon, QColor ink);
class Panel : public QWidget {
public:
    explicit Panel(Plate kind, QWidget *parent = nullptr) : QWidget(parent), kind(kind) {}
protected:
    void paintEvent(QPaintEvent *) override;
private:
    Plate kind;
};
class Transport : public QPushButton {
public:
    Transport(Glyph icon, QWidget *parent) : QPushButton(parent), icon(icon) {}
protected:
    void paintEvent(QPaintEvent *) override;
private:
    Glyph icon;
};
}
