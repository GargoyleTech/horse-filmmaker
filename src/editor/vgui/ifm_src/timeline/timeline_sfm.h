// Lane "timeline": SFM-era glue shared by the edited donor sources in this directory.
#ifndef IFM_SFM_TIMELINE_SFM_H
#define IFM_SFM_TIMELINE_SFM_H

// SFM: the donor global g_pMovieMaker is the stock global at 0x10f32568, already named ifm_g_pIFMTool by the
// viewport port (C linkage). Declare it first so moviemaker.h's 'extern CIFMTool *g_pMovieMaker' becomes a
// redeclaration of the same C-linkage object.
class CIFMTool;
extern "C" CIFMTool *ifm_g_pIFMTool;
#define g_pMovieMaker ifm_g_pIFMTool

// SFM: "is the head fixed / playback locked" became a free function at 0xa05e0 (stock CFilmStripPanel::OnMouseReleased
// 0x2473f0 +0xf9 calls it where the donor calls CMovieDoc::IsHeadFixed()). Name shared with other lanes' soft fact.
// DECOMP: soft
bool IsPlaybackLocked_a05e0();
// SFM: frame-snapping query became a free function taking an int (0xa75d0; CFilmStripPanel::OnCursorMovedThrow
// 0x248040 +0x6e push 0 / call), replacing CMovieDoc::IsUsingFrameSnapping(). Name shared with other lanes.
bool Unk_a75d0( int a1 );
// SFM: the "Compact clips" body moved into a cdecl free function taking the track group (0x17c8c0; its address is
// also taken by the action registration at 0x172fa0). CClipTimeline::OnCompact (0x20d5a0) just forwards to it.
class CDmeTrackGroup;
void Unk_0017c8c0( CDmeTrackGroup *pTrackGroup );
// SFM: CMovieDoc::EstimateMediaRange became a cdecl free function (0x17e680; PaintMediaPreview 0x21b710 +0x22c pushes
// clip and both time refs and pops 0xc). Name shared with other lanes' soft fact.
class CDmeClip;
class DmeTime_t;
bool EstimateMediaRange_17e680( CDmeClip *pClip, DmeTime_t &localStartTime, DmeTime_t &localEndTime );
// DECOMP: endsoft

// SFM: CIFMTool grew by 12 bytes before its document pointer: the inline CIFMTool::GetDocument() reads +0x344 in
// stock (0x20c330 +0x1a; also shell_qt/animation_qt NOTES) where the donor moviemaker.h layout has +0x338.
class CMovieDoc;
struct SFMIFMToolDocView_Soft
{
	char		m_pad[ 0x344 ];
	CMovieDoc	*m_pDoc;
};
inline CMovieDoc *SFM_GetIFMDocument()
{
	return reinterpret_cast< SFMIFMToolDocView_Soft * >( ifm_g_pIFMTool )->m_pDoc;
}

#endif
