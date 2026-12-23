// The retail film clip has no camera stack. Keep transient history outside
// DMX, and invalidate all snapshots when the active document or shot changes.
namespace {
struct IFMWorkView {
    matrix3x4_t pose;
    float fov;
};
struct IFMWorkHistory {
    CMovieDoc *doc;
    CDmeFilmClip *shot;
    IFMWorkView views[32];
    int count;
    int current;
    void reset(CMovieDoc *owner,CDmeFilmClip *clip)
    {
        doc=owner;
        shot=clip;
        count=0;
        current=-1;
    }
    void save(CMovieDoc *owner)
    {
        if (!owner->IsWorkCameraActive() || !owner->GetWorkCamera()) return;
        if (doc!=owner || shot!=owner->GetCurrentShot()) reset(owner,owner->GetCurrentShot());
        IFMWorkView v;
        owner->GetWorkCamera()->GetAbsTransform(v.pose);
        v.fov=owner->GetWorkCamera()->GetFOVx();
        if (current>=0 && !memcmp(&v,&views[current],sizeof(v))) return;
        if (current==31)
        {
            for(int i=1;i<32;++i) views[i-1]=views[i];
            --current;
        }
        views[++current]=v;
        count=current+1;
    }
    void move(CMovieDoc *owner,int offset)
    {
        save(owner);
        if (owner!=doc || owner->GetCurrentShot()!=shot || !owner->GetWorkCamera()) return;
        int i=current+offset;
        if (i<0 || i>=count) return;
        CUndoScopeGuard guard("Change Work Camera");
        owner->SetWorkCameraActive(true);
        owner->GetWorkCamera()->SetAbsTransform(views[i].pose);
        owner->GetWorkCamera()->SetFOVx(views[i].fov);
        current=i;
    }
} workHistory={};
}
void CMovieDoc::OnPreviousWorkCamera() {workHistory.move(this,-1);}
void CMovieDoc::OnNextWorkCamera() {workHistory.move(this,1);}

void CMovieDoc::LayoffPoster(const LayoffInfo_t &info)
{
    if (m_bIsRenderingPoster || IsLayingOffMovie() || !GetCurrentMovie()) return;
    PosterLayoffState_Soft state={};
    state.m_time=info.m_startTime;
    LayoffPoster_2b3910(state);
}
void CMovieDoc::LatchWorkCamera() {workHistory.save(this);}
void CMovieDoc::UpdateWorkCamera() {workHistory.save(this);}
