// Offline, playback-only IFM callbacks. No Steam service, recording source or Qt editor.
#include "cbase.h"
#include "MovieDoc.h"
#include "movieobjects/dmeanimationset.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmerig.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "AnimationSetEditor.h"
#include "animationseteditorcontroller.h"

class CQSteamController {
public:
    static CQSteamController *GetInstance_163870();
    void ReportDocumentSave_163150(CMovieDoc *);
};
CQSteamController *CQSteamController::GetInstance_163870() {
    static CQSteamController offline;
    return &offline;
}
void CQSteamController::ReportDocumentSave_163150(CMovieDoc *) {}

class SoftAnimsetMocapSystem_25fa30 {
public:
    int FindAnimationSet_25fa30(CDmeAnimationSet *);
    int GetAnimationSetCount_25f150();
    CDmeAnimationSet *GetAnimationSet_25f5b0(int);
    void FakeSample_25fa40(int,int,int);
    bool HasNewData_25f160();
    void ApplySamples_2608c0();
    void SetAnimationSet_262c60(int,CDmeAnimationSet *);
};
static SoftAnimsetMocapSystem_25fa30 inactive;
SoftAnimsetMocapSystem_25fa30 *g_pAnimsetMocapSystem_f31d28=&inactive;
int SoftAnimsetMocapSystem_25fa30::GetAnimationSetCount_25f150(){return 0;}
CDmeAnimationSet *SoftAnimsetMocapSystem_25fa30::GetAnimationSet_25f5b0(int){return nullptr;}
void SoftAnimsetMocapSystem_25fa30::FakeSample_25fa40(int,int,int){}
bool SoftAnimsetMocapSystem_25fa30::HasNewData_25f160(){return false;}
void SoftAnimsetMocapSystem_25fa30::ApplySamples_2608c0(){}
void SoftAnimsetMocapSystem_25fa30::SetAnimationSet_262c60(int,CDmeAnimationSet *){}
class SoftGameModelGetter_d7c80 {public:int GetUnk118_d7c80();};
int SoftGameModelGetter_d7c80::GetUnk118_d7c80(){return 0;}
CDmeGameModel *CastToGameModel_83d30(CDmElement *e){return CastElement<CDmeGameModel>(e);}
void CIFMTool::SetRecordModeInAnimationSetEditor_2ce770(int,bool,bool){}

CDmeFilmClip *GetCurrentAnimationSetClip_1d4f40(){
    auto c=g_pMovieMaker?g_pMovieMaker->GetAnimationSetController():nullptr;
    return c?c->GetAnimationSetClip():nullptr;
}

// Playback uses the existing logged control values. No interactive preset editor.
bool CMovieDoc::CreateProceduralPresetData(int,AttributeDict_t *,DmeTime_t,CDmeTimeSelection *,int){return false;}

class SoftRigHandleOwner : public CDmeFilmClip { public: CDmeDag *Unk_4bc1f0() const; };
CDmeDag *SoftRigHandleOwner::Unk_4bc1f0() const {return GetValueElement<CDmeDag>("scene");}
CDmeDag *Unk_003a3240(CDmeDag *dag) {
    CDmeDag *parent=dag?dag->GetParent():nullptr;
    return parent && parent->GetChildCount()==1 && parent->GetParent()?parent:nullptr;
}
CDmeChannelsClip *Unk_00725d30(CDmeDag *dag){return dag?FindChannelsClip(dag):nullptr;}
#include "copy.inc"

// ReattachToModel is an editing command. Never rebuild or remove existing
// channels for a loaded shot until the full joint and flex builders are available.
void ReattachJointControls(CDmeAnimationSet *,CDmeGameModel *,CDmeFilmClip *,CDmeChannelsClip *,CUtlBuffer *log){
    if(log) log->Printf("Joint reattachment unavailable. Existing channels preserved.\n");
}

int SoftAnimsetMocapSystem_25fa30::FindAnimationSet_25fa30(CDmeAnimationSet *set) {
    for(int i=0;i<GetAnimationSetCount_25f150();++i) if (GetAnimationSet_25f5b0(i)==set) return i;
    return -1;
}
