    // Explicit idle gesture. Leave wheel zoom, scrub and camera drags alone.
    QPoint cyclePoint;
    int cycleRemainder=0,cycleFrame=-1,cycleShot=-1;
    QString cycleId,cycleText;
    HandleView cycleView;
    bool sameCycleView(const HandleView &view)const{
        return cycleFrame==s.frame && cycleShot==s.shotId && cycleView.area==view.area &&
            cycleView.eye==view.eye && cycleView.f==view.f && cycleView.u==view.u && cycleView.focal==view.focal;
    }
    void clearControlCycle(){
        cycleFrame=-1;cycleRemainder=0;
        if(cycleId.isEmpty())return;
        cycleId.clear();cycleText.clear();update();
    }
    bool cycleControls(QWheelEvent *e){
        if(e->modifiers()!=(Qt::ControlModifier|Qt::AltModifier) || monitorOnly ||
           button!=Qt::NoButton || e->buttons()!=Qt::NoButton || dragging() || !hasHandles())return false;
        const QPoint point=e->position().toPoint();
        auto view=projection();
        if(!view.area.contains(point))return false;
        if(point!=cyclePoint || !sameCycleView(view))clearControlCycle();
        cycleView=view;cycleFrame=s.frame;cycleShot=s.shotId;cyclePoint=point;
        cycleRemainder-=e->angleDelta().y();
        int steps=cycleRemainder/120;cycleRemainder%=120;
        if(!steps)return true;
        auto ids=controlsBy(point);
        QSet<QString> rows,selected;
        if(readControlRows){
            readControlRows(rows,selected);
            ids.removeIf([&](const QString &id){return !rows.contains(id);});
        }
        if(ids.isEmpty()){clearControlCycle();return true;}
        int count=int(ids.size());
        int index=ids.indexOf(tools3d.selected);
        if(index<0)index=steps>0?-1:0;
        index=((index+steps)%count+count)%count;
        auto id=ids.at(index);
        auto name=controlLabel?controlLabel(id):worldHandles.value(id).name;
        hover.clear();hot=-1;
        emit picked(id,false);
        cycleId=id;cycleText=tr("%1 / %2   %3").arg(index+1).arg(count).arg(name);
        update();return true;
    }
