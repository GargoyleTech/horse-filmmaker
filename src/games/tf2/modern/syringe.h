#pragma once

class CTFProjectile_Syringe;
class CEffectData;

namespace SfmTf
{
    const char *SyringeModel();
    CTFProjectile_Syringe *LaunchSyringe(const Vector &origin, const QAngle &angles,
        CBaseEntity *owner, CBaseEntity *scorer, bool critical, int modelIndex, const char *effect);
#ifdef CLIENT_DLL
    void SyringeVisual(const CEffectData &data, float gravity);
#else
    void PrecacheSyringeTrails();
#endif
}
