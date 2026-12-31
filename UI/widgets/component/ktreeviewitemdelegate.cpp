#include "ktreeviewitemdelegate.h"
#include "UI/islandrow.h"
#include <QPainter>
#include <QApplication>

KTreeviewItemDelegate::KTreeviewItemDelegate(QObject *parent)
    : QStyledItemDelegate{parent}
{

}

void KTreeviewItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QVariant itemFg = index.data(Qt::ForegroundRole);
    QStyleOptionViewItem viewOption(option);
    initStyleOption(&viewOption, index);
    if (itemFg.isValid())
    {
        QColor itemForegroundColor = itemFg.value<QColor>();
        if (itemForegroundColor != option.palette.color(QPalette::WindowText))
            viewOption.palette.setColor(QPalette::HighlightedText, itemForegroundColor);

    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QRect itemRect = option.rect;

    if(index.column() == 0) itemRect.setLeft(0);
    painter->setBrush(QColor(255, 255, 255, 40));
    painter->setPen(Qt::NoPen);

    if (Islands::active()) Islands::row(painter,itemRect,option,index.column()==0);
    else if (option.state & QStyle::State_Selected)
    {
        painter->drawRect(itemRect);
    }
    else
    {
        if (option.state & QStyle::State_MouseOver)
        {
            painter->drawRect(itemRect);
        }
    }
    painter->restore();

    // Keep the native item layout and editorEvent hit test, including RTL and indent.
    if (Islands::active() && viewOption.features.testFlag(QStyleOptionViewItem::HasCheckIndicator)) {
        const QWidget *w = viewOption.widget;
        auto *style = w ? w->style() : QApplication::style();
        const QRect hit = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &viewOption, w);
        if (hit.isValid() && option.rect.intersects(hit)) {
            painter->save();
            painter->setClipRegion(QRegion(option.rect).subtracted(QRegion(hit)), Qt::IntersectClip);
            QStyledItemDelegate::paint(painter, viewOption, index);
            painter->restore();
            painter->save();
            painter->setClipRect(option.rect,Qt::IntersectClip);
            painter->setRenderHint(QPainter::Antialiasing);
            const auto st = viewOption.state;
            const bool enabled = st.testFlag(QStyle::State_Enabled) && index.flags().testFlag(Qt::ItemIsUserCheckable);
            const bool checked = viewOption.checkState != Qt::Unchecked;
            const QRectF box = QRectF(hit).adjusted(.75,.75,-.75,-.75);
            Islands::keycap(*painter,box,enabled,st.testFlag(QStyle::State_MouseOver),st.testFlag(QStyle::State_Sunken),checked,st.testFlag(QStyle::State_HasFocus));
            const QColor ink = enabled ? QColor(240,249,255) : QColor(151,166,191);
            if (viewOption.checkState == Qt::Checked) Islands::glyph(*painter,box,Islands::Glyph::Check,ink);
            else if (checked) {
                painter->setPen(QPen(ink,1.8,Qt::SolidLine,Qt::RoundCap));
                const QPointF half(box.width()*.24,0);
                painter->drawLine(box.center()-half,box.center()+half);
            } else {
                painter->setPen(QPen(enabled ? QColor(151,184,222) : QColor(104,127,152),1));
                painter->setBrush(Qt::NoBrush);
                painter->drawRoundedRect(box,box.height()*.32,box.height()*.32);
            }
            painter->restore();
            return;
        }
    }
    QStyledItemDelegate::paint(painter, viewOption, index);
}
