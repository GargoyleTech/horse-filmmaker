// Persistent telemetry group "[ Mem | Game | fps | Sample ]" with fixed-width value labels.
class EditorStatusBar final : public QStatusBar {
    QLabel *memory,*memoryUnit,*game,*fps,*frameRate,*samples,*build;
    QString gameType;
    int sample=0,total=0;
    double memoryWarning=2500.0;

    // CQTabbedMainStatusBar::UpdateLabels (0x6ff600), the 333 ms timer slot.
    void refresh(){
        PROCESS_MEMORY_COUNTERS counters={};
        counters.cb=sizeof(counters);
        const double megabytes=GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters))?
            double(counters.WorkingSetSize)/(1024.0*1024.0):0.0;
        const QString value=QString::number(megabytes,'f',2);
        // Above m_flMemoryWarning only the number and "MB" turn #b3331e and
        // the warning tooltip appears; otherwise the label has no tooltip.
        if(megabytes>memoryWarning){
            memory->setText(QStringLiteral("<font color=#b3331e>%1</font>").arg(value));
            memoryUnit->setText(QStringLiteral("&nbsp;<font color=#b3331e>MB</font> | Game:"));
            memory->setToolTip(tr("Memory usage is dangerously high.  Clean up shots to reduce memory usage."));
        }else{
            memory->setText(value);
            memoryUnit->setText(QStringLiteral(" MB | Game:"));
            memory->setToolTip(QString());
        }

        float seconds=0,gameSeconds=0;
        if(!QtEngineStatus(seconds,gameSeconds)){seconds=0;gameSeconds=0;}
        game->setText(QString::number(qIsFinite(gameSeconds)?double(gameSeconds):0.0,'f',1));
        if(!qIsFinite(seconds) || seconds<=0){
            fps->setText(QStringLiteral("---.-"));
            frameRate->setText(QStringLiteral("--.--"));
        }else{
            fps->setText(QString::number(1.0/double(seconds),'f',1));
            // Slot11 (sfm_controller_r1.cpp) is the document frame rate, 0 without one.
            const double rate=s.film && qIsFinite(s.fps) && s.fps>0?s.fps:0.0;
            frameRate->setText(QString::number(rate,'f',2));
        }
        // Retail shows "none" without a refinement count and clamps the sample.
        samples->setText(total<=0?QStringLiteral("none"):
            QStringLiteral("%1 of %2").arg(qBound(0,sample,total)).arg(total));
        refreshBuild();
    }
    // x64 addition: program version, game and renderer.
    void refreshBuild(){
        if(gameType.isEmpty()){
            const QString mode=activeGameModeLabel();
            gameType=mode==QLatin1String("TF2")?QStringLiteral("Team Fortress 2"):
                mode==QLatin1String("HL2")?QStringLiteral("Half-Life 2"):mode;
        }
        // The engine has no D3D9 fallback when -dx11 is given (UseSfmDX11).
        const bool dx11=OptionsStore::cliHasFlag("-dx11") && !OptionsStore::cliHasFlag("-dx9");
        int level=0,hardware=-1,hdr=-1,width=0,height=0;
        if(!QtGetConVarInt("mat_dxlevel",level) || level<=0)
            level=QtRenderHardware(hardware,hdr,width,height)?hardware:0;
        QStringList parts{QStringLiteral("%1 %2").arg(QLatin1String(SfmVersionString()),
            QLatin1String(SfmVersionChannel()))};
        if(!gameType.isEmpty())parts<<gameType;
        QString renderer=dx11?QStringLiteral("DirectX 11"):QStringLiteral("DirectX 9");
        if(level>0)renderer+=QStringLiteral(" (mat_dxlevel %1)").arg(level);
        parts<<renderer;
        const QString text=parts.join(QStringLiteral(" | "));
        build->setText(QStringLiteral("[ %1 ]").arg(text));
    }
    // Warn at 75% of installed RAM, floored at the 32-bit 2500 MB threshold.
    static double warningThreshold(){
        MEMORYSTATUSEX status={};
        status.dwLength=sizeof(status);
        double limit=2500.0;
        if(GlobalMemoryStatusEx(&status) && status.ullTotalPhys)
            limit=qMax(limit,double(status.ullTotalPhys)*0.75/(1024.0*1024.0));
        return limit;
    }
    static QLabel *fixedLabel(const QString &text,QHBoxLayout *layout,bool value){
        auto label=new QLabel(text);
        label->setFixedSize(label->sizeHint());
        if(value)label->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        layout->addWidget(label);
        return label;
    }
protected:
    // CQTabbedMainStatusBar::paintEvent (0x6fed40) rules a black line along the top.
    void paintEvent(QPaintEvent *event)override{
        QStatusBar::paintEvent(event);
        QPainter painter(this);
        painter.setPen(Qt::black);
        painter.drawLine(4,0,width()-4,0);
    }
public:
    explicit EditorStatusBar(QWidget *parent):QStatusBar(parent){
        setObjectName("SFMStatusBar");
        setSizeGripEnabled(false);
        memoryWarning=warningThreshold();
        // Permanent widgets stay put while status tips and messages come and go.
        build=new QLabel;
        build->setObjectName("SFMBuildInfo");
        build->setContentsMargins(0,0,8,0);
        addPermanentWidget(build);
        auto group=new QWidget;
        auto layout=new QHBoxLayout(group);
        layout->setContentsMargins(0,0,2,0);
        layout->setSpacing(0);
        fixedLabel(QStringLiteral("[ Mem:"),layout,false);
        memory=fixedLabel(QStringLiteral("00000.00"),layout,true);
        memoryUnit=fixedLabel(QStringLiteral(" MB | Game:"),layout,false);
        game=fixedLabel(QStringLiteral("000000.0"),layout,true);
        fixedLabel(QStringLiteral(" | fps:"),layout,false);
        fps=fixedLabel(QStringLiteral("0000.0"),layout,true);
        fixedLabel(QStringLiteral("/"),layout,false);
        // Retail sizes this from "00.00"; x64 sessions may run at 100 fps or more.
        frameRate=fixedLabel(QStringLiteral("000.00"),layout,true);
        fixedLabel(QStringLiteral(" | Sample: "),layout,false);
        samples=fixedLabel(QStringLiteral("0000 of 0000"),layout,true);
        fixedLabel(QStringLiteral(" ]"),layout,false);
        addPermanentWidget(group);
        auto timer=new QTimer(this);
        connect(timer,&QTimer::timeout,this,[this]{refresh();});
        refresh();timer->start(333);
    }
    void setSamples(int current,int count){sample=current;total=count;}
};
