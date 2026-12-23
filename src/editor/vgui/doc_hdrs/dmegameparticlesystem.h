//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Dme version of a game particle system
//
//=============================================================================

#ifndef DMEGAMEPARTICLESYSTEM_H
#define DMEGAMEPARTICLESYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "movieobjects/dmedag.h"
#include "particles/particles.h"
#include "toolutils/dmerenderable.h"
#include "datamodel/dmehandle.h"
#include "movieobjects/dmelog.h"


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CParticleCollection;
class CDmeParticleSystemDefinition;
class CDmeGameModel;
class CDmeChannelsClip;


//-----------------------------------------------------------------------------
// A class representing a game temp ent
//-----------------------------------------------------------------------------
class CDmeGameParticleSystem : public CDmeRenderable< CDmeDag >
{
	DEFINE_ELEMENT( CDmeGameParticleSystem, CDmeRenderable< CDmeDag > );

public:
	// Methods of IClientRenderable
	virtual const Vector &GetRenderOrigin();
	virtual const QAngle &GetRenderAngles() { return vec3_angle; }
	virtual int DrawModel( int flags, const RenderableInstance_t &instance );
	virtual void GetRenderBounds( Vector& mins, Vector& maxs );
	virtual RenderableTranslucencyType_t ComputeTranslucencyType();
//	virtual bool ShouldRenderInFastReflections() { return true; }	// SFM: not in the stock vftable (CDmeParticleSystem 0x10adad74 has 20 slots; CDmeGameParticleSystem dtor 0x22f0d0)

	// Maximum back-simulation time
	// SFM: 0x22caa0 takes a DmeTime_t after the count (stored at 0xf2da64)
	static void StartSimulation( int nParticleSystemCount, DmeTime_t time, bool bIsScrubbing, bool s_bIsManipulating );
	static void EndSimulation();

protected:
	virtual void OnAttributeChanged( CDmAttribute *pAttribute );

public:
	// Called whem attributes change
	virtual void Resolve();

	// Sets the particle system type
	void SetParticleSystemType( const char *pName );

	// Simulate particles
	void Simulate();

	// Set start, end time
	DmeTime_t GetStartTime() const;
	DmeTime_t GetEmissionStopTime() const;
	DmeTime_t GetEndTime() const;

	void SetStartTime( DmeTime_t startTime );
// DECOMP: soft
	void SoftSetEmitting_22ceb0( bool bEmitting );	// SFM: stock 0x22ceb0 sets the "emitting" attribute (+0x128/+0x12c)
	// SFM: stock 0x22e0a0 evaluates the "simulating" attribute (+0x124) at a time through its channel log
	bool SoftIsSimulatingAt_22e0a0( DmeTime_t time );
	void SoftSetSimulating_22ce90( bool bSimulating );	// SFM: stock 0x22ce90 sets the "simulating" attribute (+0x120/+0x124)
	float SoftGetSimulationTimeScale_22ce80() const;		// SFM: stock 0x22ce80 returns "simulationTimeScale" (+0x138)
	void SoftSetSimulationTimeScale_22ce60( float flScale );	// SFM: stock 0x22ce60 sets "simulationTimeScale" (attr +0x13c)
	CDmeParticleSystemDefinition *SoftGetDefinition_22cc40() const;	// SFM: stock 0x22cc40 resolves the +0xdc handle
	const char *SoftGetParticleSystemType_22cf70() const;	// SFM: stock 0x22cf70: "" when a definition is set, else the type name
	CParticleCollection *SoftGetParticleCollection_22d340();	// SFM: stock 0x22d340 creates the collection on demand
// DECOMP: endsoft
	void SetEmissionStopTime( DmeTime_t stopTime );
	void SetEndTime( DmeTime_t endTime );

	// Gets the transform associated with a particular control point
	CDmeTransform *FindOrAddControlPoint( int nControlPoint );

	void SetControlPointObject( int nControlPoint, CDmeGameModel *pGameModel );

	// Get a list of the operators which the system depends on, incuding all dependencies of all control points
	void FindAllRelevantOperatorsForSystem( CUtlVector< CDmeOperator * > &operatorList );

	// Mark the system as having been manipulated
	void SetManipulated();

	// Creates a new instance of the particle system
	bool CreateInstance();

	// Marks the particle system invalid (we are no longer simulating it)
	void MarkInvalid();

private:

	struct ControlPointState_t
	{
		matrix3x4_t m_ParentToWorld;
		CDmeVector3Log *m_pPositionLog;
		CDmeQuaternionLog *m_pOrientationLog;
		CDmeChannelsClip *m_pChannelsClip;	// SFM: +0x38, set by ComputeControlPointState 0x22de50 (stride 0x3c)
	};

	bool HasInstance() const;

	void CreateParticleCollection();
	void CleanupParticleCollection();

	// Sets control point positions + orientations
	void SetControlPoints( );

	// Simulate particles one tick
	bool SimulateStep( const ControlPointState_t *pControlPointStates,  DmeTime_t step );

	// Computes information about the control points
	void ComputeControlPointState( ControlPointState_t *pControlPointStates );

	// Updates the control point state for the current time
	void UpdateControlPoints( const ControlPointState_t *pControlPointStates, DmeTime_t time );	// SFM: 0x22d930 takes a DmeTime_t

	// Ensures # of control points
	void EnsureControlPointCount( int nCount, bool bObjectControlPoint = false );

	// Compute dag to world transform
	void ComputeDagToWorld( matrix3x4_t &mat );

	// NOTE: Both can't be set simultaneously  m_ParticleSystemType + m_hParticleSystemDefinition
	CDmaString m_ParticleSystemType;
	CDmaElement< CDmeParticleSystemDefinition > m_hParticleSystemDefinition;

	CDmaElementArray< CDmeTransform > m_ControlPoints;
	CDmaElementArray< CDmeGameModel > m_ControlModels;
	// SFM: the four time attributes are gone from the stock element (OnConstruction attribute table:
	// "simulating" +0x120, "emitting" +0x128, "randomSeed" +0x130, "simulationTimeScale" +0x138).
	// They are static here only so the donor code that is not reconstructed still compiles.
	DmeTime_t m_simulationTime = DMETIME_ZERO;
	DmeTime_t m_startTime = DMETIME_ZERO;
	DmeTime_t m_emissionStopTime = DMETIME_MAXTIME;
	DmeTime_t m_endTime = DMETIME_ZERO;
	CDmaVar< bool > m_bSFMSimulating;			// SFM: +0x120 "simulating"
	CDmaVar< bool > m_bSFMEmitting;				// SFM: +0x128 "emitting"
	CDmaVar< int > m_nRandomSeed;				// SFM: +0x130 "randomSeed" (CreateParticleCollection 0x22cdb0)
	CDmaVar< float > m_flSFMSimulationTimeScale;	// SFM: +0x138 "simulationTimeScale"

	CParticleCollection *m_pParticleCollection;
	DmeTime_t m_lastSimulationTime;
	bool m_bIsDirty;
	bool m_bIsFullRecomputationRequired;
	bool m_bControlPointChanged;
	bool m_bHasBeenManipulated;

	static DmeTime_t s_maxBackSimulationTime;
	static DmeTime_t s_simulationTimeStep;
	static float s_flSimulationTimeUsed;
	static bool s_bSimulationTimeStepChanged;
	static bool s_bInSimulation;
	static bool s_bIsScrubbing;
	static bool s_bIsManipulating;
	// SFM: new statics: 0xf2da64 = time passed to StartSimulation, 0xf2da68 = copy saved by EndSimulation (0x22cbd0)
	static DmeTime_t Unk_f2da64;
	static DmeTime_t Unk_f2da68;
};


#endif // DMEGAMEPARTICLESYSTEM_H
