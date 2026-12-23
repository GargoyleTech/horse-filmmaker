public:
    struct BinDrop {
        int lane=-1,frame=0,tick=0,index=-1,op=0;
        bool copy=false;
        QRect band;
        QString label;
    };
    BinDrop binHover;
    void clearBinHover(){binHover={};update();}
    BinDrop binDestination(QPoint pos,bool copy,const Transfer::Source *binPayload)const{
        if(mode || !binPayload || !clipViewport().contains(pos) || s.count<1)return {};
        int top=0,lane=laneAt(pos.y(),&top);
        if(lane<0 || binPayload->sound!=(lane>0))return {};
        BinDrop d;d.copy=copy || lane;d.frame=at(pos.x());d.lane=lane;
        int height=filmRowH();
        if(!lane){
            QStringList refs=binPayload->sequence;
            if(refs.isEmpty() && !binPayload->clip.isEmpty())refs<<binPayload->clip;
            bool fresh=!refs.isEmpty();
            for(const auto &c:s.clips)if(!c.lane && refs.contains(c.id)){fresh=false;break;}
            if(fresh){
                // CDragMoveFilmClipsOperation 0x194420 for clips not yet on
                // the film track: a drop over a shot inserts after it, a
                // drop in a gap goes before the next shot, else at the end.
                // Over several overlapping shots it goes before the first
                // of them (clipsAfter[0] in dragmovefilm.cpp).
                const double t=frameAtPixel(pos.x());
                int hit=-1,hits=0,next=-1,last=-1;
                for(int i=0;i<s.clips.size();++i){
                    const auto &c=s.clips[i];if(c.lane)continue;
                    double a=clipEdgeFrame(c,c.state.start),b=clipEdgeFrame(c,c.state.end());
                    if(t>=a && t<b){if(hit<0 || c.state.start<s.clips[hit].state.start)hit=i;++hits;}
                    if(a>t && (next<0 || c.state.start<s.clips[next].state.start))next=i;
                    if(last<0 || c.state.end()>s.clips[last].state.end())last=i;
                }
                bool after=hits==1 || (!hits && next<0);
                d.index=hits?hit:next>=0?next:last;
                if(d.index>=0){
                    const auto &c=s.clips[d.index];
                    d.tick=after?c.state.end():c.state.start;d.op=after?12:11;
                    d.frame=after?c.end:c.begin;
                }
            }
            // The earlier clip editor snaps a film drop to the nearest
            // side of a shot, including when the pointer is over a gap.
            // Reordering placed shots keeps this (retail starts an
            // interactive drag move instead).
            double best=std::numeric_limits<double>::max();
            for(int i=0;i<s.clips.size() && !fresh;++i){
                const auto &c=s.clips[i];if(c.lane)continue;
                for(bool after:{false,true}){
                    int tick=after?c.state.end():c.state.start;
                    double distance=qAbs(clipEdgeFrame(c,tick)-frameAtPixel(pos.x()));
                    if(distance>=best)continue;
                    best=distance;d.tick=tick;d.index=i;d.op=after?12:11;
                    d.frame=after?c.end:c.begin;
                }
            }
            if(d.index<0 || d.frame<0 || d.frame>s.count)return {};
        }else{
            auto row=s.tracks.constFind(lane);
            if(row==s.tracks.constEnd() || row->kind!=1 || row->collapsed)return {};
            Clip target{};target.ref=row->binding.base;
            if(!target.ref.tick || !target.ref.global || !target.ref.film)return {};
            d.tick=target.filmTime(d.frame);
            for(const auto &c:s.clips)if(c.lane==lane){
                if(c.begin==d.frame){d.tick=c.state.start;break;}
                if(c.end==d.frame)d.tick=c.state.end();
            }
            for(const auto &c:s.clips)if(c.lane==lane && d.tick<c.state.end() &&
                qint64(d.tick)+binPayload->extent>c.state.start)return {};
            for(const auto &r:laneRows())if(r.lane==lane){height=r.h;break;}
        }
        d.band=QRect(gut(),top,timeWidth(),height).intersected(clipViewport());
        d.label=(d.copy?tr("Copy"):tr("Place"))+"  "+binPayload->label+"   "+s.time(d.frame);
        return d;
    }
    void drawBinDrop(QPainter &p){
        if(binHover.lane<0)return;
        auto band=binHover.band;
        if(band.width()<12 || band.height()<1)return;
        p.save();p.setClipRect(clipViewport());
        QColor tint=binHover.copy?QColor(101,202,234):QColor(255,193,79);
        QColor fill=tint;fill.setAlpha(34);p.fillRect(band,fill);
        int px=qBound(band.left()+1,x(binHover.frame),band.right()-1);
        p.fillRect(px-1,band.top(),3,band.height(),tint);
        auto label=p.fontMetrics().elidedText(binHover.label,Qt::ElideRight,band.width()-12);
        int w=qMin(band.width(),p.fontMetrics().horizontalAdvance(label)+10);
        QRect badge(qBound(band.left(),px+5,band.right()-w+1),band.top(),w,p.fontMetrics().height()+5);
        p.fillRect(badge,QColor(22,23,26,235));p.setPen(tint);p.drawText(badge,Qt::AlignCenter,label);
        p.restore();
    }
    std::function<void(QStringList,BinDrop,bool,bool)> filmDrop;
    // DropDataRefList_170ad0 accepts a set of film references, excluding
    // the active movie. Resolve once per drag, not once per mouse move.
    QStringList filmRefs;
    bool placedRefs=false;
    bool resolveFilmRefs(const QByteArray &raw){
        filmRefs.clear();placedRefs=false;
        if(mode || insideClip() || raw.isEmpty() || raw.size()%16)return false;
        QStringList ids;
        for(qsizetype n=0;n<raw.size();n+=16)ids<<clipGuid(raw.constData()+n);
        if(ids.removeDuplicates())return false;
        QSet<QString> wanted(ids.cbegin(),ids.cend());
        QMap<int,QString> order;
        for(const auto &c:s.clips)if(!c.lane && wanted.contains(c.id))order.insert(c.state.start,c.id);
        if(!order.isEmpty()){
            if(order.size()!=ids.size())return false;
            placedRefs=true;filmRefs=order.values();return true;
        }
        try{
            for(const auto &entry:ClipBin::read(s.basis))
                if(!entry.active && entry.type=="DmeFilmClip" && entry.ticks>0)wanted.remove(entry.id);
        }catch(const std::exception &){return false;}
        if(!wanted.isEmpty())return false;
        filmRefs=ids;return true;
    }
protected:
    void dragEnterEvent(QDragEnterEvent *e)override{
        if(!e->source() || !filmDrop || !resolveFilmRefs(e->mimeData()->data("application/x-sfm-clip-bin-links"))){
            e->ignore();return;
        }
        e->setDropAction(Qt::MoveAction);e->accept();
    }
    bool previewFilmRefs(QDropEvent *e){
        clearBinHover();
        if(!e->source() || filmRefs.isEmpty() || mode || insideClip())return false;
        Transfer::Source payload;
        payload.label=tr("%n shot(s)",nullptr,filmRefs.size());payload.sequence=filmRefs;
        binHover=binDestination(e->position().toPoint(),e->modifiers().testFlag(Qt::ControlModifier),&payload);
        if(binHover.lane!=0)return false;
        e->setDropAction(binHover.copy?Qt::CopyAction:Qt::MoveAction);e->accept();return true;
    }
    void dragMoveEvent(QDragMoveEvent *e)override{
        if(!previewFilmRefs(e))e->ignore();
    }
    void dragLeaveEvent(QDragLeaveEvent *e)override{
        filmRefs.clear();clearBinHover();e->accept();
    }
    void dropEvent(QDropEvent *e)override{
        if(previewFilmRefs(e)){
            // Allow the source to finish its drag before a structural edit
            // replaces the session, its property tree and its storyboard.
            QTimer::singleShot(0,this,[this,ids=filmRefs,dest=binHover,placed=placedRefs,
                shift=e->modifiers().testFlag(Qt::ShiftModifier),film=s.film,revision=s.clipRevision]{
                if(filmDrop && film==s.film && revision==s.clipRevision)filmDrop(ids,dest,placed,shift);
            });
        }else e->ignore();
        filmRefs.clear();clearBinHover();
    }
