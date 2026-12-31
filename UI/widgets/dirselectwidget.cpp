#include "dirselectwidget.h"
#include "UI/islands.h"
#include <QLineEdit>
#include <QEvent>
#include <QPainter>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFileDialog>
#include <QStorageInfo>
#include <QSettings>
#include <QApplication>
#include "Download/util.h"
#include "UI/ela/ElaComboBox.h"
#include "UI/widgets/kpushbutton.h"
#include "globalobjects.h"
DirSelectWidget::DirSelectWidget(QWidget *parent) : QWidget(parent), dirChanged(false)
{
    dirList = GlobalObjects::appSetting->value("Download/PathList", QStringList()).toStringList();
    dirEdit = new ElaComboBox(this);
    static_cast<ElaComboBox *>(dirEdit)->setEditable(true);
    dirEdit->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Minimum);
    dirEdit->addItems(dirList);
    dirEdit->setCurrentIndex(0);
    QFont dirEditFont(GlobalObjects::normalFont);
    dirEditFont.setPointSizeF(GlobalObjects::fontSize(13));
    dirEdit->setFont(dirEditFont);


    // Keep the native edit/caret out of the overlaid free-space label.
    class DiskLabel final : public QLabel {
    public:
        explicit DiskLabel(QComboBox *box):QLabel(box),box(box),base(box->lineEdit()->textMargins()){}
    protected:
        void paintEvent(QPaintEvent *e) override {
            if(!Islands::active()){QLabel::paintEvent(e);return;}
            QPainter p(this);
            p.setPen(isEnabled()?QColor(195,233,255):QColor(162,176,201));
            p.drawText(contentsRect(),Qt::AlignRight|Qt::AlignVCenter|Qt::TextSingleLine,text());
        }
        void resizeEvent(QResizeEvent *e) override {QLabel::resizeEvent(e);reserve();}
        void changeEvent(QEvent *e) override {QLabel::changeEvent(e);if(e->type()==QEvent::StyleChange)reserve();}
    private:
        void reserve(){
            auto line=box->lineEdit();if(!line)return;
            auto m=base;if(Islands::active())m.setRight(base.right()+width()+12);
            if(line->textMargins()!=m)line->setTextMargins(m);
        }
        QComboBox *box;
        QMargins base;
    };
    QLabel *spaceTip=new DiskLabel(dirEdit);
    spaceTip->setObjectName(QStringLiteral("SpaceTip"));
    QHBoxLayout *dirHLayout=new QHBoxLayout();
    dirHLayout->addStretch(1);
    dirHLayout->addWidget(spaceTip);
    dirHLayout->addSpacing(32);
    dirHLayout->setContentsMargins(0, 0, 0, 0);
    QFont spaceTipFont(GlobalObjects::normalFont);
    spaceTipFont.setPointSizeF(GlobalObjects::fontSize(8));
    spaceTip->setFont(spaceTipFont);
    dirEdit->setLayout(dirHLayout);
    freeSpace=getAvailableBytes(getDir());
    spaceTip->setText(formatSize(false,freeSpace));

    QObject::connect(dirEdit,&QComboBox::editTextChanged,[this,spaceTip](const QString &dir){
        freeSpace=getAvailableBytes(dir);
        spaceTip->setText(formatSize(false,freeSpace));
		dirChanged = true;
    });

    QPushButton *selectDir = new KPushButton(this);
    GlobalObjects::iconfont->setPointSize(16);
    selectDir->setFont(*GlobalObjects::iconfont);
    selectDir->setText(QChar(0xe616));
    selectDir->setFixedHeight(40);

    QObject::connect(selectDir,&QPushButton::clicked,[this](){
        QString directory = QFileDialog::getExistingDirectory(this,
                                    tr("Select folder"), "",
                                    QFileDialog::DontResolveSymlinks | QFileDialog::ShowDirsOnly);
        if (!directory.isEmpty())
        {
            dirEdit->setCurrentText(directory);
        }
    });

    QHBoxLayout *dirGroupHLayout=new QHBoxLayout(this);
    dirGroupHLayout->setContentsMargins(0,0,0,0);
    dirGroupHLayout->setSpacing(0);
    dirGroupHLayout->addWidget(dirEdit);
    dirGroupHLayout->addWidget(selectDir);
}

DirSelectWidget::~DirSelectWidget()
{
    QString newDir(getDir());
    if(!dirList.contains(newDir))
    {
        if(dirList.count()>4)
            dirList.pop_back();
        dirList.prepend(newDir);
    }
	else
	{
		dirList.move(dirList.indexOf(newDir), 0);
	}
	if (dirChanged)
	{
		GlobalObjects::appSetting->setValue("Download/PathList", dirList);
	}
}

void DirSelectWidget::setDir(const QString &dir)
{
    dirEdit->setCurrentText(dir);
}

QString DirSelectWidget::getDir() const
{
    QDir dir(dirEdit->currentText());
    return dir.absolutePath();
}

bool DirSelectWidget::isValid()
{
    QDir dir(dirEdit->currentText());
    if(dirEdit->currentText().trimmed().isEmpty() || !dir.exists())
    {
        return false;
    }
    return true;
}

qint64 DirSelectWidget::getAvailableBytes(const QString &dir)
{
    QStorageInfo storage(dir);
    qint64 availableBytes=storage.bytesAvailable();
    if(availableBytes<0)availableBytes=0;
    return availableBytes;
}
