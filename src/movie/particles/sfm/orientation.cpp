#include "particles/particles.h"
void (CParticleCollection::*g_emitOrientation)(int, const Vector &, const Vector &, const Vector &) = &CParticleCollection::SetControlPointOrientation;
