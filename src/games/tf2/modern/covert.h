#pragma once

#include "weapon_runtime.h"
#include "tf_weapon_medigun.h"
#ifdef CLIENT_DLL
#include "hud.h"
#include "hudelement.h"
#include "melee.h"
#include "usermessages.h"
#endif

namespace SfmTf
{
    // Called by the shared player code. True consumes the corresponding stock action.
    bool CovertClassSkill(CTFPlayer *player);
    bool CovertCloakThink(CTFPlayer *player);
    bool CovertFeignReady(CTFPlayer *player);
    float CovertCloakPickup(CTFPlayer *player, float amount);
    float CovertSpeed(CTFPlayer *player, float speed);

    inline bool CovertFeignWatch(CTFPlayer *player)
    {
        return player && player->IsPlayerClass(TF_CLASS_SPY) &&
            Attr(player->Weapon_OwnsThisID(TF_WEAPON_INVIS), "set_weapon_mode") == 1.0f;
    }

    constexpr char FeignMessage[] = "SfmFeignDeath";
#ifdef CLIENT_DLL
    // A private HUD input. A broadcast player_death would also reach the
    // freeze panel, achievements, weapon kill counters and server listeners.
    inline void CovertFeignNotice(bf_read &msg)
    {
        const int team = msg.ReadByte();
        const int victim = msg.ReadLong();
        const int killer = msg.ReadLong();
        const int assister = msg.ReadLong();
        const int weapon = msg.ReadLong();
        const int damage = msg.ReadLong();
        const int custom = msg.ReadLong();
        char icon[64];
        if (!msg.ReadString(icon, sizeof(icon)) || msg.IsOverflowed() || !gameeventmanager)
            return;
        C_BasePlayer *local = C_BasePlayer::GetLocalPlayer();
        if (!local || (team != TF_TEAM_RED && team != TF_TEAM_BLUE) ||
            local->GetTeamNumber() != team || victim <= 0)
            return;
        const int target = engine->GetPlayerForUserID(victim);
        if (target <= 0 || target == local->entindex())
            return;
        CHudElement *hud = GetHud().FindElement("CTFHudDeathNotice");
        if (!hud)
            return;

#pragma push_macro("CreateEvent")
#undef CreateEvent
        IGameEvent *notice = gameeventmanager->CreateEvent("player_death", true);
#pragma pop_macro("CreateEvent")
        if (!notice)
            return;
        notice->SetInt("userid", victim);
        notice->SetInt("victim_entindex", target);
        notice->SetInt("death_flags", MeleeFeed::FeignDeath);
        notice->SetInt("attacker", killer);
        notice->SetInt("assister", assister);
        notice->SetInt("weaponid", weapon);
        notice->SetInt("damagebits", damage);
        notice->SetInt("customkill", custom);
        notice->SetString("weapon", icon);
        notice->SetString("weapon_logclassname", icon);
        hud->FireGameEvent(notice);
        gameeventmanager->FreeEvent(notice);
    }
#endif

    enum { StandardCharge, CriticalCharge, QuickFixCharge, VaccinatorCharge };
    enum { BulletResist, BlastResist, FireResist, ResistCount };

    int ChargeKind(const CWeaponMedigun *gun);
    float ChargeThreshold(const CWeaponMedigun *gun);
    float ChargeRate(const CWeaponMedigun *gun, CTFPlayer *patient);
    bool DeployResistance(CWeaponMedigun *gun, CTFPlayer *medic, CTFPlayer *patient);

#ifdef GAME_DLL
    // Call only after the server has applied a positive amount of damage.
    bool CovertAfterDamage(CTFPlayer *victim, const CTakeDamageInfo &info);
    bool CovertFeignedHit(CTFPlayer *victim, CTFWeaponBase *weapon);
    void UpdateHealing(CWeaponMedigun *gun, CTFPlayer *medic, CTFPlayer *patient, bool attached);
    void UpdateQuickFixOwner(CWeaponMedigun *gun, CTFPlayer *medic, bool releasing);
    bool CovertMegaHeal(CTFPlayer *player);
    void CovertMedicTick(CTFPlayer *medic, CWeaponMedigun *gun);
    void CovertMedicDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, CTakeDamageInfo &info);
    void CovertKnifeTick(CTFPlayer *player, CTFWeaponBase *knife);
    void CovertAfterStab(CTFWeaponBase *knife, CTFPlayer *victim);
    void CovertSapperTick(CTFPlayer *player, CTFWeaponBase *weapon);
    void StoreRevengeCrit(CTFPlayer *spy);
#endif
}
