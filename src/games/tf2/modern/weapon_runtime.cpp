#include "cbase.h"
#include <xmmintrin.h>
#include "weapon_runtime.h"
#include "archery.h"
#include "hauling.h"
#include "melee.h"
#include "covert.h"
#include "weapon_sounds.h"
#include "throwables.h"
#ifdef GAME_DLL
#include "server_equipment.h"
#include "action.h"
#endif
#include "tf_gamerules.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

extern ISoundEmitterSystemBase *soundemitterbase;
extern const char *pWeaponSoundCategories[NUM_SHOOT_SOUND_TYPES];

namespace SfmTf
{
float Attr(const CTFWeaponBase *weapon, const char *name, float fallback)
{
    if (!weapon || weapon->m_iSfmDefinition < 0) return fallback;
    return WeaponAttribute(weapon->m_iSfmDefinition, name, fallback);
}

bool IsItem(const CTFWeaponBase *weapon, const char *entity)
{
    return weapon && weapon->m_iSfmDefinition >= 0 &&
        !Q_stricmp(WeaponEntity(weapon->m_iSfmDefinition), entity);
}

CTFWeaponBase *SlotWeapon(CTFPlayer *player, int slot)
{
    if (!player) return nullptr;
    for (int i = 0; i < player->WeaponCount(); ++i)
    {
        auto *weapon = dynamic_cast<CTFWeaponBase *>(player->GetWeapon(i));
        if (weapon && weapon->m_iSfmSlot == slot) return weapon;
    }
    return nullptr;
}

bool Ready(CTFPlayer *player, CTFWeaponBase *weapon)
{
    return player && weapon && player->IsAlive() && player->m_flNextAttack <= gpGlobals->curtime &&
        weapon->m_flNextPrimaryAttack <= gpGlobals->curtime && weapon->CanAttack();
}

void Animate(CTFPlayer *player, CTFWeaponBase *weapon, float delay, int activity)
{
    weapon->SendWeaponAnim(activity);
    const bool alternate = activity == ACT_VM_SECONDARYATTACK;
    player->SetAnimation(PLAYER_ATTACK1);
    player->DoAnimationEvent(alternate ? PLAYERANIMEVENT_ATTACK_SECONDARY : PLAYERANIMEVENT_ATTACK_PRIMARY);
    const float next = gpGlobals->curtime + delay;
    weapon->m_flNextPrimaryAttack = next;
    weapon->m_flNextSecondaryAttack = next;
    weapon->SetWeaponIdleTime(next);
}

bool Passive(const CTFWeaponBase *weapon)
{
    if (!weapon || weapon->m_iSfmDefinition < 0) return false;
    const char *entity = WeaponEntity(weapon->m_iSfmDefinition);
    return !Q_strnicmp(entity, "tf_wearable", 11) || !Q_strnicmp(entity, "tf_weapon_parachute", 19) ||
        Attr(weapon, "is_passive_weapon") != 0;
}

bool UsesMeter(const CTFWeaponBase *weapon)
{
    if (!weapon || weapon->m_iSfmDefinition < 0) return false;
    const char *name = WeaponEntity(weapon->m_iSfmDefinition);
    return !Q_strnicmp(name, "tf_weapon_jar", 13) || !Q_strnicmp(name, "tf_weapon_lunchbox", 18) ||
        !Q_stricmp(name, "tf_weapon_cleaver") || !Q_stricmp(name, "tf_weapon_rocketpack") ||
        !Q_stricmp(name, "tf_weapon_buff_item") || !Q_stricmp(name, "tf_weapon_laser_pointer") ||
        !Q_stricmp(name, "tf_weapon_particle_cannon") || !Q_stricmp(name, "tf_weapon_flaregun_revenge") ||
        Attr(weapon, "energy_weapon_no_ammo") != 0 || Attr(weapon, "mod_use_metal_ammo_type") != 0;
}

void ClearWeaponState(CTFWeaponBase *weapon)
{
#ifdef GAME_DLL
    if (weapon->m_iSfmSlot == Melee) weapon->m_nBody = 0;
#endif
    weapon->m_iSfmMode = 0;
    weapon->m_iSfmInspectStage = 0;
    weapon->m_iSfmCount = 0;
    weapon->m_flSfmMeter = 0;
    weapon->m_flSfmReady = 0;
    weapon->m_flSfmStart = 0;
    weapon->m_flSfmEnd = 0;
    weapon->m_flSfmNext = 0;
}

namespace
{
    // Use the TF SDK's x64 AttributeConvertFromFloat<int> rounding, including
    // ties (Huntsman 12.5 -> 12, Crossbow 37.5 -> 38). The older SFM
    // mathlib truncates on MSVC x64, so keep this local to TF equipment.
    int roundCount(float value)
    {
        return _mm_cvtss_si32(_mm_set_ss(value));
    }

    template<typename F>
    void forEquipped(CTFPlayer *player, const F &visit)
    {
        if (!player) return;
        for (int i = 0; i < player->WeaponCount(); ++i)
        {
            auto *weapon = dynamic_cast<CTFWeaponBase *>(player->GetWeapon(i));
            if (weapon && weapon->m_iSfmDefinition >= 0) visit(weapon);
        }
    }

    float multiplier(CTFPlayer *player, const char *name)
    {
        float result = 1.0f;
        forEquipped(player, [&](CTFWeaponBase *weapon) {
            if (weapon == player->GetActiveWeapon() || !Attr(weapon, "provide_on_active"))
                result *= Attr(weapon, name, 1.0f);
        });
        return result;
    }
}

int ClipSize(const CTFWeaponBase *weapon, int base)
{
    if (weapon->m_iSfmDefinition < 0) return base;
    // These entities use a different base weapon script from their SFM slot.
    if (IsItem(weapon, "tf_weapon_compound_bow") || IsItem(weapon, "tf_weapon_crossbow")) return 1;
    if (IsItem(weapon, "tf_weapon_handgun_scout_primary")) return 4;
    if (IsItem(weapon, "tf_weapon_laser_pointer") || IsItem(weapon, "tf_weapon_buff_item") ||
        IsItem(weapon, "tf_weapon_rocketpack") || Passive(weapon)) return WEAPON_NOCLIP;
    if (IsItem(weapon, "tf_weapon_cleaver") || IsItem(weapon, "tf_weapon_lunchbox_drink") ||
        IsItem(weapon, "tf_weapon_lunchbox") ||
        IsItem(weapon, "tf_weapon_jar_milk") || IsItem(weapon, "tf_weapon_jar") ||
        IsItem(weapon, "tf_weapon_jar_gas")) return 1;
    if (IsItem(weapon, "tf_weapon_raygun") || IsItem(weapon, "tf_weapon_drg_pomson")) return 4;
    const int overrideSize = static_cast<int>(Attr(weapon, "mod_max_primary_clip_override"));
    if (overrideSize != 0) return overrideSize;
    if (base < 0) return base;
    const int bonus = int(Attr(weapon, "clipsize_increase_on_kill"));
    if (bonus > 0) base += clamp(weapon->m_iSfmCount.Get(), 0, bonus);
    const float scaled = base * Attr(weapon, "mult_clipsize", 1.0f);
    return clamp(roundCount(scaled) + int(Attr(weapon, "mult_clipsize_upgrade_atomic")), 1, 255);
}

int MaxAmmo(CTFPlayer *player, int index, int base)
{
    const char *key = nullptr;
    switch (index)
    {
    case TF_AMMO_PRIMARY: key = "mult_maxammo_primary"; break;
    case TF_AMMO_SECONDARY: key = "mult_maxammo_secondary"; break;
    case TF_AMMO_METAL: key = "mult_maxammo_metal"; break;
    case TF_AMMO_GRENADES1: key = "mult_maxammo_grenades1"; break;
    default: return base;
    }
    if (base <= 0) return base;
    return clamp(roundCount(base * multiplier(player, key)), 0, 999);
}

float PlayerSpeed(CTFPlayer *player, float speed)
{
    auto *active = player->GetActiveTFWeapon();
    speed *= multiplier(player, "mult_player_movespeed");
    speed *= Attr(active, "mult_player_movespeed_active", 1.0f);
    speed *= Attr(active, "mult_move_speed_when_active", 1.0f);
    if (player->m_Shared.InCond(TF_COND_AIMING))
        speed *= Attr(active, "mult_player_aiming_movespeed", 1.0f);
    speed = MeleeSpeed(player, speed);
    speed = MarksmanSpeed(player, speed);
    speed = CovertSpeed(player, speed);
    speed = ThrowableSpeed(player, speed);
    return HaulingSpeed(player, SupportSpeed(player, speed));
}

float JumpMultiplier(CTFPlayer *player)
{
    return multiplier(player, "mod_jump_height") *
        Attr(player->GetActiveTFWeapon(), "mod_jump_height_from_weapon", 1.0f);
}

bool CanAirDash(CTFPlayer *player)
{
    auto *primary = SlotWeapon(player, Primary);
    int used = player->m_Shared.AirDashes();
    if (IsItem(primary, "tf_weapon_soda_popper") && primary->m_flSfmEnd > gpGlobals->curtime)
        return used < 5;
    auto *active = player->GetActiveTFWeapon();
    if (Attr(active, "set_scout_doublejump_disabled")) return false;
    // The Atomizer's extra jump becomes available after deploying the bat.
    return used == 0 || (used < 1 + int(Attr(active, "air_dash_count")) &&
                         gpGlobals->curtime >= player->GetNextAttack());
}

void AirDashUsed(CTFPlayer *player)
{
    auto *primary = SlotWeapon(player, Primary);
    const float loss = Attr(primary, "hype_resets_on_jump");
    if (loss > 0)
    {
        primary->m_flSfmMeter = MAX(0.0f, primary->m_flSfmMeter.Get() - loss);
        player->TeamFortress_SetSpeed();
    }
}

float DeployTime(CTFWeaponBase *weapon, float time)
{
    time *= multiplier(weapon->GetTFPlayerOwner(), "mult_deploy_time");
    if (IsModernMelee(weapon)) return MeleeDeployTime(weapon, time);
    return time * Attr(weapon, "mult_single_wep_deploy_time", 1.0f);
}

float ReloadTime(CTFWeaponBase *weapon, float time)
{
    if (weapon->m_iSfmDefinition < 0) return time;
    if (IsItem(weapon, "tf_weapon_handgun_scout_primary")) time = 1.0f;
    time *= Attr(weapon, "mult_reload_time", 1.0f);
    time *= Attr(weapon, "mult_reload_time_hidden", 1.0f);
    auto *player = weapon->GetTFPlayerOwner();
    if (player && player->m_Shared.GetNumHealers())
        time *= Attr(weapon, "mult_reload_time_while_healed", 1.0f);
    return MAX(time, gpGlobals->interval_per_tick);
}

float FireDelay(CTFWeaponBase *weapon, float time)
{
    if (weapon->m_iSfmDefinition < 0) return time;
    if (IsItem(weapon, "tf_weapon_handgun_scout_primary")) time = 0.36f;
    time *= Attr(weapon, "mult_postfiredelay", 1.0f);
    const float low = Attr(weapon, "mult_postfiredelay_with_reduced_health", 1.0f);
    auto *player = weapon->GetTFPlayerOwner();
    if (low != 1.0f && player && player->GetMaxHealth() > 0)
        time *= RemapValClamped(float(player->GetHealth()) / player->GetMaxHealth(), 0.2f, 0.9f, low, 1.0f);
    return MAX(time, gpGlobals->interval_per_tick);
}

float GunDamage(CTFWeaponBase *weapon, float damage)
{
    if (weapon->m_iSfmDefinition < 0) return damage;
    if (IsItem(weapon, "tf_weapon_handgun_scout_primary")) damage = 12.0f;
    auto *owner = weapon->GetTFPlayerOwner();
    if (owner && owner->m_Shared.InCond(TF_COND_DISGUISED))
        damage *= Attr(weapon, "mult_dmg_disguised", 1.0f);
    return damage * Attr(weapon, "mult_dmg", 1.0f);
}

int BulletCount(CTFPlayer *player, int weaponID, int count)
{
    auto *weapon = player->GetActiveTFWeapon();
    if (!weapon || weapon->GetWeaponID() != weaponID || weapon->m_iSfmDefinition < 0) return count;
    if (IsItem(weapon, "tf_weapon_handgun_scout_primary")) return 4;
    return clamp(roundCount(count * Attr(weapon, "mult_bullets_per_shot", 1.0f)), 1, 64);
}

const char *ShootSound(const CTFWeaponBase *weapon, int index)
{
    if (!soundemitterbase || weapon->m_iSfmDefinition < 0 || index < 0 ||
        index >= NUM_SHOOT_SOUND_TYPES || !pWeaponSoundCategories[index]) return nullptr;
    char key[64];
    V_snprintf(key, sizeof(key), "sound_%s", pWeaponSoundCategories[index]);
    const char *value = WeaponStringAttribute(weapon->m_iSfmDefinition, key);
    if (!*value) return nullptr;
    return soundemitterbase->GetSoundIndex(value) != soundemitterbase->InvalidIndex() ? value : nullptr;
}

void WeaponTick(CTFPlayer *player)
{
    if (!player->IsAlive() || player->IsObserver()) return;
#ifdef GAME_DLL
    ProcessAction(player);
#endif
    if (auto *active = player->GetActiveTFWeapon()) active->HandleSfmInspect(player);
    forEquipped(player, [player](CTFWeaponBase *weapon) {
        ArcheryTick(player, weapon);
        ThrowableTick(player, weapon);
        MeleeTick(player, weapon);
        EngineerTick(player, weapon);
        OrdnanceTick(player, weapon);
        FlamesTick(player, weapon);
        SupportTick(player, weapon);
        CovertTick(player, weapon);
        MarksmanTick(player, weapon);
    });
}

bool WeaponFrame(CBaseCombatWeapon *active)
{
    auto *weapon = dynamic_cast<CTFWeaponBase *>(active);
#ifdef GAME_DLL
    // Repositioning an existing object bypasses the normal purchase path.
    if (HaulingFrame(weapon)) return true;
#endif
    if (!weapon || weapon->m_iSfmDefinition < 0) return false;
    auto *player = weapon->GetTFPlayerOwner();
    if (!player || !player->IsAlive() || Passive(weapon)) return true;
    return ArcheryFrame(player, weapon) || ThrowableFrame(player, weapon) ||
        MeleeFrame(player, weapon) || EngineerFrame(player, weapon) ||
        OrdnanceFrame(player, weapon) || FlamesFrame(player, weapon) ||
        SupportFrame(player, weapon) || CovertFrame(player, weapon) ||
        MarksmanFrame(player, weapon);
}

#ifdef GAME_DLL
void PrecacheEquipment()
{
    PrepareWeaponSounds();
    PrecacheActions();
    PrecacheArchery();
    PrecacheMelee();
    PrecacheThrowables();
    PrecacheEngineer();
    PrecacheOrdnance();
    PrecacheFlames();
    PrecacheSupport();
}

int PlayerHealth(CTFPlayer *player, int base)
{
    if (base <= 0) return base;
    forEquipped(player, [&](CTFWeaponBase *weapon) {
        if (weapon == player->GetActiveWeapon() || !Attr(weapon, "provide_on_active"))
        {
            base += int(Attr(weapon, "add_maxhealth"));
            base += int(Attr(weapon, "add_maxhealth_nonbuffed"));
        }
    });
    base = MeleeHealth(player, base);
    base = ThrowableHealth(player, base);
    return MAX(1, base);
}

void RegenerateEquipment(CTFPlayer *player, float &healthRemainder, float &nextAmmo)
{
    const float sinceDamage = gpGlobals->curtime - player->GetLastDamageTime();
    if (player->IsPlayerClass(TF_CLASS_MEDIC))
    {
        auto *patient = ToTFPlayer(player->MedicGetHealTarget());
        const float base = patient && patient->GetHealth() < patient->GetMaxHealth() ? 6.0f : 3.0f;
        healthRemainder += base * RemapValClamped(sinceDamage, 5, 10, 1, 2);
    }
    const bool refill = nextAmmo <= gpGlobals->curtime;
    const float scale = sinceDamage < 5 ? 0.25f : RemapValClamped(sinceDamage, 5, 10, 0.5f, 1.0f);
    forEquipped(player, [&](CTFWeaponBase *weapon) {
        if (weapon != player->GetActiveWeapon() && Attr(weapon, "provide_on_active")) return;
        healthRemainder += scale * Attr(weapon, "add_health_regen");
        if (!refill) return;
        const int metal = int(Attr(weapon, "add_metal_regen"));
        if (metal > 0) player->GiveAmmo(metal, TF_AMMO_METAL, true);
        const float ammo = Attr(weapon, "addperc_ammo_regen");
        if (ammo > 0)
        {
            for (int type : {TF_AMMO_PRIMARY, TF_AMMO_SECONDARY})
                player->GiveAmmo(roundCount(ammo * player->GetMaxAmmo(type)), type, true);
        }
    });
    if (refill) nextAmmo = gpGlobals->curtime + 5.0f;
    const int amount = int(healthRemainder);
    healthRemainder -= amount;
    if (amount > 0 && player->GetHealth() < player->GetMaxHealth())
        player->TakeHealth(amount, DMG_GENERIC);
    else if (amount < 0)
        player->TakeDamage(CTakeDamageInfo(player, player, nullptr, -amount, DMG_GENERIC));
}

void BeforeDamage(CTFPlayer *victim, CTakeDamageInfo &hit)
{
    WeaponDamage info(hit);
    auto *attacker = ToTFPlayer(info.GetAttacker());
    auto *source = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    const int type = info.GetDamageType();
    auto *held = victim->GetActiveTFWeapon();
    if (attacker && attacker != victim && source && source->m_iSfmDefinition >= 0)
    {
        info.ScaleDamage(Attr(source, "mult_dmg_vs_players", 1.0f));
        info.ScaleDamage(Attr(source, victim->m_Shared.InCond(TF_COND_BURNING) ?
            "mult_dmg_vs_burning" : "mult_dmg_vs_nonburning", 1.0f));
    }
    if (!Attr(source, "mod_pierce_resists_absorbs"))
    {
        info.ScaleDamage(multiplier(victim, "mult_dmgtaken"));
        info.ScaleDamage(Attr(held, "mult_dmgtaken_active", 1.0f));
        if ((type & (DMG_BULLET | DMG_BUCKSHOT)) && !(type & (DMG_CLUB | DMG_SLASH)))
            info.ScaleDamage(multiplier(victim, "mult_dmgtaken_from_bullets"));
        if (type & DMG_BLAST) info.ScaleDamage(multiplier(victim, "mult_dmgtaken_from_explosions"));
        if (type & (DMG_BURN | DMG_IGNITE))
        {
            info.ScaleDamage(multiplier(victim, "mult_dmgtaken_from_fire"));
            info.ScaleDamage(Attr(held, "mult_dmgtaken_from_fire_active", 1.0f));
        }
    }
    ThrowableDamage(victim, attacker, source, info);
    if (info.GetDamage() <= 0.0f)
    {
        hit = info;
        return;
    }
    MeleeDamage(victim, attacker, source, info);
    EngineerDamage(victim, attacker, source, info);
    OrdnanceDamage(victim, attacker, source, info);
    FlamesDamage(victim, attacker, source, info);
    MarksmanDamage(victim, attacker, source, info);
    SupportDamage(victim, attacker, source, info);
    if (attacker && info.miniCrit && !(info.GetDamageType() & DMG_CRITICAL))
    {
        if (Attr(source, "minicrits_become_crits"))
            info.AddDamageType(DMG_CRITICAL);
        else
        {
            info.ScaleDamage(1.35f);
            if (victim->WorldSpaceCenter().DistToSqr(attacker->WorldSpaceCenter()) >= 512.f * 512.f)
                info.SetDamageType(info.GetDamageType() & ~DMG_USEDISTANCEMOD);
        }
    }
    if ((info.GetDamageType() & DMG_CRITICAL) && !Attr(source, "mod_pierce_resists_absorbs"))
        info.ScaleDamage(multiplier(victim, "mult_dmgtaken_from_crit"));
    CovertDamage(victim, attacker, source, info);
    hit = info;
}

void AfterDamage(CTFPlayer *victim, const CTakeDamageInfo &info, int previousHealth)
{
    // Charge meters and return health only for damage the server accepted.
    // At this point distance, resistance, critical damage and immunity are known.
    const float dealt = float(previousHealth - MAX(victim->GetHealth(), 0));
    if (dealt <= 0) return;
    auto *attacker = ToTFPlayer(info.GetAttacker());
    auto *source = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    const int type = info.GetDamageType();
    const bool feigned = CovertAfterDamage(victim, info);
    if (!feigned) MeleeNotice(victim, attacker, source, info);
    MarksmanDealt(victim, attacker, source, type, dealt);
    if (!attacker || !attacker->IsAlive() || victim->InSameTeam(attacker)) return;
    ThrowableDealt(victim, attacker, dealt);
    FlamesDealt(attacker, type, dealt);
    SupportDealt(attacker, dealt);
}

void OnKill(CTFPlayer *victim, CTFPlayer *attacker, const CTakeDamageInfo &info)
{
    auto *source = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    if (attacker->GetTeamNumber() == victim->GetTeamNumber()) return;
    const float healing = Attr(source, "heal_on_kill");
    if (healing > 0 && attacker->IsAlive()) attacker->TakeHealth(healing, DMG_GENERIC);
    const float duration = Attr(source, "add_onkill_critboost_time");
    if (duration > 0) attacker->m_Shared.AddCond(TF_COND_CRITBOOSTED, duration);
    MeleeKill(victim, attacker, source);
    CovertKill(victim, attacker, source);
    MarksmanKill(victim, attacker, source);
}
#endif
}
