#pragma once
#include "datamodel/dmelementhandle.h"
#include "tier1/utlvector.h"
class CDmeClip;
class CTimelineDocument {
public:
 int Unk_27cb80();
 void Unk_128c50(CUtlVector<void*>*, bool);
 void Unk_15f630(CUtlVector<CDmeClip *> *, bool);
 void Unk_28e470(void**, int);
 void Unk_296640(void**, int, bool);

private:
 char precedingFields[0x88];
 CUtlVector<DmElementHandle_t> m_clipStack;
};
struct CTimelineTool { char pad[0x344]; CTimelineDocument *document; };
extern "C" CTimelineTool *ifm_g_pIFMTool;
// DECOMP: soft
class CQTimelineEditor {
public:
 void MoveTrackGroupsToNewFile();
 void UnloadTrackGroups();
 void LoadTrackGroups();
};
// DECOMP: endsoft
