#include "capture.h"
#include "UI/islands.h"
#include <QScreen>
#include <QEvent>
#include <QLabel>
#include <QHBoxLayout>
#include <QPushButton>
#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include "UI/widgets/kpushbutton.h"
#include "globalobjects.h"
#include "MediaLibrary/animeworker.h"
#include "Play/Video/mpvplayer.h"
#include "Play/Playlist/playlistitem.h"
Capture::Capture(QImage &captureImage, QWidget *parent, const PlayListItem *item) : CFramelessDialog("",parent)
{
    setResizeable(false);
    imgLabel=new QLabel(this);
    imgLabel->setScaledContents(true);
    aspectRatio = captureImage.isNull() ? 16.0/9 : double(captureImage.width())/captureImage.height();
    imgLabel->setPixmap(QPixmap::fromImage(captureImage));
    imgLabel->lower();
    buttonContainer=new Islands::Panel(Islands::Plate::Strip, this);
    if (!captureImage.isNull()) buttonContainer->setProperty("islandTemp",Islands::warmth(captureImage));
    buttonContainer->setEnabled(!captureImage.isNull());
    QPushButton *copyToClipboard = new KPushButton(tr("Copy to Clipboard"), buttonContainer);
    QObject::connect(copyToClipboard, &QPushButton::clicked, this, [&captureImage,this](){
       QApplication::clipboard()->setImage(captureImage);
       CFramelessDialog::onAccept();
    });
    QPushButton *saveToFile = new KPushButton(tr("Save"), buttonContainer);
    QObject::connect(saveToFile, &QPushButton::clicked, this, [this,&captureImage](){
        QString fileName = QFileDialog::getSaveFileName(this, tr("Save Capture"),"",
                                    tr("JPEG Images (*.jpg);;PNG Images (*.png)"));
        if(!fileName.isEmpty())
        {
            captureImage.save(fileName);
            CFramelessDialog::onAccept();
        }
    });
    QPushButton *addToLibrary = new KPushButton(tr("Add To Library"), buttonContainer);
    addToLibrary->setEnabled(item && !item->animeTitle.isEmpty());
    QObject::connect(addToLibrary, &QPushButton::clicked, this, [&captureImage,item,this](){
        int curTime=GlobalObjects::mpvplayer->getTime();
        int cmin=curTime/60;
        int cls=curTime-cmin*60;
        QString info=QString("%1:%2 - %3").arg(cmin,2,10,QChar('0')).arg(cls,2,10,QChar('0')).arg(item->title);
        AnimeWorker::instance()->saveCapture(item->animeTitle, info, captureImage);
        CFramelessDialog::onAccept();
    });
    QHBoxLayout *btnHLayout = new QHBoxLayout(buttonContainer);
    btnHLayout->addWidget(copyToClipboard);
    btnHLayout->addWidget(addToLibrary);
    btnHLayout->addStretch(1);
    btnHLayout->addWidget(saveToFile);
    fitPreview();
}

void Capture::resizeEvent(QResizeEvent* event)
{
    layoutPreview();
    CFramelessDialog::resizeEvent(event);
}

void Capture::showEvent(QShowEvent *event)
{
    CFramelessDialog::showEvent(event);
    QTimer::singleShot(0,this,&Capture::fitPreview);
}

void Capture::changeEvent(QEvent *event)
{
    CFramelessDialog::changeEvent(event);
    if (buttonContainer && buttonContainer->layout() && (event->type()==QEvent::StyleChange || event->type()==QEvent::FontChange))
        QTimer::singleShot(0,this,&Capture::fitPreview);
}

void Capture::fitPreview()
{
    const auto hint=buttonContainer->layout()->sizeHint();
    hExtend=hint.height()+8;
    const int extra=Islands::active() ? contentsMargins().top()+contentsMargins().bottom()+6 : 0;
    const int width=qMax(504,hint.width()+12);
    const QRect area=screen()->availableGeometry();
    const int border=qMax(0,frameGeometry().height()-height());
    const int limit=qMax(hExtend+extra+1,area.height()-32-border);
    resize(width,int(qMin(double(limit),(width-4)/aspectRatio+hExtend+extra)));
    layoutPreview();
    if (isVisible()) {
        const QRect frame=frameGeometry();
        const QPoint pos(qBound(area.left(),frame.left(),qMax(area.left(),area.right()-frame.width()+1)),
                         qBound(area.top(),frame.top(),qMax(area.top(),area.bottom()-frame.height()+1)));
        if (pos!=frame.topLeft()) move(pos);
    }
}

void Capture::layoutPreview()
{
    const bool glass=Islands::active();
    const int top=glass ? contentsMargins().top() : 2;
    const int barTop=height()-hExtend-(glass ? contentsMargins().bottom() : 0);
    const int maxH=qMax(1,barTop-top-(glass ? 6 : 0));
    const int w=qMax(1,qRound(qMin(double(width()-4),maxH*aspectRatio)));
    const int h=qRound(qBound(1.0,w/aspectRatio,double(maxH)));
    imgLabel->setGeometry((width()-w)/2,top+(maxH-h)/2,w,h);
    buttonContainer->setGeometry(0,barTop,width(),hExtend);
}
