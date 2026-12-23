    // CQViewportArea states 5 (picking) and 6 (lasso). Keep the tree
    // untouched during the preview so cancellation is lossless.
    QPolygonF screenPath;
    int pickFrame=-1,pickShot=-1;
    Qt::KeyboardModifiers pickMods={};
    static int pickMode(Qt::KeyboardModifiers mods){
        bool shift=mods&Qt::ShiftModifier,alt=mods&Qt::AltModifier;
        return alt?(shift?1:2):(shift?3:0); // GetModifierDragMode 0x1a1090
    }
    QSet<QString> pickRows,pickSelected,pickPartial;
    QString lassoCaption(QSet<QString> &lit)const{
        const int mode=pickMode(pickMods);
        if(mode==1)lit.subtract(pickSelected-pickPartial);
        if(mode==2)lit.intersect(pickSelected);
        switch(mode){
            case 1:return tr("Add to selection (%1)").arg(lit.size());
            case 2:return tr("Remove from selection (%1)").arg(lit.size());
            case 3:{
                int removed=0;
                for(const auto &id:std::as_const(lit))if(pickSelected.contains(id))++removed;
                return tr("Toggle selection (+%1, -%2)").arg(lit.size()-removed).arg(removed);
            }
            default:return tr("Replace selection (%1)").arg(lit.size());
        }
    }
    bool pickingControls()const{return !screenPath.isEmpty();}
    bool drawingLasso()const{return screenPath.size()>1;}
    void clearLasso(){
        if(!pickingControls())return;
        screenPath.clear();pickRows.clear();pickSelected.clear();pickPartial.clear();hover.clear();hot=-1;unsetCursor();update();
    }
    bool beginLasso(QMouseEvent *e){
        if(monitorOnly || !hasHandles() || drag3d.active() || button!=Qt::NoButton ||
           previewButton!=Qt::NoButton || e->button()!=Qt::LeftButton ||
           !(e->modifiers()&Qt::ControlModifier) || !rect().contains(e->pos()))return false;
        endScrub();setFocus();emit editScene();
        pickFrame=s.frame;pickShot=s.shotId;pickMods=e->modifiers();held.clear();fly=Fly{};
        screenPath<<e->position();hot=-1;hover=controlAt(e->pos(),true);
        setCursor(Qt::CrossCursor);update();return true;
    }
    bool viewingThrough(const WorldHandle &h)const{
        if(useWork)return false;
        if(lightId.isEmpty())return h.kind==3 && h.id==shotCamera.value(s.shotId);
        auto light=lights.constFind(lightId);
        auto t=transforms.constFind(h.id);
        return h.kind==2 && light!=lights.cend() && t!=transforms.cend() && t->model==light->handle;
    }
    bool canLasso(const WorldHandle &h)const{
        return !unpickableControls.contains(h.id) && !suppressedControls.contains(h.id) && !viewingThrough(h);
    }
    void extendLasso(QPointF pt){
        if(!drawingLasso() && (pt-screenPath.first()).manhattanLength()<=8)return;
        if((pt-screenPath.last()).manhattanLength()<1)return;
        if(!drawingLasso() && readControlRows)pickPartial=readControlRows(pickRows,pickSelected);
        hover.clear();screenPath<<pt;update();
    }
    QSet<QString> lassoContents(const HandleView &view)const{
        QSet<QString> result;
        auto bounds=screenPath.boundingRect();
        for(const auto &h:worldHandles){
            QPointF pt;
            if((!readControlRows || pickRows.contains(h.id)) && canLasso(h) && view.project(h.pivot,pt) && view.area.contains(pt.toPoint()) &&
               bounds.contains(pt) && screenPath.containsPoint(pt,Qt::OddEvenFill))result.insert(h.id);
        }
        return result;
    }
    void commitLasso(QMouseEvent *e){
        if(!hasHandles() || pickFrame!=s.frame || pickShot!=s.shotId){clearLasso();return;}
        extendLasso(e->position());
        QStringList ids;
        if(drawingLasso()){
            ids=lassoContents(projection()).values();
        }else{
            if(!imageRect().contains(screenPath.first().toPoint())){clearLasso();return;}
            auto id=controlAt(screenPath.first().toPoint(),true);
            if(!id.isEmpty())ids<<id;
        }
        int mode=pickMode(e->modifiers());
        clearLasso();emit pickedGroup(ids,mode);
    }
    // Clip Editor pick states 5 and 6 (paintevent.cpp, recording state off):
    // every visible game model gets a faint point and label, and the model
    // PickElement 0x1a8df0 would inspect is drawn in full white. DrawDagLabel
    // 0x1a60c0 names the model file unless it is empty or starts with '*'.
    mutable int labelledModel=-1;
    mutable bool labelPoll=false;
    bool labellingModels()const{
        if(monitorOnly || !strip || strip->mode!=0 || !hasHandles())return false;
        if(pickingControls())return pickFrame==s.frame && pickShot==s.shotId;
        return tools3d.ctrl && button==Qt::NoButton && previewAnchor<0 && !drag3d.active() && underMouse();
    }
    // The handle of a model's lowest bone stands for its root, as in modelAt.
    QHash<int,QPointF> modelRoots(const HandleView &view)const{
        QHash<int,QPair<int,QPointF>> best;
        for(const auto &h:worldHandles){
            auto t=transforms.constFind(h.id);
            if(h.kind>1 || t==transforms.cend() || t->shot!=s.shotId || t->model==-1 || t->bone<-1 || suppressedControls.contains(h.id))continue;
            QPointF pos;if(!view.project(h.pivot,pos))continue;
            const int rank=t->bone<0?INT_MAX:t->bone;
            auto r=best.find(t->model);
            if(r==best.end())best.insert(t->model,qMakePair(rank,pos));
            else if(rank<r->first)*r=qMakePair(rank,pos);
        }
        QHash<int,QPointF> roots;
        for(auto r=best.cbegin();r!=best.cend();++r)roots.insert(r.key(),r->second);
        return roots;
    }
    static int nearestModel(const QHash<int,QPointF> &roots,QPointF at){
        int model=-1;double distance=0;
        for(auto r=roots.cbegin();r!=roots.cend();++r){
            const QPointF d=r.value()-at;
            const double length=d.x()*d.x()+d.y()*d.y();
            if(model==-1 || length<distance){model=r.key();distance=length;}
        }
        return model;
    }
    QPointF modelPickPoint()const{
        // A click inspects at the press point. A lasso follows the cursor.
        if(pickingControls() && !drawingLasso())return screenPath.first();
        return QPointF(mapFromGlobal(QCursor::pos()));
    }
    // Idle Ctrl has no repaint on pointer motion. Poll for a new nearest model.
    void pollModelLabels()const{
        if(labelPoll || pickingControls())return;
        labelPoll=true;
        auto *self=const_cast<Viewport*>(this);
        QTimer::singleShot(50,self,[self]{
            self->labelPoll=false;
            if(!self->labellingModels() || self->pickingControls())return;
            auto roots=self->modelRoots(self->projection());
            if(nearestModel(roots,self->modelPickPoint())!=self->labelledModel)self->update();
            else self->pollModelLabels();
        });
    }
    void paintModelLabels(QPainter &p)const{
        labelledModel=-1;
        if(!labellingModels())return;
        auto view=projection();
        const auto roots=modelRoots(view);
        if(roots.isEmpty())return;
        const int picked=nearestModel(roots,modelPickPoint());
        QHash<int,QString> names;
        for(const auto &item:s.items)if(item.kind==1 && roots.contains(item.id))
            names.insert(item.id,!item.info.isEmpty() && !item.info.startsWith(QLatin1Char('*'))?item.info:item.name);
        QtBoneStyle style;QtReadBoneStyle(style);
        p.save();p.setClipRect(view.area);p.setRenderHint(QPainter::Antialiasing);
        const int height=p.fontMetrics().height();
        auto draw=[&](int model,QPointF pos,int alpha){
            const QColor color(255,255,255,alpha);
            p.setPen(Qt::NoPen);p.setBrush(color);
            p.drawEllipse(pos,3*style.radius,3*style.radius);
            p.setPen(color);p.setBrush(Qt::NoBrush);
            p.drawText(QPointF(int(pos.x()+height*.5),int(pos.y()-height*.5)),names.value(model));
        };
        for(auto r=roots.cbegin();r!=roots.cend();++r)if(r.key()!=picked)draw(r.key(),r.value(),32);
        if(picked!=-1)draw(picked,roots.value(picked),255);
        p.restore();
        labelledModel=picked;
        pollModelLabels();
    }
    QColor skeletonColor(const WorldHandle &h,const QtBoneStyle &style,bool highlight)const{
        int index=QtBoneStyle::Misc;
        if(highlight)index=QtBoneStyle::Highlight;
        else if(h.id==tools3d.selected || tools3d.highlightedParts.contains(h.id) || tools3d.explicitTransforms.contains(h.id) ||
                tools3d.explicitPositions.contains(h.id))index=QtBoneStyle::Selection;
        else{
            auto name=h.name.toLower();
            if(name.startsWith("bip_") || name.startsWith("rig_") || name.startsWith("valvebiped.bip01_") || name.startsWith("bip01_")){
                if(name.contains("_r_") || name.endsWith("_r"))index=QtBoneStyle::Right;
                else if(name.contains("_l_") || name.endsWith("_l"))index=QtBoneStyle::Left;
                else index=QtBoneStyle::Center;
            }
        }
        auto rgba=style.color[index];return QColor(rgba[0],rgba[1],rgba[2],rgba[3]);
    }
    static void drawSkeletonLink(QPainter &p,QPointF start,QPointF end,double radius,QColor color,bool solid){
        // DrawLink_1a0ce0 tapers toward the child control.
        double length=pointDistance(start,end);
        if(length<.001)return;
        QPointF along=(end-start)*(radius/length),side(along.y(),-along.x());
        auto tip=length<3*radius?start+along:end-along*2;
        p.setPen(solid?QPen(Qt::NoPen):QPen(color,1));
        p.setBrush(solid?QBrush(color):QBrush(Qt::NoBrush));
        p.drawConvexPolygon(QPolygonF{start-along,start+side,tip,start-side});
    }
    static void drawHelperLink(QPainter &p,QPointF start,QPointF end,double radius,QColor color,bool solid){
        double length=pointDistance(start,end);
        p.setPen(QPen(color,1));p.setBrush(Qt::NoBrush);
        if(length>.001){
            p.drawPolygon(QPolygonF{end+QPointF(radius,0),end+QPointF(0,-radius),end+QPointF(-radius,0),end+QPointF(0,radius)});
            if(length>3*radius)p.drawLine(start+(end-start)*(2.5*radius/length),end);
        }
        radius*=3;
        p.setPen(solid?QPen(Qt::NoPen):QPen(color,1));
        p.setBrush(solid?QBrush(color):QBrush(Qt::NoBrush));
        p.drawConvexPolygon(QPolygonF{start+QPointF(radius,0),start+QPointF(0,radius),start+QPointF(-radius,0),start+QPointF(0,-radius)});
    }
