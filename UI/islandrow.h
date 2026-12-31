#pragma once
#include "islands.h"
#include <QPainter>
#include <QStyleOptionViewItem>
namespace Islands {
inline void row(QPainter *p, QRect item, const QStyleOptionViewItem &opt, bool lead = true) {
    const bool selected = opt.state.testFlag(QStyle::State_Selected);
    const bool hover = opt.state.testFlag(QStyle::State_MouseOver);
    const bool focus = opt.state.testFlag(QStyle::State_HasFocus);
    if (!selected && !hover && !focus) return;
    p->save();
    p->setClipRect(item, Qt::IntersectClip);
    p->setRenderHint(QPainter::Antialiasing);
    const qreal px = 1./p->device()->devicePixelRatioF();
    const QRectF box = QRectF(item).adjusted(1,px,-1,-px);
    if (selected) {
        QLinearGradient g(box.topLeft(),box.bottomRight());
        g.setColorAt(0,QColor(43,74,111));
        g.setColorAt(1,hover?QColor(69,67,112):QColor(46,52,87));
        p->setBrush(g);
    } else p->setBrush(QColor(152,202,255,hover?37:10));
    p->setPen(focus?QPen(accent(),px):QPen(Qt::NoPen));
    p->drawRoundedRect(box,6,6);
    if (selected && lead && box.height()>10) {
        p->setBrush(accent());p->setPen(Qt::NoPen);
        p->drawRoundedRect(QRectF(box.left()+1,box.top()+4,3,box.height()-8),1.5,1.5);
    }
    p->restore();
}
}
