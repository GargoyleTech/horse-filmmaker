    // Fit the two endpoint derivatives to the existing playback samples.
    // The coefficients are in value units per segment, as in buildSegment.
    struct Tangent {
        GraphBlock::Entry a,b;
        GraphBezier::Curve shape;
        int side;
    };
#include "graph_tangent_state.inl"
    int tangentSide=0,tangentTick=0;
    QString tangentRow;
    bool breakTangents=false;
    double dragWeight=0;
    using ShapeMap=QMap<int,GraphBezier::Curve>;
    QMap<QString,ShapeMap> dragShapes;
    mutable QMap<QByteArray,GraphBezier::Curve> tangentCache;
    GraphBezier::Curve fittedShape(const Tangent &t,const Keys &keys,const QString &id,const GraphBezier::Curve *known)const{
        // The UI calls this during painting and mouse hit testing. Key the
        // small cache by samples so undo and time edits invalidate it too.
        QByteArray signature=id.toLatin1();
        auto begin=keys.constFind(t.a.tick),end=keys.constFind(t.b.tick);
        if(begin==keys.constEnd() || end==keys.constEnd() || t.a.tick>=t.b.tick)return {0,0};
        int count=0;
        for(auto i=begin;;++i){
            int tick=i.key();float v=i.value();
            signature.append((const char*)&tick,4);signature.append((const char*)&v,4);
            if(i==end)break;
            ++count;
        }
        auto hash=QCryptographicHash::hash(signature,QCryptographicHash::Sha1);
        auto hit=tangentCache.constFind(hash);
        if(!known && hit!=tangentCache.constEnd())return hit.value();
        if(tangentCache.size()>=128)tangentCache.clear();
        if(known)return tangentCache[hash]=*known;
        GraphBezier::Point points[24];int n=0;
        int index=0;
        for(auto i=begin+1;i!=end && n<24;++i){
            if(++index<(n+1)*(double(count)/25.))continue;
            points[n++]={(double(i.key())-t.a.tick)/(double(t.b.tick)-t.a.tick),double(i.value())-t.a.value};
        }
        return tangentCache[hash]=GraphBezier::fit(double(t.b.value)-t.a.value,points,n);
    }
#include "graph_handle_view.inl"
#include "graph_handle_drag.inl"
