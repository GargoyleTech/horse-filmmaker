// Clip editor page. During a drag the proposed geometry is drawn over the
// current cut. Release commits both sides of a rolling edit as one command.
    int dragClip=-1,clipX=0,clipY=0,clipPressLeft=0;
    bool clipRippleScrolled=false;
    bool trackDrag=false;
    int dropLane=-1;
public:
    std::function<void(int,int,QString,ClipState,float)> changeAux;
    std::function<void(int,int)> addTrackClip;
    std::function<void(QString,bool,bool)> overlayProperties;
    std::function<void(QString,QByteArray)> groupUtility;
    std::function<void(int)> cleanupSounds;
    std::function<void(QString,bool)> trimTarget;
    std::function<void(QString)> reduceTarget;
    std::function<void(TrackGroupEdit::Op,QString,int)> editTrackStructure;
    std::function<void(int,QString)> inspectTrackElement;
    std::function<void(QString)> cleanupSoundGroup;
    std::function<void(ClipChanges,QMap<QString,int>,QString,int)> commitSynced;
    std::function<void(int,int)> transferSounds,editGap;
    std::function<void(QString,int,int)> clipboardAux;
    std::function<void(Clip,int)> transferAux;
    std::function<void(QString,QMap<QString,int>,bool)> batchAux;
    std::function<void(QStringList,bool)> selectSynchedShots;
    std::function<void(QStringList,bool)> bladeAtHead;
private:
    void cancelClipGesture(){
        if(auxDrag){auxDrag=false;auxStarts.clear();trackDrag=false;dropLane=-1;clipSnapText.clear();clipSnapCandidates.clear();unsetCursor();update();}
        if(dragClip<0)return;
        if(clipRippleScrolled)left=clipPressLeft;
        dragClip=-1;clipRippleScrolled=false;trackDrag=false;dropLane=-1;parentEdge=false;
        preview.clear();clipSnapText.clear();clipSnapCandidates.clear();unsetCursor();showHitStatus(QString());update();
    }
    bool acceptsSounds(int index,int lane)const{
        if(index<0 || index>=s.clips.size() || lane<1 || !s.tracks.contains(lane) || s.tracks[lane].kind!=1)return false;
        const auto &clip=s.clips[index];
        if(!clip.lane || lane==clip.lane || !hasClip(clip.id))return false;
        const auto &target=s.tracks.constFind(lane)->binding.base;
        for(const auto &c:s.clips)if(c.lane==clip.lane && hasClip(c.id)){
            SoundTransfer::Placement placement;
            if(!SoundTransfer::placement(c,target,placement))return false;
        }
        return true;
    }
    void updateClipGesture(QPoint pos,Qt::KeyboardModifiers mods){
        chooseEdgeMode(mods);
        const bool scrollRipple=rippleEdge && trimMode>=1 && trimMode<=3;
        if(clipRippleScrolled || scrollRipple)left=clipPressLeft;
        clipRippleScrolled=scrollRipple;
        trackDrag=s.clips[dragClip].lane && action==MoveClip && (mods&Qt::ShiftModifier);
        dropLane=-1;
        if(trackDrag){
            preview.clear();clipSnapText.clear();
            int lane=laneAt(pos.y());
            if(acceptsSounds(dragClip,lane))dropLane=lane;
            setCursor(dropLane>0?Qt::DragMoveCursor:Qt::ForbiddenCursor);
        }else{
            setEdgeCursor();previewClipDrag(pos);
            if(clipRippleScrolled && preview.contains(dragClip)){
                const auto &c=s.clips[dragClip];
                const auto applied=preview.value(dragClip);
                // The outgoing cut moves opposite to the left handle's applied delta.
                const qint64 before=c.ref.global(c.ref.film,c.state.end());
                const qint64 after=c.ref.global(c.ref.film,applied.end());
                left=clipPressLeft+qRound(double(after-before)*s.fps/10000.);
            }
        }
        update();
    }
    QScrollBar *clipScroll=nullptr;
    // Browser and film row use the same shot-keyed still. Never assign
    // the previous shot's viewport image from inside a timeline paint.
    public:
    std::function<QPixmap(const QString &)> filmPreview;
    QPixmap iconPixmap(const char *name){
        static QMap<QString,QPixmap> cache;
        auto it=cache.find(name);
        if(it==cache.end())it=cache.insert(name,QPixmap(QString("tools:images/valve_style/%1.png").arg(name)));
        return it.value();
    }
    void drawRowIcon(QPainter &p,const char *name,int x,int y){
        const QPixmap pix=iconPixmap(name);
        if(!pix.isNull())p.drawPixmap(x,y,pix);
    }
    // Structural edits and sound undo can change every following array index.
    // An old selection must never silently start pointing at the next clip.
#include "clip_selection.inl"
    bool reorder=false;
    EditKind action=MoveClip;
    ClipChanges preview;
    // The group GUID distinguishes same-named groups in different shots.
    QSet<QString> groupMinimized;
    bool pictureMinimized=false;
#include "clip_scope.inl"
    QMap<QString,double> clipDisplayScales,trackDisplayScales,groupDisplayScales;
    double filmDisplayScale=1.0,pictureDisplayScale=1.0;
    // Default vertical layout (pixel-measured from the original): 28 px
    // ruler strip, 20 px "Picture" group row, 94 px film row, 6 px gap,
    // then track groups of 19 px header rows and 21/53 px track rows with
    // 6 px between groups.
    int clipTop()const{return 28;}
    int clipBottom()const{return height()-19;}
    int picTop()const{return insideClip()?clipTop():clipTop()-clipScroll->value();}
    int trackTop()const{return clipTop()+(insideClip()?pictureHeaderHeight():0);}
    int filmTopY()const{return picTop()+pictureHeaderHeight();}
    int filmClipH()const{return qMax(1,qRound(46*filmDisplayScale*pictureDisplayScale));}
    int filmRowH()const{return 48+filmClipH();}
    int headerRowH()const{return 19;}
    int collapsedLaneH()const{return 21;}
    int soundClipBandH(double scale)const{return qMax(1,qRound(32*scale));}
    double soundTrackScale(const Session::Lane &track)const{
        return trackDisplayScales.value(track.id,1.0)*groupDisplayScales.value(track.groupKey,1.0);
    }
    struct LaneRect {int lane;QString group;int top;int h;};
    QVector<LaneRect> laneRows(int pictureTop)const{
        QVector<LaneRect> rows;
        int y=pictureTop+pictureHeaderHeight()+(showPictureRow()?filmRowH():0);
        QMap<int,double> largestClipScales;
        for(const auto &clip:s.clips)if(clip.lane>0){
            const double scale=clipDisplayScales.value(clip.id,1.0);
            largestClipScales[clip.lane]=qMax(largestClipScales.value(clip.lane,0.0),scale);
        }
        QStringList groups=s.groupOrder;
        QMap<QString,QList<int>> grouped;
        for(auto i=s.tracks.cbegin();i!=s.tracks.cend();++i){
            const auto &key=i->groupKey;
            if(!s.timelineGroups.contains(key) && !grouped.contains(key))groups.append(key);
            grouped[key].append(i.key());
        }
        for(const auto &group:groups){
            if(!inClipGroup(group))continue;
            y+=6;
            rows.append({-1,group,y,headerRowH()});
            y+=headerRowH();
            if(groupMinimized.contains(group))continue;
            for(int lane:grouped.value(group)){
                const auto &track=s.tracks.constFind(lane).value();
                const int band=track.collapsed?0:soundClipBandH(soundTrackScale(track)*largestClipScales.value(lane,1.0));
                int h=collapsedLaneH()+band;
                // Stacked rows of overlapping clips grow the track.
                if(!track.collapsed)h=qMax(h,clipStacking().bottoms.value(lane,0)+6);
                rows.append({lane,group,y,h});
                y+=h;
            }
        }
        return rows;
    }
    QVector<LaneRect> laneRows()const{return laneRows(clipTop()-clipScroll->value());}
    void updateClipScroll(){
        if(mode){clipScroll->hide();return;}
        const auto rows=laneRows(clipTop());
        int end=clipTop()+pictureHeaderHeight()+(showPictureRow()?filmRowH():0);
        if(!rows.isEmpty())end=rows.last().top+rows.last().h;
        const int page=qMax(0,clipBottom()-trackTop());
        const int extent=clipScroll->sizeHint().width();
        clipScroll->setGeometry(width()-extent,trackTop(),extent,page);
        clipScroll->setPageStep(page);
        clipScroll->setRange(0,qMax(0,end-clipBottom()));
        clipScroll->setVisible(clipScroll->maximum()>0);
    }
    QRect clipViewport()const{
        return QRect(gut(),clipTop(),qMax(0,timeRight()-gut()),qMax(0,clipBottom()-clipTop()));
    }
    void revealLane(int lane){
        if(!lane){clipScroll->setValue(0);return;}
        groupMinimized.remove(s.tracks.value(lane).groupKey);
        updateClipScroll();
        for(const auto &r:laneRows())if(r.lane==lane){
            const int scroll=clipScroll->value();
            if(r.top<trackTop() || r.h>clipBottom()-trackTop())clipScroll->setValue(scroll+r.top-trackTop());
            else if(r.top+r.h>clipBottom())clipScroll->setValue(scroll+r.top+r.h-clipBottom());
            return;
        }
    }
    void revealSelectionRows(const QList<int> &lanes){
        int top=INT_MAX,bottom=INT_MIN;
        for(int lane:lanes){
            if(lane==0)pictureMinimized=false;
            else groupMinimized.remove(s.tracks.value(lane).groupKey);
        }
        updateClipScroll();
        if(lanes.contains(0) && showPictureRow()){
            top=filmTopY();bottom=top+filmRowH();
        }
        for(const auto &r:laneRows())if(r.lane>0 && lanes.contains(r.lane)){
            top=qMin(top,r.top);bottom=qMax(bottom,r.top+r.h);
        }
        if(top==INT_MAX)return;
        if(bottom-top>clipBottom()-trackTop()){revealLane(lanes.first());return;}
        int scroll=clipScroll->value();
        if(top<trackTop())clipScroll->setValue(scroll+top-trackTop());
        else if(bottom>clipBottom())clipScroll->setValue(scroll+bottom-clipBottom());
    }
    int laneAt(int py,int *top=nullptr)const{
        if(py<trackTop() || py>=clipBottom())return -1;
        if(showPictureRow() && py>=filmTopY() && py<filmTopY()+filmRowH()){
            if(top)*top=filmTopY();
            return 0;
        }
        for(const auto &r:laneRows())if(r.lane>0 && py>=r.top && py<r.top+r.h){
            if(top)*top=r.top;
            return r.lane;
        }
        return -1;
    }
    QString groupRowAt(int py)const{
        if(py<trackTop() || py>=clipBottom())return QString();
        for(const auto &r:laneRows())if(r.lane<0 && py>=r.top && py<r.top+r.h)return r.group;
        return QString();
    }
    double clipEdgeFrame(const Clip &clip,int tick)const{
        return clip.ref.global(clip.ref.film,tick)*s.fps/10000.;
    }
    int clipBandInset(const Clip &clip,int &height)const{
        const double scale=soundTrackScale(s.tracks.value(clip.lane))
            *clipDisplayScales.value(clip.id,1.0);
        const int band=soundClipBandH(scale);
        height=qMax(1,band-10);
        return collapsedLaneH()+qMin(4,band-1);
    }
    // CQTimelineTrackView::Slot73 0x18d6f0 with RemoveEndedClipRects 0x18d080
    // and AssignClipRectRow 0x18c300: in track order, a clip that overlaps an
    // earlier, still running clip of the same track moves to the first free
    // row below one of them (s_flRowSpacing 4 px). The track grows to fit.
    // Rows follow the committed timing, so a drag preview does not restack.
    struct ClipStack {
        QHash<QString,int> offsets;
        QHash<int,int> bottoms;
        int revision=-1,clipRevision=-1,audioRevision=-1,lanes=-1;
        qsizetype clips=-1,items=-1;
        const void *data=nullptr;
        quint64 scales=~quint64(0);
    };
    mutable ClipStack clipStack;
    quint64 clipScaleGeneration=0;
    const ClipStack &clipStacking()const{
        auto &k=clipStack;
        qsizetype items=0;
        for(const auto &t:s.tracks)items+=t.elements.size();
        if(k.revision==s.revision && k.clipRevision==s.clipRevision && k.audioRevision==s.audioRevision &&
           k.lanes==s.lanes && k.clips==s.clips.size() && k.items==items && k.data==s.clips.constData() &&
           k.scales==clipScaleGeneration)return k;
        k.revision=s.revision;k.clipRevision=s.clipRevision;k.audioRevision=s.audioRevision;k.lanes=s.lanes;
        k.clips=s.clips.size();k.items=items;k.data=s.clips.constData();k.scales=clipScaleGeneration;
        k.offsets.clear();k.bottoms.clear();
        struct Item {QString id;qint64 start,end;int base,top,h;};
        QMap<int,QVector<Item>> lanes;
        auto add=[&](int lane,const Clip &c){
            int h;const int base=clipBandInset(c,h);
            lanes[lane].append({c.id,c.state.start,qint64(c.state.start)+c.state.duration,base,base,h});
        };
        for(const auto &c:s.clips)if(c.lane>0)add(c.lane,c);
        for(auto t=s.tracks.cbegin();t!=s.tracks.cend();++t)if(t->kind!=1)
            for(const auto &c:t->elements)add(t.key(),c);
        for(auto it=lanes.begin();it!=lanes.end();++it){
            QVector<Item> active;
            int bottom=0;bool stacked=false;
            for(auto item:it.value()){
                for(int j=int(active.size())-1;j>=0;--j)if(active[j].end<=item.start)active.remove(j);
                auto overlaps=[&](int top){
                    for(const auto &o:active)if(top<o.top+o.h && o.top<top+item.h)return true;
                    return false;
                };
                if(!active.isEmpty() && overlaps(item.top)){
                    int best=-1,most=item.top;
                    for(const auto &o:active){
                        const int y=o.top+o.h-1+4;
                        if(!overlaps(y) && (best<0 || y<best))best=y;
                        most=qMax(most,y);
                    }
                    item.top=best>=0?best:most;
                    k.offsets.insert(item.id,item.top-item.base);stacked=true;
                }
                bottom=qMax(bottom,item.top+item.h);
                active.append(item);
            }
            // Only stacked rows grow the track; an unstacked lane keeps its band.
            if(stacked)k.bottoms.insert(it.key(),bottom);
        }
        return k;
    }
    QRect clipRect(const Clip &clip,int top,double begin,double end)const{
        int clipHeight=filmClipH();
        int inset=25;
        if(clip.lane){
            inset=clipBandInset(clip,clipHeight)+clipStacking().offsets.value(clip.id,0);
        }
        QRect r(x(begin),top+inset,qMax(1,x(end)-x(begin)-1),clipHeight);
        if(!clip.lane){
            const int strip=qMax(gut(),x(0)+20);
            r=r.intersected(QRect(strip+1,top+inset,qMax(0,width()-strip-3),clipHeight));
        }
        return r;
    }
    int clipAt(const QPoint &pos)const{
        if(!clipViewport().contains(pos))return -1;
        int top=0;
        const int lane=laneAt(pos.y(),&top);
        if(lane<0 || (lane && s.tracks.value(lane).collapsed))return -1;
        for(int i=s.clips.size()-1;i>=0;--i){
            const Clip &c=s.clips[i];
            if(c.lane!=lane)continue;
            const QRect r=clipRect(c,top,clipEdgeFrame(c,c.state.start),clipEdgeFrame(c,c.state.end()));
            if(r.width()>=2 && r.contains(pos))return i;
        }
        return -1;
    }
    void scaleClipDisplay(const QPoint &pos,double wheelSteps){
        if(!wheelSteps || pos.x()>=timeRight() || pos.y()<trackTop() || pos.y()>=clipBottom())return;
        double *scale=nullptr;
        const int hit=clipAt(pos);
        const int lane=hit>=0?s.clips[hit].lane:laneAt(pos.y());
        if(hit>=0 && s.clips[hit].lane){
            const QString &id=s.clips[hit].id;
            scale=&clipDisplayScales[id];
        }else if(lane==0)scale=&filmDisplayScale;
        else if(lane>0)scale=&trackDisplayScales[s.tracks.value(lane).id];
        else if(pos.y()>=picTop() && pos.y()<filmTopY())scale=&pictureDisplayScale;
        else{
            const QString group=groupRowAt(pos.y());
            if(!group.isNull())scale=&groupDisplayScales[group];
        }
        if(!scale)return;
        // The retail multiplier adds five percentage points per wheel step.
        const double factor=qMax(1.0,100+5*wheelSteps)/100;
        *scale=qBound(0.02,(*scale>0?*scale:1.0)*factor,16.0);
        ++clipScaleGeneration;
        updateClipScroll();
        update();
    }
    EditKind hitAction(int i,int px,Qt::KeyboardModifiers mods)const{
        const Clip &c=s.clips[i];
        const double begin=clipEdgeFrame(c,c.state.start);
        int start=x(begin),end=x(clipEdgeFrame(c,c.state.end()));
        if(!c.lane && begin>=left)start=qMax(start,qMax(gut(),x(0)+20)+1);
        // HitTest_166990: twice a 5 px margin, or 1 px for clips of 25 px or
        // less. Clips of 3 px or less have no edge (retail has no hit at all;
        // x64 keeps them movable).
        const int width=qMax(0,end-start);
        // A film clip's cut shared with its neighbour is tested first
        // (FindAdjacentClipAt_1667a0, then GetInOutHit_197c50).
        const EditKind cut=adjacentCut(i,px,start,end);
        if(cut!=MoveClip)return cut;
        const int zone=width<=3?0:width<=25?2:10;
        if(px<start+zone)return TrimStart;
        if(px>=end-zone)return TrimEnd;
        return clipBodyAction(mods);
    }
    // Drag status text: GetClipHitName_197e20 plus ", Ripple" as in
    // GetDescription 0x1983b0 (mode 3 always, film clips without Shift).
    // The undo step uses the retail operation name from edgeUndoLabel().
    QString edgeStatusText()const{
        if(parentEdge)return parentHitText(trimMode);
        // In/out cuts (9-13) and the body modes (14-16) use the same table.
        if(!trimMode && dragHitCode() && dragClip>=0 && dragClip<s.clips.size())
            return clipHitText(dragHitCode(),!s.clips[dragClip].lane,dragMods);
        if(trimMode<1 || trimMode>8 || dragClip<0 || dragClip>=s.clips.size())return edgeLabel();
        static const char *const names[]={
            QT_TR_NOOP("Roll In"),QT_TR_NOOP("Stick In"),QT_TR_NOOP("Scale In"),QT_TR_NOOP("Create Gap In"),
            QT_TR_NOOP("Roll Out"),QT_TR_NOOP("Stick Out"),QT_TR_NOOP("Scale Out"),QT_TR_NOOP("Create Gap Out")};
        QString text=tr(names[trimMode-1]);
        // rippleEdge is film && (!Shift || kind 3); kind 3 needs Shift, so
        // Scale Out on film drops the suffix as retail does.
        if(trimMode==3 || (!s.clips[dragClip].lane && rippleEdge && trimMode!=7))text+=tr(", Ripple");
        return text;
    }
    QString actionTitle(EditKind a)const{
        if(a==SlipMedia)return tr("Slip media");
        if(a==RollStart || a==RollEnd)return tr("Roll cut");
        if(a==TrimStart || a==TrimEnd)return tr("Trim clip");
        return tr("Move clip");
    }
    void changeClips(ClipChanges changes,const QString &title,int follow=-1){
        if(changes.isEmpty())return;
        QMap<QString,int> aux;
        if(!followPicture(changes,aux,false)){
            QMessageBox::warning(this,title,tr("A synchronized clip would exceed the time limit."));return;
        }
        emit editing();
        // A shifted sound can outlast the picture. The lightweight native
        // command cannot extend a movie. Check the final partial frame
        // conservatively and resolve the exact endpoint in the writer.
        bool picture=false,tail=false;
        for(auto it=changes.cbegin();it!=changes.cend();++it){
            const auto &clip=s.clips[it.key()];
            if(!clip.lane){picture=true;continue;}
            if(!clip.ref.ownerShot && it->start>clip.state.start &&
               s.tracks.value(clip.lane).synched && clip.begin<s.count && clip.end>0 &&
               it->end()>clip.filmTime(qMax(0,s.count-1)))tail=true;
        }
        if(!aux.isEmpty() || (picture && tail)){
            if(commitSynced)commitSynced(changes,aux,title,follow);
            return;
        }
        history->push(new ClipEdit(changes,title));update();
        if(follow>=0)emit seek(s.clips[follow].begin);
    }
    // The track menu's Mute/Unmute Track both run MuteTrack_17d360, whose
    // undo scope is always "Mute Track"; the header button names the change.
    // OnMuteClicked (trackview_buttons_r2g.cpp) applies a Shift click to
    // every track of the parent group. Retail runs it under
    // CDisableUndoScopeGuard; x64 keeps one undo step so the change marks
    // the document modified (see QT_PARITY Track headers).
    void toggleTrack(int lane,bool fromMenu=false,bool group=false){
        if(lane>0){
            const bool muted=!trackMix(lane).muted;
            QMap<int,TrackMix> change;
            const QString key=s.tracks.value(lane).groupKey;
            for(int l=group?1:lane;l<=(group?s.lanes:lane);++l){
                auto t=s.tracks.constFind(l);
                if(t==s.tracks.cend() || (group && (t->id.isEmpty() || t->groupKey!=key)))continue;
                auto mix=trackMix(l);if(mix.muted==muted)continue;
                mix.muted=muted;change.insert(l,mix);
            }
            if(change.isEmpty())return;
            emit editing();
            history->push(new TrackMixEdit(change,fromMenu || muted?tr("Mute Track"):tr("Unmute Track")));
            update();return;
        }
        ClipChanges change;
        for(int i=0;i<s.clips.size();++i)if(s.clips[i].lane==lane){
            auto a=s.clips[i].state;a.trackMuted=!a.trackMuted;change.insert(i,a);
        }
        changeClips(change,fromMenu?tr("Mute Track"):tr("Toggle track mute"));
    }
    // Lane-level DmeTrack toggles. Retail wraps the sync toggle in undo
    // ("Toggle Sync") but the collapse arrow in CDisableUndoScopeGuard, so
    // only synched goes through the history stack.
    class LaneToggleEdit:public QUndoCommand {
        QMap<int,QPair<bool,bool>> before,after;
        void apply(const QMap<int,QPair<bool,bool>> &state){
            for(auto i=state.constBegin();i!=state.constEnd();++i){
                auto t=s.tracks.find(i.key());
                if(t!=s.tracks.end()){t->synched=i.value().first;t->collapsed=i.value().second;}
            }
            ++s.revision;
        }
    public:
        LaneToggleEdit(const QMap<int,QPair<bool,bool>> &change,const QString &label):after(change){
            setText(label);
            for(auto i=change.constBegin();i!=change.constEnd();++i)
                before.insert(i.key(),qMakePair(s.tracks.value(i.key()).synched,s.tracks.value(i.key()).collapsed));
        }
        void undo(){apply(before);}
        void redo(){apply(after);}
    };
    int laneClipCount(int lane)const{
        if(lane && s.tracks.value(lane).kind!=1)return int(s.tracks.value(lane).elements.size());
        int n=0;
        for(const auto &c:s.clips)if(c.lane==lane)++n;
        return n;
    }
    // Retail applies Shift to every track of the group in one step.
    void toggleLaneSynch(int lane,bool group){
        const auto clicked=s.tracks.value(lane);
        const bool synched=!clicked.synched;
        QMap<int,QPair<bool,bool>> change;
        for(int l=group?1:lane;l<=(group?s.lanes:lane);++l){
            auto t=s.tracks.find(l);
            if(t==s.tracks.end() || t->id.isEmpty() || t->groupKey!=clicked.groupKey || t->synched==synched)continue;
            change.insert(l,qMakePair(synched,t->collapsed));
        }
        if(change.isEmpty())return;
        emit editing();
        history->push(new LaneToggleEdit(change,tr("Toggle Sync")));
        update();
    }
    void toggleLaneCollapsed(int lane,bool group){
        const auto clicked=s.tracks.value(lane);
        const bool collapsed=!clicked.collapsed;
        bool changed=false;
        for(int l=group?1:lane;l<=(group?s.lanes:lane);++l){
            auto t=s.tracks.find(l);
            if(t==s.tracks.end() || t->id.isEmpty() || t->groupKey!=clicked.groupKey || t->collapsed==collapsed)continue;
            t->collapsed=collapsed;changed=true;
        }
        if(!changed)return;
        ++s.revision;updateClipScroll();update();
    }
    bool muteClipSelection()const{
        // CQTimelineEditor::ToggleMuteSelectedClips_175c10 mutes a mixed
        // selection even if the last clicked clip is already muted.
        for(const auto &c:s.clips)if(hasClip(c.id) && !c.state.muted)return true;
        for(auto c:selectedAux())if(!c->state.muted)return true;
        return false;
    }
    // Undo names: the menu's OnMuteSelectedClips records "Mute Clips" /
    // "Unmute Clips"; the M toggle (editor_actions_r6) "Mute Clip(s)".
    void setSelectedClipsMuted(int i,bool on,bool toggle=false){
        if(i<0 || i>=s.clips.size())return;
        ClipChanges change;
        for(int j=0;j<s.clips.size();++j)if(hasClip(s.clips[j].id) && s.clips[j].state.muted!=on){
            auto a=s.clips[j].state;a.muted=on;change[j]=a;
        }
        changeClips(change,toggle?(on?tr("Mute Clip(s)"):tr("Unmute Clip(s)")):on?tr("Mute Clips"):tr("Unmute Clips"));
    }
    void toggleClip(int i){setSelectedClipsMuted(i,muteClipSelection(),true);}
    // Mute Clips (0x210) / Unmute Clips (0x214) are always enabled and run
    // MuteSelectedClips_182d20 over every selected clip type; with nothing
    // to change they do nothing. A mixed film/sound + aux selection takes
    // one step for each part.
    // The aux menu/shortcut toggles (ToggleMuteSelectedClips) pass toggle so
    // a mixed selection's film/sound part is muted too, as "Mute Clip(s)".
    void muteSelectedClips(bool on,bool toggle=false){
        int film=-1;
        for(int j=0;j<s.clips.size();++j)if(hasClip(s.clips[j].id) && s.clips[j].state.muted!=on){film=j;break;}
        bool aux=false;
        for(auto c:selectedAux())if(c->state.muted!=on){aux=true;break;}
        if(film>=0)setSelectedClipsMuted(film,on,toggle);
        if(aux && batchAux)batchAux("mute",{},on);
    }
    // A lane is muted when its clips carry the track mute or, for a lane
    // with no clips, when the sound binding is muted.
    bool isLaneMuted(int lane)const{
        for(const auto &c:s.clips)if(c.lane==lane)return c.state.trackMuted;
        return lane && s.tracks.value(lane).binding.muted;
    }
    // The retail group header mute button mutes or unmutes every track of
    // the group in one step.
    void toggleGroupMute(const QString &group){
        bool all=true,any=false;
        for(int lane=1;lane<=s.lanes;++lane)if(s.tracks.value(lane).groupKey==group){
            any=true;
            if(!isLaneMuted(lane))all=false;
        }
        if(!any)return;
        QMap<int,TrackMix> change;
        for(int lane:s.tracks.keys())if(s.tracks[lane].groupKey==group){
            auto mix=trackMix(lane);mix.muted=!all;change.insert(lane,mix);
        }
        emit editing();
        history->push(new TrackMixEdit(change,all?tr("Unmute %1 group").arg(groupInfo(group).title):tr("Mute %1 group").arg(groupInfo(group).title)));
        update();
    }
    void toggleGroupCollapsed(const LaneRect *row,bool all){
        const bool minimize=row?!groupMinimized.contains(row->group):!pictureMinimized;
        if(all){
            if(!insideClip() && pictureHeaderHeight())pictureMinimized=minimize;
            for(const auto &r:laneRows())if(r.lane<0){
                if(minimize)groupMinimized.insert(r.group);
                else groupMinimized.remove(r.group);
            }
        }else if(!row)pictureMinimized=minimize;
        else if(minimize)groupMinimized.insert(row->group);
        else groupMinimized.remove(row->group);
        updateClipScroll();
        update();
    }
    enum ClipOperation {
        Remove=2, Ripple=3, InsertBefore=4, InsertAfter=5, Duplicate=6, BakeOffset=8,
        CopyClip=9, CutClip=10, PasteBefore=11, PasteAfter=12, PasteAtHead=13, DuplicateSelection=18
    };
    void editStructure(int i,int op,int direction=1){
        if(i<0?insideClip():(i>=s.clips.size() || !inClipLane(s.clips.at(i).lane)))return;
        if(op==PasteAtHead && Transfer::buffer.sets() && (i<0 || (i<s.clips.size() && !s.clips[i].lane))){
            emit editing();emit structureClip(i,15);return;
        }
        if(i<0 && op==PasteAtHead){
            // No selected destination defaults to the picture track.
            if(canPasteClip(0)){emit editing();emit structureClip(-1,op);}
            else QToolTip::showText(mapToGlobal(QPoint(gut(),filmTopY())),tr("Copy a shot or select a sound clip on the destination track."),this);
            return;
        }
        if(i<0 || i>=s.clips.size())return;
        const Clip c=s.clips[i];
        if(clipIds.size()>1 && (op==CopyClip || op==CutClip || op==DuplicateSelection ||
            op==PasteAtHead || op==PasteBefore || op==PasteAfter)){
            emit editing();emit structureClip(i,op);return;
        }
        if(c.lane && (op==Ripple || op==InsertBefore || op==InsertAfter || op==Duplicate || op==BakeOffset))return;
        if((op==PasteBefore || op==PasteAfter || op==PasteAtHead) && !canPasteClip(c.lane)){
            QToolTip::showText(mapToGlobal(QPoint(gut(),filmTopY())),tr("Copy a clip compatible with this track first."),this);
            return;
        }
        emit editing();
        selectedMark.clear();
        setClipIds({c.id});
        QString adjacent;
        if(op==Remove || op==Ripple || op==CutClip){
            int other=neighbour(i,direction);
            if(other>=0)adjacent=s.clips[other].id;
        }
        // A structural edit can reopen the document and replace this widget.
        QPointer<Timestrip> alive(this);
        if(op==Remove && c.lane && c.added)history->push(new SoundEdit(c,i,true));
        else emit structureClip(i,op);
        if(!alive)return;
        if((op==Remove || op==Ripple || op==CutClip) && hasClip(c.id) && clipSelection()<0)setClipIds({adjacent});
        update();
    }
    bool isBladeShortcut(const QKeyEvent *e)const{
        return e->key()==Qt::Key_B &&
            (e->modifiers()==Qt::NoModifier || e->modifiers()==Qt::ShiftModifier);
    }
    void invokeBlade(QStringList ids,bool bake){
        if(!bladeAtHead)return;
        emit editing();
        selectedMark.clear();
        bladeAtHead(ids,bake);
    }
    void addCreateGroupAction(QMenu &menu){
        auto entry=menu.addAction(clipBindings.caption(ClipBindings::CreateGroup,tr("Create Group...")));
        entry->setEnabled(!clipIds.isEmpty() && bool(createClipGroup));
        connect(entry,&QAction::triggered,this,[this,ids=clipIds]{
            // Let the context menu finish dispatching before a structural reload.
            QTimer::singleShot(0,this,[this,ids]{
                if(!mode && ids==clipIds)runClipCommand(ClipBindings::CreateGroup);
            });
        });
    }
    // Retail clip menu titles; overlays and other effects use Effects Clip.
    static QString clipTypeTitle(const QString &clipType){
        if(clipType=="DmeFilmClip")return tr("Film Clip");
        if(clipType=="DmeSoundClip")return tr("Sound Clip");
        if(clipType=="DmeChannelsClip")return tr("Channel Clip");
        return tr("Effects Clip");
    }
    // IsTimeInSelectedClips 0x174790: the head lies inside a selected clip.
    bool timeInSelectedClips()const{
        for(const auto &id:clipIds){
            int i=clipIndexOf(id);
            const Clip *c=i>=0?&s.clips[i]:auxById(id);
            // Aux elements carry only media state, so measure both kinds the
            // way frameClips() does.
            if(c && c->frameAt(c->state.start)<=s.frame && s.frame<c->frameAt(c->state.end()))return true;
        }
        return false;
    }
    // Editor-level commands (Edit > Clip Position, Frame Clips) are found by
    // their retail object name so menus reuse their shortcut and enable state.
    QAction *editorAction(const QString &name)const{
        if(auto a=window()->findChild<QAction*>(name))return a;
        for(auto w:QApplication::topLevelWidgets())if(auto a=w->findChild<QAction*>(name))return a;
        return nullptr;
    }
    QAction *forwardEditorAction(QMenu &menu,const char *name,const QString &fallback,bool enabled=true){
        QPointer<QAction> source=editorAction(QString::fromLatin1(name));
        QString text=source?source->text():fallback;
        if(source && !source->shortcut().isEmpty())text+=QLatin1Char('\t')+source->shortcut().toString(QKeySequence::NativeText);
        auto a=menu.addAction(text);
        a->setObjectName(QString::fromLatin1(name));
        a->setEnabled(enabled && source && source->isEnabled());
        // Defer so the command sees the popup closed and no button held.
        connect(a,&QAction::triggered,this,[this,source]{
            QTimer::singleShot(0,this,[source]{if(source && source->isEnabled())source->trigger();});
        });
        return a;
    }
    bool clipShortcut(QKeyEvent *e){
        if(dragClip>=0 || dragMark>=0 || panning || scrubbing)return false;
        auto mods=e->modifiers();
        bool plain=mods==Qt::NoModifier,shift=mods==Qt::ShiftModifier;
        if(plain && e->key()==Qt::Key_L){
            int i=selectedSoundIndex();
            if(!e->isAutoRepeat() && !auxDrag && soundCommand && i>=0)
                soundCommand(i,"preview");
            return true;
        }
        if(plain && e->key()==Qt::Key_V){
            if(!e->isAutoRepeat() && !auxDrag)toggleClip(clipSelection());
            return true;
        }
        if(isBladeShortcut(e)){
            if(!auxDrag && !e->isAutoRepeat())invokeBlade(clipIds,plain);
            return true;
        }
        if(e->matches(QKeySequence::SelectAll)){
            int i=clipSelection();
            selectTrackClips(insideClip() || (i>=0 && s.clips[i].lane)?-1:0,0);return true;
        }
        int op=0;
        if(e->key()==Qt::Key_Delete && (plain || shift))op=shift?Ripple:Remove;
        if(e->key()==Qt::Key_Backspace && plain)op=Remove;
        if(e->key()==Qt::Key_Insert && (plain || shift))op=shift?InsertBefore:InsertAfter;
        // QKeySequence::Paste and Cut also match Shift+Insert and
        // Shift+Delete, which belong to shot insertion and ripple delete.
        if(mods==Qt::ControlModifier){
            if(e->key()==Qt::Key_D)op=Duplicate;
            if(e->key()==Qt::Key_C)op=CopyClip;
            if(e->key()==Qt::Key_X)op=CutClip;
            if(e->key()==Qt::Key_V)op=PasteAtHead;
        }
        if(!op)return false;
        if(e->isAutoRepeat() || (op!=PasteAtHead && selectedIndex()>=0))return true;
        int i=clipSelection();
        if((op==Remove || op==Ripple) && i>=0 && !s.clips[i].lane){
            if(deletePicture)deletePicture(clipIds,e->key()==Qt::Key_Backspace?-1:1);
            return true;
        }
        if(clipIds.size()>1){
            if(op==Remove || (op==Ripple && i>=0 && !s.clips[i].lane)){
                if(deleteSelectedClips)deleteSelectedClips(clipIds,op==Ripple);
            }else if(op==CopyClip || op==CutClip || op==Duplicate || op==PasteAtHead){
                editStructure(i,op==Duplicate?DuplicateSelection:op);
            }else QToolTip::showText(mapToGlobal(QPoint(gut(),clipTop())),tr("Select one clip for this command."),this);
            return true;
        }
        if(i>=0 || op==PasteAtHead)editStructure(i,op,e->key()==Qt::Key_Backspace?-1:1);
        return true;
    }
#include "track_menus.inl"
#include "track_header_drag.inl"
#include "aux_selection.inl"
#include "aux_clip_view.inl"
#include "clip_menus.inl"
    // PopulateTrackMenu 0x1733a0, non-film branch after Delete/Rename:
    // Select, Add Track, Add Clip to Track / Add Command Trigger, Set Volume
    // and Record Narration (sound), Solo, Mute, then Cleanup with Trim
    // Handles and Remove Muted Sounds. Returns the add and record actions.
    QPair<QAction*,QAction*> soundTrackActions(QMenu &menu,int lane,int frame){
        const auto &track=s.tracks[lane];
        if(track.kind==1)clipSelectionMenu(menu,lane);
        else auxSelectionMenu(menu,lane,frame);
        addSoundTrackAction(menu,track.groupKey);
        auto add=menu.addAction(track.kind==0?tr("Add Command Trigger"):tr("Add Clip to Track"));
        add->setObjectName(track.kind==0?"AddCommandTrigger":"AddClipToTrack");
        menu.addSeparator();
        QAction *record=nullptr;
        if(track.kind==1)menu.addAction(tr("Set Volume"),this,[this,lane]{
            auto mix=trackMix(lane);
            bool ok=false;
            // EditTrackVolume 0x17cdd0 titles the prompt "Edit Volume"; the
            // menu item and the undo step say "Set Volume".
            float gain=float(QInputDialog::getDouble(this,tr("Edit Volume"),tr("Enter volume"),
                qBound(0.f,mix.gain,1.f),0.,1.,4,&ok));
            if(!ok || gain==mix.gain)return;
            mix.gain=gain;
            history->push(new TrackMixEdit({{lane,mix}},tr("Set Volume")));update();
        })->setObjectName("SetVolume");
        if(track.kind==1){record=menu.addAction(tr("Record Narration"));record->setObjectName("RecordNarration");}
        menu.addSeparator();
        menu.addAction(s.soloFor(track.kind)==track.id?tr("Remove Solo on Track"):tr("Solo on Track"),this,[this,lane]{
            const auto &t=s.tracks[lane];
            auto &id=t.kind==1?s.soloSound:s.soloOther[t.kind];
            id=id==t.id?QString():t.id;
            if(t.kind==1)++s.audioRevision;
            else if(t.binding.solo)t.binding.solo(t.binding.base.track,!id.isEmpty());
            ++s.revision;update();
        })->setObjectName(s.soloFor(track.kind)==track.id?"RemoveSoloOnTrack":"SoloOnTrack");
        menu.addAction(isLaneMuted(lane)?tr("Unmute Track"):tr("Mute Track"),this,[this,lane]{toggleTrack(lane,true);})
            ->setObjectName(isLaneMuted(lane)?"UnmuteTrack":"MuteTrack");
        menu.addSeparator();
        auto cleanup=menu.addMenu(tr("Cleanup"));
        cleanup->addAction(tr("Trim Handles"),this,[this,id=track.id]{if(trimTarget)trimTarget(id,false);})->setObjectName("TrimHandles");
        // Retail lists Remove Muted Sounds on every track; only sound tracks have muted sounds.
        auto clean=cleanup->addAction(tr("Remove Muted Sounds"));
        clean->setObjectName("RemoveMutedSounds");
        clean->setProperty("cleanupSounds",true);
        clean->setEnabled(track.kind==1 && std::any_of(s.clips.cbegin(),s.clips.cend(),[lane](const Clip &c){
            return c.lane==lane && c.state.muted;
        }));
        // x64 extra after the retail cleanup items.
        if(track.kind==0)cleanup->addAction(tr("Remove Redundant Keys in Logs"),this,[this,id=track.id]{
            if(reduceTarget)reduceTarget(id);
        });
        return qMakePair(add,record);
    }
    void gapMenu(int lane,int px,QPoint pos){
        emit editing();
        int frame=px<gut()?s.frame:at(px);
        // PopulateTrackMenu 0x1733a0 takes GetCurrentMediaTime() once and
        // gives it to AddEffectClip, AddSoundClipToTrackWithDialog and
        // AddCommandTrigger: Add Clip to Track / Add Command Trigger start
        // at the playhead. The clicked frame is kept for the x64 paste.
        const int head=s.frame;
        QMenu menu(this);
        if(!lane && px>=gut()){
            menu.addAction(tr("Gap"))->setEnabled(false);
            auto gapAction=[&](QString title,int op){
                auto a=menu.addAction(title);
                connect(a,&QAction::triggered,this,[this,frame,op]{if(editGap)editGap(frame,op);});
                return a;
            };
            auto close=gapAction(tr("Remove Gap"),SessionFile::CloseGap);
            bool later=false;
            for(const auto &c:s.clips)if(!c.lane && c.begin>frame){later=true;break;}
            close->setEnabled(later);
            gapAction(tr("Replace Gap with Slug"),SessionFile::GapSlug);
            gapAction(tr("Replace Gap with New Clip"),SessionFile::GapShot);
            menu.addSeparator();
        }
        if(lane>0)trackHeaderActions(menu,lane);
        else filmTrackActions(menu);
        QAction *add=nullptr,*record=nullptr;
        if(lane>0){
            const auto retail=soundTrackActions(menu,lane,frame);
            add=retail.first;record=retail.second;
            // x64 extras after the retail track items.
            menu.addSeparator();
            trackExtraActions(menu,lane);
            const auto &track=s.tracks[lane];
            menu.addAction(track.synched?tr("Unsync Track"):tr("Sync Track"),this,[this,lane]{toggleLaneSynch(lane,false);});
            menu.addAction(track.collapsed?tr("Expand Track"):tr("Collapse Track"),this,[this,lane]{toggleLaneCollapsed(lane,false);})
                ->setObjectName(track.collapsed?"ExpandTrack":"CollapseTrack");
        }
        if(lane>0 && s.tracks[lane].kind!=1){
            auto paste=menu.addAction(px<gut()?tr("Paste at Playhead"):tr("Paste Here at Frame %1").arg(frame));
            paste->setEnabled(canPasteAux(lane));
            auto choice=menu.exec(pos);if(!choice)return;
            menu.setParent(nullptr);
            if(choice==paste && clipboardAux)clipboardAux("paste",lane,frame);
            else if(choice==add && addTrackClip)addTrackClip(lane,head);
            else dispatchTrackAction(choice,s.tracks.value(lane).groupKey,lane);
            return;
        }
        auto paste=menu.addAction(px<gut()?tr("Paste at Playhead"):tr("Paste Here at Frame %1").arg(frame));
        paste->setEnabled(canPasteClip(lane));
        if(lane>0)menu.addAction(tr("Export Track to Final Cut Pro XML..."),this,[this,id=s.tracks.value(lane).id]{
            if(soundXML && !id.isEmpty())soundXML({id});
        });
        auto choice=menu.exec(pos);
        if(!choice)return;
        menu.setParent(nullptr);
        if(dispatchTrackAction(choice,s.tracks.value(lane).groupKey,lane))return;
        if(choice->property("cleanupSounds").toBool()){
            if(cleanupSounds)cleanupSounds(lane);
            return;
        }
        if(choice==paste)emit pasteClipHere(lane,frame);
        else if(choice==add)emit addSoundAt(lane,head);
        else if(choice==record)emit narrate(lane);
    }
    void zoomClip(int i){
        const auto &c=s.clips[i];emit seek(c.begin);
        span=qBound(1,c.end-c.begin,s.count);left=qBound(0,c.begin,s.count-span);update();
    }
    // PaintSoundWaveform_167b70: selected clips draw (250,250,250); others
    // use the clip colour, or the sound track colour (InitColors_171c20 map
    // +0x300, 0x307930), lightened 200%; a muted clip then darkens 200%.
    // CWaveFormCache::Rebuild_18dc50 scales to the file's own peak, so the
    // volume and fade envelope gate the drawn span but not its height.
    static QColor waveColor(const Clip &c,bool selected,bool muted){
        QColor color=selected?QColor(250,250,250):
            (c.tint.isValid() && c.tint.alpha()>0?c.tint:QColor(0x30,0x79,0x30)).lighter(200);
        return muted?color.darker(200):color;
    }
    void drawWave(QPainter &p,const Clip &c,const ClipState &a,const QRect &r,bool muted,bool selected=false){
        const auto i=waves.constFind(c.wave);if(i==waves.constEnd())return;
        const Pcm &wave=i.value();
        if(wave.peaks.isEmpty() || wave.maxPeak<=0)return;
        double rate=double(c.ref.scale)*c.ref.pitch*wave.rate;
        double speed=rate*c.ref.parentScale/s.fps;
        if(speed<=0 || !qIsFinite(speed))return;
        double first=clipEdgeFrame(c,a.start);
        double offset=std::nearbyint(a.offset*rate/10000.);
        int repeat=wave.loop(c.ref.looping);
        auto owner=soundOwner(c.ref);
        PreviewMix::Envelope level(c.ref,a);
        if(level.end<=level.begin)return;
        int mid=r.center().y(),amp=qMax(1,r.height()/2-1);
        const double step=double(span)/timeWidth();
        const double samplesPerFrame=PreviewMix::Rate/s.fps;
        const int waveLeft=owner?qMax(r.left()+1,x(clipEdgeFrame(*owner,owner->state.start))):r.left()+1;
        const int waveRight=owner?qMin(r.right(),x(clipEdgeFrame(*owner,owner->state.end()))):r.right();
        p.setPen(waveColor(c,selected,muted));
        const double scale=1./wave.maxPeak;
        for(int px=qMax(gut(),waveLeft);px<qMin(timeRight(),waveRight);++px){
            auto sample=qRound64((left+(px+.5-gut())*step)*samplesPerFrame);
            if(sample<level.begin || sample>=level.end)continue;
            double t=offset+(left+(px-gut())*step-first)*speed;
            int peak=wave.peak(t,speed*step,repeat);
            int dy=qRound(amp*qMin(1.,peak*scale));p.drawLine(px,mid-dy,px,mid+dy);
        }
    }
    // Retail row geometry (pixel-measured): the "Picture" group row is
    // chevron and name only; the film row is a full-width sprocket strip
    // with the map name and the shot clips; track rows are a 21 px header
    // band (chevron, lock, mute checkbox, name, item count) over a 32 px
    // clip band.
    bool offFrameShot(int i)const{
        const auto &c=s.clips[i];
        if(!showOffFrameWarning || c.lane)return false;
        const auto state=preview.value(i,c.state);
        int frame;
        return offFrameTicks(c,state.start,frame) || offFrameTicks(c,state.end(),frame);
    }
    void drawPictureHeader(QPainter &p){
        p.fillRect(gut(),picTop(),width()-gut(),20,QColor(40,40,45));
        if(!insideClip())drawRowIcon(p,pictureMinimized?"arrow_right":"arrow_down",gut()+5,picTop()+8);
        else p.drawPixmap(gut()+4,picTop()+2,16,16,QPixmap("tools:images/sfm/icon_timeline_up.png"));
        p.setPen(QColor(222,222,222));
        const int scoped=insideClip()?clipIndexOf(clipParent()):-1;
        const auto title=scoped>=0?tr("%1  /  %2").arg(pictureLabel(),s.clips.at(scoped).name):pictureLabel();
        int room=qMax(0,width()-gut()-40-clipScroll->width());
        if(scoped>=0)if(auto track=currentMarks()){
            const auto &shot=s.clips.at(scoped);
            bool outside=s.frame<shot.begin || s.frame>=shot.end;
            auto clock=outside?tr("Outside shot"):tr("Source  %1").arg(
                TimeDisplay::format(track->tick(s.frame),s.fps,rulerMode(true),true));
            int needed=p.fontMetrics().horizontalAdvance(clock);
            if(room>needed+50){
                p.save();p.setPen(outside?QColor(235,184,104):QColor(166,209,244));
                p.drawText(gut()+34,picTop(),room,20,Qt::AlignVCenter|Qt::AlignRight,clock);
                p.restore();room-=needed+12;
            }
        }
        p.drawText(gut()+34,picTop(),room,20,Qt::AlignVCenter|Qt::AlignLeft,
            p.fontMetrics().elidedText(title,Qt::ElideRight,room));
        // CQTimelineFilmView::paintEvent: double lines 4 and 6 px outside the
        // current shot mark the Roll Parent handles; they follow a drag.
        if(scoped>=0){
            const auto &shot=s.clips.at(scoped);
            const auto a=parentEdge && dragClip==scoped?preview.value(scoped,shot.state):shot.state;
            const int x0=x(clipEdgeFrame(shot,a.start)),x1=x(clipEdgeFrame(shot,a.end()));
            const QColor line=parentEdge && dragClip==scoped?QColor(255,207,77):QColor(81,86,147);
            for(int px:{x0-6,x0-4,x1+4,x1+6})if(px>=gut()+22 && px<timeRight())
                p.fillRect(px,picTop()+3,1,14,line);
        }
    }
    // The film row is shown only at movie level, so the current clip
    // (CQTimelineEditor Slot50) is the active movie. Cache its name.
    QString movieNameCache;
    const void *movieNameFilm=nullptr,*movieNameDoc=nullptr;
    int movieNameRevision=-1,movieNameClips=-1,movieNameFields=-1;
    QString activeMovieName(){
        if(!s.film || !s.trackHost.filmId)return s.map;
        if(movieNameFilm!=s.trackHost.filmId || movieNameDoc!=s.film || movieNameRevision!=s.revision ||
           movieNameClips!=s.clipRevision || movieNameFields!=fieldRevision){
            movieNameFilm=s.trackHost.filmId;movieNameDoc=s.film;movieNameRevision=s.revision;
            movieNameClips=s.clipRevision;movieNameFields=fieldRevision;
            FieldKey key{QByteArray::fromHex(clipGuid(s.trackHost.filmId).toLatin1()),"name"};
            FieldChange v;v.type=5;
            movieNameCache=fieldRead(-1,key,v)?QString::fromUtf8(v.value):s.map;
        }
        return movieNameCache;
    }
    void drawLanes(QPainter &p){
        if(!insideClip() && pictureHeaderHeight())drawPictureHeader(p);
        if(showPictureRow() && filmTopY()+filmRowH()>clipTop()){
            const int top=filmTopY();
            const int strip=gut();
            bool invalid=false;
            for(int i=0;showOffFrameWarning && i<s.clips.size();++i)if(offFrameShot(i)){invalid=true;break;}
            // CQTimelineFilmView::paintEvent 0x17b1b0: track colour across the
            // row, then a rounded band, sprocket holes and the current clip's
            // name over the clip's extent only.
            const QColor trackColor(46,46,54);
            p.fillRect(strip,top,qMax(0,timeRight()-strip),filmRowH(),trackColor);
            int first=-1,last=-1;
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane){
                if(first<0)first=i;
                last=i;
            }
            if(first>=0){
                const auto &firstClip=s.clips[first],&lastClip=s.clips[last];
                const int e0=x(clipEdgeFrame(firstClip,firstClip.state.start));
                const int e1=x(clipEdgeFrame(lastClip,lastClip.state.end()));
                if(e0!=e1){
                    p.save();
                    p.setPen(Qt::NoPen);p.setBrush(invalid?QColor(88,10,15):QColor(62,62,107));
                    const int bandLeft=qMax(e0-10,strip-20),bandRight=qMin(e1+10,timeRight()+20);
                    if(bandRight>bandLeft)p.drawRoundedRect(QRectF(bandLeft,top,bandRight-bandLeft,filmRowH()-1),8,8);
                    p.restore();
                    int hx=e0;
                    if(hx<strip-12)hx+=(strip-12-hx)/12*12;
                    for(const int end=qMin(e1,timeRight());hx<end;hx+=12){
                        p.fillRect(hx,top+4,4,4,trackColor);
                        p.fillRect(hx,top+filmRowH()-9,4,4,trackColor);
                    }
                    const QString name=activeMovieName();
                    if(!name.isEmpty() && e1>e0){
                        p.setPen(invalid?trackColor:QColor(81,79,122));
                        p.drawText(e0+5,top+10+p.fontMetrics().ascent(),
                            p.fontMetrics().elidedText(name,Qt::ElideRight,e1-e0));
                    }
                }
                const int et=top+36,eh=qMax(1,filmRowH()-70);
                if(e0-6>strip){
                    p.fillRect(e0-6,et,1,eh,QColor(81,86,147));
                    p.fillRect(e0-4,et,1,eh,QColor(81,86,147));
                }
                if(e1+6<width()){
                    p.fillRect(e1+4,et,1,eh,QColor(81,86,147));
                    p.fillRect(e1+6,et,1,eh,QColor(81,86,147));
                }
            }
        }
        // CQTimelineTrackView::Slot66 0x18ba50: m_n28/m_n2c are the current
        // clip's (Slot50) start and end pixels, clamped to the view. At movie
        // level that is the active movie (its film shots' extent); inside a
        // shot it is that shot.
        int band0=gut(),band1=gut();
        {
            int first=-1,last=-1;
            if(insideClip())first=last=clipIndexOf(clipParent());
            else for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane){if(first<0)first=i;last=i;}
            if(first>=0 && last<s.clips.size()){
                const auto &a=s.clips[first],&b=s.clips[last];
                band0=qBound(gut(),x(clipEdgeFrame(a,a.state.start)),width());
                band1=qBound(gut(),x(clipEdgeFrame(b,b.state.end())),width());
            }
        }
        for(const auto &r:laneRows()){
            if(r.top+r.h<=clipTop())continue;
            if(r.top>=clipBottom())break;
            if(r.lane<0){
                int lanes=0,muted=0;
                for(int lane=1;lane<=s.lanes;++lane)if(s.tracks.value(lane).groupKey==r.group){
                    ++lanes;
                    if(isLaneMuted(lane))++muted;
                }
                const bool off=lanes>0 && lanes==muted;
                p.fillRect(gut(),r.top,width()-gut(),r.h,QColor(40,40,45));
                drawRowIcon(p,groupMinimized.contains(r.group)?"arrow_right":"arrow_down",gut()+5,r.top+8);
                if(lanes)drawRowIcon(p,off?"checkbox_mini_unchecked":"checkbox_mini_checked",gut()+13,r.top);
                p.setPen(QColor(222,222,222));
                p.drawText(gut()+37,r.top,width()-gut()-81,r.h,Qt::AlignVCenter|Qt::AlignLeft,
                    fontMetrics().elidedText(previewGroupNames.value(r.group,insideClip()?groupInfo(r.group).name:groupInfo(r.group).title),Qt::ElideRight,qMax(20,width()-gut()-81)));
            }else{
                const auto &track=s.tracks.value(r.lane);
                // InitColors 0x171c20 (0x2f8 track, 0x2fc current-clip) and
                // CQTimelineTrackView::paintEvent: the whole row in the track
                // colour, the current clip's span in the lighter colour with
                // its top 21 px darker(120).
                const QColor rowColor=track.kind==0?QColor(0x30,0x2f,0x26):track.kind==2?QColor(0x33,0x2d,0x29):QColor(0x2a,0x2e,0x2a);
                const QColor clipColor=track.kind==0?QColor(0x3c,0x3a,0x30):track.kind==2?QColor(0x42,0x36,0x30):QColor(0x34,0x3e,0x34);
                const int rowH=track.collapsed?qMin(r.h,21):r.h;
                p.fillRect(gut(),r.top,width()-gut(),rowH,rowColor);
                if(band1>band0){
                    p.fillRect(band0,r.top,band1-band0,rowH,clipColor);
                    p.fillRect(band0,r.top,band1-band0,qMin(rowH,21),clipColor.darker(120));
                }
                drawRowIcon(p,track.collapsed?"arrow_right":"arrow_down",gut()+32,r.top+9);
                drawRowIcon(p,track.synched?"lock_locked":"lock_unlocked",gut()+43,r.top);
                drawRowIcon(p,isLaneMuted(r.lane)?"checkbox_mini_unchecked":"checkbox_mini_checked",gut()+60,r.top+1);
                const bool solo=s.soloFor(track.kind)==track.id;
                auto label=insideClip() && !track.rawName.isEmpty()?track.rawName:track.name;
                QString title=solo?tr("[SOLO] %1").arg(label):label;
                if(track.kind!=1)title=(track.kind==2?tr("FX  "):tr("CH  "))+title;
                if(track.kind==1 && track.binding.trackGain!=1.f)title+=tr("  (%1%)").arg(track.binding.trackGain*100.,0,'g',5);
                p.setPen(solo?QColor(255,207,77):track.collapsed?QColor(110,110,110):QColor(222,222,222));
                p.drawText(gut()+84,r.top,width()-gut()-134,21,Qt::AlignVCenter|Qt::AlignLeft,
                    fontMetrics().elidedText(title,Qt::ElideRight,qMax(20,width()-gut()-134)));
                int items=laneClipCount(r.lane);
                p.setPen(QColor(154,167,178));
                p.drawText(width()-260,r.top,200,21,Qt::AlignVCenter|Qt::AlignRight,
                    QString("[%1 %2]").arg(items).arg(items==1?"item":"items"));
            }
        }
    }
    void drawClipFill(QPainter &p,const QRect &r,const Clip &c,QColor fallback,bool muted,bool previewed,bool invalid=false){
        QColor color=invalid?QColor(158,10,15):c.tint.isValid() && c.tint.alpha()>0?c.tint:fallback;
        if(muted){
            const int alpha=color.alpha();
            color.setHslF(color.hslHueF(),color.hslSaturationF()*.5,color.lightnessF()*.5,1);
            color.setAlpha(alpha/2);
            p.fillRect(r.adjusted(1,1,-1,-1),color);
            return;
        }
        QLinearGradient gradient(0,r.top(),0,r.bottom());
        gradient.setColorAt(0,color.lighter(113));
        gradient.setColorAt(.3,color.lighter(105));
        gradient.setColorAt(.5,color.darker(101));
        gradient.setColorAt(1,color.darker(115));
        p.fillRect(r,gradient);
        if(previewed){
            color.setAlpha(qMin(110,color.alpha()));
            p.fillRect(r,color.lighter(120));
        }
    }
    void drawClipText(QPainter &p,const QRect &r,const Clip &c,const ClipState &a,const QString &name,
                      float scale,bool selected,bool muted,bool waveform,int noteInset=0){
        const auto metrics=p.fontMetrics();
        const int lineHeight=metrics.ascent()+metrics.descent()+1;
        const int textLeft=qMax(r.left(),clipViewport().left());
        const int textWidth=qMin(r.right(),clipViewport().right())-textLeft-6;
        if(textWidth<=0 || r.height()-1<=lineHeight)return;
        const int textX=textLeft+3;
        if(selected)p.fillRect(r.left(),r.top(),r.width(),metrics.ascent()+4,
                               QColor(238,201,75,muted?120:255));
        p.setPen(selected?QColor(0,0,0,200):QColor(239,239,239));
        p.drawText(textX,r.top()+metrics.ascent()+1,metrics.elidedText(name,Qt::ElideRight,textWidth));
        if(waveform || r.height()-1<=lineHeight*2)return;
        // PaintText 0x167270 formats offset and duration with the session
        // time format (View > Time Display, Ctrl+T).
        const QString timing=clipInfoLine(c,a,scale);
        QColor info=scale<1?QColor(133,190,249):scale>1?QColor(255,180,117):QColor(239,239,239);
        info.setAlpha(muted?70:190);
        p.setPen(info);
        p.drawText(textX,r.bottom()-3,metrics.elidedText(timing,Qt::ElideRight,textWidth));
        // A shot with no clip text of its own names its level there instead.
        const QString middle=!c.note.isEmpty() || c.lane?c.note:
            metrics.elidedText(c.level.isEmpty()?s.map:c.level,Qt::ElideMiddle,qMax(0,textWidth-noteInset));
        // Default-height clips fit one line between the name and the timing.
        if(r.height()-1>lineHeight*5/2 && !middle.isEmpty() && textWidth>noteInset){
            p.setPen(QColor(239,239,239,muted?70:140));
            p.drawText(QRect(textX+noteInset,r.top()+lineHeight+2,textWidth-noteInset,
                             qMax(1,r.height()/lineHeight-2)*lineHeight),Qt::AlignLeft,middle);
        }
    }
#include "clip_hatch.inl"
    void drawClips(QPainter &p){
        QMap<int,int> visibleTops;
        if(showPictureRow() && filmTopY()+filmRowH()>clipTop())visibleTops.insert(0,filmTopY());
        for(const auto &row:laneRows())if(row.lane>0 && row.h>collapsedLaneH() &&
                row.top+row.h>clipTop() && row.top<clipBottom())visibleTops.insert(row.lane,row.top);
        drawDragHatch(p,visibleTops);
        drawAuxClips(p,visibleTops);
        for(int i=0;i<s.clips.size();++i){
            const Clip &c=s.clips[i];auto a=preview.value(i,c.state);
            const double begin=clipEdgeFrame(c,a.start),end=clipEdgeFrame(c,a.end());
            auto top=visibleTops.constFind(c.lane);
            if(end<=left || begin>left+span || top==visibleTops.constEnd())continue;
            bool muted=a.muted || a.trackMuted || s.inheritedMute(c) || s.excludedBySolo(c);
            if(auto owner=soundOwner(c.ref))
                muted=muted || owner->state.muted || owner->state.trackMuted ||
                    begin>=clipEdgeFrame(*owner,owner->state.end()) || end<=clipEdgeFrame(*owner,owner->state.start);
            const int currentTick=c.filmTime(s.frame);
            bool current=a.start<=currentTick && currentTick<a.end();
            const QRect r=clipRect(c,top.value(),begin,end);
            if(r.width()<2)continue;
            p.save();p.setClipRect(r,Qt::IntersectClip);
            bool selected=hasClip(c.id);
            const QColor fallback=c.lane?QColor(53,136,53):current?QColor(86,110,190):QColor(51,51,131);
            drawClipFill(p,r,c,fallback,muted,preview.contains(i),offFrameShot(i));
            const bool waveform=c.lane && r.height()>=12 && (c.showWave || (selected && showWaveOnSelect));
            if(waveform){
                int height=qMax(8,r.height()-17);
                drawWave(p,c,a,QRect(r.left()+1,r.bottom()-height-1,qMax(1,r.width()-2),height),muted,selected);
            }
            if(selected){
                p.setPen(QColor(255,194,81));
                p.drawRect(r.adjusted(0,0,-1,-1));
                p.drawRect(r.adjusted(1,1,-2,-2));
            }else if(preview.contains(i)){
                p.setPen(QColor(244,233,173));p.drawRect(r.adjusted(0,0,-1,-1));
            }else{
                p.setPen(QColor(120,120,120));p.drawRect(r.adjusted(0,0,-1,-1));
                p.fillRect(r.left(),r.top(),r.width(),1,QColor(182,182,182));
            }
            const bool thumbnail=selected && !c.lane && r.width()>14 && r.height()>=14;
            if(thumbnail){
                QRect thumb(r.left()+3,r.top()+p.fontMetrics().height()+3,32,23);
                p.fillRect(thumb,QColor(44,42,55));
                if(filmPreview){
                    auto pix=filmPreview(c.id);
                    if(!pix.isNull()){
                        auto size=pix.size().scaled(thumb.size(),Qt::KeepAspectRatio);
                        QRect dest(QPoint(),size);dest.moveCenter(thumb.center());
                        p.drawPixmap(dest,pix);
                    }
                }
                p.setPen(QColor(200,198,196));p.drawRect(thumb);
            }
            drawClipText(p,r,c,a,c.name,i==dragClip && trimScale>0?trimScale:c.ref.scale,
                         selected,muted,waveform,thumbnail?36:0);
            p.restore();
        }
    }
    void drawClipDrag(QPainter &p){
        const auto *moving=auxDrag?draggedAux():nullptr;
        if(trackDrag && (moving || (dragClip>=0 && dragClip<s.clips.size()))){
            QString tip=moving?tr("Drop on a track of the same type"):tr("Drop on a compatible sound track");
            if(dropLane>0){
                tip=(moving?tr("Move clip to %1"):tr("Move sounds to %1")).arg(s.tracks.value(dropLane).name);
                p.save();p.setClipRect(clipViewport());
                for(const auto &row:laneRows())if(row.lane==dropLane){
                    p.fillRect(gut(),row.top,timeWidth(),row.h,QColor(81,202,156,45));
                    const auto &items=moving?s.tracks.constFind(auxLane)->elements:s.clips;
                    for(const auto &clip:items)if(clip.lane==(moving?auxLane:s.clips[dragClip].lane) && hasClip(clip.id)){
                        int a=x(clipEdgeFrame(clip,clip.state.start)),b=x(clipEdgeFrame(clip,clip.state.end()));
                        QRect ghost(a,row.top+2,qMax(2,b-a),qMax(1,row.h-4));
                        p.fillRect(ghost,QColor(65,145,99,190));p.setPen(QColor(229,248,206));p.drawRect(ghost);
                        p.drawText(ghost.adjusted(4,0,-4,0),Qt::AlignVCenter|Qt::AlignLeft,clip.name);
                    }
                }
                p.restore();
            }
            p.fillRect(gut(),0,timeWidth(),26,QColor(50,50,50));p.setPen(Qt::white);
            p.drawText(gut()+6,18,tip);return;
        }
        const Clip *aux=auxDrag && auxMoved?draggedAux():nullptr;
        if(aux || (dragClip>=0 && dragClip<s.clips.size() && (preview.contains(dragClip) || !clipSnapText.isEmpty()))){
            const auto &c=aux?*aux:s.clips[dragClip];
            const auto a=aux?auxPreview:preview.value(dragClip,c.state);
            QString label=aux?auxLabel():reorder?tr("Reorder shot"):edgeStatusText();
            if(!clipSnapText.isEmpty()){
                // SoftSnapRec::GetDescription 0x197850 brackets its own text.
                label+=QStringLiteral("   ")+clipSnapText;
                if(showSnapMarker){
                    int px=x(clipSnapTick*s.fps/10000.);
                    p.save();p.setClipRect(clipViewport());p.setPen(QColor(255,207,77));
                    p.drawLine(px,clipTop(),px,clipBottom());p.restore();
                }
            }
            label+=tr("    Start %1    End %2    Offset %3 s")
                .arg(MarkTrack::formatFrame(clipEdgeFrame(c,a.start)),MarkTrack::formatFrame(clipEdgeFrame(c,a.end())))
                .arg(a.offset/10000.,0,'f',4);
            // A plain move (hit 0) has no retail name: start with the times.
            label=label.trimmed();
            p.fillRect(gut(),0,width()-gut(),26,QColor(50,50,50));p.setPen(Qt::white);
            p.drawText(gut()+6,18,p.fontMetrics().elidedText(label,Qt::ElideRight,qMax(1,timeRight()-gut()-8)));
            // CQUpperTimestripWidget::DrawMarks_19d420 (Show Snap Marker): a
            // 3 px tick per snap candidate, yellow on a frame, red off it.
            if(showSnapMarker && (aux || !reorder) && s.fps>0){
                p.save();p.setClipRect(gut(),0,qMax(0,timeRight()-gut()),28);
                for(qint64 tick:clipSnapCandidates){
                    const int px=x(tick*s.fps/10000.);
                    const bool onFrame=tick==qRound64(qRound64(tick*s.fps/10000.)*10000./s.fps);
                    p.setPen(onFrame?QColor(255,255,0):QColor(255,0,0));
                    p.drawLine(px,23,px,25);
                }
                p.restore();
            }
        }
    }
