#include "islands.h"
#include "stylemanager.h"
#include "ela/ElaTheme.h"
#include "globalobjects.h"
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QSlider>
#include <QStyleOption>
#include <QSettings>
#include <QCache>
#include <algorithm>

namespace Islands {
namespace {
bool enabled = false;
QCache<QString,QImage> fields(12*1024); // KiB; background only, never text or video
QMap<ElaThemeType::ThemeColor,QColor> saved;
void palette(bool on) {
    using namespace ElaThemeType;
    if (on) {
        const QMap<ThemeColor,QColor> colors = {
            {PrimaryNormal,accent()}, {PrimaryHover,QColor(183,229,255)}, {PrimaryPress,QColor(109,163,227)},
            {BasicText,QColor(241,246,255)}, {BasicTextInvert,QColor(12,24,49)},
            {BasicDetailsText,QColor(197,209,233)}, {BasicTextNoFocus,QColor(184,199,227)},
            {BasicTextDisable,QColor(139,152,181)}, {BasicBorder,QColor(93,110,148)},
            {BasicBorderDeep,QColor(116,136,174)}, {BasicBorderHover,QColor(161,207,250)},
            {BasicBase,QColor(44,55,83)}, {BasicBaseDeep,QColor(30,39,62)},
            {BasicHover,QColor(63,80,116)}, {BasicPress,QColor(53,64,100)},
            {PopupBase,QColor(27,36,59)}, {PopupHover,QColor(57,74,111)},
            {PopupBorder,QColor(97,116,150)}, {DialogBase,QColor(22,31,52)},
            {DialogLayoutArea,QColor(31,40,65)}, {ScrollBarHandle,QColor(143,166,208)},
            {BasicChute,QColor(96,112,148)}, {BasicIndicator,accent()}
        };
        for(auto i=colors.cbegin();i!=colors.cend();++i) {
            if (!saved.contains(i.key())) saved[i.key()]=eTheme->getThemeColor(Dark,i.key());
            eTheme->setThemeColor(Dark,i.key(),i.value());
        }
    } else if (!saved.isEmpty()) {
        for(auto i=saved.cbegin();i!=saved.cend();++i) eTheme->setThemeColor(Dark,i.key(),i.value());
        saved.clear();
    }
}
void glow(QPainter &p,QRectF r,qreal x,qreal y,QColor c) {
    QRadialGradient g(r.left()+x*r.width(),r.top()+y*r.height(),qMax(r.width(),r.height())*.66);
    g.setColorAt(0,c); c.setAlpha(0);g.setColorAt(1,c);p.fillRect(r,g);
}
void lights(QPainter &p,QRectF r,int t,bool overlay) {
    if(!overlay) p.fillRect(r,QColor(12,18,34));
    glow(p,r,.04,.06,QColor(68,148,215,(overlay?43:95)-t*12));
    glow(p,r,.82,1.02,QColor(109,86,171,overlay?43:95));
    glow(p,r,.98,.12,QColor(245,148,112,(overlay?33:57)+t*14));
}
}
bool active(){return enabled;}
void init(){enabled=GlobalObjects::appSetting->value(key).toString()==QStringLiteral("islands");}
void refresh(){fields.clear();for(auto w:QApplication::topLevelWidgets()) w->update();}
void choose(bool on){
    GlobalObjects::appSetting->setValue(key,on?QStringLiteral("islands"):QStringLiteral("classic"));
    if(on==enabled)return;
    enabled=on;
    auto m=StyleManager::getStyleManager();
    m->initStyle(m->getCondVariable("hasBackground"));
    refresh();
}
QColor accent(){
    auto m=StyleManager::getStyleManager();
    if(!m->enableThemeColor() || !m->curThemeColor().isValid())return QColor(155,218,255);
    QColor c=m->curThemeColor();
    return QColor::fromHsl(c.hslHue(),qMin(c.hslSaturation(),222),qMax(195,c.lightness()));
}
QString sheet(const QString &base){
    palette(enabled);
    fields.clear();
    if(!enabled)return base;
    return base+QString::fromLatin1(R"QSS(
QMainWindow#MainWindow { background: #10182b; }
ElaTheme {qproperty-primaryNormalDark:%1; qproperty-primaryHoverDark:#c7eaff; qproperty-primaryPressDark:#87b7eb;}
QWidget#widgetPagePlay, QWidget#LibraryWindow, QWidget#DownLoadWindow {background:transparent;}
QToolButton#PageButton {color:#c6d4ef; border-radius:15px; background:transparent;}
QToolButton#PageButton:hover, QToolButton#PageButton:focus {color:#f6faff; background:#364b70;}
QToolButton#PageButton:checked, QToolButton#PageButton:pressed {color:#10203b; background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %1,stop:1 #cebfff);}
QPushButton#PlayerContentButton {background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #304e74,stop:1 #262942);border:1px solid #819bc4;color:#f1f7ff;}
QPushButton#PlayerContentButton:hover, QPushButton#PlayerContentButton:focus {border-color:%1;background:#38567e;}
QLabel#IslandsHomeMark, QLabel#ListTitleLabel, QLabel#RecentlyPlayedTip {color:#d7ecff;}
QWidget#RecentItem {background:rgba(25,38,67,213);border-radius:10px;padding:0;}
QPushButton#RecentItemDeleteButton {min-height:22px;min-width:22px;padding:0;}
QWidget#RecentItem:hover {background:#365074;}
ListWindow {background:rgba(16,26,48,224);border-radius:12px;}
QTreeView#playlist, QTreeView#danmulist, QListView#sublist {background:rgba(15,25,45,185);border:1px solid #435373;border-radius:10px;selection-color:%1;}
QToolButton#ListEditButton:hover, QPushButton#ListSearchButton:hover, QPushButton#PlaySideButton:checked {color:%1;background:#324769;border-radius:7px;}
QWidget#OptionMenu, QWidget#PlayInfoBar, QWidget#ListInfoBar {border:1px solid #718cb3; border-radius:12px; color:#f4f8ff;background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 rgba(35,52,82,248),stop:.55 rgba(19,28,50,246),stop:1 rgba(48,43,73,247));}
QWidget#DanmuStatisBar {qproperty-barColor:rgba(118,190,247,120);}
QLabel#DanmuSecondaryLabel {color:#d1e2fa;}
QLabel#DanmuEmptyLabel {background:#182742;color:#d1e2fa;border:1px solid #47638a;border-radius:10px;}
QLabel#DanmuTypeValue, QLabel#DanmuStatValue {color:#f2f8ff;}
QTreeView#DanmuCommentView::item:hover {background:#243c60;}
QTreeView#DanmuCommentView::item:selected:hover {background:#354f76;}
ClickSliderColorStyle {qproperty-handleColor:#e8f9ff;}
QLabel#TimeInfoTip {color:#f2f8ff; background:rgba(15,29,53,241);border:1px solid #7c9dc2;border-radius:7px;padding:3px 8px;}
QLabel#ProgressPreview {background:#1c2b48;}
QLineEdit#LaunchDanmuEdit {background:#c8d8f1; color:#101d35;placeholder-text-color:#405471;border-radius:14px;}
QLineEdit#LaunchDanmuEdit:focus {background:#edf6ff;color:#0f1c34;}
QPushButton#LaunchOptionButton {color:#162746;}
QWidget#OptionMenu QPushButton#MenuCheckButton {font-size:14px; min-width:26px; padding:5px 8px;}

QDialog, QDialog#framelessDialog_O { background: #151f36; color: #eef4ff; }
QWidget#SettingItemAreaContainer, QWidget#widgetPlayControl, QWidget#widgetPlayInfo {background: transparent; border:none;}
QLabel#SettingItemAreaTitle {color:%1;}
QLabel#labelTime {color:#f5f9ff;}
QListWidget#SettingPageList::item {color:#dae6fa;}
QListWidget#SettingPageList::item:hover {background:#2f405e;}
QListWidget#SettingPageList::item:selected {background:#30496b;color:%1;}
QPushButton#PlayControlButton {color:#eff6ff;}
QPushButton#PlayControlButton:hover {color:%1;}
QPushButton#PlayControlButton:disabled {color:#939fb7;}
QWidget#PageTurningContainer, QScrollArea#AppBar {background:transparent;}
QLabel#labelTitle, QLabel#RecentItemLabel, QLabel#AnimeDetailTitle, QLabel#TaskTitleLabel {color:#f0f6ff;}
QLabel#RecentItemTimeLabel, QLabel#AnimeDetailViewInfo, QLabel#LibraryCountTip, QLabel#TaskTimeLabel, QLabel#SettingDescLabel, QLabel#ResTotalPage {color:#bed1eb;}
QLabel#AnimeDetailInfoTitle, QLabel#ServerAddressTip, QLabel#DownSpeedLabel {color:%1;}
QLabel#UpSpeedLabel {color:#ffc59f;}
QWidget#AnimeDetailTagList, QWidget#DanmuSummaryPanel, QWidget#DanmuDetailPanel, QWidget#PoolItem, QFrame#SponsorCard {background:rgba(47,64,98,193);border-radius:9px;}
QWidget#TaskBlockView {qproperty-borderColor:#7994b7; qproperty-fColor:%1; qproperty-uColor:#475577;}
QWidget#TaskPeerView {qproperty-borderColor:#7994b7; qproperty-barColor:%1; qproperty-backgroundColor:#354567;}
QPushButton#TaskTypeToolButton {qproperty-normColor:#d4e6ff;qproperty-hoverColor:#e9f4ff;qproperty-selectColor:%1;}
QPushButton#TaskTypeToolButton:hover, QPushButton#FontIconToolButton:hover, QPushButton#PageTurningToolButton:hover, QPushButton#LibraryButton:hover {background:#344b6d;color:#e5f4ff;}
QPushButton#TaskTypeToolButton:checked, QToolButton#DownloadInfoPageButton:checked, QToolButton#DialogPageButton:checked, QPushButton#LibraryButton:checked {background:#304669; color:%1;}
QPushButton#LibraryButton, QPushButton#TagButton {background:#263854;color:#e4edff;border-radius:8px;}
QTreeView, QTableView, QListView#DownloadView, QTreeView#BgmListView, QTreeView#LabelView, QTreeView#DanmuCommentView, TorrentTreeView, ResSearchWindow QTreeView {background:rgba(15,25,45,218);alternate-background-color:#1b2a46;color:#e5efff;border-radius:10px;selection-color:#eff8ff;}
QListView#AnimeListView {background:transparent;qproperty-itemBorderColor:%1;}
QTreeView#BgmListView::item:selected, QTreeView#DanmuCommentView::item:selected, QTableView::item:selected {background:#354f76;color:#f1f7ff;}
QHeaderView, QDialog QHeaderView, QHeaderView#BgmListHeader, QHeaderView#DanmuCommentHeader {background:transparent;color:#cde0f7;}
QHeaderView::section, QDialog QHeaderView::section, QHeaderView#BgmListHeader::section, QHeaderView#DanmuCommentHeader::section {background:#273958;color:#d8eaff;border-color:#4d6487;}
QHeaderView::section:hover {background:#39537a;}
QSplitter::handle, QSplitter#LabelSplitter::handle, QSplitter#NormalSplitter::handle {background:#3e5274;}
QSplitter::handle:hover {background:%1;}
QProgressBar#DownloadItemProgress {background:#47577a;}
QProgressBar::chunk, QProgressBar#DownloadItemProgress::chunk {background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %1,stop:1 #c3b2ff);}
QDialog#framelessDialog, QDialog#framelessDialog_O {background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #1e3250,stop:.46 #111b30,stop:1 #272341);border-color:#62789e;}
QDialog QLabel:disabled, QDialog QAbstractButton:disabled, QLineEdit:disabled {color:#a2b0c9;}
QDialog QScrollArea, QListWidget#SettingPageList {background:transparent;}
QListWidget#SettingPageList::item:focus {color:#eaf7ff;background:#37557b;}
QListWidget#DanmuSearchResList, QListWidget#SelectedDanmuView, QListWidget#MatchEpListView, QListWidget#SourceOrderView, QListWidget#ScanFolderView, QListView#TranslatorConfView {background:#162440; color:#edf4ff; selection-background-color:#35547a;selection-color:#edf6ff;}
QLineEdit, QPlainTextEdit, QTextEdit, QDateEdit, QDateTimeEdit, QTimeEdit, QKeySequenceEdit QLineEdit {background:#1c2944; color:#e7f0ff; selection-background-color:#48639a;selection-color:#f4f8ff;}
QKeySequenceEdit#KeyEdit QLineEdit {background:transparent; border:0; padding:0px 9px; margin:0; color:#eff6ff; font-weight:600;}
QKeySequenceEdit#KeyEdit QLineEdit:disabled {color:#a7b8d2;}
QLabel#KeyEditWarning {background:#512d43;color:#ffd6d9;border:1px solid #b26f81;border-radius:7px;padding:5px 9px;}
KLineEdit {border:1px solid #667ea3;border-radius:6px;}
KLineEdit:focus {border-color:%1;}
QLineEdit#ListFilterLineEdit, QLineEdit#DownloadSearchEdit, QLineEdit#DanmuSearchEdit, QLineEdit#TagFilterLineEdit, LibraryWindow QLineEdit#FilterEdit, ResSearchWindow QLineEdit#FilterEdit, QLineEdit#PageEdit {background:#263957; color:#eff5ff;}
QLineEdit#ListFilterLineEdit:focus, QLineEdit#DownloadSearchEdit:focus,QLineEdit#DanmuSearchEdit:focus, LibraryWindow QLineEdit#FilterEdit:focus, ResSearchWindow QLineEdit#FilterEdit:focus {background:#385578;color:#f5f9ff;}
KPushButton {background:#293c5d; border-color:#566f95; border-radius:7px; color:#e4eeff;}
KPushButton:hover,KPushButton:focus {background:#355377; border-color:%1;}
KPushButton:checked, KPushButton:pressed {background:#414974; color:%1;}
KPushButton:disabled {background:#273046;color:#9eabc5;}
QPlainTextEdit#MPVConfEditor {background:#142139; color:#e6f2ff; border:1px solid #50678b; padding:6px; selection-background-color:#446194; selection-color:#f7faff;}
QPlainTextEdit#MPVConfEditor:focus {border-color:%1;}
SearchWidget {background:#203454;border-radius:8px;border:1px solid #536f98;}
SearchWidget QLineEdit {background:#142239;color:#e9f2ff;border:1px solid #7693b8;border-radius:7px;padding:4px;}
SearchWidget QLineEdit:focus {border-color:%1;}
QTabWidget#MpvGroups QTabBar::tab:selected {background:#334f77; color:#d9f4ff; border-bottom:2px solid %1;}
QTabWidget#MpvGroups QTabBar::tab:pressed {background:#203651;}
QTabBar::tab {background:#243351;color:#d9e7ff;}
QTabBar::tab:selected, QTabBar::tab:hover {background:#344c74;color:%1;}
QMenu#AppMenu {background:#1a2945;color:#e9f0ff;border:1px solid #61799b;border-radius:12px;}
QPushButton#AppRefreshBtn, AppBarBtn {color:#e8f4ff;background:#263958;border:1px solid #59779c;border-radius:7px;}
QPushButton#AppRefreshBtn:hover, AppBarBtn:hover {background:#395677;border-color:#8de6ff;}
QPushButton#AppRefreshBtn:pressed, AppBarBtn:pressed {background:#152947;border-color:#83bad6;}
QPushButton#AppRefreshBtn:focus, AppBarBtn:focus {border-color:#adf1ff;}
QPushButton#AppRefreshBtn:disabled, AppBarBtn:disabled {background:#273147;color:#9dadc5;border-color:#404d69;}
QListView#AppView {background:transparent;color:#e8f4ff;}
QToolTip {background:#1d2d4b;color:#eff5ff;border:1px solid #7b91b5;border-radius:5px;padding:4px;}
)QSS").arg(accent().name());
}
int warmth(const QImage &image){
    if(image.isNull())return 0;
    const QImage grid=image.scaled(12,8,Qt::IgnoreAspectRatio,Qt::FastTransformation);
    int sum=0,n=0;
    for(int y=0;y<grid.height();++y)for(int x=0;x<grid.width();++x){
        auto c=grid.pixelColor(x,y);if(c.alpha()<128) continue;
        sum+=c.red()-c.blue();++n;
    }
    return !n ? 0 : qBound(-2,qRound(sum/(32.*n)),2);
}
void field(QPainter &p,QRectF box,int temp,bool overlay){
    if(box.isEmpty())return;
    qreal d=p.device()->devicePixelRatioF();
    QSize pixels(qCeil(box.width()*d),qCeil(box.height()*d));
    const qint64 cost=(qint64(pixels.width())*pixels.height()*4+1023)/1024;
    if(cost>fields.maxCost()){lights(p,box,temp,overlay);return;}
    const auto id=QStringLiteral("%1/%2/%3/%4/%5").arg(pixels.width()).arg(pixels.height()).arg(d).arg(temp).arg(overlay);
    auto img=fields.object(id);
    if(!img){
        img=new QImage(pixels,QImage::Format_ARGB32_Premultiplied);
        if(img->isNull()){delete img;lights(p,box,temp,overlay);return;}
        img->setDevicePixelRatio(d);img->fill(Qt::transparent);
        {QPainter q(img);lights(q,QRectF(QPointF(),box.size()),temp,overlay);}
        fields.insert(id,img,int(cost));
    }
    p.drawImage(box.topLeft(),*img);
}
void glass(QPainter &p,QRectF r,Plate kind,int temp,bool focus){
    if(r.width()<4||r.height()<4)return;
    p.save();p.setRenderHint(QPainter::Antialiasing);
    const qreal px=1./p.device()->devicePixelRatioF();
    r.adjust(px/2,px/2,-px/2,-px/2);
    bool selected=kind==Plate::Selected, bar=kind==Plate::Bar;
    const qreal rad=qMin(qMin(r.width(),r.height())/2,bar?22.:selected?10.:15.);
    p.setPen(Qt::NoPen);
    if(!selected)for(int i=3;i>=1;--i){
        p.setBrush(QColor(3,7,24,10+6*(3-i)));p.drawRoundedRect(r.adjusted(-i,0,i,2*i),rad+i,rad+i);
    }
    QLinearGradient fill(r.topLeft(),r.bottomRight());
    fill.setColorAt(0,selected?QColor(54,95,139,248):QColor(41,60,91,232));
    fill.setColorAt(.52,selected?QColor(53,71,117,248):QColor(22,31,54,239));
    fill.setColorAt(1,QColor(50+temp*7,44,78-temp*4,237));
    p.setBrush(fill);p.drawRoundedRect(r,rad,rad);
    QLinearGradient rim(r.topLeft(),r.bottomRight());
    rim.setColorAt(0,QColor(227,251,255,195));rim.setColorAt(.25,QColor(158,206,255,88));
    rim.setColorAt(.6,QColor(151,166,219,38));rim.setColorAt(1,QColor(255,207,194,130));
    p.setBrush(Qt::NoBrush);p.setPen(focus?QPen(accent(),2*px):QPen(QBrush(rim),px));
    p.drawRoundedRect(r,rad,rad);
    p.setPen(QPen(QColor(229,245,255,24),px));p.drawRoundedRect(r.adjusted(px,px,-px,-px),rad-px,rad-px);
    p.restore();
}
// Geometry adapted from the Glass Islands web icons (24 DIP viewBox).
void glyph(QPainter &p,QRectF box,Glyph icon,QColor ink){
    p.save();p.setRenderHint(QPainter::Antialiasing);p.translate(box.topLeft());p.scale(box.width()/24.,box.height()/24.);
    QPainterPath a;
    switch(icon){
    case Glyph::Play:
        a.moveTo(6,5.4);a.quadTo(6,3.1,8,4.3);a.lineTo(19.3,10.9);a.quadTo(21.2,12,19.3,13.1);
        a.lineTo(8,19.7);a.quadTo(6,20.9,6,18.6);a.closeSubpath();break;
    case Glyph::Pause:for(int x:{5,14})a.addRoundedRect(QRectF(x,4,5,16),1.6,1.6);break;
    case Glyph::Previous:p.translate(24,0);p.scale(-1,1);[[fallthrough]];
    case Glyph::Next:a.moveTo(4,5);a.lineTo(15,12);a.lineTo(4,19);a.closeSubpath();a.addRoundedRect(QRectF(17,5,2.6,14),1.3,1.3);break;
    case Glyph::Stop:a.addRoundedRect(QRectF(5,5,14,14),3,3);break;
    case Glyph::PlayPause:a.moveTo(2,5);a.lineTo(12,12);a.lineTo(2,19);a.closeSubpath();
        for(int x:{14,20})a.addRoundedRect(QRectF(x,5,2.6,14),1,1);break;
    default:break;
    }
    if(!a.isEmpty()){p.fillPath(a,ink);p.restore();return;}
    p.setPen(QPen(ink,1.95,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
    auto line=[&](int x,int y,int u,int v){a.moveTo(x,y);a.lineTo(u,v);};
    switch(icon){
    case Glyph::Expand:case Glyph::Collapse:
        for(int j=0;j<4;++j){
            QPainterPath corner;
            if(icon==Glyph::Expand){corner.moveTo(3,9);corner.lineTo(3,3);corner.lineTo(9,3);}
            else {corner.moveTo(9,3);corner.lineTo(9,9);corner.lineTo(3,9);}
            p.drawPath(corner);p.translate(24,0);p.rotate(90);
        }break;
    case Glyph::Sound:case Glyph::Muted:
        line(3,9,7,9);a.lineTo(12,4);a.lineTo(12,20);a.lineTo(7,15);a.lineTo(3,15);a.closeSubpath();
        if(icon==Glyph::Muted){line(16,9,22,15);line(16,15,22,9);}
        else {a.moveTo(16,8);a.quadTo(20,12,16,16);a.moveTo(19,5);a.quadTo(26,12,19,19);}break;
    case Glyph::Gear:{
        QPainterPath tooth;tooth.moveTo(-2.6,-8);tooth.lineTo(-1.7,-10.5);tooth.lineTo(1.7,-10.5);tooth.lineTo(2.6,-8);
        QTransform t;t.translate(12,12);
        for(int i=0;i<8;++i){a.connectPath(t.map(tooth));t.rotate(45);}
        a.closeSubpath();a.addEllipse(QPointF(12,12),3.5,3.5);break;}
    case Glyph::Comments:case Glyph::HiddenComments:
        line(3,4,21,4);a.lineTo(21,18);a.lineTo(12,18);a.lineTo(8,21);a.lineTo(8,18);a.lineTo(3,18);a.closeSubpath();
        if(icon==Glyph::Comments){line(7,9,12,9);line(15,9,17,9);line(10,13,17,13);}else line(3,2,21,22);break;
    case Glyph::Info:a.addEllipse(QPointF(12,12),9,9);line(12,11,12,16);p.drawPoint(QPointF(12,7.5));break;
    case Glyph::Capture:line(3,7,7,7);a.lineTo(9,4);a.lineTo(15,4);a.lineTo(17,7);a.lineTo(21,7);a.lineTo(21,20);a.lineTo(3,20);a.closeSubpath();a.addEllipse(QPointF(12,13),3.6,3.6);break;
    case Glyph::SourceFrame:
        a.addRoundedRect(QRectF(2,4,20,16),3,3);a.addEllipse(QPointF(16,9),1.4,1.4);
        line(3,17,9,11);a.lineTo(14,16);a.lineTo(17,13);a.lineTo(21,17);break;
    case Glyph::Clip:
        a.addEllipse(QPointF(6,6),3,3);a.addEllipse(QPointF(6,18),3,3);
        line(8,8,21,20);line(8,16,21,4);break;
    case Glyph::LoopClip:
        a.moveTo(19,8);a.cubicTo(22,15,17,21,11,21);a.cubicTo(3,21,0,12,5,6);
        a.cubicTo(8,2,15,2,19,8);line(19,3,19,8);a.lineTo(14,8);
        a.moveTo(10,9);a.lineTo(15,12);a.lineTo(10,15);a.closeSubpath();break;
    case Glyph::Mini:a.addRoundedRect(QRectF(2,4,20,16),3,3);p.fillRect(QRectF(11,11,8,6),ink);break;
    case Glyph::List:for(int y:{6,12,18}){line(3,y,5,y);line(10,y,21,y);}break;
    case Glyph::Captions:a.addRoundedRect(QRectF(2,4,20,16),3,3);line(6,10,9,10);line(13,10,18,10);line(6,15,13,15);line(17,15,18,15);break;
    case Glyph::Tune:line(3,7,8,7);line(12,7,21,7);line(3,17,13,17);line(17,17,21,17);a.addRoundedRect(QRectF(8,4,4,6),1,1);a.addRoundedRect(QRectF(13,14,4,6),1,1);break;
    case Glyph::Check:line(4,12,10,18);a.lineTo(20,6);break;
    case Glyph::Chevron:line(9,5,16,12);a.lineTo(9,19);break;
    case Glyph::Back:line(15,5,8,12);a.lineTo(15,19);break;
    case Glyph::Search:a.addEllipse(QPointF(10,10),6.8,6.8);line(15,15,21,21);break;
    case Glyph::Close:line(6,6,18,18);line(18,6,6,18);break;
    case Glyph::Edit:line(4,16,16,4);a.lineTo(20,8);a.lineTo(8,20);a.lineTo(3,21);a.closeSubpath();line(13,7,17,11);break;
    case Glyph::Plus:line(5,12,19,12);line(12,5,12,19);break;
    case Glyph::Download:line(12,3,12,15);line(7,10,12,15);a.lineTo(17,10);line(4,16,4,20);a.lineTo(20,20);a.lineTo(20,16);break;
    case Glyph::Shelf:a.addRoundedRect(QRectF(3,4,5,16),1,1);line(11,4,11,20);line(15,5,21,19);line(3,9,8,9);break;
    case Glyph::Calendar:a.addRoundedRect(QRectF(3,5,18,16),3,3);line(7,3,7,7);line(17,3,17,7);line(3,10,21,10);line(7,15,10,15);break;
    case Glyph::Sort:line(3,5,14,5);line(3,10,11,10);line(3,15,8,15);line(17,9,17,20);line(13,16,17,20);a.lineTo(21,16);break;
    default:break;
    }
    p.drawPath(a);p.restore();
}
// Only the painted face moves on contact. The layout and input rect never move.
void keycap(QPainter &p,QRectF r,bool enabled,bool hover,bool down,bool selected,bool focus,bool primary){
    if(r.width()<4 || r.height()<4)return;
    p.save();p.setRenderHint(QPainter::Antialiasing);
    const qreal px=1./p.device()->devicePixelRatioF();
    hover &= enabled;down &= enabled;focus &= enabled;
    const bool bright=primary && enabled;
    const qreal radius=primary || (r.height()<=21 && r.width()>=2*r.height()) ? r.height()/2 : qMin(11.,r.height()*.36);
    QLinearGradient face(r.topLeft(),r.bottomRight());
    if(bright){
        face.setColorAt(0,down?QColor(118,182,235):hover?QColor(224,255,255):QColor(183,245,255));
        face.setColorAt(.55,down?QColor(110,171,231):hover?QColor(170,224,255):accent());
        face.setColorAt(1,down?QColor(148,164,223):QColor(184,187,255));
    }else{
        QColor top=!enabled?QColor(62,72,95,125):down?QColor(24,45,78):selected?QColor(60,106,145):hover?QColor(64,91,129):QColor(52,74,107,162);
        face.setColorAt(0,top);face.setColorAt(1,down?QColor(44,69,104):selected&&enabled?QColor(54,72,121):QColor(29,38,67,203));
    }
    QLinearGradient edge(r.topLeft(),r.bottomRight());
    edge.setColorAt(0,QColor(219,248,255,bright?255:126));edge.setColorAt(.6,QColor(160,198,255,48));edge.setColorAt(1,QColor(208,196,255,99));
    if(down)r.adjust(1,1,-1,0);
    p.setBrush(face);p.setPen(focus?QPen(bright?QColor(19,42,76):accent(),2):enabled&&(selected||hover)&&!primary?QPen(accent(),1.2):QPen(QBrush(edge),px));
    p.drawRoundedRect(r,radius,radius);
    if(bright&&!down){p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(245,255,255,112),px));p.drawArc(r.adjusted(1,1,-1,-1),34*16,115*16);}
    p.restore();
}
void TabButton::paintEvent(QPaintEvent *e){
    if(!active()){QToolButton::paintEvent(e);return;}
    QPainter p(this);
    const auto face=QRectF(rect()).adjusted(1.5,1.5,-1.5,-1.5);
    if(isChecked()||isDown()||underMouse()||hasFocus())
        keycap(p,face,isEnabled(),underMouse(),isDown(),isChecked(),hasFocus());
    p.setPen(!isEnabled()?QColor(155,171,194):isChecked()?QColor(242,253,255):QColor(206,222,247));
    p.drawText(rect().translated(0,isDown()?1:0),Qt::AlignCenter|Qt::TextSingleLine,text());
    if(isChecked() && isEnabled()){
        p.setPen(QPen(accent(),2,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(width()*.39,height()-2),QPointF(width()*.61,height()-2));
    }
}
void Transport::paintEvent(QPaintEvent *e){
    if(!active()){QPushButton::paintEvent(e);return;}
    QPainter p(this);
    auto shown=icon;
    if(icon==Glyph::Play && text()==QChar(0xe632))shown=Glyph::Pause;
    if(icon==Glyph::Expand && text()==QChar(0xe82b))shown=Glyph::Collapse;
    if(icon==Glyph::Sound && text()==QChar(0xe726))shown=Glyph::Muted;
    if(icon==Glyph::Comments && text()==QChar(0xe618))shown=Glyph::HiddenComments;
    const bool primary=icon==Glyph::Play, off=shown==Glyph::Muted || shown==Glyph::HiddenComments;
    const qreal side=qMin(qMin(width(),height())-2.,primary?38.:31.);
    if(side<4)return;
    QPointF c=QRectF(rect()).center();QRectF face(0,0,side,side);face.moveCenter(c);
    keycap(p,face,isEnabled(),underMouse(),isDown(),isChecked(),hasFocus(),primary);
    const qreal size=qMin(primary?26.:21.,side*(primary?.76:.72));
    QRectF box(0,0,size,size);box.moveCenter(c+QPointF(0,isDown()?.7:0));
    glyph(p,box,shown,!isEnabled()?QColor(145,159,181):primary?QColor(14,33,63):off?QColor(255,206,182):isChecked()?QColor(180,241,255):QColor(239,248,255));
}
void Panel::paintEvent(QPaintEvent *e){
    if(!active()) {QWidget::paintEvent(e);return;}
    QPainter p(this);QRectF box(rect());
    if(kind==Plate::Bar){
        const auto slider=findChild<QSlider*>(QString(),Qt::FindDirectChildrenOnly);
        if (layout()) {
            if(slider && !slider->isHidden())
                glass(p,QRectF(slider->geometry()).adjusted(-8,-3,8,2),Plate::Strip);
            // Group visible horizontal runs. A hidden editor reserves no space.
            QList<QRect> runs;
            for (auto w:findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly)) {
                if (w->isHidden()) continue;
                const auto name=w->objectName();
                if (name==QStringLiteral("PlayControlButton") || name==QStringLiteral("LaunchDanmuEdit") || name==QStringLiteral("labelTime")) runs.append(w->geometry());
            }
            std::sort(runs.begin(),runs.end(),[](const QRect &a,const QRect &b){return a.left()<b.left();});
            QList<QRect> groups;
            for (auto r:runs) {
                auto it=std::find_if(groups.begin(),groups.end(),[&](const QRect &g){return g.adjusted(0,0,23,0).intersects(r);});
                if(it==groups.end())groups.append(r); else *it=it->united(r);
            }
            for(auto g:groups) glass(p,QRectF(g).adjusted(-9,-4,9,4),Plate::Bar);
            return;
        }
        box.adjust(5,slider ? qMax(1,slider->y()-5) : 3,-5,-4);
    } else if(kind==Plate::Strip)box.adjust(5,3,-5,-3);
    glass(p,box,kind,property("islandTemp").toInt());
}
}
