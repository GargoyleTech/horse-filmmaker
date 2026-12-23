//====== SFM legacy DME particle system: shared types (reconstructed; hand-written) ======
//
// Included first by the generated particles/particles_elements.h. Merged from the pilot headers
// sfm_dmeparticles.h, sfm_dmeparticleupdaters.h and particles/dmeparticleoperators.h (removed).
//
// SFM: the "DmeRandomEmitter" particle system that HL2-era recording code describes with KeyValues
// (hl2_src game/client/fx.cpp adds "DmePositionVelocityUpdater" under "updaters"). RTTI
// .?AVCDmeParticleInitializer@@ / .?AVCDmeParticleUpdater@@ and their subclasses (vftables
// 0xad9c9c..0xada6xx). CDmElement fills slots 0..13. Initializers add 3 virtuals (17 slots), updaters
// add 2 (16 slots). Slot 14 reads the operator's parameters from KeyValues (the sibling emitter's
// error string names it "CDmeRandomEmitter::LoadFromKeyValues"); the base's slot 14 is empty
// (0x1f3e50, an ICF'd empty 'void f(void*)'). The names of slots 15/16 and of the particle record
// are reconstructions (no string evidence).
//==============================================================================
#ifndef PARTICLES_TYPES_H
#define PARTICLES_TYPES_H
#pragma once

#include "mathlib/vector.h"
#include "Color.h"
#include "tier1/utlvector.h"

class KeyValues;
class CDmElement;

// SFM: one simulated particle, 100 bytes (the position-velocity updater (0x230df0) and the sprite
// emitter's particle vector at +0xc8 step by 0x64). Field offsets come from the operators that touch
// them; names are reconstructions.
struct DmeParticle_t
{
	int m_nIndex;				// 0x00 voxel initializer (0x232d60) derives the grid cell from it
	int m_nFlags;				// 0x04 the sprite emitter's simulate (0x236990) sets bit 0 on dead particles
	Vector m_Position;			// 0x08
	Vector m_InitialPosition;	// 0x14
	Vector m_Velocity;			// 0x20
	float m_flSpawnTime;		// 0x2c
	float m_flLifetime;			// 0x30 random-lifetime initializer (0x2336a0)
	float m_flRadius;			// 0x34 the sprite emitter's bounds walk (0x2350d0) reads it
	float m_flRoll;				// 0x38 roll updater (0x230f20)
	float m_flRollRate;			// 0x3c
	float m_flInitialRollRate;	// 0x40 used when attenuating the roll rate
	Color m_Color;				// 0x44 color initializers write r,g,b
	Color m_StartColor;			// 0x48 copied from m_Color; color updater (0x2318b0) lerps
	Color m_EndColor;			// 0x4c   from start to end color
	float m_flStartRadius;		// 0x50 endpoints for the size updater
	float m_flEndRadius;		// 0x54
	float m_flVelocityDecayTo;	// 0x58 fraction of the initial velocity after m_flVelocityDecayTime
	float m_flVelocityDecayTime;	// 0x5c
	unsigned char m_nStartAlpha;	// 0x60 alpha-linear updater (0x2343d0) lerps m_Color[3]
	unsigned char m_nEndAlpha;		// 0x61   from start to end alpha
	char m_pad62[0x2];
};

// SFM: the simulation state handed to initializers (arg 1) and updaters (only arg). The sprite
// emitter's simulate (0x236990) builds it on the stack: { its first argument, this, its previous
// simulation time (this+0x108), the new time, first particle, last particle }.
struct DmeParticleSimState_t
{
	void *m_pContext;			// 0x00 passed through from the emitter's caller
	CDmElement *m_pEmitter;		// 0x04 position-moving initializer (0x233190) reads a float at +0x5c
	float m_flPreviousTime;		// 0x08
	float m_flCurrentTime;		// 0x0c
	DmeParticle_t *m_pFirstParticle;	// 0x10 updaters walk [first, last]
	DmeParticle_t *m_pLastParticle;		// 0x14
};

#endif // PARTICLES_TYPES_H
