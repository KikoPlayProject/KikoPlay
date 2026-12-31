#include "ElaSpinBoxStyle.h"
#include "UI/islands.h"
#include <QAbstractSpinBox>

#include <QDebug>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionSpinBox>

#include "../ElaTheme.h"
ElaSpinBoxStyle::ElaSpinBoxStyle(QStyle* style)
{
    _themeMode = ElaThemeType::Dark; //eTheme->getThemeMode();
    connect(eTheme, &ElaTheme::themeModeChanged, this, [=](ElaThemeType::ThemeMode themeMode) { _themeMode = themeMode; });
}

ElaSpinBoxStyle::~ElaSpinBoxStyle()
{
}

void ElaSpinBoxStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter, const QWidget* widget) const
{
    switch (control)
    {
    case QStyle::CC_SpinBox:
    {
        const QStyleOptionSpinBox* sopt = qstyleoption_cast<const QStyleOptionSpinBox*>(option);
        if (!sopt)
        {
            break;
        }
        painter->save();
        painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        if(Islands::active()){
            const bool enabled=sopt->state.testFlag(State_Enabled);
            Islands::keycap(*painter,QRectF(sopt->rect).adjusted(1,1,-1,-1),enabled,false,false,false,sopt->state.testFlag(State_HasFocus));
            if(sopt->buttonSymbols!=QAbstractSpinBox::NoButtons){
                for(auto sc:{SC_SpinBoxUp,SC_SpinBoxDown}){
                    const bool up=sc==SC_SpinBoxUp;
                    const bool live=enabled && sopt->stepEnabled.testFlag(up?QAbstractSpinBox::StepUpEnabled:QAbstractSpinBox::StepDownEnabled);
                    const bool hot=live && sopt->activeSubControls.testFlag(sc) && sopt->state.testFlag(State_MouseOver);
                    const bool down=hot && sopt->state.testFlag(State_Sunken);
                    const QRectF face=QRectF(subControlRect(control,sopt,sc,widget)).adjusted(3,3,-3,-3);
                    Islands::keycap(*painter,face,live,hot,down,false,false);
                    const auto c=face.center()+QPointF(0,down?.7:0);
                    painter->setPen(QPen(live?Islands::accent():QColor(131,150,176),1.6,Qt::SolidLine,Qt::RoundCap));
                    painter->drawLine(c-QPointF(5,0),c+QPointF(5,0));
                    if(up)painter->drawLine(c-QPointF(0,5),c+QPointF(0,5));
                }
            }
            painter->restore();return;
        }
        //背景
        painter->setPen(ElaSelfThemeColor(_selfTheme, _themeMode, BasicBorder));
        painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicBase));
        painter->drawRoundedRect(sopt->rect, 4, 4);
        //添加按钮
        QRect addLineRect = subControlRect(control, sopt, SC_ScrollBarAddLine, widget);
        if (sopt->activeSubControls == SC_ScrollBarAddLine)
        {
            if (sopt->state & QStyle::State_Sunken && sopt->state & QStyle::State_MouseOver)
            {
                painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicPressAlpha));
            }
            else
            {
                if (sopt->state & QStyle::State_MouseOver)
                {
                    painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicHoverAlpha));
                }
                else
                {
                    painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicBaseDeep));
                }
            }
        }
        else
        {
            painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicBaseDeep));
        }
        QPainterPath addLinePath;
        addLinePath.moveTo(addLineRect.topLeft());
        addLinePath.lineTo(addLineRect.bottomLeft());
        addLinePath.lineTo(addLineRect.right() - 4, addLineRect.bottom());
        addLinePath.arcTo(QRectF(addLineRect.right() - 8, addLineRect.bottom() - 8, 8, 8), -90, 90);
        addLinePath.lineTo(addLineRect.right(), addLineRect.y() + 4);
        addLinePath.arcTo(QRectF(addLineRect.right() - 8, addLineRect.y(), 8, 8), 0, 90);
        addLinePath.closeSubpath();
        painter->drawPath(addLinePath);

        //减少按钮
        QRect subLineRect = subControlRect(control, sopt, SC_ScrollBarSubLine, widget);
        if (sopt->activeSubControls == SC_ScrollBarSubLine)
        {
            if (sopt->state & QStyle::State_Sunken && sopt->state & QStyle::State_MouseOver)
            {
                painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicPressAlpha));
            }
            else
            {
                if (sopt->state & QStyle::State_MouseOver)
                {
                    painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicHoverAlpha));
                }
                else
                {
                    painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicBaseDeep));
                }
            }
        }
        else
        {
            painter->setBrush(ElaSelfThemeColor(_selfTheme, _themeMode, BasicBaseDeep));
        }
        QPainterPath subLinePath;
        subLinePath.moveTo(subLineRect.topRight());
        subLinePath.lineTo(subLineRect.x() + 4, subLineRect.y());
        subLinePath.arcTo(QRectF(subLineRect.x(), subLineRect.y(), 8, 8), 90, 90);
        subLinePath.lineTo(subLineRect.x(), subLineRect.bottom() - 4);
        subLinePath.arcTo(QRectF(subLineRect.x(), subLineRect.bottom() - 8, 8, 8), 180, 90);
        subLinePath.lineTo(subLineRect.bottomRight());
        subLinePath.closeSubpath();
        painter->drawPath(subLinePath);
        //底边线
        if (sopt->state & QStyle::State_HasFocus)
        {
            painter->setPen(QPen(ElaSelfThemeColor(_selfTheme, _themeMode, PrimaryNormal), 2));
            painter->drawLine(subLineRect.right() + 1, subLineRect.y() + subLineRect.height() - 2, addLineRect.left() - 1, subLineRect.y() + subLineRect.height() - 2);
        }

        //添加图标
        QFont iconFont = QFont("ElaAwesome");
        iconFont.setPixelSize(17);
        painter->setFont(iconFont);
        painter->setPen(ElaSelfThemeColor(_selfTheme, _themeMode, BasicText));
        painter->drawText(addLineRect, Qt::AlignCenter, QChar((unsigned short)ElaIconType::Plus));
        //减小图标
        painter->drawText(subLineRect, Qt::AlignCenter, QChar((unsigned short)ElaIconType::Minus));
        painter->restore();
        return;
    }
    default:
    {
        break;
    }
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QRect ElaSpinBoxStyle::subControlRect(ComplexControl cc, const QStyleOptionComplex* opt, SubControl sc, const QWidget* widget) const
{
    QRect rect = QProxyStyle::subControlRect(cc, opt, sc, widget);
    switch (cc)
    {
    case CC_SpinBox:
    {
        switch (sc)
        {
        case SC_ScrollBarAddLine:
        {
            //增加按钮
            QRect spinBoxRect = QProxyStyle::subControlRect(cc, opt, SC_SpinBoxFrame, widget);
            return QRect(spinBoxRect.width() - spinBoxRect.height(), 0, spinBoxRect.height(), spinBoxRect.height());
        }
        case SC_ScrollBarSubLine:
        {
            //减少按钮
            QRect spinBoxRect = QProxyStyle::subControlRect(cc, opt, SC_SpinBoxFrame, widget);
            return QRect(0, 0, spinBoxRect.height(), spinBoxRect.height());
        }
        case SC_SpinBoxEditField:
        {
            QRect spinBoxRect = QProxyStyle::subControlRect(cc, opt, SC_SpinBoxFrame, widget);
            return QRect(spinBoxRect.height(), 0, spinBoxRect.width() - 2 * spinBoxRect.height(), spinBoxRect.height());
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
    return rect;
}
