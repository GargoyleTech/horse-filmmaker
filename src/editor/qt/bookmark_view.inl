    QPixmap flagIcon,selectedIcon;
    QSet<QByteArray> selectedMark;
    QByteArray markAnchor,markFocus;
    int dragMark=-1,markPressX=0;
    qint64 markDelta=0;
    bool markMoved=false,markToggle=false,markCollapse=false;
    void selectMark(const QByteArray &id){
        selectedMark={id};markAnchor=markFocus=id;
    }
    // CQBookmarkManager::OnMousePress_b1b00. Defer removal and collapse
    // until release so a drag can still move the entire selected group.
    void pressMark(int index,QMouseEvent *e){
        auto t=currentMarks();if(!t || index<0 || index>=t->marks().size())return;
        const auto &m=t->marks()[index];
        // Retail: Alt keeps plain-click behaviour; Ctrl+Shift changes nothing.
        const auto mods=e->modifiers();
        const bool shift=mods.testFlag(Qt::ShiftModifier),ctrl=mods.testFlag(Qt::ControlModifier),
                   alt=mods.testFlag(Qt::AltModifier);
        bool extend=shift && !ctrl && !alt;
        bool toggle=!shift && ctrl && !alt;
        bool plain=(!shift && !ctrl) || alt;
        bool selected=selectedMark.contains(m.id);
        bool right=e->button()==Qt::RightButton;
        markToggle=toggle && selected;
        markCollapse=plain && selected;
        if(right || toggle)selectedMark.insert(m.id);
        else if(extend){
            int anchor=m.tick;
            if(!selectedMark.isEmpty())for(const auto &v:t->marks())if(v.id==markAnchor){anchor=v.tick;break;}
            selectedMark.clear();
            for(const auto &v:t->marks())
                if(v.tick>=qMin(anchor,m.tick) && v.tick<=qMax(anchor,m.tick))selectedMark.insert(v.id);
        }else if(plain && !selected)selectedMark={m.id};
        if(!extend || markAnchor.isEmpty() || !selectedMark.contains(markAnchor))markAnchor=m.id;
        markFocus=m.id;
        if(!right){
            dragMark=index;markPressX=e->x();markDelta=0;markMoved=false;
        }
        update();
    }
    qint64 markMovieTime(int px)const{
        return qBound(motionTick(mode?first:0),snapMotionTime(motionPixelTime(px)),motionTick(mode?last:s.count-1));
    }
    void previewMark(int px){
        auto t=currentMarks();
        if(!t || dragMark<0 || dragMark>=t->marks().size() || t->marks()[dragMark].id!=markFocus){
            dragMark=-1;update();return;
        }
        const auto &m=t->marks()[dragMark];
        // CMoveBookmarksOperation::OnMouseMove_c7 uses the press offset and
        // translates all marks by one common delta in the active clip clock.
        if(px==markPressX){markDelta=0;update();return;}
        markMoved=true;
        qint64 origin=t->host.convert(t->host,m.tick,true);
        qint64 target=snapMotionTime(origin+motionPixelTime(px)-motionPixelTime(markPressX));
        target=qBound(motionTick(mode?first:0),target,motionTick(mode?last:s.count-1));
        if(target<=-INT_MAX || target>=INT_MAX)return;
        qint64 delta=target==origin?0:qint64(t->host.convert(t->host,int(target),false))-m.tick;
        for(const auto &v:t->marks())if(selectedMark.contains(v.id)){
            qint64 tick=v.tick+delta;
            if(tick<=-INT_MAX || tick+v.length>=INT_MAX)return;
        }
        markDelta=delta;update();
    }
    void finishMark(int px){
        previewMark(px);
        if(dragMark<0)return;
        auto t=currentMarks();auto m=t->marks()[dragMark];dragMark=-1;
        if(markDelta){
            auto next=t->list;auto &entries=next.ensure();
            for(auto &v:entries)if(selectedMark.contains(v.id))v.tick=int(v.tick+markDelta);
            std::stable_sort(entries.begin(),entries.end(),[](const Mark &a,const Mark &b){return a.tick<b.tick;});
            m.tick=int(m.tick+markDelta);
            editMarks(t,next,tr("Move Bookmarks"));
        }else if(!markMoved){
            if(markToggle)selectedMark.remove(m.id);
            else if(markCollapse)selectMark(m.id);
        }
        if(selectedMark.contains(m.id))emit seek(qBound(mode?first:0,t->frame(m.tick),mode?last:s.count-1));
        update();
    }
    bool markVisible(const MarkTrack &track,int tick)const{
        if(!mode)return true;
        const int movie=track.host.convert(track.host,tick,true);
        return movie>=motionTick(first) && movie<motionTick(last+1);
    }
    int markHit(QPoint pos)const{
        const bool motion=mode!=0;
        auto track=currentMarks();
        if(!track || pos.y()<(motion?1:9) || pos.y()>(motion?motionBookmarkHeight-1:27) ||
           pos.x()<rulerLeft(pos.y()))return -1;
        int nearest=qBound(1,gOptions.bookmarkRadius,24)+1,index=-1;
        for(int i=0;i<track->marks().size();++i){
            int tick=track->marks()[i].tick;if(!markVisible(*track,tick))continue;
            double f=track->exactFrame(tick);
            int d=qAbs(x(f)-pos.x());if(d<nearest){nearest=d;index=i;}
        }
        return index;
    }
    void drawMarks(QPainter &p)const{
        p.save();
        const bool motion=mode!=0;
        // Graph strips run on over the outliner column; its canvas band
        // (outliner and value axis) stays clear of the range shading.
        const int markLeft=rulerLeft(0);
        const int rowTop=motion?4:11;
        QRegion markClip(markLeft,0,width()-markLeft,height());
        if(gut()>markLeft)markClip-=QRegion(markLeft,graphTop(),gut()-markLeft,qMax(0,graphBottom()-graphTop()));
        p.setClipRegion(markClip);
        if(s.playIn>0 || s.playEnd<s.count){
            int a=x(s.playIn),b=x(s.playEnd);
            p.fillRect(markLeft,0,qMax(0,a-markLeft),height(),QColor(0,0,0,70));
            p.fillRect(b,0,qMax(0,width()-b),height(),QColor(0,0,0,70));
            p.fillRect(a,0,qMax(1,b-a),3,QColor(142,202,117));
            p.setPen(QColor(152,221,132));p.drawLine(a,0,a,height());p.drawLine(b,0,b,height());
        }
        if(auto t=currentMarks()){
            const auto &shown=timeDrag.active && timeDrag.marks.active>=0?
                timeDrag.marks.sets.at(timeDrag.marks.active).marks:t->marks();
            if(motion)p.setClipRect(0,1,width(),motionBookmarkHeight-1,Qt::IntersectClip);
            for(int i=0;i<shown.size();++i){
                auto &m=shown.at(i);
                bool selected=selectedMark.contains(m.id);
                int tick=dragMark>=0 && selected?int(m.tick+markDelta):m.tick;
                double f=t->exactFrame(tick);
                if(!markVisible(*t,tick))continue;
                int pos=x(f);
                if(m.length>0){
                    int end=x(t->exactFrame(tick+m.length));
                    p.fillRect(pos,motion?7:16,qMax(1,end-pos),motion?5:10,QColor(231,179,68,135));
                }
                if(pos<markLeft-4 || pos>width()+4)continue;
                p.drawPixmap(pos-3,rowTop,selected?selectedIcon:flagIcon);
                if(!motion && ((m.id==markFocus && selected) || qRound(f)==s.frame)){
                    QString caption=m.note;
                    if(!m.name.isEmpty() && m.name!="bookmark")
                        caption=m.name+(caption.isEmpty()?QString():QStringLiteral("   ")+caption);
                    if(caption.isEmpty())continue;
                    int w=qMin(230,p.fontMetrics().horizontalAdvance(caption)+12);
                    int at=qMax(markLeft,qMin(pos+5,width()-w));
                    p.fillRect(at,30,w,19,QColor(28,28,28,235));p.setPen(QColor(253,214,126));
                    p.drawText(at+5,30,w-8,19,Qt::AlignVCenter|Qt::AlignLeft,p.fontMetrics().elidedText(caption,Qt::ElideRight,w-8));
                }
            }
            if(dragMark>=0 && markMoved && dragMark<t->marks().size()){
                const auto &m=t->marks()[dragMark];
                const int tick=int(m.tick+markDelta);
                QString label=tr("Frame %1").arg(t->frameText(tick));
                if(selectedMark.size()>1)label+=tr("   (%1 bookmarks)").arg(selectedMark.size());
                int w=p.fontMetrics().horizontalAdvance(label)+12;
                int anchor=qMax(markLeft,qMin(x(t->exactFrame(tick))+6,width()-w));
                p.setPen(QColor(255,218,126));
                p.fillRect(anchor,0,w,rowTop+11,QColor(24,24,24,230));
                p.drawText(anchor+6,0,w-12,rowTop+11,Qt::AlignVCenter|Qt::AlignLeft,label);
            }
        }
        p.restore();
    }
public:
    bool markSelected(const QByteArray &id)const{return selectedMark.contains(id);}
    // Preview the anchor in the native movie renderer, never by seeking the
    // document. In the Clip Editor the movie track survives shot changes.
    int bookmarkRenderFrame()const{
        if(dragMark<0 || !markMoved)return -1;
        auto track=currentMarks();
        if(!track || dragMark>=track->marks().size())return -1;
        const auto &anchor=track->marks()[dragMark];
        if(anchor.id!=markFocus || !selectedMark.contains(anchor.id))return -1;
        qint64 tick=anchor.tick+markDelta;
        if(tick<=-INT_MAX || tick>=INT_MAX)return -1;
        return qBound(mode?first:0,track->frame(int(tick)),mode?last:s.count-1);
    }
    MarkTrack *currentMarks()const{
        auto it=markTracks.find(mode?s.uid(s.shotId):(insideClip()?clipParent():movieMarks));
        return it==markTracks.end()?nullptr:&it.value();
    }
    void editMarks(MarkTrack *t,const MarkList &next,const QString &title){
        if(!t || t->list==next)return;
        history->push(new MarkEdit(t,next,title));update();
    }
    int selectedIndex()const{
        if(auto t=currentMarks()){
            int found=-1;
            for(int i=0;i<t->marks().size();++i){
                const auto &id=t->marks()[i].id;
                if(!selectedMark.contains(id))continue;
                if(id==markFocus)return i;
                found=i;
            }
            return found;
        }
        return -1;
    }
    void goMark(int index){
        auto t=currentMarks();if(!t || index<0 || index>=t->marks().size())return;
        auto &m=t->marks()[index];selectMark(m.id);
        emit seek(qBound(mode?first:0,t->frame(m.tick),mode?last:s.count-1));update();
    }
    void jumpMark(int direction){
        auto t=currentMarks();if(!t)return;
        int candidate=-1;
        qint64 head=motionTick(s.frame),dist=std::numeric_limits<qint64>::max();
        int selected=selectedIndex();
        if(selected>=0 && t->frame(t->marks()[selected].tick)==s.frame)
            head=t->host.convert(t->host,t->marks()[selected].tick,true);
        for(int i=0;i<t->marks().size();++i){
            const int tick=t->marks()[i].tick;
            if(!markVisible(*t,tick))continue;
            qint64 time=t->host.convert(t->host,tick,true);
            if(time<0 || time>=motionTick(s.count))continue;
            qint64 d=direction*(time-head);
            if(d>0 && d<dist){dist=d;candidate=i;}
        }
        goMark(candidate);
    }
    void jumpMotionBookmark(bool next){
        if(mode!=1 || timeDrag.active)return;
        const auto track=currentMarks();
        if(!track || track->marks().isEmpty())return;
        const auto &host=track->host;
        QVector<int> times;
        for(const auto &mark:track->marks()){
            int tick=host.convert(host,mark.tick,true);
            if(tick>-INT_MAX && tick<INT_MAX)times.append(tick);
        }
        if(times.isEmpty())return;
        std::sort(times.begin(),times.end());
        times.erase(std::unique(times.begin(),times.end()),times.end());

        auto range=motionDefaults.selection;
        const bool falloff=range.ticks[0]!=range.ticks[1] || range.ticks[2]!=range.ticks[3];
        const bool infinite=motionInfinite(range.ticks[1]) || motionInfinite(range.ticks[2]);
        const bool hold=!falloff || (!infinite && times.size()>2 && range.ticks[1]!=range.ticks[2]);
        qint64 head=motionTick(s.frame);
        int edges[4]={-INT_MAX,-INT_MAX,INT_MAX,INT_MAX};
        if(times.size()==1){
            if(falloff)return;
            head=times.first();
            int side=next?0:2;
            edges[side]=edges[side+1]=times.first();
        }else{
            // FindAdjacentBookmark (0x17f390) keeps a bookmark exactly at
            // the head for flat or plateau selections. A peaked selection
            // advances strictly in the requested direction.
            const auto first=times.constBegin(),end=times.constEnd();
            const auto at=std::lower_bound(first,end,head);
            const bool exact=at!=end && *at==head;
            auto anchor=at;
            if(!hold || !exact){
                if(next && exact)++anchor;
                if(!next && anchor!=first)--anchor;
                if(anchor==end)--anchor;
            }
            const int index=int(anchor-first);
            if(next){
                edges[1]=*anchor;
                if(index+1<times.size()){
                    if(!falloff)edges[2]=edges[3]=times[index+1];
                    else if(!hold){edges[2]=edges[1];edges[3]=times[index+1];}
                    else if(index+2<times.size()){edges[2]=times[index+1];edges[3]=times[index+2];}
                }
                if(!falloff)edges[0]=edges[1];
                else if(index>0)edges[0]=times[index-1];
                else edges[1]=-INT_MAX;
            }else{
                edges[2]=*anchor;
                if(index>0){
                    const int prior=times[index-1];
                    if(!falloff)edges[0]=edges[1]=prior;
                    else if(!hold){edges[0]=prior;edges[1]=edges[2];}
                    // Retail sets both left edges to the immediately
                    // preceding mark when a second predecessor exists.
                    else if(index>1)edges[0]=edges[1]=prior;
                }
                if(!falloff)edges[3]=edges[2];
                else if(index+1<times.size())edges[3]=times[index+1];
                // x64 represents infinite edges as a pair. Bound retail's
                // open-ended right falloff to the final frame of the shot.
                else edges[3]=int(qBound(qint64(edges[2]),motionTick(last),qint64(INT_MAX-1)));
            }
            if(!motionInfinite(edges[1]) && !motionInfinite(edges[2]))head=(qint64(edges[1])+edges[2])/2;
            else if(!motionInfinite(edges[1]))head=edges[1];
            else if(!motionInfinite(edges[2]))head=edges[2];
        }
        int frame=int(qBound(qint64(0),qRound64(head*s.fps/10000.),qint64(s.count-1)));
        for(int i=0;i<4;++i){
            qint64 tick=edges[i];
            if(!motionInfinite(edges[i]) && range.relative)tick-=motionTick(frame);
            if(!motionInfinite(edges[i]) && (tick<=-INT_MAX || tick>=INT_MAX))return;
            range.ticks[i]=int(tick);
        }
        commitTimeSelection(range,next?tr("Jump Time Selection To Next Bookmark"):
                                      tr("Jump Time Selection To Previous Bookmark"),frame);
    }
    // CClipEditorTimelinePage::OnCopyBookmarks / OnPasteBookmarks.
    // Preserve movie time across tracks, including a shot's offset and scale.
    // PasteBookmarks_b2dc0: with no bookmark items on the clipboard, add a
    // bookmark at every key time of the copied "Curve" items. The Qt curve
    // clipboard pastes relative to the head, so the key times land there
    // too, keeping the spacing between curves. Sampled values are not keys.
    QVector<double> curveBookmarkFrames(int *curves=nullptr)const{
        QVector<double> frames;
        if(curves)*curves=0;
        if(graphClipboard.sampled || !(s.fps>0))return frames;
        const double origin=graphClipboard.range[0];
        for(const auto &b:graphClipboard.blocks){
            if(!(b.fps>0))continue;
            bool any=false;
            for(const auto &e:b.data){
                if(e.generated)continue;
                const double frame=s.frame+(e.frame-origin)*s.fps/b.fps;
                if(!qIsFinite(frame) || qAbs(frame*10000./s.fps)>=INT_MAX)continue;
                frames.append(frame);any=true;
            }
            if(any && curves)++*curves;
        }
        return frames;
    }
    int curveBookmarkCount()const{int n=0;curveBookmarkFrames(&n);return n;}
    bool bookmarkClipboard(int op,bool execute=true){
        if(dragMark>=0 || op<0 || op>2)return false;
        auto t=currentMarks();
        if(!t)return false;
        if(op==2 && Transfer::buffer.bookmarks.isEmpty()){
            const auto frames=curveBookmarkFrames();
            if(frames.isEmpty())return false;
            if(!execute)return true;
            // AddBookmarkAtTime_b1490 skips a time that already holds a
            // bookmark, including one added earlier in this paste.
            QSet<int> taken;
            for(const auto &m:t->marks())taken.insert(m.tick);
            QVector<Mark> added;
            for(double frame:frames){
                const int tick=t->tick(frame);
                if(tick<=-INT_MAX || tick>=INT_MAX || taken.contains(tick))continue;
                taken.insert(tick);
                Mark m;m.tick=tick;m.id=QUuid::createUuid().toRfc4122();added.append(m);
            }
            if(added.isEmpty())return true;
            emit editing();
            auto next=t->list;
            auto &entries=next.ensure();
            entries+=added;
            std::stable_sort(entries.begin(),entries.end(),[](const Mark &a,const Mark &b){return a.tick<b.tick;});
            selectedMark.clear();
            for(const auto &m:added)selectedMark.insert(m.id);
            markAnchor=added.first().id;markFocus=added.last().id;
            editMarks(t,next,tr("Paste Bookmarks"));return true;
        }
        if(op==2){
            const auto &items=Transfer::buffer.bookmarks;
            if(items.isEmpty())return false;
            QVector<Mark> copies;
            QSet<int> taken;
            for(const auto &m:t->marks())taken.insert(t->host.convert(t->host,m.tick,true));
            for(const auto &item:items){
                auto m=item.mark;
                // Avoid losing a local tick to a scaled clock round trip.
                if(t->host.convert(t->host,m.tick,true)!=item.movieTick)
                    m.tick=t->host.convert(t->host,item.movieTick,false);
                if(m.tick<=-INT_MAX || m.tick>=INT_MAX || m.length<0 || qint64(m.tick)+m.length>=INT_MAX)
                    return false;
                // PasteBookmarks_b2dc0 skips a bookmark whose time is already
                // occupied (GetBookmarkAtTime), including an earlier paste.
                const int landed=t->host.convert(t->host,m.tick,true);
                if(execute && !taken.contains(landed)){
                    taken.insert(landed);
                    m.id=QUuid::createUuid().toRfc4122();copies.append(m);
                }
            }
            if(!execute)return true;
            if(copies.isEmpty()){
                selectedMark.clear();markAnchor.clear();markFocus.clear();update();return true;
            }
            emit editing();
            auto next=t->list;
            auto &entries=next.ensure();
            entries+=copies;
            std::stable_sort(entries.begin(),entries.end(),[](const Mark &a,const Mark &b){return a.tick<b.tick;});
            selectedMark.clear();
            for(const auto &m:copies)selectedMark.insert(m.id);
            markAnchor=copies.first().id;markFocus=copies.last().id;
            editMarks(t,next,tr("Paste Bookmarks"));return true;
        }
        if(selectedIndex()<0)return false;
        Transfer::Source source;
        for(const auto &m:t->marks())if(selectedMark.contains(m.id)){
            const int tick=t->host.convert(t->host,m.tick,true);
            if(tick<=-INT_MAX || tick>=INT_MAX)return false;
            source.bookmarks.append(Transfer::Bookmark{m,tick});
        }
        if(source.bookmarks.isEmpty())return false;
        if(!execute)return true;
        Transfer::buffer=std::move(source);
        if(!op){
            emit editing();
            auto next=t->list;
            auto &entries=next.ensure();
            entries.erase(std::remove_if(entries.begin(),entries.end(),[this](const Mark &m){
                return selectedMark.contains(m.id);
            }),entries.end());
            selectedMark.clear();editMarks(t,next,tr("Cut Bookmarks"));
        }
        return true;
    }
    void removeMark(int index){
        auto t=currentMarks();if(!t || index<0 || index>=t->marks().size())return;
        auto next=t->list;auto &entries=next.ensure();
        const auto count=entries.size();
        if(selectedMark.contains(entries[index].id)){
            for(int i=entries.size()-1;i>=0;--i)if(selectedMark.contains(entries[i].id))entries.remove(i);
        }else entries.remove(index);
        // CQBookmarkManager undo scopes: "Remove Bookmark" / "Remove Bookmarks".
        selectedMark.clear();editMarks(t,next,count-entries.size()>1?tr("Remove Bookmarks"):tr("Remove Bookmark"));
    }
    void setMark(int index,double frame,bool dialog){
        auto t=currentMarks();if(!t || index>=t->marks().size())return;
        if(dialog)emit editing();
        auto next=t->list;
        auto &marks=next.ensure();
        Mark mark;
        if(index<0){
            mark.id=QUuid::createUuid().toRfc4122();
            mark.tick=t->tick(frame);
            if(!dialog)for(auto &m:marks)if(m.tick==mark.tick){selectMark(m.id);update();return;}
        }else mark=marks[index];
        if(dialog){
            QDialog popup(this);popup.setWindowTitle(index<0?tr("Add Bookmark"):tr("Edit Bookmark"));
            QFormLayout form(&popup);QDoubleSpinBox time,length;QLineEdit name(mark.name),note(mark.note);
            const double start=t->exactFrame(mark.tick);
            const double duration=t->exactFrame(mark.tick+mark.length)-start;
            time.setDecimals(6);length.setDecimals(6);
            time.setRange(qMin(start,double(mode?first:0)),qMax(start,double(mode?last:s.count-1)));time.setValue(start);
            length.setRange(0,qMax(duration,double(s.count)));length.setValue(duration);
            const double originalTime=time.value(),originalLength=length.value();
            form.addRow(tr("Name"),&name);form.addRow(tr("Frame"),&time);form.addRow(tr("Duration in frames"),&length);form.addRow(tr("Note"),&note);
            QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            connect(&buttons,SIGNAL(accepted()),&popup,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&popup,SLOT(reject()));
            form.addRow(&buttons);note.selectAll();note.setFocus();
            while(true){
                if(popup.exec()!=QDialog::Accepted)return;
                // A note-only edit must not round-trip stored ticks through a scaled shot.
                const int tick=time.value()==originalTime?mark.tick:t->tick(time.value());
                qint64 durationTicks=mark.length;
                if(length.value()!=originalLength){
                    const double end=time.value()+length.value();
                    if(end*10000./s.fps>=INT_MAX)durationTicks=-1;
                    else durationTicks=length.value()==0?0:qint64(t->tick(end))-tick;
                }
                if(durationTicks>=0 && durationTicks<INT_MAX && qint64(tick)+durationTicks<INT_MAX){
                    mark.tick=tick;mark.length=int(durationTicks);mark.name=name.text();mark.note=note.text();break;
                }
                QMessageBox::warning(&popup,tr("Bookmark"),tr("The bookmark duration is outside the supported time range."));
            }
        }else if(index>=0)mark.tick=t->tick(frame);
        selectMark(mark.id);
        if(index<0)marks.append(mark);else marks[index]=mark;
        std::stable_sort(marks.begin(),marks.end(),[](const Mark &a,const Mark &b){return a.tick<b.tick;});
        editMarks(t,next,index<0?tr("Add Bookmark At Time"):tr("Edit bookmark"));
    }
    // CQTimestripWidget::OnCustomContextMenuRequested (0x19c6e0) titles the
    // bookmark row menu and appends Time Code Display. The toolbar dropdown
    // (CQTimestripEditor::OnAboutToShowBookmarkMenu 0x19e590) passes ruler
    // false and shows only CQBookmarkManager::AddBookmarkItems_b25e0.
    void markMenu(int index,double frame,QPoint pos,bool ruler=true){
        // Graph mode is the x64 key mode: a row click away from any
        // bookmark, with none selected, shows the retail "Keys" items.
        // A bookmark hit or the toolbar dropdown keeps the bookmark menu.
        if(mode==2 && ruler && index<0 && selectedMark.isEmpty() && curve){keyRowMenu(pos);return;}
        auto t=currentMarks();
        if(!t){
            if(ruler){rulerMenu(pos,false);return;}
            // The toolbar dropdown has already closed: show the retail items
            // disabled rather than nothing when no bookmark track exists.
            QMenu menu;
            for(const QString &text:{tr("Show in Element Viewer"),tr("Add Bookmark at Head"),QString(),
                                     tr("Cut Bookmark"),tr("Copy Bookmark"),tr("Paste Bookmark"),tr("Delete Bookmark"),QString(),
                                     tr("Select All"),tr("Clear Bookmark Selection"),QString(),
                                     tr("Jump to Previous"),tr("Jump to Next"),QString(),tr("Edit Bookmarks...")}){
                if(text.isEmpty())menu.addSeparator();else menu.addAction(text)->setEnabled(false);
            }
            menu.addMenu(tr("Active Bookmark Set"))->setEnabled(false);
            menu.exec(pos);return;
        }
        emit editing();QMenu menu;
        if(ruler){
            menu.addAction(tr("Bookmarks"))->setEnabled(false);
            menu.addSeparator();
        }
        int selected=0;
        for(const auto &m:t->marks())if(selectedMark.contains(m.id))++selected;
        const int clipboard=int(Transfer::buffer.bookmarks.size());
        const int curveClipboard=clipboard?0:curveBookmarkCount();
        auto named=[](QAction *a,const char *id){a->setObjectName(QString::fromLatin1(id));return a;};
        // Show the editor's current binding as shortcut text only; the
        // transient menu must not register a second shortcut.
        auto keyed=[this](const QString &text,const char *id,const QKeySequence &fallback)->QString{
            QKeySequence key=fallback;
            if(auto a=window()->findChild<QAction*>(QString::fromLatin1(id)))key=a->shortcut();
            if(key.isEmpty())return text;
            return text+QLatin1Char('\t')+key.toString(QKeySequence::NativeText);
        };
        // CQBookmarkManager::CreateActions_b3350 ids, AddBookmarkItems_b25e0 order.
        auto show=named(menu.addAction(tr("Show in Element Viewer")),"ShowInElementViewer");
        show->setEnabled(selected>0 && bool(inspectTrackElement));
        auto head=named(menu.addAction(keyed(tr("Add Bookmark at Head"),"CreateBookmarkAtHead",QKeySequence(Qt::Key_M))),"AddBookmarkAtHead");
        menu.addSeparator();
        auto cut=named(menu.addAction(selected>1?tr("Cut Bookmarks"):tr("Cut Bookmark")),"CutBookmark");
        cut->setEnabled(selected>0);
        auto copy=named(menu.addAction(selected>1?tr("Copy Bookmarks"):tr("Copy Bookmark")),"CopyBookmark");
        copy->setEnabled(selected>0);
        auto paste=named(menu.addAction(curveClipboard>1?tr("Paste Bookmarks from Curves"):
                                        curveClipboard==1?tr("Paste Bookmark from Curve"):
                                        clipboard>1?tr("Paste Bookmarks"):tr("Paste Bookmark")),"PasteBookmark");
        paste->setEnabled(bookmarkClipboard(2,false));
        auto remove=named(menu.addAction(selected>1?tr("Delete Bookmarks"):tr("Delete Bookmark")),"DeleteBookmark");
        remove->setEnabled(selected>0);
        menu.addSeparator();
        // CQBookmarkManager::SelectAll_b1850 selects the entire active set,
        // including bookmarks outside the visible portion of the timeline.
        auto selectAll=named(menu.addAction(tr("Select All")),"SelectAllBookmark");
        auto clearSelection=named(menu.addAction(tr("Clear Bookmark Selection")),"ClearBookmark");
        menu.addSeparator();
        auto previous=named(menu.addAction(keyed(tr("Jump to Previous"),"JumpToPreviousMarker",QKeySequence(Qt::Key_BracketLeft))),"JumpToPrevious");
        auto following=named(menu.addAction(keyed(tr("Jump to Next"),"JumpToNextMarker",QKeySequence(Qt::Key_BracketRight))),"JumpToNext");
        menu.addSeparator();
        auto list=named(menu.addAction(tr("Edit Bookmarks...")),"EditBookmarks");
        // AddBookmarkSetMenu_b21c0.
        auto sets=menu.addMenu(tr("Active Bookmark Set"));
        QMap<QAction*,int> indices;
        auto next=t->list;
        for(int i=0;i<next.sets.size();++i){
            auto entry=sets->addAction(QString(next.sets[i].name).replace("&","&&"));
            entry->setCheckable(true);entry->setChecked(next.active==i);indices[entry]=i;
        }
        sets->addSeparator();
        auto create=named(sets->addAction(tr("Create New Bookmark Set")),"CreateNewBookmarkSetWithDialog");
        // Adjustment files accept at most 4096 sets; do not create an
        // edit that cannot be loaded again.
        create->setEnabled(next.sets.size()<4096);
        auto manage=named(sets->addAction(tr("Edit Bookmark Sets...")),"EditBookmarkSets");
        // x64 additions follow the retail items.
        sets->addSeparator();
        auto rename=sets->addAction(tr("Rename Active Set..."));
        auto del=sets->addAction(tr("Delete Active Set"));
        rename->setEnabled(next.active>=0 && next.active<next.sets.size());del->setEnabled(rename->isEnabled() && next.active>0);
        menu.addSeparator();
        QAction *change=0,*range=0;
        if(index>=0){
            change=menu.addAction(tr("Edit Bookmark..."));
            if(t->marks()[index].length>0)range=menu.addAction(tr("Use Bookmark as Playback Range"));
        }
        auto add=menu.addAction(tr("Add Bookmark Here..."));
        if(ruler)addRulerMenu(menu,false);
        auto choice=menu.exec(pos);if(!choice)return;
        // The menu may outlive a document change; re-resolve the track.
        if(t!=currentMarks())return;
        if(choice==show){
            // ShowFirstSelected_b2470 roots the first selected bookmark.
            for(const auto &m:t->marks())if(selectedMark.contains(m.id)){
                FieldData info={};
                if(QtInspectInfo(-1,m.id.constData(),info) && inspectTrackElement)
                    inspectTrackElement(info.handle,QString::fromUtf8(static_cast<const char*>(info.value)));
                break;
            }
        }else if(choice==head)setMark(-1,s.frame,false);
        else if(choice==cut)bookmarkClipboard(0);
        else if(choice==copy)bookmarkClipboard(1);
        else if(choice==paste)bookmarkClipboard(2);
        else if(choice==remove){if(selectedIndex()>=0)removeMark(selectedIndex());}
        else if(choice==selectAll){
            selectedMark.clear();
            for(const auto &mark:t->marks())selectedMark.insert(mark.id);
            markAnchor.clear();markFocus.clear();update();
        }else if(choice==clearSelection){
            selectedMark.clear();markAnchor.clear();markFocus.clear();update();
        }else if(choice==previous)jumpMark(-1);
        else if(choice==following)jumpMark(1);
        else if(choice==change){if(index<t->marks().size())setMark(index,t->frame(t->marks()[index].tick),true);}
        else if(choice==range){
            if(index>=t->marks().size())return;
            auto &m=t->marks()[index];emit playbackRange(t->frame(m.tick),t->frame(m.tick+m.length));
        }else if(choice==add)setMark(-1,frame,true);
        else if(choice==list)emit bookmarkList();
        else if(choice==manage)emit bookmarkSets();
        else if(indices.contains(choice) || choice==del || choice==create || choice==rename){
            QString title=tr("Change bookmark set");
            if(indices.contains(choice)){next.active=indices[choice];title=tr("Switch Active BookmarkSet");}
            else if(choice==del){next.sets.remove(next.active);next.active=qMin(next.active,next.sets.size()-1);title=tr("Remove Bookmark Set");}
            else if(choice==create){
                // OnNewBookmarkSet_b1f30.
                bool ok=false;
                const QString name=QInputDialog::getText(this,tr("New Bookmark Set"),tr("Bookmark Set Name:"),
                    QLineEdit::Normal,tr("Bookmark Set"),&ok);
                if(!ok || name.trimmed().isEmpty() || t!=currentMarks())return;
                next=t->list;
                if(next.sets.size()>=4096)return;
                next.active=next.sets.size();next.sets.append({QUuid::createUuid().toRfc4122(),name.trimmed(),{}});
                title=tr("Add Bookmark Set");
            }else{
                QString name=QInputDialog::getText(this,tr("Bookmark Set"),tr("Name"),QLineEdit::Normal,
                    next.sets[next.active].name).trimmed();
                if(name.isEmpty() || t!=currentMarks())return;
                next=t->list;
                if(next.active<0 || next.active>=next.sets.size())return;
                next.sets[next.active].name=name;
            }
            selectedMark.clear();markAnchor.clear();markFocus.clear();
            editMarks(t,next,title);
        }
    }
    void bookmarkMotionSelection(){
        if(mode!=1)return;
        auto t=currentMarks();if(!t)return;
        // CQBookmarkManager::AddBookmarksAtTimeSelection_b15f0 uses finite
        // edges only. Compare in the shot's local bookmark time domain.
        const auto range=timeDrag.active?timeDrag.preview:scrubMotionSelection();
        const auto &host=t->host;
        QSet<int> ticks;
        for(int tick:range.ticks){
            if(motionInfinite(tick))continue;
            qint64 absolute=tick+(range.relative?motionTick(s.frame):0);
            if(absolute>-INT_MAX && absolute<INT_MAX)
                ticks.insert(host.convert(host,int(absolute),false));
        }
        if(ticks.isEmpty())return;
        auto next=t->list;
        auto &marks=next.ensure();
        for(const auto &m:marks)ticks.remove(m.tick);
        if(ticks.isEmpty())return;
        for(int tick:ticks){
            Mark mark;mark.tick=tick;mark.id=QUuid::createUuid().toRfc4122();
            marks.append(mark);
        }
        std::stable_sort(marks.begin(),marks.end(),[](const Mark &a,const Mark &b){return a.tick<b.tick;});
        editMarks(t,next,tr("Add Bookmarks At Time Selection Edges"));
    }
    void chooseRange(){
        if(mode==1){int bounds[6];if(motionSelection(bounds))emit playbackRange(bounds[1],bounds[2]+1);}
        else emit playbackRange(first,last+1);
    }
private:
