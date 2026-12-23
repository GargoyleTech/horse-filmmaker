// CQTimestripEditor 0x19dad0, CQGraphEditorWindow 0xd40d0.
// Give the tools menu priority even when the timeline is a narrow dock.
class StripControls:public QWidget {
public:
    QWidget *marker,*groups,*up,*head,*snap,*frameSnap,*repeat,*mute,*gear;
    QWidget *time,*value,*insert,*remove,*attach,*writeMode,*axis,*caption;
    QList<QToolButton*> graphButtons;
    QLabel *keyLabel;
    QToolButton *keyChoice,*more;
    int mode=0;
    bool showGraph=true,showAxis=false;
    StripControls(){setFixedHeight(40);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);}
    void arrange(){
        if(!ready)return;
        // Positions below are CQTimestripEditor coordinates. Retail's toolbar
        // spans the editor from x=0 (0x19dad0 moves it to 0,0 at full width),
        // while this row sits inside the page's side margins: shift by them.
        const int ox=QWidget::x(),w=width()+2*ox;
        // 0x19dad0, QRect::right() being left+width-1: 40 px gear at w-42,
        // Mute w-80, Repeat w-118, Snap Frame w-168, Snap w-206. nLeft is the
        // Graph button's right()+6 (103) and nRight is Snap's left-6.
        const int right=w-212;
        const bool transport=w-206>103;
        auto place=[ox](QWidget *item,int x,bool visible){
            if(visible)item->move(x-ox,4);
            item->setVisible(visible);
        };
        place(gear,w-42,true);
        place(mute,w-80,transport);place(repeat,w-118,transport);
        place(frameSnap,w-168,transport);place(snap,w-206,transport);
        const int limit=transport?right:w-48;
        // Bookmarks at 130 (right() 169), then state 3/0: Add Track Group at
        // 175, Up at its right()+18 = 232, head lock at nRight-32 once it
        // clears Up's right()+6. State 2: Timeselection Mode at 175 and the
        // 100 px write mode button at 212.
        place(marker,130,limit>169);
        place(groups,175,!mode && limit>263);
        place(up,232,!mode && limit>263);
        place(head,limit-32,!mode && limit>301);
        place(attach,175,mode==1 && limit>206);
        const bool showWriteMode=mode==1 && limit>311;
        if(showWriteMode)writeMode->setGeometry(212-ox,4,100,32);
        writeMode->setVisible(showWriteMode);
        int x=mode==2?176:(showWriteMode?318:213);
        if(!mode && limit>263)x=270;
        const int end=limit-(!mode && limit>301?38:0);
        // 0xd40d0 places the 20 px numeric fields at y=11.
        auto field=[&](QWidget *box,bool visible,int size,int h){
            box->setVisible(visible);
            if(visible){box->setGeometry(x-ox,h==20?11:(40-h)/2,size,h);x+=size+5;}
        };
        // CQGraphEditorWindow::LayoutToolbar (0xd40d0). Reserve complete
        // groups first. Extra Qt controls may use slack between thresholds.
        const bool bar=mode==2 && showGraph;
        const int available=bar?end-x:0;
        field(time,available>126,60,20);field(value,available>126,60,20);
        for(int i=0;i<graphButtons.size();++i){
            bool show=available>(i<5?292:i<13?566:680);
            place(graphButtons.at(i),x,show);
            if(show){
                x+=32;
                if(i==4 || i==12 || i==15)x+=17;
            }
        }
        bool full=available>848;
        keyLabel->setVisible(full);
        if(full){keyLabel->setGeometry(x-ox,10,50,20);x+=50;}
        field(keyChoice,full,100,32);
        const bool overflow=bar && end-x>=28 && (!full || end-x<(showAxis?176:70));
        int slack=end-x-(overflow?32:0);
        bool extraAxis=showAxis && (mode==2?slack>=102:end-x>140);
        field(axis,extraAxis,102,24);
        bool keys=bar && end-x-(overflow?32:0)>=69;
        field(insert,keys,32,32);field(remove,keys,32,32);
        if(overflow)more->setGeometry(end-28-ox,4,28,32);
        more->setVisible(overflow);
        field(caption,!bar && end-x>40,qMax(0,end-x),32);
    }
    bool ready=false;
    void resizeEvent(QResizeEvent *)override{arrange();}
    // The margin offset comes from x(): rearrange when the layout moves us.
    void moveEvent(QMoveEvent *)override{arrange();}
};

// Half-open frame bounds. Use elapsed time across turns so slow updates
// preserve overshoot and do not repeat the last frame at each reversal.
struct PreviewPosition {
    int frame;
    bool reverse,finished;
    static PreviewPosition at(qint64 raw,int first,int end,int repeat){
        const qint64 length=qint64(end)-first;
        if(length<=1)return {first,false,repeat==0 && (raw>=end || raw<first)};
        if(!repeat)return {int(qBound(qint64(first),raw,qint64(end)-1)),false,raw>=end || raw<first};
        const qint64 period=repeat==1?length:2*(length-1);
        qint64 phase=(raw-first)%period;
        if(phase<0)phase+=period;
        const bool reverse=repeat==2 && phase>=length-1;
        return {first+int(reverse?period-phase:phase),reverse,false};
    }
};

// Controller actions 0x9b8a0..0x9b900 forward to the movie document.
// Retail stores a signed speed, doubling or halving the current magnitude
// and returning to 1x on a direction change. Eighths keep fixed FPS exact.
struct Shuttle {
    int rate=8;
    int remainder=0;
    void reset(int value=8){rate=value;remainder=0;}
    static int next(bool running,bool reverse,int current,int direction,bool faster){
        if(!running || reverse!=(direction<0))return direction*8;
        return direction*qBound(1,faster?qAbs(current)*2:qAbs(current)/2,64);
    }
    qint64 advance(qint64 raw){
        remainder+=rate;
        raw+=remainder/8;remainder%=8;
        return raw;
    }
    qint64 elapsed(qint64 start,qint64 ms,double fps)const{
        return start+qint64(ms*fps*rate/8000.);
    }
};
