#include "ElaComboBoxStyle.h"
#include "UI/islands.h"
#include <QComboBox>

#include <QAbstractItemView>
#include <QDebug>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QTextLayout>

#include "../ElaTheme.h"
namespace
{
    constexpr int kDefaultComboItemHeight = 35;
    constexpr int kItemTextHorizontalPadding = 30;
    constexpr int kMultiLineVerticalPadding = 16;
    constexpr int actionInset = 29;
    void drawAction(QPainter &p, QRect &label, Islands::Glyph icon, bool enabled, bool down=false)
    {
        QPointF center(label.left()+10, QRectF(label).center().y()+(down?.5:0));
        QRectF box(0,0,19,19);box.moveCenter(center);
        QColor ink=enabled?Islands::accent():QColor(158,173,197);
        if(icon==Islands::Glyph::PlayPause){
            auto face=box.adjusted(-1,-1,1,1);
            Islands::keycap(p,face,enabled,false,down,false,false,true);
            if(enabled)ink=QColor(14,33,63);
            box.adjust(2,2,-2,-2);
        }
        Islands::glyph(p,box,icon,ink);
        label.adjust(actionInset,0,0,0);
    }
}

ElaComboBoxStyle::ElaComboBoxStyle(QStyle* style)
{
    _pExpandIconRotate = 0;
    _pExpandMarkWidth = 0;
    _pWordWrap = false;
    maxItemHeight = kDefaultComboItemHeight;
    _themeMode = eTheme->getThemeMode();
    connect(eTheme, &ElaTheme::themeModeChanged, this, [=](ElaThemeType::ThemeMode themeMode) { _themeMode = themeMode; });
}

ElaComboBoxStyle::~ElaComboBoxStyle()
{
}

void ElaComboBoxStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    switch (element)
    {
    case QStyle::PE_Widget:
    {
        return;
    }
#ifndef Q_OS_WIN
    case PE_PanelMenu:
    {
        return;
    }
    case PE_IndicatorArrowDown:
    {
        return;
    }
#endif
    default:
    {
        break;
    }
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void ElaComboBoxStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    switch (element)
    {
    case QStyle::CE_ComboBoxLabel:
    {
        return;
    }
    case QStyle::CE_ShapedFrame:
    {
        //container区域
        if (widget->objectName() == "ElaComboBoxContainer")
        {
            QRect viewRect = option->rect;
            painter->save();
            painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
            if(Islands::active()){
                Islands::glass(*painter,QRectF(viewRect).adjusted(4,0,-4,-5),Islands::Plate::Popup);
                painter->restore();return;
            }
            eTheme->drawEffectShadow(painter, viewRect, _shadowBorderWidth, 6);
            QRect foregroundRect(viewRect.x() + _shadowBorderWidth, viewRect.y(), viewRect.width() - 2 * _shadowBorderWidth, viewRect.height() - _shadowBorderWidth);
            painter->setPen(ElaThemeColor(_themeMode, PopupBorder));
            painter->setBrush(ElaThemeColor(_themeMode, PopupBase));
            painter->drawRoundedRect(foregroundRect, 3, 3);
            painter->restore();
        }
        return;
    }
    case QStyle::CE_ItemViewItem:
    {
        //覆盖高亮
        if (const QStyleOptionViewItem* vopt = qstyleoption_cast<const QStyleOptionViewItem*>(option))
        {
            int margin = 2;
            painter->save();
            painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
            painter->setPen(Qt::NoPen);
            QPainterPath path;
            QRect optionRect = option->rect;
            optionRect.adjust(margin, margin, -margin, -margin);
#ifndef Q_OS_WIN
            optionRect.adjust(6, 0, -6, 0);
#endif
            if(Islands::active()){
                const bool enabled=option->state.testFlag(State_Enabled);
                const bool selected=option->state.testFlag(State_Selected)||option->state.testFlag(State_HasFocus);
                const bool hot=option->state.testFlag(State_MouseOver);
                if(selected||hot)Islands::keycap(*painter,QRectF(optionRect).adjusted(1,1,-1,-1),enabled,hot,false,selected,false);
                QRect label=option->rect.adjusted(12,0,-10,0);
                auto mark=vopt->index.data(Islands::behaviorGlyphRole);
                if(mark.isValid()){
                    drawAction(*painter,label,Islands::Glyph(mark.toInt()),enabled);
                }
                painter->setPen(enabled?QColor(237,246,255):QColor(152,167,191));
                painter->drawText(label,Qt::AlignVCenter|Qt::AlignLeft|(_pWordWrap?Qt::TextWordWrap:Qt::TextSingleLine),_pWordWrap?vopt->text:painter->fontMetrics().elidedText(vopt->text,Qt::ElideRight,qMax(0,label.width())));
                painter->restore();return;
            }
            path.addRoundedRect(optionRect, 5, 5);
            if (option->state & QStyle::State_Selected)
            {
                if (option->state & QStyle::State_MouseOver)
                {
                    // 选中时覆盖
                    painter->setBrush(ElaThemeColor(_themeMode, BasicSelectedHoverAlpha));
                    painter->drawPath(path);
                }
                else
                {
                    // 选中
                    painter->setBrush(ElaThemeColor(_themeMode, BasicSelectedAlpha));
                    painter->drawPath(path);
                }
                //选中Mark
                painter->setPen(Qt::NoPen);
                painter->setBrush(ElaThemeColor(_themeMode, PrimaryNormal));
                painter->drawRoundedRect(QRectF(optionRect.x() + 3, optionRect.y() + optionRect.height() * 0.2, 3, optionRect.height() - +optionRect.height() * 0.4), 2, 2);
            }
            else
            {
                if (option->state & QStyle::State_MouseOver)
                {
                    // 覆盖时颜色
                    painter->setBrush(ElaThemeColor(_themeMode, BasicHoverAlpha));
                    painter->drawPath(path);
                }
            }
            // 文字绘制
            painter->setPen(ElaThemeColor(_themeMode, BasicText));
            painter->drawText(QRect(option->rect.x() + 15, option->rect.y(), option->rect.width() - kItemTextHorizontalPadding, option->rect.height()), _pWordWrap ? Qt::AlignVCenter | Qt::TextWordWrap : Qt::AlignVCenter, vopt->text);
            painter->restore();
        }
        return;
    }
    default:
    {
        break;
    }
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void ElaComboBoxStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter, const QWidget* widget) const
{
    switch (control)
    {
    case QStyle::CC_ComboBox:
    {
        //主体显示绘制
        if (const QStyleOptionComboBox* copt = qstyleoption_cast<const QStyleOptionComboBox*>(option))
        {
            painter->save();
            painter->setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing | QPainter::TextAntialiasing);
            //背景绘制
            bool isEnabled = copt->state.testFlag(QStyle::State_Enabled);
            if(Islands::active()){
                const QRectF face=QRectF(copt->rect).adjusted(_shadowBorderWidth,1.5,-_shadowBorderWidth,-1.5);
                const bool opened=_pExpandMarkWidth>0;
                Islands::keycap(*painter,face,isEnabled,copt->state.testFlag(State_MouseOver),copt->state.testFlag(State_Sunken),opened,copt->state.testFlag(State_HasFocus));
                const QColor ink=isEnabled?QColor(240,248,255):QColor(150,167,192);
                const QColor tint=isEnabled?Islands::accent():ink;
                if(!copt->editable){
                    QRect label=copt->rect.adjusted(13,0,-31,0);
                    if(auto combo=qobject_cast<const QComboBox*>(widget)){
                        auto mark=combo->currentData(Islands::behaviorGlyphRole);
                        if(mark.isValid() && label.width()>=actionInset+30){
                            drawAction(*painter,label,Islands::Glyph(mark.toInt()),isEnabled,copt->state.testFlag(State_Sunken));
                        }
                    }
                    painter->setPen(ink);
                    painter->drawText(label,Qt::AlignVCenter|Qt::AlignLeft,copt->fontMetrics.elidedText(copt->currentText,Qt::ElideRight,qMax(0,label.width())));
                }
                painter->translate(face.right()-14,face.center().y());painter->rotate(90+_pExpandIconRotate);
                Islands::glyph(*painter,QRectF(-8,-8,16,16),Islands::Glyph::Chevron,tint);
                painter->restore();return;
            }
            painter->setPen(ElaThemeColor(_themeMode, BasicBorder));
            painter->setBrush(isEnabled ? copt->state.testFlag(QStyle::State_MouseOver) ? ElaThemeColor(_themeMode, BasicHover) : ElaThemeColor(_themeMode, BasicBase) : ElaThemeColor(_themeMode, BasicDisable));
            QRect comboBoxRect = copt->rect;
            comboBoxRect.adjust(_shadowBorderWidth, 1, -_shadowBorderWidth, -1);
            painter->drawRoundedRect(comboBoxRect, 3, 3);
            // 底边线绘制
           // painter->setPen(ElaThemeColor(_themeMode, BasicBaseLine));
            //painter->drawLine(comboBoxRect.x() + 3, comboBoxRect.y() + comboBoxRect.height(), comboBoxRect.x() + comboBoxRect.width() - 3, comboBoxRect.y() + comboBoxRect.height());

            //文字绘制
            if (!copt->editable)
            {
                QRect textRect = subControlRect(QStyle::CC_ComboBox, copt, QStyle::SC_ScrollBarSubLine, widget);
                painter->setPen(isEnabled ? ElaThemeColor(_themeMode, BasicText) : ElaThemeColor(_themeMode, BasicTextDisable));
                painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, copt->currentText);
            }
            //展开指示器绘制
            painter->setPen(Qt::NoPen);
            painter->setBrush(ElaThemeColor(_themeMode, PrimaryNormal));
            painter->drawRoundedRect(QRectF(comboBoxRect.center().x() - _pExpandMarkWidth, comboBoxRect.y() + comboBoxRect.height() - 3, _pExpandMarkWidth * 2, 3), 2, 2);
            // 展开图标绘制
            QRect expandIconRect = subControlRect(QStyle::CC_ComboBox, copt, QStyle::SC_ScrollBarAddPage, widget);
            if (expandIconRect.isValid())
            {
                QFont iconFont = QFont("ElaAwesome");
                iconFont.setPixelSize(17);
                painter->setFont(iconFont);
                painter->setPen(isEnabled ? ElaThemeColor(_themeMode, BasicText) : ElaThemeColor(_themeMode, BasicTextDisable));
                painter->translate(expandIconRect.x() + (qreal)expandIconRect.width() / 2, expandIconRect.y() + (qreal)expandIconRect.height() / 2);
                painter->rotate(_pExpandIconRotate);
                painter->translate(-expandIconRect.x() - (qreal)expandIconRect.width() / 2, -expandIconRect.y() - (qreal)expandIconRect.height() / 2);
                painter->drawText(expandIconRect, Qt::AlignCenter, QChar((unsigned short)ElaIconType::AngleDown));
                painter->restore();
            }
        }
        return;
    }
    default:
    {
        break;
    }
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QRect ElaComboBoxStyle::subControlRect(ComplexControl cc, const QStyleOptionComplex* opt, SubControl sc, const QWidget* widget) const
{
    switch (cc)
    {
    case QStyle::CC_ComboBox:
    {
        switch (sc)
        {
        case QStyle::SC_ScrollBarSubLine:
        {
            //文字区域
            QRect textRect = QProxyStyle::subControlRect(cc, opt, sc, widget);
            textRect.setLeft(16);
            textRect.setRight(textRect.right() - 15);
            return textRect;
        }
        case QStyle::SC_ScrollBarAddPage:
        {
            //展开图标区域
            QRect expandIconRect = QProxyStyle::subControlRect(cc, opt, sc, widget);
            expandIconRect.setLeft(expandIconRect.left() - 25);
            return expandIconRect;
        }
        default:
        {
            break;
        }
        }
        break;
    }
    default:
    {
        break;
    }
    }

    return QProxyStyle::subControlRect(cc, opt, sc, widget);
}

QSize ElaComboBoxStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    switch (type)
    {
    case QStyle::CT_ItemViewItem:
    {
        QSize itemSize = QProxyStyle::sizeFromContents(type, option, size, widget);
        const QStyleOptionViewItem *itemOption = qstyleoption_cast<const QStyleOptionViewItem*>(option);
        if (_pWordWrap && itemOption && !itemOption->text.isEmpty())
        {
            int itemHeight = calculateItemHeight(itemOption, widget);
            maxItemHeight = qMax(maxItemHeight, itemHeight);
            itemSize.setHeight(itemHeight);
            return itemSize;
        }
        itemSize.setHeight(kDefaultComboItemHeight);
        return itemSize;
    }
    case QStyle::CT_ComboBox:
    {
        QSize comboBoxSize = QProxyStyle::sizeFromContents(type, option, size, widget);
        auto combo=qobject_cast<const QComboBox*>(widget);
        const bool behavior=Islands::active() && combo && combo->itemData(0,Islands::behaviorGlyphRole).isValid();
        comboBoxSize.rwidth()+=26;
        if(behavior){
            int longest=0;
            const auto labels=combo->property("islandActionLabels").toStringList();
            for(const auto &text:labels)longest=qMax(longest,combo->fontMetrics().horizontalAdvance(text));
            comboBoxSize.setWidth(qMax(comboBoxSize.width(),qMax(194,longest+actionInset+56)));
        }
        return comboBoxSize;
    }
    default:
    {
        break;
    }
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

int ElaComboBoxStyle::calculateAvailableTextWidth(const QWidget* widget) const
{
    if (!widget)
    {
        return 0;
    }
    int width = widget->width() - kItemTextHorizontalPadding;
    return width > 0 ? width : 0;
}

int ElaComboBoxStyle::calculateItemHeight(const QStyleOptionViewItem* itemOption, const QWidget* widget) const
{
    if (!itemOption)
    {
        return kDefaultComboItemHeight;
    }
    int textWidth = calculateAvailableTextWidth(widget);
    if (textWidth <= 0)
    {
        return kDefaultComboItemHeight;
    }
    int textHeight = calculateTextHeight(itemOption->text, textWidth, itemOption->font);
    if (textHeight <= 0)
    {
        return kDefaultComboItemHeight;
    }
    return textHeight;
}

int ElaComboBoxStyle::calculateTextHeight(const QString &text, int width, const QFont &font) const
{
    if (width <= 0) return 0;
    QFontMetrics fontMetrics(font);
    QRect wrappedTextRect = fontMetrics.boundingRect(QRect(0, 0, width, INT_MAX), Qt::TextWordWrap | Qt::AlignLeft, text);
    if (wrappedTextRect.height() <= fontMetrics.height())
    {
        return 0;
    }
    return qMax(wrappedTextRect.height() + kMultiLineVerticalPadding, kDefaultComboItemHeight);
}
