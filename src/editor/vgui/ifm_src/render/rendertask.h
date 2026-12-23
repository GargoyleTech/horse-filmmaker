// retry/c0 round 2: soft views for the SFM comic render queue (stock 0x22b90..0x23890).
#ifndef C0_RENDERTASK_H
#define C0_RENDERTASK_H
#include "tier1/utlvector.h"
#include "datamodel/dmehandle.h"
#include "dmecomicpanel.h"
#include "dmecomicpage.h"

int GetComicRenderWidth();
int GetComicRenderHeight();

// DECOMP: soft
class CMovieDoc
{
public:
	void ReadPixelsFromLDRResultTexture_27e000( void *pView, int x, int y, int nWidth, int nHeight, unsigned char *pBuffer, int nFormat );
	bool IsSessionProgressiveRefinementEnabled() const;
};

class CComicSFMHelper
{
public:
	static CMovieDoc *GetMainDocumentFromMovieMaker();
	static DmeTime_t GetCurrentTimeFromMovieMaker();
	static void JumpToGlobalTimeInMovieMaker( DmeTime_t aGlobalTime, bool needsRedraw );
};

class CComicVGUIHelper
{
public:
	static long GetCurrentMilliseconds();
};

class CComicBookController
{
public:
	static CComicBookController *SharedController();
	bool Unk_IsExporting_2b40();
	void Unk_FinishExport_2dc0();
};

class CComicRenderBuffer
{
public:
	CComicRenderBuffer();
	CComicRenderBuffer( int nWidth, int nHeight );
	~CComicRenderBuffer();
	void Clear( unsigned char r, unsigned char g, unsigned char b, unsigned char a );
	CDmeComicPanel *GetPanel();
	void Update( CMovieDoc *pDoc, void *pView, DmeTime_t time );
	void SetPanel( CDmeComicPanel *pPanel );
	long GetTimeOfRendering();	// ICF 0xa2b20
	int GetState();	// ICF 0xeba60
	void SetState( int nState );	// ICF 0x22c10

	int m_nWidth;
	int m_nHeight;
	unsigned char *m_pData;
	long m_nTimeOfRendering;
	CDmeHandle< CDmeComicPanel > m_hPanel;
	int m_nState;
};

class CComicRenderTask
{
public:
	static void RequestRenderingOfPanelsForPage( CDmeComicPage *page );
	static void RequestRenderingOfPanelInMovieMaker( CDmeComicPanel *panel, bool bFlag );
	static void RemovePanelFromRendering( CDmeComicPanel *panel );
};

extern CUtlVector< CDmeComicPanel * > g_RenderQueue_f29c04;
extern CUtlVector< CComicRenderBuffer * > g_RenderBuffers_f29c18;
extern CUtlVector< CComicRenderBuffer * > g_UnusedRenderBuffers_f29c2c;
extern int g_nRenderCacheCountMinimum_e78634;

CComicRenderBuffer *Soft_FindRenderBufferForPanel_22e90( CDmeComicPanel *pPanel );
void Soft_FindOldestRenderBuffers_22ed0( CDmeComicPanel *pPanel, CComicRenderBuffer **ppSamePage, CComicRenderBuffer **ppOtherPage );
void Soft_ProcessRenderQueue_22f70();
int Soft_GetRenderStateForTime_23030( DmeTime_t time );
void Soft_MarkRenderingForTime_230a0( DmeTime_t time );
void Soft_ResetRenderQueue_23110();
void Soft_FinalizeRenderingForTime_23130( DmeTime_t time );
CComicRenderBuffer *Soft_GetFreeRenderBuffer_23220( CDmeComicPanel *pPanel );
void Soft_RenderPanel_23360( void *pView, CDmeComicPanel *pPanel );
void Soft_ReleaseOrphanRenderBuffers_236f0();
void Soft_UpdateRenderingForTime_237d0( void *pView, DmeTime_t time );
// DECOMP: endsoft
#endif
