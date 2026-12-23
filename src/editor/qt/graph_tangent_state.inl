    // Transient selection uses independent incoming and outgoing bits.
    // The key alone selects both sides for a tangent command.
    using HandleSelection=QMap<QString,QMap<int,int> >;
    HandleSelection handleSelection,previousHandles;
    int activeShape=-1;
    int selectedSides(int tick)const{
        return handleSelection.value(curve->id).value(tick,3);
    }
public:
    static int shapeId(int index){
        static const int ids[]={Linear,Flat,Spline,Stepped,Unified,Isometric,Weighted,Unweighted};
        return ids[index];
    }
    static QString shapeName(int index){
        // Tool button tips from SoftGEWindowWidgets::CreateWidgets_d54c0.
        static const char *labels[]={"Linear tangents","Flat tangents","Spline tangents","Step tangents","Unify tangents","Equalize tangent length",
                                      "Weighted tangents","Unweighted tangents"};
        return tr(labels[index]);
    }
    static QString shapeIcon(int index){
        static const char *suffix[]={"linear","flat","spline","step","unified","isometric","weighted","unweighted"};
        return QString("grapheditor_")+suffix[index];
    }
private:
    void rememberSegment(GraphChange &edit,const GraphBlock::Entry &a,const GraphBlock::Entry &b,
                         const GraphBezier::Curve &v)const{
        const auto old=graphTangentState.value(curve->id);
        auto left=edit.styles.value(a.tick,old.value(a.tick)),right=edit.styles.value(b.tick,old.value(b.tick));
        const double ticks=double(b.tick)-a.tick;
        left.outTime=int(qBound(qint64(1),qRound64(ticks*v.w0),qint64(INT_MAX-1)));
        right.inTime=int(qBound(qint64(1),qRound64(ticks*v.w1),qint64(INT_MAX-1)));
        left.outDelta=float(v.m0*left.outTime/ticks);
        right.inDelta=float(-v.m1*right.inTime/ticks);
        edit.styles[a.tick]=left;edit.styles[b.tick]=right;
    }
    // Timing, handle attributes and playback data share one undo group.
    // Work on copies so displaced keys can move through each other's times.
    TangentCommand *styleCommand(const QString &id,const GraphChange &edit)const{
        auto old=graphTangentState.value(id);
        if(old.isEmpty() && edit.styles.isEmpty() && activeShape<0)return nullptr;
        auto next=old;
        for(auto it=edit.movedFrom.constBegin();it!=edit.movedFrom.constEnd();++it){
            if(!edit.pasted)next.remove(it.value());
            next.remove(it.key());
        }
        for(auto i=edit.styles.constBegin();i!=edit.styles.constEnd();++i)next[i.key()]=i.value();
        if(activeShape>=0)for(int tick:edit.selection){
            if(edit.generated.contains(tick))continue;
            auto &v=next[tick];
            v.flags|=1;
            int sides=handleSelection.value(id).value(tick,3);
            switch(activeShape){
            case Stepped:v.outMode=3;v.flags&=~2;break;
            case Unified:v.flags|=2;break;
            case Weighted:v.flags|=4;break;
            case Unweighted:v.flags&=~4;break;
            default:{
                int mode=activeShape==Linear?1:activeShape==Spline?2:0;
                if(sides&1)v.inMode=mode;
                if(sides&2)v.outMode=mode;
                // Unk_744ea0 returns through SetTangentsLinear, which never
                // unifies, at an endpoint or on a near-constant triple.
                bool unify=sides==3 && (activeShape==Flat || activeShape==Spline);
                if(unify && activeShape==Spline){
                    auto at=edit.values.constFind(tick),before=at,after=at;
                    bool hasBefore=false,hasAfter=false;
                    while(at!=edit.values.constEnd() && before!=edit.values.constBegin()){
                        --before;
                        if(!edit.generated.contains(before.key())){hasBefore=true;break;}
                    }
                    if(at!=edit.values.constEnd())
                        for(++after;after!=edit.values.constEnd();++after)
                            if(!edit.generated.contains(after.key())){hasAfter=true;break;}
                    unify=hasBefore && hasAfter && splineTriple(before.value(),at.value(),after.value());
                }
                if(unify)v.flags|=2;
                break;
            }}
        }
        for(auto it=next.begin();it!=next.end();)
            if(!edit.values.contains(it.key()) || edit.generated.contains(it.key()))it=next.erase(it);
            else ++it;
        return old==next?nullptr:new TangentCommand(id,next);
    }
    // Use exact saved offsets for authored handles. Older files with only
    // playback samples fall back to fitting a cubic to the segment.
    GraphBezier::Curve fitSegment(const Tangent &t,const Keys &keys,const GraphBezier::Curve *known=nullptr,
                                  const QString &row=QString())const{
        const QString id=row.isEmpty()?curve->id:row;
        const auto states=graphTangentState.value(id);
        auto a=states.value(t.a.tick),b=states.value(t.b.tick);
        double d=double(t.b.tick)-t.a.tick;
        GraphBezier::Curve result={0,0};
        if(known || a.outTime<=0 || a.outTime>=d || b.inTime<=0 || b.inTime>=d)
            result=fittedShape(t,keys,id,known);
        if(known)return result;
        if(a.outTime>0 && a.outTime<d){
            result.w0=(a.flags&4)?a.outTime/d:GraphBezier::normal;
            result.m0=double(a.outDelta)*d/a.outTime;
        }
        if(b.inTime>0 && b.inTime<d){
            result.w1=(b.flags&4)?b.inTime/d:GraphBezier::normal;
            result.m1=-double(b.inDelta)*d/b.inTime;
        }
        return result;
    }
