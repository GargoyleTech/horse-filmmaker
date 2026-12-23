#include "cbase.h"
#include "weapon_runtime.h"
#ifdef GAME_DLL
#include "marksman.h"
#include "ordnance.h"
#include "support.h"
#include "throwables.h"
#include "tf_gamerules.h"
#include "tf_fx.h"
#include "tf_weapon_sniperrifle.h"
#include "ilagcompensationmanager.h"
#include "igamesystem.h"

namespace SfmTf
{
namespace
{
// The knockback lock and Sleeper coating belong to the victim, even on a
// stock bot. Never carry either effect across respawns or reused entity IDs.
struct VictimState
{
    CHandle<CTFPlayer> player;
    float spawnTime = 0;
    bool spawnCounter = false;
    int updated = -1;
    bool scattered = false;
    float jarateUntil = 0;
    float revealAt = 0;
};

VictimState victims[MAX_PLAYERS + 1];

// The weapon loop only visits modern equipment.
class MarksmanEffects : public CAutoGameSystemPerFrame
{
public:
    MarksmanEffects() : CAutoGameSystemPerFrame("SfmTfMarksmanEffects") {}

    void FrameUpdatePostEntityThink() override
    {
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            VictimState &state = victims[i];
            if (!state.scattered && state.jarateUntil <= 0)
                continue;
            CTFPlayer *p = state.player.Get();
            if (p && p->IsAlive())
                MarksmanPlayerTick(p);
            else
                state = VictimState{};
        }
    }

    void LevelShutdownPostEntity() override
    {
        for (VictimState &state : victims)
            state = VictimState{};
    }
} effects;

VictimState &StateFor(CTFPlayer *p)
{
    VictimState &state = victims[p->entindex()];
    if (state.player.Get() != p || state.spawnTime != p->GetSpawnTime() ||
        state.spawnCounter != p->m_iSpawnCounter)
    {
        state = VictimState{};
        state.player = p;
        state.spawnTime = p->GetSpawnTime();
        state.spawnCounter = p->m_iSpawnCounter;
    }
    return state;
}

bool AirborneFromBlast(CTFPlayer *p)
{
    CTFWeaponBase *pack = SlotWeapon(p, Secondary);
    if (IsItem(pack, "tf_weapon_rocketpack") && pack->m_iSfmMode == Support::Flying)
        return true;
    // This includes the practice launchers, which deal no blast damage.
    return OrdnanceBlastJumping(p);
}

const float jumpSpeed = 268.3281573f;

void PushPlayer(CTFPlayer *target, Vector impulse)
{
    SupportAirblast(target, impulse);
    if (target->GetFlags() & FL_ONGROUND)
        impulse.z = MAX(impulse.z, jumpSpeed);
    target->SetGroundEntity(nullptr);
    target->RemoveFlag(FL_ONGROUND);
    target->ApplyAbsVelocityImpulse(impulse);
}

void ScatterKnockback(CTFPlayer *target, CTFPlayer *attacker, CTFWeaponBase *w, float damage)
{
    VictimState &state = StateFor(target);
    if (state.scattered)
        return;
    Vector dir = target->WorldSpaceCenter() - attacker->WorldSpaceCenter();
    const float scale = Attr(w, "scattergun_knockback_mult", 1);
    if ((damage <= 30.0f || dir.LengthSqr() >= 400.0f * 400.0f) && scale <= 1)
        return;

    VectorNormalize(dir);
    const Vector size = target->WorldAlignSize();
    const float volume = MAX(1.0f, size.x * size.y * size.z);
    const float force = damage * (48.0f * 48.0f * 82.0f / volume) * 3.0f * scale;
    PushPlayer(target, dir * MIN(1000.0f, force) + Vector(0, 0, jumpSpeed));
    target->m_Shared.StunPlayerMovement(0.3f, 0.0f);
    state.scattered = true;
}

bool CloseBehind(CTFPlayer *victim, CTFPlayer *attacker)
{
    Vector toTarget = victim->GetAbsOrigin() - attacker->GetAbsOrigin();
    if (toTarget.LengthSqr() >= 512.0f * 512.0f)
        return false;
    Vector forward;
    AngleVectors(victim->EyeAngles(), &forward);
    toTarget.z = 0;
    VectorNormalize(toTarget);
    return DotProduct(toTarget, forward) > 0.259f;
}

void SetBoost(CTFPlayer *p, CTFWeaponBase *w, float amount)
{
    // The BFB uses the SDK's 99 cap and minimum of five points gained per hit.
    const float boost = clamp(amount, 0.0f, 99.0f);
    if (w->m_flSfmMeter != boost)
    {
        w->m_flSfmMeter = boost;
        p->TeamFortress_SetSpeed();
    }
}

void AddFocus(CTFPlayer *p, const char *attribute)
{
    if (!p || !p->IsAlive() || !p->IsPlayerClass(TF_CLASS_SNIPER))
        return;
    CTFWeaponBase *rifle = SlotWeapon(p, Primary);
    if (Attr(rifle, "set_buff_type") != 6)
        return;
    const float now = gpGlobals->curtime;
    const bool focused = RifleFocus(rifle);
    const float before = focused ? (rifle->m_flSfmEnd - now) * 10.0f : rifle->m_flSfmMeter.Get();
    rifle->m_flSfmMeter = MIN(100.0f, before + Attr(rifle, attribute));
    if (focused)
        rifle->m_flSfmEnd = now + rifle->m_flSfmMeter * 0.1f;
}
}

void MarksmanPlayerTick(CTFPlayer *p)
{
    VictimState &state = StateFor(p);
    if (state.updated == gpGlobals->tickcount)
        return;
    state.updated = gpGlobals->tickcount;
    if (p->GetWaterLevel() >= WL_Waist || p->m_Shared.InCond(TF_COND_INVULNERABLE))
        state.jarateUntil = 0;
    if (state.jarateUntil > gpGlobals->curtime)
    {
        state.jarateUntil -= gpGlobals->frametime * p->m_Shared.GetNumHealers();
        if (gpGlobals->curtime >= state.revealAt)
        {
            if (p->m_Shared.InCond(TF_COND_STEALTHED))
                p->m_Shared.OnSpyTouchedByEnemy();
            state.revealAt = gpGlobals->curtime + 0.25f;
        }
    }
    else
        state.jarateUntil = 0;
    if (p->GetFlags() & FL_ONGROUND)
        state.scattered = false;
}

void MarksmanPush(CTFPlayer *p, CTFWeaponBase *w)
{
    const Vector start = p->EyePosition();
    Vector forward;
    AngleVectors(p->EyeAngles(), &forward);
    const Vector hull(16, 16, 16);
    trace_t tr;
    lagcompensation->StartLagCompensation(p, LAG_COMPENSATE_BOUNDS);
    UTIL_TraceHull(start, start + forward * 50.0f, -hull, hull, MASK_SOLID, p, COLLISION_GROUP_NONE, &tr);
    CTFPlayer *target = ToTFPlayer(tr.m_pEnt);
    if (target && target->IsAlive() && p->GetTeamNumber() != target->GetTeamNumber() && p->FVisible(target, MASK_SOLID) &&
        (target->GetAbsOrigin() - p->GetAbsOrigin()).LengthSqr() <= 128.0f * 128.0f)
    {
        Vector direction = target->GetAbsOrigin() - p->GetAbsOrigin();
        VectorNormalize(direction);
        PushPlayer(target, direction * 400.0f);
        CTakeDamageInfo info(p, p, w, 1.0f, DMG_CLUB | DMG_NEVERGIB | DMG_PREVENT_PHYSICS_FORCE);
        CalculateMeleeDamageForce(&info, forward, tr.endpos, 80.0f);
        ClearMultiDamage();
        target->DispatchTraceAttack(info, forward, &tr);
        ApplyMultiDamage();
        Support::Play(p, "Weapon_Hands.PushImpact");
    }
    lagcompensation->FinishLagCompensation(p);
    p->SpeakWeaponFire();
}

// Keep the legacy temporary event so other clients and SFM receive the shot.
// Re-trace from the original muzzle, excluding only players already hit.
// A wall, prop, or building therefore always stops the round.
void MarksmanRifleShot(CTFPlayer *p, CTFWeaponBase *w, float damage, float range, bool charged)
{
    const Vector start = p->Weapon_ShootPosition();
    const QAngle angles = p->EyeAngles() + p->GetPunchAngle();
    Vector forward;
    AngleVectors(angles, &forward);
    const Vector end = start + forward * range;
    const bool pierce = charged && Attr(w, "sniper_penetrate_players_when_charged");
    const bool sleeper = Attr(w, "jarate_duration") > 0;
    const int bits = w->GetDamageType() | (w->IsCurrentAttackACrit() ? DMG_CRITICAL : 0);
    TE_FireBullets(p->entindex(), start, angles, w->GetWeaponID(), TF_WEAPON_PRIMARY_MODE,
                   CBaseEntity::GetPredictionRandomSeed() & 255, 0, w->IsCurrentAttackACrit());
    p->NoteWeaponFired();
    lagcompensation->StartLagCompensation(p, LAG_COMPENSATE_BOUNDS);
    ClearMultiDamage();

    CTraceFilterSimpleList filter(COLLISION_GROUP_NONE);
    filter.AddEntityToIgnore(p);
    trace_t tr;
    for (int i = 0; i <= gpGlobals->maxClients; ++i)
    {
        UTIL_TraceLine(start, end, MASK_SOLID | CONTENTS_HITBOX, &filter, &tr);
        if (tr.fraction >= 1.0f || !tr.m_pEnt)
            break;
        CTFPlayer *target = ToTFPlayer(tr.m_pEnt);
        if (target && p->GetTeamNumber() == target->GetTeamNumber())
        {
            if (sleeper && target->m_Shared.InCond(TF_COND_BURNING))
            {
                target->m_Shared.RemoveCond(TF_COND_BURNING);
                break;
            }
            filter.AddEntityToIgnore(target);
            continue;
        }

        CTakeDamageInfo info(p, p, w, damage, bits);
        CalculateBulletDamageForce(&info, w->GetPrimaryAmmoType(), forward, tr.endpos, 1.0f);
        tr.m_pEnt->DispatchTraceAttack(info, forward, &tr);
        if (!target || !pierce)
            break;
        filter.AddEntityToIgnore(target);
        ApplyMultiDamage();
    }
    ApplyMultiDamage();
    lagcompensation->FinishLagCompensation(p);

    if (Attr(w, "sniper_fires_tracer") || Attr(w, "sniper_fires_tracer_HIDDEN") || RifleFocus(w))
        UTIL_Tracer(start + forward * 16.0f, tr.endpos, p->entindex(), TRACER_DONT_USE_ATTACHMENT, 5000, true);
}

namespace
{
void ModifyRifleHit(CTFPlayer *victim, CTFPlayer *attacker, CTFSniperRifle *rifle,
                    CTakeDamageInfo &info, bool &mini)
{
    const bool head = (info.GetDamageType() & DMG_USE_HITLOCATIONS) && victim->LastHitGroup() == HITGROUP_HEAD;
    if (!head)
        info.ScaleDamage(Attr(rifle, "bodyshot_damage_modify", 1.0f));

    // Count only genuine headshot kills, including the scope warm-up rule.
    if (IsItem(rifle, "tf_weapon_sniperrifle_decap"))
        rifle->m_iSfmMode = (info.GetDamageCustom() == TF_DMG_CUSTOM_HEADSHOT);

    const float maxDuration = Attr(rifle, "jarate_duration");
    if (maxDuration <= 0 || !rifle->IsZoomed() || rifle->ChargedDamage() <= 0)
        return;

    const float seconds = RemapValClamped(rifle->ChargedDamage(), 50, 150, 2, maxDuration);
    if (victim->GetWaterLevel() < WL_Waist)
    {
        VictimState &state = StateFor(victim);
        state.jarateUntil = MAX(state.jarateUntil, gpGlobals->curtime + seconds);
        Throwables::SplashEffect(victim, Throwables::Kind::Jar);
    }
    if (head)
    {
        mini = true;
        CTFWeaponBase *jar = SlotWeapon(attacker, Secondary);
        if (IsItem(jar, "tf_weapon_jar") && jar->m_flSfmReady > gpGlobals->curtime)
        {
            jar->m_flSfmReady -= 1.0f;
            if (jar->m_flSfmReady <= gpGlobals->curtime)
                Throwables::Refill(jar);
        }
    }
}

void ScoutHit(CTFPlayer *attacker, float damage)
{
    CTFWeaponBase *primary = SlotWeapon(attacker, Primary);
    if (Attr(primary, "boost_on_damage"))
        SetBoost(attacker, primary, primary->m_flSfmMeter + MAX(damage, 5.0f));
    else if (Attr(primary, "hype_on_damage") && primary->m_flSfmEnd <= gpGlobals->curtime)
    {
        const float gain = RemapValClamped(damage, 1.0f, 200.0f, 1.0f, 50.0f);
        primary->m_flSfmMeter = MIN(100.0f, primary->m_flSfmMeter + gain);
    }
}
}

void MarksmanDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, WeaponDamage &info)
{
    if (info.GetDamage() <= 0 || victim->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;

    const int bits = info.GetDamageType();
    const bool enemy = attacker && attacker != victim && victim->GetTeamNumber() != attacker->GetTeamNumber();
    if (enemy)
    {
        const bool coated = StateFor(victim).jarateUntil > gpGlobals->curtime;
        bool mini = coated;
        if (coated && Attr(source, "crit_vs_wet_players"))
            info.AddDamageType(DMG_CRITICAL);
        if (source && source->m_iSfmDefinition >= 0)
        {
            if (source->GetWeaponID() == TF_WEAPON_SNIPERRIFLE && (bits & DMG_BULLET))
            {
                CTFSniperRifle *rifle = dynamic_cast<CTFSniperRifle *>(source);
                if (rifle)
                    ModifyRifleHit(victim, attacker, rifle, info, mini);
            }
            if (bits & DMG_BUCKSHOT)
            {
                if (Attr(source, "closerange_backattack_minicrits") && CloseBehind(victim, attacker))
                    mini = true;
                if (Attr(source, "mini_crit_airborne") && AirborneFromBlast(victim))
                    mini = true;
            }
        }
        // Crikey follows the owner for its entire duration, even after switching.
        if (attacker->IsPlayerClass(TF_CLASS_SNIPER))
        {
            CTFWeaponBase *smg = SlotWeapon(attacker, Secondary);
            if (IsItem(smg, "tf_weapon_charged_smg") && smg->m_flSfmEnd > gpGlobals->curtime)
                mini = true;
        }
        if (mini) info.miniCrit = true;
    }
}

void MarksmanDealt(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, int bits, float damage)
{
    const bool enemy = attacker && attacker != victim && !victim->InSameTeam(attacker);
    if (victim->IsPlayerClass(TF_CLASS_SCOUT))
    {
        CTFWeaponBase *primary = SlotWeapon(victim, Primary);
        const float penalty = Attr(primary, "lose_hype_on_take_damage");
        if (penalty > 0)
            SetBoost(victim, primary, primary->m_flSfmMeter - penalty * damage);
    }
    if (!enemy || !attacker->IsAlive())
        return;

    if (attacker->IsPlayerClass(TF_CLASS_SCOUT))
        ScoutHit(attacker, damage);
    if (IsItem(source, "tf_weapon_charged_smg") && source->m_flSfmEnd <= gpGlobals->curtime)
        source->m_flSfmMeter = MIN(100.0f, source->m_flSfmMeter + damage * Attr(source, "minicrit_boost_charge_rate"));
    if ((bits & DMG_BUCKSHOT) && Attr(source, "set_scattergun_has_knockback"))
        ScatterKnockback(victim, attacker, source, damage);
}

void MarksmanKill(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source)
{
    if (!attacker || attacker == victim || victim->GetTeamNumber() == attacker->GetTeamNumber())
        return;
    if (IsItem(source, "tf_weapon_sniperrifle_decap") && source->m_iSfmMode && attacker->IsAlive())
        ++source->m_iSfmCount;

    AddFocus(attacker, "rage_on_kill");
    if (TFGameRules())
        AddFocus(ToTFPlayer(TFGameRules()->GetAssister(victim, attacker, source)), "rage_on_assists");
}
}
#endif
