// Keep the retail columns at the original 300px panel width. Let the tree use the entire
// panel width when the name column would disappear behind the indicators.
class AnimationSetSplitter final : public QSplitter {
    enum Mode { Automatic, Columns, Stacked };
    Mode mode=Automatic;
    QByteArray wide,tall;
    bool queued=false;
    QByteArray &stored(){return orientation()==Qt::Horizontal?wide:tall;}
    void loadCurrent(){
        const auto direction=orientation();
        if(stored().isEmpty() || !restoreState(stored()) || direction!=orientation()){
            setOrientation(direction);
            setSizes({500,500});
        }
        setCollapsible(0,false);
        setCollapsible(1,true);
    }
    void adapt(){
        if(!isVisible() || count()!=2)return;
        const bool vertical=orientation()==Qt::Vertical;
        // Hysteresis prevents bouncing between layouts near a threshold.
        const int line=qMax(14,fontMetrics().height());
        bool compact=mode==Stacked || (mode==Automatic &&
            width()<(vertical?298:278) && height()>=(vertical?17:19)*line);
        if(vertical==compact)return;
        stored()=saveState();
        setOrientation(compact?Qt::Vertical:Qt::Horizontal);
        loadCurrent();
    }
    void schedule(){
        if(queued)return;
        queued=true;
        QTimer::singleShot(0,this,[this]{queued=false;adapt();});
    }
    void resizeEvent(QResizeEvent *e)override{QSplitter::resizeEvent(e);schedule();}
    void showEvent(QShowEvent *e)override{QSplitter::showEvent(e);schedule();}
public:
    AnimationSetSplitter(QMenu *gear,QSettings &prefs):QSplitter(Qt::Horizontal){
        const QString key="AnimationSetEditor/ControlLayout";
        mode=Mode(qBound(0,prefs.value(key,0).toInt(),2));
        auto menu=gear->addMenu(tr("Control Layout"));
        auto choices=new QActionGroup(menu);
        auto add=[&](QString text,Mode value){
            auto action=menu->addAction(text);
            action->setCheckable(true);choices->addAction(action);action->setChecked(mode==value);
            connect(action,&QAction::triggered,this,[this,&prefs,key,value]{
                mode=value;prefs.setValue(key,int(value));adapt();
            });
        };
        add(tr("Automatic"),Automatic);
        add(tr("Side by Side"),Columns);
        add(tr("Stacked"),Stacked);
    }
    QByteArray columns()const{return orientation()==Qt::Horizontal?saveState():wide;}
    QByteArray stackState()const{return orientation()==Qt::Vertical?saveState():tall;}
    void restorePanes(QByteArray columns={},QByteArray stack={}){
        wide=columns;tall=stack;loadCurrent();schedule();
    }
};
