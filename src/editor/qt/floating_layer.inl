// F3 modification layer. Keep the ordered operations, not a difference
// curve. Moving either outer handle can expose previously untouched motion.
// Snapshot maps share their contents until an operation changes a channel.
namespace Floating {
using MotionEdit::Snapshot;
struct Operation {
    FloatReplay replay;
    Timings times;
};
static MotionRange selection(){return strip->floatingRange();}
struct Layer {
    int shot=-1,head=-1;
    QStringList ids;
    QVector<Operation> edits;
    bool retime(const MotionRange &from,const MotionRange &to,int shift){
        Timing map;
        if(!MotionEdit::absolute(from,map.from) || !MotionEdit::absolute(to,map.to))return false;
        map.shift=shift;
        for(auto &op:edits)op.times.append(map);
        return true;
    }
    Snapshot base,result;
};
static Layer current;
static bool live=false;
static bool active(){return !current.edits.isEmpty() && strip && strip->mode==1 && current.shot==s.shotId;}
static int attachedHead(){
    auto &r=motionDefaults.selection;
    return active() && r.relative && (r.ticks[0]!=-INT_MAX || r.ticks[3]!=INT_MAX)?current.head:-1;
}
static void restore(){
    if(live){live=false;current.result.publish();}
}
static void reset(){
    restore();current=Layer();
    if(strip)strip->update();
}
static void notice(){
    QToolTip::showText(strip->mapToGlobal(QPoint(86,32)),QObject::tr(
        "Cannot replay all edits here. Try a smaller selection or finish the floating layer first."),strip);
}
static bool capture(Snapshot &dst,const QStringList &ids,const int *bounds){
    for(const auto &id:ids){
        MotionEdit::Channel c;
        if(!c.bind(id,bounds,true))return false;
        c.capture(dst);
    }
    return true;
}
static bool rebuild(const Layer &layer,Snapshot *output){
    int bounds[6],budget=2500000;
    if(!strip->motionSelection(bounds))return false;
    layer.base.publish();
    for(const auto &op:layer.edits){
        QScopedValueRollback<const Timings*> mapping(replaying,&op.times);
        if(!op.replay(bounds,budget) || budget<0)return false;
    }
    return !output || capture(*output,layer.ids,bounds);
}
static bool preview(bool retime,int shift){
    if(!active())return true;
    live=true;
    Layer next=current;
    if((!retime || next.retime(motionDefaults.selection,selection(),shift)) && rebuild(next,nullptr))return true;
    restore();return false;
}
// All changes to the floating stack have one owner in QUndoStack. A time
// edit carries its own undoable range/interpolator change along with it.
struct Edit:QUndoCommand {
    enum { CommandId=1776 };
    Layer before,after;
    Snapshot oldValues,newValues;
    QScopedPointer<QUndoCommand> selection;
    int gesture;
    Edit(const QString &label,const Layer &next,const Snapshot &a,const Snapshot &b,int id=0,QUndoCommand *range=nullptr):
        QUndoCommand(label),before(current),after(next),oldValues(a),newValues(b),selection(range),gesture(id){}
    int id()const override{return CommandId;}
    bool mergeWith(const QUndoCommand *cmd)override{
        auto e=static_cast<const Edit*>(cmd);
        if(!gesture || gesture!=e->gesture || e->selection)return false;
        after=e->after;newValues=e->newValues;return true;
    }
    void apply(const Layer &state,const Snapshot &values){
        current=state;live=false;
        if(!values.data.keys.isEmpty() || !values.data.poses.isEmpty())values.publish();
        if(!active())current=Layer();
        if(strip)strip->update();
    }
    void redo()override{if(selection)selection->redo();apply(after,newValues);}
    void undo()override{if(selection)selection->undo();apply(before,oldValues);}
};
static const Edit *top(const QUndoStack &history){
    auto cmd=history.index()?history.command(history.index()-1):nullptr;
    return cmd && cmd->id()==Edit::CommandId?static_cast<const Edit*>(cmd):nullptr;
}
static void indexChanged(const QUndoStack &history){
    // A destructive sample operation, structural command or document
    // reset ends replay. Never restore over an unrelated subsequent edit.
    if(!top(history) && !current.edits.isEmpty()){live=false;reset();}
}
// CIFMTool::AutoKeyBookmarks, round2f.cpp. Use the native source clock
// without snapping a subframe edge or replacing an existing note.
static MarkEdit *edgeBookmarks(){
    if(!autoKeyBookmarks || !strip || strip->mode!=1)return nullptr;
    auto track=strip->currentMarks();
    int edges[4];
    if(!track || !MotionEdit::absolute(selection(),edges))return nullptr;
    auto next=track->list;
    bool changed=false;
    for(int edge:edges){
        if(edge==-INT_MAX || edge==INT_MAX)continue;
        int local=track->host.convert(track->host,edge,false);
        auto &marks=next.ensure();
        if(std::any_of(marks.cbegin(),marks.cend(),[local](const Mark &m){return m.tick==local;}))continue;
        Mark m;m.id=QUuid::createUuid().toRfc4122();m.tick=local;
        marks.append(m);changed=true;
    }
    return changed?new MarkEdit(track,next,QObject::tr("Auto-key Bookmarks")):nullptr;
}
static void finish(QUndoStack &history,bool abort){
    if(!active())return;
    strip->cancelFloatingPreview();
    if(abort)history.push(new Edit(QObject::tr("Abort Floating Modification Layer"),{},current.result,current.base));
    else history.push(new Edit(QObject::tr("Finish Floating Modification Layer"),{},{},{},0,edgeBookmarks()));
}
static void change(QUndoStack &history,QUndoCommand *selection,bool retime,int shift){
    if(!active()){history.push(selection);return;}
    restore();
    Layer next=current;
    const auto from=motionDefaults.selection;
    selection->redo();
    if(retime && !next.retime(from,motionDefaults.selection,shift)){
        selection->undo();delete selection;notice();return;
    }
    next.head=s.frame;
    next.result=Snapshot();
    bool ok=rebuild(next,&next.result);
    selection->undo();
    if(!ok){
        current.result.publish();delete selection;notice();return;
    }
    history.push(new Edit(selection->text(),next,current.result,next.result,0,selection));
}
}
static bool floatingPush(QUndoStack &history,int gesture,const QString &title,const QStringList &ids,const FloatReplay &replay,const FaceState *prepared){
    using namespace Floating;
    if(!strip || strip->mode!=1 || (!enabled && !active() && !autoKeyBookmarks))return false;
    restore();
    int bounds[6];
    if(ids.isEmpty() || !strip->motionSelection(bounds))return true;
    auto previous=top(history);
    bool repeat=active() && gesture && previous && previous->gesture==gesture;
    Layer next=repeat?previous->before:active()?current:Layer();
    next.shot=s.shotId;next.head=s.frame;
    QStringList added;
    for(const auto &id:ids)if(!next.base.data.keys.contains(id) && !next.base.data.poses.contains(id))added.append(id);
    next.ids+=added;
    Snapshot oldValues,values;
    if(!capture(oldValues,ids,bounds)){notice();return true;}
    if(repeat && !prepared)previous->oldValues.publish();
    int budget=2500000;
    // Face sliders already evaluated both channels on their press-time
    // grid. Reuse this preview and cache only the deltas for future replay.
    if(repeat && prepared)next.base=current.base;
    bool ready=(repeat && prepared) || capture(next.base,added,bounds);
    if(ready && prepared)prepared->apply();
    else if(ready)ready=replay(bounds,budget);
    if(!ready || budget<0 || !capture(values,ids,bounds)){
        oldValues.publish();notice();return true;
    }
    if(values.data.keys==oldValues.data.keys && values.data.poses==oldValues.data.poses &&
       values.data.masks==oldValues.data.masks && values.data.overrides==oldValues.data.overrides)return true;
    if(!enabled && !active()){
        history.push(new Edit(title,{},oldValues,values,gesture,edgeBookmarks()));
        return true;
    }
    next.edits.append(Operation{replay,{}});
    if(!capture(next.result,ids,bounds)){oldValues.publish();notice();return true;}
    // Preserve the original snapshot on merge even when the slider has
    // returned all the way to its starting point.
    history.push(new Edit(title,next,oldValues,values,gesture));
    return true;
}
