#include "MovieDoc.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmechannel.h"
#include "tier0/icommandline.h"
#include "views.h"
#include "timeline.h"
#include "include/sfm_timepixels.h"

// Recover only the document-facing controller subset. The empty receiver
// declarations are generated from moviedoc.cpp. Never index Win32 QObject bytes.
namespace {
struct Control : SoftAnimControlRec_2a16a0 { int flags; };
struct Controller {
    CQSFMController session;
    CTimelineEditorCtl_Soft timeline;
    CSelectionCtl_Soft graph;
    CAnimSetEditorCtl_Soft animation;
    SoftTimeHelper_165ad0 scale;
    SoftAnimSelData_2a16a0 selection{};
    DmElementHandle_t shot = DMELEMENT_HANDLE_INVALID;
    bool locked = sfm64::loadLock();
    bool overrideLock = false;
    bool snap = true, frame = true, forceFilm = false;
    int width=1000;
    double offset=0, secondsPerPixel=0.01;
    void clear() {
        for(int i=0;i<selection.m_Controls.Count();i++)
            delete static_cast<Control*>(selection.m_Controls[i]);
        selection.m_Controls.RemoveAll();
    }
    ~Controller() { clear(); }
};
Controller &controller() { static Controller instance; return instance; }
}
bool UseQtPort_002baf40(){ return CommandLine()->FindParm("-useqtport")!=0; }
// Verified at retail IFM 0x2baf60. Qt without -usevgui returns false.
bool UseQtPortOrVGui_2baf60(){ return !UseQtPort_002baf40() || CommandLine()->FindParm("-usevgui")!=0; }
SessionCommandTarget *GetSessionCommandTarget_000a6250(){
    return reinterpret_cast<SessionCommandTarget*>(&controller().session);
}
SoftTimeHelper_165ad0 *GetTimeHelper_165ad0(){return &controller().scale;}
DmeTime_t SoftTimeHelper_165ad0::PixelToTime_165180(int x) {
    return SfmTimePixels::FromPixel(x,controller().offset,controller().secondsPerPixel);
}
DmeTime_t CQSFMController::GetTimestripTimePerWidth_9cb10(){
    return GetTimeHelper_165ad0()->PixelToTime_165180(controller().width);
}
bool CQSFMController::GetHeadLocked_9bb30(){return controller().locked;}
void CQSFMController::SetHeadLocked_9b9b0(bool b){
    if(controller().locked==b)return;
    controller().locked=b;
    sfm64::saveLock(b);
    sfm64::notify(sfm64::HeadLockChanged);
}
bool IsHeadLocked_a05e0(){return controller().locked&&!controller().overrideLock;}
bool IsSnapping_a7660(){return controller().snap;}
bool IsFilmClipFlag_a75d0(CDmElement *element){
    return controller().frame || (controller().forceFilm && element && element->IsA(CDmeFilmClip::GetStaticTypeSymbol()));
}
bool IsFrameSnapping_a75d0(CDmElement *element){return IsFilmClipFlag_a75d0(element);}
CTimelineEditorCtl_Soft *CSFMControllerSel_Soft::GetTimelineEditorController_9a7c0(){return &controller().timeline;}
CSelectionCtl_Soft *CSFMControllerSel_Soft::GetUnk_005029b0(){return &controller().graph;}
CAnimSetEditorCtl_Soft *CSFMControllerSel_Soft::GetAnimationSetEditorController_5c2e60(){return &controller().animation;}
void CTimelineEditorCtl_Soft::EmitTimelineSelectionHasChanged_17a7c0(){sfm64::notify(sfm64::TimelineChanged);}
void CSelectionCtl_Soft::Unk_000bbc70(){sfm64::notify(sfm64::GraphChanged);}
SoftAnimSelData_2a16a0 *SoftSessionTarget_2a16a0::GetAnimationSetEditorController_5c2e60(){return &controller().selection;}
void CAnimSetEditorCtl_Soft::SetFilmClip_95cf0(CDmeFilmClip *clip,bool force) {
    const auto handle=clip?clip->GetHandle():DMELEMENT_HANDLE_INVALID;
    if(!force && controller().shot==handle)return;
    controller().shot=handle;
    controller().clear();
    sfm64::notify(sfm64::FilmChanged);
}
CDmeFilmClip *SoftAnimSelData_2a16a0::GetFilmClip_52210() {
    if(!g_pDataModel||controller().shot==DMELEMENT_HANDLE_INVALID)return nullptr;
    return CastElement<CDmeFilmClip>(g_pDataModel->GetElement(controller().shot));
}
CDmeChannel *SoftAnimControlRec_2a16a0::GetChannel_119310(int type,int *components){
    // animation_qt/control_channels_r13.cpp
    static const char *names[]={"channel","rightvaluechannel","leftvaluechannel","positionChannel","orientationChannel"};
    if(!components)return nullptr;
    *components=0;
    if(type<0||type>=5||!g_pDataModel)return nullptr;
    int flags=static_cast<Control*>(this)->flags;
    int mask=type==3?((flags>>1)&7):type==4?((flags>>4)&7):((flags&0x80)?7:0);
    if(!mask)return nullptr;
    auto *el=g_pDataModel->GetElement(m_hElement);
    auto *channel=el?el->GetValueElement<CDmeChannel>(names[type]):nullptr;
    if(channel)*components=mask;
    return channel;
}
namespace sfm64 {
void setTimelineRange(float start,float end,int width,int margin) {
    if(margin<0||width<=2*margin||!(end>start))return;
    auto &c=controller();
    c.width=width;
    c.secondsPerPixel=(double(end)-start)/(width-2*margin);
    c.offset=margin-start/c.secondsPerPixel;
    notify(RangeChanged);
}
void setHeadLockOverride(bool b){controller().overrideLock=b;}
void setSnapOptions(bool snap,bool frame,bool film) {
    auto &c=controller();c.snap=snap;c.frame=frame;c.forceFilm=film;
}
void clearSelectedControls(){controller().clear();}
void selectControl(unsigned int element,int flags) {
    auto &controls=controller().selection.m_Controls;
    for(int i=0;i<controls.Count();i++)if(controls[i]->m_hElement==element){
        static_cast<Control*>(controls[i])->flags=flags;
        return;
    }
    Control *record=new Control;
    record->m_hElement=static_cast<DmElementHandle_t>(element);
    record->flags=flags;
    controls.AddToTail(record);
}
}


#include "moviemaker.h"
#include "clipeditortimelinepage.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmetimeselection.h"
#include "grapheditorpanel.h"
#include "animsettimelineoverlaypanel.h"

bool CMovieDoc::IsFilmClipSelected_27e6c0( CDmeFilmClip *pClip )
{
	DmeClipStack_t& selection = m_hSelectedClip[ SELECT_MOVIE ];
	int c = selection.GetClipCount();
	for ( int i = 0; i < c; ++i )
	{
		CDmeClip *pSelected = selection.GetClip( i );
		if ( pSelected == pClip && CastElement< CDmeFilmClip >( pSelected ) )
			return true;
	}
	return false;
}


void CMovieDoc::GetSelectedClips_128c50(CUtlVector<CDmeClip*>&list,bool sort) {
    CUtlVector<CDmeFilmClip*> films;
    GetSelectedClips(SELECT_MOVIE, films, sort);
    list.RemoveAll();
    list.EnsureCapacity(films.Count());
    for(int i=0;i<films.Count();i++) list.AddToTail(films[i]);
}
void CMovieDoc::GetSelectedClips_15f630(CUtlVector<CDmeClip*>&list,bool sort) {
    GetSelectedClips(SELECT_MOVIE, list, sort);
}
int CMovieDoc::GetSelectedClipCount_16b6d0(){
    return m_hSelectedClip[SELECT_MOVIE].GetClipCount();
}
void DmeLog_TimeSelectionSet_Soft::SetTimeSelection(const CDmeTimeSelection &ts,DmeTime_t curtime) {
    ts.GetTimeSelectionTimes(curtime,m_nTimes.m_Times);
    ts.GetInfinite(m_bInfinite);
    for(int i=0;i<2;i++)m_nFalloffInterpolatorTypes[i]=ts.GetFalloffInterpolatorType(i);
    m_nResampleInterval=ts.GetResampleInterval();
    m_flThreshold=ts.GetThreshold();
}
void CGraphEditorFramerate_Soft::SetFramerate_5d700(DmeFramerate_t fps) {
    reinterpret_cast<CGraphEditor*>(this)->SetFramerate(fps);
}
