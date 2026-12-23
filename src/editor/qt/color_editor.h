#pragma once
#include "property_numbers.h"
#include "color_mixer.h"
#include "color_sampler.h"
#include <functional>
#include <cmath>

namespace ElementColors {
// One channel model for both the plane and the component strips. Preserve
// hue when changing saturation through grey, where QColor returns -1.
struct Channels {
    QColor color;
    double hue=0,hslSat=0,hsvSat=0;
    bool accurate=false;
    void set(QColor c,bool keepOpacity=false){
        color=c.toRgb();
        if(c.hsvHueF()>=0)hue=c.hsvHueF();
        hslSat=c.hslSaturationF();hsvSat=c.hsvSaturationF();
    }
    double get(int i)const{
        switch(i){
        case 0:return color.redF();case 1:return color.greenF();case 2:return color.blueF();
        case 3:case 6:return hue;
        case 4:return hslSat;case 5:return color.lightnessF();
        case 7:return hsvSat;case 8:return color.valueF();
        default:return color.alphaF();
        }
    }
    QColor with(int i,double v,int j=-1,double w=0)const{
        auto val=[&](int k){return float(k==i?v:k==j?w:get(k));};
        if(i<3 || i==9)return QColor::fromRgbF(val(0),val(1),val(2),val(9));
        if(i<6)return QColor::fromHslF(val(3),val(4),val(5),val(9));
        return QColor::fromHsvF(val(6),val(7),val(8),val(9));
    }
};
class ColorArea final:public QWidget {
    QImage ramp;
    void pick(QPoint point){
        auto v=[](int p,int length){return qBound(0.,(p-2.)/qMax(1,length-5),1.);};
        changed(xAxis,v(point.x(),width()),yAxis,1-v(point.y(),height()));
    }
    // CQSlider gestures for the channel strips (slider==true): 0 idle,
    // 1 absolute drag, 2 relative drag from dragX (Ctrl+left or middle).
    int drag=0,dragX=0;
    // A drag started from the menu's Set... / Offset... with no button held
    // (DragOffsetAbsoluteStart / DragOffsetRelativeStartFromMenu): the next
    // left click keeps it, a right click restores the starting values.
    bool buttonless=false,tracking=false;
    // CQSlider states 19 and 27: the right click that reset the channel or
    // cancelled a drag opens no menu.
    bool swallowMenu=false;
    double span()const{return double(qMax(1,width()-4));}
    void endDrag(){
        if(buttonless){buttonless=false;releaseMouse();setMouseTracking(tracking);}
        drag=0;setCursor(Qt::CrossCursor);
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(!slider){if(e->button()==Qt::LeftButton)pick(e->pos());return;}
        if(buttonless){
            e->accept();
            if(e->button()==Qt::RightButton){if(cancelled)cancelled();swallowMenu=true;}
            endDrag();return;
        }
        // CQSlider::MousePressRMB (slider_slots.cpp:243-262): a right click
        // during a drag cancels it and restores the pre-drag values; Ctrl
        // resets the channel to its default.
        if(e->button()==Qt::RightButton){
            swallowMenu=false;
            if(drag){if(cancelled)cancelled();endDrag();swallowMenu=true;e->accept();return;}
            if(e->modifiers()&Qt::ControlModifier){
                if(began)began();
                if(reset)reset(xAxis);
                swallowMenu=true;e->accept();return;
            }
            return;
        }
        // CQSlider::MousePressLMB: Ctrl+press within 4 px of the handle grabs it
        // without moving; Ctrl elsewhere (or MousePressMMB) drags relatively.
        const bool ctrl=e->modifiers()==Qt::ControlModifier;
        if(e->button()==Qt::MiddleButton || (e->button()==Qt::LeftButton && ctrl)){
            if(began)began();
            // Hit-test the drawn markers (paintEvent: 2+(width-5)*v); with several
            // colours each member has its own marker, so the nearest one counts.
            const int px=e->position().toPoint().x();
            auto handleDist=[&](const Channels &m){return qAbs(qRound(2+(width()-5)*m.get(xAxis))-px);};
            int dist=handleDist(*model);
            if(group)for(const auto &m:*group)dist=qMin(dist,handleDist(m));
            if(e->button()==Qt::LeftButton && dist<4)drag=1;
            else{drag=2;dragX=e->position().toPoint().x();}
            setCursor(Qt::SplitHCursor);e->accept();return;
        }
        if(e->button()!=Qt::LeftButton)return;
        if(began)began();
        drag=1;setCursor(Qt::SplitHCursor);
        pick(e->position().toPoint());
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!slider){if(e->buttons()&Qt::LeftButton)pick(e->pos());return;}
        if(drag==1)pick(e->position().toPoint());
        else if(drag==2 && offset)offset(xAxis,(e->position().toPoint().x()-dragX)/span());
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(slider && drag && !buttonless && !(e->buttons()&(Qt::LeftButton|Qt::MiddleButton)))endDrag();
        QWidget::mouseReleaseEvent(e);
    }
    // CQSlider::contextMenuEvent (slider_r4_menu.cpp:29-50): the edit items,
    // Copy/Paste and Reset, shown 6 px left of and 15 px above the click.
    void contextMenuEvent(QContextMenuEvent *e)override{
        if(!slider || !menuItems){QWidget::contextMenuEvent(e);return;}
        e->accept();
        if(swallowMenu || drag){swallowMenu=false;return;}
        QMenu menu(this);
        menuItems(&menu);
        menu.exec(e->globalPos()-QPoint(6,15));
    }
    void hideEvent(QHideEvent *e)override{if(drag)endDrag();QWidget::hideEvent(e);}
    // CQSlider::keyPressEvent: Escape during a drag restores the pre-drag
    // values; Left/Right nudge 1 px (Shift 4 px); PageUp/PageDown 12 px (Ctrl 24 px).
    void keyPressEvent(QKeyEvent *e)override{
        if(!slider){QWidget::keyPressEvent(e);return;}
        if(e->key()==Qt::Key_Escape && drag){
            if(cancelled)cancelled();
            endDrag();e->accept();return;
        }
        int px=0;
        const auto m=e->modifiers();
        switch(e->key()){
        case Qt::Key_Left:px=m&Qt::ShiftModifier?-4:-1;break;
        case Qt::Key_Right:px=m&Qt::ShiftModifier?4:1;break;
        case Qt::Key_PageUp:px=m&Qt::ControlModifier?24:12;break;
        case Qt::Key_PageDown:px=m&Qt::ControlModifier?-24:-12;break;
        default:QWidget::keyPressEvent(e);return;
        }
        if(drag)endDrag();
        if(began)began();
        if(offset)offset(xAxis,px/span());
        e->accept();
    }
    void focusOutEvent(QFocusEvent *e)override{if(drag)endDrag();QWidget::focusOutEvent(e);}
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);auto r=rect().adjusted(2,2,-2,-2);
        if(ramp.isNull()){
            int w=256,h=yAxis<0?1:160;
            ramp=QImage(w,h,QImage::Format_ARGB32);
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                auto c=model->with(xAxis,x/255.,yAxis,1.-y/159.);
                if(!model->accurate && yAxis<0){
                    if(xAxis==3 || xAxis==6)c=QColor::fromHsvF(x/255.f,1,1);
                    if(xAxis==4)c=QColor::fromHslF(float(model->hue),x/255.f,.5f);
                    if(xAxis==7)c=QColor::fromHsvF(float(model->hue),x/255.f,1);
                }
                if(xAxis!=9)c.setAlpha(255);
                ramp.setPixel(x,y,c.rgba());
            }
        }
        if(xAxis==9)for(int y=2;y<=r.bottom();y+=5)for(int x=2;x<=r.right();x+=5)
            p.fillRect(QRect(x,y,5,5).intersected(r),((x+y)/5)%2?Qt::gray:Qt::lightGray);
        // Options > Gray Controls Until Mouseover (coloredit_GrayscaleUntilMouseover).
        if(gray && *gray && !underMouse())p.drawImage(r,ramp.convertToFormat(QImage::Format_Grayscale8));
        else p.drawImage(r,ramp);
        auto marker=[&](const Channels &m){
            int x=r.left()+qRound((r.width()-1)*m.get(xAxis));
            int y=r.bottom()-qRound((r.height()-1)*m.get(yAxis));
            for(int k:{3,1}){
                p.setPen(QPen(k==3?Qt::black:Qt::white,k));
                if(yAxis<0)p.drawLine(x,1,x,height()-2);
                else p.drawEllipse(QPoint(x,y),5,5);
            }
        };
        if(group && !group->isEmpty()){
            QSet<qint64> drawn;
            for(const auto &m:*group){
                qint64 cell=qint64(qRound(m.get(xAxis)*width()))*(height()+1)+
                            (yAxis<0?0:qRound(m.get(yAxis)*height()));
                if(!drawn.contains(cell)){drawn.insert(cell);marker(m);}
            }
        }else marker(*model);
    }
    void enterEvent(QEnterEvent *e)override{if(gray && *gray)update();QWidget::enterEvent(e);}
    void leaveEvent(QEvent *e)override{if(gray && *gray)update();QWidget::leaveEvent(e);}
public:
    Channels *model;
    const bool *gray=nullptr;
    const QVector<Channels> *group=nullptr;
    int xAxis=0,yAxis=-1;
    std::function<void(int,double,int,double)> changed;
    // Channel strips only: snapshot the values, offset every color's channel
    // from that snapshot, or restore it (Escape).
    bool slider=false;
    std::function<void()> began,cancelled;
    std::function<void(int,double)> offset;
    // Ctrl+right click and the menu's Reset: the channel back to its default.
    std::function<void(int)> reset;
    // Fills the channel strip's right-click menu.
    std::function<void(QMenu*)> menuItems;
    // Set... (absolute) and Offset... (relative) from the menu.
    void startMenuDrag(bool relative){
        if(!slider || drag || !isVisible())return;
        if(began)began();
        drag=relative?2:1;buttonless=true;
        dragX=mapFromGlobal(QCursor::pos()).x();
        tracking=hasMouseTracking();setMouseTracking(true);
        setFocus(Qt::OtherFocusReason);grabMouse(Qt::SplitHCursor);
    }
    explicit ColorArea(Channels *source):model(source){
        setCursor(Qt::CrossCursor);setMinimumSize(132,20);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    }
    void refresh(){ramp=QImage();update();}
};
class ColorChip final:public QToolButton {
    QPoint start;
    // Clipboard or drag contents copied out of the QMimeData, which the
    // drag source owns only until the drop returns.
    struct Payload {
        QVector<QColor> colors;
        QColor hdr;
        double scale=-1;
        QColor average()const{return ElementColors::average(colors);}
    };
    static Payload take(const QMimeData *data){
        Payload p;
        if(!data)return p;
        p.colors=readSet(data);
        if(data->hasText()){double k;auto c=parse(data->text(),&k);if(c.isValid() && k>=0){p.hdr=c;p.scale=k;}}
        return p;
    }
    bool accepts(const Payload &p)const{
        return (groupDrop && !p.colors.isEmpty()) || (hdrDrop && p.scale>=0) || (dropped && p.average().isValid());
    }
    // percent<100 is Paste Special: blend from this chip toward the payload.
    bool apply(const Payload &p,int percent){
        if(groupDrop && !p.colors.isEmpty()){
            groupDrop(percent>=100 || group.isEmpty()?p.colors:blendSets(group,p.colors,percent));return true;
        }
        if(hdrDrop && p.hdr.isValid() && p.scale>=0){
            const double k=percent>=100 || multiplier<0?p.scale:multiplier+(p.scale-multiplier)*percent/100.;
            hdrDrop(percent>=100?p.hdr:mix(color,p.hdr,percent),k);return true;
        }
        const auto c=p.average();
        if(c.isValid() && dropped){dropped(percent>=100 || !color.isValid()?c:mix(color,c,percent));return true;}
        return false;
    }
    // CQColorSwatch::RightDragContextMenu / Slot67_6ae860(bDrop): Paste Here,
    // Paste Special Here..., Cancel.
    void dropMenu(const Payload &p,QPoint at){
        QMenu menu(this);
        auto here=menu.addAction(tr("&Paste Here"));here->setObjectName("dropDraggedColorSet");
        auto special=menu.addAction(tr("&Paste Special Here..."));special->setObjectName("dropDraggedColorSetSpecial");
        const auto target=p.hdr.isValid()?p.hdr:p.average();
        if(target.isValid())here->setIcon(QIcon(sample(target,16,16)));
        menu.addSeparator();
        menu.addAction(tr("&Cancel"));
        auto chosen=menu.exec(mapToGlobal(at-QPoint(5,18)));
        if(chosen==here)apply(p,100);
        else if(chosen==special)pasteSpecial(p);
    }
    void mousePressEvent(QMouseEvent *e)override{start=e->pos();QToolButton::mousePressEvent(e);}
    void mouseMoveEvent(QMouseEvent *e)override{
        // CQColorSwatch::mouseMoveEvent starts a drag with any held button.
        if(!(e->buttons()&(Qt::LeftButton|Qt::RightButton)) || empty || (start-e->pos()).manhattanLength()<QApplication::startDragDistance())return;
        setDown(false);
        QDrag drag(this);auto mime=new QMimeData;if(group.size()>1)mime->setText(encodeSet(group));
        else{mime->setText(multiplier>=0?encodeHdr(color,multiplier):encode(color));mime->setColorData(color);}
        drag.setMimeData(mime);drag.setPixmap(sample(color,36,28));drag.exec(Qt::CopyAction);
    }
    void dragEnterEvent(QDragEnterEvent *e)override{
        if(accepts(take(e->mimeData())))e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e)override{
        auto p=take(e->mimeData());
        if(!accepts(p))return;
        e->setDropAction(Qt::CopyAction);e->accept();
        if(e->buttons()&Qt::RightButton){
            // Shown after the drop returns so the drag source is released first.
            const QPoint at=e->position().toPoint();
            QTimer::singleShot(0,this,[this,p,at]{dropMenu(p,at);});
            return;
        }
        apply(p,100);
    }
    void contextMenuEvent(QContextMenuEvent *e)override{
        if(!menuItems){QToolButton::contextMenuEvent(e);return;}
        QMenu menu(this);
        menuItems(&menu);
        setDown(false);
        menu.exec(e->globalPos()-QPoint(5,18));
        e->accept();
    }
public:
    QColor color;
    QVector<QColor> group;
    std::function<void(const QVector<QColor>&)> groupDrop;
    double multiplier=-1;
    std::function<void(QColor)> dropped;
    std::function<void(QColor,double)> hdrDrop;
    // Wells: CQColorSwatchWell::m_clear. An empty well has no color to use.
    bool empty=false;
    std::function<void(QMenu*)> menuItems;
    ColorChip(){setAcceptDrops(true);setIconSize(QSize(36,26));}
    void showColor(QColor c){empty=false;color=c;setIcon(sample(c,iconSize().width(),iconSize().height()));}
    void showEmpty(){
        empty=true;color=QColor();
        QPixmap pm(iconSize());pm.fill(Qt::transparent);
        QPainter p(&pm);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(palette().color(QPalette::Mid),1,Qt::DashLine));
        p.drawRoundedRect(QRectF(.5,.5,pm.width()-1,pm.height()-1),3,3);
        p.end();setIcon(pm);
    }
    // CQColorSwatch::Slot67_6ae860: Copy, then Paste and Paste Special...
    // from the clipboard into this chip.
    void addClipboardItems(QMenu *menu){
        auto copy=menu->addAction(tr("&Copy"));copy->setObjectName("CopyColorSetToClipboard");
        copy->setEnabled(!empty);
        if(!empty)copy->setIcon(QIcon(sample(color,16,16)));
        connect(copy,&QAction::triggered,this,[this]{
            if(empty)return;
            auto mime=new QMimeData;
            if(group.size()>1)mime->setText(encodeSet(group));
            else{mime->setColorData(color);mime->setText(multiplier>=0?encodeHdr(color,multiplier):encode(color));}
            QApplication::clipboard()->setMimeData(mime);
        });
        const auto p=take(QApplication::clipboard()->mimeData());
        const bool can=accepts(p);
        auto paste=menu->addAction(p.colors.size()>1?tr("&Paste (%1)").arg(p.colors.size()):tr("&Paste"));
        paste->setObjectName("PasteColorSetFromClipboard");
        auto special=menu->addAction(tr("&Paste Special..."));special->setObjectName("PasteColorSetFromClipboardSpecial");
        paste->setEnabled(can);special->setEnabled(can && !empty);
        if(can)paste->setIcon(QIcon(sample(p.hdr.isValid()?p.hdr:p.average(),16,16)));
        connect(paste,&QAction::triggered,this,[this,p]{apply(p,100);});
        connect(special,&QAction::triggered,this,[this,p]{pasteSpecial(p);});
    }
    void pasteSpecial(const Payload &p){
        const auto target=p.hdr.isValid()?p.hdr:p.average();
        if(!target.isValid())return;
        if(!color.isValid()){apply(p,100);return;}
        int amount=100;
        if(!special(window(),color,target,&amount).isValid())return;
        apply(p,amount);
    }
};
class ColorEditor final:public QDialog {
    QSettings prefs{"../qt-layout.ini",QSettings::IniFormat};
    Channels model;
    QVector<Channels> members,samplerStart;
    QVector<QColor> originals;
    QLabel *paletteStrip=nullptr;
    void setGroup(const QVector<QColor> &colors){
        if(colors.isEmpty())return;
        members.resize(colors.size());
        for(int i=0;i<colors.size();++i)members[i].set(colors[i]);
        refresh();
    }
    bool alpha;
    PropertyNumbers::Decimal *power=nullptr;
    QLabel *radiance=nullptr;
    double originalPower=-1;
    void restore(QColor initial){
        if(power)power->setValue(originalPower);
        if(!originals.isEmpty()){setGroup(originals);return;}
        set(initial);
    }
    ColorChip *current=new ColorChip;
    QLineEdit *hex=new QLineEdit;
    ColorArea *plane=new ColorArea(&model),*bar=new ColorArea(&model);
    Mixer *mixer=new Mixer;
    QWidget *areas=new QWidget,*wells=new QWidget;
    QMenu *options=new QMenu(this);
    QToolButton *axes[10];
    QDoubleSpinBox *boxes[10];
    ColorArea *strips[10];
    int axis=3;
    bool display[9]={true,true,true,true,false,true,false,false,true};
    // Value Type (UpdateValueRange 0x6bdc90): 2 integer 0-255, 1 float 0-1.0, 3 percent.
    int rangeType=2;
    bool grayUntilHover=false;
    static int limit(int i){return i==3 || i==6?360:i<3 || i==9?255:100;}
    double scale(int i)const{return rangeType==1?1.:rangeType==3?(i==3 || i==6?360.:100.):double(limit(i));}
    int places()const{return rangeType==1?2:rangeType==3?1:0;}
    double shown(const Channels &m,int i)const{
        const double f=std::pow(10.,places());
        return std::round(m.get(i)*scale(i)*f)/f;
    }
    void applyRange(){
        for(int i=0;i<10;++i){
            QSignalBlocker lock(boxes[i]);
            boxes[i]->setDecimals(places());boxes[i]->setRange(0,scale(i));
            boxes[i]->setSingleStep(rangeType==1?.01:1.);
            static_cast<PropertyNumbers::Decimal*>(boxes[i])->setDragSensitivity(rangeType==1?-3:rangeType==3?-4:-2);
            // UpdateValueRange: alpha defaults to opaque; other channels to zero.
            static_cast<PropertyNumbers::Decimal*>(boxes[i])->setDefaultValue(i==9?scale(9):0.);
        }
        refresh();
    }
    static QString channel(int i){
        static const char *names[]={"Red","Green","Blue","HSL Hue","HSL Saturation","Lightness","HSV Hue","HSV Saturation","Value","Alpha"};
        return tr(names[i]);
    }
    static void modify(Channels &model,int i,double v,int j,double w){
        auto c=model.with(i,v,j,w);
        if(i==9){model.color=c.toRgb();return;}
        if(i<3 && c.hsvHueF()>=0)model.hue=c.hsvHueF();
        if(i==3 || i==6)model.hue=v;
        if(j==3 || j==6)model.hue=w;
        // Black and white lose saturation when converted back from RGB.
        // Preserve edits in the active color space until lightness/value rises.
        model.color=c.toRgb();
        model.hslSat=i>=3 && i<=5?(i==4?v:j==4?w:model.hslSat):c.hslSaturationF();
        model.hsvSat=i>=6 && i<=8?(i==7?v:j==7?w:model.hsvSat):c.hsvSaturationF();
    }
    void change(int i,double v,int j=-1,double w=0){
        if(members.isEmpty())modify(model,i,v,j,w);
        else for(auto &m:members)modify(m,i,v,j,w);
        refresh();
    }
    // CQSlider m_dragStartValues: Offset() and Escape work from this snapshot.
    QVector<Channels> dragStart;
    void beginStrip(){
        dragStart=members;
        if(dragStart.isEmpty())dragStart.append(model);
    }
    void offsetStrip(int i,double delta){
        if(dragStart.isEmpty())beginStrip();
        auto shift=[&](Channels &m,const Channels &from){m=from;modify(m,i,qBound(0.,from.get(i)+delta,1.),-1,0);};
        if(members.isEmpty())shift(model,dragStart.first());
        else for(int k=0;k<members.size() && k<dragStart.size();++k)shift(members[k],dragStart[k]);
        refresh();
    }
    void cancelStrip(){
        if(dragStart.isEmpty())return;
        if(members.isEmpty())model=dragStart.first();
        else if(members.size()==dragStart.size())members=dragStart;
        refresh();
    }
    // BuildLayout m_pHeaders: Area, Components, Wells and Mixer toggle buttons
    // shown by View > Header Buttons (coloredit_ShowControlHeaders, default off).
    QPushButton *headers[4]={};
    bool showHeaders=false;
    void set(QColor c,bool keepOpacity=false){
        if(!c.isValid())return;
        if(!alpha)c.setAlpha(255);
        if(members.isEmpty())model.set(c);
        else for(auto &m:members){
            if(keepOpacity)c.setAlphaF(m.color.alphaF());
            m.set(c);
        }
        refresh();
    }
    void refresh(){
        if(!members.isEmpty()){
            current->group=resultSet();
            model.set(average(current->group));
            const int n=members.size();
            QPixmap strip(320,20);
            QPainter p(&strip);
            for(int i=0;i<qMin(320,n);++i){
                int a=i*320/qMin(320,n),b=(i+1)*320/qMin(320,n);
                auto c=members[int(qint64(i)*n/qMin(320,n))].color;
                p.fillRect(a,0,b-a,20,QColor(120,120,120));
                p.fillRect(a,0,b-a,20,c);
                c.setAlpha(255);p.fillRect(a,0,b-a,14,c);
            }
            p.end();paletteStrip->setPixmap(strip);
        }
        current->showColor(model.color);
        if(power){
            const double k=resultPower();
            current->multiplier=k;
            auto c=model.color;
            radiance->setText(tr("RGB   %1   %2   %3").arg(c.redF()*k,0,'g',5).arg(c.greenF()*k,0,'g',5).arg(c.blueF()*k,0,'g',5));
        }
        current->setToolTip(tr("Click to copy or drag to a swatch or mixer corner.\n%1").arg(bytes(model.color)));
        hex->setText(model.color.name().toUpper());
        for(int i=0;i<10;++i){
            QSignalBlocker lock(boxes[i]);boxes[i]->setValue(shown(model,i));
            if(!members.isEmpty()){
                bool mixed=false;
                for(const auto &m:std::as_const(members))
                    if(shown(m,i)!=shown(members.first(),i)){mixed=true;break;}
                boxes[i]->setPrefix(mixed?"~ ":QString());
                boxes[i]->setToolTip(mixed?tr("%1 varies across the selection. Editing sets this channel on every color.").arg(channel(i)):channel(i));
                if(!mixed)boxes[i]->setValue(shown(members.first(),i));
            }
            strips[i]->refresh();
        }
        plane->refresh();bar->refresh();
    }
    void arrange(){
        areas->setVisible(display[0]);
        for(int i=0;i<10;++i){
            bool visible=i==9?alpha && display[5]:display[2+i/3];
            axes[i]->setVisible(visible);axes[i]->setChecked(i==axis);
            boxes[i]->setVisible(visible && display[8]);strips[i]->setVisible(visible && display[1]);
        }
        wells->setVisible(display[6]);mixer->setVisible(display[7]);
        static const int sections[4]={0,1,6,7};
        for(int h=0;h<4;++h)if(headers[h]){
            QSignalBlocker lock(headers[h]);headers[h]->setChecked(display[sections[h]]);
            headers[h]->setVisible(showHeaders);
        }
        int base=axis-axis%3;
        plane->xAxis=axis==base?base+1:base;
        plane->yAxis=axis==base+2?base+1:base+2;
        bar->xAxis=axis;
        plane->setToolTip(channel(plane->xAxis)+" / "+channel(plane->yAxis));
        bar->setToolTip(channel(axis));
        refresh();
    }
public:
    ColorEditor(QWidget *owner,QColor initial,QString title,bool editAlpha,double intensity=-1,double maximum=10000,const QVector<QColor> &group={}):
        QDialog(owner),alpha(editAlpha && intensity<0),originalPower(intensity){
        setWindowTitle(title);setSizeGripEnabled(true);
        prefs.beginGroup("ColorEditor");
        axis=qBound(0,prefs.value("Axis",3).toInt(),8);
        auto layout=new QVBoxLayout(this);layout->setSpacing(5);
        auto top=new QHBoxLayout;layout->addLayout(top);
        auto original=new ColorChip;original->multiplier=intensity;original->showColor(initial);original->setToolTip(tr("Restore original color"));
        connect(original,&QToolButton::clicked,this,[this,initial]{restore(initial);});
        top->addWidget(original);top->addWidget(current);
        if(group.size()>1){
            plane->group=bar->group=&members;
            originals=group;original->group=group;
            paletteStrip=new QLabel;paletteStrip->setScaledContents(true);paletteStrip->setFixedHeight(20);
            paletteStrip->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            paletteStrip->setToolTip(tr("Selected colors in tree order. Multiple markers show individual values. ~ marks mixed channels."));
            layout->addWidget(paletteStrip);
            current->groupDrop=[this](const QVector<QColor> &colors){setGroup(blendSets(resultSet(),colors,100));};
        }
        current->dropped=[this](QColor c){set(c);};
        connect(current,&QToolButton::clicked,this,[this]{
            auto mime=new QMimeData;
            if(!members.isEmpty())mime->setText(encodeSet(resultSet()));
            else{mime->setColorData(model.color);mime->setText(power?encodeHdr(model.color,resultPower()):encode(model.color));}
            QApplication::clipboard()->setMimeData(mime);
        });
        hex->setMaxLength(7);hex->setToolTip(tr("RGB hexadecimal value"));top->addWidget(hex,1);
        connect(hex,&QLineEdit::editingFinished,this,[this]{
            if(!members.isEmpty() && !hex->isModified())return;
            QString value=hex->text().trimmed();if(!value.startsWith('#'))value.prepend('#');
            auto c=QColor::fromString(value);
            if(value.size()!=7 || !c.isValid()){refresh();return;}
            c.setAlpha(model.color.alpha());set(c,true);
        });
        auto sampler=new Sampler;top->addWidget(sampler);
        sampler->current=[this]{samplerStart=members;return model.color;};
        sampler->cancelled=[this]{
            if(!samplerStart.isEmpty()){members=samplerStart;refresh();}
        };
        if(originals.isEmpty())sampler->cancelled={};
        sampler->preview=[this](QColor c){set(c,true);};
        sampler->status=[this,title](const QString &hint){setWindowTitle(hint.isEmpty()?title:hint);};
        auto gear=new QToolButton;gear->setIcon(QIcon("tools:images/sfm/icon_gear.png"));
        if(gear->icon().isNull())gear->setText(tr("Options"));
        gear->setToolTip(tr("Color editor options"));gear->setMenu(options);gear->setPopupMode(QToolButton::InstantPopup);top->addWidget(gear);
        // Retail ShowContextMenu (0x6b3610): RGB/HSL/HSV, then View, Value Type and
        // Options submenus, then the modal Accept/Cancel/Revert. x64 items follow.
        static const char *names[]={"Area","Sliders","RGB","HSL","HSV","Show Alpha","Swatches","Mixer","Spinboxes"};
        static const char *labels[]={"&Areas","&Sliders","&RGB","&HSL","&HSV","Show Al&pha","&Wells","&Mixer","Spin&boxes"};
        static const bool defaults[9]={true,true,true,true,false,true,false,false,true};
        QAction *shows[9]={};
        auto viewMenu=new QMenu(tr("&View"),options);
        auto displayAction=[&](int i,QMenu *menu){
            if(i==5 && !alpha)return;
            QString key=names[i];display[i]=prefs.value(key,display[i]).toBool();
            auto a=shows[i]=menu->addAction(tr(labels[i]));a->setCheckable(true);a->setChecked(display[i]);
            connect(a,&QAction::toggled,this,[this,i,key](bool on){display[i]=on;prefs.setValue(key,on);arrange();});
        };
        for(int i:{2,3,4})displayAction(i,options);
        options->addSeparator();
        options->addMenu(viewMenu);
        for(int i:{0,1,8,6,7})displayAction(i,viewMenu);
        // AddMenuViewActions 0x6b2bd0 ends with a separator and &Header Buttons.
        viewMenu->addSeparator();
        auto headerAction=viewMenu->addAction(tr("&Header Buttons"));
        headerAction->setObjectName("SetButtonsVisible");
        headerAction->setCheckable(true);
        showHeaders=prefs.value("Buttons",false).toBool();
        headerAction->setChecked(showHeaders);
        connect(headerAction,&QAction::toggled,this,[this](bool on){showHeaders=on;prefs.setValue("Buttons",on);arrange();});
        displayAction(5,viewMenu); // x64: alpha row toggle
        auto valueMenu=options->addMenu(tr("&Value Type"));
        auto valueGroup=new QActionGroup(valueMenu);
        rangeType=prefs.value("ValueRangeType",2).toInt();
        if(rangeType<1 || rangeType>3)rangeType=2;
        QAction *ranges[4]={};
        static const struct {int type;const char *label;} valueTypes[]={{2,"0-255 (&integer)"},{1,"0-1.0 (&float)"},{3,"&percent"}};
        for(const auto &v:valueTypes){
            const int type=v.type;
            auto a=ranges[type]=valueMenu->addAction(tr(v.label));a->setCheckable(true);a->setChecked(rangeType==type);
            a->setObjectName(type==2?"SetValueTypeInteger":type==1?"SetValueTypeFloat":"SetValueTypePercent");
            valueGroup->addAction(a);
            connect(a,&QAction::triggered,this,[this,type]{rangeType=type;prefs.setValue("ValueRangeType",type);applyRange();});
        }
        auto optionMenu=options->addMenu(tr("&Options"));
        auto accurate=optionMenu->addAction(tr("&Show Accurate Hue/Sat"));
        accurate->setToolTip(tr("Preview hue and saturation at current brightness"));
        accurate->setCheckable(true);
        model.accurate=prefs.value("DisplayHueSatAccurate",false).toBool();
        accurate->setChecked(model.accurate);
        connect(accurate,&QAction::toggled,this,[this](bool on){
            model.accurate=on;prefs.setValue("DisplayHueSatAccurate",on);refresh();
        });
        auto grayAction=optionMenu->addAction(tr("&Gray Controls Until Mouseover"));
        grayAction->setCheckable(true);
        grayUntilHover=prefs.value("GrayscaleUntilMouseover",false).toBool();
        grayAction->setChecked(grayUntilHover);
        connect(grayAction,&QAction::toggled,this,[this](bool on){
            grayUntilHover=on;prefs.setValue("GrayscaleUntilMouseover",on);
            for(auto strip:strips)strip->update();
        });
        // Retail creates this checked and permanently disabled.
        auto vertical=optionMenu->addAction(tr("&Vertical Layout"));
        vertical->setCheckable(true);vertical->setChecked(true);vertical->setEnabled(false);
        optionMenu->addSeparator();
        auto defaultsAction=optionMenu->addAction(tr("&Restore Default Settings"));
        connect(defaultsAction,&QAction::triggered,this,[this,shows,ranges,accurate,grayAction,headerAction]{
            // ResetPreferencesToDefault (0x6bee00) clears the layout keys, not the wells.
            for(auto key:{"Area","Sliders","RGB","HSL","HSV","Swatches","Mixer","Buttons","Axis","ValueRangeType","GrayscaleUntilMouseover","DisplayHueSatAccurate"})
                prefs.remove(key);
            showHeaders=false;{QSignalBlocker lock(headerAction);headerAction->setChecked(false);}
            for(int i:{0,1,2,3,4,6,7}){
                display[i]=defaults[i];
                if(shows[i]){QSignalBlocker lock(shows[i]);shows[i]->setChecked(display[i]);}
            }
            axis=3;rangeType=2;
            ranges[2]->setChecked(true); // unblocked: QActionGroup needs changed() to uncheck the old member
            model.accurate=false;{QSignalBlocker lock(accurate);accurate->setChecked(false);}
            grayUntilHover=false;{QSignalBlocker lock(grayAction);grayAction->setChecked(false);}
            arrange();applyRange();
        });
        options->addSeparator();
        auto acceptAction=options->addAction(tr("&Accept"));
        connect(acceptAction,&QAction::triggered,this,&QDialog::accept);
        auto cancelAction=options->addAction(tr("&Cancel"));
        connect(cancelAction,&QAction::triggered,this,&QDialog::reject);
        auto revertAction=options->addAction(tr("&Revert"));
        connect(revertAction,&QAction::triggered,this,[this,initial]{restore(initial);});
        options->addSeparator();
        auto standard=options->addAction(tr("Qt Color Picker..."));
        connect(standard,&QAction::triggered,this,[this]{
            set(QColorDialog::getColor(model.color,this,tr("Select Color"),QColorDialog::DontUseNativeDialog |
                (alpha?QColorDialog::ShowAlphaChannel:QColorDialog::ColorDialogOptions())));
        });
        setContextMenuPolicy(Qt::CustomContextMenu);
        connect(this,&QWidget::customContextMenuRequested,this,[this](QPoint p){options->exec(mapToGlobal(p));});
        auto changeAxis=[this](int i,double v,int j,double w){change(i,v,j,w);};
        auto areaLayout=new QVBoxLayout(areas);areaLayout->setContentsMargins(0,0,0,0);areaLayout->setSpacing(1);
        plane->setMinimumHeight(145);plane->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        plane->changed=bar->changed=changeAxis;
        // BuildLayout 0x6b65a0: 14 px Tahoma 7 checkable section headers.
        auto addHeader=[this,layout,shows](int h,const char *label,int section){
            auto button=headers[h]=new QPushButton(tr(label));
            QFont headerFont(QStringLiteral("Tahoma"));headerFont.setPointSize(7);button->setFont(headerFont);
            button->setMinimumHeight(14);button->setMaximumHeight(14);
            button->setFocusPolicy(Qt::NoFocus);button->setCheckable(true);
            button->setChecked(display[section]);button->setVisible(showHeaders);
            QAction *action=shows[section];
            connect(button,&QPushButton::toggled,this,[action](bool on){action->setChecked(on);});
            layout->addWidget(button);
        };
        addHeader(0,"Area",0);
        areaLayout->addWidget(plane,1);areaLayout->addWidget(bar);layout->addWidget(areas,2);
        addHeader(1,"Components",1);
        auto grid=new QGridLayout;grid->setVerticalSpacing(1);grid->setColumnStretch(1,1);layout->addLayout(grid);
        for(int i=0;i<10;++i){
            auto button=axes[i]=new QToolButton;button->setText(QString("RGBHSLHSVA").mid(i,1));
            button->setCheckable(i<9);button->setToolTip(channel(i));button->setFixedSize(26,21);
            if(i<9)connect(button,&QToolButton::clicked,this,[this,i]{axis=i;prefs.setValue("Axis",axis);arrange();});
            auto strip=strips[i]=new ColorArea(&model);strip->group=&members;strip->xAxis=i;strip->changed=changeAxis;
            strip->gray=&grayUntilHover;
            // CQSliderPluralColor strips inherit CQSlider's keys and drag modes.
            strip->slider=true;strip->setFocusPolicy(Qt::ClickFocus);
            strip->began=[this]{beginStrip();};
            strip->offset=[this](int c,double d){offsetStrip(c,d);};
            strip->cancelled=[this]{cancelStrip();};
            strip->reset=[this](int c){change(c,c==9?1.:0.);};
            strip->menuItems=[this,strip,i](QMenu *menu){
                // CQSlider::AddEditActions (slider_r8_menu.cpp:19-48): retail lays a
                // live spin box over the disabled "(Edit w/ Spinbox)" item.
                auto edit=new PropertyNumbers::Decimal;
                edit->setDecimals(places());edit->setRange(0,scale(i));
                edit->setSingleStep(qMax(scale(i)*.001,std::pow(10.,-places())));
                edit->setValue(shown(model,i));edit->setFixedWidth(150);
                edit->setAccessibleName(channel(i));
                connect(edit,&QDoubleSpinBox::valueChanged,this,[this,i](double n){change(i,n/scale(i));});
                auto spinAction=new QWidgetAction(menu);
                spinAction->setText(tr("(Edit w/ Spinbox)"));spinAction->setDefaultWidget(edit);
                menu->addAction(spinAction);
                QTimer::singleShot(0,edit,[edit]{edit->setFocus(Qt::OtherFocusReason);edit->selectAll();});
                auto absolute=menu->addAction(tr("&Set..."));absolute->setObjectName("DragOffsetAbsoluteStart");
                connect(absolute,&QAction::triggered,strip,[strip]{QTimer::singleShot(0,strip,[strip]{strip->startMenuDrag(false);});});
                auto relative=menu->addAction(tr("&Offset... MMB"));relative->setObjectName("DragOffsetRelativeStartFromMenu");
                connect(relative,&QAction::triggered,strip,[strip]{QTimer::singleShot(0,strip,[strip]{strip->startMenuDrag(true);});});
                menu->addAction(tr("&Set Curve..."))->setEnabled(false);
                // AddCopyPasteActions: retail never connects these two; x64
                // copies and pastes the channel's shown value.
                menu->addSeparator();
                auto copy=menu->addAction(tr("&Copy"));copy->setShortcuts(QKeySequence::Copy);
                connect(copy,&QAction::triggered,this,[this,i]{QApplication::clipboard()->setText(QString::number(shown(model,i),'f',places()));});
                const QString clip=QApplication::clipboard()->text().trimmed();
                bool ok=false;
                double pasted=locale().toDouble(clip,&ok);
                if(!ok)pasted=clip.toDouble(&ok);
                auto paste=menu->addAction(tr("&Paste"));paste->setShortcuts(QKeySequence::Paste);
                paste->setEnabled(ok && qIsFinite(pasted));
                connect(paste,&QAction::triggered,this,[this,i,pasted]{change(i,qBound(0.,pasted/scale(i),1.));});
                // AddResetAction.
                menu->addSeparator();
                auto reset=menu->addAction(tr("&Reset  - CTRL+RMB"));reset->setObjectName("ResetAllValuesToDefault");
                connect(reset,&QAction::triggered,this,[this,i]{change(i,i==9?1.:0.);});
            };
            auto box=boxes[i]=new PropertyNumbers::Decimal;box->setDecimals(places());box->setRange(0,scale(i));box->setKeyboardTracking(false);
            box->setAccessibleName(channel(i));box->setToolTip(channel(i));box->setMinimumWidth(68);
            // The colour channels are CQSpinBoxDoublePluralOLD boxes.
            auto plural=static_cast<PropertyNumbers::Decimal*>(box);
            plural->setPluralKeys(true);
            plural->memberExtent=[this,i](bool high,double &value){
                if(members.size()<2)return false;
                double low=shown(members.first(),i),top=low;
                for(const auto &m:std::as_const(members)){const double v=shown(m,i);low=qMin(low,v);top=qMax(top,v);}
                if(low==top)return false;
                value=high?top:low;return true;
            };
            connect(box,&QDoubleSpinBox::valueChanged,this,[this,i](double n){change(i,n/scale(i));});
            if(!originals.isEmpty()){
                // Re-entering the displayed average can unify a mixed row
                // without changing the spin box's numeric value.
                auto line=box->findChild<QLineEdit*>();
                connect(line,&QLineEdit::textEdited,box,[box]{box->setProperty("typedMixed",!box->prefix().isEmpty());});
                connect(box,&QDoubleSpinBox::editingFinished,this,[this,box,i]{
                    bool typed=box->property("typedMixed").toBool();box->setProperty("typedMixed",false);
                    if(typed && !box->prefix().isEmpty())change(i,box->value()/scale(i));
                });
            }
            grid->addWidget(button,i,0);grid->addWidget(strip,i,1);grid->addWidget(box,i,2);
        }
        if(intensity>=0){
            // InitWidgetProperties configures three display decimals, a
            // 0.01 step, and a quarter step per pixel for the HDR spin.
            power=new PropertyNumbers::Decimal;
            power->setObjectName("HDRMultiplier");power->setDecimals(3);
            power->setRange(0,maximum);power->setSingleStep(.01);power->setDragSensitivity(-2);
            power->setValue(intensity);power->setAccessibleName(tr("HDR Multiplier"));
            auto label=new QLabel(tr("HDR Multiplier"));label->setBuddy(power);
            grid->addWidget(label,10,0,1,2);grid->addWidget(power,10,2);
            radiance=new QLabel;
            radiance->setToolTip(tr("RGB components multiplied by the HDR multiplier, before clipping."));
            grid->addWidget(radiance,11,0,1,3);
            connect(power,&QDoubleSpinBox::valueChanged,this,[this]{refresh();});
            current->hdrDrop=[this](QColor c,double k){
                if(k>power->maximum()){QToolTip::showText(current->mapToGlobal(QPoint()),tr("HDR multiplier exceeds the property range."),current);return;}
                power->setValue(k);set(c);
            };
        }
        auto paste=options->addAction(tr("Paste Color"));
        connect(paste,&QAction::triggered,this,[this]{
            auto data=QApplication::clipboard()->mimeData();
            if(!data)return;
            double k;
            auto c=parse(data->text(),&k);
            if(power && c.isValid() && k>=0){current->hdrDrop(c,k);return;}
            if(!members.isEmpty()){
                auto colors=readSet(data);
                if(!colors.isEmpty())current->groupDrop(colors);
            }else set(read(data));
        });
        auto wellLayout=new QHBoxLayout(wells);wellLayout->setContentsMargins(0,0,0,0);wellLayout->setSpacing(2);
        for(int i=0;i<8;++i){
            auto chip=new ColorChip;chip->setIconSize(QSize(28,24));
            QString key=QString("Well%1").arg(i);
            chip->setObjectName(QString("ColorWell%1").arg(i));
            // CQColorSwatchWell::m_clear is stored as "clear" (x64 key format).
            const auto stored=prefs.value(key);
            auto hint=[chip]{
                chip->setToolTip(chip->empty?tr("Empty well. Click to store the current color."):
                    tr("Click to use. Ctrl+click or drop a color here to save it. Right-click for more."));
            };
            if(stored.typeId()==QMetaType::QString && stored.toString()==QLatin1String("clear"))chip->showEmpty();
            else chip->showColor(stored.isValid()?stored.value<QColor>():QColor::fromHsv(i*45,192,232));
            if(!chip->empty && !chip->color.isValid())chip->showEmpty();
            hint();
            chip->dropped=[this,chip,key,hint](QColor c){if(!c.isValid())return;chip->showColor(c);prefs.setValue(key,c);hint();};
            // CQColorSwatchWell::Slot65_6a81d0: an empty well, or Ctrl+click,
            // stores the editor's color. Otherwise the well's color is used.
            auto store=[this,chip]{chip->dropped(model.color);};
            connect(chip,&QToolButton::clicked,this,[this,chip,store]{
                if(chip->empty || QApplication::keyboardModifiers().testFlag(Qt::ControlModifier))store();
                else set(chip->color);
            });
            // CQColorSwatchWell::Slot66_6a9900 + CQColorSwatch::contextMenuEvent.
            chip->menuItems=[this,chip,key,store,hint](QMenu *menu){
                auto storeAction=menu->addAction(tr("&Store"));storeAction->setObjectName("EmitRetrieveColorRequest");
                connect(storeAction,&QAction::triggered,this,store);
                auto retrieve=menu->addAction(tr("&Retrieve"));retrieve->setObjectName("EmitSendColor");
                connect(retrieve,&QAction::triggered,this,[this,chip]{if(!chip->empty)set(chip->color);});
                menu->addAction(tr("&Retrieve Special..."))->setEnabled(false);
                auto clear=menu->addAction(tr("&Clear..."));clear->setObjectName("ClearWell");clear->setEnabled(!chip->empty);
                connect(clear,&QAction::triggered,this,[this,chip,key,hint]{chip->showEmpty();prefs.setValue(key,QStringLiteral("clear"));hint();});
                menu->addAction(tr("&Edit..."))->setEnabled(false);
                menu->addSeparator();
                chip->addClipboardItems(menu);
                menu->addSeparator();
                // CQColorSwatch::Slot68_6a9bb0: both always disabled.
                menu->addAction(tr("&Sample..."))->setEnabled(false);
                menu->addAction(tr("&Revert (P4)..."))->setEnabled(false);
            };
            wellLayout->addWidget(chip);
        }
        addHeader(2,"Wells",6);
        layout->addWidget(wells);
        addHeader(3,"Mixer",7);
        mixer->picked=[this](QColor c){c.setAlpha(model.color.alpha());set(c,true);};
        mixer->setToolTip(tr("Drop colors onto corners. Click or drag to sample the blend."));
        layout->addWidget(mixer,1);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel|QDialogButtonBox::Reset);
        connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(buttons->button(QDialogButtonBox::Reset),&QPushButton::clicked,this,[this,initial]{restore(initial);});
        layout->addWidget(buttons);
        if(!originals.isEmpty())setGroup(originals);else set(initial);
        applyRange();arrange();resize(354,450);
    }
    QVector<QColor> resultSet()const{
        QVector<QColor> colors;
        for(const auto &m:members)colors.append(m.color);
        if(colors.isEmpty())colors.append(model.color);
        return colors;
    }
    double resultPower()const{
        if(!power)return -1;
        // Opening and accepting must not round an existing intensity.
        return power->value()==QString::number(originalPower,'f',3).toDouble()?originalPower:power->value();
    }
    QColor baseColor()const{return model.color;}
    QColor resultColor()const{return QColor::fromRgba(model.color.rgba());}
};
inline QColor choose(QColor initial,QWidget *parent,const QString &title,bool alpha=true){
    ColorEditor dialog(parent,initial,title,alpha);
    return dialog.exec()==QDialog::Accepted?dialog.resultColor():QColor();
}
}
