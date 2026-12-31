#include "fonticonbutton.h"
#include "UI/islands.h"
#include "globalobjects.h"
#include <QStyle>
#include <QApplication>
#include <QStyleOptionButton>
#include <QPainter>
#include <QResizeEvent>

FontIconButton::FontIconButton(QChar iconChar, const QString &content, int iconSize, int fontSize, int iconTextSpace, QWidget *parent):
    QPushButton(parent), icon(iconChar), iconFontSize(iconSize), textFontSize(fontSize), iconSpace(iconTextSpace), text(content)
{
    setAttribute(Qt::WA_StyledBackground, true);
    if (iconSpace==-1) iconSpace = 2;
    QFont buttonFont(*GlobalObjects::iconfont);
    buttonFont.setPointSize(iconFontSize);
    setFont(buttonFont);
    setContentsMargins(4, 4, 4, 4);
    preferredWidth = sizeHint().width();
    QObject::connect(this, &QPushButton::toggled, this, [=](bool toggled){
        fontColor = toggled ? selectColor : normColor;
        update();
    });
}

void FontIconButton::setText(const QString &text)
{
    this->text = text;
    sHint = QSize();
    preferredWidth = sizeHint().width();
    update();
    updateGeometry();
}

void FontIconButton::hideText(bool on)
{
    sHint = QSize();
    hideTextOn = on;
    sHint = sizeHint();
}

void FontIconButton::setNormColor(const QColor &color)
{
    normColor = color;
    update();
}

void FontIconButton::setHoverColor(const QColor &color)
{
    hoverColor = color;
    update();
}

void FontIconButton::setSelectColor(const QColor &color)
{
    selectColor = color;
    update();
}

QSize FontIconButton::sizeHint() const
{
    if(sHint.isValid()) return sHint;
    ensurePolished();
    QFont textFont(GlobalObjects::normalFont);
    textFont.setPointSizeF(GlobalObjects::fontSize(textFontSize));
    QFontMetrics fmIcon(font()), fmText(textFont);
    QSize iconSize = fmIcon.size(Qt::TextShowMnemonic, icon);
    QSize textSize = fmText.size(Qt::TextShowMnemonic, text);
    int w = 0, h = 0;
    auto margin = contentsMargins();
    if(!hideTextOn) w += textSize.width() + iconSpace;
    w += iconSize.width();
    h = qMax(iconSize.height(), textSize.height());
    w += margin.left() + margin.right();
    h += margin.top() + margin.bottom();
    QStyleOptionButton opt;
    initStyleOption(&opt);
    opt.rect.setSize(QSize(w, h));
    sHint = style()->sizeFromContents(QStyle::CT_PushButton, &opt, QSize(w, h), this);
    return sHint;
}

void FontIconButton::setContentsMargins(int left, int top, int right, int bottom)
{
    QPushButton::setContentsMargins(left, top, right, bottom);
    sHint = QSize();
    style()->polish(this);
}

void FontIconButton::setTextAlignment(int align)
{
    alignment = align;
    update();
}

void FontIconButton::paintEvent(QPaintEvent *event)
{
    if (Islands::active()) {
        using Islands::Glyph;
        QPainter p(this);
        const bool label=!hideTextOn && !text.isEmpty();
        const bool nav=objectName()==QStringLiteral("TaskTypeToolButton");
        const auto face=QRectF(rect()).adjusted(1.5,1.5,-1.5,-1.5);
        if (!nav || isChecked() || underMouse() || isDown() || hasFocus())
            Islands::keycap(p,face,isEnabled(),underMouse(),isDown(),isChecked(),hasFocus());
        const QColor ink=!isEnabled()?QColor(152,172,196):isChecked()?QColor(191,244,255):QColor(237,246,255);
        QFont f(GlobalObjects::normalFont);
        f.setPointSizeF(GlobalObjects::fontSize(textFontSize));
        const QFontMetrics fm(f);
        const int slot=qMin(width(),qMin(height(),qMax(12,fontMetrics().horizontalAdvance(icon))));
        const int space=label?iconSpace:0;
        const bool dropdown=menu() && label && width()>=slot+space+fm.horizontalAdvance(text)+22;
        const int available=width()-8-slot-space-(dropdown?13:0);
        const QString caption=label?fm.elidedText(text,Qt::ElideRight,qMax(0,available)):QString();
        const int total=slot+space+fm.horizontalAdvance(caption)+(dropdown?13:0);
        const int x=label && (alignment & Qt::AlignLeft)?contentsMargins().left():qMax(0,(width()-total)/2);
        p.translate(0,isDown()?.75:0);
        const qreal side=qMax(0,qMin(slot+2,height()-5));
        QRectF box(0,0,side,side);box.moveCenter(QPointF(x+slot*.5,height()*.5));
        const auto draw=[&](Glyph g){Islands::glyph(p,box,g,ink);};
        p.setPen(ink);
        switch(icon.unicode()) {
        case 0xe600: case 0xe667: case 0xec18: case 0xe6f3: draw(Glyph::Plus);break;
        case 0xe615: draw(Glyph::Gear);break;
        case 0xe653: draw(Glyph::Download);break;
        case 0xe69a: draw(Glyph::Check);break;
        case 0xe634: case 0xe6e2: draw(Glyph::Tune);break;
        case 0xe63a: draw(Glyph::Calendar);break;
        case 0xea8a: draw(Glyph::Search);break;
        case 0xe617: draw(Glyph::Back);break;
        case 0xe623: draw(Glyph::Chevron);break;
        case 0xec1b: case 0xe641:
            p.save();p.translate(box.center());p.rotate(icon.unicode()==0xec1b?-90:90);
            Islands::glyph(p,box.translated(-box.center()),Glyph::Chevron,ink);p.restore();break;
        case 0xe642:
            f.setWeight(QFont::DemiBold);f.setPixelSize(qMax(9,qMin(14,slot*3/4)));
            p.setFont(f);p.drawText(rect(),Qt::AlignCenter,QStringLiteral("Aa"));break;
        case 0xec19: draw(Glyph::Info);break;
        case 0xe639: draw(Glyph::List);break;
        case 0xe6e6: draw(Glyph::Capture);break;
        case 0xe633: case 0xe69d: draw(Glyph::Sort);break;
        case 0xe60b: draw(Glyph::Close);break;
        default: p.drawText(QRect(x-2,0,slot+4,height()),Qt::AlignCenter,icon);break;
        }
        if (!caption.isEmpty()) {
            p.setFont(f);
            p.drawText(QRect(x+slot+space,0,available,height()),Qt::AlignVCenter|Qt::AlignLeft,caption);
        }
        if (dropdown) {
            p.translate(x+total-6,height()*.5);p.rotate(90);
            Islands::glyph(p,QRectF(-6,-6,12,12),Glyph::Chevron,ink);
        }
        return;
    }
    QPushButton::paintEvent(event);
    QPainter painter(this);

    QColor penColor = normColor;
    if (isChecked()) penColor = selectColor;
    if (underMouse()) penColor = hoverColor;

    painter.setPen(penColor);

    QFont textFont(GlobalObjects::normalFont);
    textFont.setPointSizeF(GlobalObjects::fontSize(textFontSize));
    painter.setFont(textFont);
    QSize textSize(painter.fontMetrics().size(Qt::TextShowMnemonic, text));
    painter.setFont(font());
    QSize fontIconSize(painter.fontMetrics().size(Qt::TextShowMnemonic, icon));

    if (hideTextOn || text.isEmpty())
    {
        painter.drawText(rect(), Qt::AlignCenter, icon);
    }
    else
    {
        const int contentWidth = fontIconSize.width() + textSize.width() + iconSpace;
        int x = (alignment & Qt::AlignLeft) ? contentsMargins().left() : (width() - contentWidth) / 2;

        QRect textRect(x, 0, width(), height());
        painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, icon);

        x += fontIconSize.width() + iconSpace;
        textRect.setRect(x, 0, width() - x, height());
        painter.setFont(textFont);
        painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text);
    }

    painter.end();
}

void FontIconButton::resizeEvent(QResizeEvent *event)
{
    if(autoHideText)
    {
        if (event->size().width() < preferredWidth)
        {
            if(!hideTextOn)
            {
                hideTextOn = true;
                emit textHidden(true);
            }
        }
        else if (hideTextOn)
        {
            hideTextOn = false;
            emit textHidden(false);
        }
    }
    sHint = QSize();
    QPushButton::resizeEvent(event);
}


