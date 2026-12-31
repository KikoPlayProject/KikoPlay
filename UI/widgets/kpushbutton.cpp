#include "kpushbutton.h"
#include "UI/islands.h"
#include <QStyleOptionButton>
#include "UI/ela/ElaTheme.h"
#include <QPainter>
#include "globalobjects.h"

KPushButton::KPushButton(QWidget *parent) : QPushButton(parent)
{
    QFont widgetFont(GlobalObjects::normalFont);
    widgetFont.setPixelSize(qRound(GlobalObjects::fontSize(15)));
    setFont(widgetFont);
}

KPushButton::KPushButton(const QString &text, QWidget *parent) : KPushButton(parent)
{
    setText(text);
}

KPushButton::KPushButton(const QIcon &icon, const QString &text, QWidget *parent) : KPushButton(text, parent)
{
    setIcon(icon);
}

void KPushButton::paintEvent(QPaintEvent *event)
{
    if (Islands::active() && objectName() == QStringLiteral("TipCancelButton")) {
        QPainter p(this);
        Islands::keycap(p, QRectF(rect()).adjusted(1,1,-1,-1), isEnabled(), underMouse(), isDown(), false, hasFocus());
        QRectF mark(0,0,18,18);
        mark.moveCenter(QRectF(rect()).center() + QPointF(0, isDown() ? .75 : 0));
        Islands::glyph(p, mark, Islands::Glyph::Close, !isEnabled() ? QColor(148,164,190) : underMouse() ? QColor(255,182,182) : QColor(235,246,255));
        return;
    }
    if(Islands::active() && objectName().isEmpty() && !menu()){
        QPainter p(this);QStyleOptionButton opt;initStyleOption(&opt);
        Islands::keycap(p,QRectF(rect()).adjusted(3,3,-3,-3),isEnabled(),underMouse(),isDown(),isChecked()||isDefault(),hasFocus());
        opt.palette.setColor(QPalette::ButtonText,!isEnabled()?QColor(153,169,193):isChecked()?Islands::accent():QColor(240,247,255));
        opt.rect.adjust(5,2,-5,-2);
        style()->drawControl(QStyle::CE_PushButtonLabel,&opt,&p,this);return;
    }
    QPushButton::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing | QPainter::TextAntialiasing);
    eTheme->drawEffectShadow(&painter, rect(), 3, 4);
}

QSize KPushButton::sizeHint() const
{
    if (Islands::active() && objectName() == QStringLiteral("TipCancelButton")) return QSize(30,30);
    return QPushButton::sizeHint() + QSize(8, 0);
}
