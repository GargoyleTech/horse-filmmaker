#pragma once

#include "weapon_runtime.h"

namespace SfmTf
{
    // Use the same cost for the PDA, CanBuild and StartedBuildingObject.
    int EngineerBuildCost(CTFPlayer *player, int type, int baseCost);

#ifdef GAME_DLL
    // Call at non-resupply metal sources, before the inventory cap.
    int EngineerMetalPickup(CTFPlayer *player, int amount);

    // The legacy building send tables are also consumed by the SFM tools.
    // Keep the extra targeting state on the server, keyed by sentry handle.
    struct SentryControl
    {
        CHandle<CBaseObject> sentry;
        EHANDLE target;
        EHANDLE lock;
        Vector aim;
        float lockUntil = 0;
        float shieldUntil = 0;
        float nextBeam = 0;
        float nextShield = 0;
        int assists = 0;
        float hitUntil[MAX_PLAYERS + 1] = {};
        bool controlled = false;
        bool shellQueued = false;
        bool shells = false;
        bool rockets = false;
    };

    const float WranglerShield = 0.33f;
    SentryControl *EngineerSentry(CBaseObject *sentry);
    bool EngineerShielded(CBaseObject *sentry);
    bool EngineerMini(CBaseObject *building);
    void UpdateWrangler(CBaseObject *sentry, SentryControl &state, bool canTrack);
    void SentryDestroyed(CBaseObject *sentry);
    float EngineerBuildingDamage(CBaseObject *building, const CTakeDamageInfo &info, float damage);
    void FinishWidowShot(CTFPlayer *player, CTFWeaponBase *weapon);
    void EngineerBeam(int team, const Vector &start, const Vector &end, float width, float noise = 0);
    void FirePomson(CTFPlayer *player, CTFWeaponBase *weapon);
    void FireShortCircuit(CTFPlayer *player, CTFWeaponBase *weapon, bool orb);
    void FinishEureka(CTFPlayer *player, bool useExit);
#endif
}
