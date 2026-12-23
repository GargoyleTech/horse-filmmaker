// Opt-in TU-local body of CMovieDoc::GetSelectedClips< T > (donor moviedoc.h template; accepted instances
// 0x15f630 <CDmeClip>, 0x953f0 <CDmeSoundClip>, 0x128c50 <CDmeFilmClip>, 0x15f330 <CDmeFXClip>, source
// sfm_editor/src/shell_qt/moviedoc_selclips_r12.cpp).
//
// Why: in stock the template body is in moviedoc.h, so every caller's TU compiles it. cl then knows that the
// call does not let `list` escape, and a local CUtlVector passed to it gets the stock destructor shape: one
// `if ( m_nGrowSize >= 0 && m_pMemory ) Free( m_pMemory )` with no stores, and no reload of the vector after
// later calls. With only a declaration (the usual soft prototype) cl must assume the address escapes and emits
// both Purges (+30..50 bytes). See sfm_editor/src/utl_dtor_fix/NOTES.md.
//
// Use:  #include "utl_dtor_fix/moviedoc_selclips.h"
//       ( ( CSelClipsDoc_UtlFix * )m_pDoc )->GetSelectedClips( selected, true );
// The call binds (soft) to the stock instance of the same T, which already carries the hard CMovieDoc name.
#pragma once
#include "tier1/utlvector.h"
#include "tier1/utlrbtree.h"
#include "datamodel/idatamodel.h"
#include "datamodel/dmelement.h"
#include "movieobjects/dmeclip.h"

// The template instances (template names are not covered by the soft region parser):
// DECOMP: soft=??$GetSelectedClips@VCDmeClip@@@CSelClipsDoc_UtlFix@@QAEXAAV?$CUtlVector@PAVCDmeClip@@V?$CUtlMemory@PAVCDmeClip@@H@@@@_N@Z
// DECOMP: soft=??$GetSelectedClips@VCDmeSoundClip@@@CSelClipsDoc_UtlFix@@QAEXAAV?$CUtlVector@PAVCDmeSoundClip@@V?$CUtlMemory@PAVCDmeSoundClip@@H@@@@_N@Z
// DECOMP: soft=??$GetSelectedClips@VCDmeFilmClip@@@CSelClipsDoc_UtlFix@@QAEXAAV?$CUtlVector@PAVCDmeFilmClip@@V?$CUtlMemory@PAVCDmeFilmClip@@H@@@@_N@Z
// DECOMP: soft=??$GetSelectedClips@VCDmeFXClip@@@CSelClipsDoc_UtlFix@@QAEXAAV?$CUtlVector@PAVCDmeFXClip@@V?$CUtlMemory@PAVCDmeFXClip@@H@@@@_N@Z
// DECOMP: soft
template< class T >
bool CSelClipsDoc_UtlFix_ClipStartLessFunc( T * const & lhs, T * const & rhs )
{
	return ( ( T * )lhs )->GetStartTime() < ( ( T * )rhs )->GetStartTime();
}

// View of a selection handle as the donor's CDmeHandle< CDmeClip > (conversion through GetElement).
struct CSelClipsDoc_UtlFix_Handle
{
	DmElementHandle_t m_handle;
	operator CDmeClip *() const { return static_cast< CDmeClip * >( g_pDataModel->GetElement( m_handle ) ); }
};

// CMovieDoc view: only the selection (+0xb8) is used.
class CSelClipsDoc_UtlFix
{
public:
	template< class clipType > void GetSelectedClips( CUtlVector< clipType * > &list, bool bSortByTime );

	char m_pad_UtlFix[ 0xb8 ];
	CUtlVector< DmElementHandle_t > m_selectedClips;	// +0xb8
};

template< class clipType >
void CSelClipsDoc_UtlFix::GetSelectedClips( CUtlVector< clipType * > &list, bool bSortByTime )
{
	CUtlVector< DmElementHandle_t > &selection = m_selectedClips;
	list.RemoveAll();
	int c = selection.Count();
	list.EnsureCapacity( c );

	if ( !bSortByTime )
	{
		int i;
		for ( i = 0; i < c; ++i )
		{
			clipType *pClip = CastElement< clipType >( ( CDmeClip * )( const CSelClipsDoc_UtlFix_Handle & )selection[ i ] );
			if ( pClip )
			{
				list.AddToTail( pClip );
			}
		}
		return;
	}

	CUtlRBTree< clipType *, int > sorted( 0, 0, CSelClipsDoc_UtlFix_ClipStartLessFunc< clipType > );

	int i;
	for ( i = 0; i < c; ++i )
	{
		clipType *pClip = CastElement< clipType >( ( CDmeClip * )( const CSelClipsDoc_UtlFix_Handle & )selection[ i ] );
		if ( pClip )
		{
			sorted.Insert( pClip );
		}
	}

	for ( i = sorted.FirstInorder(); i != sorted.InvalidIndex(); i = sorted.NextInorder( i ) )
	{
		list.AddToTail( sorted[ i ] );
	}
}
// DECOMP: endsoft
