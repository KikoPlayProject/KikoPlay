#include "ElaToggleSwitch.h"
#include "UI/islands.h"

#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include "ElaTheme.h"
#include "private/ElaToggleSwitchPrivate.h"
ElaToggleSwitch::ElaToggleSwitch(QWidget* parent)
    : QWidget{parent}, d_ptr(new ElaToggleSwitchPrivate())
{
    Q_D(ElaToggleSwitch);
    d->q_ptr = this;
    setMouseTracking(true);
    setFixedSize(44, 22);
    d->_circleCenterX = -1;
    d->_isToggled = false;
    d->_themeMode = ElaThemeType::Light;  // eTheme->getThemeMode();
    setProperty("circleCenterX", 0.01);
    setProperty("circleRadius", 0.01);
    connect(eTheme, &ElaTheme::themeModeChanged, this, [=](ElaThemeType::ThemeMode themeMode) { d->_themeMode = themeMode; });
}

ElaToggleSwitch::~ElaToggleSwitch()
{
}

void ElaToggleSwitch::setIsToggled(bool isToggled)
{
    Q_D(ElaToggleSwitch);
    if (d->_isToggled == isToggled)
    {
        return;
    }
    if (d->_isToggled)
    {
        d->_startPosAnimation(width() - height() / 2 - d->_margin * 2, height() / 2, isToggled);
    }
    else
    {
        d->_startPosAnimation(height() / 2, width() - height() / 2 - d->_margin * 2, isToggled);
    }
}

bool ElaToggleSwitch::getIsToggled() const
{
    return d_ptr->_isToggled;
}

void ElaToggleSwitch::setSelfTheme(ElaSelfTheme *selfTheme)
{
    Q_D(ElaToggleSwitch);
    d->_selfTheme = selfTheme;
}

bool ElaToggleSwitch::event(QEvent* event)
{
    Q_D(ElaToggleSwitch);
    switch (event->type())
    {
    case QEvent::Enter:
    {
        if (isEnabled())
        {
            d->_startRadiusAnimation(height() * 0.3, height() * 0.35);
        }
        break;
    }
    case QEvent::Leave:
    {
        if (isEnabled())
        {
            d->_startRadiusAnimation(height() * 0.35, height() * 0.3);
        }
        break;
    }
    case QEvent::MouseMove:
    {
        update();
        break;
    }
    default:
    {
        break;
    }
    }
    return QWidget::event(event);
}

void ElaToggleSwitch::mousePressEvent(QMouseEvent* event)
{
    Q_D(ElaToggleSwitch);
    d->_adjustCircleCenterX();
    d->_isLeftButtonPress = true;
    d->_lastMouseX = event->pos().x();
    d->_startRadiusAnimation(d->_circleRadius, height() * 0.25);
    //QWidget::mousePressEvent(event);
}

void ElaToggleSwitch::mouseReleaseEvent(QMouseEvent* event)
{
    Q_D(ElaToggleSwitch);
    d->_isLeftButtonPress = false;
    //QWidget::mouseReleaseEvent(event);
    if (d->_isMousePressMove)
    {
        d->_isMousePressMove = false;
        if (d->_circleCenterX > width() / 2)
        {
            d->_startPosAnimation(d->_circleCenterX, width() - height() / 2 - d->_margin * 2, true);
        }
        else
        {
            d->_startPosAnimation(d->_circleCenterX, height() / 2, false);
        }
    }
    else
    {
        if (d->_isToggled)
        {
            d->_startPosAnimation(d->_circleCenterX, height() / 2, false);
        }
        else
        {
            d->_startPosAnimation(d->_circleCenterX, width() - height() / 2 - d->_margin * 2, true);
        }
    }
    d->_startRadiusAnimation(height() * 0.25, height() * 0.35);
}

void ElaToggleSwitch::mouseMoveEvent(QMouseEvent* event)
{
    Q_D(ElaToggleSwitch);
    if (d->_isLeftButtonPress)
    {
        d->_isMousePressMove = true;
        int moveX = event->pos().x() - d->_lastMouseX;
        d->_lastMouseX = event->pos().x();
        d->_circleCenterX += moveX;
        d->_adjustCircleCenterX();
    }
    QWidget::mouseMoveEvent(event);
}

void ElaToggleSwitch::paintEvent(QPaintEvent* event)
{
    Q_D(ElaToggleSwitch);
    QPainter painter(this);
    painter.save();
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    if(Islands::active()){
        const bool on=d->_isToggled,enabled=isEnabled();
        const QRectF track=QRectF(rect()).adjusted(1,1,-1,-1);
        Islands::keycap(painter,track,enabled,underMouse(),d->_isLeftButtonPress,false,hasFocus(),on);
        const qreal start=height()*.5,end=width()-start-2*d->_margin;
        if(d->_circleCenterX<0)d->_circleCenterX=on?end:start;
        const qreal x=qBound(start,d->_circleCenterX,end);
        const qreal r=d->_circleRadius>0?d->_circleRadius:height()*.30;
        const QPointF center(x,height()*.5);
        painter.setPen(Qt::NoPen);painter.setBrush(QColor(4,14,41,66));
        painter.drawEllipse(center+QPointF(0,1),r+.6,r+.6);
        painter.setBrush(!enabled?QColor(140,156,181):on?QColor(22,43,75):QColor(215,231,250));
        painter.drawEllipse(center,r,r);
        if(on && x>start+13)Islands::glyph(painter,QRectF(6,start-5.5,11,11),Islands::Glyph::Check,enabled?QColor(22,43,75):QColor(152,169,195));
        painter.restore();return;
    }
    // 背景绘制
    painter.setPen(d->_isToggled ? QPen(ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicBorder), 1.5) : QPen(ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicBorderDeep), 1.5));
    painter.setBrush(isEnabled() ? d->_isToggled ? ElaSelfThemeColor(d->_selfTheme, d->_themeMode, PrimaryNormal) : (underMouse() ? ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicHover) : ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicBase)) : ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicDisable));
    QPainterPath path;
    path.moveTo(width() - height() - d->_margin, height() - d->_margin);
    path.arcTo(QRectF(QPointF(width() - height() - d->_margin, d->_margin), QSize(height() - d->_margin * 2, height() - d->_margin * 2)), -90, 180);
    path.lineTo(height() / 2 + d->_margin, d->_margin);
    path.arcTo(QRectF(QPointF(d->_margin, d->_margin), QSize(height() - d->_margin * 2, height() - d->_margin * 2)), 90, 180);
    path.lineTo(width() - height() - d->_margin, height() - d->_margin);
    path.closeSubpath();
    painter.drawPath(path);

    // 圆心绘制
    painter.setPen(Qt::NoPen);
    painter.setBrush(isEnabled() ? d->_isToggled ? ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicTextInvert) : ElaSelfThemeColor(d->_selfTheme, d->_themeMode, ToggleSwitchNoToggledCenter) : ElaSelfThemeColor(d->_selfTheme, d->_themeMode, BasicTextDisable));
    if (d->_circleRadius == 0)
    {
        d->_circleRadius = this->isEnabled() ? (underMouse() ? height() * 0.35 : height() * 0.3) : height() * 0.3;
    }
    if (d->_isLeftButtonPress)
    {
        painter.drawEllipse(QPointF(d->_circleCenterX, height() / 2), d->_circleRadius, d->_circleRadius);
    }
    else
    {
        if (d->_circleCenterX == -1)
        {
            d->_circleCenterX = d->_isToggled ? width() - height() / 2 - d->_margin * 2 : height() / 2;
        }
        painter.drawEllipse(QPointF(d->_circleCenterX, height() / 2), d->_circleRadius, d->_circleRadius);
    }
    painter.restore();
}
