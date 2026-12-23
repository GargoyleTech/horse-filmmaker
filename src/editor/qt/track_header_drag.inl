// Clip Editor header drags. CQTimelineTrackGroupView::mouseMoveEvent
// (trackgroup_drag_r10.cpp) and CQTimelineTrackView::mouseMoveEvent
// (trackview_drag_r10.cpp) start a drag once a left press on a group header
// or a track header band has moved more than 2 px (manhattan length).
// Retail reorders live (CDragTrackGroupOperation 0x195c50, CDragTrackOperation
// 0x196100) among the groups of one clip, or among the tracks of the dragged
// track's own group. x64 draws an insertion line and commits once on release
// under the same undo labels. A press without movement keeps the old seek.
    std::function<void(QString,int,QString,bool)> dragTrackRow;
    struct HeaderDrag {
        bool pending=false,active=false,after=false;
        QString group,anchor,track;   // track: the dragged track's id, fixed at press
        int lane=0,line=-1;
        QPoint press;
    };
    HeaderDrag headerDrag;
    struct HeaderSlot {QString id;int top;int bottom;};
    QString headerDragId()const{
        return headerDrag.lane?headerDrag.track:headerDrag.group;
    }
    bool pressHeader(const LaneRect &r,QPoint pos){
        if(mode || r.group.isEmpty() || !dragTrackRow || pos.x()<gut() || selectRightKeyHeld())return false;
        if(r.lane>0 && (s.tracks.value(r.lane).groupKey!=r.group || s.tracks.value(r.lane).id.isEmpty()))return false;
        headerDrag={};
        headerDrag.pending=true;headerDrag.group=r.group;headerDrag.lane=qMax(0,r.lane);headerDrag.press=pos;
        if(headerDrag.lane)headerDrag.track=s.tracks.value(headerDrag.lane).id;
        return true;
    }
    QVector<HeaderSlot> headerSlots()const{
        QVector<HeaderSlot> blocks;
        const auto rows=laneRows();
        if(headerDrag.lane){
            for(const auto &r:rows)if(r.lane>0 && r.group==headerDrag.group)
                blocks.append({s.tracks.value(r.lane).id,r.top,r.top+r.h});
            return blocks;
        }
        // A group block runs from its header row to the end of its last track row.
        const QString parent=groupInfo(headerDrag.group).parent;
        QString current;
        for(const auto &r:rows){
            if(r.lane<0){
                current=groupInfo(r.group).parent==parent?r.group:QString();
                if(!current.isEmpty())blocks.append({current,r.top,r.top+r.h});
            }else if(!current.isEmpty() && r.group==current)blocks.last().bottom=r.top+r.h;
        }
        return blocks;
    }
    void updateHeaderDrop(int y){
        headerDrag.anchor.clear();headerDrag.line=-1;
        const auto blocks=headerSlots();
        const QString self=headerDragId();
        int from=-1;
        QVector<HeaderSlot> others;
        for(int i=0;i<blocks.size();++i){
            if(blocks[i].id==self)from=i;
            else others.append(blocks[i]);
        }
        if(from<0 || others.isEmpty() || self.isEmpty())return;
        int index=0;
        for(const auto &o:others)if(y>=(o.top+o.bottom)/2)++index;
        if(index==from)return;
        // Groups are 6 px apart; the line sits in that gap.
        const int gap=headerDrag.lane?0:3;
        if(index<others.size()){
            headerDrag.anchor=others[index].id;headerDrag.after=false;headerDrag.line=others[index].top-gap;
        }else{
            headerDrag.anchor=others.last().id;headerDrag.after=true;headerDrag.line=others.last().bottom+gap;
        }
    }
    bool moveHeader(QMouseEvent *e){
        if(!headerDrag.pending)return false;
        if(!(e->buttons()&Qt::LeftButton)){cancelHeaderDrag();return false;}
        if(!headerDrag.active){
            if((e->pos()-headerDrag.press).manhattanLength()<=2)return true;
            headerDrag.active=true;
            emit editing();
            setCursor(Qt::ClosedHandCursor);
        }
        updateHeaderDrop(e->y());
        update();
        return true;
    }
    bool releaseHeader(QMouseEvent *e){
        if(!headerDrag.pending)return false;
        if(e->button()!=Qt::LeftButton)return true;
        const auto done=headerDrag;
        headerDrag={};
        unsetCursor();update();
        if(!done.active){
            if(e->x()>=gut())emit seek(at(e->x()));
            return true;
        }
        if(!done.anchor.isEmpty() && dragTrackRow){
            // Let the release finish before the structural edit rebuilds the session.
            QTimer::singleShot(0,this,[this,done]{
                if(!dragTrackRow || mode)return;
                // Lanes renumber when the session rebuilds mid-drag: find the
                // dragged track again by id and refuse if it left the group.
                int lane=0;
                if(done.lane){
                    for(auto t=s.tracks.cbegin();t!=s.tracks.cend();++t)
                        if(t.key()>0 && t->id==done.track && t->groupKey==done.group){lane=t.key();break;}
                    if(!lane || done.track.isEmpty())return;
                }
                dragTrackRow(done.group,lane,done.anchor,done.after);
            });
        }
        return true;
    }
    void cancelHeaderDrag(){
        if(!headerDrag.pending)return;
        const bool active=headerDrag.active;
        headerDrag={};
        if(active){unsetCursor();update();}
    }
    void drawHeaderDrag(QPainter &p){
        if(!headerDrag.active || mode)return;
        const QString self=headerDragId();
        p.save();
        p.setClipRect(clipViewport().adjusted(0,trackTop()-clipTop(),0,0));
        // CQTimelineTrackGroupView paint 0x189cb0: a 2 px g_TrackGroupDragColor
        // (255,187,25) frame around the dragged group. x64 frames a dragged track too.
        QPen pen(QColor(255,187,25));pen.setWidth(2);
        p.setPen(pen);p.setBrush(Qt::NoBrush);
        for(const auto &block:headerSlots())if(block.id==self)
            p.drawRect(QRect(gut()+1,block.top+1,qMax(1,timeRight()-gut()-2),qMax(1,block.bottom-block.top-2)));
        if(headerDrag.line>=0)p.fillRect(gut(),headerDrag.line-1,qMax(1,timeRight()-gut()),3,QColor(255,187,25));
        p.restore();
        QString name=headerDrag.lane?s.tracks.value(headerDrag.lane).name:groupInfo(headerDrag.group).title;
        if(name.isEmpty())name=headerDrag.group;
        const QString label=headerDrag.anchor.isEmpty()?
            (headerDrag.lane?tr("Drag Track: %1"):tr("Drag Track Group: %1")).arg(name):
            (headerDrag.lane?tr("Drag Track: %1   Release to move it here"):tr("Drag Track Group: %1   Release to move it here")).arg(name);
        p.fillRect(gut(),0,width()-gut(),26,QColor(50,50,50));p.setPen(Qt::white);
        p.drawText(gut()+6,18,p.fontMetrics().elidedText(label,Qt::ElideRight,qMax(1,timeRight()-gut()-8)));
    }
