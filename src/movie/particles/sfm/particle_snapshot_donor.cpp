#include "particles/particles.h"

// Taking the address emits the SDK's inline control-point snapshot setter.
void (CParticleCollection::*g_emitControlPointSnapshot)( int, CParticleSnapshot * ) =
	&CParticleCollection::SetControlPointSnapshot;
