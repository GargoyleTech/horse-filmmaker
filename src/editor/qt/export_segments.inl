// An export that helper processes share (abi/export_team.h). The film is cut
// into segments of whole shots. Every process renders one segment at a time
// into its own part file, and the exporting process joins the parts.
// Included by MovieExport.
std::vector<ExportFramePlan> plan;
bool planned=false;
// Changes with every segment, so the host starts it like a new shot.
int segmentSerial=0;
// The renderer has nothing to do: the film is being divided, or the other
// processes have the last segments.
bool holding()const{return team && segment<0;}
ExportBoard *shared()const{return team?team->board:nullptr;}
// The last frame of a segment does not end the export.
bool finishSegment(){
    if(!team || segment<0 || next!=stop || cancelled())return false;
    endSegment();
    return true;
}
bool wantsPlan()const{return team && !team->index && !planned;}
// Only a plain movie can be divided. Everything else renders in one process.
bool shareable()const{
    return !sequence.active() && !partner && !layout && !depth && !encoding.hdr() && cuts.spans.isEmpty() &&
           !HdrExport::worker() && stop-next>=ExportTeam::MinFrames && stop-first<ExportBoard::MaxFrames &&
           s.count<=ExportBoard::MaxFrames && recovery.dir.absolutePath().size()<1000 &&
           qstrlen(encoding.codec->id)<sizeof(ExportBoard::codec) && encoding.chroma.size()<int(sizeof(ExportBoard::chroma));
}
// Ends the helpers that the host has started for an export they cannot share.
static void alone(){
    ExportTeam unused;
    unused.join();
    SetEnvironmentVariableW(L"SFM_EXPORT_BOARD",nullptr);
}
// The host has started the helpers of an unattended export already. Others
// open a snapshot of the session as it is now.
void share(const std::function<QString(const QString &)> &saveSession){
    auto crew=std::make_unique<ExportTeam>();
    const bool started=crew->join();
    // The table is for one export.
    SetEnvironmentVariableW(L"SFM_EXPORT_BOARD",nullptr);
    if(!shareable())return;
    if(!started){
        const int members=ExportTeam::size();
        if(batch || members<2)return;
        snapshot.reset(new QTemporaryDir(QDir::tempPath()+"/sfm-export-XXXXXX"));
        const auto session=snapshot->filePath("session.dmx");
        if(!snapshot->isValid() || session.toLocal8Bit().size()>=MAX_PATH ||
           QString::fromLocal8Bit(session.toLocal8Bit())!=session || !saveSession(session).isEmpty())return;
        crew=std::make_unique<ExportTeam>();
        if(!crew->launch(members,QDir::toNativeSeparators(session).toStdWString()))return;
    }
    team=std::move(crew);
    recovered=next-first;exportEnd=stop;
    plan.resize(stop-first);
}
void divide(bool lighting){
    auto &board=*team->board;
    board.ordered=false;
    for(size_t i=0;i<plan.size();++i){
        board.events[first+i]=plan[i].events;
        if(plan[i].events&ExportFramePlan::Commands)board.ordered=true;
    }
    plan.erase(plan.begin(),plan.begin()+recovered);
    struct Shot{int begin,end;qint64 cost;};
    std::vector<Shot> shots;
    qint64 left=0;
    for(int i=0;i<int(plan.size());++i){
        if(shots.empty() || plan[i].cut)shots.push_back({i,i,0});
        shots.back().end=i+1;
        shots.back().cost+=plan[i].cost;
        left+=plan[i].cost;
    }
    // Long shots stay alone. Short ones share a segment, because each
    // segment starts an encoder.
    const qint64 wanted=left/(10*team->members());
    int count=0;
    auto finished=[&](const Shot &shot){return recovery.laterAt(recovered+shot.begin);};
    for(size_t i=0;i<shots.size();){
        // An interrupted export has left this one.
        if(const int frames=finished(shots[i])){
            size_t end=i;
            while(end<shots.size() && shots[end].end<shots[i].begin+frames)++end;
            if(end<shots.size() && shots[end].end==shots[i].begin+frames && count+1<ExportBoard::MaxSegments &&
               recovery.reuse(recovered+shots[i].begin,recovery.lastSerial()+count+1)){
                board.segment[count++]={recovered+shots[i].begin,frames,ExportBoard::Done,0,frames,0};
                i=end+1;
                continue;
            }
        }
        Shot part=shots[i++];
        while(i<shots.size() && (count+1==ExportBoard::MaxSegments || (part.cost<wanted && shots[i].cost<wanted && !finished(shots[i])))){
            part.end=shots[i].end;
            part.cost+=shots[i++].cost;
        }
        board.segment[count++]={recovered+part.begin,part.end-part.begin,ExportBoard::Free,0,0,int(qMin<qint64>(part.cost,INT_MAX))};
    }
    if(journal.active)for(const auto &frame:plan)journalPlan.push_back(frame.samples);
    board.segments=count;
    board.first=first;board.total=stop-first;
    board.width=outputWidth;board.height=outputHeight;
    board.crf=encoding.crf;board.bits=encoding.bits;
    strcpy_s(board.codec,encoding.codec->id);
    strcpy_s(board.chroma,encoding.chroma.toLatin1().constData());
    board.overlay=shotOverlay;board.lighting=lighting;
    board.serial=recovery.lastSerial();
    wcscpy_s(board.folder,reinterpret_cast<const wchar_t*>(recovery.dir.absolutePath().utf16()));
    InterlockedExchange(&board.ready,1);
    plan.clear();plan.shrink_to_fit();
    // The recovered segments that are really used are known now.
    if(dialog)dialog->beginTiming(framesDone());
}
// A helper's writer takes its settings from the table.
void joinTeam(std::unique_ptr<ExportTeam> crew){
    team=std::move(crew);
    exportEnd=stop;planned=true;
    recovery.attach(QString::fromWCharArray(team->board->folder),encoding.codec->suffix,stop-first);
}
bool claimSegment(){
    const int i=team->claim();
    if(i<0)return false;
    const auto &part=team->board->segment[i];
    segment=i;++segmentSerial;
    partStart=next=first+part.offset;stop=next+part.count;
    pendingReadback=-1;last.restart();
    return true;
}
// Called every tick. Claims the next segment when this process has none.
// Returns true when there is nothing left to do here.
bool teamDone(QString &error,bool lighting){
    if(!team->index && !planned)return false;
    if(!plan.empty())divide(lighting);
    team->beat();
    error=finishParts(false);
    if(!error.isEmpty())return true;
    if(segment>=0)return false;
    if(claimSegment())return false;
    last.restart();
    if(team->index)return closing.empty();
    if(dialog && uiClock.elapsed()>=250){
        uiClock.restart();
        dialog->setDetail(QObject::tr("Frame %1 of %2").arg(framesDone()).arg(framesTotal()));
        dialog->updateProgress(framesDone(),framesTotal());
    }
    // others() also takes back the segments of helpers that failed.
    if(team->others() || !closing.empty())return false;
    for(int i=0;i<team->board->segments;++i)if(team->board->segment[i].state!=ExportBoard::Done)return false;
    return true;
}
// The end of the export: every part that is finished belongs to the movie.
QString gatherTeam(bool stopped){
    auto &board=*team->board;
    if(stopped && !team->index)InterlockedExchange(&board.cancel,1);
    endSegment();
    auto error=finishParts(true);
    if(!team->index){
        QElapsedTimer waited;waited.start();
        while(team->others() && waited.elapsed()<20000)QThread::msleep(20);
        recovery.adopt(board);
        stop=exportEnd;next=first+recovery.size();
        if(next>first)resume=next-1;
        // One row per frame, as if this process had rendered all of them.
        for(int i=0;i<int(journalPlan.size()) && first+recovered+i<next;++i){
            const int frame=first+recovered+i,perStep=qMax(1,layoffJournalDof);
            QString shot;
            for(const auto &c:s.clips)if(!c.lane && c.begin<=frame && frame<c.end){shot=c.name;break;}
            journal.frame(frame,shot,QFileInfo(s.map).completeBaseName(),perStep,qMax(perStep,journalPlan[i]));
        }
        if(!stopped && error.isEmpty() && next!=stop)error=QObject::tr("A part of the movie is missing.");
    }
    team.reset();snapshot.reset();
    return error;
}
std::unique_ptr<QTemporaryDir> snapshot;
std::vector<int> journalPlan;
