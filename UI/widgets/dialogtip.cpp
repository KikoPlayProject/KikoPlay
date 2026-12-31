#include "UI/islands.h"
#include "dialogtip.h"
#include <QLabel>
#include <QHBoxLayout>
#include "UI/widgets/kpushbutton.h"
#include "loadingicon.h"
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QResizeEvent>
#include "Common/notifier.h"
#include "backgroundfadewidget.h"
#include <QPainter>
#include <QPainterPath>
#include "globalobjects.h"

DialogTip::DialogTip(QWidget *parent):QWidget(parent), moveHide(false)
{
    infoText = new QLabel(this);
    infoText->setObjectName(QStringLiteral("DialogTipLabel"));
    infoText->setOpenExternalLinks(true);
    infoText->setSizePolicy(QSizePolicy::MinimumExpanding,QSizePolicy::Minimum);

    bgDarkWidget = new BackgroundFadeWidget(parent);
    bgDarkWidget->hide();
    parent->installEventFilter(this);
    moveAnime = new QPropertyAnimation(this, "pos", this);
    moveAnime->setDuration(animeDuration);
    moveAnime->setEasingCurve(QEasingCurve::OutExpo);
    QObject::connect(moveAnime,&QPropertyAnimation::finished,this, [=](){
        if (moveHide) { hide(); reserveRail(false); }
    });


    busyWidget = new LoadingIcon(Qt::white, this);
    static_cast<LoadingIcon *>(busyWidget)->hide();

    cancelBtn = new KPushButton(this);
    cancelBtn->setObjectName(QStringLiteral("TipCancelButton"));
    cancelBtn->setAccessibleName(tr("Cancel"));
    QFont cancelFont(*GlobalObjects::iconfont);
    cancelFont.setPointSize(12);
    cancelBtn->setFont(cancelFont);
    cancelBtn->setText(QChar(0xe60b));

    cancelBtn->hide();
    QObject::connect(cancelBtn, &QPushButton::clicked, this, &DialogTip::cancelClicked);

    QHBoxLayout *infoBarHLayout=new QHBoxLayout(this);
    infoBarHLayout->addWidget(busyWidget);
    infoBarHLayout->addWidget(infoText);
    infoBarHLayout->addWidget(cancelBtn);
    QObject::connect(&hideTimer,&QTimer::timeout,this,[this](){
        moveAnime->stop();
        QPoint endPos = anchor(true), startPos = pos();
        moveAnime->setStartValue(startPos);
        moveAnime->setEndValue(endPos);
        if(!bgDarkWidget->isHidden()) bgDarkWidget->hide();
        moveHide = true;
        moveAnime->start();
    });
}

void DialogTip::showMessage(const QString &msg, int type)
{
    if (type & NM_ERROR)
    {
        backColor = QColor(245, 41, 65);
    }
    else
    {
        backColor = QColor(22, 159, 230);
    }
    update();

    if (type & NM_PROCESS)
    {
        static_cast<LoadingIcon *>(busyWidget)->show();
    }
    else
    {
        static_cast<LoadingIcon *>(busyWidget)->hide();
    }
    if (type & NM_SHOWCANCEL)
    {
        cancelBtn->show();
    }
    else
    {
        cancelBtn->hide();
    }
    if (hideTimer.isActive()) hideTimer.stop();
    if (type & NM_HIDE)
    {
        hideTimer.setSingleShot(true);
        hideTimer.start(type & NM_HIDE_ONCE ? 100 : showDuration);
    }

    if(type & NM_DARKNESS_BACK)
    {
        if(bgDarkWidget->isHidden())
        {
            bgDarkWidget->move(0, 0);
            bgDarkWidget->resize(parentWidget()->width(), parentWidget()->height());
            bgDarkWidget->fadeIn();
        }
    }
    else
    {
        bgDarkWidget->hide();
    }
    const bool entering = isHidden() || moveHide;
    moveAnime->stop();
    moveHide = false;
    infoText->setAccessibleName(msg);
    fitMessage();
    move(anchor(entering));
    raise();
    if (entering) {
        show();
        moveAnime->setStartValue(anchor(true));
        moveAnime->setEndValue(anchor(false));
        moveAnime->start();
    }
}

QPoint DialogTip::anchor(bool outside) const
{
    const bool bottom = usesRail();
    const int bottomY = parentWidget()->height() - (outside ? 0 : height() + 8);
    return {(parentWidget()->width() - width()) / 2,
            bottom ? qMax(0, bottomY) : (outside ? -height() : 0)};
}

bool DialogTip::usesRail() const
{
    const auto name = parentWidget()->objectName();
    return Islands::active() && (name == QStringLiteral("LibraryWindow") || name == QStringLiteral("DownLoadWindow"));
}

void DialogTip::reserveRail(bool show)
{
    const int next = show && usesRail() ? height() + 12 : 0;
    const int delta = next - property("islandsRail").toInt();
    if (!delta) return;
    setProperty("islandsRail", next);
    auto m = parentWidget()->contentsMargins();
    m.setBottom(qMax(0, m.bottom() + delta));
    parentWidget()->setContentsMargins(m);
}

void DialogTip::fitMessage()
{
    int available = parentWidget()->width();
    {
        const auto margins = layout()->contentsMargins();
        available -= margins.left() + margins.right() + (Islands::active() ? 16 : 4);
        for (auto key : {busyWidget, static_cast<QWidget *>(cancelBtn)}) {
            if (!key->isHidden()) available -= qMax(key->sizeHint().width(), key->minimumSizeHint().width()) + layout()->spacing();
        }
    }
    infoText->setMaximumWidth(qMax(1, available));
    infoText->setText(elideMessage(infoText->accessibleName()));
    infoText->adjustSize();
    layout()->invalidate();
    adjustSize();
    reserveRail(true);
}

void DialogTip::reanchor()
{
    if (isHidden()) return;
    moveAnime->stop();
    if (moveHide) { hide(); reserveRail(false); return; }
    fitMessage();
    move(anchor(false));
}

QString DialogTip::elideMessage(const QString &msg)
{
    QFontMetrics fontMetrics = infoText->fontMetrics();
    QStringList lines = msg.split('\n');
    QStringList result;
    const int maxWidth = qMax(1, infoText->maximumWidth() - 4);
    for (const QString &l : lines)
    {
        result.append(fontMetrics.elidedText(l, Islands::active() ? Qt::ElideMiddle : Qt::ElideRight, maxWidth));
    }
    return result.join('\n');
}

bool DialogTip::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == parent() && event->type() == QEvent::Resize)
    {
        QResizeEvent *ev = static_cast<QResizeEvent *>(event);
        if (!bgDarkWidget->isHidden())
            bgDarkWidget->resize(ev->size());
        // Changing only contents margins also emits a synchronous resize.
        if (ev->size() != ev->oldSize()) reanchor();
    } else if (obj == parent() && event->type() == QEvent::StyleChange && !isHidden()) {
        QTimer::singleShot(0, this, &DialogTip::reanchor);
    }
    return QWidget::eventFilter(obj, event);
}

void DialogTip::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (Islands::active()) {
        Islands::glass(painter,rect(),Islands::Plate::Popup);
        painter.setPen(QPen(backColor,3));painter.drawLine(12,2,width()-12,2);
        return;
    }
    painter.setBrush(backColor);
    painter.setPen(Qt::NoPen);

    QPainterPath path;
    qreal left = rect().left();
    qreal right = rect().right();
    qreal top = rect().top();
    qreal bottom = rect().bottom();
    qreal r = 8;

    path.moveTo(left, top);
    path.lineTo(right, top);
    path.lineTo(right, bottom - r);

    QRectF bottomRightCorner(right - 2*r, bottom - 2*r, 2*r, 2*r);
    path.arcTo(bottomRightCorner, 0, -90);

    path.lineTo(left + r, bottom);

    QRectF bottomLeftCorner(left, bottom - 2*r, 2*r, 2*r);
    path.arcTo(bottomLeftCorner, -90, -90);

    path.closeSubpath();

    painter.drawPath(path);
}
