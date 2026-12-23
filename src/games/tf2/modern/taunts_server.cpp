#include "cbase.h"
#include "weapon_runtime.h"
#include "taunts.h"

#ifdef GAME_DLL
#include "covert.h"
#include "flames.h"
#include "support.h"
#include "throwables.h"
#include "igamesystem.h"
#include "recipientfilter.h"
#include "soundemittersystem/isoundemittersystembase.h"
#include "tf_fx.h"
#include "tf_weaponbase_gun.h"
#include "usercmd.h"

extern ISoundEmitterSystemBase *soundemitterbase;

namespace SfmTf
{
namespace
{
enum class Step
{
    None, Hadouken, GasBlast, Armageddon, Flare, HighNoon, Trickshot, GrandSlam, Inhale,
    SlashA, SlashB, Stab, ArrowImpale, ArrowKill, UberImpale, UberKill,
    ArmImpale, ArmBlend, ArmKill, Guitar, Barbarian, WormsCue, Grenade
};

bool HighNoonItem(int definition)
{
    // Fists, upgraded stock Fists, Saxxy, Apoco-Fists and Holiday Punch.
    return definition == 5 || definition == 195 || definition == 423 || definition == 587 || definition == 656;
}

struct Attack
{
    int playerClass;
    const char *response;
    Step first;
    float delay;
    int custom;
    const char *killName;
};

// CTFPlayer::Taunt / DoTauntAttack and the two item-defined attacks. Keep
// SDK custom damage numbers local since legacy tf_shareddefs ends at High Noon.
// The Scorch Shot projectile supplies its own damage type and kill attribution.
const Attack attacks[] = {
    { TF_CLASS_PYRO, "scenes/player/pyro/low/taunt02.vcd", Step::Hadouken, 2.1f,
      TF_DMG_CUSTOM_TAUNTATK_HADOUKEN, "tf_weapon_taunt_pyro" },
    { TF_CLASS_PYRO, "scenes/player/pyro/low/taunt_bubbles.vcd", Step::Armageddon, 3.f, 52, "armageddon" },
    { TF_CLASS_PYRO, "scenes/player/pyro/low/taunt_scorch_shot.vcd", Step::Flare, 1.9f, 0, nullptr },
    { TF_CLASS_PYRO, "scenes/player/pyro/low/taunt_gasblast.vcd", Step::GasBlast, 4.7f, 82, "gas_blast" },
    { TF_CLASS_HEAVYWEAPONS, "scenes/player/heavy/low/taunt03_v1.vcd", Step::HighNoon, 1.8f,
      TF_DMG_CUSTOM_TAUNTATK_HIGH_NOON, "tf_weapon_taunt_heavy" },
    { TF_CLASS_SCOUT, "scenes/player/scout/low/taunt05_v1.vcd", Step::GrandSlam, 4.03f, 10, "tf_weapon_taunt_scout" },
    { TF_CLASS_SPY, "scenes/player/spy/low/taunt03", Step::SlashA, 1.8f, 13, "tf_weapon_taunt_spy" },
    { TF_CLASS_SNIPER, "scenes/player/sniper/low/taunt04.vcd", Step::ArrowImpale, 0.85f, 15, "tf_weapon_taunt_sniper" },
    { TF_CLASS_MEDIC, "scenes/player/medic/low/taunt06.vcd", Step::Inhale, 0.8f, 0, nullptr },
    { TF_CLASS_MEDIC, "scenes/player/medic/low/taunt08.vcd", Step::UberImpale, 2.2f, 29, "tf_weapon_taunt_medic" },
    { TF_CLASS_SOLDIER, "scenes/player/soldier/low/taunt05.vcd", Step::Grenade, 3.5f,
      GrenadeTauntDamage, "tf_weapon_taunt_soldier" },
    { TF_CLASS_DEMOMAN, "scenes/player/demoman/low/taunt09.vcd", Step::Barbarian, 2.55f, 24, "tf_weapon_taunt_demoman" },
    { TF_CLASS_ENGINEER, "scenes/player/engineer/low/taunt07.vcd", Step::Guitar, 3.695f, 33, "tf_weapon_taunt_guitar_kill" },
    { TF_CLASS_ENGINEER, "scenes/player/engineer/low/taunt09.vcd", Step::ArmImpale, 3.2f, 38, "robot_arm_blender_kill" },
    { TF_CLASS_ENGINEER, "scenes/workshop/player/engineer/low/taunt_texan_trickshot.vcd", Step::Trickshot, 3.46f,
      86, "tf_weapon_taunt_trickshot" }
};

struct Sequence
{
    CHandle<CTFWeaponBase> weapon;
    int definition = -1;
    EHANDLE scene;
    bool hasScene = false;
    Step step = Step::None;
    float due = 0.f;
    float inhaleEnd = 0.f;
    int custom = 0;
    int blends = 0;

    void Schedule(Step next, float delay)
    {
        step = next;
        due = gpGlobals->curtime + delay;
    }

    // Each follow-up is a fresh trace, even if the previous stage missed.
    // Advance before TakeDamage, which can itself interrupt a taunt.
    void Advance()
    {
        switch (step)
        {
        case Step::SlashA:      Schedule(Step::SlashB, 0.47f); break;
        case Step::SlashB:      Schedule(Step::Stab, 1.73f); break;
        case Step::ArrowImpale: Schedule(Step::ArrowKill, 1.30f); break;
        case Step::UberImpale:  Schedule(Step::UberKill, 0.75f); break;
        case Step::ArmImpale:   Schedule(Step::ArmBlend, 0.05f); break;
        case Step::ArmBlend:    Schedule(++blends == 13 ? Step::ArmKill : Step::ArmBlend, 0.05f); break;
        case Step::WormsCue:    Schedule(Step::Grenade, 2.1f); break;
        case Step::Inhale:
            if (gpGlobals->curtime < inhaleEnd) Schedule(Step::Inhale, 0.1f);
            else step = Step::None;
            break;
        default:                step = Step::None; break;
        }
    }
};

// The victim's stun has its own lifetime. It must survive interruption of the
// attacker, but never follow a respawn or another occupant of the same slot.
struct PlayerState
{
    CHandle<CTFPlayer> player;
    float spawn = 0.f;
    bool spawnCounter = false;
    int team = 0;
    int playerClass = 0;
    Sequence attack;
    float stunnedUntil = 0.f;
};

PlayerState players[MAX_PLAYERS + 1];
constexpr char wormsSound[] = "Taunt.WormsHHG";
constexpr char slamSound[] = "TFPlayer.StunImpactRange";

class TauntSystem : public CAutoGameSystem
{
public:
    TauntSystem() : CAutoGameSystem("SfmTfWeaponTaunts") {}
    void LevelInitPreEntity() override
    {
        if (!soundemitterbase) return;
        const char *const sounds[] = { wormsSound, slamSound };
        for (const char *name : sounds)
            if (soundemitterbase->IsValidIndex(soundemitterbase->GetSoundIndex(name)))
                CBaseEntity::PrecacheScriptSound(name);
    }

    void LevelShutdownPostEntity() override
    {
        for (auto &state : players) state = PlayerState();
    }
} tauntSystem;

PlayerState *StateFor(CTFPlayer *p)
{
    if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS) return nullptr;
    PlayerState &state = players[p->entindex()];
    const int playerClass = p->GetPlayerClass()->GetClassIndex();
    if (!p->IsAlive() || state.player.Get() != p || state.spawn != p->GetSpawnTime() ||
        state.spawnCounter != p->m_iSpawnCounter || state.team != p->GetTeamNumber() ||
        state.playerClass != playerClass)
    {
        // The legacy client also times movement stuns locally. End a live
        // impale on death or instant respawn, leaving unrelated slows alone.
        if (state.player.Get() == p && state.stunnedUntil > gpGlobals->curtime &&
            p->m_Shared.GetAmountMovementStunned() == 1.f)
            p->m_Shared.StunPlayerMovement(0.f, 1.f);
        state = PlayerState();
        if (!p->IsAlive()) return nullptr;
        state.player = p;
        state.spawn = p->GetSpawnTime();
        state.spawnCounter = p->m_iSpawnCounter;
        state.team = p->GetTeamNumber();
        state.playerClass = playerClass;
    }
    return &state;
}

void Impale(CTFPlayer *victim, float duration)
{
    PlayerState *state = StateFor(victim);
    if (!state || Throwables::Phased(victim) || CovertMegaHeal(victim)) return;
    state->attack.step = Step::None;
    state->stunnedUntil = MAX(state->stunnedUntil, gpGlobals->curtime + duration);
    // Legacy movement stun takes the fraction of movement left. Control stun
    // is enforced separately when the server consumes the victim's command.
    victim->m_Shared.StunPlayerMovement(state->stunnedUntil - gpGlobals->curtime, 0.f);
}

CTFPlayer *Enemy(CTFPlayer *p, CBaseEntity *entity)
{
    CTFPlayer *target = ToTFPlayer(entity);
    return target && target->IsAlive() && target->GetTeamNumber() > LAST_SHARED_TEAM &&
           target->GetTeamNumber() != p->GetTeamNumber() ? target : nullptr;
}

Vector LaunchDirection(CTFPlayer *p)
{
    Vector up;
    AngleVectors(QAngle(-45.f, p->EyeAngles()[YAW], 0.f), &up);
    return up;
}

void TraceAttack(CTFPlayer *p, CTFWeaponBase *weapon, Step step, int custom)
{
    const bool shot = step == Step::HighNoon || step == Step::Trickshot;
    Vector forward;
    AngleVectors(p->EyeAngles(), &forward);
    const Vector start = p->EyePosition();
    trace_t tr;
    UTIL_TraceLine(start, start + forward * (shot ? 500.f : 128.f),
                   shot ? (MASK_SOLID | CONTENTS_HITBOX) : (MASK_SOLID & ~CONTENTS_HITBOX),
                   p, COLLISION_GROUP_PLAYER, &tr);
    CTFPlayer *target = tr.fraction < 1.f ? Enemy(p, tr.m_pEnt) : nullptr;
    if (!target) return;

    const Vector origin = p->WorldSpaceCenter();
    const Vector hit = target->WorldSpaceCenter();
    const int pinned = DMG_BULLET | DMG_PREVENT_PHYSICS_FORCE;
    if (shot)
    {
        target->TakeDamage(CTakeDamageInfo(p, p, weapon, LaunchDirection(p) * 25000.f, origin,
                                          500.f, DMG_BULLET, custom));
        return;
    }
    if (step == Step::ArrowImpale || step == Step::ArmImpale || step == Step::UberImpale)
    {
        Impale(target, step == Step::UberImpale ? 1.5f : 3.f);
        if (step == Step::ArrowImpale) return;
    }
    if (step == Step::ArmImpale || step == Step::ArmBlend || step == Step::UberImpale)
    {
        const Vector pos = step == Step::UberImpale ? origin : hit;
        target->TakeDamage(CTakeDamageInfo(p, p, weapon, forward, pos, 1.f, pinned, custom));
        return;
    }
    if (step == Step::ArmKill)
    {
        target->TakeDamage(CTakeDamageInfo(p, p, weapon, forward * 12000.f, hit, 500.f, DMG_BLAST, custom));
        return;
    }

    Vector pull = origin - hit;
    VectorNormalize(pull);
    const bool club = step == Step::Guitar || step == Step::Barbarian;
    const Vector pos = step == Step::ArrowKill ? hit : origin;
    target->TakeDamage(CTakeDamageInfo(p, p, weapon, pull * (step == Step::Guitar ? 12.f : 12000.f),
                                      pos, 500.f, club ? DMG_CLUB : pinned, custom));
    if (step == Step::UberKill)
    {
        // ApplyOnHitAttributes already supplies the ordinary charge per hit.
        auto *gun = dynamic_cast<CWeaponMedigun *>(p->Weapon_OwnsThisID(TF_WEAPON_MEDIGUN));
        if (gun) gun->AddCharge(0.5f);
    }
}

bool ClearBrushPath(CTFPlayer *p, CTFPlayer *target, int group)
{
    trace_t tr;
    UTIL_TraceLine(p->WorldSpaceCenter(), target->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, p, group, &tr);
    return tr.fraction == 1.f || tr.m_pEnt == target;
}

void BoxAttack(CTFPlayer *p, CTFWeaponBase *weapon, Step step, int custom)
{
    Vector forward;
    AngleVectors(QAngle(0.f, p->EyeAngles()[YAW], 0.f), &forward);
    const Vector origin = p->WorldSpaceCenter();
    const Vector center = origin + forward * 64.f;
    const Vector size(24.f, 24.f, 24.f);
    const Vector up = LaunchDirection(p);
    CBaseEntity *targets[256];
    const int count = UTIL_EntitiesInBox(targets, ARRAYSIZE(targets), center - size, center + size,
                                        FL_CLIENT | FL_OBJECT);
    for (int i = 0; i < count; ++i)
    {
        CBaseEntity *entity = targets[i];
        if (entity == p) continue;
        Vector delta = entity->WorldSpaceCenter() - origin;
        if (step == Step::GrandSlam)
        {
            CTFPlayer *target = Enemy(p, entity);
            VectorNormalize(delta);
            if (!target || DotProduct(forward, delta) < 0.8f || !ClearBrushPath(p, target, COLLISION_GROUP_PLAYER))
                continue;
            target->SetAbsVelocity(vec3_origin);
            Support::Play(target, slamSound);
            target->m_Local.m_vecPunchAngle.SetX(RandomInt(10, 15));
            target->TakeDamage(CTakeDamageInfo(p, p, weapon, up * 130000.f, origin, 500.f, DMG_BULLET, custom));
            continue;
        }

        // Pyro and Spy can also hit buildings. Let the usual game rules
        // resolve friendly damage, as for the stock Hadouken.
        if (!p->FVisible(entity, MASK_SOLID)) continue;
        const Vector pos = origin + delta * 0.75f;
        if (step == Step::SlashA || step == Step::SlashB)
            entity->TakeDamage(CTakeDamageInfo(p, p, weapon, up * 100.f, pos, 25.f,
                                              DMG_SLASH | DMG_PREVENT_PHYSICS_FORCE, custom));
        else if (step == Step::Stab)
            entity->TakeDamage(CTakeDamageInfo(p, p, weapon, up * 20000.f, pos, 500.f, DMG_SLASH, custom));
        else
            entity->TakeDamage(CTakeDamageInfo(p, p, weapon, up * 25000.f, pos, 500.f, DMG_BURN | DMG_IGNITE, custom));
    }
}

constexpr float blastRadius = 100.f;

bool InBlast(CBaseEntity *entity, const Vector &origin)
{
    // The legacy sphere query returns a box of candidates.
    Vector point;
    entity->CollisionProp()->CalcNearestPoint(origin, &point);
    return (origin - point).LengthSqr() <= blastRadius * blastRadius;
}

void Explosion(CTFPlayer *p, const Vector &origin)
{
    CPVSFilter filter(origin);
    TE_TFExplosion(filter, 0.f, origin, Vector(0, 0, 1), TF_WEAPON_GRENADELAUNCHER, p->entindex());
}

void Armageddon(CTFPlayer *p, CTFWeaponBase *weapon, int custom)
{
    Vector origin = p->GetAbsOrigin();
    Explosion(p, origin);
    CHandle<CTFPlayer> candidates[11];
    int count = 0;
    for (CEntitySphereQuery sphere(origin, blastRadius); sphere.GetCurrentEntity() && count < ARRAYSIZE(candidates);
         sphere.NextEntity())
    {
        CTFPlayer *target = Enemy(p, sphere.GetCurrentEntity());
        if (!target || target->m_Shared.InCond(TF_COND_INVULNERABLE) || !InBlast(target, origin) ||
            !ClearBrushPath(p, target, COLLISION_GROUP_PROJECTILE)) continue;
        candidates[count++] = target;
    }
    float damage = 400.f;
    while (count)
    {
        const int i = RandomInt(0, count - 1);
        CTFPlayer *target = candidates[i].Get();
        candidates[i] = candidates[--count];
        if (!target) continue;
        target->TakeDamage(CTakeDamageInfo(p, p, weapon, vec3_origin, origin, damage, DMG_PLASMA, custom, &origin));
        damage *= 0.5f;
    }
    UTIL_ScreenShake(origin, 15.f, 150.f, 0.75f, 500.f, SHAKE_START);
}

// Unlike the legacy radius helper, the SDK allows an explosion to reach
// several players in a line. Solid world geometry and buildings still block it.
class GrenadeFilter : public CTraceFilterSimple
{
public:
    explicit GrenadeFilter(CTFPlayer *p) : CTraceFilterSimple(p, COLLISION_GROUP_PROJECTILE) {}
    bool ShouldHitEntity(IHandleEntity *handle, int mask) override
    {
        CBaseEntity *entity = EntityFromEntityHandle(handle);
        if (!entity || entity->IsPlayer()) return false;
        const int group = entity->GetCollisionGroup();
        return group != COLLISION_GROUP_PROJECTILE && group != TF_COLLISIONGROUP_GRENADES &&
               group != TFCOLLISION_GROUP_ROCKETS && CTraceFilterSimple::ShouldHitEntity(handle, mask);
    }
};

bool WearingWormsGear(CBaseEntity *p)
{
    // Use the actual attached ornament, including SFM's model path prefix.
    // A pending change in the inventory may belong to the next life.
    for (CBaseEntity *child = p->FirstMoveChild(); child; child = child->NextMovePeer())
        if (child->GetOwnerEntity() == p && !child->IsMarkedForDeletion() && child->GetModelName() != NULL_STRING &&
            Q_stristr(STRING(child->GetModelName()), "/player/items/soldier/worms_gear.mdl"))
            return true;
    return false;
}

void Grenade(CTFPlayer *p, CTFWeaponBase *weapon)
{
    const int hand = p->LookupBone("bip_hand_r");
    if (hand < 0) return;
    Vector origin;
    QAngle rotation;
    p->GetBonePosition(hand, origin, rotation);
    Explosion(p, origin);
    const float base = 200.f;
    // CTFRadiusDamageInfo::CalculateFalloff uses damage / radius when
    // neither DMG_RADIUS_MAX nor DMG_HALF_FALLOFF was set on the grenade.
    const float falloff = base / blastRadius;
    CTakeDamageInfo info(p, p, weapon, vec3_origin, origin, base, DMG_BLAST | DMG_USEDISTANCEMOD,
                         GrenadeTauntDamage, &origin);
    info.SetRadius(blastRadius);
    for (CEntitySphereQuery sphere(origin, blastRadius); sphere.GetCurrentEntity(); sphere.NextEntity())
    {
        CBaseEntity *entity = sphere.GetCurrentEntity();
        if (entity->m_takedamage == DAMAGE_NO || entity->IsMarkedForDeletion() || !InBlast(entity, origin)) continue;
        const Vector spot = entity->BodyTarget(origin, false);
        GrenadeFilter filter(p);
        trace_t tr;
        const int mask = MASK_SHOT & ~CONTENTS_HITBOX;
        UTIL_TraceLine(origin, spot, mask, &filter, &tr);
        if (tr.startsolid && tr.m_pEnt)
        {
            filter.SetPassEntity(tr.m_pEnt);
            UTIL_TraceLine(origin, spot, mask, &filter, &tr);
        }
        if (tr.fraction != 1.f && tr.m_pEnt != entity) continue;
        const float distance = entity->IsPlayer() ?
            MIN(origin.DistTo(entity->WorldSpaceCenter()), origin.DistTo(entity->GetAbsOrigin())) :
            origin.DistTo(tr.endpos);
        if (tr.startsolid)
        {
            tr.endpos = origin;
            tr.fraction = 0.f;
        }
        CTakeDamageInfo hit = info;
        hit.SetDamage(RemapValClamped(distance, 0.f, blastRadius, base, base * falloff));
        Vector dir = spot - origin;
        VectorNormalize(dir);
        CalculateExplosiveDamageForce(&hit, dir, origin);
        if (tr.fraction != 1.f && tr.m_pEnt == entity)
        {
            ClearMultiDamage();
            entity->DispatchTraceAttack(hit, dir, &tr);
            ApplyMultiDamage();
        }
        else
            entity->TakeDamage(hit);
        entity->TraceAttackToTriggers(hit, origin, tr.endpos, dir);
    }
}
} // namespace

const char *WeaponTauntScene(CTFPlayer *p)
{
    CTFWeaponBase *weapon = p ? p->GetActiveTFWeapon() : nullptr;
    if (!weapon || weapon->m_iSfmDefinition < 0) return nullptr;

    // Retail scripts/talker/tf.txt uses both playerweapon and schema names.
    // Match the equipped definition for named exceptions that share a class.
    const int id = weapon->m_iSfmDefinition;
    Step first = Step::None;
    switch (p->GetPlayerClass()->GetClassIndex())
    {
    case TF_CLASS_SCOUT:
        if (IsItem(weapon, "tf_weapon_bat_wood") || id == 450) first = Step::GrandSlam;
        break;
    case TF_CLASS_SOLDIER:
        if (id == 128 || id == 775) first = Step::Grenade;
        break;
    case TF_CLASS_PYRO:
        if (id == 741) first = Step::Armageddon;
        else if (IsItem(weapon, "tf_weapon_rocketpack") && weapon->m_iSfmMode == Support::Standby)
            first = Step::GasBlast;
        else if (weapon->GetWeaponID() == TF_WEAPON_FLAREGUN && FlareType(weapon) == ScorchShot)
            first = Step::Flare;
        else if (IsItem(weapon, "tf_weapon_shotgun") || IsItem(weapon, "tf_weapon_shotgun_pyro") ||
                 IsItem(weapon, "tf_weapon_flaregun") || id == 595 || id == 1180 || id == 1181)
            first = Step::Hadouken;
        break;
    case TF_CLASS_DEMOMAN:
        // The Sword rule specifically excludes the Scotsman's Skullcutter.
        if ((IsItem(weapon, "tf_weapon_sword") && id != 172) || IsItem(weapon, "tf_weapon_katana"))
            first = Step::Barbarian;
        break;
    case TF_CLASS_ENGINEER:
        if (IsItem(weapon, "tf_weapon_robot_arm")) first = Step::ArmImpale;
        else if (IsItem(weapon, "tf_weapon_sentry_revenge")) first = Step::Guitar;
        break;
    case TF_CLASS_MEDIC:
        if (id == 37 || id == 1003) first = Step::UberImpale;
        else if (id == 35) first = Step::Inhale;
        break;
    case TF_CLASS_SNIPER:
        if (IsItem(weapon, "tf_weapon_compound_bow")) first = Step::ArrowImpale;
        break;
    case TF_CLASS_HEAVYWEAPONS:
        if (HighNoonItem(id)) first = Step::HighNoon;
        else if (weapon->m_iSfmSlot == Melee) return "scenes/player/heavy/low/taunt05.vcd";
        break;
    case TF_CLASS_SPY:
        // The Sharp Dresser's taunt02 is absent from both shipped caches.
        if (id == 638 || id == 649) return "scenes/player/spy/low/taunt01_v1.vcd";
        break;
    }
    for (const Attack &entry : attacks)
        if (entry.first == first) return entry.response;
    return nullptr;
}

bool StartWeaponTaunt(CTFPlayer *p, const char *response, CBaseEntity *scene)
{
    PlayerState *state = StateFor(p);
    if (!state) return false;
    Sequence &attack = state->attack;
    attack = Sequence();
    if (!response || !*response || !p->IsTaunting()) return false;
    CTFWeaponBase *weapon = p->GetActiveTFWeapon();
    if (!weapon || weapon->GetWeaponID() == TF_WEAPON_LUNCHBOX) return false;

    for (const Attack &entry : attacks)
    {
        if (entry.playerClass != state->playerClass) continue;
        // Both taunt03_v1 and taunt03_v2 use the same fencing sequence.
        if (entry.first == Step::SlashA ? Q_strnicmp(response, entry.response, Q_strlen(entry.response)) :
                                         Q_stricmp(response, entry.response)) continue;
        // Avoid a damaging legacy fallback when the intended scene is missing.
        if (entry.first == Step::HighNoon && weapon->m_iSfmDefinition >= 0 &&
            !HighNoonItem(weapon->m_iSfmDefinition)) return true;
        if (entry.first == Step::SlashA && (weapon->m_iSfmDefinition == 638 || weapon->m_iSfmDefinition == 649))
            return true;
        if (entry.first == Step::Flare &&
            (weapon->GetWeaponID() != TF_WEAPON_FLAREGUN || FlareType(weapon) != ScorchShot)) return false;
        if (entry.first == Step::GasBlast && !IsItem(weapon, "tf_weapon_rocketpack")) return false;

        attack.weapon = weapon;
        attack.definition = weapon->m_iSfmDefinition;
        attack.scene = scene;
        attack.hasScene = scene != nullptr;
        attack.custom = entry.custom;
        if (entry.first == Step::Inhale) attack.inhaleEnd = gpGlobals->curtime + 1.8f;
        if (entry.first == Step::Grenade && WearingWormsGear(p))
            attack.Schedule(Step::WormsCue, 1.4f);
        else
            attack.Schedule(entry.first, entry.first == Step::GasBlast ?
                            Attr(weapon, "taunt_attack_time", entry.delay) : entry.delay);
        return true;
    }
    return false;
}

void WeaponTauntThink(CTFPlayer *p, CBaseEntity *scene, float tauntEnd)
{
    PlayerState *state = StateFor(p);
    if (!state || state->attack.step == Step::None) return;
    Sequence &attack = state->attack;
    CTFWeaponBase *weapon = attack.weapon.Get();
    const float now = gpGlobals->curtime;
    // A fallback may have no scene entity. An entity that existed at start
    // must still exist and belong to this exact taunt when a stage fires.
    if (!p->IsTaunting() || tauntEnd <= 0.f || now > tauntEnd || !p->GetGroundEntity() ||
        p->GetWaterLevel() > WL_Waist || now < state->stunnedUntil ||
        !weapon || weapon->IsMarkedForDeletion() || p->GetActiveTFWeapon() != weapon ||
        weapon->m_iSfmDefinition != attack.definition || attack.scene.Get() != scene ||
        (attack.hasScene && (!scene || scene->IsMarkedForDeletion())))
    {
        attack.step = Step::None;
        return;
    }
    if (now <= attack.due) return;

    const Step step = attack.step;
    const int custom = attack.custom;
    attack.Advance();
    switch (step)
    {
    case Step::Inhale:
        p->TakeHealth(1, DMG_GENERIC);
        break;
    case Step::Hadouken:
    case Step::GasBlast:
    case Step::GrandSlam:
    case Step::SlashA:
    case Step::SlashB:
    case Step::Stab:
        BoxAttack(p, weapon, step, custom);
        break;
    case Step::Flare:
        if (auto *gun = dynamic_cast<CTFWeaponBaseGun *>(weapon))
            gun->FireProjectile(p);
        break;
    case Step::Armageddon:
        Armageddon(p, weapon, custom);
        break;
    case Step::WormsCue:
        Support::Play(p, wormsSound);
        break;
    case Step::Grenade:
        Grenade(p, weapon);
        break;
    default:
        TraceAttack(p, weapon, step, custom);
        break;
    }
}

void ApplyTauntStun(CBasePlayer *player, CUserCmd *cmd)
{
    CTFPlayer *p = ToTFPlayer(player);
    PlayerState *state = StateFor(p);
    if (!state || !cmd || gpGlobals->curtime >= state->stunnedUntil) return;

    // As in CTFGameMovement::StunMove, a Heavy can keep the minigun spun up.
    CTFWeaponBase *weapon = p->GetActiveTFWeapon();
    const bool spin = (cmd->buttons & (IN_ATTACK | IN_ATTACK2)) && p->IsPlayerClass(TF_CLASS_HEAVYWEAPONS) &&
                      weapon && weapon->GetWeaponID() == TF_WEAPON_MINIGUN;
    cmd->buttons = spin ? IN_ATTACK2 : 0;
    cmd->forwardmove = cmd->sidemove = cmd->upmove = 0.f;
    cmd->weaponselect = cmd->weaponsubtype = 0;
    cmd->impulse = 0;
}

const char *WeaponTauntKillName(int customDamage)
{
    for (const Attack &entry : attacks)
        if (entry.custom == customDamage) return entry.killName;
    return nullptr;
}

const char *WeaponTauntKillName(int customDamage, CBaseEntity *attacker)
{
    if (customDamage == GrenadeTauntDamage && attacker && WearingWormsGear(attacker))
        return "tf_weapon_taunt_soldier_lumbricus";
    return WeaponTauntKillName(customDamage);
}
} // namespace SfmTf
#endif
