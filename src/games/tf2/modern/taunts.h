#pragma once

#ifdef GAME_DLL
class CBaseEntity;
class CBasePlayer;
class CTFPlayer;
class CUserCmd;

namespace SfmTf
{
    // Optional scene override for items backed by a different legacy weapon.
    // A null result leaves scene selection to the normal response system.
    const char *WeaponTauntScene(CTFPlayer *player);

    // Call after the scene has started and the legacy attack fields are reset.
    // True replaces only the legacy attack selection for this particular taunt.
    bool StartWeaponTaunt(CTFPlayer *player, const char *response, CBaseEntity *scene);
    void WeaponTauntThink(CTFPlayer *player, CBaseEntity *scene, float tauntEnd);

    // Run before weapon selection and button processing in CPlayerMove::RunCommand.
    void ApplyTauntStun(CBasePlayer *player, CUserCmd *cmd);

    // SDK custom damage ID excluded from Gunboats' rocket jump reduction.
    constexpr int GrenadeTauntDamage = 21;
    const char *WeaponTauntKillName(int customDamage);
    const char *WeaponTauntKillName(int customDamage, CBaseEntity *attacker);
}
#endif
