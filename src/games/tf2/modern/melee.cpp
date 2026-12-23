#include "cbase.h"
#include "weapon_runtime.h"
#include "melee.h"
#include "tf_gamerules.h"

namespace SfmTf
{
bool IsModernMelee(const CTFWeaponBase *w)
{
    return w && w->m_iSfmDefinition >= 0 && w->m_iSfmSlot == Melee &&
           w->GetWeaponID() != TF_WEAPON_KNIFE && w->GetWeaponID() != TF_WEAPON_WRENCH;
}

static bool CollectsHeads(CTFWeaponBase *w)
{
    return IsModernMelee(w) && IsItem(w, "tf_weapon_sword") && Attr(w, "decapitate_type") != 0;
}

static int HeadCount(CTFPlayer *p)
{
    CTFWeaponBase *sword = SlotWeapon(p, Melee);
    return CollectsHeads(sword) ? sword->m_iSfmCount.Get() : 0;
}

// Shield state lives on the unselectable secondary. Count holds the bonus
// already committed to a swing, independently of the post-charge window.
enum ShieldMode { ShieldFresh, ShieldRecharging, ShieldCharging, PostMini, PostCrit };
enum ChargeAttack { NormalSwing, MiniSwing, CritSwing };

CTFWeaponBase *MeleeShield(CTFPlayer *p)
{
    if (!p || !p->IsPlayerClass(TF_CLASS_DEMOMAN))
        return NULL;
    CTFWeaponBase *w = SlotWeapon(p, Secondary);
    return w && IsItem(w, "tf_wearable_demoshield") ? w : NULL;
}

bool MeleeCharging(CTFWeaponBase *shield)
{
    return shield && shield->m_iSfmMode == ShieldCharging;
}

bool MeleeChargeMiniCrit(CTFPlayer *p)
{
    CTFWeaponBase *shield = MeleeShield(p);
    return shield && shield->m_iSfmCount == MiniSwing;
}

void MeleeRefill(CTFWeaponBase *shield, float fraction)
{
    if (shield && fraction > 0)
        shield->m_flSfmMeter = MIN(100.0f, shield->m_flSfmMeter + 100.0f * fraction);
}

static void FinishCharge(CTFPlayer *p, CTFWeaponBase *shield)
{
    const float remaining = shield->m_flSfmMeter;
    const bool limited = Attr(shield, "lose_demo_charge_on_damage_when_charging") != 0;
    shield->m_iSfmMode = remaining > 75 ? ShieldRecharging : (limited || remaining > 40 ? PostMini : PostCrit);
    shield->m_flSfmMeter = 0;
    shield->m_flSfmEnd = gpGlobals->curtime + 0.3f;
    p->TeamFortress_SetSpeed();
}

static void ShieldTick(CTFPlayer *p, CTFWeaponBase *shield)
{
    const float now = gpGlobals->curtime;
    const float delta = gpGlobals->frametime;
    const bool secondary = (p->m_nButtons & IN_ATTACK2) != 0;
    // DoClassSpecialSkill would otherwise call the backing sticky launcher.
    p->m_nButtons &= ~IN_ATTACK2;
    const bool pressed = secondary && shield->m_flSfmReady == 0;
    shield->m_flSfmReady = secondary ? 1.0f : 0.0f;

    if (shield->m_iSfmMode == ShieldFresh)
    {
        shield->m_iSfmMode = ShieldRecharging;
        shield->m_flSfmMeter = 100;
    }
    if (!MeleeCharging(shield))
    {
        if (now >= shield->m_flSfmEnd)
            shield->m_iSfmMode = ShieldRecharging;
        MeleeRefill(shield, 0.083f * delta * Attr(shield, "charge_recharge_rate", 1));
        if (!pressed || shield->m_flSfmMeter < 100 || !p->CanAttack() ||
            p->m_Shared.InCond(TF_COND_TAUNTING) || p->GetMoveType() != MOVETYPE_WALK ||
            (TFGameRules() && TFGameRules()->State_Get() == GR_STATE_PREROUND))
            return;

        CTFWeaponBase *blade = SlotWeapon(p, Melee);
        shield->m_flSfmStart = 1.5f + (blade && blade == p->GetActiveWeapon() ? Attr(blade, "mod_charge_time") : 0);
        shield->m_flSfmNext = p->EyeAngles().y;
        shield->m_iSfmMode = ShieldCharging;
#ifdef GAME_DLL
        MeleeCleanse(p);
#endif
        p->TeamFortress_SetSpeed();
    }

    const float duration = MAX(shield->m_flSfmStart.Get(), 0.01f);
    const float remaining = MAX(0.0f, shield->m_flSfmMeter - 100.0f * delta / duration);
    shield->m_flSfmMeter = remaining;
    if (remaining <= 0 || p->GetMoveType() != MOVETYPE_WALK || p->m_Shared.InCond(TF_COND_TAUNTING))
    {
        FinishCharge(p, shield);
        return;
    }

    CTFWeaponBase *boots = SlotWeapon(p, Primary);
    const float turning = Attr(shield, "charge_turn_control", 1) * (boots ? Attr(boots, "charge_turn_control", 1) : 1);
    const float cap = 0.45f * turning * delta / gpGlobals->interval_per_tick;
    const float yaw = shield->m_flSfmNext + clamp(AngleDiff(p->EyeAngles().y, shield->m_flSfmNext), -cap, cap);
    shield->m_flSfmNext = AngleNormalize(yaw);
    Vector forward;
    AngleVectors(QAngle(0, yaw, 0), &forward);

    // Check the distance the hull will cover this command. Keep the player's
    // vertical velocity so airborne charges still follow ramps and gravity.
    const float speed = 750.0f;
    if (remaining < 90)
    {
        trace_t trace;
        const Vector start = p->WorldSpaceCenter();
        const Vector extent(24, 24, 18);
        UTIL_TraceHull(start, start + forward * (speed * delta + 2), -extent, extent,
                       MASK_PLAYERSOLID, p, COLLISION_GROUP_PLAYER_MOVEMENT, &trace);
        if (trace.fraction < 1 && (!trace.m_pEnt || trace.m_pEnt->GetTeamNumber() != p->GetTeamNumber()))
        {
            // End first so a bash kill can refill the newly emptied meter.
            FinishCharge(p, shield);
            p->SetAbsVelocity(Vector(0, 0, p->GetAbsVelocity().z));
#ifdef GAME_DLL
            if (trace.m_pEnt && trace.m_pEnt->IsPlayer())
            {
                const int heads = MIN(HeadCount(p), 5);
                const float base = RemapValClamped(remaining, 90.0f, 40.0f, 15.0f, 50.0f);
                MeleeBash(p, shield, trace, base * (1 + heads * 0.1f) * Attr(shield, "charge_impact_damage", 1), forward);
            }
#endif
            return;
        }
    }
    Vector velocity = forward * speed;
    velocity.z = p->GetAbsVelocity().z;
    p->SetAbsVelocity(velocity);
}

float MeleeDeployTime(CTFWeaponBase *w, float time)
{
    if (!IsModernMelee(w))
        return time;
    // The legacy Deploy passes 0.67 s times any player-wide modifiers.
    // Modern melee starts from the SDK's 0.5 s switch duration.
    time *= (0.5f / 0.67f) * Attr(w, "mult_single_wep_deploy_time", 1);
    if (Attr(w, "is_a_sword") > 0)
        time *= 1.75f;
    return time;
}

bool MeleeHolster(CTFPlayer *p, CTFWeaponBase *w, CBaseCombatWeapon *next)
{
    if (!p || !IsModernMelee(w))
        return true;

    const float now = gpGlobals->curtime;
    if (next && next != w && p->IsAlive() && p->GetActiveWeapon() == w)
    {
        if (Attr(w, "honorbound") && !w->m_iSfmCount && now >= p->GetNextAttack())
        {
            if (p->GetHealth() <= 50)
                return false;
#ifdef GAME_DLL
            p->TakeDamage(CTakeDamageInfo(p, p, w, 50, DMG_CLUB | DMG_PREVENT_PHYSICS_FORCE));
#endif
        }
        // Deploy preserves later attack timers, including this outgoing cost.
        float penalty = Attr(w, "is_a_sword") ? 1.75f : 1.0f;
        if (now >= p->GetNextAttack())
            penalty *= Attr(w, "mult_switch_from_wep_deploy_time", 1);
        if (penalty > 1)
        {
            CTFWeaponBase *incoming = dynamic_cast<CTFWeaponBase *>(next);
            const float delay = (incoming ? DeployTime(incoming, 0.5f) : 0.5f) * penalty;
            next->m_flNextPrimaryAttack = MAX(next->m_flNextPrimaryAttack.Get(), now + delay);
        }
        const float mark = Attr(w, "self_mark_for_death");
        if (mark > 0)
            w->m_flSfmEnd = now + mark;
    }
    if (Attr(w, "honorbound") || IsItem(w, "tf_weapon_slap"))
        w->m_iSfmCount = 0;
    CTFWeaponBase *shield = MeleeShield(p);
    if (shield)
        shield->m_iSfmCount = NormalSwing;
    return true;
}

bool MeleeSwing(CTFPlayer *p, CTFWeaponBase *w)
{
    if (IsModernMelee(w) && IsItem(w, "tf_weapon_slap"))
        w->m_iSfmMode = 1;
    // A shield still supports the stock bottle.
    CTFWeaponBase *shield = MeleeShield(p);
    if (!shield)
        return false;
    if (MeleeCharging(shield))
        FinishCharge(p, shield);
    const int mode = shield->m_iSfmMode;
    const bool live = gpGlobals->curtime < shield->m_flSfmEnd;
    shield->m_iSfmCount = live && mode == PostCrit ? CritSwing : live && mode == PostMini ? MiniSwing : NormalSwing;
    shield->m_iSfmMode = ShieldRecharging;
    return shield->m_iSfmCount == CritSwing;
}

float MeleeDelay(CTFWeaponBase *w, float delay)
{
    return IsModernMelee(w) ? delay * Attr(w, "mult_postfiredelay", 1) : delay;
}

float MeleeRandomCrit(CTFWeaponBase *w, float chance)
{
    return IsModernMelee(w) ? chance * Attr(w, "mult_crit_chance", 1) : chance;
}

bool MeleeSecondSlap(CTFWeaponBase *w)
{
    if (!IsModernMelee(w) || w->m_iSfmMode != 1 || !IsItem(w, "tf_weapon_slap"))
        return false;
    w->m_iSfmMode = 0;
    return true;
}

float MeleeRange(CTFPlayer *p, CTFWeaponBase *w, float &bounds)
{
    const bool modern = IsModernMelee(w);
    float range = modern && Attr(w, "is_a_sword") ? 72.0f : 48.0f;
    CTFWeaponBase *shield = MeleeShield(p);
    if (shield && (MeleeCharging(shield) || shield->m_iSfmCount != NormalSwing))
        range = 128.0f;
    if (modern)
    {
        const float scale = MAX(p->GetModelScale(), 1.0f);
        bounds *= scale * Attr(w, "melee_bounds_multiplier", 1);
        range *= scale * Attr(w, "melee_range_multiplier", 1);
    }
    return range;
}

float MeleeBaseDamage(CTFPlayer *p, CTFWeaponBase *w, CBaseEntity *target, float damage)
{
    if (!p || !IsModernMelee(w))
        return damage;
    // These use the bottle and fire axe scripts respectively in SFM.
    if (IsItem(w, "tf_weapon_stickbomb"))
        damage = 55;
    else if (IsItem(w, "tf_weapon_slap"))
        damage = 35;
    damage *= Attr(w, "mult_dmg", 1);
    if (target && target->IsBaseObject())
        damage *= Attr(w, "mult_dmg_vs_buildings", 1);
    const float ratio = float(p->GetHealth()) / MAX(p->GetMaxHealth(), 1);
    damage *= Attr(w, ratio < 0.5f ? "mult_dmg_bonus_while_half_dead" : "mult_dmg_penalty_while_half_alive", 1);
    if (IsItem(w, "tf_weapon_shovel") && Attr(w, "set_weapon_mode") == 1)
        damage *= RemapValClamped(ratio, 0, 1, 1.65f, 0.5f);
    if (Attr(w, "honorbound"))
    {
        CTFPlayer *other = ToTFPlayer(target);
        if (other && other->GetActiveTFWeapon() && Attr(other->GetActiveTFWeapon(), "honorbound"))
            damage = MAX(damage, other->GetHealth() * 3.0f);
    }
    return damage;
}

void MeleeImpact(CTFPlayer *p, CTFWeaponBase *w, CBaseEntity *target, bool critical)
{
    CTFWeaponBase *shield = MeleeShield(p);
    if (shield)
        shield->m_iSfmCount = NormalSwing;
    if (!IsModernMelee(w) || !target || target->GetTeamNumber() == p->GetTeamNumber()) return;
#ifdef GAME_DLL
    if (critical && w->m_iSfmHandRole >= 0 &&
        (IsItem(w, "tf_weapon_bottle") || IsItem(w, "tf_weapon_breakable_sign")))
        w->m_nBody = 1;
#endif
    if (IsItem(w, "tf_weapon_stickbomb") && !w->m_iSfmMode)
    {
        w->m_iSfmMode = 1;
#ifdef GAME_DLL
        MeleeDetonate(p, w, critical);
#endif
    }
}

static bool EscapePlan(CTFWeaponBase *w)
{
    return IsModernMelee(w) && IsItem(w, "tf_weapon_shovel") && Attr(w, "set_weapon_mode") == 2;
}

float MeleeSpeed(CTFPlayer *p, float speed)
{
    if (!p || speed <= 0)
        return speed;
    if (p->IsPlayerClass(TF_CLASS_DEMOMAN))
    {
        CTFWeaponBase *shield = MeleeShield(p);
        if (MeleeCharging(shield))
            return 750.0f;
        const int heads = HeadCount(p);
        speed *= 1 + 0.08f * MIN(heads, 4);
        CTFWeaponBase *boots = shield ? SlotWeapon(p, Primary) : NULL;
        if (boots)
            speed *= Attr(boots, "mult_player_movespeed_shieldrequired", 1);
    }
    if (EscapePlan(p->GetActiveTFWeapon()))
    {
        const float ratio = float(p->GetHealth()) / MAX(p->GetMaxHealth(), 1);
        speed *= ratio > 0.8f ? 1.0f : ratio > 0.6f ? 1.1f : ratio > 0.4f ? 1.2f : ratio > 0.2f ? 1.4f : 1.6f;
    }
#ifdef GAME_DLL
    speed = MeleeBoostSpeed(p, speed);
#endif
    return speed;
}

int MeleeHealth(CTFPlayer *p, int health)
{
    if (!p)
        return health;
    if (p->IsPlayerClass(TF_CLASS_DEMOMAN))
    {
        const int heads = HeadCount(p);
        health += 15 * MIN(heads, 4);
    }
    else if (p->IsPlayerClass(TF_CLASS_HEAVYWEAPONS))
    {
        CTFWeaponBase *gloves = SlotWeapon(p, Melee);
        if (IsModernMelee(gloves) && Attr(gloves, "mod_maxhealth_drain_rate") > 0)
            health -= MIN(gloves->m_iSfmCount.Get(), MAX(0, health - 100));
    }
    return health;
}

void MeleeTick(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || !p->IsAlive() || !w || w->m_iSfmDefinition < 0)
        return;
    if (w->m_iSfmSlot == Secondary && p->IsPlayerClass(TF_CLASS_DEMOMAN) && IsItem(w, "tf_wearable_demoshield"))
    {
        ShieldTick(p, w);
        return;
    }
    if (!IsModernMelee(w))
        return;

    const bool active = p->GetActiveWeapon() == w;
    if (active && EscapePlan(w) && gpGlobals->curtime >= w->m_flSfmNext)
    {
        w->m_flSfmNext = gpGlobals->curtime + 0.25f;
        p->TeamFortress_SetSpeed();
    }
#ifdef GAME_DLL
    MeleeServerTick(p, w, active);
#endif
}

bool MeleeFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || !IsModernMelee(w))
        return false;
    if ((p->m_nButtons & IN_ATTACK2) && IsItem(w, "tf_weapon_bonesaw") && Attr(w, "special_taunt"))
    {
        p->m_nButtons &= ~IN_ATTACK2;
        if ((p->m_afButtonPressed & IN_ATTACK2) && Ready(p, w))
        {
#ifdef GAME_DLL
            p->Taunt();
#endif
            return true;
        }
    }
    // Keep the stock smack timer and both Heavy punch animations.
    return false;
}
}
