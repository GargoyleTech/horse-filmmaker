//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef DMETRANSFORMPATHRENDERABLE_H
#define DMETRANSFORMPATHRENDERABLE_H
#ifdef _WIN32
#pragma once
#endif

#include "movieobjects/DmeChannel.h"
#include "movieobjects/DmeDag.h"
#include "datamodel/dmehandle.h"

class CDmeClip;
class CDmeGameModel;
class CMaterialReference;
class CViewPortArea;
class CMovieDoc;

struct LogPreview_t;

struct LookupHelper_t
{
	LookupHelper_t() : timeOffset( DMETIME_INVALID ),
		start( DMETIME_INVALID ), end( DMETIME_INVALID ), 
		m_TimeState()
	{
	}

	LookupHelper_t( const LookupHelper_t &src )
	{
		timeOffset = src.timeOffset;
		start = src.start;
		end = src.end;
		channel = src.channel;
		m_TimeState = src.m_TimeState;
	}

	static bool LessFunc( const LookupHelper_t &lhs, const LookupHelper_t &rhs )
	{
		if ( !lhs.channel || !rhs.channel )
			return false;

		return lhs.channel->GetSortKey() < rhs.channel->GetSortKey();
	}

	DmeTime_t							timeOffset;
	DmeTime_t							start;
	DmeTime_t							end;
	CDmeHandle< CDmeChannel >			channel;
	TimeState_t							m_TimeState;
};

typedef CUtlRBTree< LookupHelper_t, int > LookupHelperTree_t;

enum
{
	DMETRANSFORMPATH_FLAG_NONE = 0,
	DMETRANSFORMPATH_FLAG_DRAWBOX	= (1<<0),
	
	DMETRANSFORMPATH_FLAG_CURTIME	= (1<<2),
	DMETRANSFORMPATH_FLAG_HOLDEDGE	= (1<<3),
	DMETRANSFORMPATH_FLAG_LEFT_FALLOFFEDGE = (1<<4),
	DMETRANSFORMPATH_FLAG_RIGHT_FALLOFFEDGE = (1<<5),

	DMETRANSFORMPATH_FLAG_DRAWBUMPER	= (1<<6),
	DMETRANSFORMPATH_FLAG_DRAWBOOKMARK  = (1<<7),
};

struct DmeTransformRefreshInfo
{
	DmeTime_t	m_tKeyTime;
	int			m_nFlags;

	static bool Less( const DmeTransformRefreshInfo& lhs, const DmeTransformRefreshInfo& rhs )
	{
		return lhs.m_tKeyTime < rhs.m_tKeyTime;
	}
};

struct Path_t
{
	Path_t() : m_bParentValid( false )
	{
	}

	DmeTime_t		globaltime;

	void			GetAbsMatrix( const Vector &vecLocal, matrix3x4_t &mat, const matrix3x4_t *pParentDag = NULL );
	void			GetAbsOrigin( const Vector &vecLocal, Vector &pos, const matrix3x4_t *pParentDag = NULL );

	matrix3x4_t		m_Matrix;
	bool			m_bParentValid;
	matrix3x4_t		m_ParentToWorld;
	matrix3x4_t		m_WorldToParent;
	matrix3x4_t		m_LocalToParent;
	int				m_nFlags;
	float			pulseTime;
};

namespace vgui
{
	class Panel;
	class IScheme;
};

struct TransformPathContext_t 
{
public:
	TransformPathContext_t();

	TransformPathContext_t &operator=( const TransformPathContext_t &src )
	{
		if ( &src == this )
			return *this;

		m_hShot				= src.m_hShot;
		m_hTargetDag		= src.m_hTargetDag;
		m_hLogChannel		= src.m_hLogChannel;
		m_hControl			= src.m_hControl;
		m_hChannelList		= src.m_hChannelList;
		m_hLog				= src.m_hLog;
		m_hRoot				= src.m_hRoot;
		MatrixCopy( src.m_matModelTransform, m_matModelTransform );
		m_hParentDag		= src.m_hParentDag;

		for ( int i = src.m_rbHelper.FirstInorder(); i != src.m_rbHelper.InvalidIndex(); i = src.m_rbHelper.NextInorder( i ) )
		{
			m_rbHelper.Insert( src.m_rbHelper[ i ] );
		}
		return *this;
	}
	
	void Init( CDmeFilmClip *pShot, CDmElement *pControl, CDmeDag *pParentDag );
	void SetParentDag( CDmeDag *pParentDag );

	CDmeHandle< CDmeFilmClip >		m_hShot;
	CDmeHandle< CDmeDag >			m_hTargetDag;
	CDmeHandle< CDmeChannel >		m_hLogChannel;

	CDmeHandle< CDmElement >		m_hControl;
	// List of all channels that can possibly influence the m_hTargetDag world position!!! (including traversing through constraint operators)
	CUtlVector< CDmeHandle< CDmeChannel > > m_hChannelList;
	CUtlVector< LookupHelper_t >	m_vecChannelHelpers;
	CUtlVector< CDmeHandle< CDmeOperator > > m_hOperatorList; 
	CDmeHandle< CDmeLog >			m_hLog;
	CDmeHandle< CDmeDag >			m_hRoot;

	LookupHelperTree_t				m_rbHelper;
	matrix3x4_t						m_matModelTransform;

	CDmeHandle< CDmeDag >			m_hParentDag;
};

class CDmeTransformPath
{
public:
	CDmeTransformPath();	// SFM: no argument (0x305480)
	~CDmeTransformPath();

	void		Init( CDmeFilmClip *pShot, CDmElement *pControl, bool bClearLocalOffset, CDmeDag *pParentDag, bool buildHierarchy = true );

	void		ResampleLogs( TransformPathContext_t &context, bool bTimeSelection );
	void		RebuildHierarchy( TransformPathContext_t &context );

	void		DoPaint( CDmeDag *pParent );
	// SFM: the paint entry takes the animation set clip, a 2D offset, the viewport world->screen matrix and a flag
	// (0x3071f0, ret 0x14; CViewPortArea::PaintTransformPath 0x316f30 +0x191). Parameter names inferred.
	// DECOMP: soft
	void		DoPaint_3071f0( CDmeFilmClip *pClip, CDmeDag *pParent, const int *pOffset, const VMatrix &worldToScreen, bool bManipulating );
	// DECOMP: endsoft

	bool		GetBoneToWorldAtTime( matrix3x4_t &boneToWorld, DmeTime_t t );
	bool		GetBoneToWorldAtTime( matrix3x4_t &boneToWorld, matrix3x4_t &boneMatrix, DmeTime_t t );

	static void BuildLogLookupTimes( CDmeClip *pClip, DmeTime_t time, CUtlVector< CDmeHandle< CDmeChannel > > &vecChannels, LookupHelperTree_t& helper );
	static void SetChannelTimeAndPlayBackFromLogs( DmeTime_t curtime, LookupHelperTree_t& helper, CUtlVector< CDmeHandle< CDmeChannel > > &vecChannels, CUtlVector< CDmeHandle< CDmeOperator > > &vecOperators );
	static void RestoreChannelTimeAndOperateFromLogs( LookupHelperTree_t& helper, CUtlVector< CDmeHandle< CDmeChannel > > &vecChannels, CUtlVector< CDmeHandle< CDmeOperator > > &vecOperators );
		

	void	ApplySchemeSettings( vgui::IScheme *pScheme );

	// SFM: the stock control getter is 0x2ff9a0 (reads the handle at +0x34; called by CViewPortArea 0x3133f0 /
	// 0x313fb0). The wrong 0x190eb0 fact was retracted by fact_fixes.json (round 5: soft placeholder removed).
	CDmElement *GetControl();

	void	SetActive( bool bState );
	bool	IsActive() const;

	void	OnPreviewChanged( enum EPreviewChangeType eChangeType );
	void	OnRebuildHierarchy();

	void	CopyFrom( const CDmeTransformPath &src );
	const TransformPathContext_t &GetContext() const;
	void	UpdateWorldPoint( DmeTime_t t );

	const Vector &GetAbsOrigin() const;
	void		SetAbsOrigin( DmeTime_t t, const Vector &pos, bool resampleLogs = true );
	const Vector &GetLocalOrigin() const;
	void		SetLocalOrigin( const Vector &pos );

	// SFM: path settings accessors (inlined into the CViewPortArea wrappers 0x313330..0x313650)
	bool		IsUsingKeyTimes() const { return m_bUseKeyTimes; }
	void		SetUseKeyTimes( bool bState ) { m_bUseKeyTimes = bState; ResampleLogs( m_Context, false ); }
	float		GetPathFramesPerSecond() const { return m_flPathFramesPerSecond; }
	void		SetPathFramesPerSecond( float flFPS ) { m_flPathFramesPerSecond = flFPS; ResampleLogs( m_Context, false ); }
	int			GetTransformPathDuration() const { return m_nTransformPathDuration; }
	void		SetTransformPathDuration( int nDuration ) { m_nTransformPathDuration = nDuration; ResampleLogs( m_Context, false ); }
	bool		ShowPathBumpers() const { return m_bShowPathBumpers; }
	void		SetShowPathBumpers( bool bShow ) { m_bShowPathBumpers = bShow; }
	bool		ShowBookmarks() const { return m_bShowBookmarks; }
	void		SetShowBookmarks( bool bShow ) { m_bShowBookmarks = bShow; }
	bool		IsPlotPointRelativeToWorkCamera() const { return m_bPlotPointRelativeToWorkCamera; }
	void		SetPlotPointRelativeToWorkCamera( bool bRelative ) { m_bPlotPointRelativeToWorkCamera = bRelative; ResampleLogs( m_Context, false ); }
	bool		IsPlotPointShowingPulse() const { return m_bPlotPointShowingPulse; }
	void		SetPlotPointShowingPulse( bool bUsePulse ) { m_bPlotPointShowingPulse = bUsePulse; }

protected:

	void		AddSamplesWorldPos( TransformPathContext_t &context, CUtlVector< Path_t > &list, CUtlRBTree< DmeTransformRefreshInfo, int >& rbKeyTimes, DmeClipStack_t &clipStack );

	void		SetLogLookupTimes_R( CDmeClip *pClip, DmeTime_t time, DmeTime_t sampleTime );
	bool		GetBoneToWorldAtTime( TransformPathContext_t &context, matrix3x4_t &boneToWorld, matrix3x4_t &boneMatrix, DmeTime_t t );

	void		ComputeFaceColor( Path_t &path, DmeTime_t t, const DmeLog_TimeSelection_t &params, int nFlags, Color &clr, Color &clrBorder, float &flMaxBorder ) const;
	void		DrawSampleList( CMovieDoc *pDoc, CViewPortArea *pPanel, CUtlVector< Path_t >& list, DmeLog_TimeSelection_t &params, bool bDrawLines, bool bDrawSelection );

	typedef CUtlRBTree< const CDmeChannel * > ChannelLookup_t;

	static void BuildLogLookupTimes_R( CDmeClip *pClip, DmeTime_t time, ChannelLookup_t &channelLookup, LookupHelperTree_t& helper );

	// SFM: no m_pArea (ctor 0x305480 takes no argument); the path settings moved here from CViewPortArea.
	// ctor 0x305480: +0 = 24.0f, +4 = 0, byte +8: bits 0,1,6 cleared, bits 2,3,4,7 set.
	float				m_flPathFramesPerSecond;	// SFM: +0x00 (CViewPortArea::SetPathFramesPerSecond 0x313390)
	int					m_nTransformPathDuration;	// SFM: +0x04 TransformPathDuration_t (SetTransformPathDuration 0x3135e0)
	bool				m_bUseKeyTimes : 1;			// SFM: +0x08 bit 0 (getter 0x313380)
	bool				m_bShowPathBumpers : 1;		// SFM: bit 1 (0x313570)
	bool				m_bShowBookmarks : 1;		// SFM: bit 2 (0x3135a0)
	bool				m_bPlotPointRelativeToWorkCamera : 1;	// SFM: bit 3 (0x313600)
	bool				m_bPlotPointShowingPulse : 1;	// SFM: bit 4 (0x313640)
	bool				m_bSFMUnknownBit5 : 1;		// SFM: bit 5, not set by the ctor
	bool				m_bActive : 1;				// SFM: bit 6 (ctor clears; position assumed)
	bool				m_bAutoComputeBounds : 1;	// SFM: bit 7 (ctor sets; position assumed)
	int					m_nSFMUnknown0c;			// SFM: +0x0c (ctor zeroes)
	
	DmeTime_t						m_tPulseResetTime;
	CUtlVector< Path_t >			m_WorldPos;


	TransformPathContext_t			m_Context;

	enum
	{
		COLOR_BEFORE,
		COLOR_LEFT_FALLOFF,
		COLOR_HOLD,
		COLOR_RIGHT_FALLOFF,
		COLOR_AFTER,

		COLOR_HEAD,
		COLOR_POINTOFINTEREST,

		COLOR_LEFT_FALLOFF_BUMPER,
		COLOR_RIGHT_FALLOFF_BUMPER,

		NUM_COLORS
	};
	enum
	{
		COLOR_FACE = 0,
		COLOR_BORDER,

		NUM_STYLES,
	};
	Color						m_Colors[ NUM_COLORS ][ NUM_STYLES ];
	Color						m_clrConnectorLine;
	Color						m_clrSelectionBox;
	Color						m_clrSelectionBoxBorder;
//	CMaterialReference			m_pWhite;	// SFM: gone (sizeof 0x140, ctor 0x305480 ends at +0x13c)

	Vector						m_vecLocal;
	Vector						m_vecWorld;
};

#endif // DMETRANSFORMPATHRENDERABLE_H
