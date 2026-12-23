#pragma once

#ifdef CLIENT_DLL
class CHudTexture;
#endif

namespace SfmTf
{
#ifdef GAME_DLL
    struct WeaponNotice
    {
        const char *icon;
        const char *log;
    };

    // The engine event uses short, unprefixed names and legacy weapon IDs.
    WeaponNotice NoticeForDamage(const CTakeDamageInfo &info, CBasePlayer *scorer,
                                 const char *legacy, int &weaponID);
#else
    CHudTexture *NoticeAtlasIcon(const char *icon, bool inverted);
    CHudTexture *NoticeItemIcon(const char *weapon, int attackerIndex);
    const char *NoticeFallback(const char *weapon, int weaponID);
#endif
}
