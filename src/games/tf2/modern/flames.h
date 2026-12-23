#pragma once

#include "weapon_runtime.h"

// These helpers use the actual equipped item,
// even though the engine still sees one of the three legacy weapon classes.
namespace SfmTf
{
    enum FlareMode { NormalFlare, Detonator, Manmelter, ScorchShot };

    inline bool IsFireball(const CTFWeaponBase *w)
    {
        return IsItem(w, "tf_weapon_rocketlauncher_fireball");
    }

    inline bool IsPhlog(const CTFWeaponBase *w)
    {
        return IsItem(w, "tf_weapon_flamethrower") && Attr(w, "burn_damage_earns_rage") != 0;
    }

    inline int FlareType(const CTFWeaponBase *w)
    {
        return IsItem(w, "tf_weapon_flaregun_revenge") ? Manmelter : int(Attr(w, "set_weapon_mode"));
    }

    inline bool PhlogCrit(const CTFWeaponBase *w)
    {
        return w->m_iSfmMode == 2 && w->m_flSfmEnd > gpGlobals->curtime && IsPhlog(w);
    }

    void BeginPressureRecharge(CTFWeaponBase *w, bool airblast);

    bool FlameParticle(const char *name);
#ifdef GAME_DLL
    bool FlameSound(CBaseEntity *entity, const char *name);
    void LightArrow(CTFPlayer *player);
    float FlamesBurnDuration(CTFPlayer *victim, CTFWeaponBase *weapon, float remaining, float fallback);
    void EmitFlame(CTFPlayer *p, CTFWeaponBase *w, EHANDLE &stream, const Vector &origin, int damageType);
    void LaunchFireball(CTFPlayer *p, CTFWeaponBase *w);
    void AcceleratePressure(CTFWeaponBase *w);
    void Airblast(CTFPlayer *p, CTFWeaponBase *w, const Vector &forward);
    CBaseEntity *LaunchFlare(CTFPlayer *p, CTFWeaponBase *w, const Vector &origin, const QAngle &angles, float damage);
    void DetonateFlares(CTFPlayer *p, CTFWeaponBase *w);
    void AbsorbFlames(CTFPlayer *p, CTFWeaponBase *w);
    void RingOfFire(CTFPlayer *p, CTFWeaponBase *w, float damage);
#endif
}
