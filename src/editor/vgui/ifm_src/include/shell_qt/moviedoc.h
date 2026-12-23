//====== shell_qt lane: CMovieDoc (partial; bases from RTTI, fields by offset) ======
#ifndef SFM_SHELL_QT_MOVIEDOC_H
#define SFM_SHELL_QT_MOVIEDOC_H
#pragma once

#include "tier1/utlvector.h"
#include "datamodel/idatamodel.h"
#include "dme_controls/inotifyui.h"
#include "datamodel/dmehandle.h"
#include "tier1/timeutils.h"
#include "tier1/utldict.h"
#include "tier1/utlstring.h"
#include "tier1/utlmap.h"
#include "tier1/utlsymbollarge.h"
#include "tier1/utlsymbol.h"

class KeyValues;
class CDmElement;
class CDmeClip;
class CDmeFilmClip;
class CDmeTrackGroup;
class CDmeTrack;
class CDmeCamera;
struct Rect_t;
class DmeTime_t;
struct DmeClipStack_t;
enum GameRenderFlags_t;	// donor moviedoc.h RENDER_GAME_* (MSVC forward-declared enum)

// RTTI .?AVIGlobalTimeDisplayModeHasChangedListener@@: one pure slot; the name is a placeholder.
class IGlobalTimeDisplayModeHasChangedListener
{
public:
// DECOMP: soft
	virtual void OnGlobalTimeDisplayModeChanged( int nUnk ) = 0;
// DECOMP: endsoft
};

void DestroyPasteData( CUtlVector< KeyValues * > &list );	// 0x4d0c10 (toolutils)

// DECOMP: soft
// The remote video provider global (0x10f32d28) and the material wrapper allocated per film clip.
extern void *g_pRemoteVideoProvider_f32d28;
class CRemoteVideoMaterial_Soft
{
public:
	CRemoteVideoMaterial_Soft( void *pProvider );	// 0x2dbe60 (size 0x30)
	char m_pad[ 0x30 ];
};
// DECOMP: endsoft

// sizeof 0x710 (alloc 1808); constructor 0x2b9b90
class CMovieDoc : public CBaseElementPropertiesChoices, public IDmNotify, public IClipboardCleanup, public IDmeElementCreated,
	public IGlobalTimeDisplayModeHasChangedListener
{
public:
	// IElementPropertiesChoices (+0)
	virtual const char *GetElementChoiceString( const char *pChoiceListType, CDmElement *pElement,
		const char *pAttributeName, bool bArrayElement, CDmElement *pValue );	// slot 4, 0x275ea0
	virtual bool GetElementChoiceList( const char *pChoiceListType, CDmElement *pElement,
		const char *pAttributeName, bool bArrayElement, ElementChoiceList_t &list );	// slot 3, 0x27bd70
	// IClipboardCleanup (+8)
	virtual void ReleaseClipboardData( CUtlVector< KeyValues * > &list );		// 0x27afe0
	// IDmeElementCreated (+0xc)
	virtual void OnElementCreated( CDmElement *pElement );					// 0x27b040
	// IGlobalTimeDisplayModeHasChangedListener (+0x10)
	virtual void OnGlobalTimeDisplayModeChanged( int nUnk );				// 0x277800
	// IDmNotify (+4)
	virtual void NotifyDataChanged( const char *pReason, int nNotifySource, int nNotifyFlags );	// 0x2b2aa0
	void OnDataChanged( const char *pReason, int nNotifySource, int nNotifyFlags );			// 0x2b1280 (vprof name)
	// Donor moviedoc.h GetSelectedClips without the SelectionType_t argument (one selection, m_selectedClips).
	CDmeCamera *GetWorkCamera();					// 0x278a40
	bool IsDirty();									// 0x275f10 (m_b15)
	bool IsSuppressingRecording() const;			// 0x277760
	CDmeFilmClip *GetCurrentMovie();				// 0x278e90
	template< class clipType > void GetSelectedClips( CUtlVector< clipType * > &list, bool bSortByTime );	// <CDmeClip> 0x15f630
	// donor names (round 12b)
	void SetCameraDirty();							// 0x2770a0 (SFM: sets +0x4a, then RefreshAll)
	bool IsLightingEnabled() const;					// 0x2776e0
	void UpdateWorkCameraHierarchy( bool bFireChangeListeners );	// 0x2926a0
	void FreezeWorkCamera();						// 0x2927e0
	void UnFreezeWorkCamera();						// 0x2927f0
	class CDmeDag *GetWorkCameraParent();			// 0x284c20
	int GetDepthOfFieldQuality( const CDmeCamera *pCamera ) const;	// 0x28d6b0
	bool IsSessionDepthOfFieldEnabled() const;		// 0x28d130
	bool SessionOverrideDepthOfFieldQuality() const;	// 0x28d430
	int SessionOverrideDepthOfFieldQualityValue() const;	// 0x28d4d0
	void GetGameModelOperators_R( class CDmeDag *scene, CUtlVector< class IDmeOperator * > &operators );	// 0x2790a0
	void GetGameModelOperatorsForClip_R( CDmeFilmClip *pFilmClip, DmeTime_t time, DmeTime_t sampleTime, CUtlVector< class IDmeOperator * > &operators );	// 0x27db70
	CDmeFilmClip *FindFilmClipAtTime( CDmeClip *pClip, DmeTime_t t, bool bSkipMuted );	// 0x27c690
	bool SlugOrNoClip( DmeTime_t time );				// 0x27df10
	bool OpaqueOverlay( DmeTime_t time );				// 0x291520
	void UpdateEntityVisibility();						// 0x292550
	bool ShouldDrawGameRenderable( GameRenderFlags_t flag );	// 0x2923c0
	bool ShouldDrawEntity( unsigned int handle, void *sr );		// 0x292450 (HTOOLHANDLE, EntitySearchResult)
	CDmElement *GetMovieSettings() const;				// 0x28bf40
	void StartTrackingMidiTime( uint nMidiDeviceID );	// 0x278d10
	void OnFinishNarration();							// 0x2a82a0
	class CDmeSoundClip *CreateGameSoundAtTime( CDmeTrack *pTrack, const char *pSoundName, bool bUnk, DmeTime_t time );	// 0x27d740
	void Pause();										// 0x2b4790
	// donor AddClip(s)ToSelection without the SelectionType_t argument
	void AddClipToSelection( bool bAllowMultipleSelections, CDmeClip *pClip );	// 0x2a6020
	void AddClipsToSelection( bool bAllowMultipleSelections, CUtlVector< CDmeClip * > &clips );	// 0x2a5e40
// DECOMP: soft
	void GetSessionMovieDirectory_28ee00( char *pOut, int nLen );	// 0x28ee00 (directory of the movie settings "filename")
	void GetSessionMovieQtlFilename_28ea80( char *pOut, int nLen );	// 0x28ea80 (movie "filename" + ".qtl")
	void GetSessionMovieOutputFilename_28ebf0( char *pOut, int nLen );	// 0x28ebf0 (movie "filename" + "." + videoTarget extension)
// DECOMP: endsoft
	CDmeDag *GetWorkCameraParentInline();				// body of 0x284c20, inlined by 0x2926a0
	// FindFilmClipAtTime without the mute tests, as inlined by its callers
	CDmeFilmClip *FindFilmClipAtTimeInline( CDmeClip *pClip, DmeTime_t t );
private:
	void RenderOverlaysFromClip( CDmeFilmClip *pFilmClip, DmeTime_t time, Rect_t &currentRect, Rect_t &totalRect );	// 0x27dc30
	void RenderEffects( DmeTime_t time, Rect_t &currentRect, Rect_t &totalRect );	// 0x291440
	void RenderEffectsFromClip( CDmeFilmClip *pFilmClip, DmeTime_t time, Rect_t &currentRect, Rect_t &totalRect );	// 0x2912c0
	void SetupStateForEffects( Rect_t &currentRect );	// 0x27dd10
	void CleanupStateForEffects( void );				// 0x27de80
	void AddOldParticleSystemsToSceneGraph( CDmeDag *pDag, CDmeCamera *pFirstPersonCamera );	// 0x296f50
	void AddParticleSystemsToSceneGraph( CDmeDag *pDag, CDmeCamera *pFirstPersonCamera );	// 0x297080
public:

// DECOMP: soft
	bool ShouldDrawFocalPlane_275ec0() const;			// 0x275ec0
	bool ShouldDrawCameraFrustum_275ed0() const;	// 0x275ed0
	bool ShouldDrawViewTargets_275ee0() const;		// 0x275ee0
	void SetToolUnk_277860( int nUnk );							// 0x277860 (this unused)
	const char *GetMovieFileExtension_277a50( int nFormat );	// 0x277a50 (1 avi .. 8 jpeg)

	// Clip time operations: a CMovieDoc member pointer applied to the clip selection or the film track group.
	typedef void ( CMovieDoc::*ClipTimeOp_t )( CDmeClip *pParent, CDmeClip *pClip, DmeTime_t time );
	int GetSelectedClipCount_16b6d0();												// 0x16b6d0
	void ApplyClipOpToTrackGroup_29a270( ClipTimeOp_t op, const char *pUndoDesc, CDmeTrackGroup *pTrackGroup, DmeTime_t time );	// 0x29a270
	void ApplyClipOpToSelection_29a540( ClipTimeOp_t op, const char *pUndoDesc, CDmeFilmClip *pFilmClip, DmeTime_t time );		// 0x29a540
	void ApplyClipOp_29a800( ClipTimeOp_t op, const char *pUndoDesc, DmeTime_t time );	// 0x29a800
	void RollInClip_276200( CDmeClip *pParent, CDmeClip *pClip, DmeTime_t time );		// 0x276200
	void RollOutClip_276260( CDmeClip *pParent, CDmeClip *pClip, DmeTime_t time );		// 0x276260
	void StickOutClip_296c90( CDmeClip *pParent, CDmeClip *pClip, DmeTime_t time );		// 0x296c90
	void StickInClip_2b3b90( CDmeClip *pParent, CDmeClip *pClip, DmeTime_t time );		// 0x2b3b90
	void RollInPosition_29a8a0( DmeTime_t time );		// 0x29a8a0
	void StickOutPosition_29a8c0( DmeTime_t time );		// 0x29a8c0
	void RollOutPosition_29a8e0( DmeTime_t time );		// 0x29a8e0
	void StickInPosition_2b3d90( DmeTime_t time );		// 0x2b3d90
	void ApplyClipOpToClip_278b70( ClipTimeOp_t op, const char *pUndoDesc, CDmeClip *pClip, DmeTime_t time );	// 0x278b70
	void RollInClipPosition_278bf0( CDmeClip *pClip, DmeTime_t time );		// 0x278bf0
	void RollOutClipPosition_278c20( CDmeClip *pClip, DmeTime_t time );	// 0x278c20
	void StickOutClipPosition_296e00( CDmeClip *pClip, DmeTime_t time );	// 0x296e00
	void StickInClipPosition_2b3db0( CDmeClip *pClip, DmeTime_t time );	// 0x2b3db0

	bool IsPaused_27c530();											// 0x27c530
	DmeTime_t ToGlobalTime_27c580( DmeTime_t t, bool bClamp );			// 0x27c580
	void SetDrawWorldOnly_27caf0( bool bWorld );					// 0x27caf0
	DmeTime_t SnapTime_298ad0( DmeTime_t t, int nUnk );				// 0x298ad0
	DmeTime_t GetCurrentTime_29a950();								// 0x29a950
	void SetCurrentTime_2b2de0( DmeTime_t t, int a, int b, int c, int d );	// 0x2b2de0
	void StepForward_2b4510();										// 0x2b4510 (+0.5 s)
	void StepBackward_2b4560();										// 0x2b4560 (-0.5 s)
	void UpdateUnk_29a030( bool bUnk );								// 0x29a030
	void SetUnk6c0_29fe90( bool bUnk );								// 0x29fe90
	void ClearUnk69c_29a900();										// 0x29a900
	void ResetPortalState_29ada0();									// 0x29ada0 (inlines RemoveAllPortals)
	void RemoveAllTempEnts_27c780(); void RemoveAllOldParticleSystems_27c830(); void RemoveAllParticleSystems_27c8e0(); void Unk_28f380(); void Unk_2989e0();
	void RefreshAll_275f50();										// 0x275f50 (this unused)
	void RemoveAllAndRefresh_29ae40();								// 0x29ae40
	// round 4
	CDmElement *GetRenderSettings_28bee0();				// 0x28bee0 (root "settings" -> "renderSettings")
	DmeFramerate_t GetFramerate()
	{
		CDmElement *pSettings = GetRenderSettings_28bee0();
		return DmeFramerate_t( pSettings ? pSettings->GetValue< float >( "frameRate", 24.0f ) : 24.0f );
	}
	DmeTime_t SnapTimeToFrame( DmeTime_t t )
	{
		return t.TimeAtCurrentFrame( GetFramerate(), ROUND_NEAREST );
	}
	DmeTime_t SnapTimeToFrameRef( const DmeTime_t &t )
	{
		return t.TimeAtCurrentFrame( GetFramerate(), ROUND_NEAREST );
	}
	void StepToPrevFrame_2b43f0();						// 0x2b43f0
	void StepToNextFrame_2b4480();						// 0x2b4480
	DmeTime_t GetTime_29aa20();							// 0x29aa20
	void Reset_29ae60( bool bResetTime );				// 0x29ae60
	void Throw_2a0980( float flUnk );					// 0x2a0980
	DmeTime_t SnapToFrame_2a0a20( const DmeClipStack_t &stack, DmeTime_t t, bool bUnk );	// third arg unused	// 0x2a0a20
	void Unk_2b4790();									// 0x2b4790
	const char *GetMapName_2a2210();					// 0x2a2210
	void Disconnect_2b4a00();							// 0x2b4a00
	void Play_2b4a90( DmeTime_t t, bool bUnk );			// 0x2b4a90
	bool TestSnapCandidate_2a0ac0( DmeTime_t t, DmeTime_t candidate, DmeTime_t *pBest, DmeTime_t *pBestDist,
		DmeTime_t tMin, DmeTime_t tMax, bool bFrameSnap );	// 0x2a0ac0
	bool TestSnapCandidate_2a0b40( DmeTime_t t, DmeTime_t candidate, DmeTime_t *pBest, DmeTime_t *pBestDist,
		DmeTime_t tMin, DmeTime_t tMax, bool bFrameSnap, void **ppBestSource, void *pSource );	// 0x2a0b40
	DmeTime_t ToGlobalTimeFromClip_27c5e0( CDmeClip *pClip, DmeTime_t t, bool bClamp );	// 0x27c5e0
	// round 5
	void ProcessMessage_29de00( int hSender, KeyValues *pMsg );	// 0x29de00 (CIFMTool::PostToolMessage forwards)
	CDmeFilmClip *FindFilmClipAtTime_27c690( CDmeClip *pClip, DmeTime_t t, bool bSkipMuted );	// 0x27c690 (this unused)
	// round 6
	void SetUnk15_275f20( bool b );								// 0x275f20
	void RefreshOfType_275fa0( int nType );						// 0x275fa0
	void SetUnk68d_2762d0( bool b );							// 0x2762d0
	bool IsUnk68dOr68e_2762f0();								// 0x2762f0
	bool GetUnk68e_276310();									// 0x276310
	bool IsInGame_276320();							// 0x276320 (this unused)
	DmeTime_t ToChildMediaTime_276330( DmeTime_t t, bool bClamp );		// 0x276330
	DmeTime_t FromChildMediaTime_276360( DmeTime_t t, bool bClamp );	// 0x276360
	DmeTime_t ToChildMediaDuration_276390( DmeTime_t t );				// 0x276390
	DmeTime_t FromChildMediaDuration_2763b0( DmeTime_t t );			// 0x2763b0
	bool IsPlaying_2763d0();									// 0x2763d0
	void SetUnk49c_2763e0( int n, bool b );						// 0x2763e0
	int GetUnk494_276420();										// 0x276420
	void SetUnk494_276430( int n );								// 0x276430
	bool HasUnk498_276440();									// 0x276440
	void SetUnk6a4_276460( bool b );							// 0x276460
	void MakeNameUniqueInPreset_276470( CDmElement *pElement, class CDmePreset *pPreset );	// 0x276470 (this unused)
	bool GetClipImageFileName_276490( CDmElement *pClip, char *pBuf, int nBufLen );		// 0x276490 (this unused)
	bool GetUnk228_276500();									// 0x276500
	__int64 GetUnk288_276510();									// 0x276510
	__int64 GetUnk290_276520();									// 0x276520
	int GetUnk298_276530();										// 0x276530
	bool HasUnk4a4_276540();									// 0x276540
	bool GetUnk478_276550();									// 0x276550
	bool GetUnk479_276560();									// 0x276560
	bool IsUnk478Or479_276570();								// 0x276570
	bool IsAnyStateActive_276590();								// 0x276590 (m_nUnk480[0..2] == 2)
	bool IsUnk490Active_2765c0();								// 0x2765c0
	void SetSessionShowingFocalPlane_278830( bool bEnable );		// 0x278830 (then RefreshAll)
	void SetSessionShowingCameraFrustum_278850( bool bEnable );	// 0x278850
	void SetSessionShowingViewTargets_278870( bool bEnable );	// 0x278870
	bool IsUnk_2770f0();										// 0x2770f0 (!m_b228 && !m_b2a8 && m_b6c0)
	void SetFlag49_277750( bool b );							// 0x277750
	const char *GetString1ec_2777f0();							// 0x2777f0
	void SetFlag464_276c60();									// 0x276c60
	void MsgFunc_OnEngineLevelLoadingStarted( int hSender, KeyValues *pMsg );	// 0x276be0 (vprof name; argument types from m_MessageHandlers)
	void CropToAspect_276c70( const Rect_t *pOut, Rect_t *pCapture );	// 0x276c70 (this unused)
	void UpdateVideoCacheDir_275d90( const char *pFileName );	// 0x275d90 (this unused; remote video cache per session)
	void SetDocumentFilename_278f90( const char *pFullPath );	// 0x278f90 (donor SetDocumentFilename, no dirty flag)
	void UpdatePlayTime_278c50( DmeTime_t t );					// 0x278c50 (while playing from m_t698)
	void SetTimeDisplayMode_27ade0( int nMode );					// 0x27ade0 (undo-less notify scope)
	bool GetFlag49_277740();									// 0x277740
	CDmElement *GetElement6bc_27adc0();							// 0x27adc0
	CDmElement *GetElement708_27e530();							// 0x27e530
	int GetActiveViewportIndex_2770b0();						// 0x2770b0
	void NextTimeDisplayMode_27ae40();							// 0x27ae40 (cycles 4 modes)
	// round 13
	void Unk_2a6920();											// 0x2a6920 (rebuilds m_map63c, resets m_n638)
	void Unk_2a6640( DmeClipStack_t &stack );					// 0x2a6640 (recursive over film clips)
	void ReadPixelsFromSampleTexture_27e000( int nSample, int x, int y, int width, int height, unsigned char *data, enum ImageFormat dstFormat );	// 0x27e000 (donor ReadPixelsFromLDRResultTexture)
	// donor SelectInTrack (vprof name); SFM drops SelectionType_t and adds a clear-selection flag
	void SelectInTrack( class CDmeTrack *pTrack, bool bSelectToRight, DmeTime_t localTime, bool bClearSelection );	// 0x2a60d0
	void RenderEffectsOnBlack_2af690();					// 0x2af690
	void Unk_2ae740( DmeTime_t t0, DmeTime_t t1 );		// 0x2ae740
	void DestroySnapshot_2932a0( class CDmAttribute *pSnapshotArray );	// 0x2932a0 (destroys the GetSnapshotArray elements)
	void SetupPlayerSampleView_2774f0( int x, int y, int w, int h, int nSample, class CViewSetup &viewSetup, int &nDrawFlags );	// 0x2774f0 (donor SetupSampleView player branch)
// DECOMP: endsoft

	char m_pad14;
	bool m_b15;						// +0x15 (0x275f20 forwards changes to the tool)
	char m_pad16[ 0x18 - 0x16 ];
	bool m_b18;						// +0x18 (set around 0x29ae40)
	char m_pad19[ 0x48 - 0x19 ];
	bool m_bSuppressRecording;		// +0x48 (donor name; IsSuppressingRecording)
	bool m_b49;						// +0x49 (0x277750)
	bool m_b4a;						// +0x4a (set before RefreshAll)
	char m_pad4b;
	bool m_b4c;						// +0x4c (cleared on disconnect)
	char m_pad4d[ 0x80 - 0x4d ];
	CDmeHandle< CDmElement > m_hRoot;	// +0x80
	CDmeHandle< CDmeFilmClip > m_hCurrentMovie;	// +0x84 (donor name; GetCurrentMovie)
	CUtlVector< DmElementHandle_t > m_clipStack;		// +0x88 (Tail() = current film clip)
	char m_pad9c[ 0xb8 - 0x9c ];
	CUtlVector< DmElementHandle_t > m_selectedClips;	// +0xb8
	char m_padcc[ 0x1ec - 0xcc ];
	CUtlString m_str1ec;			// +0x1ec (0x2777f0)
	char m_pad1f0[ 0x228 - 0x1ec - sizeof( CUtlString ) ];
	bool m_b228;					// +0x228
	char m_pad229[ 0x230 - 0x229 ];
	int m_n230;						// +0x230 (frame, used when m_b228)
	char m_pad234[ 0x288 - 0x234 ];
	__int64 m_n288;					// +0x288 (returned in edx:eax by 0x276510)
	__int64 m_n290;					// +0x290 (0x276520)
	int m_n298;						// +0x298 (0x276530)
	char m_pad29c[ 0x2a8 - 0x29c ];
	bool m_b2a8;					// +0x2a8
	char m_pad2a9[ 0x430 - 0x2a9 ];
	int m_nRecordStartTime;			// +0x430 (DmeTime_t tms, INT_MIN = invalid)
	bool m_bRecordingIntoClip;		// +0x434 (donor name)
	char m_pad435[ 0x464 - 0x435 ];
	bool m_b464;					// +0x464 (set by 0x276c60)
	char m_pad465[ 0x468 - 0x465 ];
	CDmeHandle< CDmeFilmClip > m_hRecordingClip;	// +0x468 (donor name)
	char m_pad46c[ 0x474 - 0x46c ];
	CDmeHandle< CDmeTrack > m_hRecordingNarrationTrack;	// +0x474 (donor name; OnFinishNarration)
	bool m_b478;					// +0x478
	bool m_b479;					// +0x479
	char m_pad47a[ 2 ];
	int m_n47c;						// +0x47c
	int m_nUnk480[ 4 ];				// +0x480 (states, 2 = active)
	int m_n490;						// +0x490 (also checked by 0x2a0980)
	int m_n494;						// +0x494
	int *m_p498;					// +0x498 (tested non-null and *p != 0)
	int m_n49c;						// +0x49c
	bool m_b4a0;					// +0x4a0
	char m_pad4a1[ 3 ];
	int m_n4a4;						// +0x4a4
	// Message handlers by KeyValues name (node 24 bytes: the 8-byte member pointer is 8-aligned after the key).
	typedef void ( CMovieDoc::*MessageHandler_t )( int hSender, KeyValues *pMsg );
	CUtlDict< MessageHandler_t, unsigned short > m_MessageHandlers;	// +0x4a8 (0x1c bytes)
	char m_pad4c4[ 0x590 - 0x4c4 ];
	CUtlVector< DmElementHandle_t > m_tempEnts;				// +0x590
	char m_pad5a4[ 0x5cc - 0x5a4 ];
	CUtlVector< DmElementHandle_t > m_oldParticleSystems;	// +0x5cc
	CUtlVector< DmElementHandle_t > m_particleSystems;		// +0x5e0
	char m_pad5f4[ 0x614 - 0x5f4 ];
	int m_nPortalCount;			// +0x614 (zeroed by RemoveAllPortals)
	char m_pad618[ 0x638 - 0x618 ];
	int m_n638;						// +0x638 (-1 after a time reset)
	CUtlMap< DmeTime_t, CUtlSymbolLarge, int > m_map63c;	// +0x63c (rebuilt by 0x2a6920 from the current movie)
	CUtlSymbol m_CurrentNarrationFile;	// +0x660 (donor name)
	DmeTime_t m_narrationStartTime;		// +0x664 (donor name)
	DmeTime_t m_PostNarrationResetTime;	// +0x668 (donor name)
	char m_pad66c[ 0x678 - 0x66c ];
	CDmeHandle< CDmeCamera > m_hWorkCamera;	// +0x678 (GetWorkCamera)
	char m_pad67c[ 0x684 - 0x67c ];
	DmeTime_t m_curTime;			// +0x684 (passed to CIFMTool 0x2beef0)
	char m_pad688[ 0x68d - 0x688 ];
	bool m_b68d;					// +0x68d
	bool m_b68e;					// +0x68e
	char m_pad68f;
	int m_n690;						// +0x690 (engine HostFrameCount at play start)
	bool m_b694;					// +0x694 (playing from m_t698)
	bool m_b695;					// +0x695
	char m_pad696[ 2 ];
	DmeTime_t m_t698;				// +0x698 (play start time)
	bool m_b69c;					// +0x69c
	char m_pad69d[ 0x6a0 - 0x69d ];
	float m_fl6a0;					// +0x6a0 (0x2a0980)
	bool m_b6a4;					// +0x6a4
	char m_pad6a5[ 0x6b8 - 0x6a5 ];
	bool m_bWorkCameraFrozen;		// +0x6b8 (donor name; Freeze/UnFreezeWorkCamera)
	char m_pad6b9[ 3 ];
	CDmeHandle< CDmElement > m_h6bc;	// +0x6bc (0x27adc0)
	bool m_b6c0;					// +0x6c0 (0x29fe90)
	bool m_bDrawFocalPlane;			// +0x6c1
	bool m_bDrawCameraFrustum;		// +0x6c2
	bool m_bDrawViewTargets;		// +0x6c3
	char m_pad6c4[ 0x6cc - 0x6c4 ];
	// +0x6cc flag byte (bit 4 = teleport sets FOV, bit 6 = lighting enabled)
	bool m_bFlag6cc0 : 1;
	bool m_bFlag6cc1 : 1;
	bool m_bFlag6cc2 : 1;
	bool m_bFlag6cc3 : 1;
	bool m_bTeleportSetsFOV : 1;
	bool m_bFlag6cc5 : 1;
	bool m_bLightingEnabled : 1;	// donor name
	char m_pad6cd[ 0x6d0 - 0x6cd ];
	int m_n6d0;						// +0x6d0 (index of the active viewport tool)
	char m_pad6d4[ 0x708 - 0x6d4 ];
	CDmeHandle< CDmElement > m_h708;	// +0x708 (0x27e530)
	char m_pad70c[ 0x710 - 0x70c ];
};

#endif // SFM_SHELL_QT_MOVIEDOC_H
