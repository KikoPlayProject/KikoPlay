#pragma once
#include "islands.h"
#include "ela/ElaIconButton.h"
#include "ela/ElaToolButton.h"
#include <QMenu>
#include <QPainter>
#include <QPainterPath>

namespace Islands {
class PageKey final : public QToolButton {
    const Glyph mark;
public:
    PageKey(Glyph icon, QWidget *parent) : QToolButton(parent), mark(icon) {}
protected:
    void paintEvent(QPaintEvent *event) override {
        if (!active()) { QToolButton::paintEvent(event); return; }
        QPainter p(this);
        const QRectF area = QRectF(rect()).adjusted(2, 2, -2, -2);
        const bool selected = isChecked() && isEnabled();
        if (selected || underMouse() || isDown() || hasFocus())
            keycap(p, area, isEnabled(), underMouse(), isDown(), selected, hasFocus(), selected);
        const QColor ink = !isEnabled() ? QColor(143,159,182) : selected ? QColor(15,33,61) : QColor(233,244,255);
        const int span = fontMetrics().horizontalAdvance(text());
        const int side = qMin(18, height()-6);
        const bool withMark = side >= 12 && span+side+18 <= width();
        const int extra = withMark ? side+5 : 0;
        const int shift = isDown() ? 1 : 0;
        if (withMark) {
            QRectF box((width()-span-extra)/2., (height()-side)/2.+shift, side, side);
            if (layoutDirection()==Qt::RightToLeft) box.moveRight(width()-box.left());
            glyph(p, box, mark, ink);
        }
        p.setPen(ink);
        const QRect label(layoutDirection()==Qt::RightToLeft ? 0 : extra, shift, width()-extra, height());
        p.drawText(label, Qt::AlignCenter | Qt::TextSingleLine, fontMetrics().elidedText(text(),Qt::ElideRight,qMax(0,label.width()-8)));
    }
};

class AppsKey final : public ElaToolButton {
public:
    using ElaToolButton::ElaToolButton;
protected:
    void paintEvent(QPaintEvent *event) override {
        if (!active()) { ElaToolButton::paintEvent(event); return; }
        const bool open = menu() && menu()->isVisible();
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        QRectF face(0,0,31,31); face.moveCenter(QRectF(rect()).center());
        keycap(p,face,isEnabled(),underMouse(),isDown()&&!open,open,hasFocus(),open);
        p.translate(face.center()+QPointF(0,isDown()&&!open?1:0));
        p.setPen(Qt::NoPen);
        p.setBrush(!isEnabled()?QColor(143,159,182):open?QColor(15,33,61):QColor(225,244,255));
        for (int x:{-7,1}) for (int y:{-7,1}) p.drawRoundedRect(QRectF(x,y,6,6),1.5,1.5);
    }
};

enum class Caption { Minimize, Maximize, Restore, Close, Accept, Hide, Pin };
inline void paintCaption(QPushButton *button, Caption kind, bool nativeHover=false, bool nativeDown=false) {
    QPainter p(button);
    p.setRenderHint(QPainter::Antialiasing);
    const bool enabled = button->isEnabled();
    const bool hover = enabled && (button->underMouse() || nativeHover);
    const bool down = enabled && (button->isDown() || nativeDown);
    const bool pinned = kind==Caption::Pin && button->text()==QChar(0xe863);
    const bool primary = enabled && (kind==Caption::Accept || pinned);
    const qreal side = qMin(31, qMin(button->width(),button->height())-4);
    if (side < 6) return;
    QRectF face(0,0,side,side);
    face.moveCenter(QRectF(button->rect()).center());
    keycap(p,face,enabled,hover,down,pinned,button->hasFocus(),primary);
    if (kind==Caption::Close && (hover || down)) {
        p.setPen(Qt::NoPen);
        p.setBrush(down ? QColor(134,38,64) : QColor(173,46,73));
        p.drawRoundedRect(face.adjusted(2,2,-2,-2),side*.29,side*.29);
    }
    const QColor ink = !enabled ? QColor(145,158,182) : primary ? QColor(15,33,61) : QColor(242,248,255);
    const qreal s = qMin(21.,side*.78);
    QRectF box(0,0,s,s);
    box.moveCenter(face.center()+QPointF(0,down?.8:0));
    if (kind==Caption::Close || kind==Caption::Accept) {
        glyph(p,box,kind==Caption::Close ? Glyph::Close : Glyph::Check,ink);
        return;
    }
    p.translate(box.topLeft()); p.scale(s/24.,s/24.);
    p.setPen(QPen(ink,1.9,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    switch (kind) {
    case Caption::Minimize: p.drawLine(5,15,19,15); break;
    case Caption::Maximize: p.drawRoundedRect(QRectF(5,5,14,14),2,2); break;
    case Caption::Restore: {
        QPainterPath back; back.moveTo(8,8); back.lineTo(8,4); back.lineTo(20,4); back.lineTo(20,16); back.lineTo(16,16);
        p.drawPath(back); p.drawRoundedRect(QRectF(4,8,12,12),1.5,1.5); break;
    }
    case Caption::Hide: p.drawLine(5,8,12,15); p.drawLine(12,15,19,8); break;
    case Caption::Pin: {
        if (!pinned) { p.translate(12,12); p.rotate(32); p.translate(-12,-12); }
        QPainterPath pin; pin.moveTo(8,4); pin.lineTo(16,4); pin.lineTo(16,10); pin.lineTo(19,14);
        pin.lineTo(5,14); pin.lineTo(8,10); pin.closeSubpath();
        p.drawPath(pin); p.drawLine(12,14,12,21); break;
    }
    default: break;
    }
}
class WindowKey final : public ElaIconButton {
public:
    using ElaIconButton::ElaIconButton;
    void nativeContact(bool pressed) { if (contact!=pressed) { contact=pressed; update(); } }
private:
    bool contact=false;
protected:
    void paintEvent(QPaintEvent *event) override {
        if (active()) {
            switch (getAwesome()) {
            case ElaIconType::WindowMinimize: paintCaption(this, Caption::Minimize); return;
            case ElaIconType::Square: paintCaption(this, Caption::Maximize,getIsSelected(),contact); return;
            case ElaIconType::WindowRestore: paintCaption(this, Caption::Restore,getIsSelected(),contact); return;
            case ElaIconType::Xmark: paintCaption(this, Caption::Close); return;
            default: break;
            }
        }
        ElaIconButton::paintEvent(event);
    }
};
class DialogKey final : public QPushButton {
    const Caption kind;
public:
    DialogKey(Caption kind, const QString &name, QWidget *parent) : QPushButton(parent), kind(kind) { setAccessibleName(name); }
protected:
    void paintEvent(QPaintEvent *event) override {
        if (active()) paintCaption(this,kind);
        else QPushButton::paintEvent(event);
    }
};
}
