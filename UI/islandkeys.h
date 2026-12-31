#pragma once
#include "islands.h"
#include <QPainter>
#include <QPainterPath>
namespace Islands {
class ActionKey final : public QPushButton {
public:
    enum Kind { Segment, File, Url };
    ActionKey(Kind k,const QString &title,QWidget *parent):QPushButton(title,parent),kind(k){}
protected:
    void paintEvent(QPaintEvent *e) override {
        if(!active()){QPushButton::paintEvent(e);return;}
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const bool lit=kind==File || (kind==Segment && isChecked());
        const QRectF face=QRectF(rect()).adjusted(1,1,-1,-1);
        keycap(p,face,isEnabled(),underMouse(),isDown(),isChecked(),hasFocus(),lit);
        const QColor ink=!isEnabled()?QColor(155,171,194):lit?QColor(14,33,63):QColor(235,246,255);
        p.setPen(ink);
        QRect label=rect().adjusted(2,0,-2,0).translated(0,isDown()?1:0);
        const int tw=fontMetrics().horizontalAdvance(text());
        if(kind!=Segment && label.width()>=tw+40){
            // The pair is centred as one unit; never scale the label into the icon.
            const int left=label.left()+(label.width()-tw-30)/2;
            p.save();p.translate(left,QRectF(label).center().y()-10);
            p.setPen(QPen(lit?ink:accent(),1.65,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            if(kind==File){
                QPainterPath path;path.moveTo(1,16);path.lineTo(1,4);path.quadTo(1,3,2,3);
                path.lineTo(7,3);path.lineTo(10,6);path.lineTo(17,6);path.lineTo(17,9);
                path.moveTo(1,16);path.lineTo(4,9);path.lineTo(19,9);path.lineTo(16,17);
                path.lineTo(2,17);path.quadTo(1,17,1,16);p.drawPath(path);
            }else{
                p.translate(10,10);p.rotate(-45);p.drawLine(QPointF(-4,0),QPointF(4,0));
                for(int i=0;i<2;++i){
                    QPainterPath path;path.moveTo(2,-3.5);path.lineTo(7,-3.5);path.cubicTo(12,-3.5,12,3.5,7,3.5);path.lineTo(2,3.5);
                    p.drawPath(path);p.rotate(180);
                }
            }
            p.restore();label.setLeft(left+30);label.setWidth(tw+1);
        }
        p.drawText(label,Qt::AlignCenter|Qt::TextSingleLine|Qt::TextHideMnemonic,text());
    }
private:
    Kind kind;
};
class ToolKey final : public QToolButton {
public:
    explicit ToolKey(QWidget *parent=nullptr):QToolButton(parent){}
protected:
    void paintEvent(QPaintEvent *e) override {
        if(!active() || text().size()!=1 || !icon().isNull()){QToolButton::paintEvent(e);return;}
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const auto face=QRectF(rect()).adjusted(1,1,-1,-1);
        keycap(p,face,isEnabled(),underMouse(),isDown(),isChecked(),hasFocus());
        const QColor ink=!isEnabled()?QColor(154,170,195):isChecked()||underMouse()?accent():QColor(227,241,255);
        const bool arrow=menu() && width()>=32;
        const auto center=face.center()+QPointF(arrow?-4:0,isDown()?.8:0);
        const qreal side=qMin(20.,qMin(face.width()-(arrow?10.:2.),face.height()-2.));
        if(side<5)return;
        QRectF box(0,0,side,side);box.moveCenter(center);
        switch(text()[0].unicode()){
        case 0xe667:glyph(p,box,Glyph::Plus,ink);break;
        case 0xe60a:glyph(p,box,Glyph::Edit,ink);break;
        case 0xea8a:glyph(p,box,Glyph::Tune,ink);break;
        default:{
            QFont f=font();f.setPixelSize(qRound(side*.88));p.setFont(f);p.setPen(ink);
            p.drawText(box.adjusted(-2,-2,2,2),Qt::AlignCenter,text());break;
        }}
        if(arrow){p.translate(face.right()-6,center.y());p.rotate(90);glyph(p,QRectF(-5,-5,10,10),Glyph::Chevron,ink);}
    }
};
}
