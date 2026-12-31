#include "colorpreview.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QColorDialog>
#include "UI/stylemanager.h"
#include "UI/islands.h"

ColorPreview::ColorPreview(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
}

void ColorPreview::setColor(const QColor &c)
{
    useColor = true;
    color = c;
    update();
}

void ColorPreview::setPixmap(const QPixmap &p)
{
    useColor = false;
    pixmap = p;
    update();
}

void ColorPreview::setUseColorDialog(bool on)
{
    useColorDialog = on;
}

void ColorPreview::setCheckable(bool on)
{
    checkable = on;
}

void ColorPreview::setChecked(bool on)
{
    if (!checkable) return;
    isChecked = on;
    update();
}

void ColorPreview::paintEvent(QPaintEvent *event)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing, true);
    p.setRenderHints(QPainter::SmoothPixmapTransform, true);
    if (Islands::active() && useColor && color.isValid()) {
        const bool selected=checkable && isChecked;
        const bool hover=isEnabled() && (isEnter || hasFocus());
        const QRectF edge=QRectF(rect()).adjusted(1,1,-1,-1);
        const QRectF face=edge.adjusted(2.5,2.5,-2.5,-2.5);
        if(face.isEmpty())return;
        p.setOpacity(isEnabled()?1.:.55);
        p.setPen(QPen(selected||hover?Islands::accent():QColor(154,183,222,135),selected?2.:hover?1.5:1.));
        p.setBrush(QColor(17,29,51));p.drawRoundedRect(edge,9,9);
        p.setPen(Qt::NoPen);p.setBrush(color);p.drawRoundedRect(face,6,6);
        if(selected){
            // The badge is opaque so even a white or transparent sample has a visible check.
            const qreal side=qMin(16.,qMin(face.width(),face.height()));
            QRectF badge(0,0,side,side);badge.moveCenter(face.center());
            p.setBrush(QColor(14,31,58));p.setPen(QPen(QColor(226,247,255),1));p.drawEllipse(badge);
            Islands::glyph(p,badge.adjusted(1,1,-1,-1),Islands::Glyph::Check,QColor(231,250,255));
        }
        return;
    }
    QPainterPath path;
    path.addRoundedRect(0, 0, width(), height(), 4, 4);
    p.setClipPath(path);
    if (useColor)
    {
        p.fillRect(rect(), color);
    }
    else
    {
        QRect srcRect = pixmap.rect();
        float r = float(width()) / height();
        float sr = float(srcRect.width()) / srcRect.height();
        if (sr > r)
        {
            srcRect.setWidth(r * srcRect.height());
        }
        else
        {
            srcRect.setHeight(srcRect.width() / r);
        }
        srcRect.moveCenter(pixmap.rect().center());
        p.drawPixmap(rect(), pixmap, srcRect);
    }
    if ((isEnter && isEnabled()) || (checkable && isChecked))
    {
        QPen pen;
        pen.setWidth(4);
        QColor borderColor = StyleManager::getStyleManager()->enableThemeColor() ? StyleManager::getStyleManager()->curThemeColor() : QColor{67, 156, 243};
        pen.setColor(borderColor);
        p.setPen(pen);

        p.drawRoundedRect(rect(), 4, 4);
    }
    if (!isEnabled())
    {
        p.fillRect(rect(), QColor(255, 255, 255, 50));
    }
    QWidget::paintEvent(event);
}

void ColorPreview::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        if (useColor && useColorDialog)
        {
            QColor c = QColorDialog::getColor(color, this, tr("Select Color"), QColorDialog::ColorDialogOption::ShowAlphaChannel);
            if (c != color && c.isValid())
            {
                color = c;
                update();
                emit colorChanged(color);
            }
        }
        if (checkable && !isChecked)
        {
            isChecked = !isChecked;
            update();
        }
        emit click(isChecked);
    }
    QWidget::mouseReleaseEvent(event);
}

void ColorPreview::enterEvent(QEnterEvent *event)
{
    isEnter = true;
    update();
    QWidget::enterEvent(event);
}

void ColorPreview::leaveEvent(QEvent *event)
{
    isEnter = false;
    update();
    QWidget::leaveEvent(event);
}
