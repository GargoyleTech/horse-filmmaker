bool QtMotionShotTick(const QtLog&,int,bool,int&);
bool QtMotionLayerTick(const QtLog&,int,int&);
static MotionRange editedMotionRange();
static QPair<qint64,qint64> motionCut(int first,int last);
// Frame bounds identify the active shot and clip. A finite handle may be
// between frames, even when all four frame indices are identical. Convert
// that tick through each clip exactly once, retaining explicit clip cuts.
static bool motionLayerEdges(const QtLog &log,const int *bounds,int *out,bool *fractional=nullptr){
    const auto range=editedMotionRange();
    const qint64 origin=range.relative?qRound64(s.frame*10000./s.fps):0;
    auto time=[](int frame){return qRound64(frame*10000./s.fps);};
    const auto cut=motionCut(bounds[4],bounds[5]);
    qint64 prior=0;
    for(int i=0;i<4;++i){
        qint64 frame=time(bounds[i]),movie=frame;
        int raw=range.ticks[i];
        if(raw>-INT_MAX && raw<INT_MAX){
            qint64 absolute=qBound(cut.first,origin+raw,cut.second);
            auto projected=qBound(qint64(bounds[4]),qRound64(absolute*s.fps/10000.),qint64(bounds[5]));
            if(projected==bounds[i])movie=absolute;
        }else if(i<2 && range.ticks[2]<INT_MAX){
            movie=qMin(frame,qMax(cut.first,origin+range.ticks[2]));
        }else if(i>=2){
            movie=qMax(frame,prior);
        }
        int t;
        if(movie==frame)t=log.tick(log,bounds[i]);
        else{
            int shot;
            if(movie<=-INT_MAX || movie>=INT_MAX || !QtMotionShotTick(log,int(movie),false,shot) ||
               !QtMotionLayerTick(log,shot,t))return false;
            if(fractional)*fractional=true;
        }
        if(t<=INT_MIN+1 || t>=INT_MAX-1 || (i && (t<out[i-1] || (t==out[i-1] && movie>prior))))return false;
        out[i]=t;prior=movie;
    }
    return qint64(out[3])-out[0]<INT_MAX;
}
// Capture the evaluated take before the first slider preview. Sampling
// after a publish would feed the previous preview back into the gesture.
struct MotionControlGrid {
    QString id;
    int edge[4]={},axis=-1;
    Keys keys;
    Samples poses;
    SampleMask mask;
    bool prepare(Curve *curve,const int *bounds,int &budget,bool markEdges,TransformGraph *graph=nullptr){
        auto motion=graph?graph->motion:nullptr;
        if(graph && !motion)return false;
        const auto &log=curve->b;
        if(!motionLayerEdges(log,bounds,edge))return false;
        id=motion?motion->id:curve->id;
        mask=generatedTicks.value(id);
        bool sampled=log.sampleCurve || log.sampleTransform || nonlinearFalloff();
        if(motion){
            axis=graph->axis;poses=motion->keys;
            if(sampled && !prepareMotionSpan(log,motion->rotation?4:3,poses,edge[0],edge[3],mask,budget))return false;
        }else{
            keys=curve->keys;
            if(sampled && !prepareMotionSpan(log,keys,edge[0],edge[3],mask,budget))return false;
        }
        QMap<int,PoseKey> extra;
        auto include=[&](int t){
            if(motion){
                auto i=std::lower_bound(poses.constBegin(),poses.constEnd(),t,[](const PoseKey &k,int tick){return k.tick<tick;});
                if((i!=poses.constEnd() && i->tick==t) || extra.contains(t))return true;
                if(--budget<0)return false;
                PoseKey k={};
                if(log.sampleTransform){
                    if(!motion->evaluate(t,k)){
                        if(log.validLeftEdge || log.below || motion->keys.isEmpty() ||
                           t>=motion->keys.first().tick)return false;
                        k=motion->keys.first();
                    }
                    k.curve=0x0606;
                }else k=graph->sample(motion->keys,t);
                k.tick=t;extra.insert(t,k);
            }else{
                if(keys.contains(t))return true;
                if(--budget<0)return false;
                float v=curve->sample(t);
                if(!qIsFinite(v))return false;
                keys.insert(t,v);
                if(log.sampleCurve)keys.words[t]=0x0606;
            }
            mask.insert(t);return true;
        };
        if(!sampled || (curve->keys.isEmpty() && !log.below && !log.sampleCurve && !log.sampleTransform)){
            int lo=edge[0]-(edge[0]>curve->time(bounds[4]));
            int hi=edge[3]+(edge[3]<curve->time(bounds[5]));
            for(int t:layerTicks(log,curve->keys,lo,hi,true))if(!include(t))return false;
            if(!include(lo) || !include(hi))return false;
        }
        for(int t:edge){
            if(!include(t))return false;
            if(markEdges)mask.remove(t);
        }
        // Even a linear source times a changing falloff can be nonlinear.
        for(int i:{0,2})for(int f=bounds[i]+1;f<bounds[i+1];++f){
            int t=curve->time(f);
            if(t<edge[i] || t>edge[i+1] || !include(t))return false;
        }
        for(int t:falloffTicks(edge))if(!include(t))return false;
        if(!extra.isEmpty()){
            for(auto &k:extra)poses.append(k);
            std::sort(poses.begin(),poses.end(),[](const PoseKey &a,const PoseKey &b){return a.tick<b.tick;});
        }
        if(curve->keys.isEmpty()){mask.remove(edge[1]);mask.remove(edge[2]);}
        return true;
    }
};
#include "graph_bindings.h"
#include "motion_bindings.h"
#include "clip_bindings.h"
class Timestrip : public QWidget {
    Q_OBJECT
    friend class Editor;
    int left=0,span=1,restoredClipFrame=-1;
    // Retail Qt 0xd73a0/0xd74d0: the upper and lower strips span the full
    // width and the outliner is a fixed column between them, so the Graph
    // view starts at its right edge. gutter is that column plus the x64
    // value axis; outlinerInset is nonzero only in Graph with the outliner.
    enum { valueGutter=86 };
    int gutter=valueGutter,outlinerInset=0;
    std::function<void()> geometryChanged;
    void setOutlinerInset(int w){
        w=qMax(0,w);
        if(outlinerInset==w)return;
        outlinerInset=w;gutter=valueGutter+w;update();
    }
    QSettings *rulerSettings=nullptr;
    std::function<void(int)> globalFormat;
    int rulerModes[3][2]={};
    static QString rulerKey(int editorMode,bool lower){
        const QString names[]={"ClipEditor","MotionEditor","GraphEditor"};
        return names[editorMode]+(lower?"LowerTimeStrip":"UpperTimeStrip");
    }
    int rulerMode(bool lower)const{
        return rulerSettings?rulerModes[mode][lower]:TimeDisplay::globalMode;
    }
    QString rulerText(int frame,bool lower)const{
        return TimeDisplay::fromFrame(frame,s.fps,rulerMode(lower));
    }
    void addRulerMenu(QMenu &menu,bool lower){
        if(!rulerSettings)return;
        if(!menu.isEmpty())menu.addSeparator();
        if(mode==2)menu.addAction(graphBindings.actions.at(GraphBindings::ToggleDisplayGrid));
        auto formats=menu.addMenu(tr("Time Code Display"));
        TimeDisplay::choices(formats,TimeDisplay::globalMode,globalFormat);
        formats->addSeparator();
        const int editorMode=mode;
        TimeDisplay::choices(formats->addMenu(tr("Local")),rulerMode(lower),
            [this,lower,editorMode](int value){
                rulerModes[editorMode][lower]=value;
                rulerSettings->setValue("TimeDisplayMode/"+rulerKey(editorMode,lower),value);
                update();
            });
    }
    void rulerMenu(QPoint pos,bool lower){
        QMenu menu(this);
        // CQTimelineEditor SlotTs11/SlotTs12 (editor_r1b) title the Clip
        // Editor's upper ruler and lower strip menus.
        // A disabled heading action: the active style drops addSection labels.
        if(!mode && rulerSettings)menu.addAction(lower?tr("Lower Timestrip"):tr("Upper Timeline"))->setEnabled(false);
        addRulerMenu(menu,lower);
        menu.exec(pos);
    }
    // Graph has a value axis, Clip has a slim margin, and Motion uses
    // the full width for the ruler and samples.
    int gut()const{return mode==2?gutter:mode==1?0:16;}
    int timeRight()const{return !mode && clipScroll && !clipScroll->isHidden()?clipScroll->x():width();}
    // The plot includes a pickable margin for boundary keys and playhead
    // caps. Keep the value gutter separate from the frame transform.
    int timeInset()const{return mode==2?qBound(0,(width()-gutter)/4,8):0;}
    int timeOrigin()const{return gut()+timeInset();}
    int timeWidth()const{return qMax(1,timeRight()-timeOrigin()-timeInset());}
    double frameAtPixel(int px)const{return left+double(px-timeOrigin())*span/timeWidth();}
    int x(double f)const{return timeOrigin()+qRound(qBound(-1.e7,(f-left)*timeWidth()/span,1.e7));}
    // CQGraphEditorWindow uses the same upper and lower widgets as Motion.
    int graphTop()const{return motionCanvasTop;}
    int graphBottom()const{return height()-motionRulerHeight;}
    bool graphCanvas(double py)const{return py>=graphTop() && py<graphBottom();}
    // Graph's strips run on over the outliner column (retail 0xd74d0), so
    // outside the canvas band their live area starts at the value axis.
    int rulerLeft(double py)const{return mode==2 && !graphCanvas(py)?int(valueGutter):gut();}
    int graphValueTop()const{return graphTop()+10;}
    int graphBaseline()const{return graphBottom()-10;}
    int graphScaleHeight()const{return qMax(1,graphBaseline()-graphValueTop());}
    int y(float v)const{return graphBaseline()-qRound(qBound(-1.e6,double(v-low)/(high-low)*graphScaleHeight(),1.e6));}
    float fromY(int py)const{return low+(high-low)*qBound(0.f,float(graphBaseline()-py)/graphScaleHeight(),1.f);}
    QPixmap upper,lower;
    int anchor=0,panLeft=0,drag=0,key=0;
    bool scrubbing=false;
    Qt::MouseButton panning=Qt::NoButton;
    void startTimelinePan(QMouseEvent *e){
        anchor=e->x();panLeft=left;panning=e->button();
    }
    int first=0,last=0;
    float low=0,high=1;
    Keys initial;
    TransformGraph graph;
    QUndoStack *history;
#include "clipview.inl"
#include "clip_edges.inl"
#include "clip_snap.inl"
#include "bookmark_view.inl"
#include "motion_selection.inl"
#include "motion_running.inl"
#include "motion_autofalloff.inl"
    QPair<qint64,qint64> shotTicks;
    void range(){
        first=0;last=s.count-1;
        if(s.count<=0 || !(s.fps>0) || !qIsFinite(s.fps)){last=-1;shotTicks={0,-1};return;}
        shotTicks={0,motionTick(s.count)-1};
        foreach(const Clip &clip,s.clips){
            if(!clip.lane && clip.begin<=s.frame && s.frame<clip.end){
                first=qMax(0,clip.begin);last=qMin(last,clip.end-1);
                // frameAt returns the first sample on or after a cut. Search
                // the preceding frame interval in the film's actual clock.
                auto boundary=[&](int frame,int tick){
                    qint64 lo=motionTick(frame-1)+1,hi=motionTick(frame);
                    if(lo<=-INT_MAX || hi>=INT_MAX || !clip.ref.tick)return hi;
                    while(lo<hi){
                        auto mid=lo+(hi-lo)/2;
                        if(clip.ref.tick(clip.ref.film,int(mid))<tick)lo=mid+1;
                        else hi=mid;
                    }
                    return lo;
                };
                if(clip.begin>=0)shotTicks.first=qMax(qint64(0),boundary(clip.begin,clip.state.start));
                if(clip.end<=s.count)shotTicks.second=boundary(clip.end,clip.state.end())-1;
                break;
            }
        }
    }
#include "graph_keys.inl"
#include "graph_navigation.inl"
#include "motion_display.inl"
    // label: optional history text ("Add keys to curves", "Blend Keys").
    void commit(const Keys &next,int gesture=0,const GraphChange *change=nullptr,const SampleMask *mask=nullptr,const QString *label=nullptr){
        if(!curve || (curve->keys==next && (!mask || *mask==sampleMask()) && !change))return;
        for(float v:next)if(!allowed(v))return;
        emit editing();
        TangentCommand *settings=nullptr;
        if(mode==2){
            if(change)settings=styleCommand(curve->id,*change);
            else if(graphTangentState.contains(curve->id)){
                GraphChange edit;edit.values=next;edit.generated=mask?*mask:sampleMask();
                settings=styleCommand(curve->id,edit);
            }
        }
        auto begin=[&](){
            if(settings){
                history->beginMacro(label?*label:activeShape>=0?tr("Shape graph keys"):tr("Edit graph keys"));
                history->push(settings);
            }
        };
        if(curve==&graph.display && mode==2){
            GraphChange edit;
            edit.values=next;edit.generated=mask?*mask:sampleMask();
            if(change){edit.poses=change->poses;edit.bakeBase=change->bakeBase;}
            AxisEdit layer;
            if(!singleAxis(edit,layer)){delete settings;return;}
            begin();
            if(layer.changed(graph.motion)){
                auto cmd=new TransformCommand(graph.motion,layer.poses,gesture,&layer.generated,layer.axes);
                if(label && !settings)cmd->setText(*label);
                history->push(cmd);
            }
            graph.sync();
        }else if(curve==&graph.display)graph.commit(*history,next,gesture,nullptr,mask);
        else{
            begin();
            if(next!=curve->keys || (mask && *mask!=sampleMask())){
                auto cmd=new KeyEdit(curve,next,gesture,mask);
                if(label && !settings)cmd->setText(*label);
                history->push(cmd);
            }
        }
        if(settings)history->endMacro();
        update();
    }
    // Lower layers are evaluated, never selectable. The solid line covers
    // the editable span only. An empty take shows just the dashed trace.
    void drawUnderlying(QPainter &p,const Curve *c,const Keys &shown,QColor tint){
        int lo=c->time(left),hi=c->time(left+span);
        if(hi<lo)qSwap(lo,hi);
        p.save();tint.setAlpha(165);p.setPen(QPen(tint,1,Qt::DashLine));
        auto trace=[&](int a,int b){
            if(b<a)return;
            QPolygonF path;
            auto ticks=exposedTicks(c->b,a,b,1,0);
            if(nativeInterpolation(c) || rowKind(c)==2){
                // Lower layers may also carry nonlinear interpolation.
                int pixels=timeWidth();
                for(int i=1;i<pixels;++i)ticks.append(int(std::round(a+(double(b)-a)*i/pixels)));
                std::sort(ticks.begin(),ticks.end());
                ticks.erase(std::unique(ticks.begin(),ticks.end()),ticks.end());
            }
            for(int t:ticks)path<<QPointF(x(c->frame(t)),graphY(c,c->sample(t,shown)));
            p.drawPolyline(path);
        };
        if(shown.isEmpty())trace(lo,hi);
        else{
            int start=shown.constBegin().key(),end=(shown.constEnd()-1).key();
            if(lo<start)trace(lo,qMin(hi,start-1));
            if(hi>end)trace(qMax(lo,end+1),hi);
        }
        p.restore();
    }
    // Sample the published layer (including a drag preview). A pixel
    // grid alone would smear discontinuities or skip a one-tick pulse.
    void nativePath(QPolygonF &path,const Curve *c,const Keys &shown)const{
        if(shown.isEmpty() || width()<=gutter)return;
        int lo=c->time(left),hi=c->time(left+span);
        if(hi<lo)qSwap(lo,hi);
        if(c->b.below){
            lo=qMax(lo,shown.constBegin().key());
            hi=qMin(hi,(shown.constEnd()-1).key());
            if(hi<lo)return;
        }
        int pixels=timeWidth();
        QVector<int> ticks;ticks.reserve(pixels+1);
        for(int i=0;i<=pixels;++i)ticks.append(int(std::round(lo+(double(hi)-lo)*i/pixels)));
        auto cut=[&](int tick){
            if(tick<lo || tick>hi)return;
            if(tick>lo)ticks.append(tick-1);
            ticks.append(tick);
            if(tick<hi)ticks.append(tick+1);
        };
        for(auto i=shown.lowerBound(lo);i!=shown.constEnd() && i.key()<=hi;++i)cut(i.key());
        if(c->b.curveRightTick)cut(c->b.curveRightTick);
        std::sort(ticks.begin(),ticks.end());
        ticks.erase(std::unique(ticks.begin(),ticks.end()),ticks.end());
        path.reserve(ticks.size());
        for(int t:ticks){
            float v=c->sample(t,shown);
            if(qIsFinite(v))path<<QPointF(x(c->frame(t)),graphY(c,v));
        }
    }
#include "graph_grid.inl"
    // Record marker centers during the existing paint pass. Limit the
    // search for label space to two strips, even with dense baked data.
    struct GraphStatusSpace {
        int top,bottom;
        QBitArray upper,lower;
        GraphStatusSpace(int w,int a,int b):top(a),bottom(b),upper(w),lower(w){}
        void mark(int px,int py){
            if(px<0 || px>=upper.size())return;
            if(py<=top)upper.setBit(px);
            if(py>=bottom)lower.setBit(px);
        }
    };
    GraphStatusSpace statusSpace(const QPainter &p)const{
        int edge=p.fontMetrics().height()+9;
        return {width(),graphTop()+edge,graphBottom()-edge};
    }
    void drawGraphStatus(QPainter &p,QString msg,const GraphStatusSpace &space,int legendWidth=0){
        if(tangentSide && moved)msg+=tangentMessage();
        else if(drag && moved && graphToolActive())msg+=graphToolStatus();
        else if(drag && moved)msg+=validMove?tr("   Frame %1").arg(previewFrame):tr("   Cannot place keys here");
        const auto fm=p.fontMetrics();
        const int need=fm.horizontalAdvance(msg)+1,end=width()-legendWidth-10;
        int room=0;
        QPoint pos;
        for(bool lower:{graphToolActive(),!graphToolActive()}){
            const auto &occupied=lower?space.lower:space.upper;
            int start=timeOrigin()+9;
            for(int px=start-8;px<=end+8;++px){
                if(px<end+8 && !occupied.testBit(px))continue;
                if(px-8-start>room){
                    room=px-8-start;
                    pos=QPoint(start,lower?graphBottom()-fm.descent()-2:graphTop()+fm.ascent()+2);
                    if(room>=need)break;
                }
                start=px+9;
            }
            if(room>=need)break;
        }
        if(room<=0)return;
        const auto text=fm.elidedText(msg,Qt::ElideRight,room);
        p.setPen(QColor(0,0,0,165));p.drawText(pos+QPoint(1,1),text);
        p.setPen(Qt::white);p.drawText(pos,text);
    }
    void drawGraph(QPainter &p){
        p.save();p.setClipping(false);
        const int top=graphTop(),h=graphBottom()-top;
        p.fillRect(0,top,gutter,h,QColor(37,37,38));
        p.fillRect(gutter,top,width()-gutter,h,QColor(128,128,128));
        if(graphBindings.actions.at(GraphBindings::ToggleDisplayGrid)->isChecked())drawGraphGrid(p);
        p.setClipRect(gutter,top,width()-gutter,h);
        p.fillRect(gutter,top,qMax(0,x(first)-gutter),h,QColor(32,32,32,96));
        p.fillRect(x(last+1),top,qMax(0,width()-x(last+1)),h,QColor(32,32,32,96));
        // DrawOutsideTimeRange doubles the fill in a 4 px strip at the
        // inner edge of each shaded region.
        if(x(first)>gutter)p.fillRect(qMin(int(x(first)),width())-4,top,4,h,QColor(32,32,32,96));
        if(x(last+1)<width())p.fillRect(qMax(int(x(last+1)),int(gutter)),top,4,h,QColor(32,32,32,96));
        if(multi())drawRows(p);
        else if(curve){
            bool live=drag && moved && validMove;
            const Keys &shown=live?proposal.values:curve->keys;
            const auto &chosen=live?proposal.selection:picked;
            auto generated=live?proposal.generated:sampleMask();
            QPolygonF path;
            if(curve->b.below)drawUnderlying(p,curve,shown,graphSubLayerColor(QColor(32,192,192)));
            if(nativeInterpolation(curve))nativePath(path,curve,shown);
            else plainRowPath(path,curve,shown);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor(32,192,192),1.5));p.drawPolyline(path);
            p.setRenderHint(QPainter::Antialiasing,false);
            auto space=statusSpace(p);
            if(mode==2)paintSelectedSegments(p,curve,shown,chosen,generated,path,1.5);
            if(mode==2)paintTangents(p);
            if(mode==2)for(auto i=shown.constBegin();i!=shown.constEnd();++i){
                int a=x(curve->frame(i.key()));if(a<gutter || a>width())continue;
                int b=graphY(curve,i.value());
                if(generated.contains(i.key()) && !chosen.contains(i.key())){
                    p.fillRect(a-1,b-1,3,3,QColor(181,138,76));continue;
                }
                space.mark(a,b);
                p.fillRect(a-2,b-2,5,5,keyGlyphColor(curve->id,i.key(),chosen.contains(i.key())));
            }
            if(mode==2 && box)drawGraphBox(p);
            if(mode==2 && !chosen.isEmpty())drawGraphStatus(p,tr("%1 selected").arg(chosen.size()),space);
        }else{
            p.setPen(QColor(215,215,215));
            p.drawText(QRect(gutter,graphTop(),width()-gutter,graphBottom()-graphTop()),Qt::AlignCenter|Qt::TextWordWrap,
                hasGraphChoices?(graphOutliner?tr("Select a curve in the outliner"):tr("Show the outliner to select curves")):
                tr("Select an animated control in the Animation Set Editor"));
        }
        // CQGraphEditorView 0xd0370 labels the current time in white just
        // right of the playhead, at the bottom of the graph view.
        p.setPen(Qt::white);
        p.drawText(x(s.frame)+2,graphBottom()-3,rulerText(s.frame,false));
        drawGraphCrosshair(p);
        p.restore();
    }
    int at(int px)const{return qBound(0,left+qRound(double(px-timeOrigin())*span/timeWidth()),s.count-1);}
public:
    // Set while HeadTimeCommand moves the head inside QUndoStack::undo/redo:
    // the Editor's seek must not push an auto-falloff step then.
    bool restoringHead=false;
    // Set while edgeHeadToPress seeks, so a pending structural reload
    // and its redo step take the post-seek frame.
    bool edgeHeadSeeking=false;
    // Pose buttons address the selected ASE axes, even if the graph is
    // filtered to a different row. Prepare all changes before publishing.
    bool poseBookmarks(const TransformData &target,int parts,bool remove){
        std::vector<std::unique_ptr<QUndoCommand>> commands;
        for(int turn=0;turn<2;++turn){
            auto m=target.part(turn);
            if(!m || !m->animated)continue;
            int axes=(parts>>(turn?4:1))&7;
            const int tick=m->tick();
            GraphChange edits[3];const GraphChange *changes[3]={};
            bool any=false;
            for(int axis=0;axis<3;++axis){
                if(!(axes&(1<<axis)))continue;
                int index=m->index(tick);
                bool authored=index<m->keys.size() && m->keys.at(index).tick==tick && !graphAxisMask(m->id,axis).contains(tick);
                if(authored!=remove)continue;
                ScopedLog scope(*this,m,axis);
                auto &edit=edits[axis];
                if(remove)picked.insert(tick);
                if(!(remove?prepareKeyDeletion(edit,true):prepareKeyInsertion(edit,tick)))return false;
                if(auto cmd=styleCommand(curve->id,edit))commands.emplace_back(cmd);
                changes[axis]=&edit;any=true;
            }
            if(!any)continue;
            AxisEdit result;
            if(!combineAxes(m,changes,result))return false;
            if(result.changed(m))commands.emplace_back(new TransformCommand(m,result.poses,0,&result.generated,result.axes));
        }
        if(commands.empty())return true;
        handleSelection.clear();tangentCache.clear();
        if(remove)for(int turn=0;turn<2;++turn){
            auto m=target.part(turn);if(!m || !m->animated)continue;
            for(int axis=0;axis<3;++axis)if(parts&(2<<(axis+3*turn))){
                const auto id=graphAxisId(m->id,axis);
                if(chosenRows.contains(id))chosenRows[id].remove(m->tick());
                if(curve && curve->id==id)picked.remove(m->tick());
            }
        }
        history->beginMacro(remove?tr("Remove transform key"):tr("Key transform"));
        for(auto &cmd:commands)history->push(cmd.release());
        history->endMacro();
        if(curve==&graph.display)graph.sync();
        if(mode==2){syncRows();syncSelection();}
        update();return true;
    }
    void selectAllFromViewport(){
        if(dragClip>=0 || dragMark>=0 || auxDrag || panning || scrubbing)return;
        if(mode==2){graphBindings.actions.at(GraphBindings::SelectAuthored)->trigger();return;}
        if(mode==1){motionBindings.actions.at(MotionBindings::SelectAllTime)->trigger();return;}
        QKeyEvent select(QEvent::KeyPress,Qt::Key_A,Qt::ControlModifier);
        if(!auxShortcut(&select))clipShortcut(&select);
    }
    void configureRulers(QSettings &prefs,std::function<void(int)> apply){
        rulerSettings=&prefs;globalFormat=apply;
        graphBindings.actions.at(GraphBindings::ToggleDisplayGrid)->setChecked(prefs.value("GraphEditor/DisplayGrid",true).toBool());
        // tsw_ctor.cpp:10,20-22: a ruler without its own key starts in
        // Timecode:Seconds, not the global mode.
        for(int i=0;i<3;++i)for(int j=0;j<2;++j)
            rulerModes[i][j]=TimeDisplay::read(prefs,rulerKey(i,j),TimeDisplay::HMS);
    }
    // OnGlobalTimeDisplayModeChanged (0x19abe0) goes through the Local
    // setter (0x19ab20), which saves the pushed mode under the ruler's key.
    void resetRulers(int value){
        for(int i=0;i<3;++i)for(int j=0;j<2;++j){
            rulerModes[i][j]=value;
            if(rulerSettings)rulerSettings->setValue("TimeDisplayMode/"+rulerKey(i,j),value);
        }
        update();
    }
    Curve *curve=0;
    int mode=0;
    int writeMode=3;
    bool locked=false,showToolTips=true,showOffFrameWarning=true;
    QAction *headAction=nullptr;
    int lastHeadFrame=s.frame;
    // CMovieDoc::m_hPlayRangeClip: Toggle Review confines playback to one shot.
    QPair<int,int> review{0,0};
    // IsHeadLocked_a05e0 (sfm_controller_r1c.cpp:114): the record state
    // overrides the lock (SetHeadLockOverwrite_9bb50 for AS_RECORD and
    // AS_CURVEEDIT, r3_recstate.cpp:89), i.e. in the Motion and Graph Editors.
    bool headLocked()const{return locked && mode==0;}
    QPair<int,int> playBounds()const{
        if(review.second>review.first)return review;
        // CMovieDoc::GetPlayTimeRange (0x29ac20): unless the head is locked the
        // range is the visible strip. Honor explicit in/out marks as well.
        if(!headLocked()){
            int a=qMax(s.playIn,left),b=qMin(s.playEnd,left+span);
            if(b>a)return {a,b};
        }
        return {s.playIn,s.playEnd};
    }
    // CMovieDoc::Pause (0x2b4790 +0x143, moviedoc.cpp:5500-5522): with Snap To
    // Frame on, an off-frame playback time is snapped to a frame, and unless
    // the clip editor head is locked (AS_PLAYBACK && IsHeadLocked_a05e0) the
    // snapped head is kept inside the visible strip. The Qt head is always on
    // a frame, so the caller applies this only where retail time is off-frame:
    // stopping free-running (not fixed FPS) playback.
    int pausedHead(int frame)const{
        if(!snapToFrame || headLocked() || span<=0 || s.count<=0)return frame;
        const int a=left,b=left+span-1;
        if(frame>b)frame=b;else if(frame<a)frame=a;
        return qBound(0,frame,s.count-1);
    }
    void frameClips(){
        int a=INT_MAX,b=INT_MIN;
        QList<int> lanes;
        for(const auto &id:clipIds){
            int i=clipIndexOf(id);
            const Clip *c=i>=0?&s.clips[i]:auxById(id);
            if(!c)continue;
            if(!lanes.contains(c->lane))lanes.append(c->lane);
            a=qMin(a,c->frameAt(c->state.start));
            b=qMax(b,c->frameAt(c->state.end()));
        }
        if(!lanes.isEmpty())revealSelectionRows(lanes);
        if(b<=a && insideClip()){
            int i=clipIndexOf(clipParent());
            if(i>=0){a=s.clips.at(i).begin;b=s.clips.at(i).end;}
        }
        if(b<=a){a=0;b=s.count;}
        if(s.frame<a || s.frame>b)emit seek(a+qRound((b-a)*.5));
        int pixels=timeWidth();
        int pad=qMin(30,pixels/4);
        span=qMax(1,qCeil(double(b-a)*pixels/(pixels-2*pad)));
        left=a-(span-(b-a))/2;
        lastHeadFrame=s.frame;update();
    }
    QPair<qint64,qint64> selectionCut(int a,int b)const{
        if(a==first && b==last)return shotTicks;
        return {motionTick(a),motionTick(b)};
    }
    MotionRange editingSelection()const{return timeDrag.active?timeDrag.preview:scrubMotionSelection();}
    bool motionSelection(int *bounds)const{
        if(mode!=1)return false;
        if(Floating::active() && (s.frame<first || s.frame>last))return false;
        auto range=editingSelection();
        qint64 base=range.relative?motionTick(s.frame):0;
        if(!range.valid() || first>last ||
           (!motionInfinite(range.ticks[3]) && base+range.ticks[3]<shotTicks.first) ||
           (!motionInfinite(range.ticks[0]) && base+range.ticks[0]>shotTicks.second))return false;
        motionFrames(bounds,range);
        for(int i=0;i<4;++i)bounds[i]=qBound(first,bounds[i],last);
        bounds[4]=first;bounds[5]=last;return true;
    }
    void selectSound(const Clip &clip){
        // The selected destination can be a movie track or a recording on
        // a different shot. Keep the current scope if it already shows it.
        const auto id=clip.id;
        const int lane=clip.lane;
        const int frame=clip.begin;
        const auto owner=soundOwner(clip.ref);
        const QString shot=owner?owner->id:QString();
        if(insideClip() && !inClipLane(lane) && shot!=clipParent())leaveShot();
        if(!insideClip() && !inClipLane(lane) && !shot.isEmpty()){
            enterShot(clipIndexOf(shot));emit seek(frame);
        }
        if(s.tracks.value(lane).collapsed)toggleLaneCollapsed(lane,false);
        setClipIds({id});revealLane(lane);reveal();
    }
    void showLastTrack(){
        if(insideClip() && !inClipLane(s.lanes))leaveShot();
        revealLane(s.lanes);update();
    }
    bool snapToFrame=true;
    ClipBindings clipBindings{this};
    std::function<void()> createCameraAtHead,createClipGroup;
    // Change Camera and the track group file commands (track_group_files.inl).
    std::function<void(int)> clipFileCommand;
    // CQTimelineEditor::ToggleExpandTrackGroup_16b3c0: the group whose rows
    // are under the pointer, header or tracks. Like the header arrow, the x64
    // collapse state is per timeline and does not dirty the document.
    void toggleGroupUnderCursor(){
        const auto pos=mapFromGlobal(QCursor::pos());
        if(!rect().contains(pos) || pos.x()<gut() || pos.y()<trackTop() || pos.y()>=clipBottom())return;
        for(const auto &r:laneRows())if(pos.y()>=r.top && pos.y()<r.top+r.h){
            if(r.lane<0){toggleGroupCollapsed(&r,false);return;}
            for(const auto &h:laneRows())if(h.lane<0 && h.group==r.group){toggleGroupCollapsed(&h,false);return;}
            return;
        }
        if(!insideClip() && pictureHeaderHeight() && pos.y()>=picTop() &&
           pos.y()<filmTopY()+(showPictureRow()?filmRowH():0))toggleGroupCollapsed(nullptr,false);
    }
    void runClipCommand(int command){
        if(mode)return;
        if(command==ClipBindings::Deselect){
            if(dragMark>=0){dragMark=-1;update();return;}
            cancelClipGesture();setClipIds({});selectedMark.clear();update();return;
        }
        if(dragMark>=0 || dragClip>=0 || auxDrag || panning || scrubbing)return;
        if(command==ClipBindings::SetNewCamera){if(createCameraAtHead)createCameraAtHead();return;}
        if(command==ClipBindings::ToggleExpandTrackGroup){toggleGroupUnderCursor();return;}
        if(command==ClipBindings::ReplaceWithGap || command==ClipBindings::ReplaceWithBlack){
            // As the shot menu: shots only (a gap would delete sound clips) and
            // not inside a clip, like the clip browser's keyboard path.
            if(!replaceShots || clipIds.isEmpty() || insideClip())return;
            for(const auto &id:clipIds){
                bool shot=false;
                for(const auto &c:s.clips)if(c.id==id){shot=!c.lane;break;}
                if(!shot)return;
            }
            replaceShots(clipIds,command==ClipBindings::ReplaceWithBlack);
            return;
        }
        if(command==ClipBindings::ReplaceWithNextShot){
            // Retail binds this to RemoveSelectedClipsAndSelectToTheRight, the
            // Delete Clips stroke, without the Del bookmark-mark shortcut.
            const auto stroke=clipBindings.original.at(ClipBindings::DeleteRight);
            QKeyEvent edit(QEvent::KeyPress,stroke.key(),stroke.keyboardModifiers());
            if(!auxShortcut(&edit))clipShortcut(&edit);
            return;
        }
        if(command>=ClipBindings::ChangeCamera && command<=ClipBindings::LoadTrackGroups){
            if(clipFileCommand)clipFileCommand(command);
            return;
        }
        if(command==ClipBindings::RebuildThumbnails){
            // Route through the Editor's deferred Re-create Thumbnail action
            // (thumbnail_rebuild.inl) so its enable rules and shot filter apply.
            if(clipIds.isEmpty() || !thumbnailActions)return;
            QMenu menu;thumbnailActions(menu,clipIds);
            auto action=menu.findChild<QAction*>(QStringLiteral("RebuildThumbnails"));
            if(action && action->isEnabled())action->trigger();
            return;
        }
        if(command>=ClipBindings::SetActiveMovie){runClipProperty(command);return;}
        if(command==ClipBindings::CreateGroup){if(createClipGroup)createClipGroup();return;}
        if(command==ClipBindings::Camera){if(createCameraAtHead)createCameraAtHead();return;}
        if(command==ClipBindings::DeleteRight && selectedIndex()>=0){removeMark(selectedIndex());return;}
        if(command>=ClipBindings::Cut && command<=ClipBindings::Paste){
            int op=command-ClipBindings::Cut;
            if(op==2?!Transfer::buffer.bookmarks.isEmpty():selectedIndex()>=0){bookmarkClipboard(op);return;}
        }
        const auto stroke=clipBindings.original.at(command);
        QKeyEvent edit(QEvent::KeyPress,stroke.key(),stroke.keyboardModifiers());
        // Shift+Insert belongs to shot insertion even when the clipboard holds an overlay.
        if(command!=ClipBindings::InsertBefore && auxShortcut(&edit))return;
        if(command==ClipBindings::AlternateMute)toggleClip(clipSelection());
        else clipShortcut(&edit);
    }
    MotionBindings motionBindings{this};
    GraphBindings graphBindings{this};
    Timestrip(QUndoStack *undo):history(undo){
        for(int i=0;i<clipBindings.actions.size();++i)
            connect(clipBindings.actions[i],&QAction::triggered,this,[this,i]{runClipCommand(i);});
        for(int i=0;i<motionBindings.actions.size();++i)
            connect(motionBindings.actions[i],&QAction::triggered,this,[this,i]{runMotionCommand(MotionBindings::Command(i));});
        for(int i=0;i<graphBindings.actions.size();++i)
            connect(graphBindings.actions[i],&QAction::triggered,this,[this,i]{runGraphCommand(GraphBindings::Command(i));});
        connect(graphBindings.actions.at(GraphBindings::ToggleDisplayGrid),&QAction::toggled,this,[this](bool on){
            if(rulerSettings)rulerSettings->setValue("GraphEditor/DisplayGrid",on);
            update();
        });
        clipScroll=new QScrollBar(Qt::Vertical,this);
        clipScroll->setFocusPolicy(Qt::NoFocus);
        clipScroll->setSingleStep(21);
        connect(clipScroll,&QScrollBar::valueChanged,this,[this]{update();});
        span=s.count;setMinimumHeight(96);setMouseTracking(true);setFocusPolicy(Qt::ClickFocus);
        updateClipScroll();fitMovie();
        flagIcon.load("tools:images/sfm/timeline_bookmark.png");selectedIcon.load("tools:images/sfm/timeline_bookmark_selected.png");
        upper.load("tools:images/sfm/timeline_upper_playhead.png");
        lower.load("tools:images/sfm/timeline_lower_playhead.png");
    }
    void transformAxis(Motion *m,int channel){
        if(!m || !m->animated){graph.bind(0,0);setCurve(0);return;}
        bool changed=graph.motion!=m || graph.axis!=channel%3 || curve!=&graph.display;
        if(changed){
            graph.bind(m,channel);curve=&graph.display;clearKeys();rows.clear();
        }else syncSelection();
        if(mode!=2 && !drag && !multi()){
            float lo=curve->keys.isEmpty()?curve->neutral:curve->keys.constBegin().value(),hi=lo;
            for(float v:curve->keys){lo=qMin(lo,v);hi=qMax(hi,v);}
            if(m->log.below){
                for(int t:layerTicks(m->log,curve->keys,curve->time(first),curve->time(last))){
                    float v=curve->sample(t);lo=qMin(lo,v);hi=qMax(hi,v);
                }
            }
            float room=qMax(m->rotation?12.f:5.f,(hi-lo)*.15f);
            if(changed || lo<low || hi>high){low=lo-room;high=hi+room;}
        }
        update();
    }
    void setCurve(Curve *c){
        if(curve==c){syncSelection();return;}
        curve=c;clearKeys();rows.clear();
        if(mode==2){update();return;}
        low=0;high=1;
        if(c && !c->attribute.isEmpty()){low=c->sliderLow;high=c->sliderHigh;}
        if(c)for(auto v:c->keys){low=qMin(low,v);high=qMax(high,v);}
        update();
    }
    void newShot(bool previewChange=false){
        if(viewPreview>=0)endViewPreview(false);
        endMotionPreview();
        if(!previewChange){cancelRunningSelection();cancelClipGesture();}
        if(!previewChange || mode || bookmarkRenderFrame()<0)dragMark=-1;
        cancelTimeDrag();Floating::reset();clearGraphNumber();clearGraphIsolation();displayedRows.clear();graphRanges.clear();clearKeys();rows.clear();range();}
    // GetTimeHelper_165ad0: Clip, Motion and Graph share one time view. Only
    // an explicit Frame command or a new movie re-ranges it, not a mode or
    // shot change.
    void setMode(int value){
        if(mode==value)return;
        if(viewPreview>=0)endViewPreview(false);
        cancelRunningSelection();
        graphBindings.reset();motionBindings.reset();clipBindings.reset();motionWheelRemainder=0;
        cancelClipGesture();
        const bool wasFitted=movieFitted();
        cancelTimeDrag();Floating::finish(*history);
        dragMark=-1;selectedMark.clear();
        if(mode==1){endMotionPreview();panning=Qt::NoButton;scrubbing=false;unsetCursor();}
        mode=value;setMinimumHeight(mode?120:96);clearKeys();rows.clear();
        clearGraphNumber();clearGraphIsolation();displayedRows.clear();graphRanges.clear();
        if(mode==1 && curve!=&graph.display){auto active=curve;curve=nullptr;setCurve(active);}
        updateClipScroll();
        // The strip width differs per editor; keep an untouched movie fit's margins.
        if(wasFitted)fitMovie();
        setFocus();update();
    }
    // CQMotionEditor frame (motion_editor_c4 159): SetTimeRange(..,width,30).
    void fitShot(){setTimeRange(first,last+1,30);update();}
    int graphNewKeyMode()const{return newKeyMode;}
    void setNewKeyMode(int m){
        if(m<0 || m>3)m=0;
        if(newKeyMode==m)return;
        newKeyMode=m;
        emit newKeyModeChanged(m);
        update();
    }
    int graphPasteMode()const{return pasteMode;}
    void setPasteMode(int m){
        if(m<0 || m>2)m=2;
        if(pasteMode==m)return;
        pasteMode=m;
    }
    bool graphPasteConnect()const{return pasteConnect;}
    void setPasteConnect(bool v){
        if(pasteConnect==v)return;
        pasteConnect=v;
    }
    QString layerInterpolationName(int code,int width)const{return interpolationName(code,width==1?0:width==3?1:2);}
    QAction *automaticGraphFlatten=nullptr;
    bool graphToolbarShown()const{return graphToolbar;}
    void setGraphToolbarShown(bool v){
        if(graphToolbar==v)return;
        graphToolbar=v;
        emit graphToolbarChanged(v);
    }
    bool graphOutlinerShown()const{return graphOutliner;}
    void setGraphOutlinerShown(bool v){
        if(graphOutliner==v)return;
        graphOutliner=v;
        emit graphOutlinerChanged(v);update();
    }
    void addKey(){
        if(!curve || mode!=2 || drag || box)return;
        syncSelection();
        if(multi()){insertRows();return;}
        GraphChange edit;
        if(!prepareKeyInsertion(edit,curve->time(s.frame))){
            graphNotice(tr("Cannot add a key within this control's range."));return;
        }
        handleSelection.clear();
        applyKeys(edit);
    }
    bool hasGraphSelection()const{return mode==2 && curve && selectedCount()>0;}
    void deleteKey(bool remove=false){
        if(!curve || mode!=2 || drag || box)return;
        syncSelection();
        if(!selectedCount())return;
        if(multi()){eraseRows(remove);return;}
        GraphChange edit;
        if(!prepareKeyDeletion(edit,remove)){
            graphNotice(tr("Keep a key on the log or choose a smaller range of valid values."));return;
        }
        handleSelection.clear();tangentCache.clear();
        applyKeys(edit);
    }
    void shapeGraph(int i,bool free=false){
        deferTangents=free && graphOffset;
        activeShape=i==Reevaluate?-1:i;
        shapeKeys(i);
        activeShape=-1;deferTangents=false;
    }
    void frameGraph(){if(mode==2 && curve){syncSelection();frameKeys();}}
    static Samples sliderTransform(const MotionControlGrid &grid,const TransformGraph &axis,float value){
        // Keep the full pose, including supporting keys outside the selection.
        auto next=grid.poses;
        for(auto &k:next){
            if(k.tick<grid.edge[0] || k.tick>grid.edge[3])continue;
            float w=motionWeight(k.tick,grid.edge);
            if(w<=0)continue;
            float from=axis.component(k),delta=value-from;
            if(axis.motion->rotation)delta-=360.f*float(std::round(delta/360.));
            if(delta!=0)axis.setComponent(k,from+w*delta);
        }
        return next;
    }
    static Keys sliderScalar(const MotionControlGrid &grid,float value){
        Keys next=grid.keys;
        for(auto it=next.lowerBound(grid.edge[0]);it!=next.end() && it.key()<=grid.edge[3];++it){
            float w=motionWeight(it.key(),grid.edge);
            if(w>0)it.value()+=w*(value-it.value());
        }
        return next;
    }
    // Replay against the restored logs, independent of the currently displayed
    // control. Only the target and requested value belong to the gesture.
    static bool replaySlider(const QString &id,int axis,float value,const QString &overrideKey,const int *bounds,int &budget){
        MotionControlGrid grid;
        if(axis>=0){
            auto m=motions.find(id);
            if(m==motions.end() || !m->animated || !m->active ||
               !m->active(m->log,bounds[0]) || !m->active(m->log,bounds[3]))return false;
            auto target=transforms.constFind(m->target);
            if(target==transforms.constEnd() || target->shot!=s.shotId)return false;
            TransformGraph projection;
            projection.bind(&m.value(),axis);
            if(!grid.prepare(&projection.display,bounds,budget,true,&projection))return false;
            auto next=sliderTransform(grid,projection,value);
            // Reuse the same per-axis mask handling as the non-floating edit.
            if(next!=grid.poses)TransformCommand(&m.value(),next,0,&grid.mask).redo();
            return true;
        }
        auto c=curveFor(id);
        if(!c || c->shot!=s.shotId || !grid.prepare(c,bounds,budget,true))return false;
        auto next=sliderScalar(grid,value);
        if(next==grid.keys)return true;
        for(float v:next)if(!validLensSample(c,c->attribute,v))return false;
        ::setMask(id,grid.mask);c->apply(next);
        if(!overrideKey.isEmpty() && s.edits.remove(overrideKey))++s.revision;
        return true;
    }
    void setValue(float value,int gesture){
        if(!curve)return;
        if(mode==2){
            // SetKeysForChannels (0xc4850) records "Add keys to curves".
            const QString title=tr("Add keys to curves");
            if(keySliderRows(value,gesture,title))return;
            Keys next=curve->keys;
            selectOne(curve->time(s.frame));next[key]=value;
            commit(next,gesture,nullptr,nullptr,&title);return;
        }
        if(mode!=1 || !qIsFinite(value))return;
        bool pose=curve==&graph.display;
        if(pose && (!graph.motion || !graph.motion->animated))return;
        QString id=pose?graph.motion->id:curve->id;
        int axis=pose?graph.axis:-1;
        bool dragging=gesture && gesture==sliderDrag;
        int bounds[6];if(!motionSelection(bounds))return;
        if(id.isEmpty())return;
        if(dragging){
            if(sliderGrid.id!=id || sliderGrid.axis!=axis)return;
            int edge[4];
            if(!motionLayerEdges(curve->b,bounds,edge))return;
            for(int i=0;i<4;++i)if(sliderGrid.edge[i]!=edge[i])return;
        }
        QString overrideKey;
        if(!pose){
            if(curve->model!=-1)overrideKey=curve->flex();
            if(!curve->camera.isEmpty() && curve->camera==cameraGroups.value(s.uid(s.shotId)).selected){
                if(curve->attribute=="fieldofview")overrideKey=lensKey("fov");
                if(curve->attribute=="tonemapscale")overrideKey=lensKey("tone");
            }
        }
        QString title=pose?(graph.motion->rotation?tr("Rotate"):tr("Move")):tr("Edit %1").arg(curve->name);
        if(floatingPush(*history,gesture,title,QStringList()<<id,
                [id,axis,value,overrideKey](const int *range,int &budget){
                    return replaySlider(id,axis,value,overrideKey,range,budget);
                })){
            emit editing();
            if(pose)graph.sync();
            update();return;
        }
        MotionControlGrid once;
        if(!dragging && !prepareSlider(once))return;
        const auto &grid=dragging?sliderGrid:once;
        if(pose){
            auto m=graph.motion;
            auto next=sliderTransform(grid,graph,value);
            bool restore=next==grid.poses;
            if(restore && !dragging)return;
            if(restore)next=sliderPoses;
            const auto &mask=restore?sliderMask:grid.mask;
            if(next==m->keys && mask==generatedTicks.value(m->id))return;
            emit editing();
            history->push(new TransformCommand(m,next,gesture,&mask));
            graph.sync();update();
            return;
        }
        auto next=sliderScalar(grid,value);
        if(next==grid.keys){
            if(dragging)commit(sliderKeys,gesture,nullptr,&sliderMask);
        }else commit(next,gesture,nullptr,&grid.mask);
    }
    int sliderDrag=0;
    MotionControlGrid sliderGrid;
    Keys sliderKeys;
    Samples sliderPoses;
    SampleMask sliderMask;
    bool prepareSlider(MotionControlGrid &grid){
        int bounds[6],budget=2500000;
        if(!curve || !motionSelection(bounds))return false;
        if(!grid.prepare(curve,bounds,budget,true,curve==&graph.display?&graph:nullptr)){
            graphNotice(tr("Cannot sample this channel. Try a shorter time selection."));
            return false;
        }
        return true;
    }
    void beginSlider(){
        endSlider();sliderDrag=nextGesture();
        if(mode!=1)return;
        if(!prepareSlider(sliderGrid)){sliderGrid=MotionControlGrid();return;}
        if(curve==&graph.display)sliderPoses=graph.motion->keys;
        else sliderKeys=curve->keys;
        sliderMask=generatedTicks.value(sliderGrid.id);
    }
    void endSlider(){
        sliderDrag=0;sliderGrid=MotionControlGrid();
        sliderKeys.clear();sliderPoses.clear();sliderMask.clear();
    }
    void resetSelection(){
        MotionRange all;
        all.relative=motionDefaults.selection.relative;all.enabled=motionDefaults.selection.enabled;
        commitTimeSelection(all,tr("Select All Time"));
    }
    void resetCurve(){
        if(!curve)return;
        clearKeys();
        QStringList ids;
        if(curve==&graph.display){
            for(int a=0;a<3;++a)ids<<graphAxisId(graph.motion->id,a);
        }else ids<<curve->id;
        bool group=false;
        for(const auto &id:ids)if(graphTangentState.value(id)!=originalTangents.value(id)){
            if(!group){emit editing();history->beginMacro(tr("Restore original curve"));group=true;}
            history->push(new TangentCommand(id,originalTangents.value(id)));
        }
        if(curve==&graph.display){
            auto m=graph.motion;
            auto mask=originalTicks.value(m->id);
            if(m->keys!=m->base || maskChanged(m->id)){
                SampleMask axes[3];
                for(int a=0;a<3;++a)axes[a]=originalTicks.value(graphAxisId(m->id,a),mask);
                emit editing();history->push(new TransformCommand(m,m->base,0,&mask,axes));
            }
        }else{
            auto mask=originalTicks.value(curve->id);
            commit(curve->base,0,nullptr,&mask);
        }
        if(group)history->endMacro();
        syncSelection();update();
    }
    void clipView(int &firstFrame,int &widthFrames)const{
        firstFrame=left;widthFrames=movieFitted()?0:span;
    }
    void resumeClipView(int firstFrame,int widthFrames,const QString &selection){
        // CQTimeHelper is one view for all three editors, so the saved range
        // applies in any mode. No saved width means the movie fit.
        if(widthFrames>0){span=boundSpan(widthFrames);left=boundLeft(firstFrame,span);}
        else fitMovie();
        QString current=selection;
        if(current.isEmpty() && !insideClip())for(const auto &c:s.clips)
            if(!c.lane && c.begin<=s.frame && s.frame<c.end){current=c.id;break;}
        setClipIds({current});
        lastHeadFrame=s.frame;
        if(mode)reveal();
        else{restoredClipFrame=s.frame;update();}
    }
    void presentFrame(bool changed){
        if(!mode)updateClipScroll();
        if(scrubbing || panning || stripDrag || dragMark>=0 || dragClip>=0 || auxDrag || drag || box || !changed){
            lastHeadFrame=s.frame;update();return;
        }
        if(!mode){
            if(s.frame!=restoredClipFrame)restoredClipFrame=-1;
            if(restoredClipFrame==s.frame){lastHeadFrame=s.frame;update();return;}
        }
        // Re-rendering the same time must leave a panned/framed view alone.
        // During a graph gesture even preview seeks keep the original axis.
        if(mode==2 && (graphToolActive() || lastHeadFrame==s.frame)){lastHeadFrame=s.frame;update();}
        else reveal();
    }
    void reveal(){
        const int previous=lastHeadFrame;lastHeadFrame=s.frame;
        if(!scrubbing && !panning && !stripDrag && dragMark<0 && dragClip<0 && !auxDrag && !drag && !box){
            // CQTimeHelper::OnTimeChanged (timehelper_r7 61-81): a locked head or
            // a time outside the view shifts the offset by the head delta, so
            // the head keeps its previous screen position.
            const bool outside=s.frame<left || s.frame>=left+span;
            const bool held=headLocked();
            if(previous>=0 && (held || outside))left=boundLeft(double(left)+s.frame-previous,span);
            // Qt fallback: an unlocked head that was off-screen too is shown.
            if(!held && (s.frame<left || s.frame>=left+span))left=boundLeft(s.frame-span/3.,span);
        }
        update();
    }
    // ScaleAboutTime_1657d0 clamps only seconds per pixel (0.00001..10) and
    // never binds the offset to the movie. The Qt view is frame based, so one
    // frame is the narrowest span; the widest is 10 s/px (at least 2000 px,
    // capped at 40000 s to keep tick math in range), and the offset may run
    // one widest span past either movie end.
    int maxTimeSpan()const{
        const double fps=s.fps>0 && qIsFinite(s.fps)?s.fps:24.;
        return int(qBound(1.,fps*qMin(10.*qMax(timeWidth(),2000),40000.),1.e7));
    }
    int boundSpan(double frames)const{
        return int(qBound(1.,qIsFinite(frames)?std::round(frames):1.,double(maxTimeSpan())));
    }
    int boundLeft(double frame,int size)const{
        const double room=maxTimeSpan();
        return int(qBound(-room,qIsFinite(frame)?std::round(frame):0.,qMax(0,s.count)+room-size));
    }
    // SetTimeRange_165700(tStart,tEnd,width,margin): a..b fills the strip
    // with margin pixels left over at each edge.
    void setTimeRange(double a,double b,int margin){
        const int w=timeWidth();
        if(!(b>a))return;
        if(w-2*margin<=0)margin=0;
        const double perPixel=(b-a)/(w-2*margin);
        span=boundSpan(perPixel*w);
        left=boundLeft(a-margin*double(span)/w,span);
    }
    // SlotMovieDocChanged_a0e289 fits the movie 30 pixels inside each edge.
    // The fit is redone on resize until the user changes the view.
    int fitLeft=INT_MIN,fitSpan=0;
    bool movieFitted()const{return left==fitLeft && span==fitSpan;}
    void fitMovie(){setTimeRange(0,qMax(1,s.count),30);fitLeft=left;fitSpan=span;update();}
    // EnsureTimeVisible_1658a0: a head within margin pixels of either edge,
    // or outside the view, is pulled margin pixels inside; the far edge holds.
    // x64: a fitted view holds for heads inside the movie, the whole-frame
    // rounding of setTimeRange is allowed as slack, and a head outside the
    // view pans it (span kept) instead of re-ranging, so one click never zooms.
    void ensureFrameVisible(int frame,int margin){
        const int w=timeWidth();
        if(w-2*margin<=0 || span<=0)return;
        if(movieFitted() && frame>=0 && frame<=s.count)return;
        const int slack=qMax(1,int(std::ceil(double(w)/span)));
        const int px=x(frame),lo=timeOrigin()+margin,hi=timeOrigin()+w-margin;
        const double inset=margin*double(span)/w;
        if(frame<left)left=boundLeft(frame-inset,span);
        else if(frame>=left+span)left=boundLeft(frame-span+inset,span);
        else if(px<lo-slack)setTimeRange(frame,frameAtPixel(hi),margin);
        else if(px>hi+slack)setTimeRange(frameAtPixel(lo),frame,margin);
        else return;
        lastHeadFrame=s.frame;update();
    }
    void zoom(double scale,int anchor){
        int size=boundSpan(span*scale);
        left=boundLeft(anchor-(anchor-left)*double(size)/span,size);
        span=size;update();
    }
signals:
    void graphToolPicked(int);
    void motionFalloffPicked(int,int);
    void motionAttached(bool);
    void writeModeChanged(int);
    void graphEntryChanged();
    void newKeyModeChanged(int);
    void graphToggleRequested(int);
    void graphToolbarChanged(bool);
    void graphOutlinerChanged(bool);
    void graphRowsChanged();
    void logLayer(QString,bool);
    void editLowerLayers(QString);
    void flattenLayers(QStringList,int);
    void enableKeyCurves(QString);
    void playbackRange(int,int);
    void bookmarkList();
    void bookmarkSets();
    void addSoundAt(int,int);
    void narrate(int);
    void soundProperties(int);
    void speechClip(int);
    void shotProperties(int);
    void inspectClip(int);
    void splitAt(int);
    void structureClip(int index,int op);
    void pasteClipHere(int lane,int frame);
    void seek(int);
    void deleteSelectedMotion(bool);
    void motionMarksAttached(bool);
    void motionTiming(int);
    void soundwaveChanged(bool);
    void sampleOperation(int);
    void filterSamples(bool);
    void copySelectedMotion();
    void pasteSelectedMotion();
    void editing();
protected:
#include "clip_bin_drop.inl"
    void resizeEvent(QResizeEvent *event)override{
        updateClipScroll();QWidget::resizeEvent(event);
        if(movieFitted())fitMovie();
        if(geometryChanged)geometryChanged();
    }
    void moveEvent(QMoveEvent *event)override{
        QWidget::moveEvent(event);
        if(geometryChanged)geometryChanged();
    }
    void leaveEvent(QEvent *event)override{
        endMotionPreview();infinityHighlight(0);
        if(dragClip<0 && !auxDrag){hookHoverModifiers(false);showHitStatus(QString());}
        QWidget::leaveEvent(event);
    }
    bool event(QEvent *e)override{
        if(e->type()==QEvent::UngrabMouse){cancelClipGesture();cancelTimeDrag();cancelHeaderDrag();}
        if(!mode && e->type()==QEvent::ToolTip){
            if(!showToolTips){
                QToolTip::hideText();
                e->ignore();
                return true;
            }
            auto help=static_cast<QHelpEvent*>(e);
            const int index=clipAt(help->pos());
            if(index>=0 && !s.clips[index].lane){
                const auto text=clipFrameAlignment(s.clips[index]);
                if(!text.isEmpty()){QToolTip::showText(help->globalPos(),text,this);return true;}
            }
        }
        if(!mode && e->type()==QEvent::ShortcutOverride && clipBindings.route(static_cast<QKeyEvent*>(e)))return true;
        if(mode==1 && e->type()==QEvent::ShortcutOverride && motionShortcut(static_cast<QKeyEvent*>(e),true)){
            e->accept();return true;
        }
        if(e->type()==QEvent::FocusOut){if(dragMark>=0){dragMark=-1;update();}graphBindings.reset();motionBindings.reset();clipBindings.reset();}
        if(mode==2 && e->type()==QEvent::ShortcutOverride && graphBindings.route(static_cast<QKeyEvent*>(e)))return true;
        return QWidget::event(e);
    }
    void mousePressEvent(QMouseEvent *e){
        endMotionPreview();
        if(timeDrag.active || graphToolPress(e))return;
        if(auxDrag || drag || box || panning || stripDrag || headerDrag.pending || dragMark>=0 || dragClip>=0 || (mode==1 && scrubbing))return;
        if(!scrubbing)headPressFrame=s.frame;
        if(e->button()==Qt::RightButton && headAction && e->y()>=height()-19 && qAbs(e->x()-x(s.frame))<=10){
            QMenu menu;menu.addSection(tr("Head"));menu.addAction(headAction);
            // SlotTs13_3637e0: Lock Head is disabled while the record state
            // overrides the head lock (Motion/Graph Editor, AS_RECORD and
            // AS_CURVEEDIT), and its text follows IsHeadLocked_a05e0, which is
            // false under that override. The shared action is restored after.
            const bool overridden=mode!=0;
            headAction->setEnabled(!overridden);
            headAction->setText(locked && !overridden?tr("Unlock Head"):tr("Lock Head"));
            addRulerMenu(menu,true);
            menu.exec(e->globalPos());
            if(headAction){headAction->setEnabled(true);headAction->setText(locked?tr("Unlock Head"):tr("Lock Head"));}
            return;
        }
        if(e->button()==Qt::MiddleButton){startTimelinePan(e);return;}
        if(e->button()==Qt::RightButton){
            if(!mode && e->y()>=clipBottom()){rulerMenu(e->globalPos(),true);return;}
            if(mode==2 && (!graphCanvas(e->y()) || e->x()<gut()) &&
               (e->x()<rulerLeft(e->y()) || e->y()>=motionBookmarkHeight)){
                rulerMenu(e->globalPos(),e->y()>=graphBottom());return;
            }
        }
        if(e->y()<(mode?motionBookmarkHeight:28) && e->x()>=rulerLeft(e->y())){
            int m=markHit(e->pos());
            if(e->button()==Qt::RightButton){
                if(m>=0)pressMark(m,e);
                markMenu(m,markMovieTime(e->x())*s.fps/10000.,e->globalPos());return;
            }
            if(m>=0 && e->button()==Qt::LeftButton){
                emit editing();pressMark(m,e);return;
            }
        }
        selectedMark.clear();
        if(!mode && e->y()>=clipTop() && e->y()<clipBottom()){
            if(insideClip() && e->y()>=picTop() && e->y()<filmTopY()){
                // StartFilmOperation 0x16a740 on the parent shot's handles.
                if(const int hit=e->button()==Qt::LeftButton?parentEdgeHit(e->pos(),e->modifiers()):0){
                    startParentEdge(hit,e);return;
                }
                if(e->button()==Qt::LeftButton)leaveShot();
                else if(e->button()==Qt::RightButton)shotHeaderMenu(e->globalPos());
                return;
            }
            if(e->button()==Qt::RightButton){
                const auto group=groupRowAt(e->y());
                if(!group.isNull() || (e->y()>=picTop() && e->y()<filmTopY())){
                    groupMenu(group,e->globalPos());return;
                }
            }
            if(e->button()==Qt::LeftButton){
                const bool shift=e->modifiers()&Qt::ShiftModifier;
                if(e->y()>=picTop() && e->y()<filmTopY() && e->x()>=gut()+5 && e->x()<gut()+14){
                    toggleGroupCollapsed(nullptr,shift);return;
                }
                for(const auto &r:laneRows()){
                    if(e->y()<r.top || e->y()>=r.top+r.h)continue;
                    if(r.lane<0){
                        if(e->x()>=gut()+5 && e->x()<gut()+14){toggleGroupCollapsed(&r,shift);return;}
                        if(e->x()>=gut()+14 && e->x()<gut()+36){toggleGroupMute(r.group);return;}
                        if(pressHeader(r,e->pos()))return;
                    }else if(e->y()<r.top+21){
                        if(e->x()>=gut()+30 && e->x()<gut()+43){toggleLaneCollapsed(r.lane,shift);return;}
                        if(e->x()>=gut()+43 && e->x()<gut()+60){toggleLaneSynch(r.lane,shift);return;}
                        if(e->x()>=gut()+59 && e->x()<gut()+81){toggleTrack(r.lane,false,shift);return;}
                        if(pressHeader(r,e->pos()))return;
                    }
                }
            }
            int top=0;
            const int lane=laneAt(e->y(),&top);
            if(lane>0 && s.tracks.value(lane).kind!=1){
                int n=auxAt(lane,top,e->pos());
                if(n>=0 && (e->button()==Qt::LeftButton || e->button()==Qt::RightButton)){
                    pressAux(e,lane,n,top);return;
                }
            }
            const int i=clipAt(e->pos());
            if(i<0 && e->x()>=gut()){setClipIds({});update();}
            if(i<0 && lane>=0 && e->button()==Qt::RightButton){
                gapMenu(lane,e->x(),e->globalPos());return;
            }
            if(i<0 && lane<0 && e->button()==Qt::RightButton){timelineAreaMenu(e->globalPos());return;}
            if(i>=0 && e->button()==Qt::RightButton){emit editing();clipMenu(i,e->globalPos());return;}
            if(i>=0 && e->button()==Qt::LeftButton){
                emit editing();action=hitAction(i,e->x(),e->modifiers());
                selectClipPress(i,action==MoveClip?e->modifiers():Qt::NoModifier);
                dragClip=i;clipX=e->x();clipY=e->y();clipPressLeft=left;
                trackDrag=false;dropLane=-1;preview.clear();clipSnapText.clear();clipSnapCandidates.clear();
                reorder=action==MoveClip && !s.clips[i].lane && (e->modifiers()&Qt::ShiftModifier);
                chooseEdgeMode(e->modifiers());
                if(action!=MoveClip)setEdgeCursor();
                update();return;
            }
            // mousePressEvent 0x188e40: W selects clips to the right,
            // otherwise PressInTrack 0x16b310 starts a film strip drag.
            if(i<0 && lane>=0 && e->button()==Qt::LeftButton && e->x()>=gut()){
                if(selectRightKeyHeld())selectClipsRight(e->x(),lane,e->modifiers()&Qt::ShiftModifier);
                else startFilmStrip(e->x());
                return;
            }
        }
        if(mode==2 && e->y()>=graphBottom()){
            if(e->button()==Qt::LeftButton && e->x()>=rulerLeft(e->y())){
                if(qAbs(e->x()-x(s.frame))<10){scrubbing=true;emit seek(at(e->x()));}
                else{startTimelinePan(e);setCursor(Qt::SizeHorCursor);}
            }
            return;
        }
        if(mode==2 && graphCanvas(e->y()) && e->x()>=gut()){
            if(curve && (e->button()==Qt::LeftButton || e->button()==Qt::RightButton)){pressKeys(e);return;}
            if(!curve && e->button()==Qt::RightButton){keyMenu(e->globalPos());return;}
        }
        if(mode==1 && !motionCanvas(e->y())){
            pressMotionRuler(e);return;
        }
        if(mode==1){
            if(e->button()==Qt::RightButton && (e->modifiers()&Qt::ShiftModifier))startTimeDrag(e);
            else if(e->button()==Qt::RightButton)timeSelectionMenu(e->globalPos());
            else if(e->button()==Qt::LeftButton)startTimeDrag(e);
            return;
        }
        if(e->button()!=Qt::LeftButton || e->x()<rulerLeft(e->y()))return;
        scrubbing=true;emit seek(at(e->x()));
    }
    void mouseDoubleClickEvent(QMouseEvent *e){
        if(e->button()==Qt::LeftButton && e->x()>=rulerLeft(e->y()) && e->y()<(mode?motionBookmarkHeight:27)){
            scrubbing=false;dragMark=-1;int i=markHit(e->pos());
            setMark(i,i<0?markMovieTime(e->x())*s.fps/10000.:currentMarks()->exactFrame(currentMarks()->marks()[i].tick),true);return;
        }
        if(e->button()!=Qt::LeftButton || e->x()<gut() || e->y()<27)return;
        if(!mode){
            int top=0,lane=laneAt(e->y(),&top),n=auxAt(lane,top,e->pos());
            // CQTimelineTrackClipsView::mouseDoubleClickEvent returns early
            // for sound, FX and channel clips; only film clips open.
            if(n>=0){auxDrag=false;return;}
            int i=clipAt(e->pos());if(i>=0 && !s.clips.at(i).lane)enterShot(i);return;
        }
        if(mode==1){if(motionCanvas(e->y()))resetSelection();return;}
        if(curve && graphCanvas(e->y()))graphDoubleClick(e->position());
    }
    void mouseMoveEvent(QMouseEvent *e){
        // UpdateHover 0x187400 / 0x17b670: the status bar names the clip or
        // parent-shot hit under the pointer, or is cleared elsewhere.
        // A drag out of the editor can rebuild the document, so guard this.
        struct HoverText {QPointer<Timestrip> strip;QString text;~HoverText(){if(strip)strip->showHitStatus(text);}} hover{this,QString()};
        if(!mode){hoverModifiers=e->modifiers();hookHoverModifiers(true);}
        if(hoverFrame>=0 && (e->buttons() || !(e->modifiers()&Qt::ShiftModifier) || !motionCanvas(e->y())))endMotionPreview();
        if(timeDrag.active){previewTimeDrag(e);return;}
        if(auxDrag){
            moveAux(e->x(),e->y(),e->modifiers());
            // GetDescription 0x1983b0 names an active effects or channel drag.
            if(auxDrag && auxMoved && !trackDrag)hover.text=auxLabel();
            return;
        }
        if(graphToolMove(e))return;
        if(dragMark>=0){
            previewMark(e->x());return;
        }
        if(mode==2 && curve && (drag || box)){moveKeys(e);return;}
        if(stripDrag){moveFilmStrip(e->x());return;}
        if(moveHeader(e))return;
        int hitMark=markHit(e->pos());
        if(hitMark>=0 && dragClip<0 && !panning && !scrubbing){
            if(mode==1)infinityHighlight(0);
            auto &mark=currentMarks()->marks()[hitMark];
            setToolTip(tr("Frame %1   %2\n%3").arg(currentMarks()->frameText(mark.tick),mark.name,mark.note).trimmed());setCursor(Qt::PointingHandCursor);return;
        }
        if(panning){
            int target=panLeft+qRound((anchor-e->x())*double(span)/timeWidth());
            left=boundLeft(target,span);
            update();return;
        }
        if(dragClip>=s.clips.size())cancelClipGesture();
        if(dragClip>=0){
            bool vertical=s.clips[dragClip].lane && (e->modifiers()&Qt::ShiftModifier) && qAbs(e->y()-clipY)>=3;
            if(!clipDragged && !vertical && qAbs(e->x()-clipX)<3)return;
            clipDragged=true;
            if(dragClipsOut(e))return;
            updateClipGesture(e->pos(),e->modifiers());
            // An active operation supplies the status text (GetDescription).
            if(dragClip>=0 && !trackDrag && !reorder && (trimMode || parentEdge || dragHitCode()))hover.text=edgeStatusText();
            update();return;
        }
        if(scrubbing){emit seek(at(e->x()));return;}
        if(mode==1){
            hoverMotion(e);return;
        }
        if(mode==2 && !graphCanvas(e->y())){
            bool bottom=e->y()>=graphBottom();
            bool pan=bottom && qAbs(e->x()-x(s.frame))>=10;
            setCursor(pan?Qt::SizeHorCursor:Qt::ArrowCursor);
            auto time=rulerText(at(e->x()),bottom);
            setToolTip(pan?tr("%1   Drag to pan the timeline.").arg(time):time);return;
        }
        if(mode==2 && curve && graphCanvas(e->y())){
            int t;
            if(hitTangent(e->pos()).side){
                setCursor(Qt::CrossCursor);setToolTip(tr("Drag the handle. Ctrl separates the two sides. Shift locks one axis."));return;
            }
            if(multi()){
                if(auto c=rowAt(e->pos(),t)){
                    setCursor(Qt::SizeAllCursor);
                    setToolTip(tr("%1    Frame %2    Value %3").arg(c->name).arg(c->frame(t),0,'f',3).arg(c->keys.value(t),0,'g',7)+interpolationTip(c,t));return;
                }
            }
            if(!multi() && nearestKey(e->pos(),t)){
                setCursor(Qt::SizeAllCursor);
                setToolTip(tr("Frame %1     Value %2").arg(curve->frame(t),0,'f',3).arg(curve->keys.value(t),0,'g',7)+interpolationTip(curve,t));return;
            }
        }
        if(!mode && e->y()>=clipTop() && e->y()<clipBottom()){
            int i=clipAt(e->pos());
            if(i>=0){
                const auto &c=s.clips[i];
                EditKind kind=hitAction(i,e->x(),e->modifiers());
                // InitCursors 0x172000: the cursor shows the trim mode the
                // current modifiers select (GetClipHitDescription 0x198350).
                const int hit=clipHitMode(c,kind,e->modifiers());
                setCursor(hit?timelineCursor(hit):QCursor(Qt::OpenHandCursor));
                hover.text=clipHitText(hit,!c.lane,e->modifiers());
                setToolTip(QString("%1   %2 - %3\n%4").arg(c.name,s.time(c.begin),s.time(c.end-1),
                    c.lane?(c.note.isEmpty()?QString():c.note+"\n")+tr("Volume %1%   Fade in %2 ms   Fade out %3 ms\nDrag to move. Shift-drag to change tracks. Ctrl+Shift-drag the body to slip, Alt+Shift to slide, Ctrl+Alt+Shift to scale around the playhead. Ctrl+Alt+Shift-drag an edge to stretch. Right-click for properties.")
                        .arg(c.mix.gain*100,0,'f',1).arg(c.mix.fadeIn/10.).arg(c.mix.fadeOut/10.):c.note.isEmpty()?tr("Drag an edge to ripple. Shift trims, Alt trims the opposite end, Ctrl moves adjoining shots, Ctrl+Alt+Shift stretches. Drag the cut between two touching shots to roll it; Alt, Ctrl or Ctrl+Alt holds one side's media. Shift-drag the body to reorder, Ctrl+Shift to slip, Alt+Shift to slide, Ctrl+Alt+Shift to scale around the playhead."):c.note));
                return;
            }
            if(e->y()>=picTop() && e->y()<filmTopY()){
                if(const int hit=parentEdgeHit(e->pos(),e->modifiers())){
                    setCursor(timelineCursor(hit));
                    hover.text=parentHitText(hit);
                    setToolTip(tr("%1\nDrag to trim this shot. Ctrl-drag moves the shot.").arg(hover.text));
                    return;
                }
                setCursor(Qt::ArrowCursor);
                setToolTip(insideClip()?tr("Return to the parent clip (U)\nRight-click to seek in source frames or edit this shot's bookmarks."):tr("Collapse or expand Picture. Shift-click the arrow to apply to all track groups."));
                return;
            }
            int top=0;
            const int lane=laneAt(e->y(),&top);
            int aux=auxAt(lane,top,e->pos());
            if(aux>=0){
                const auto &c=s.tracks.constFind(lane)->elements[aux];
                const auto r=auxRect(c,top,c.state);
                // Same edge zones as pressAux; the cursor follows the modifiers.
                const int edge=qMin(5,r.width()/3);
                const EditKind kind=e->x()<r.left()+edge?TrimStart:e->x()>r.right()-edge?TrimEnd:
                    auxBodyAction(e->modifiers());
                const int hit=clipHitMode(c,kind,e->modifiers());
                setCursor(hit?timelineCursor(hit):QCursor(Qt::OpenHandCursor));
                hover.text=clipHitText(hit,false,e->modifiers());
                if(!c.triggerId.isEmpty()){
                    setToolTip(tr("Command trigger (%1)\n%2").arg(c.armed?tr("enabled"):tr("disabled"),QString::fromUtf8(c.triggerText)));return;
                }
                setToolTip(tr("%1  (%2)\nDrag to move. Drag an edge to trim. Ctrl+Shift-drag to slip, Ctrl+Alt+Shift to scale around the playhead.").arg(c.name,c.clipType)+(c.note.isEmpty()?QString():"\n"+c.note));return;
            }
            if(lane>=0){
                const auto rows=laneRows();
                for(const auto &r:rows)if(r.lane==lane && e->y()>=r.top && e->y()<r.top+21){
                    const int count=laneClipCount(lane);
                    setCursor(Qt::ArrowCursor);
                    setToolTip(tr("%1 - [%2 %3]. The lock toggles track sync, the checkbox mutes the track, and the arrow collapses it. Shift-scroll to see more tracks.")
                        .arg(s.tracks.value(lane).name).arg(count).arg(count==1?tr("item"):tr("items")));
                    return;
                }
                // UpdateHover 0x187400: open hand over empty track space,
                // the select-after cursors while W is held.
                if(e->x()>=gut()){
                    const bool w=selectRightKeyHeld(),trackOnly=e->modifiers()&Qt::ShiftModifier;
                    setCursor(w?selectRightCursor(trackOnly):QCursor(Qt::OpenHandCursor));
                    setToolTip(w?(trackOnly?tr("Click to select the clips on this track from here."):tr("Click to select the clips in this track group from here.")):
                        tr("%1   Drag to slide the film strip under the head. Hold W and click to select later clips. Add Shift for this track only.").arg(s.time(at(e->x()))));
                    return;
                }
            }
            if(!groupRowAt(e->y()).isEmpty()){
                setCursor(Qt::ArrowCursor);
                setToolTip(tr("The arrow collapses the track group and the checkbox mutes it. Shift-click the arrow to apply to all groups."));
                return;
            }
        }
        setCursor(Qt::ArrowCursor);
        if(e->y()<28 || (!mode && e->y()>=clipBottom()))
            setToolTip(rulerText(at(e->x()),!mode && e->y()>=clipBottom()));
        else setToolTip(s.time(at(e->x())));
    }
    void mouseReleaseEvent(QMouseEvent *e){
        if(auxDrag){
            if(e->button()!=Qt::LeftButton)return;
            moveAux(e->x(),e->y(),e->modifiers());
            if(!auxDrag)return;
            if(trackDrag){
                const int lane=dropLane;
                const Clip *dragged=draggedAux();
                const Clip clip=dragged?*dragged:Clip();
                cancelClipGesture();
                // GetClips_192860: the move takes only the pressed track's
                // selected clips. moveTrackItems narrows the selection in
                // its step, so a refused move keeps it and undo restores it.
                if(dragged && lane>0 && transferAux)transferAux(clip,lane);
                return;
            }
            auxDrag=false;clipSnapText.clear();clipSnapCandidates.clear();unsetCursor();update();
            if(!auxMoved){
                const auto *clip=draggedAux();if(!clip)return;
                if(pendingToggle){auto ids=clipIds;ids.removeAll(clip->id);setClipIds(ids);}
                else if(pendingSingle)setClipIds({clip->id});
                // clipsview_r2g.cpp:100-127: a click on a clip only selects;
                // retail never moves the head from a clip body release.
            }else if((auxAction==MoveClip || auxAction==SlipMedia) && clipIds.size()>1){
                auto ticks=std::move(auxStarts);auxStarts.clear();
                if(!ticks.isEmpty() && batchAux){auxUndoLabel=auxDragUndoLabel();batchAux(auxAction==SlipMedia?"slip":"move",ticks,false);}
            }else if(changeAux){
                auxUndoLabel=auxDragUndoLabel();changeAux(auxLane,auxIndex,"timing",auxPreview,auxScale);
                if(auxAction==TrimStart || auxAction==TrimEnd)edgeHeadToPress(auxPress);
            }
            auxUndoLabel.clear();
            return;
        }
        if(timeDrag.active){if(e->button()==(timeDrag.right?Qt::RightButton:Qt::LeftButton))finishTimeDrag(e);return;}
        if(graphToolRelease(e))return;
        if(stripDrag){
            if(e->button()==Qt::LeftButton)finishFilmStrip(e->x());
            return;
        }
        if(releaseHeader(e))return;
        if(panning){
            if(e->button()==panning){panning=Qt::NoButton;unsetCursor();}
            return;
        }
        if(mode==2 && curve && (drag || box)){
            if(e->button()==Qt::LeftButton)finishKeys(e);
            return;
        }
        if(dragMark>=0){
            if(e->button()!=Qt::LeftButton)return;
            finishMark(e->x());return;
        }
        if(dragClip>=s.clips.size())cancelClipGesture();
        if(dragClip>=0){
            if(e->button()!=Qt::LeftButton)return;
            if(clipDragged && action==MoveClip && !s.clips[dragClip].lane && clipIds.size()==1 &&
               overMovieView && overMovieView(e->globalPosition().toPoint())){
                cancelClipGesture();runClipProperty(ClipBindings::SetActiveMovie);return;
            }
            if(clipDragged)updateClipGesture(e->pos(),e->modifiers());
            int i=dragClip;dragClip=-1;clipRippleScrolled=false;
            // The gesture is over: drop its trim cursor and status text
            // until the next hover pass describes what is under the pointer.
            unsetCursor();showHitStatus(QString());
            if(trackDrag){
                int lane=dropLane;trackDrag=false;dropLane=-1;unsetCursor();update();
                if(lane>0 && transferSounds)transferSounds(i,lane);
                return;
            }
            if(!clipDragged && parentEdge){
                // A click on a parent handle neither seeks nor selects.
                parentEdge=false;unsetCursor();
            }else if(!clipDragged){
                if(pendingToggle){auto ids=clipIds;ids.removeAll(s.clips[i].id);setClipIds(ids);}
                if(pendingSingle)setClipIds({s.clips[i].id});
                // Selection only, as retail mouseReleaseEvent (no JumpToTime).
            }else if(parentEdge){
                // OnMouseUp 0x195830: one history step for the whole drag.
                const QString label=edgeUndoLabel(i);
                parentEdge=false;unsetCursor();
                changeClips(preview,label);
            }else if((rippleEdge || trimScale>0) && preview.contains(i)){
                auto state=preview.value(i);auto label=edgeUndoLabel(i);
                preview.clear();update();
                if(commitEdge)commitEdge(i,state,trimScale,trimMode==8,label);
                if(edgeAction(action))edgeHeadToPress(clipX);
                return;
            }else{changeClips(preview,edgeUndoLabel(i));if(edgeAction(action))edgeHeadToPress(clipX);}
            preview.clear();update();
        }
        const bool scrubReleased=scrubbing && e->button()==Qt::LeftButton;
        // One head drag is one "Modify Head Time" step: the autofalloff
        // time selection change joins it, so one undo restores both.
        const bool headStep=scrubReleased && headTimeStep();
        const bool clean=headStep && history->isClean();
        if(headStep)history->beginMacro(tr("Modify Head Time"));
        if(scrubbing && mode==1){
            if(e->button()!=Qt::LeftButton)return;
            finishAutoFalloff();
        }
        if(headStep){
            auto *head=new HeadTimeCommand(this,headPressFrame,s.frame);
            history->push(head);history->endMacro();
            // A head-only step leaves the session unchanged: keep a saved
            // session clean, and let the step follow a later save point
            // (followClean). setClean is refused inside a macro.
            const QUndoCommand *step=history->command(history->index()-1);
            if(step && step->childCount()==1){head->keepsClean=true;if(clean)history->setClean();}
        }
        drag=0;initial.clear();scrubbing=false;
        // CQTimestripWidget::mouseReleaseEvent: EnsureTimeVisible(head,30).
        if(scrubReleased)ensureFrameVisible(s.frame,30);
        headPressFrame=-1;
    }
    // BeginHeadTimeOp_19b580 (beginmovekeysop_19b6c0.cpp:40-52) wraps a head
    // drag in "Modify Head Time". CMoveHeadTimelineOperation::Slot9
    // (hittomode_c7.cpp:77-83) keeps it only in the Motion and Graph
    // Editors, Slot10 drops a step that left the head in place, and
    // Undo/Redo JumpToTime under SetHeadLockOverwrite (lines 105-131).
    int headPressFrame=-1;
    // A step that leaves the session unchanged sits at index at, with the
    // clean point on one side of it. Once QUndoStack has crossed the step
    // (undo: step -1, redo: +1), move the clean point to the other side
    // so undoing or redoing back to the saved state still reads clean.
    static void followClean(QUndoStack *stack,int step){
        const int from=stack->index(),to=from+step;
        if(stack->cleanIndex()!=from)return;
        QTimer::singleShot(0,stack,[stack,from,to]{if(stack->index()==to && stack->cleanIndex()==from)stack->setClean();});
    }
    class HeadTimeCommand:public QUndoCommand {
        Timestrip *view;int before,after;bool pushed=false;
    public:
        bool keepsClean=false;
        HeadTimeCommand(Timestrip *v,int a,int b):view(v),before(a),after(b){setText(Timestrip::tr("Modify Head Time"));}
        void undo()override{if(keepsClean)followClean(view->history,-1);jump(before);}
        // The head is already at after when the step is pushed.
        void redo()override{if(pushed){if(keepsClean)followClean(view->history,1);jump(after);}pushed=true;}
        void jump(int frame){view->restoringHead=true;emit view->seek(frame);view->restoringHead=false;}
    };
    // An active F3 floating layer keeps no head step: its own
    // Floating::Edit already carries the head (commitTimeSelection), and
    // any other step on top would end the layer (Floating::indexChanged).
    bool headTimeStep()const{
        return (mode==1 || mode==2) && headPressFrame>=0 && headPressFrame!=s.frame && history && !Floating::active();
    }
    // In/out roll drags are a separate operation (Drag Film InOut Operation).
    static bool edgeAction(int kind){return kind==TrimStart || kind==TrimEnd;}
    // CDragClipEdgeOperation::OnMouseUp 0x190800 (onmouseup_c7.cpp:56-75):
    // when the edge drag leaves the head out of view, the head jumps to
    // the time under the press pixel, with no undo step.
    void edgeHeadToPress(int pressX){
        const int hx=x(s.frame);
        if(hx>timeOrigin() && hx<=timeOrigin()+timeWidth())return;
        edgeHeadSeeking=true;emit seek(at(pressX));edgeHeadSeeking=false;
    }
    void focusOutEvent(QFocusEvent *e){
        endMotionPreview();
        cancelClipGesture();
        finishFilmStrip(0,true);cancelHeaderDrag();
        extendMotionHold=false;cancelTimeDrag();graphToolCancel();
        if(mode==1 && panning){panning=Qt::NoButton;unsetCursor();}
        if(drag || box){chosenRows=beforeRows;picked=prior;handleSelection=previousHandles;stopKeys();}
        QWidget::focusOutEvent(e);
    }
    void keyReleaseEvent(QKeyEvent *e){
        if(motionModifier(e,false))return;
        if(e->key()==Qt::Key_Shift && !e->isAutoRepeat()){extendMotionHold=false;endMotionPreview();}
        QWidget::keyReleaseEvent(e);
    }
    void keyPressEvent(QKeyEvent *e){
        if(motionModifier(e,true))return;
        if(e->key()==Qt::Key_Shift && !e->isAutoRepeat()){
            extendMotionHold=false;
            if(mode==1 && QApplication::widgetAt(QCursor::pos())==this && !QApplication::mouseButtons())
                previewMotionAt(mapFromGlobal(QCursor::pos()));
        }
        if(mode==1 && motionShortcut(e,false))return;
        if(e->key()==Qt::Key_Escape && graphToolCancel())return;
        if(mode==2){
            if(e->key()==Qt::Key_Escape && (box || drag)){
                chosenRows=beforeRows;picked=prior;handleSelection=previousHandles;stopKeys();emit seek(startFrame);return;
            }
            if(graphBindings.route(e))return;
            if(e->key()==Qt::Key_Escape && dragMark<0){clearKeys();return;}
        }
        if(!mode){
            // Escape always cancels a gesture, even if Deselect All has been rebound.
            if(e->key()==Qt::Key_Escape && (dragMark>=0 || dragClip>=0 || auxDrag)){
                clipBindings.reset();runClipCommand(ClipBindings::Deselect);return;
            }
            if(clipBindings.route(e))return;
        }else{
            if(e->key()==Qt::Key_Escape && dragMark>=0){dragMark=-1;update();return;}
            if(e->key()==Qt::Key_Delete && !e->modifiers() && selectedIndex()>=0){if(!e->isAutoRepeat())removeMark(selectedIndex());return;}
        }
        QWidget::keyPressEvent(e);
    }
    void wheelEvent(QWheelEvent *e){
        if(motionWheel(e))return;
        if(graphToolWheel(e))return;
        if(!mode && (e->modifiers()&Qt::ControlModifier)){
            const int angle=e->angleDelta().y();
            const double steps=angle?angle/120.0:e->pixelDelta().y()/double(clipScroll->singleStep());
            scaleClipDisplay(e->position().toPoint(),steps);
        }else if(!mode && (e->position().x()<gut() || (e->modifiers()&Qt::ShiftModifier))){
            const int pixels=e->pixelDelta().y();
            const int delta=pixels?pixels:qRound(e->angleDelta().y()*clipScroll->singleStep()/120.0);
            clipScroll->setValue(clipScroll->value()-delta);
        }else{
            // editor_wheel_r10 80-84: ScaleAboutTime(pow(1.001,-delta),head).
            const int angle=e->angleDelta().y();
            const double delta=angle?angle:e->pixelDelta().y()*3.0;
            if(delta){zoomGraphTime(std::pow(1.001,-delta),true);update();}
        }
        e->accept();
    }
    void paintEvent(QPaintEvent*){
        noteKeySelection();
        if(mode==2)emit graphEntryChanged();
        QPainter p(this);
        if(mode==1){drawMotionEditor(p);return;}
        p.fillRect(rect(),QColor(43,43,43));

        if(!mode){
            // Retail rulers: an (80,80,80) tick strip top and bottom, each
            // separated by a 1 px black line.
            p.fillRect(0,0,width(),28,QColor(80,80,80));
            p.fillRect(0,28,width(),1,QColor(0,0,0));
            p.fillRect(0,height()-19,width(),1,QColor(0,0,0));
            p.fillRect(0,height()-18,width(),18,QColor(80,80,80));
        }else{
            p.fillRect(0,0,width(),graphTop(),QColor(80,80,80));
            p.fillRect(0,0,width(),motionBookmarkHeight,QColor(54,54,54));
            p.fillRect(0,motionBookmarkHeight,width(),1,QColor(0,0,0));
            p.fillRect(0,graphBottom(),width(),motionRulerHeight,QColor(80,80,80));
            // The read-out keeps the value-axis width; the strips run on
            // over the outliner column, as retail 0xd74d0 lays them out.
            p.fillRect(0,0,valueGutter,graphTop(),QColor(62,62,62));
            const auto time=rulerText(s.frame,false);
            p.save();
            auto font=p.font();
            if(p.fontMetrics().horizontalAdvance(time)>valueGutter-6){
                font.setPixelSize(qMax(8,(valueGutter-6)*p.fontMetrics().height()/p.fontMetrics().horizontalAdvance(time)-2));
                p.setFont(font);
            }
            p.setPen(QColor(205,205,205));p.drawText(QRect(2,0,valueGutter-4,graphTop()),Qt::AlignCenter,time);
            p.restore();
        }
        if(!mode){
            p.save();p.setClipRect(clipViewport());
            if(insideClip()){
                drawPictureHeader(p);
                p.setClipRect(clipViewport().adjusted(0,trackTop()-clipTop(),0,0));
            }
            drawLanes(p);drawClips(p);
            p.restore();
        }
        if(!mode){
            drawTimeTicks(p,0,28,false,QColor(140,155,175));
            drawTimeTicks(p,height()-18,18,true,QColor(140,155,175));
            drawClipDrag(p);drawHeaderDrag(p);
        }else{
            p.setClipRect(valueGutter,0,width()-valueGutter,height());
            drawTimeTicks(p,motionBookmarkHeight+1,motionRulerHeight,false,QColor(205,205,205));
            drawTimeTicks(p,graphBottom(),motionRulerHeight,true,QColor(205,205,205));
            drawGraph(p);
        }
        drawPlayheads(p);
        drawMarks(p);
        if(!mode)drawBinDrop(p);
    }
};
