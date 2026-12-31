#include "mpvconfediror.h"
#include "UI/islands.h"
#include <QEvent>
#include <QSignalBlocker>
#include <QLabel>
#include <QTabWidget>
#include <QTabBar>
#include <QVBoxLayout>
#include <QSyntaxHighlighter>
#include <QPlainTextEdit>
#include "UI/widgets/fonticonbutton.h"
#include "Common/notifier.h"
#include "UI/inputdialog.h"
#include "UI/widgets/kplaintextedit.h"
#include "globalobjects.h"
#include "Play/Video/mpvplayer.h"

namespace
{
class OptionHighLighter : public QSyntaxHighlighter
{
public:
    explicit OptionHighLighter(QPlainTextEdit *editor):QSyntaxHighlighter(editor->document())
    {
        editor->installEventFilter(this);
        applyColors();
        optionRe.setPattern("\\s*([^#=\"]+)=?(.*)\n?");
        commentRe.setPattern("\\s*#.*\n?");
    }
    void applyColors()
    {
        island = Islands::active();
        optionNameFormat.setForeground(island ? QColor(155,218,255) : QColor(41,133,199));
        optionContentFormat.setForeground(island ? QColor(255,200,144) : QColor(245,135,31));
        commentFormat.setForeground(island ? QColor(178,196,222) : QColor(142,142,142));
    }
    bool eventFilter(QObject *editor, QEvent *event) override
    {
        if (event->type()==QEvent::StyleChange && island!=Islands::active()) {
            const QSignalBlocker guard(editor);
            applyColors();
            rehighlight();
        }
        return false;
    }
    // QSyntaxHighlighter interface
protected:
    virtual void highlightBlock(const QString &text)
    {
        //int index= commentRe.indexIn(text);
        auto match = commentRe.match(text);
        if (match.hasMatch())
        {
            setFormat(match.capturedStart(0), match.capturedLength(0), commentFormat);
            return;
        }
        //if(index!=-1)
        //{
        //    setFormat(index, commentRe.matchedLength(), commentFormat);
        //    return;
        //}
        //index = optionRe.indexIn(text);
        match = optionRe.match(text);
        if (match.hasMatch())
        //if (index>-1)
        {
            QStringList opList = match.capturedTexts();
            // int opNamePos = optionRe.pos(1), opContentPos = optionRe.pos(2);
            int opNamePos = match.capturedStart(1), opContentPos = match.capturedStart(2);
            if (opNamePos>-1)
            {
                setFormat(opNamePos, opList.at(1).length(), optionNameFormat);
            }
            if (opContentPos>-1)
            {
                setFormat(opContentPos, opList.at(2).length(), optionContentFormat);
            }
        }
    }
private:
    bool island = false;
    QTextCharFormat optionNameFormat;
    QTextCharFormat optionContentFormat;
    QTextCharFormat commentFormat;
    QRegularExpression optionRe,commentRe;
};
}
MPVConfEdiror::MPVConfEdiror(QWidget *parent) : CFramelessDialog(tr("MPV Configuration"), parent, true), hasRemoved(false), currentRemoved(false)
{
    QLabel *tipLable = new QLabel(tr("One option per line, without the leading \"--\". "
                                     "Some options take effect after restart"), this);
    tipLable->setWordWrap(true);
    tab = new QTabWidget(this);
    tab->setObjectName(QStringLiteral("MpvGroups"));
    tab->setTabsClosable(true);
    QFont tabFont(GlobalObjects::normalFont);
    tabFont.setPointSizeF(GlobalObjects::fontSize(11));
    tab->setFont(tabFont);

    FontIconButton *addGroup = new FontIconButton(QChar(0xe6f3), "", 14, 10, 2, this);
    addGroup->setObjectName(QStringLiteral("FontIconToolButton"));
    addGroup->setAccessibleName(tr("Add MPV Option Group"));
    addGroup->setToolTip(addGroup->accessibleName());
    addGroup->setContentsMargins(2, 2, 2, 2);
    tab->setCornerWidget(addGroup, Qt::TopRightCorner);

    QVBoxLayout *dialogVLayout = new QVBoxLayout(this);
    dialogVLayout->addWidget(tipLable);
    dialogVLayout->addWidget(tab);

    QObject::connect(addGroup, &FontIconButton::clicked, this, [this](){
        LineInputDialog input(tr("Add MPV Option Group"), tr("Name"), "", "DialogSize/AddMPVOptionGroup", false, this);
        if(QDialog::Accepted == input.exec())
        {
            for(const OptionGroup &g : optionGroups)
            {
                if(g.groupKey == input.text)
                {
                    showMessage(tr("Group \"%1\" already exists").arg(input.text), NM_ERROR | NM_HIDE);
                    return;
                }
            }
            optionGroups.append(OptionGroup());
            OptionGroup &group = optionGroups.back();
            group.changed = true;
            group.editor = new KPlainTextEdit(tab);
            group.editor->setObjectName(QStringLiteral("MPVConfEditor"));
            group.groupKey = input.text;
            int index = tab->addTab(group.editor, group.groupKey);
            QFont editorFont(QStringLiteral("Consolas"));
            editorFont.setPointSizeF(GlobalObjects::fontSize(12));
            group.editor->setFont(editorFont);
            bindEditor(group.editor);
            tab->setCurrentIndex(index);
        }
    });

    QObject::connect(tab, &QTabWidget::tabCloseRequested, this, [this](int index){
        if(index <= 0 || index >= optionGroups.size()) return;
        hasRemoved = true;
        currentRemoved = optionGroups[index].groupKey == GlobalObjects::mpvplayer->currentOptionGroup();
        if (currentRemoved) currentRemovedName = optionGroups[index].groupKey;
        optionGroups.remove(index);
        QWidget *removed = tab->widget(index);
        tab->removeTab(index);
        removed->deleteLater();
    });

    loadOptions();
    setSizeSettingKey("DialogSize/MPVConfEdiror", QSize(600, 500));
}

void MPVConfEdiror::onAccept()
{
    bool optionChanged = hasRemoved || currentRemoved;
    for (const OptionGroup &g : optionGroups)
    {
        if (g.changed)
        {
            optionChanged = true;
            break;
        }
    }
    if (!optionChanged)
    {
        CFramelessDialog::onAccept();
    }
    QVector<QStringList> optionsGroupList;
    QStringList optionGroupKeys;
    bool currentChanged = false;
    for (const OptionGroup &g : optionGroups)
    {
        if (g.changed && g.groupKey == GlobalObjects::mpvplayer->currentOptionGroup())
        {
            currentChanged = true;
        }
        if (g.groupKey == "default")
        {
            if (g.changed)
            {
                GlobalObjects::appSetting->setValue("Play/MPVParameters",g.editor->toPlainText());
            }
            continue;
        }
        optionGroupKeys.append(g.groupKey);
        optionsGroupList.append(g.editor->toPlainText().split('\n'));
    }
    GlobalObjects::appSetting->setValue("Play/ParameterGroupKeys", optionGroupKeys);
    GlobalObjects::appSetting->setValue("Play/MPVParameterGroups", QVariant::fromValue(optionsGroupList));
    GlobalObjects::mpvplayer->loadOptions();
    if (currentRemoved)
    {
        Notifier::getNotifier()->showMessage(Notifier::PLAYER_NOTIFY, tr("Option Group \"%1\" has been removed, switch to default").arg(currentRemovedName));
        GlobalObjects::mpvplayer->setOptionGroup("default");
    }
    else if (currentChanged)
    {
        GlobalObjects::mpvplayer->setOptionGroup(GlobalObjects::mpvplayer->currentOptionGroup());
        Notifier::getNotifier()->showMessage(Notifier::PLAYER_NOTIFY, tr("Reload Option Group \"%1\"").arg(GlobalObjects::mpvplayer->currentOptionGroup()));
    }
    CFramelessDialog::onAccept();
}

void MPVConfEdiror::bindEditor(QPlainTextEdit *editor)
{
    new OptionHighLighter(editor);
    editor->setAccessibleName(tab->tabText(tab->indexOf(editor)));
    connect(editor, &QPlainTextEdit::textChanged, this, [this, editor]{
        const int i = tab->indexOf(editor);
        if (i < 0 || i >= optionGroups.size() || !editor->document()->isModified()) return;
        optionGroups[i].changed = true;
        tab->setTabText(i, "*" + optionGroups[i].groupKey);
    });
}

void MPVConfEdiror::loadOptions()
{
    QFile defaultOptionFile(":/res/mpvOptions");
    defaultOptionFile.open(QFile::ReadOnly);
    QStringList defaultOptions = GlobalObjects::appSetting->value("Play/MPVParameters", QString(defaultOptionFile.readAll())).toString().split('\n');
    QVector<QStringList> optionsGroupList = GlobalObjects::appSetting->value("Play/MPVParameterGroups").value<QVector<QStringList>>();
    optionsGroupList.prepend(defaultOptions);

    QString curOptionGroup = GlobalObjects::appSetting->value("Play/DefaultParameterGroup", "default").toString();
    QStringList optionGroupKeys = GlobalObjects::appSetting->value("Play/ParameterGroupKeys").toStringList();
    optionGroupKeys.prepend("default");

    if(optionGroupKeys.size() < optionsGroupList.size())
    {
        optionsGroupList.resize(optionGroupKeys.size());
    }
    optionGroups.resize(optionGroupKeys.size());
    QFont font(QStringLiteral("Consolas"));
    font.setPointSizeF(GlobalObjects::fontSize(12));
    for(int i = 0; i < optionGroupKeys.size(); ++i)
    {
        OptionGroup &group = optionGroups[i];
        group.changed = false;
        group.editor = new KPlainTextEdit(tab);
        group.editor->setObjectName(QStringLiteral("MPVConfEditor"));
        group.groupKey = optionGroupKeys[i];
        tab->addTab(group.editor, group.groupKey);
        tab->setTabToolTip(i, group.groupKey);
        if (i == 0) {
            auto *bar = tab->tabBar();
            for (auto side : {QTabBar::LeftSide, QTabBar::RightSide}) {
                if (auto *button = bar->tabButton(i, side)) {
                    bar->setTabButton(i, side, nullptr);
                    button->deleteLater();
                }
            }
        }
        group.editor->blockSignals(true);
        group.editor->setPlainText(optionsGroupList[i].join('\n'));
        group.editor->setFont(font);
        bindEditor(group.editor);

        group.editor->blockSignals(false);
    }
}
