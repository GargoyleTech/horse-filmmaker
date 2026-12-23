#include "cbase.h"
#include "weapon_runtime.h"
#include "support.h"
#include "taunts.h"
#include "covert.h"

#ifdef GAME_DLL
#include "igamesystem.h"
#include "particle_parse.h"
#include "particles/particles.h"
#include "tf_weapon_sniperrifle.h"
#include "soundemittersystem/isoundemittersystembase.h"

extern ISoundEmitterSystemBase *soundemitterbase;

namespace SfmTf
{
namespace Support
{
static bool SoundAvailable(const char *name)
{
    return soundemitterbase && soundemitterbase->IsValidIndex(soundemitterbase->GetSoundIndex(name));
}

void Play(CTFPlayer *p, const char *sound)
{
    if (SoundAvailable(sound)) p->EmitSound(sound);
}

// Legacy TF lacks the three soldier conditions. Effects follow the recipient
// for the last 1.2 s of a pulse, even with a stock loadout or a dead provider.
struct Effects
{
    CHandle<CTFPlayer> player;
    float spawn = 0;
    int team = 0;
    float until[Concheror + 1] = {};
    float knifeLock = 0;
    float passengerTime = 0;
    Vector velocity = vec3_origin;
    float jumpScale = 1.0f;
    CHandle<CBaseEntity> splashSource;
    int splashTick = -1;

    bool Matches(CTFPlayer *p) const
    {
        return p && player.Get() == p && p->GetSpawnTime() == spawn && p->GetTeamNumber() == team;
    }
};

static Effects effects[MAX_PLAYERS + 1];

static Effects &ForPlayer(CTFPlayer *p)
{
    Effects &e = effects[p->entindex()];
    if (!e.Matches(p))
    {
        e = Effects();
        e.player = p;
        e.spawn = p->GetSpawnTime();
        e.team = p->GetTeamNumber();
    }
    return e;
}

static bool Buffed(CTFPlayer *p, Banner type)
{
    if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS) return false;
    const Effects &e = effects[p->entindex()];
    return e.until[type] > gpGlobals->curtime && e.Matches(p);
}

bool SpeedBoosted(CTFPlayer *p)
{
    return Buffed(p, Concheror);
}

bool KnifeBlocked(CTFPlayer *p)
{
    return ForPlayer(p).knifeLock > gpGlobals->curtime;
}

static void LaunchPassengers(CTFPlayer *p, const Vector &velocity)
{
    for (int i = 0; i < p->m_Shared.GetNumHealers(); ++i)
    {
        CTFPlayer *medic = ToTFPlayer(p->m_Shared.GetHealerByIndex(i));
        if (!medic || !medic->IsAlive() || !medic->IsPlayerClass(TF_CLASS_MEDIC)) continue;
        CTFWeaponBase *gun = medic->GetActiveTFWeapon();
        if (!gun || gun->GetWeaponID() != TF_WEAPON_MEDIGUN || Attr(gun, "set_weapon_mode") != 2.0f) continue;
        medic->SetGroundEntity(NULL);
        medic->SetAbsVelocity(velocity);
        medic->m_Shared.StunPlayerMovement(0.5f, 0.0f);
    }
}

// A recipient may have no modern weapons to tick. Expire speed independently
// and recompute it through the normal class/weapon speed path.
static class CSupportEffects : public CAutoGameSystemPerFrame
{
public:
    CSupportEffects() : CAutoGameSystemPerFrame("SfmTfSupport") {}

    void LevelShutdownPreEntity() override
    {
        for (Effects &e : effects) e = Effects();
    }

    void FrameUpdatePostEntityThink() override
    {
        for (int i = 1; i <= gpGlobals->maxClients && i <= MAX_PLAYERS; ++i)
        {
            Effects &e = effects[i];
            if (!e.until[Concheror] && !e.passengerTime) continue;
            CTFPlayer *p = e.player.Get();
            if (!e.Matches(p) || !p->IsAlive())
            {
                e = Effects();
                continue;
            }
            if (e.until[Concheror] && e.until[Concheror] <= gpGlobals->curtime)
            {
                e.until[Concheror] = 0;
                p->TeamFortress_SetSpeed();
            }
            if (e.passengerTime && e.passengerTime <= gpGlobals->curtime)
            {
                e.passengerTime = 0;
                LaunchPassengers(p, e.velocity);
            }
        }
    }
} supportEffects;

void Pulse(CTFPlayer *p, CTFWeaponBase *w, Banner type)
{
    if (!type) return;
    const float radius = 450.0f * Attr(w, "mod_soldier_buff_range", 1.0f);
    for (int i = 1; i <= gpGlobals->maxClients; ++i)
    {
        CTFPlayer *other = ToTFPlayer(UTIL_PlayerByIndex(i));
        if (!other || !other->IsAlive() || other->GetTeamNumber() != p->GetTeamNumber()) continue;
        if (other->m_Shared.InCond(TF_COND_STEALTHED) ||
            (other->m_Shared.InCond(TF_COND_DISGUISED) && other->m_Shared.GetDisguiseTeam() != p->GetTeamNumber())) continue;
        if ((other->GetAbsOrigin() - p->GetAbsOrigin()).LengthSqr() > radius * radius) continue;
        Effects &e = ForPlayer(other);
        const bool addSpeed = type == Concheror && e.until[type] <= gpGlobals->curtime;
        e.until[type] = gpGlobals->curtime + 1.2f;
        if (addSpeed) other->TeamFortress_SetSpeed();
    }
}

static void ModifyImpulse(CTFPlayer *p, Vector &force)
{
    if (p->m_Shared.InCond(TF_COND_AIMING) && p->IsPlayerClass(TF_CLASS_SNIPER))
        force *= Attr(SlotWeapon(p, Secondary), "mult_aiming_knockback_resistance", 1.0f);
    if (Parachuting(p))
    {
        force.x *= 1.5f;
        force.y *= 1.5f;
    }
}

static void PackBlast(CTFPlayer *p, float radius, float force)
{
    const Vector origin = p->GetAbsOrigin();
    for (int i = 1; i <= gpGlobals->maxClients; ++i)
    {
        CTFPlayer *other = ToTFPlayer(UTIL_PlayerByIndex(i));
        if (!other || !other->IsAlive()) continue;
        if (other->GetTeamNumber() == p->GetTeamNumber())
        {
            if (other->m_Shared.InCond(TF_COND_BURNING) &&
                (other->GetAbsOrigin() - origin).LengthSqr() <= radius * radius &&
                (other == p || p->FVisible(other, MASK_OPAQUE)))
            {
                other->m_Shared.RemoveCond(TF_COND_BURNING);
                Play(other, "TFPlayer.FlameOut");
            }
            continue;
        }
        Vector push = other->EyePosition() - origin;
        if (push.LengthSqr() >= radius * radius) continue;
        push.z = 0;
        VectorNormalize(push);
        push.z = 1.0f;
        push *= force;
        ModifyImpulse(other, push);
        other->ApplyAbsVelocityImpulse(push);
    }
}

void Launch(CTFPlayer *p, const Vector &velocity)
{
    // Legacy StunPlayerMovement encodes 0 as full movement suppression.
    p->m_Shared.StunPlayerMovement(0.5f, 0.0f);
    Play(p, "Weapon_RocketPack.BoostersFire");
    PackBlast(p, 150.0f, 250.0f);
    Effects &e = ForPlayer(p);
    e.velocity = velocity;
    e.passengerTime = gpGlobals->curtime + 0.2f;
}

static void Land(CTFPlayer *p, CTFWeaponBase *w, CTakeDamageInfo &info)
{
    const bool flight = IsItem(w, "tf_weapon_rocketpack") && w->m_iSfmMode == Flying;
    if (!flight && !Attr(w, "boots_falling_stomp")) return;
    const float speed = p->m_Local.m_flFallVelocity;
    CTFPlayer *under = ToTFPlayer(p->GetGroundEntity());
    if (under && under->IsAlive() && under->GetTeamNumber() != p->GetTeamNumber())
    {
        // Player-sourced DMG_FALL is the stomp itself, never another landing.
        CTakeDamageInfo stomp(p, p, w, 10.0f + 3.0f * info.GetDamage(), DMG_FALL);
        under->TakeDamage(stomp);
        p->m_Local.m_flFallVelocity = 0.0f;
        info.SetDamage(0.0f);
        Play(p, "Weapon_Mantreads.Impact");
        Play(p, "Player.FallDamageDealt");
    }
    if (flight)
    {
        if (Attr(w, "falling_impact_radius_pushback", 1.0f))
        {
            PackBlast(p, RemapValClamped(speed, 100.0f, 1000.0f, 150.0f, 220.0f),
                      RemapValClamped(speed, 100.0f, 1000.0f, 100.0f, 300.0f));
            p->m_Local.m_flFallVelocity = 0.0f;
        }
        info.SetDamage(MAX(1.0f, info.GetDamage() * 0.25f));
    }
}

static CTFSniperRifle *Rifle(CTFPlayer *p)
{
    CTFWeaponBase *w = p->GetActiveTFWeapon();
    if (!w || w->GetWeaponID() != TF_WEAPON_SNIPERRIFLE || IsItem(w, "tf_weapon_compound_bow")) return nullptr;
    return dynamic_cast<CTFSniperRifle *>(w);
}

static bool BlockStab(CTFPlayer *p, CTFPlayer *spy, CTFWeaponBase *shield)
{
    if (!shield || !Attr(shield, "set_blockbackstab_once") || shield->m_flSfmReady > gpGlobals->curtime)
        return false;

    shield->m_iSfmMode = 1;
    shield->m_flSfmMeter = 0.0f;
    shield->m_flSfmReady = gpGlobals->curtime + RechargeTime(shield);
    Play(p, "Player.Spy_Shield_Break");
    if (p->m_Shared.InCond(TF_COND_ZOOMED))
    {
        // ZoomOut is virtual and public through the gun base. This also drops the sniper dot.
        if (CTFWeaponBaseGun *rifle = Rifle(p)) rifle->ZoomOut();
    }
    if (spy && spy != p)
    {
        const float until = gpGlobals->curtime + 2.0f;
        ForPlayer(spy).knifeLock = until;
        spy->SetNextAttack(MAX(spy->GetNextAttack(), until));
        CTFWeaponBase *knife = spy->GetActiveTFWeapon();
        if (knife && knife->GetWeaponID() == TF_WEAPON_KNIFE)
        {
            if (knife->m_flNextPrimaryAttack < until) knife->m_flNextPrimaryAttack = until;
            if (knife->m_flNextSecondaryAttack < until) knife->m_flNextSecondaryAttack = until;
        }
    }
    return true;
}

// This branch of CTakeDamageInfo has no GetDamagedOtherPlayers(). Match the
// visibility test and radius from the legacy TF radius damage loop instead.
static bool SplashHitsEnemy(CTFPlayer *p, const CTakeDamageInfo &info)
{
    CBaseEntity *explosive = info.GetInflictor();
    if (explosive)
    {
        // The victim may already be dead by the time the radius loop reaches
        // the shooter. Only match hits from this projectile in this tick.
        const Effects &e = ForPlayer(p);
        if (e.splashTick == gpGlobals->tickcount && e.splashSource.Get() == explosive) return true;
        CTFPlayer *hit = ToTFPlayer(explosive->GetEnemy());
        if (hit && hit->GetTeamNumber() != p->GetTeamNumber()) return true;
    }
    const float radius = info.GetRadius();
    if (radius <= 0.0f) return false;
    const Vector origin = info.GetDamagePosition();
    for (int i = 1; i <= gpGlobals->maxClients; ++i)
    {
        CTFPlayer *other = ToTFPlayer(UTIL_PlayerByIndex(i));
        if (!other || !other->IsAlive() || other->GetTeamNumber() == p->GetTeamNumber() ||
            other->m_Shared.InCond(TF_COND_INVULNERABLE)) continue;
        if (other->CollisionProp()->CalcDistanceFromPoint(origin) > radius) continue;
        trace_t tr;
        const Vector target = other->BodyTarget(origin, false);
        const int mask = MASK_SHOT & ~CONTENTS_HITBOX;
        UTIL_TraceLine(origin, target, mask, explosive, COLLISION_GROUP_PROJECTILE, &tr);
        if (tr.startsolid && tr.m_pEnt)
            UTIL_TraceLine(origin, target, mask, tr.m_pEnt, COLLISION_GROUP_PROJECTILE, &tr);
        if (tr.fraction == 1.0f || tr.m_pEnt == other) return true;
    }
    return false;
}

static void EarnRage(CTFPlayer *p, float damage)
{
    if (!p->IsPlayerClass(TF_CLASS_SOLDIER)) return;
    CTFWeaponBase *w = SlotWeapon(p, Secondary);
    const Banner type = BannerType(w);
    if (!type || w->m_iSfmMode != Gathering || w->m_flSfmMeter >= 100.0f) return;
    const float value = w->m_flSfmMeter + damage * (type == Concheror ? 1.25f : 1.0f) / 6.0f;
    w->m_flSfmMeter = MIN(100.0f, value);
    if (w->m_flSfmMeter >= 100.0f) Play(p, "TFPlayer.ReCharged");
}
} // namespace Support

void PrecacheSupport()
{
    for (const char *name : {"rocketpack_exhaust", "rocketpack_exhaust_launch",
                             "soldierbuff_red_soldier", "soldierbuff_blue_soldier"})
        if (g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name)) PrecacheParticleSystem(name);

    static const char *const sounds[] = {
        "Weapon_BuffBanner.HornRed", "Weapon_BuffBanner.HornBlue", "Weapon_BuffBanner.Flag",
        "Weapon_BattalionsBackup.HornRed", "Weapon_BattalionsBackup.HornBlue", "Samurai.Conch",
        "Parachute_open", "Parachute_close", "Weapon_RocketPack.BoostersExtend",
        "Weapon_RocketPack.BoostersCharge", "Weapon_RocketPack.BoostersFire",
        "Weapon_RocketPack.BoostersShutdown", "Weapon_RocketPack.BoostersRetract",
        "Weapon_RocketPack.Land", "TFPlayer.FlameOut",
        "Weapon_Mantreads.Impact", "Player.FallDamageDealt", "Player.Spy_Shield_Break", "TFPlayer.ReCharged"
    };
    for (const char *name : sounds)
        if (Support::SoundAvailable(name)) CBaseEntity::PrecacheScriptSound(name);
}

bool SupportBlockPunch(CTFPlayer *p)
{
    if (!p || !p->m_Shared.InCond(TF_COND_AIMING) || !Attr(SlotWeapon(p, Secondary), "aiming_no_flinch"))
        return false;
    CTFSniperRifle *rifle = Support::Rifle(p);
    return rifle && rifle->ChargedDamage() >= 150.0f;
}

void SupportAirblast(CTFPlayer *target, Vector &force)
{
    if (!target) return;
    if (CovertMegaHeal(target))
    {
        force.Init();
        return;
    }
    force *= Attr(SlotWeapon(target, Secondary), "airblast_vulnerability_multiplier", 1.0f);
    auto *held = target->GetActiveTFWeapon();
    if (held && held->m_iSfmSlot != Secondary)
        force *= Attr(held, "airblast_vulnerability_multiplier", 1.0f);
    Support::ModifyImpulse(target, force);
}

void SupportDamageForce(CTFPlayer *victim, const CTakeDamageInfo &info, Vector &force)
{
    if (info.GetAttacker() != victim)
    {
        force *= Attr(SlotWeapon(victim, Secondary), "damage_force_reduction", 1.0f);
        auto *held = victim->GetActiveTFWeapon();
        if (held && held->m_iSfmSlot != Secondary)
            force *= Attr(held, "damage_force_reduction", 1.0f);
    }
    else if (info.GetDamageType() & DMG_BLAST)
    {
        // Leave the jump impulse at the original damage, including DamageForce's cap.
        const float scale = Support::ForPlayer(victim).jumpScale;
        if (scale > 0.0f && scale < 1.0f)
        {
            const float length = VectorNormalize(force);
            force *= MIN(length / scale, 1000.0f);
        }
    }
    Support::ModifyImpulse(victim, force);
}

void SupportDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, WeaponDamage &info)
{
    using namespace Support;
    if (info.GetDamage() <= 0.0f) return;
    CTFWeaponBase *w = SlotWeapon(victim, Secondary);
    const int bits = info.GetDamageType();
    const int custom = info.GetDamageCustom();
    const bool self = attacker == victim || info.GetAttacker() == victim;
    const bool enemy = attacker && !self && attacker->GetTeamNumber() != victim->GetTeamNumber();
    if ((bits & DMG_FALL) && (!attacker || self)) Land(victim, w, info);

    if (bits & DMG_BLAST)
    {
        if (w && Attr(w, "mod_air_control_blast_jump")) w->m_iSfmMode = 1;
        if (self)
        {
            float scale = custom == GrenadeTauntDamage ? 1.0f : Attr(w, "rocket_jump_dmg_reduction", 1.0f);
            if (scale != 1.0f && SplashHitsEnemy(victim, info)) scale = 1.0f;
            ForPlayer(victim).jumpScale = scale;
            info.ScaleDamage(scale);
        }
    }
    if (victim->m_Shared.InCond(TF_COND_INVULNERABLE) || info.GetDamage() <= 0.0f) return;
    if (enemy && (bits & DMG_BLAST) && attacker->IsPlayerClass(TF_CLASS_SOLDIER))
    {
        Effects &e = ForPlayer(attacker);
        e.splashSource = info.GetInflictor();
        e.splashTick = gpGlobals->tickcount;
    }

    if (custom == TF_DMG_CUSTOM_BACKSTAB && BlockStab(victim, attacker, w))
    {
        info.SetDamage(0.0f);
        return;
    }
    if ((bits & (DMG_BURN | DMG_IGNITE)) && Attr(w, "afterburn_immunity"))
    {
        info.SetDamageType(bits & ~DMG_IGNITE);
        // Direct flames and flares use the same custom codes with DMG_IGNITE.
        // Their initial damage already received the shared fire resistance.
        if ((bits & DMG_BURN) && !(bits & DMG_IGNITE) &&
            (custom == TF_DMG_CUSTOM_BURNING || custom == TF_DMG_CUSTOM_BURNING_FLARE))
        {
            info.SetDamage(0.0f);
            return;
        }
    }

    const bool defense = Buffed(victim, Defense) && custom != TF_DMG_CUSTOM_BACKSTAB && !(bits & DMG_CRUSH);
    if (defense)
    {
        info.SetDamageType(info.GetDamageType() & ~DMG_CRITICAL);
        info.miniCrit = false;
        if (!Attr(source, "mod_pierce_resists_absorbs"))
        {
            CBaseEntity *inflictor = info.GetInflictor();
            info.ScaleDamage(inflictor && inflictor->IsBaseObject() ? 0.5f : 0.65f);
        }
    }
    if (!enemy || !attacker->IsAlive()) return;
    if (!defense && !(bits & (DMG_CRITICAL | DMG_FALL | DMG_DROWN)) && Buffed(attacker, Offense))
    {
        info.miniCrit = true;
    }
}

void SupportDealt(CTFPlayer *attacker, float damage)
{
    using namespace Support;
    EarnRage(attacker, damage);
    if (Buffed(attacker, Concheror))
    {
        const int health = static_cast<int>(damage * 0.35f);
        if (health > 0) attacker->TakeHealth(health, DMG_GENERIC);
    }
}
} // namespace SfmTf
#endif
