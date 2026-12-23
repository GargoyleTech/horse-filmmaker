//========= Reconstructed SFM header (animation_logic lane) =========
//
// SelectionInfo_t / LogPreview_t / Context_t as the SFM build lays them out (same layout as
// dme_controls/baseanimationseteditorcontroller.h + sfmobjects/sfmanimationsetutils.h), redeclared here
// because the fact table binds ?Set@?$CDmeHandle@VCDmeAnimationSet@@... to the ICF'd dme_controls copy
// (0x801c0) while SFM's own copy that these structs call is 0xfc540: m_hAnimSet needs a soft handle type.
// Do NOT include this together with sfmobjects/sfmanimationsetutils.h or
// dme_controls/baseanimationseteditorcontroller.h.
//
//=============================================================================
#ifndef LOGPREVIEW_SFM_H
#define LOGPREVIEW_SFM_H

#include "datamodel/dmelement.h"
#include "datamodel/dmehandle.h"
#include "tier1/mempool.h"
#include "tier1/utlstring.h"
#include "mathlib/mathlib.h"

class CDmeAnimationSet;
class CDmeChannel;
class CDmeChannelsClip;
class CDmeDag;

enum TransformComponent_t
{
	TRANSFORM_COMPONENT_NONE = 0,
	TRANSFORM_COMPONENT_POSITION_X = ( 1 << 0 ),
	TRANSFORM_COMPONENT_POSITION_Y = ( 1 << 1 ),
	TRANSFORM_COMPONENT_POSITION_Z = ( 1 << 2 ),
	TRANSFORM_COMPONENT_ROTATION_X = ( 1 << 3 ),
	TRANSFORM_COMPONENT_ROTATION_Y = ( 1 << 4 ),
	TRANSFORM_COMPONENT_ROTATION_Z = ( 1 << 5 ),
	TRANSFORM_COMPONENT_POSITION = TRANSFORM_COMPONENT_POSITION_X | TRANSFORM_COMPONENT_POSITION_Y | TRANSFORM_COMPONENT_POSITION_Z,
	TRANSFORM_COMPONENT_ROTATION = TRANSFORM_COMPONENT_ROTATION_X | TRANSFORM_COMPONENT_ROTATION_Y | TRANSFORM_COMPONENT_ROTATION_Z,
	TRANSFORM_COMPONENT_ALL = TRANSFORM_COMPONENT_POSITION | TRANSFORM_COMPONENT_ROTATION
};

enum
{
	LOG_PREVIEW_MAX_CHANNEL_COUNT = 3,
};

// DECOMP: soft
// CDmeHandle< CDmeAnimationSet > with SFM's own Set (stock 0xfc540)
class SoftAnimSetHandle
{
public:
	SoftAnimSetHandle() : m_handle( DMELEMENT_HANDLE_INVALID ) {}
	SoftAnimSetHandle( CDmeAnimationSet *pObject ) : m_handle( DMELEMENT_HANDLE_INVALID )
	{
		Set( pObject ? ( ( CDmElement * )pObject )->GetHandle() : DMELEMENT_HANDLE_INVALID );
	}
	void Set( DmElementHandle_t h );
	CDmeAnimationSet *Get() const { return ( CDmeAnimationSet * )g_pDataModel->GetElement( m_handle ); }
	DmElementHandle_t m_handle;
};
// DECOMP: endsoft

struct SelectionInfo_t
{
	DECLARE_FIXEDSIZE_ALLOCATOR( SelectionInfo_t );

public:
	SelectionInfo_t() : m_nComponentFlags( TRANSFORM_COMPONENT_NONE ) {}
	SelectionInfo_t( CDmeAnimationSet *pAnimSet, CDmElement *pControl, TransformComponent_t nComponentFlags = TRANSFORM_COMPONENT_NONE )
		: m_hAnimSet( pAnimSet ), m_hControl( pControl ), m_nComponentFlags( nComponentFlags )
	{
	}

	SoftAnimSetHandle			m_hAnimSet;			// +0x00
	CDmeHandle< CDmElement >	m_hControl;			// +0x04
	TransformComponent_t		m_nComponentFlags;	// +0x08
};

struct LogPreview_t;

struct Context_t
{
	DECLARE_FIXEDSIZE_ALLOCATOR( Context_t );
public:
	Context_t() : 
		m_bHighlight( false ),
		m_bValid( false ),
		m_bHasAncestorsBeingManipulated( false )
	{
		SetIdentityMatrix( m_InitialBoneToWorld );
		SetIdentityMatrix( m_InitialWorldToBone );
		SetIdentityMatrix( m_InitialBoneMatrix );

		m_CurrentWorldPosition.Init();

		SetIdentityMatrix( m_InitialTranslationWorldToParent );
	}

	void						InitContext( const LogPreview_t *lp );
	void						UpdatePosition( bool bInitialAndCurrent );

	CUtlString					m_basename;						// +0x00
	bool						m_bHighlight : 1;				// +0x10
	bool						m_bValid : 1;
	bool						m_bHasAncestorsBeingManipulated : 1;
	CDmeHandle< CDmeDag >		m_hDrag;						// +0x14
	matrix3x4_t					m_InitialBoneToWorld;			// +0x18
	matrix3x4_t					m_InitialWorldToBone;			// +0x48
	matrix3x4_t					m_InitialBoneMatrix;			// +0x78
	Vector						m_CurrentWorldPosition;			// +0xa8
	matrix3x4_t					m_InitialTranslationWorldToParent;	// +0xb4
};	// 0xe4

struct LogPreview_t : public SelectionInfo_t
{
	DECLARE_FIXEDSIZE_ALLOCATOR( LogPreview_t );
public:
	LogPreview_t() : SelectionInfo_t(), m_pTransformContext( NULL ) {}
	LogPreview_t( CDmeAnimationSet *pAnimSet, CDmElement *pControl, TransformComponent_t nComponentFlags );	// 0x729140

	CDmeHandle< CDmeChannel >		m_hChannels[ LOG_PREVIEW_MAX_CHANNEL_COUNT ];	// +0x0c
	CDmeHandle< CDmeChannelsClip >	m_hOwner;										// +0x18
	Context_t						*m_pTransformContext;							// +0x1c
};	// 0x20

// sfmobjects/sfmanimationsetutils.h (hard fact 0x728ca0)
void GetChannelsForControl( const CDmElement *control, CDmeChannel *channels[LOG_PREVIEW_MAX_CHANNEL_COUNT] );

#endif // LOGPREVIEW_SFM_H
