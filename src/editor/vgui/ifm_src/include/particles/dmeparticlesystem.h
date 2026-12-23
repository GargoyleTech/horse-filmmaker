//====== SFM CDmeParticleSystem (reconstructed, partial) ======
//
// SFM: RTTI in stock ifm.dll: CDmeParticleSystem : CDmeRenderable<CDmeDag>
//   (CDmeDag at +0, IClientUnknown at +0xa0, IClientRenderable at +0xa4; vftables 0xadad74,
//   0xadad40, 0xadac8c). sizeof(CDmeDag) is 0xa0 in the portal2 headers, as in SFM.
// Only the bounds read by GetRenderOrigin (stock 0x10231420, IClientRenderable slot 1) are
// placed; their names are placeholders.
//==============================================================================
#ifndef SFM_DMEPARTICLESYSTEM_H
#define SFM_DMEPARTICLESYSTEM_H
#pragma once

#include "movieobjects/dmedag.h"
#include "toolutils/enginetools_int.h"
#include "toolframework/itoolentity.h"
#include "toolutils/dmerenderable.h"

class CDmeParticleSystem : public CDmeRenderable< CDmeDag >
{
	DEFINE_ELEMENT( CDmeParticleSystem, CDmeRenderable< CDmeDag > );

public:
	virtual const Vector &GetRenderOrigin( void );

	char m_ParticleSystemPad[ 0x124 - sizeof( CDmeRenderable< CDmeDag > ) ];
	Vector m_vecBoundsMin;	// +0x124
	Vector m_vecBoundsMax;	// +0x130
};

#endif // SFM_DMEPARTICLESYSTEM_H
