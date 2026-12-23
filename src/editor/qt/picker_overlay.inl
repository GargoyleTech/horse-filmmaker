    // These highlights belong to the modal picker alone. Never change the
    // selected transform, camera, render request or captured image.
    void paintPickerOverlay(QPainter &p)const{
        // Clip Editor Ctrl model labels share this late overlay pass.
        paintModelLabels(p);
        auto state=ExistingSet::preview;
        if(!state || state->shot!=s.shotId || state->frame!=s.frame ||
           tools3d.frame!=s.frame || !available())return;
        auto view=projection();
        if(view.area.width()<24 || view.area.height()<24)return;
        p.save();p.setClipRect(view.area);p.setRenderHint(QPainter::Antialiasing);
        auto mark=[&](const QString &id,bool over,bool caption){
            auto t=state->targets.constFind(id);
            if(t==state->targets.constEnd())return;
            QColor color=over?QColor(255,203,62):QColor(81,222,255);
            QRect bounds;
            QPainterPath lines;
            // A camera or light viewed through its own lens has no projected
            // origin. Bracket its image instead.
            if((!overrideView() && !t->root.isEmpty() && shotCamera.value(s.shotId)==t->root) || lightId==id){
                bounds=view.gate.toRect().adjusted(6,6,-6,-6);
            }else{
                auto point=[&](const QString &key,bool root){
                    auto handle=worldHandles.constFind(key);
                    bool live=handle!=worldHandles.constEnd();
                    if(!live && (!root || !t->sampled))return;
                    QPointF pos;
                    if(!view.project(live?handle->pivot:t->origin,pos) || !view.area.contains(pos.toPoint()))return;
                    bounds|=QRect(pos.toPoint(),QSize(1,1));
                    if(root)lines.addEllipse(pos,4,4);
                    if(!live || handle->parent.isEmpty())return;
                    auto parent=worldHandles.constFind(handle->parent);
                    QPointF end;
                    if(parent!=worldHandles.constEnd() && view.project(parent->pivot,end) &&
                       view.area.contains(end.toPoint())){
                        lines.moveTo(pos);lines.lineTo(end);
                    }
                };
                point(t->root,true);
                for(auto &key:t->points)point(key,false);
                if(bounds.isEmpty())return;
                bounds=bounds.adjusted(-10,-10,10,10).intersected(view.area.adjusted(2,2,-2,-2));
            }
            for(int dx:{-1,1})for(int dy:{-1,1}){
                int x=dx<0?bounds.right():bounds.left(),y=dy<0?bounds.bottom():bounds.top();
                lines.moveTo(x+dx*qMin(13,bounds.width()/3),y);
                lines.lineTo(x,y);lines.lineTo(x,y+dy*qMin(13,bounds.height()/3));
            }
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(0,0,0,195),over?4:3));p.drawPath(lines);
            p.setPen(QPen(color,over?2:1));p.drawPath(lines);
            if(caption && !t->label.isEmpty()){
                auto fm=p.fontMetrics();
                auto label=fm.elidedText(t->label,Qt::ElideLeft,qMin(250,view.area.width()-14));
                int w=fm.horizontalAdvance(label)+10,h=fm.height()+4;
                int x=qBound(view.area.left(),bounds.left(),qMax(view.area.left(),view.area.right()-w));
                int y=bounds.top()-h-2;
                if(y<view.area.top())y=qMin(bounds.top()+3,view.area.bottom()-h);
                p.fillRect(x,y,w,h,QColor(17,17,17,225));p.setPen(color);
                p.drawText(x+5,y+2+fm.ascent(),label);
            }
        };
        int count=0;
        for(auto &group:state->selection)count+=group.size();
        for(auto &group:state->selection)for(auto &id:group)if(id!=state->hover)
            mark(id,false,count==1 && state->hover.isEmpty());
        if(!state->hover.isEmpty())mark(state->hover,true,true);
        p.restore();
    }
