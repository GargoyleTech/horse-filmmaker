#pragma once

class CTakeDamageInfo;
class C_BaseAnimating;
class C_TFPlayer;
class CMaterialReference;
class Vector;

namespace SfmTf
{
    // DT_TFRagdoll.m_iSfmDeathEffect, unsigned 3 bits. Zero is a normal death.
    enum DeathEffect
    {
        DeathNone = 0,
        DeathGold,
        DeathIce,
        DeathAsh,
        DeathPlasma,
        DeathPlasmaCharged
    };

#ifdef CLIENT_DLL
    // Returns the duration of a timed effect, or zero for the usual ragdoll lifetime.
    float StartDeathEffect(C_BaseAnimating &body, int effect, int team, const Vector &feet, CMaterialReference &material);
    void UpdateDeathEffect(C_BaseAnimating &body, int effect, float timeLeft);
    void StartPlasmaGibs(C_TFPlayer &player, int team);
#else
    DeathEffect GetDeathEffect(const CTakeDamageInfo &info);
#endif
}
