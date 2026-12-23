//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Dme version of a game temp ent
//
//=============================================================================
#include "cbase.h"
#include "dmegameparticlesystem.h"
#include "datamodel/dmelementfactoryhelper.h"
#include "tier1/keyvalues.h"
#include "toolutils/enginetools_int.h"
#include "toolframework/itoolentity.h"
#include "moviedoc.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmeparticlesystemdefinition.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmeclip.h" // SFM: CDmeChannelsClip for ComputeControlPointState
#include "movieobjects/dmegamemodel.h"



// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Globals
//-----------------------------------------------------------------------------
DmeTime_t CDmeGameParticleSystem::s_maxBackSimulationTime = DmeTime_t( 3.0f );
DmeTime_t CDmeGameParticleSystem::s_simulationTimeStep    = DmeTime_t( 0.015f );
float CDmeGameParticleSystem::s_flSimulationTimeUsed = 0.0f;
bool CDmeGameParticleSystem::s_bSimulationTimeStepChanged = false;
bool CDmeGameParticleSystem::s_bInSimulation = false;
bool CDmeGameParticleSystem::s_bIsScrubbing  = false;
bool CDmeGameParticleSystem::s_bIsManipulating = false;
DmeTime_t CDmeGameParticleSystem::Unk_f2da64 = DmeTime_t( 0 ); // SFM: 0xf2da64 (zero in stock .data)
DmeTime_t CDmeGameParticleSystem::Unk_f2da68 = DmeTime_t( 0 ); // SFM: 0xf2da68 (zero in stock .data)

// from DmePuppet.cpp - this should be moved to a common sfm_utils.cpp or something
void DrawWireframeBox( const Vector &mins, const Vector &maxs );

//-----------------------------------------------------------------------------
// Expose this class to the scene database 
//-----------------------------------------------------------------------------
IMPLEMENT_ELEMENT_FACTORY( DmeGameParticleSystem, CDmeGameParticleSystem );


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::OnConstruction()
{
	m_bIsDirty = false;
	m_bIsFullRecomputationRequired = false;
	m_bControlPointChanged = false;
	m_bHasBeenManipulated = false;
	m_pParticleCollection = NULL;
	m_lastSimulationTime = DMETIME_ZERO;

	// SFM: 0x22cc60 attribute table: no time attributes; new "simulating", "emitting", "simulationTimeScale"
	m_ParticleSystemType.Init( this, "particleSystemType" );
	m_hParticleSystemDefinition.Init( this, "particleSystemDefinition", FATTRIB_NEVERCOPY ); // SFM: 0x22cc60+0x65 or 0x1000
	m_bSFMSimulating.Init( this, "simulating" );
	m_bSFMEmitting.Init( this, "emitting" );
	m_nRandomSeed.InitAndSet( this, "randomSeed", (int)this );
	m_flSFMSimulationTimeScale.InitAndSet( this, "simulationTimeScale", 1.0f );
	m_ControlPoints.Init( this, "controlPoints" );
	m_ControlModels.Init( this, "controlModels" );
}

void CDmeGameParticleSystem::OnDestruction()
{
	CleanupParticleCollection();
}


//-----------------------------------------------------------------------------
// Create, cleanup particle collection
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::CreateParticleCollection()
{
	VPROF_BUDGET( "CDmeGameParticleSystem::CreateParticleCollection", VPROF_BUDGETGROUP_TOOLS );

	Assert( !m_pParticleCollection );
	if ( !HasInstance() )
	{
		m_pParticleCollection = g_pParticleSystemMgr->CreateParticleCollection( m_ParticleSystemType, 0.0f, m_nRandomSeed );
	}
	else
	{
		m_pParticleCollection = g_pParticleSystemMgr->CreateParticleCollection( m_hParticleSystemDefinition->GetId(), 0.0f, m_nRandomSeed );
	}
	Assert( m_pParticleCollection );
}

void CDmeGameParticleSystem::CleanupParticleCollection()
{
	if ( m_pParticleCollection )
	{
		delete m_pParticleCollection;
		m_pParticleCollection = NULL;
	}
}


//-----------------------------------------------------------------------------
// Sets the particle system type
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::SetParticleSystemType( const char *pName )
{
	m_ParticleSystemType = pName;
}


//-----------------------------------------------------------------------------
// ComputeTranslucencyType
//-----------------------------------------------------------------------------
RenderableTranslucencyType_t CDmeGameParticleSystem::ComputeTranslucencyType()
{
	// NOTE: Always return not two pass because at the moment,
	// we don't have a good place to hook where to setup and render the particle render cache
	// and it's unclear we want to use the render cache in the client
	//	return m_pParticleCollection ? m_pParticleCollection->IsTwoPass() : false;
	// It's unclear how accurate the preceding comment is, given the change from IsTranslucent()/IsTwoPass() to ComputeTranslucencyType() - JoeD

	// SFM: 0x22c850 treats a missing collection as translucent
	return ( !m_pParticleCollection || m_pParticleCollection->IsTranslucent() ) ? RENDERABLE_IS_TRANSLUCENT : RENDERABLE_IS_OPAQUE;
}


//-----------------------------------------------------------------------------
// Ensures # of control points
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::EnsureControlPointCount( int nCount, bool bObjectControlPoint /*=false*/ )
{
	while ( m_ControlPoints.Count() < nCount )
	{
		m_ControlPoints.AddToTail( NULL );
	}
	if ( bObjectControlPoint )
	{
		while ( m_ControlModels.Count() < nCount )
		{
			m_ControlModels.AddToTail( NULL );
		}
	}
}


//-----------------------------------------------------------------------------
// Set start, end time
//-----------------------------------------------------------------------------
DmeTime_t CDmeGameParticleSystem::GetStartTime() const
{
	return m_startTime;
}

DmeTime_t CDmeGameParticleSystem::GetEmissionStopTime() const
{
	return m_emissionStopTime;
}

DmeTime_t CDmeGameParticleSystem::GetEndTime() const
{
	return m_endTime;
}

void CDmeGameParticleSystem::SetStartTime( DmeTime_t startTime )
{
	m_startTime = startTime;
}

// SFM: stock 0x22ceb0 (called from 0x27d5c0 and 0x29caa0); the name is a guess
void CDmeGameParticleSystem::SoftSetEmitting_22ceb0( bool bEmitting )
{
	m_bSFMEmitting = bEmitting;
}

// SFM: stock 0x22ce90 (called from 0x27d5c0); the name is a guess
void CDmeGameParticleSystem::SoftSetSimulating_22ce90( bool bSimulating )
{
	m_bSFMSimulating = bSimulating;
}

// SFM: stock 0x22ce60 (called from 0x1d7930): SetValue on the +0x13c attribute; the name is a guess
void CDmeGameParticleSystem::SoftSetSimulationTimeScale_22ce60( float flScale )
{
	m_flSFMSimulationTimeScale = flScale;
}

// SFM: stock 0x22ce80 (called from 0x1d7930); the name is a guess
float CDmeGameParticleSystem::SoftGetSimulationTimeScale_22ce80() const
{
	return m_flSFMSimulationTimeScale;
}

// SFM: stock 0x22cc40 (called from 0x2825d0); the name is a guess
CDmeParticleSystemDefinition *CDmeGameParticleSystem::SoftGetDefinition_22cc40() const
{
	return m_hParticleSystemDefinition;
}

// SFM: stock 0x22cf70 (called from 0x2825d0); the name is a guess
const char *CDmeGameParticleSystem::SoftGetParticleSystemType_22cf70() const
{
	if ( m_hParticleSystemDefinition.GetElement() )
		return "";
	return m_ParticleSystemType;
}

// SFM: stock 0x22d340 (called from 0x225240); the name is a guess
CParticleCollection *CDmeGameParticleSystem::SoftGetParticleCollection_22d340()
{
	if ( !m_pParticleCollection )
	{
		CreateParticleCollection();
	}
	return m_pParticleCollection;
}

void CDmeGameParticleSystem::SetEmissionStopTime( DmeTime_t stopTime )
{
	m_emissionStopTime = stopTime;
}

void CDmeGameParticleSystem::SetEndTime( DmeTime_t endTime )
{
	m_endTime = endTime;
}


//-----------------------------------------------------------------------------
// Gets the transform associated with a particular control point
//-----------------------------------------------------------------------------
CDmeTransform *CDmeGameParticleSystem::FindOrAddControlPoint( int nControlPoint )
{
	EnsureControlPointCount( nControlPoint + 1 );
	CDmeTransform *pChild = m_ControlPoints.Get( nControlPoint );
	if ( !pChild )
	{
		char pBuf[128];
		Q_snprintf( pBuf, sizeof(pBuf), "controlPoint%d", nControlPoint );
		CDmeDag *pChildDag = CreateElement< CDmeDag >( pBuf, GetFileId() );
		AddChild( pChildDag );
		pChild = pChildDag->GetTransform();
		pChild->SetName( pBuf );

		m_ControlPoints.Set( nControlPoint, pChild );
	}
	return pChild;
}

//-----------------------------------------------------------------------------
// Sets the gamemodel associated with a particular control point
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::SetControlPointObject( int nControlPoint, CDmeGameModel *pGameModel )
{
	EnsureControlPointCount( nControlPoint + 1, true );
	m_ControlModels.Set( nControlPoint, pGameModel );
}




//-----------------------------------------------------------------------------
// Get a list of the operators which the system depends on, including all 
// dependencies of all control points
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::FindAllRelevantOperatorsForSystem( CUtlVector< CDmeOperator * > &operatorList )
{
	FindRelevantOperators( operatorList );
	int nNumControlPoints = m_ControlPoints.Count();
	for ( int iControlPoint = 0; iControlPoint < nNumControlPoints; ++iControlPoint )
	{
		if ( m_ControlPoints[ iControlPoint ] )
		{
			CDmeDag *pDag = m_ControlPoints[ iControlPoint ]->GetDag();
			pDag->FindRelevantOperators( operatorList );
		}
	}
}


//-----------------------------------------------------------------------------
// Mark the system as having been manipulated
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::SetManipulated()
{
	m_bHasBeenManipulated = true;
}


//-----------------------------------------------------------------------------
// Sets control point positions + orientations
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::SetControlPoints()
{
	matrix3x4_t dagToWorld;
	GetAbsTransform( dagToWorld );

	Vector vecPos, vecForward, vecRight, vecUp;
	int nCount = m_ControlPoints.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		matrix3x4_t controlPointToDag, controlPointToWorld;
		if ( CDmeTransform *pControlPoint = m_ControlPoints[i] )
		{
			pControlPoint->GetTransform( controlPointToDag );
		}
		else
		{
			SetIdentityMatrix( controlPointToDag );
		}
		if ( !m_pParticleCollection->IsNonPositionalControlPoint( i ) )
		{
			ConcatTransforms( dagToWorld, controlPointToDag, controlPointToWorld );
		}

		MatrixGetColumn( controlPointToWorld, 3, vecPos );
		MatrixVectors( controlPointToWorld, &vecForward, &vecRight, &vecUp );

		m_pParticleCollection->SetControlPoint( i, vecPos );
		m_pParticleCollection->SetControlPointOrientation( i, vecForward, vecRight, vecUp );
		m_pParticleCollection->SetControlPointObject( i, i < m_ControlModels.Count() ? m_ControlModels[ i ] : NULL );
	}
}

					  
//-----------------------------------------------------------------------------
// Does it have an instance?
//-----------------------------------------------------------------------------
bool CDmeGameParticleSystem::HasInstance() const
{
	return ( m_hParticleSystemDefinition.GetElement() != NULL );
}


//-----------------------------------------------------------------------------
// Creates a new instance of the particle system
//-----------------------------------------------------------------------------
bool CDmeGameParticleSystem::CreateInstance()
{
	if ( !HasInstance() )
	{
		// NOTE: This must cause these particles to prevent name-based lookup
		// to prevent collision with the original versions
		CUtlBuffer buf;
		if ( !g_pParticleSystemMgr->WriteParticleConfigFile( m_ParticleSystemType, buf, true ) )
			return false;

		// TODO - g_pParticleSystemMgr should really tell us this, although we'd also like a version of Unserialize that figured it all out on its own
		const char *pFileFormat = "pcf";
		const char *pFileEncoding = g_pDataModel->GetDefaultEncoding( pFileFormat );
		DmElementHandle_t hRoot;
		if ( !g_pDataModel->Unserialize( buf, pFileEncoding, pFileFormat, NULL, "conversion", CR_FORCE_COPY, hRoot ) )
			return false;

		m_hParticleSystemDefinition = GetElement<CDmeParticleSystemDefinition>( hRoot );
		if ( !m_hParticleSystemDefinition.GetElement() )
			return false;

		m_hParticleSystemDefinition->SetFileId( GetFileId(), TD_ALL );
		m_ParticleSystemType = NULL;
	}
	else
	{
		m_hParticleSystemDefinition = m_hParticleSystemDefinition->Copy( TD_ALL );
		m_hParticleSystemDefinition->MarkNewInstance();
	}

	return true;
}


//-----------------------------------------------------------------------------
// Called when attributes change 
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::OnAttributeChanged( CDmAttribute *pAttribute )
{
	VPROF_BUDGET( "CDmeGameParticleSystem::OnAttributeChanged", VPROF_BUDGETGROUP_TOOLS );

	bool bIsDrawnInEngineOrVisibilityAttribute = pAttribute == GetDrawnInEngineAttribute() || pAttribute == GetVisibilityAttribute();
	if ( bIsDrawnInEngineOrVisibilityAttribute )
	{
		if ( !m_pParticleCollection && IsVisible() && m_bWantsToBeDrawnInEngine )
		{
			// CDmeRenderable::OnAttributeChanged w/ drawninengine or visible attributes queries ComputeTranslucencyType(), which requires the particle collection
			CreateParticleCollection();

			// force re-creation of particle collection, updating of control points, etc. since we're not doing it all here
			m_bIsFullRecomputationRequired = true;
		}
	}

	BaseClass::OnAttributeChanged( pAttribute );

	if ( !bIsDrawnInEngineOrVisibilityAttribute )
	{
		int nControlPoints = m_ControlPoints.Count();
		for ( int iControlPoint = 0; iControlPoint < nControlPoints; ++iControlPoint )
		{
			CDmeTransform *pTransform = m_ControlPoints[ iControlPoint ];
			if ( pAttribute->GetOwner() ==  pTransform )
			{
				m_bControlPointChanged = true;
				break;
			}
		}

	}
}


//-----------------------------------------------------------------------------
// Called when attributes change 
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::Resolve()
{
	VPROF_BUDGET( "CDmeGameParticleSystem::Resolve", VPROF_BUDGETGROUP_TOOLS );

	BaseClass::Resolve();

	// SFM: no simulationTime attribute any more (stock 0x22d850 goes straight to the cleanup test)

	// If we've changed the drawn in engine attribute or the visibility
	// attribute, that means we've stopped simulating. We need to start from stratch
	// next time it's drawn in engine or made visible
	bool bCleanup = GetDrawnInEngineAttribute()->IsFlagSet( FATTRIB_DIRTY ) || ( GetVisibilityAttribute() && GetVisibilityAttribute()->IsFlagSet( FATTRIB_DIRTY ) );
	bCleanup = bCleanup || m_nRandomSeed.IsDirty() || m_ParticleSystemType.IsDirty() || m_hParticleSystemDefinition.IsDirty();
	if ( bCleanup )
	{
		CleanupParticleCollection();
		m_bIsDirty = true;
	}

	if ( m_pParticleCollection )
	{
		SetControlPoints();
	}
}


//-----------------------------------------------------------------------------
// Render bounds + origin
//-----------------------------------------------------------------------------
const Vector &CDmeGameParticleSystem::GetRenderOrigin( void )
{
	if ( !m_pParticleCollection )
		return vec3_origin;

	Vector mins, maxs;
	m_pParticleCollection->GetBounds( &mins, &maxs );
	if ( mins.x > maxs.x || mins.y > maxs.y || mins.z > maxs.z )
	{
		matrix3x4_t mat;
		GetAbsTransform( mat );
		MatrixPosition( mat, m_vecRenderOrigin );
		return m_vecRenderOrigin;
	}

	VectorAdd( mins, maxs, m_vecRenderOrigin );
	m_vecRenderOrigin *= 0.5f;
	return m_vecRenderOrigin;
}

void CDmeGameParticleSystem::GetRenderBounds( Vector& mins, Vector& maxs )
{
	if ( !m_pParticleCollection )
	{
		mins = maxs = vec3_origin;
		return;
	}

	m_pParticleCollection->GetBounds( &mins, &maxs );
	if ( mins.x > maxs.x || mins.y > maxs.y || mins.z > maxs.z )
	{
		mins = maxs = vec3_origin;
		return;
	}

	const Vector &vecCenter = GetRenderOrigin();
	mins -= vecCenter;
	maxs -= vecCenter;
}


//-----------------------------------------------------------------------------
// Maximum back-simulation time
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::StartSimulation( int nCount, DmeTime_t time, bool bIsScrubbing, bool bIsManipulating )
{
	Assert( !s_bInSimulation );
	s_bInSimulation = true;
	s_flSimulationTimeUsed = 0.0f;
	s_bIsScrubbing = bIsScrubbing;
	s_bIsManipulating = bIsManipulating;
	Unk_f2da64 = time; // SFM: 0x22caa0+0x2c
	if ( !bIsScrubbing )
	{
		s_maxBackSimulationTime = DMETIME_MAXTIME / 2.0f; // SFM: 0x22caa0+0x4b	// FIXME: Should we resimulate everything? Or get a metric from the particle system?
		s_simulationTimeStep.SetSeconds( 0.015f );	// 66 Hz
		s_bSimulationTimeStepChanged = false;
	}
	else
	{
		if ( nCount > 8 )
		{
			float flLog = log10( nCount / 8.0f );
			float flFactor = powf( 2, 1.0f + flLog );
			s_maxBackSimulationTime.SetSeconds( 3.0f / flFactor );
			s_simulationTimeStep.SetSeconds( 0.015f * flFactor );
			s_bSimulationTimeStepChanged = true;
		}
		else
		{
			s_maxBackSimulationTime.SetSeconds( 3.0f );
			s_simulationTimeStep.SetSeconds( 0.015f );
			s_bSimulationTimeStepChanged = false;
		}
	}
}

void CDmeGameParticleSystem::EndSimulation( )
{ 
	Assert( s_bInSimulation );
	s_bInSimulation = false;
	s_bIsManipulating = false;
	Unk_f2da68 = Unk_f2da64; // SFM: 0x22cbd0+0xc
}


//-----------------------------------------------------------------------------
// Computes the control point state, this is essentially just caching off 
// computations for the control points that will be used in update control
// points, but don't need to be re-computed for every time the the system 
// is evaluated.
//-----------------------------------------------------------------------------
void CDmeGameParticleSystem::ComputeControlPointState( ControlPointState_t *pControlPointStates )
{	
	int nNumControlPoints = m_ControlPoints.Count();
	memset( pControlPointStates, 0, int( nNumControlPoints ) * sizeof( ControlPointState_t ) );
		
	for ( int iControlPoint = 0; iControlPoint < nNumControlPoints; ++iControlPoint )
	{
		CDmeTransform *pTransform = m_ControlPoints[ iControlPoint ];
		if ( !pTransform )
			continue;
		
		ControlPointState_t &controlPointState = pControlPointStates[ iControlPoint ];

		// Look for channels targeting our control points
		DmAttributeReferenceIterator_t i = g_pDataModel->FirstAttributeReferencingElement( pTransform->GetHandle() );
		for ( ; i != DMATTRIBUTE_REFERENCE_ITERATOR_INVALID; i = g_pDataModel->NextAttributeReferencingElement( i ) )
		{
			CDmAttribute *pAttribute = g_pDataModel->GetAttribute( i );
			CDmeChannel *pChannel = CastElement< CDmeChannel >( pAttribute->GetOwner() );
			if ( !pChannel || pChannel->GetToElement() != pTransform || pChannel->GetMode() != CM_PLAY )
				continue;

			CDmAttribute *pToAttribute = pChannel->GetToAttribute();
			if ( pToAttribute == pTransform->GetPositionAttribute() )
			{
				Assert( !controlPointState.m_pPositionLog );
				controlPointState.m_pPositionLog = CastElement< CDmeVector3Log>( pChannel->GetLog() );
			}
			else if ( pToAttribute == pTransform->GetOrientationAttribute() )
			{
				Assert( !controlPointState.m_pOrientationLog );
				controlPointState.m_pOrientationLog = CastElement< CDmeQuaternionLog>( pChannel->GetLog() );
			}
			else
				continue;

			// SFM: 0x22de50+0x1c4 remembers the channels clip of the first matching channel
			if ( !controlPointState.m_pChannelsClip )
			{
				controlPointState.m_pChannelsClip = FindReferringElement< CDmeChannelsClip >( pChannel, "channels" );
			}
		}

		// Compute the world matrix of the parent of the control point dag.
		// NOTE: This is saved in the control point state and is not re-computed at each
		// time for performance reasons, even though to be fully correct it should be.
		CDmeDag *pDag = pTransform->GetDag();
		if ( pDag )
		{
			pDag->GetParentWorldMatrix( controlPointState.m_ParentToWorld );
		}
	}
}


//-----------------------------------------------------------------------------
// Updates the control point state for the current time
//-----------------------------------------------------------------------------
// SFM: stock 0x22d930 takes the time as DmeTime_t and maps it into each control point's channels clip
void CDmeGameParticleSystem::UpdateControlPoints( const ControlPointState_t *pControlPointStates, DmeTime_t time )
{
	int nNumControlPoints = m_ControlPoints.Count();

	Vector vecPosition;
	Quaternion qOrientation;
	matrix3x4_t cpToDag, cpToWorld;
	Vector vecPos, vecForward, vecRight, vecUp;
	for ( int i = 0; i < nNumControlPoints; ++i )
	{
		CDmeTransform *pTransform = m_ControlPoints[ i ];
		if ( pTransform == NULL )
			continue;

		const ControlPointState_t &controlPointState = pControlPointStates[ i ];
		DmeTime_t sampleTime = controlPointState.m_pChannelsClip ? controlPointState.m_pChannelsClip->ToChildMediaTime( time ) : time; // SFM: 0x22d930+0x6a

		if ( controlPointState.m_pPositionLog )
		{
			vecPosition = controlPointState.m_pPositionLog->GetValue( sampleTime );
		}
		else
		{
			vecPosition = pTransform->GetPosition();
		}

		if ( controlPointState.m_pOrientationLog )
		{
			qOrientation = controlPointState.m_pOrientationLog->GetValue( sampleTime );
		}
		else
		{
			qOrientation = pTransform->GetOrientation();
		}

		QuaternionMatrix( qOrientation, vecPosition, cpToDag );

		if ( m_pParticleCollection->IsNonPositionalControlPoint( i ) )
		{
			MatrixGetColumn( cpToDag, 3, vecPos );
			MatrixVectors( cpToDag, &vecForward, &vecRight, &vecUp );
		}
		else
		{
			ConcatTransforms( controlPointState.m_ParentToWorld, cpToDag, cpToWorld );
			MatrixGetColumn( cpToWorld, 3, vecPos );
			MatrixVectors( cpToWorld, &vecForward, &vecRight, &vecUp );
		}

		m_pParticleCollection->SetControlPoint( i, vecPos );
		m_pParticleCollection->SetControlPointOrientation( i, vecForward, vecRight, vecUp );
		m_pParticleCollection->SetControlPointObject( i, i < m_ControlModels.Count() ? m_ControlModels[ i ] : NULL );
	}
}


//-----------------------------------------------------------------------------
// Simulate particles one tick
//-----------------------------------------------------------------------------
// DECOMP: soft
const bool &SoftGetBoolAtTime_22dc20( CDmAttribute *pAttribute, DmeTime_t time );
DmeTime_t SoftGetKeyTimeAtOrBefore_22e0c0( CDmeChannel *pChannel, DmeTime_t time );
// DECOMP: endsoft

// SFM: stock 0x22e250. The simulation end is the static time passed to StartSimulation (0xf2da64);
// the "simulating" and "emitting" attributes are evaluated through their channel logs and their
// key times split the step; steps are scaled by simulationTimeScale (+0x138).
template< class T > inline const T &SoftMax( const T &a, const T &b ) { return ( a > b ) ? a : b; }
template< class T > inline const T &SoftMin( const T &a, const T &b ) { return ( a < b ) ? a : b; }

bool CDmeGameParticleSystem::SimulateStep( const ControlPointState_t *pControlPointStates, DmeTime_t step )
{
	DmeTime_t nextSimulationTime = m_lastSimulationTime + step;

	bool bLastStep = nextSimulationTime >= Unk_f2da64;
	if ( bLastStep )
	{
		nextSimulationTime = Unk_f2da64;
		step = Unk_f2da64 - m_lastSimulationTime;
	}

	bool bWasSimulating = SoftGetBoolAtTime_22dc20( m_bSFMSimulating.GetAttribute(), m_lastSimulationTime );
	bool bIsSimulating = SoftGetBoolAtTime_22dc20( m_bSFMSimulating.GetAttribute(), nextSimulationTime );
	if ( !bWasSimulating && !bIsSimulating )
	{
		m_lastSimulationTime = Unk_f2da64;
		return true;
	}

	if ( bWasSimulating != bIsSimulating )
	{
		CDmeChannel *pChannel = FindChannelTargetingAttribute( m_bSFMSimulating.GetAttribute(), 2 );
		DmeTime_t keyTime = SoftGetKeyTimeAtOrBefore_22e0c0( pChannel, nextSimulationTime );
		if ( !bWasSimulating )
		{
			m_lastSimulationTime = SoftMax( m_lastSimulationTime, keyTime );
			return false;
		}
		nextSimulationTime = SoftMin( nextSimulationTime, keyTime );
		step = nextSimulationTime - m_lastSimulationTime;
		bLastStep = true;
	}

	bool bWasEmitting = m_pParticleCollection->IsEmitting();
	bool bIsEmitting = SoftGetBoolAtTime_22dc20( m_bSFMEmitting.GetAttribute(), nextSimulationTime );
	if ( bWasEmitting != bIsEmitting )
	{
		CDmeChannel *pChannel = FindChannelTargetingAttribute( m_bSFMEmitting.GetAttribute(), 2 );
		DmeTime_t keyTime = SoftGetKeyTimeAtOrBefore_22e0c0( pChannel, nextSimulationTime );
		nextSimulationTime = SoftMax( keyTime, m_lastSimulationTime );
		DmeTime_t dt = abs( nextSimulationTime - m_lastSimulationTime );
		UpdateControlPoints( pControlPointStates, nextSimulationTime );
		m_pParticleCollection->Simulate( dt.GetSeconds() * m_flSFMSimulationTimeScale );
		if ( bIsEmitting )
		{
			m_pParticleCollection->StartEmission();
		}
		else
		{
			m_pParticleCollection->StopEmission();
		}
		step -= dt;

		// Precision
		if ( step <= DMETIME_MINDELTA )
		{
			m_lastSimulationTime = nextSimulationTime;
			return m_lastSimulationTime == Unk_f2da64;
		}
	}

	UpdateControlPoints( pControlPointStates, nextSimulationTime );
	m_pParticleCollection->Simulate( step.GetSeconds() * m_flSFMSimulationTimeScale );
	if ( !bLastStep )
	{
		m_lastSimulationTime += step;
		return false;
	}

	m_lastSimulationTime = Unk_f2da64;
	return true;
}


//-----------------------------------------------------------------------------
// Simulate particles
//-----------------------------------------------------------------------------
// DECOMP: soft
DmeTime_t SoftGetLogBeginTime_22e1b0( CDmeChannel *pChannel );
// DECOMP: endsoft

// SFM: stock 0x22e480. Reworked: the simulation time is the static Unk_f2da64 (StartSimulation), the
// collection is (re)created from the "simulating" channel's key time (0x22e0c0 / 0x22e1b0), the skip is
// scaled by simulationTimeScale (+0x138) and the bounds compare only runs for an existing collection.
void CDmeGameParticleSystem::Simulate()
{
	Assert( s_bInSimulation );

	if ( !IsDrawingInEngine() || !IsVisible() )
		return;

	if ( s_bIsScrubbing )
	{
		if ( s_flSimulationTimeUsed > 0.1f )
			return; // already used too much simulation time
	}

	if ( m_pParticleCollection && !m_pParticleCollection->IsValid() )
	{
		CleanupParticleCollection();
		m_bIsDirty = true;
	}

	if ( !s_bIsScrubbing && ( m_bIsFullRecomputationRequired || ( !s_bIsManipulating && m_bHasBeenManipulated ) ) )
	{
		CleanupParticleCollection();
		m_bIsDirty = true;
		m_bIsFullRecomputationRequired = false;
		m_bHasBeenManipulated = false;
	}
	
	if ( !s_bIsScrubbing && !s_bIsManipulating && m_bControlPointChanged )
	{
		m_bIsDirty = true;
		m_bControlPointChanged = false;
	}

	// SFM: 0x22e480+0xcf: also simulates when the time changed since the last EndSimulation (0xf2da68)
	if ( !m_bIsDirty && Unk_f2da64 == Unk_f2da68 )
		return;

	m_bIsDirty = false;

	// Deal with forward or backward jumps in time... resimulate
	if ( m_pParticleCollection )
	{
		if ( Unk_f2da64 < m_lastSimulationTime || Unk_f2da64 >= m_lastSimulationTime + s_maxBackSimulationTime )
		{
			CleanupParticleCollection();
		}
	}

	bool bCreatedCollection = false;
	DmeTime_t skipTime( 0 );	// SFM: ebx
	Vector vecOldMins, vecOldMaxs;
	if ( !m_pParticleCollection )
	{
		CreateParticleCollection();
		if ( !m_pParticleCollection )
			return;

		// SFM: 0x22e5c3: start at the "simulating" channel's key at or before the time
		CDmeChannel *pChannel = FindChannelTargetingAttribute( m_bSFMSimulating.GetAttribute(), 2 );
		if ( !pChannel )
			return;

		DmeTime_t startTime = SoftGetKeyTimeAtOrBefore_22e0c0( pChannel, Unk_f2da64 );
		if ( startTime == DMETIME_MINTIME )
		{
			startTime = SoftGetLogBeginTime_22e1b0( pChannel );
			if ( startTime == DMETIME_INVALID || startTime > Unk_f2da64 )
				return;
		}

		m_lastSimulationTime = Unk_f2da64 - s_maxBackSimulationTime;
		if ( m_lastSimulationTime < startTime )
		{
			m_lastSimulationTime = startTime;
		}
		else
		{
			skipTime = s_maxBackSimulationTime;
		}
		bCreatedCollection = true;
	}
	else
	{
		m_pParticleCollection->GetBounds( &vecOldMins, &vecOldMaxs );
	}

	int nNumControlPoints = m_ControlPoints.Count();
	ControlPointState_t *pControlPointStates = (ControlPointState_t*)_alloca( nNumControlPoints * sizeof(ControlPointState_t) );
	ComputeControlPointState( pControlPointStates );

	if ( bCreatedCollection )
	{
		UpdateControlPoints( pControlPointStates, m_lastSimulationTime );
		if ( skipTime > DMETIME_ZERO )
		{
			m_pParticleCollection->SkipToTime( skipTime.GetSeconds() * m_flSFMSimulationTimeScale );
			if ( !SoftIsSimulatingAt_22e0a0( m_lastSimulationTime ) )
			{
				m_pParticleCollection->StopEmission();
			}
		}
		else
		{
			m_pParticleCollection->Simulate( 0.0f );
		}
	}

	if ( s_bIsScrubbing )
	{
		// Full computation is required if we use a different timestep here
		if ( s_bSimulationTimeStepChanged )
		{
			m_bIsFullRecomputationRequired = true;
		}
	}

	// Simulate particle systems at 66Hz
	bool bDone = false;
	while ( !bDone )
	{
		float flMeasureTime = 0.0f;
		if ( s_bIsScrubbing )
		{
			flMeasureTime = Plat_FloatTime();
		}

		bDone = SimulateStep( pControlPointStates, s_simulationTimeStep );

		// Scale so scrubbing is real-time
		if ( s_bIsScrubbing )
		{
			flMeasureTime = Plat_FloatTime() - flMeasureTime;

			float flOldSimTimeUsed = s_flSimulationTimeUsed;
			s_flSimulationTimeUsed += flMeasureTime;

			if ( s_flSimulationTimeUsed > 0.1f )
				break; // already used too much simulation time

			float flOldTime = floor( flOldSimTimeUsed       * 0.01f ); // SFM: * 0.01f (0x3c23d70a)
			float flNewTime = floor( s_flSimulationTimeUsed * 0.01f ); // how many 100ths of a second
			if ( flNewTime > flOldTime )
			{
				s_maxBackSimulationTime /= 2.0f;
				s_simulationTimeStep *= 4.0f;
				s_bSimulationTimeStepChanged = true;
			}
		}
	}

	if ( !bCreatedCollection )	// SFM: 0x22e86b
	{
		Vector vecNewMins, vecNewMaxs;
		m_pParticleCollection->GetBounds( &vecNewMins, &vecNewMaxs );
		if ( vecOldMins == vecNewMins && vecNewMins == vecNewMaxs ) 
			return;
	}
	clienttools->MarkClientRenderableDirty( this );
}

static ConVar sfm_draw_particlesystem_bbox( "sfm_draw_particlesystem_bbox", "0", 0 );

//-----------------------------------------------------------------------------
// Called to render the model
//-----------------------------------------------------------------------------
// DECOMP: soft
// SFM: the stock CParticleCollection::Render signature (0x5e5350) differs from the portal2 header
class SoftParticleCollection_5e5350
{
public:
	void SoftRender_5e5350( IMatRenderContext *pRenderContext, const Vector4D &vecDiffuseModulation, int nUnk1, int nUnk2, int nUnk3 );
};
// DECOMP: endsoft

int CDmeGameParticleSystem::DrawModel( int flags, const RenderableInstance_t &instance )
{
	// Draws the particle system
	if ( !IsVisible() || !IsDrawingInEngine() || !m_pParticleCollection )	// SFM: no m_ControlPoints.Count() test (stock 0x22d1a0 +0x2d)
		return 0;

	if ( sfm_draw_particlesystem_bbox.GetBool() )
	{
		Vector mins, maxs;
		GetRenderBoundsWorldspace( mins, maxs );
		DrawWireframeBox( mins, maxs );
	}

	CMatRenderContextPtr pRenderContext( materials );
	pRenderContext->MatrixMode( MATERIAL_MODEL );
	pRenderContext->PushMatrix();
	pRenderContext->LoadIdentity();
	// SFM: CParticleCollection::Render (stock 0x5e5350) takes the context first and three trailing zero args
	m_pParticleCollection->Render( 0, pRenderContext, Vector4D( 1, 1, 1, 1 ), false, NULL );
	pRenderContext->MatrixMode( MATERIAL_MODEL );
	pRenderContext->PopMatrix();
	return 1;
}


//-----------------------------------------------------------------------------
// SFM: channel/log helpers of the reworked simulation step (stock 0x22dc20-0x22e250)
//-----------------------------------------------------------------------------
#include "movieobjects/dmelog.h"

// DECOMP: soft
const bool &SoftGetBoolAtTime_22dc20( CDmAttribute *pAttribute, DmeTime_t time );
DmeTime_t SoftGetKeyTimeAtOrBefore_22e0c0( CDmeChannel *pChannel, DmeTime_t time );
DmeTime_t SoftGetLogBeginTime_22e1b0( CDmeChannel *pChannel );
// gives access to the protected CDmeLogLayer::FindKey (stock 0x5166e0)
class SoftLogLayerAccess_5166e0 : public CDmeLogLayer
{
public:
	using CDmeLogLayer::FindKey;
};
// DECOMP: endsoft

// SFM: stock 0x22dc20: the value of a bool attribute at a time, read from the log of the channel
// that targets it (in the channel's local time) or from the attribute itself
const bool &SoftGetBoolAtTime_22dc20( CDmAttribute *pAttribute, DmeTime_t time )
{
	CDmeChannel *pChannel = FindChannelTargetingAttribute( pAttribute, 2 );
	if ( pChannel )
	{
		CDmeChannelsClip *pChannelsClip = FindReferringElement< CDmeChannelsClip >( pChannel, "channels" );
		DmeTime_t localTime = pChannelsClip ? pChannelsClip->ToChildMediaTime( time ) : time;
		CDmeTypedLog< bool > *pLog = CastElement< CDmeTypedLog< bool > >( pChannel->GetLog() );
		if ( pLog )
			return pLog->GetValue( localTime );
	}
	return pAttribute->GetValue< bool >();
}

// SFM: stock 0x22e0a0
bool CDmeGameParticleSystem::SoftIsSimulatingAt_22e0a0( DmeTime_t time )
{
	return SoftGetBoolAtTime_22dc20( m_bSFMSimulating.GetAttribute(), time );
}

// SFM: stock 0x22e0c0: the time of the channel log key at or before a time
DmeTime_t SoftGetKeyTimeAtOrBefore_22e0c0( CDmeChannel *pChannel, DmeTime_t time )
{
	if ( pChannel )
	{
		CDmeChannelsClip *pChannelsClip = FindReferringElement< CDmeChannelsClip >( pChannel, "channels" );
		if ( pChannelsClip )
		{
			time = pChannelsClip->ToChildMediaTime( time );
		}
		CDmeLog *pLog = pChannel->GetLog();
		if ( pLog )
		{
			CDmeLogLayer *pLayer = pLog->GetLayer( pLog->GetTopmostLayer() );
			if ( pLayer )
			{
				int nKey = static_cast< SoftLogLayerAccess_5166e0 * >( pLayer )->FindKey( time );
				if ( nKey >= 0 && nKey < pLayer->GetKeyCount() )
				{
					DmeTime_t keyTime = pLayer->GetKeyTime( nKey );
					return pChannelsClip ? pChannelsClip->FromChildMediaTime( keyTime ) : keyTime;
				}
			}
		}
	}
	return DMETIME_MINTIME;
}

// SFM: stock 0x22e1b0: the begin time of the channel log's top layer, in the channel's parent time
DmeTime_t SoftGetLogBeginTime_22e1b0( CDmeChannel *pChannel )
{
	CDmeLog *pLog = pChannel->GetLog();
	if ( pLog )
	{
		CDmeLogLayer *pLayer = pLog->GetLayer( pLog->GetTopmostLayer() );
		if ( pLayer )
		{
			DmeTime_t beginTime = pLayer->GetBeginTime( false );
			if ( beginTime != DMETIME_INVALID )
			{
				CDmeChannelsClip *pChannelsClip = FindReferringElement< CDmeChannelsClip >( pChannel, "channels" );
				return pChannelsClip ? pChannelsClip->FromChildMediaTime( beginTime ) : beginTime;
			}
		}
	}
	return DMETIME_INVALID;
}
