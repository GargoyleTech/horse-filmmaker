#include "cbase.h"
#include "weapon_runtime.h"
#include "action.h"

#ifdef GAME_DLL
#include "throwables.h"
#include "baseanimatingoverlay.h"
#include "beam_shared.h"
#include "igamesystem.h"
#include "itempents.h"
#include "movevars_shared.h"
#include "sprite.h"
#include "tf_gamerules.h"
#include "tf_obj.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

extern ISoundEmitterSystemBase *soundemitterbase;

// Use the stock BaseAnimating send table for the hook and jack. The server
// traces their paths separately, so these props must never obstruct a player.
class CSfmActionProp : public CBaseAnimating
{
public:
    void Spawn() override
    {
        SetSolid(SOLID_NONE);
        SetMoveType(MOVETYPE_NONE);
        AddEffects(EF_NOSHADOW);
    }
};
LINK_ENTITY_TO_CLASS(sfm_tf_action_prop, CSfmActionProp);
// Skeleton swings are additive gestures on the normal locomotion sequence.
// This is the existing client overlay class, with no NextBot or nav dependency.
LINK_ENTITY_TO_CLASS(sfm_tf_spell_actor, CBaseAnimatingOverlay);

namespace SfmTf
{
namespace
{
    // Use the SDK's spell indices and PowerupBottleType_t values. These
    // selectors apply to the local simulation only and are never archived.
    ConVar sfm_tf_spell("sfm_tf_spell", "0", FCVAR_NONE,
        "Action spellbook: 0 fireball, 1 bats, 2 heal, 3 pumpkins, 4 blast jump, 5 stealth, 6 teleport, "
        "7 lightning orb, 8 minify, 9 meteor shower, 10 MONOCULUS!, 11 skeleton horde.");
    ConVar sfm_tf_canteen("sfm_tf_canteen", "1", FCVAR_NONE,
        "Action canteen: 1 crits, 2 invulnerability, 3 recall, 4 ammo, 5 upgrade/repair. Refill at resupply.");
    ConVar sfm_tf_grapple_safe_fall("sfm_tf_grapple_safe_fall", "0", FCVAR_NONE,
        "Prevent fall damage on the first landing after a successful grapple.");

    enum class Action { None, Hook, Book, Canteen, Jack };
    enum Spell
    {
        Fireball, Bats, Heal, Pumpkins, BlastJump, Stealth, Transpose,
        LightningOrb, Minify, MeteorShower, Monoculus, SkeletonHorde
    };
    const char *const castSounds[] = {
        "Halloween.spell_fireball_cast", "Halloween.spell_bat_cast", "Halloween.spell_overheal",
        "Halloween.spell_mirv_cast", "Halloween.spell_blastjump", "Halloween.spell_stealth",
        "Halloween.spell_teleport", "Halloween.spell_lightning_cast", "Halloween.spell_athletic",
        "Halloween.spell_meteor_cast", "Halloween.Merasmus_Spell", "Halloween.spell_skeleton_horde_cast"
    };
    static_assert(ARRAYSIZE(castSounds) == SkeletonHorde + 1, "Missing spell sound");

    Action IdentifyAction(int definition)
    {
        switch (definition)
        {
        case 1152: return Action::Hook;
        case 1132: return Action::Book;
        case 1163: return Action::Canteen;
        case 1155: return Action::Jack;
        }
        if (definition < 0) return Action::None;
        const char *entity = WeaponEntity(definition);
        if (!entity) return Action::None;
        if (!Q_strcmp(entity, "tf_weapon_spellbook")) return Action::Book;
        if (!Q_strcmp(entity, "tf_powerup_bottle")) return Action::Canteen;
        if (!Q_strcmp(entity, "tf_weapon_grapplinghook")) return Action::Hook;
        if (!Q_strcmp(entity, "tf_weapon_passtime_gun")) return Action::Jack;
        return Action::None;
    }

    const char *hookModel, *jackModel, *pumpkinModel, *glowMaterial, *beamMaterial;
    const char *skullModel, *skeletonModel, *eyeModel, *eyeRocketModel;
    int beamIndex;

    const char *OptionalModel(const char *path)
    {
        // Prefer the SFM retail mount. Ordinary game paths also work with
        // extracted assets or when only the legacy content is mounted.
        if (!filesystem->FileExists(path, "GAME"))
            path = UTIL_VarArgs("models/%s", path + sizeof(SFM_TF2_MODEL_PREFIX) - 1);
        return filesystem->FileExists(path, "GAME") && CBaseEntity::PrecacheModel(path) > 0
            ? STRING(AllocPooledString(path)) : nullptr;
    }

    const char *OptionalSprite(const char *path)
    {
        return filesystem->FileExists(UTIL_VarArgs("materials/%s", path), "GAME") &&
            CBaseEntity::PrecacheModel(path) > 0 ? path : nullptr;
    }

    void Sound(CBaseEntity *source, const char *name)
    {
        if (soundemitterbase && soundemitterbase->GetSoundIndex(name) != soundemitterbase->InvalidIndex())
            source->EmitSound(name);
    }

    void Pulse(CTFPlayer *p, const Vector &pos, float radius)
    {
        if (beamIndex <= 0 || !te) return;
        CPVSFilter filter(pos);
        const bool blue = p->GetTeamNumber() == TF_TEAM_BLUE;
        te->BeamRingPoint(filter, 0, pos, 4.f, radius, beamIndex, 0, 0, 0, 0.25f, 5.f, 0,
                          0.f, blue ? 80 : 255, blue ? 180 : 105, blue ? 255 : 45, 210, 0);
    }

    CBaseEntity *Visual(CTFPlayer *p, const Vector &pos, const char *model, float scale = 1.f,
                        bool actor = false)
    {
        if (model)
        {
            auto *prop = CBaseEntity::Create(actor ? "sfm_tf_spell_actor" : "sfm_tf_action_prop", pos, vec3_angle, p);
            if (prop)
            {
                prop->SetModel(model);
                if (actor)
                {
                    prop->SetMoveType(MOVETYPE_NONE);
                    prop->SetSolid(SOLID_NONE);
                }
                if (scale != 1.f) prop->GetBaseAnimating()->SetModelScale(scale);
                return prop;
            }
        }
        if (!glowMaterial) return nullptr;
        CSprite *glow = CSprite::SpriteCreate(glowMaterial, pos, false);
        if (glow)
        {
            const bool blue = p->GetTeamNumber() == TF_TEAM_BLUE;
            glow->SetTransparency(kRenderGlow, blue ? 80 : 255, blue ? 180 : 105, blue ? 255 : 45, 255, kRenderFxNone);
            glow->SetScale(0.35f * scale);
            glow->TurnOn();
        }
        return glow;
    }

    struct Flight
    {
        EHANDLE visual;
        Vector pos = vec3_origin, velocity = vec3_origin;
        float expires = 0, nextTrail = 0;

        void Clear()
        {
            if (visual.Get()) UTIL_Remove(visual.Get());
            visual = nullptr;
            expires = nextTrail = 0;
        }
    };

    struct TinyEffect
    {
        float until = 0, scale = 1, boostedSpeed = 0;
        bool airborne = false;
        CHandle<CTFWeaponBase> weapon;
        int ammo = 0;
        float lastAttack = 0;
    };

    struct Summon
    {
        EHANDLE visual;
        Vector pos = vec3_origin;
        float until = 0, nextAttack = 0, animationEnd = 0;
        int idle = -1, run = -1, swing = -1, stride = -1;

        void Clear()
        {
            if (visual.Get()) UTIL_Remove(visual.Get());
            *this = Summon{};
        }
    };

    // One effect of each kind per caster. A new cast can replace its own
    // summon without disposing of another spell that is still playing.
    struct RareSpells
    {
        TinyEffect tiny;
        Flight orb;
        float nextZap = 0, nextPull = 0;
        Vector showerOrigin = vec3_origin;
        float showerEnd = 0, nextMeteor = 0;
        bool ceiling = false;
        Flight meteors[16];
        Summon eye;
        int volley = 0;
        Flight rockets[6];
        Flight skulls[3];
        Summon skeletons[3];
    };

    // A player's entity can survive respawn. Never transfer a live tether,
    // pass or charge count to the next life in the same slot.
    struct PlayerLife
    {
        CHandle<CTFPlayer> player;
        float spawnTime = 0;
        bool counter = false;

        void Set(CTFPlayer *p)
        {
            player = p;
            spawnTime = p->GetSpawnTime();
            counter = p->m_iSpawnCounter;
        }

        CTFPlayer *Get() const
        {
            CTFPlayer *p = player.Get();
            return p && p->GetSpawnTime() == spawnTime && p->m_iSpawnCounter == counter &&
                p->IsAlive() && !p->IsObserver() ? p : nullptr;
        }
    };

    struct CanteenSupply
    {
        PlayerLife owner;
        int spent = 0;
        float ready = 0;
    };

    struct ActionState
    {
        CHandle<CTFPlayer> owner;
        int definition = -1;
        Action action = Action::None;
        bool held = false;
        float ready = 0;
        Flight shot;
        PlayerLife target;
        CHandle<CBeam> cable;
        EHANDLE anchor;
        Vector offset = vec3_origin;
        bool latched = false, safeFall = false;
        float lastSeen = 0, nextBleed = -1;
        EHANDLE passMarker;
        bool carrying = false, caught = false;
        float catchAfter = 0, spin = 0, lockUntil = 0, steering = 0;
        int spell = Fireball;
        Flight pumpkins[6];
        bool hasLanding = false;
        Vector landing = vec3_origin;
        float healUntil = 0, nextHeal = 0;
        RareSpells rare;
        float granted[TF_COND_LAST] = {};
    };
    class ActionSystem : public CAutoGameSystem
    {
    public:
        ActionState players[MAX_PLAYERS + 1];
        CanteenSupply supplies[MAX_PLAYERS + 1];

        void LevelShutdownPostEntity() override
        {
            for (auto &state : players) state = ActionState{};
            for (auto &supply : supplies) supply = CanteenSupply{};
        }
    } actions;

    void ClearPassMarker(ActionState &state)
    {
        if (state.passMarker.Get()) UTIL_Remove(state.passMarker.Get());
        state.passMarker = nullptr;
        state.lockUntil = 0;
    }

    void ClearShot(ActionState &state)
    {
        if (state.cable.Get()) UTIL_Remove(state.cable.Get());
        state.cable = nullptr;
        state.anchor = nullptr;
        state.latched = false;
        state.target = PlayerLife{};
        state.nextBleed = -1;
        state.carrying = state.caught = false;
        ClearPassMarker(state);
        state.steering = 0;
        state.shot.Clear();
    }

    Vector Hand(CTFPlayer *p)
    {
        Vector forward, right, up;
        AngleVectors(p->EyeAngles(), &forward, &right, &up);
        return p->Weapon_ShootPosition() + forward * 20.f + right * 9.f - up * 8.f;
    }

    class HookFilter : public CTraceFilterSimple
    {
    public:
        explicit HookFilter(CTFPlayer *p) : CTraceFilterSimple(p, COLLISION_GROUP_NONE), team(p->GetTeamNumber()) {}
        bool ShouldHitEntity(IHandleEntity *handle, int mask) override
        {
            CBaseEntity *e = EntityFromEntityHandle(handle);
            if (e && e->IsPlayer() && e->GetTeamNumber() == team) return false;
            return CTraceFilterSimple::ShouldHitEntity(handle, mask);
        }
    private:
        int team;
    };

    const ActionState *LatchedHook(CTFPlayer *p)
    {
        if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS || !p->IsAlive()) return nullptr;
        const ActionState &state = actions.players[p->entindex()];
        CBaseEntity *anchor = state.anchor.Get();
        if (state.owner.Get() != p || !state.latched || !anchor) return nullptr;
        if (anchor->IsPlayer() && (!state.target.Get() || anchor->GetTeamNumber() == p->GetTeamNumber()))
            return nullptr;
        return &state;
    }

    bool HookDamage(CTFPlayer *p, ActionState &state, CTFPlayer *victim, float damage, int type)
    {
        CTakeDamageInfo hit(p, p, nullptr, damage, type | DMG_PREVENT_PHYSICS_FORCE | DMG_NEVERGIB);
        hit.SetDamagePosition(victim->WorldSpaceCenter());
        victim->TakeDamage(hit);
        // Death and equipment callbacks can invalidate the tether during TakeDamage.
        return LatchedHook(p) && state.target.Get() == victim;
    }

    void HookTick(CTFPlayer *p, ActionState &state, bool held)
    {
        const float now = gpGlobals->curtime;
        Flight &hook = state.shot;
        if (p->GetGroundEntity()) state.safeFall = false;
        const bool jump = (p->m_nButtons & IN_JUMP) != 0;
        const bool attached = ActionHookedToPlayer(p);
        if ((!held && !attached) || !p->CanAttack() || p->IsTaunting() ||
            p->GetMoveType() != MOVETYPE_WALK || (state.latched && jump))
        {
            if (jump && LatchedHook(p) && !p->IsPlayerClass(TF_CLASS_HEAVYWEAPONS) &&
                p->GetMoveType() == MOVETYPE_WALK)
            {
                Vector velocity = p->GetAbsVelocity();
                velocity.z = MIN(750.f, velocity.z + 375.f);
                p->SetGroundEntity(nullptr);
                p->SetAbsVelocity(velocity);
            }
            if (state.latched) state.ready = now + 0.5f;
            ClearShot(state);
            return;
        }
        // Player tethers survive key-up. A fresh press cuts the old line
        // before attempting the next shot, even if aimed at the sky.
        if (attached && held && !state.held) ClearShot(state);

        const Vector hand = Hand(p);
        HookFilter filter(p);
        if (!hook.expires)
        {
            if (now < state.ready || jump) return;
            Vector forward;
            AngleVectors(p->EyeAngles(), &forward);
            const Vector eye = p->EyePosition();
            trace_t tr;
            UTIL_TraceLine(eye, eye + forward * 2000.f, MASK_SOLID, &filter, &tr);
            if (!tr.DidHit() || tr.startsolid || (tr.surface.flags & SURF_SKY))
            {
                state.ready = now + 0.1f;
                return;
            }
            hook.pos = eye;
            hook.velocity = forward * 1500.f;
            hook.expires = now + 2000.f / 1500.f;
            hook.visual = Visual(p, hand, hookModel);
            if (hook.visual.Get()) hook.visual->SetAbsAngles(p->EyeAngles());
            if (beamMaterial) state.cable = CBeam::BeamCreate(beamMaterial, 2.f);
            if (state.cable.Get())
            {
                state.cable->SetColor(185, 175, 150);
                state.cable->SetBrightness(230);
            }
            Sound(p, "WeaponGrapplingHook.Shoot");
            state.ready = now + 0.5f;
        }

        if (!state.latched)
        {
            trace_t tr;
            UTIL_TraceLine(hook.pos, hook.pos + hook.velocity * gpGlobals->frametime,
                           MASK_SOLID, &filter, &tr);
            if (tr.startsolid || (tr.surface.flags & SURF_SKY) || now > hook.expires)
            {
                ClearShot(state);
                return;
            }
            hook.pos = tr.endpos;
            if (tr.DidHit())
            {
                CTFPlayer *victim = ToTFPlayer(tr.m_pEnt);
                if (!tr.m_pEnt || (victim && (!victim->IsAlive() || victim->IsObserver() ||
                    victim->GetTeamNumber() == p->GetTeamNumber() || victim->m_Shared.InCond(TF_COND_INVULNERABLE) ||
                    Throwables::Phased(victim))))
                {
                    ClearShot(state);
                    return;
                }
                state.latched = true;
                state.safeFall = true;
                state.lastSeen = now;
                state.anchor = tr.m_pEnt;
                state.offset = hook.pos - (victim ? victim->WorldSpaceCenter() : tr.m_pEnt->GetAbsOrigin());
                Sound(hook.visual.Get() ? hook.visual.Get() : p, victim
                    ? "WeaponGrapplingHook.ImpactFlesh" : "WeaponGrapplingHook.ImpactDefault");
                if (victim)
                {
                    state.target.Set(victim);
                    state.nextBleed = now;
                    if (!HookDamage(p, state, victim, 1.f, DMG_BULLET))
                    {
                        ClearShot(state);
                        return;
                    }
                }
            }
        }
        if (state.latched)
        {
            if (!LatchedHook(p))
            {
                ClearShot(state);
                return;
            }
            CBaseEntity *target = state.anchor.Get();
            CTFPlayer *victim = state.target.Get();
            hook.pos = (victim ? victim->WorldSpaceCenter() : target->GetAbsOrigin()) + state.offset;
            const Vector aim = victim ? victim->WorldSpaceCenter() : hook.pos;
            Vector dir = aim - p->WorldSpaceCenter();
            const float distance = VectorNormalize(dir);
            trace_t tr;
            // Legacy CTraceFilterLOS bypasses the second skip entity.
            CTraceFilterSkipTwoEntities los(p, target->IsWorld() ? nullptr : target, COLLISION_GROUP_PLAYER_MOVEMENT);
            UTIL_TraceLine(p->WorldSpaceCenter(), aim - dir * 2.f, MASK_SOLID, &los, &tr);
            if (!tr.DidHit()) state.lastSeen = now;
            if (distance > 2100.f || now - state.lastSeen > 1.f)
            {
                ClearShot(state);
                return;
            }
            // The SDK bleed lasts until this hook is removed or the victim
            // is cleansed. Do not create a regular five-second cleaver wound.
            if (victim && state.nextBleed >= 0)
            {
                if (victim->m_Shared.InCond(TF_COND_INVULNERABLE)) state.nextBleed = -1;
                else if (now >= state.nextBleed)
                {
                    state.nextBleed = now + 0.5f;
                    if (!HookDamage(p, state, victim, 4.f, DMG_SLASH))
                    {
                        ClearShot(state);
                        return;
                    }
                }
            }
            float speed = 750.f;
            if (p->HasTheFlag()) speed *= p->IsPlayerClass(TF_CLASS_SCOUT) ? 0.8f : 0.65f;
            else if (p->IsPlayerClass(TF_CLASS_HEAVYWEAPONS) ||
                     (victim && p->IsPlayerClass(TF_CLASS_PYRO))) speed *= 0.7f;
            // GrapplingHookMove eases off between 100 and 80 units. Keep
            // the shorter stopping distance for scene geometry.
            if (victim)
                speed = RemapValClamped(p->GetAbsOrigin().DistToSqr(victim->GetAbsOrigin()),
                                        80.f * 80.f, 100.f * 100.f, 0.f, speed);
            const float left = MAX(0.f, distance - (victim ? 64.f : 32.f));
            p->SetGroundEntity(nullptr);
            p->SetAbsVelocity(dir * MIN(speed, left / MAX(0.001f, gpGlobals->frametime)));
        }
        if (hook.visual.Get()) hook.visual->SetAbsOrigin(hook.pos);
        if (state.cable.Get()) state.cable->PointsInit(hand, hook.pos);
    }

    // Sweep the hull to avoid depending on retail VPhysics collision meshes.
    bool Advance(CTFPlayer *p, Flight &shot, float radius, bool gravity, trace_t &tr,
                 unsigned int mask = MASK_SOLID)
    {
        const float dt = gpGlobals->frametime;
        const float halfGravity = gravity ? sv_gravity.GetFloat() * dt * 0.5f : 0.f;
        const Vector size(radius, radius, radius);
        shot.velocity.z -= halfGravity;
        UTIL_TraceHull(shot.pos, shot.pos + shot.velocity * dt, -size, size,
                       mask, p, COLLISION_GROUP_NONE, &tr);
        if (tr.startsolid || (tr.surface.flags & SURF_SKY))
        {
            shot.Clear();
            return false;
        }
        shot.velocity.z -= halfGravity;
        shot.pos = tr.endpos;
        if (shot.visual.Get()) shot.visual->SetAbsOrigin(shot.pos);
        return true;
    }

    void Bounce(Flight &shot, const trace_t &tr, float elasticity)
    {
        const Vector &normal = tr.plane.normal;
        const float impact = DotProduct(normal, shot.velocity);
        shot.velocity -= normal * MIN(impact, 0.f) * (1.f + elasticity);
        shot.velocity *= 0.86f;
        if (normal.z > 0.7f && shot.velocity.LengthSqr() < 25.f * 25.f)
            shot.velocity = vec3_origin;
        shot.pos += normal * 0.2f;
    }

    bool CanReceiveJack(CTFPlayer *p, CTFPlayer *other, bool lock)
    {
        if (!other || other == p || !other->IsAlive() || other->IsObserver() || other->IsTaunting() ||
            other->HasTheFlag() || other->m_Shared.InCond(TF_COND_SELECTED_TO_TELEPORT) ||
            other->m_Shared.InCond(TF_COND_STEALTHED) || other->m_Shared.InCond(TF_COND_INVULNERABLE) ||
            other->m_Shared.InCond(TF_COND_INVULNERABLE_WEARINGOFF) || Throwables::Phased(other))
            return false;
        // A disguised friendly Spy can't be targeted. An enemy posing as a
        // teammate can draw a pass, and eligible opponents can intercept it.
        const bool disguised = other->m_Shared.InCond(TF_COND_DISGUISED);
        if (other->GetTeamNumber() == p->GetTeamNumber())
        {
            if (disguised) return false;
        }
        else if (lock && (!disguised || other->m_Shared.GetDisguiseTeam() != p->GetTeamNumber()))
            return false;
        CTFWeaponBase *active = other->GetActiveTFWeapon();
        return !active || active->CanHolster();
    }

    CTFPlayer *AimPass(CTFPlayer *p, ActionState &state)
    {
        const float now = gpGlobals->curtime;
        const Vector eye = p->EyePosition();
        Vector forward;
        AngleVectors(p->EyeAngles(), &forward);
        CTFPlayer *previous = state.target.Get();
        CTFPlayer *best = nullptr;
        // CPasstimeGun ranks by distance from the crosshair in view space.
        // Compare squared ratios to avoid a square root per candidate.
        float bestRatio = 0.1f * 0.1f;
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            CTFPlayer *other = ToTFPlayer(UTIL_PlayerByIndex(i));
            if (!CanReceiveJack(p, other, true)) continue;
            const Vector delta = other->WorldSpaceCenter() - eye;
            const float depth = DotProduct(forward, delta);
            if (depth <= 0.f) continue;
            const float ratio = (delta - forward * depth).LengthSqr() / (depth * depth);
            if (ratio >= bestRatio) continue;
            trace_t tr;
            UTIL_TraceLine(eye, other->WorldSpaceCenter(), MASK_PLAYERSOLID, p, COLLISION_GROUP_PROJECTILE, &tr);
            if (tr.m_pEnt != other) continue;
            bestRatio = ratio;
            best = other;
        }
        if (best)
        {
            state.lockUntil = now + 1.5f;
            if (best != previous)
            {
                state.target.Set(best);
                Sound(p, "Passtime.TargetLock");
                Pulse(p, best->WorldSpaceCenter(), 48.f);
            }
        }
        else if (now < state.lockUntil && CanReceiveJack(p, previous, true) &&
                 DotProduct(forward, previous->WorldSpaceCenter() - eye) > 0.f)
            best = previous;
        else
        {
            state.target = PlayerLife{};
            ClearPassMarker(state);
            return nullptr;
        }
        const Vector marker = best->EyePosition() + Vector(0, 0, 18);
        if (state.passMarker.Get()) state.passMarker->SetAbsOrigin(marker);
        else if (glowMaterial) state.passMarker = Visual(p, marker, nullptr, 0.6f);
        return best;
    }

    Vector JackVelocity(CTFPlayer *p, bool homing)
    {
        // CPasstimeGun::CalcLaunch. Only free throws use the class arc.
        static const struct { float speed, arc; } throws[] = {
            {1000, .3f}, {700, .1f}, {900, 0}, {800, .1f}, {850, .15f},
            {900, 0}, {850, .175f}, {750, .1f}, {900, 0}, {850, .2f}
        };
        const int cls = p->GetPlayerClass()->GetClassIndex();
        const auto &params = throws[cls > 0 && cls < ARRAYSIZE(throws) ? cls : 0];
        Vector forward;
        AngleVectors(p->EyeAngles(), &forward);
        const float inherited = 0.33f * DotProduct(forward, p->GetAbsVelocity());
        if (homing) return forward * (1000.f + inherited);
        Vector dir = forward * (1.f - params.arc) + Vector(0, 0, params.arc);
        VectorNormalize(dir);
        return dir * params.speed + forward * inherited;
    }

    void JackTick(CTFPlayer *p, ActionState &state, bool held)
    {
        const float now = gpGlobals->curtime;
        Flight &ball = state.shot;
        if (ball.expires)
        {
            trace_t tr;
            if (now >= ball.expires)
            {
                ClearShot(state);
                return;
            }
            CTFPlayer *target = state.target.Get();
            if (state.caught)
            {
                if (!target) ClearShot(state);
                else if (ball.visual.Get()) ball.visual->SetAbsOrigin(Hand(target));
                return;
            }
            if (state.steering > 0)
            {
                if (CanReceiveJack(p, target, true))
                {
                    Vector desired = target->EyePosition() - ball.pos;
                    VectorNormalize(desired);
                    ball.velocity += (desired * 1000.f - ball.velocity) * state.steering;
                    state.steering = MIN(1.f, state.steering * 1.1f);
                }
                else
                {
                    state.steering = 0;
                    state.target = PlayerLife{};
                }
            }
            const bool advanced = Advance(p, ball, 7.2f, state.steering == 0, tr);
            CTFPlayer *receiver = tr.DidHit() ? ToTFPlayer(tr.m_pEnt) : nullptr;
            if (CanReceiveJack(p, receiver, false))
            {
                // A catch is a short visible handoff. No remote inventory,
                // ball-carrier weapon, scoring or match controller is needed.
                state.caught = true;
                state.target.Set(receiver);
                state.steering = 0;
                ball.expires = now + 0.75f;
                ball.pos = Hand(receiver);
                if (ball.visual.Get()) ball.visual->SetAbsOrigin(ball.pos);
                else ball.visual = Visual(p, ball.pos, jackModel);
                Sound(receiver, "Passtime.BallGet");
                Pulse(receiver, ball.pos, 60.f);
                return;
            }
            if (!advanced)
            {
                ClearShot(state);
                return;
            }
            if (tr.DidHit())
            {
                // Default SDK bounce allowance for a guided pass is zero.
                state.steering = 0;
                state.target = PlayerLife{};
                if (DotProduct(ball.velocity, tr.plane.normal) < -120.f && ball.visual.Get())
                    Sound(ball.visual.Get(), "Passtime.BallSmack");
                Bounce(ball, tr, 0.6f);
            }
            if (ball.visual.Get() && jackModel && ball.velocity.Length2DSqr() > 1.f)
            {
                state.spin = fmodf(state.spin + RAD2DEG(ball.velocity.Length2D() * gpGlobals->frametime / 7.2f), 360.f);
                QAngle angles;
                VectorAngles(ball.velocity, angles);
                ball.visual->SetAbsAngles(QAngle(state.spin, angles.y, 0));
            }
            // A solo thrower may recover the jack after it leaves their hands.
            Vector delta = p->WorldSpaceCenter() - ball.pos;
            if (state.steering > 0 || now < state.catchAfter || delta.LengthSqr() > 128.f * 128.f) return;
            UTIL_TraceLine(ball.pos, p->WorldSpaceCenter(), MASK_SOLID, p, COLLISION_GROUP_NONE, &tr);
            if (tr.DidHit()) return;
            const float distance = VectorNormalize(delta);
            if (distance > 45.f) ball.velocity = delta * (3.f * p->MaxSpeed());
            else
            {
                Sound(p, "Passtime.BallGet");
                ClearShot(state);
            }
            return;
        }

        if (!p->CanAttack())
        {
            ClearShot(state);
            return;
        }
        if (held && !state.held)
        {
            state.carrying = true;
            ball.visual = Visual(p, Hand(p), jackModel);
        }
        if (!state.carrying) return;
        const bool homing = AimPass(p, state) != nullptr;
        if (held)
        {
            if (ball.visual.Get()) ball.visual->SetAbsOrigin(Hand(p));
            return;
        }
        ClearPassMarker(state);
        state.carrying = false;
        state.spin = 0;
        state.steering = homing ? 0.01f : 0.f;
        ball.pos = p->EyePosition();
        ball.velocity = JackVelocity(p, homing);
        ball.expires = now + 15.f;
        state.catchAfter = now + 0.35f;
        p->DoAnimationEvent(PLAYERANIMEVENT_ATTACK_PRIMARY);
        Sound(p, "Passtime.Throw");
    }

    // Legacy TF shares these bits with mediguns, watches and other buffs.
    // Do not replace an existing effect from another source.
    bool Grant(CTFPlayer *p, ActionState &state, int condition, float duration)
    {
        if (p->m_Shared.InCond(condition)) return false;
        if (condition == TF_COND_INVULNERABLE && p->HasTheFlag()) return false;
        p->m_Shared.AddCond(condition, duration);
        state.granted[condition] = gpGlobals->curtime + duration;
        return true;
    }

    void Refill(CTFPlayer *p)
    {
        for (int i = 0; i < p->WeaponCount(); ++i)
        {
            auto *w = p->GetWeapon(i);
            if (!w) continue;
            // Respect the modern clip overrides on stock weapon entities.
            const int primary = w->GetMaxClip1(), secondary = w->GetMaxClip2();
            if (primary > 0 && w->Clip1() < primary) w->m_iClip1 = primary;
            if (secondary > 0 && w->Clip2() < secondary) w->m_iClip2 = secondary;
        }
        for (int ammo = TF_AMMO_PRIMARY; ammo < TF_AMMO_COUNT; ++ammo)
        {
            const int missing = p->GetMaxAmmo(ammo) - p->GetAmmoCount(ammo);
            if (missing > 0) p->GiveAmmo(missing, ammo, true);
        }
    }

    bool Recall(CTFPlayer *p)
    {
        // A real ForceRespawn also replaces equipment and resets the action
        // input. Keep the current actor and find a free, enabled team spawn.
        if (!TFGameRules() || p->HasTheFlag()) return false;
        CBaseEntity *spot = nullptr;
        while ((spot = gEntList.FindEntityByClassname(spot, "info_player_teamspawn")) != nullptr)
        {
            if (!TFGameRules()->IsSpawnPointValid(spot, p, false)) continue;
            const Vector dest = spot->GetAbsOrigin();
            Pulse(p, p->WorldSpaceCenter(), 80.f);
            p->SetGroundEntity(nullptr);
            p->Teleport(&dest, nullptr, &vec3_origin);
            p->TakeHealth(p->GetMaxHealth(), DMG_GENERIC);
            Refill(p);
            Sound(p, "Building_Teleporter.Receive");
            return true;
        }
        return false;
    }

    bool UpgradeBuildings(CTFPlayer *p)
    {
        if (!p->IsPlayerClass(TF_CLASS_ENGINEER)) return false;
        bool used = false;
        for (int i = p->GetObjectCount() - 1; i >= 0; --i)
        {
            CBaseObject *obj = p->GetObject(i);
            if (!obj || obj->IsDying() || obj->IsDisabled() || obj->IsBuilding() ||
                obj->IsPlacing() || obj->IsAnUpgrade() || obj->HasSapper() || obj->IsUpgrading()) continue;
            // Only sentries can level up in this branch. CanBeUpgraded also
            // handles the modern mini-sentry and map-placed restrictions.
            while (obj->GetUpgradeLevel() < 3 && obj->CanBeUpgraded(p))
            {
                obj->StartUpgrading();
                obj->m_iUpgradeMetal = 0;
                obj->FinishUpgrading();
            }
            obj->SetHealth(float(obj->GetMaxHealth()));
            Pulse(p, obj->WorldSpaceCenter(), 64.f);
            used = true;
        }
        return used;
    }

    void UseCanteen(CTFPlayer *p, ActionState &state)
    {
        // All definitions and effects draw from the same local supply.
        // ActionReset runs even on a selector change, so keep this outside it.
        CanteenSupply &supply = actions.supplies[p->entindex()];
        if (supply.owner.Get() != p)
        {
            supply = CanteenSupply{};
            supply.owner.Set(p);
        }
        const int capacity = clamp(int(WeaponAttribute(state.definition, "powerup_max_charges", 3.f)), 1, 6);
        if (supply.spent >= capacity)
        {
            ClientPrint(p, HUD_PRINTCONSOLE, "Canteen empty. Visit resupply to refill.\n");
            Sound(p, "Player.UseDeny");
            return;
        }
        if (gpGlobals->curtime < supply.ready || gpGlobals->curtime < p->GetSpawnTime() + 0.7f) return;
        const float duration = WeaponAttribute(state.definition, "powerup_duration", 5.f);
        bool used = false;
        switch (sfm_tf_canteen.GetInt())
        {
        case 1: used = Grant(p, state, TF_COND_CRITBOOSTED, duration); break;
        case 2: used = Grant(p, state, TF_COND_INVULNERABLE, duration); break;
        case 3: used = Recall(p); break;
        case 4: Refill(p); used = true; break;
        case 5: used = UpgradeBuildings(p); break;
        }
        if (!used)
        {
            Sound(p, "Player.UseDeny");
            return;
        }
        ++supply.spent;
        supply.ready = gpGlobals->curtime + duration;
        ClientPrint(p, HUD_PRINTCONSOLE, UTIL_VarArgs("Canteen charges remaining: %d/%d\n",
                    capacity - supply.spent, capacity));
        Pulse(p, p->GetAbsOrigin() + Vector(0, 0, 6), 100.f);
        Sound(p, "Item.Materialize");
    }

    void SpellBurst(CTFPlayer *p, int spell, const Vector &pos)
    {
        const float radius = spell == BlastJump ? 100.f : spell == Monoculus ? 146.f :
            spell == Heal || spell == Bats ? 250.f : 200.f;
        Pulse(p, pos, radius);
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            CTFPlayer *other = ToTFPlayer(UTIL_PlayerByIndex(i));
            if (!other || other == p || !other->IsAlive()) continue;
            Vector dir = other->WorldSpaceCenter() - pos;
            if (dir.LengthSqr() > radius * radius) continue;
            trace_t tr;
            UTIL_TraceLine(pos, other->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
            if (tr.DidHit()) continue;
            if (other->GetTeamNumber() == p->GetTeamNumber())
            {
                if (spell == Heal)
                {
                    other->TakeHealth(50, DMG_GENERIC);
                    if (!other->HasTheFlag() && !other->m_Shared.InCond(TF_COND_INVULNERABLE))
                        other->m_Shared.AddCond(TF_COND_INVULNERABLE, 1.f);
                }
                continue;
            }
            if (other->m_Shared.InCond(TF_COND_INVULNERABLE)) continue;
            VectorNormalize(dir);
            if (spell == Heal || spell == BlastJump || spell == Bats)
            {
                Vector impulse = dir * (spell == BlastJump ? 800.f : 300.f);
                if (spell == Bats)
                {
                    other->m_Shared.StunPlayerMovement(0.5f, 0.5f);
                    impulse = dir * 200.f + Vector(0, 0, 800);
                }
                other->SetGroundEntity(nullptr);
                other->ApplyAbsVelocityImpulse(impulse);
            }
            if (spell == Heal) continue;
            const float damage = spell == Fireball ? 100.f : spell == Bats ? 40.f :
                spell == BlastJump ? 20.f : spell == Monoculus ? 50.f : 80.f;
            CTakeDamageInfo info(p, p, damage, (spell == Fireball ? DMG_BURN : DMG_BLAST) | DMG_PREVENT_PHYSICS_FORCE);
            info.SetDamagePosition(pos);
            other->TakeDamage(info);
            if (spell == Fireball && other->IsAlive() && other->GetWaterLevel() < WL_Waist)
                other->m_Shared.Burn(p, nullptr);
        }
    }

    void ScatterPumpkins(CTFPlayer *p, ActionState &state, const Vector &pos)
    {
        // The SDK splits a MIRV into six projectiles. Use the staggered fuses
        // directly here so no persistent, damageable Halloween mines remain.
        static const Vector offsets[] = {
            Vector(75, 110, 400), Vector(75, -110, 400), Vector(-75, 110, 400),
            Vector(-75, -110, 400), Vector(135, 0, 400), Vector(-135, 0, 400)
        };
        for (int i = 0; i < ARRAYSIZE(state.pumpkins); ++i)
        {
            Flight &bomb = state.pumpkins[i];
            bomb.pos = pos;
            bomb.velocity = offsets[i];
            bomb.expires = gpGlobals->curtime + 2.f + 0.05f * i;
            bomb.visual = Visual(p, pos, pumpkinModel);
            if (pumpkinModel && bomb.visual.Get())
            {
                auto *prop = bomb.visual->GetBaseAnimating();
                if (prop)
                {
                    prop->SetModelScale(0.6f);
                    prop->m_nSkin = p->GetTeamNumber() == TF_TEAM_BLUE ? 2 : 1;
                }
            }
        }
        state.ready = gpGlobals->curtime + 2.25f;
    }

    bool FitsPlayer(CTFPlayer *p, const Vector &pos)
    {
        trace_t tr;
        UTIL_TraceHull(pos, pos, p->GetPlayerMins(), p->GetPlayerMaxs(), MASK_PLAYERSOLID,
                       p, COLLISION_GROUP_PLAYER_MOVEMENT, &tr);
        return !tr.DidHit();
    }

    void TransposePlayer(CTFPlayer *p, ActionState &state, const trace_t &tr)
    {
        // Try the impact side, then the most recent clear spot on the arc.
        // Trace the offset too, so a thin wall cannot put us across a corner.
        Vector dest = tr.endpos + tr.plane.normal * 50.f;
        trace_t path;
        UTIL_TraceLine(tr.endpos, dest, MASK_PLAYERSOLID, p, COLLISION_GROUP_PLAYER_MOVEMENT, &path);
        if (path.DidHit() || !FitsPlayer(p, dest))
        {
            if (!state.hasLanding || !FitsPlayer(p, state.landing))
            {
                Sound(p, "Player.UseDeny");
                return;
            }
            dest = state.landing;
        }
        Pulse(p, p->WorldSpaceCenter(), 80.f);
        p->SetGroundEntity(nullptr);
        p->Teleport(&dest, nullptr, &vec3_origin);
        p->TakeHealth(30, DMG_GENERIC);
        Sound(p, "Building_Teleporter.Receive");
        Pulse(p, p->WorldSpaceCenter(), 80.f);
    }

    void EndTiny(CTFPlayer *p, TinyEffect &tiny)
    {
        if (!tiny.until) return;
        // Respect an independent model or speed change during the spell.
        if (p->GetModelScale() == tiny.scale * 0.5f)
            p->SetModelScale(tiny.scale, 0.f, p->GetModelScaleType());
        if (tiny.boostedSpeed && p->MaxSpeed() == tiny.boostedSpeed)
            p->TeamFortress_SetSpeed();
        tiny = TinyEffect{};
    }

    void TinyWeaponTick(CTFPlayer *p, TinyEffect &tiny)
    {
        // The SDK supplies two temporary 0.5 multipliers. Only shorten a
        // newly observed shot or the linked timers set by SetReloadTimer.
        // Leave deploy, secondary attacks and equipment meters alone.
        CTFWeaponBase *w = p->GetActiveTFWeapon();
        const bool sameWeapon = tiny.weapon.Get() == w;
        tiny.weapon = w;
        if (!w) return;
        const int index = w->GetPrimaryAmmoType();
        const int ammo = w->Clip1() >= 0 ? w->Clip1() :
            (index > TF_AMMO_DUMMY && index < TF_AMMO_COUNT ? p->GetAmmoCount(index) : 0);
        const float now = gpGlobals->curtime;
        const float next = w->m_flNextPrimaryAttack;
        if (sameWeapon && next > now && next > tiny.lastAttack)
        {
            const bool reload = (w->m_bInReload || w->m_bReloadsSingly) &&
                p->GetNextAttack() == next && w->m_flTimeWeaponIdle == next;
            if (reload || ammo < tiny.ammo)
            {
                const float shortened = now + MAX(0.f, (next - now - gpGlobals->interval_per_tick) * 0.5f);
                w->m_flNextPrimaryAttack = shortened;
                if (reload)
                {
                    w->m_flTimeWeaponIdle = shortened;
                    p->SetNextAttack(shortened);
                }
            }
        }
        tiny.ammo = ammo;
        tiny.lastAttack = w->m_flNextPrimaryAttack;
    }

    void TinyTick(CTFPlayer *p, TinyEffect &tiny)
    {
        if (!tiny.until) return;
        if (gpGlobals->curtime >= tiny.until)
        {
            EndTiny(p, tiny);
            return;
        }
        const float speed = p->MaxSpeed();
        if (speed > 1.f && speed != tiny.boostedSpeed)
        {
            tiny.boostedSpeed = speed + MIN(105.f, speed * 0.4f);
            p->SetMaxSpeed(tiny.boostedSpeed);
        }
        // ItemPostFrame runs after movement. Boost the normal takeoff and
        // permit subsequent jump presses even for classes without AirDash.
        const bool airborne = !p->GetGroundEntity();
        if (airborne && (p->m_afButtonPressed & IN_JUMP) && p->GetMoveType() == MOVETYPE_WALK &&
            p->GetWaterLevel() < WL_Waist && !p->m_Shared.InCond(TF_COND_TAUNTING) && speed > 1.f)
        {
            Vector v = p->GetAbsVelocity();
            if (tiny.airborne)
            {
                Vector forward, right;
                AngleVectors(QAngle(0, p->EyeAngles().y, 0), &forward, &right, nullptr);
                const int keys = p->m_nButtons;
                const int forwardMove = ((keys & IN_FORWARD) != 0) - ((keys & IN_BACK) != 0);
                const int sideMove = ((keys & IN_MOVERIGHT) != 0) - ((keys & IN_MOVELEFT) != 0);
                Vector wish = forward * forwardMove + right * sideMove;
                if (VectorNormalize(wish) > 0.f) v = wish * p->MaxSpeed();
                p->DoAnimationEvent(PLAYERANIMEVENT_DOUBLEJUMP);
            }
            v.z = 1.5f * 268.32816f * JumpMultiplier(p);
            p->SetAbsVelocity(v);
        }
        tiny.airborne = airborne;
        TinyWeaponTick(p, tiny);
    }

    void BeginTiny(CTFPlayer *p, TinyEffect &tiny)
    {
        if (!tiny.until)
        {
            // Keep the legacy movement hull unchanged. No unsticking or
            // forced teleport is needed when returning to full size.
            tiny.scale = p->GetModelScale();
            p->SetModelScale(tiny.scale * 0.5f, 0.f, p->GetModelScaleType());
            tiny.airborne = !p->GetGroundEntity();
            TinyWeaponTick(p, tiny);
        }
        tiny.until = gpGlobals->curtime + 20.f;
        p->TakeHealth(100, DMG_GENERIC);
        Pulse(p, p->GetAbsOrigin() + Vector(0, 0, 4), 80.f);
    }

    void SpellBeam(CTFPlayer *p, const Vector &from, const Vector &to, float noise)
    {
        if (!te || beamIndex <= 0) return;
        CPVSFilter filter(from);
        filter.AddRecipientsByPVS(to);
        const bool blue = p->GetTeamNumber() == TF_TEAM_BLUE;
        te->BeamPoints(filter, 0, &from, &to, beamIndex, 0, 0, 0, 0.12f, 4.f, 1.f, 0, noise,
                       blue ? 110 : 255, blue ? 210 : 115, blue ? 255 : 70, 235, 0);
    }

    CTFPlayer *VisibleEnemy(CTFPlayer *p, const Vector &from, int index, float range, bool detectHidden)
    {
        CTFPlayer *target = ToTFPlayer(UTIL_PlayerByIndex(index));
        if (!target || !target->IsAlive() || target->IsObserver() || target->GetTeamNumber() == p->GetTeamNumber() ||
            target->m_Shared.InCond(TF_COND_INVULNERABLE) || from.DistToSqr(target->WorldSpaceCenter()) > range * range)
            return nullptr;
        if (!detectHidden && (target->m_Shared.InCond(TF_COND_STEALTHED) ||
            (target->m_Shared.InCond(TF_COND_DISGUISED) && target->m_Shared.GetDisguiseTeam() == p->GetTeamNumber())))
            return nullptr;
        trace_t tr;
        UTIL_TraceLine(from, target->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
        return tr.DidHit() ? nullptr : target;
    }

    void OrbTick(CTFPlayer *p, RareSpells &rare)
    {
        Flight &orb = rare.orb;
        if (!orb.expires) return;
        const float now = gpGlobals->curtime;
        const bool finish = now >= orb.expires;
        if (!finish)
        {
            trace_t tr;
            if (!Advance(p, orb, 4.f, false, tr, MASK_SOLID_BRUSHONLY)) return;
            if (tr.DidHit())
            {
                orb.velocity -= tr.plane.normal * (1.5f * DotProduct(orb.velocity, tr.plane.normal));
                orb.pos += tr.plane.normal * 0.5f;
            }
        }
        const bool pull = !finish && now >= rare.nextPull;
        const bool zap = finish || now >= rare.nextZap;
        if (!pull && !zap) return;
        int hits = 0;
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            CTFPlayer *enemy = VisibleEnemy(p, orb.pos, i, 200.f, true);
            if (!enemy) continue;
            if (pull)
            {
                Vector velocity = (orb.pos - enemy->GetAbsOrigin()) * 2.f;
                velocity.z += enemy->GetGroundEntity() ? 200.f : 50.f;
                enemy->SetGroundEntity(nullptr);
                enemy->SetAbsVelocity(velocity);
            }
            if (!zap || hits >= (finish ? 16 : 2)) continue;
            SpellBeam(p, orb.pos, enemy->EyePosition(), 8.f);
            CTakeDamageInfo damage(p, p, 20.f, DMG_BURN | DMG_PREVENT_PHYSICS_FORCE);
            damage.SetDamagePosition(orb.pos);
            enemy->TakeDamage(damage);
            ++hits;
        }
        if (pull) rare.nextPull = now + 0.2f;
        if (zap)
        {
            rare.nextZap = now + RandomFloat(0.25f, 0.35f);
            if (hits) Sound(p, "TFPlayer.MedicChargedDeath");
            else
            {
                // Keep the orb legible in takes without an enemy actor.
                const Vector arc(RandomFloat(-60, 60), RandomFloat(-60, 60), -100.f);
                trace_t tr;
                UTIL_TraceLine(orb.pos, orb.pos + arc, MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
                SpellBeam(p, orb.pos, tr.endpos, 10.f);
            }
        }
        if (finish)
        {
            Pulse(p, orb.pos, 200.f);
            Sound(orb.visual.Get() ? orb.visual.Get() : p, "Halloween.spell_lightning_impact");
            orb.Clear();
        }
    }

    // The shower and the summoned eye fire independently of the held gun.
    // Sweep and expire their rounds here, without creating weapon launchers.
    void RoundTick(CTFPlayer *p, Flight &round, int spell)
    {
        if (!round.expires) return;
        const float now = gpGlobals->curtime;
        if (now >= round.expires)
        {
            round.Clear();
            return;
        }
        trace_t tr;
        if (!Advance(p, round, 3.f, false, tr)) return;
        if (tr.DidHit())
        {
            if (round.visual.Get()) Sound(round.visual.Get(), spell == Fireball ?
                "Halloween.spell_fireball_impact" : "Weapon_RPG.Explode");
            SpellBurst(p, spell, tr.endpos + tr.plane.normal);
            round.Clear();
        }
        else if (now >= round.nextTrail)
        {
            SpellBeam(p, round.pos, round.pos - round.velocity * 0.06f, 0.f);
            round.nextTrail = now + 0.065f;
        }
    }

    void ShowerTick(CTFPlayer *p, RareSpells &rare)
    {
        const float now = gpGlobals->curtime;
        for (Flight &meteor : rare.meteors) RoundTick(p, meteor, Fireball);
        if (now >= rare.showerEnd || now < rare.nextMeteor) return;
        rare.nextMeteor = now + 0.2f;
        int count = RandomInt(1, 2);
        for (Flight &meteor : rare.meteors)
        {
            if (meteor.expires) continue;
            const float angle = RandomFloat(0, 2.f * M_PI);
            Vector offset = Vector(cosf(angle), sinf(angle), 0) * RandomFloat(-200.f, 200.f);
            offset.z = rare.ceiling ? -RandomFloat(45.f, 60.f) : RandomFloat(400.f, 500.f);
            // Pull the emission point inside the map, including low outdoor
            // skyboxes. Ceiling impacts emit below the contact instead.
            const Vector hull(4, 4, 4);
            trace_t tr;
            UTIL_TraceHull(rare.showerOrigin, rare.showerOrigin + offset, -hull, hull,
                           MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
            if (tr.startsolid || tr.fraction < 0.04f) break;
            meteor.pos = tr.endpos;
            meteor.velocity.Init(RandomFloat(-75, 75), RandomFloat(-75, 75), -700.f);
            meteor.expires = now + 1.6f;
            meteor.visual = Visual(p, meteor.pos, nullptr, 1.6f);
            if (!--count) break;
        }
    }

    CTFPlayer *ClosestEnemy(CTFPlayer *p, const Vector &origin, float range)
    {
        CTFPlayer *best = nullptr;
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            if (auto *enemy = VisibleEnemy(p, origin, i, range, false))
            {
                best = enemy;
                range = (enemy->WorldSpaceCenter() - origin).Length();
            }
        }
        return best;
    }

    float PlaySequence(CBaseAnimating *model, int sequence, bool restart = false)
    {
        if (!model || sequence < 0 || !model->GetModelPtr()) return 0.f;
        if (restart || model->GetSequence() != sequence)
        {
            model->ResetSequence(sequence);
            model->SetCycle(0.f);
            model->SetPlaybackRate(1.f);
        }
        return model->SequenceDuration(sequence);
    }

    void SummonEye(CTFPlayer *p, RareSpells &rare, const Vector &pos, const Vector &normal)
    {
        // The SDK eye has a 100-unit box. Leave a little margin around it.
        const Vector hull(55, 55, 55);
        const Vector start = pos + normal * (55.f * (fabsf(normal.x) + fabsf(normal.y) + fabsf(normal.z)));
        trace_t tr;
        UTIL_TraceLine(pos, start, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
        if (tr.DidHit()) return;
        UTIL_TraceHull(start, start + Vector(0, 0, 200), -hull, hull, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
        if (tr.startsolid)
        {
            Sound(p, "Player.UseDeny");
            return;
        }
        Summon &eye = rare.eye;
        eye.Clear();
        rare.volley = 0;
        eye.pos = tr.endpos;
        eye.visual = Visual(p, eye.pos, eyeModel ? eyeModel : eyeRocketModel, eyeModel ? 1.f : 4.f, true);
        if (!eye.visual.Get()) return;
        const float now = gpGlobals->curtime;
        eye.until = now + 8.f;
        eye.nextAttack = now + 0.5f;
        if (auto *model = eye.visual->GetBaseAnimating())
        {
            if (eyeModel)
            {
                model->m_nSkin = p->GetTeamNumber() == TF_TEAM_RED ? 2 : 3;
                eye.idle = model->LookupSequence("lookaround3");
                eye.animationEnd = now + PlaySequence(model, model->LookupSequence("teleport_in"));
                eye.nextAttack = MAX(eye.nextAttack, eye.animationEnd);
            }
        }
        Pulse(p, eye.pos, 140.f);
        Sound(eye.visual.Get(), "Halloween.spell_spawn_boss");
    }

    void EyeTick(CTFPlayer *p, RareSpells &rare)
    {
        for (Flight &rocket : rare.rockets) RoundTick(p, rocket, Monoculus);
        Summon &eye = rare.eye;
        if (!eye.visual.Get()) return;
        const float now = gpGlobals->curtime;
        if (now >= eye.until)
        {
            Pulse(p, eye.pos, 140.f);
            Sound(eye.visual.Get(), "Halloween.spell_spawn_boss_disappear");
            eye.Clear();
            return;
        }
        const Vector origin = eye.pos + Vector(0, 0, 4.f * sinf((eye.until - now) * 3.f));
        eye.visual->SetAbsOrigin(origin);
        auto *model = eye.visual->GetBaseAnimating();
        // Spell MONOCULUS is always enraged, doubling the normal 750 range.
        auto *enemy = ClosestEnemy(p, origin, 1500.f);
        Vector direction = (enemy ? enemy->WorldSpaceCenter() : p->EyePosition()) - origin;
        if (enemy) direction += enemy->GetAbsVelocity() * (direction.Length() / 1100.f);
        VectorNormalize(direction);
        QAngle angles;
        VectorAngles(direction, angles);
        eye.visual->SetAbsAngles(angles);
        if (!enemy) rare.volley = 0;
        if (enemy && now >= eye.nextAttack)
        {
            if (!rare.volley)
            {
                rare.volley = 3;
                eye.nextAttack = now + 0.25f;
                if (model && eyeModel)
                    eye.animationEnd = now + PlaySequence(model, model->LookupSequence("firing3"), true);
            }
            else
            {
                for (Flight &rocket : rare.rockets)
                {
                    if (rocket.expires) continue;
                    rocket.pos = origin;
                    rocket.velocity = direction * 1100.f;
                    rocket.expires = now + 2.f;
                    rocket.visual = Visual(p, origin, eyeRocketModel);
                    if (rocket.visual.Get()) rocket.visual->SetAbsAngles(angles);
                    Sound(eye.visual.Get(), "Weapon_RPG.SingleCrit");
                    break;
                }
                eye.nextAttack = now + (--rare.volley ? 0.3f : 1.2f);
            }
        }
        if (model)
        {
            if (now >= eye.animationEnd) PlaySequence(model, eye.idle, model->IsSequenceFinished());
            model->StudioFrameAdvance();
        }
    }

    void ScatterSkulls(CTFPlayer *p, RareSpells &rare, const Vector &pos)
    {
        const Vector size(4, 4, 4);
        for (Flight &skull : rare.skulls)
        {
            skull.Clear();
            const Vector offset(RandomFloat(-32, 32), RandomFloat(-32, 32), 16);
            trace_t tr;
            UTIL_TraceHull(pos, pos + offset, -size, size, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
            if (tr.startsolid) continue;
            skull.pos = tr.endpos;
            skull.velocity.Init(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
            VectorNormalize(skull.velocity);
            skull.velocity.z = RandomFloat(1.f, 1.6f);
            skull.velocity *= RandomFloat(250.f, 300.f);
            skull.expires = gpGlobals->curtime + RandomFloat(2.f, 2.5f);
            skull.visual = Visual(p, skull.pos, skullModel);
        }
    }

    // Follow the ground in short, hull-tested steps. Reject steep slopes,
    // blocked passages and ledges instead of relying on a Halloween nav mesh.
    bool SkeletonStep(CTFPlayer *p, Vector &pos, const Vector &step, bool spawning)
    {
        const Vector mins(-13, -13, 0), maxs(13, 13, 74);
        const Vector up(0, 0, 18);
        trace_t tr;
        UTIL_TraceHull(pos, pos + up, mins, maxs, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
        if (tr.startsolid) return false;
        const Vector top = tr.endpos;
        UTIL_TraceHull(top, top + step, mins, maxs, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
        if (tr.DidHit()) return false;
        UTIL_TraceHull(top + step, pos + step - Vector(0, 0, spawning ? 256.f : 32.f),
                       mins, maxs, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
        if (tr.startsolid || !tr.DidHit() || tr.plane.normal.z < 0.7f || (tr.surface.flags & SURF_SKY) ||
            (tr.m_pEnt && tr.m_pEnt->IsPlayer())) return false;
        pos = tr.endpos;
        return true;
    }

    void RaiseSkeleton(CTFPlayer *p, Summon &actor, Vector pos, int index)
    {
        if (!SkeletonStep(p, pos, vec3_origin, true)) return;
        actor.Clear();
        actor.pos = pos;
        actor.until = gpGlobals->curtime + 30.f;
        if (skeletonModel) actor.visual = Visual(p, pos, skeletonModel, 1.f, true);
        auto *model = actor.visual.Get() ? actor.visual->GetBaseAnimatingOverlay() : nullptr;
        if (model && model->GetModelPtr() && model->GetModelPtr()->SequencesAvailable())
        {
            actor.idle = model->LookupSequence("stand_MELEE");
            actor.run = model->LookupSequence("run_MELEE");
            actor.swing = model->LookupSequence("MELEE_swing");
            actor.stride = model->LookupPoseParameter("move_x");
        }
        // The base skeleton only contains a reference pose and ragdoll. The
        // playable sequences come from separate skeleton and Sniper models.
        if (model && actor.idle > 0 && actor.run > 0)
        {
            model->m_nSkin = p->GetTeamNumber() == TF_TEAM_BLUE ? 1 : 0;
            const int spawn = model->LookupSequence(UTIL_VarArgs("spawn0%d", index + 1));
            actor.animationEnd = gpGlobals->curtime + PlaySequence(model, spawn);
        }
        else
        {
            if (actor.visual.Get()) UTIL_Remove(actor.visual.Get());
            actor.visual = Visual(p, pos + Vector(0, 0, 56), skullModel, 1.5f);
            if (!actor.visual.Get()) return;
        }
        Pulse(p, pos + Vector(0, 0, 4), 70.f);
        Sound(actor.visual.Get(), "Cleaver.ImpactFlesh");
    }

    void SkeletonTick(CTFPlayer *p, Summon &actor)
    {
        if (!actor.visual.Get()) return;
        const float now = gpGlobals->curtime;
        if (now >= actor.until)
        {
            Pulse(p, actor.pos + Vector(0, 0, 4), 60.f);
            actor.Clear();
            return;
        }
        auto *model = actor.visual->GetBaseAnimatingOverlay();
        const Vector center = actor.pos + Vector(0, 0, 36);
        CTFPlayer *enemy = ClosestEnemy(p, center, 1000.f);
        Vector dir = (enemy ? enemy->WorldSpaceCenter() : p->WorldSpaceCenter()) - center;
        const float distance = dir.Length();
        dir.z = 0;
        VectorNormalize(dir);
        QAngle angles;
        VectorAngles(dir, angles);
        actor.visual->SetAbsAngles(angles);
        if (now >= actor.animationEnd)
        {
            bool moving = false;
            if (enemy && distance > 50.f)
            {
                const Vector step = dir * MIN(300.f * gpGlobals->frametime, distance - 45.f);
                moving = SkeletonStep(p, actor.pos, step, false);
                if (moving)
                    actor.visual->SetAbsOrigin(model ? actor.pos : actor.pos + Vector(0, 0, 56));
            }
            if (model)
            {
                PlaySequence(model, moving ? actor.run : actor.idle);
                if (actor.stride >= 0) model->SetPoseParameter(actor.stride, moving ? 1.f : 0.f);
            }
            if (enemy && distance <= 50.f && now >= actor.nextAttack)
            {
                actor.nextAttack = now + RandomFloat(0.8f, 1.2f);
                if (model && actor.swing > 0) model->AddGestureSequence(actor.swing);
                CTakeDamageInfo slash(actor.visual.Get(), p, 30.f, DMG_SLASH);
                slash.SetDamagePosition(enemy->WorldSpaceCenter());
                enemy->TakeDamage(slash);
            }
        }
        if (model) model->StudioFrameAdvance();
    }

    void HordeTick(CTFPlayer *p, RareSpells &rare)
    {
        for (int i = 0; i < ARRAYSIZE(rare.skulls); ++i)
        {
            Flight &skull = rare.skulls[i];
            if (skull.expires)
            {
                const float left = skull.expires - gpGlobals->curtime;
                if (left <= 0.f)
                {
                    RaiseSkeleton(p, rare.skeletons[i], skull.pos, i);
                    skull.Clear();
                }
                else
                {
                    trace_t tr;
                    if (Advance(p, skull, 4.f, true, tr, MASK_PLAYERSOLID) && tr.DidHit())
                        Bounce(skull, tr, 0.35f);
                    if (skull.visual.Get()) skull.visual->SetAbsAngles(QAngle(300 * left, 300 * left, 100 * left));
                }
            }
            SkeletonTick(p, rare.skeletons[i]);
        }
    }

    void SpellImpact(CTFPlayer *p, ActionState &state, const trace_t &tr)
    {
        Flight &shot = state.shot;
        const Vector pos = tr.endpos + tr.plane.normal;
        CBaseEntity *source = shot.visual.Get() ? shot.visual.Get() : p;
        if (state.spell == Transpose)
            TransposePlayer(p, state, tr);
        else if (state.spell == Pumpkins)
        {
            Sound(source, "Halloween.spell_mirv_explode_primary");
            ScatterPumpkins(p, state, pos);
        }
        else if (state.spell == MeteorShower)
        {
            Sound(source, "Halloween.spell_meteor_impact");
            Pulse(p, pos, 200.f);
            state.rare.showerOrigin = pos;
            state.rare.ceiling = tr.plane.normal.z <= -0.6f;
            state.rare.nextMeteor = gpGlobals->curtime;
            state.rare.showerEnd = gpGlobals->curtime + 4.f;
        }
        else if (state.spell == Monoculus)
            SummonEye(p, state.rare, pos, tr.plane.normal);
        else if (state.spell == SkeletonHorde)
        {
            Sound(source, "Halloween.spell_skeleton_horde_rise");
            Pulse(p, pos, 100.f);
            ScatterSkulls(p, state.rare, pos);
        }
        else
        {
            Sound(source, state.spell == Bats ? "Halloween.spell_bat_impact" : "Halloween.spell_fireball_impact");
            SpellBurst(p, state.spell, pos);
        }
        shot.Clear();
    }

    void Cast(CTFPlayer *p, ActionState &state)
    {
        const int spell = sfm_tf_spell.GetInt();
        if (spell < Fireball || spell > SkeletonHorde) return;
        if (spell == Minify)
            BeginTiny(p, state.rare.tiny);
        else if (spell == Heal)
        {
            p->TakeHealth(50, DMG_GENERIC);
            Grant(p, state, TF_COND_INVULNERABLE, 1.f);
            state.nextHeal = gpGlobals->curtime + 0.1f;
            state.healUntil = gpGlobals->curtime + 3.f;
            SpellBurst(p, spell, p->GetAbsOrigin() + Vector(0, 0, 4));
        }
        else if (spell == BlastJump)
        {
            Vector v = p->GetAbsVelocity();
            v.z = MAX(0.f, v.z) + 800.f;
            p->SetGroundEntity(nullptr);
            p->SetAbsVelocity(v);
            p->TakeHealth(25, DMG_GENERIC);
            SpellBurst(p, spell, p->GetAbsOrigin() + Vector(0, 0, 4));
        }
        else if (spell == Stealth)
        {
            if (p->HasTheFlag() || !Grant(p, state, TF_COND_STEALTHED, 8.f)) return;
            p->TakeHealth(40, DMG_GENERIC);
        }
        else
        {
            Vector forward, right, up;
            AngleVectors(p->EyeAngles(), &forward, &right, &up);
            const Vector start = p->Weapon_ShootPosition() + forward * 3.f + right * 7.f - up * 9.f;
            const Vector size(8, 8, 8);
            trace_t tr;
            UTIL_TraceHull(p->EyePosition(), start, -size, size, MASK_PLAYERSOLID, p, COLLISION_GROUP_NONE, &tr);
            if (tr.startsolid) return;
            Flight &shot = spell == LightningOrb ? state.rare.orb : state.shot;
            shot.Clear();
            shot.pos = tr.endpos;
            shot.velocity = forward * 1000.f + up * 200.f;
            shot.expires = gpGlobals->curtime + 5.f;
            if (spell == LightningOrb)
            {
                shot.velocity = forward * (0.4f * shot.velocity.Length());
                shot.visual = Visual(p, shot.pos, nullptr, 2.f);
                state.rare.nextZap = gpGlobals->curtime + 0.25f;
                state.rare.nextPull = gpGlobals->curtime + 0.2f;
            }
            else
            {
                state.spell = spell;
                state.hasLanding = false;
                if (spell == Fireball) shot.velocity = forward * shot.velocity.Length();
                const bool skull = spell == Monoculus || spell == SkeletonHorde;
                shot.visual = Visual(p, shot.pos, skull ? skullModel : nullptr, spell == Monoculus ? 1.5f : 1.f);
            }
        }
        p->DoAnimationEvent(PLAYERANIMEVENT_ATTACK_PRIMARY);
        Sound(p, castSounds[spell]);
        state.ready = gpGlobals->curtime + 0.5f;
    }

    void BookTick(CTFPlayer *p, ActionState &state, bool pressed)
    {
        const float now = gpGlobals->curtime;
        TinyTick(p, state.rare.tiny);
        OrbTick(p, state.rare);
        ShowerTick(p, state.rare);
        EyeTick(p, state.rare);
        HordeTick(p, state.rare);
        if (state.healUntil && state.nextHeal <= state.healUntil && now >= state.nextHeal)
        {
            state.nextHeal += 0.1f;
            const int room = p->m_Shared.GetMaxBuffedHealth() - p->GetHealth();
            if (room > 0) p->TakeHealth(MIN(3, room), DMG_IGNORE_MAXHEALTH);
        }
        for (Flight &bomb : state.pumpkins)
        {
            if (!bomb.expires) continue;
            if (now >= bomb.expires)
            {
                if (bomb.visual.Get()) Sound(bomb.visual.Get(), "Halloween.spell_mirv_explode_secondary");
                SpellBurst(p, Pumpkins, bomb.pos);
                bomb.Clear();
                continue;
            }
            trace_t tr;
            if (Advance(p, bomb, 4.f, true, tr) && tr.DidHit()) Bounce(bomb, tr, 0.35f);
        }
        Flight &shot = state.shot;
        if (shot.expires)
        {
            trace_t tr;
            if (now >= shot.expires) shot.Clear();
            else if (Advance(p, shot, 4.f, state.spell != Fireball, tr,
                             state.spell == Transpose ? MASK_PLAYERSOLID : MASK_SOLID))
            {
                if (tr.DidHit()) SpellImpact(p, state, tr);
                else if (state.spell == Transpose && FitsPlayer(p, shot.pos))
                {
                    state.landing = shot.pos;
                    state.hasLanding = true;
                }
            }
        }
        if (pressed && !shot.expires && state.ready <= now && p->CanAttack()) Cast(p, state);
    }
}

void PrecacheActions()
{
    hookModel = OptionalModel(SFM_TF2_MODEL_PREFIX "weapons/c_models/c_grapple_proj/c_grapple_proj.mdl");
    jackModel = OptionalModel(SFM_TF2_MODEL_PREFIX "passtime/ball/passtime_ball.mdl");
    pumpkinModel = OptionalModel(SFM_TF2_MODEL_PREFIX "props_halloween/pumpkin_explode_teamcolor.mdl");
    skullModel = OptionalModel(SFM_TF2_MODEL_PREFIX "props_mvm/mvm_human_skull_collide.mdl");
    skeletonModel = OptionalModel(SFM_TF2_MODEL_PREFIX "bots/skeleton_sniper/skeleton_sniper.mdl");
    eyeModel = OptionalModel(SFM_TF2_MODEL_PREFIX "props_halloween/halloween_demoeye.mdl");
    eyeRocketModel = OptionalModel(SFM_TF2_MODEL_PREFIX "props_halloween/eyeball_projectile.mdl");
    glowMaterial = OptionalSprite("sprites/light_glow02_add.vmt");
    if (!glowMaterial) glowMaterial = OptionalSprite("sprites/glow01.vmt");
    beamMaterial = OptionalSprite("sprites/laserbeam.vmt");
    beamIndex = beamMaterial ? modelinfo->GetModelIndex(beamMaterial) : 0;

    const char *const effects[] = {
        "WeaponGrapplingHook.Shoot", "WeaponGrapplingHook.ImpactDefault", "WeaponGrapplingHook.ImpactFlesh",
        "Passtime.Throw", "Passtime.BallGet", "Passtime.BallSmack", "Passtime.TargetLock", "Halloween.spell_fireball_impact",
        "Halloween.spell_bat_impact", "Halloween.spell_mirv_explode_primary", "Halloween.spell_mirv_explode_secondary",
        "Player.UseDeny", "Building_Teleporter.Receive", "Item.Materialize",
        "Halloween.spell_lightning_impact", "TFPlayer.MedicChargedDeath", "Halloween.spell_meteor_impact",
        "Halloween.spell_spawn_boss", "Halloween.spell_spawn_boss_disappear", "Weapon_RPG.SingleCrit",
        "Weapon_RPG.Explode", "Halloween.spell_skeleton_horde_rise", "Cleaver.ImpactFlesh"
    };
    auto precacheSound = [](const char *name) {
        if (soundemitterbase && soundemitterbase->GetSoundIndex(name) != soundemitterbase->InvalidIndex())
            CBaseEntity::PrecacheScriptSound(name);
    };
    for (const char *name : effects) precacheSound(name);
    for (const char *name : castSounds) precacheSound(name);
}

void ActionResupply(CTFPlayer *p)
{
    if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS) return;
    ActionStopBleeding(p);
    CanteenSupply &supply = actions.supplies[p->entindex()];
    if (supply.spent && supply.owner.Get() == p)
        ClientPrint(p, HUD_PRINTCONSOLE, "Canteen refilled at resupply.\n");
    supply = CanteenSupply{};
}

bool ActionStopBleeding(CTFPlayer *victim)
{
    if (!victim) return false;
    bool removed = false;
    for (ActionState &state : actions.players)
    {
        if (!state.latched || state.nextBleed < 0 || state.target.Get() != victim) continue;
        state.nextBleed = -1;
        removed = true;
    }
    return removed;
}

bool ActionHookedToPlayer(CTFPlayer *p)
{
    const ActionState *hook = LatchedHook(p);
    return hook && hook->target.Get();
}

bool ActionBlocksBackstab(CTFPlayer *attacker, CTFPlayer *victim)
{
    if (!attacker || !victim) return false;
    if (ActionHookedToPlayer(attacker)) return true;
    for (const ActionState &state : actions.players)
        if (state.latched && state.target.Get() == attacker && LatchedHook(state.owner.Get()))
            return true;
    return LatchedHook(victim) && !victim->GetGroundEntity() && victim->GetAbsVelocity().LengthSqr() > 400.f * 400.f;
}

bool ActionPreventFallDamage(CTFPlayer *p)
{
    if (!sfm_tf_grapple_safe_fall.GetBool() || !p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS)
        return false;
    const ActionState &state = actions.players[p->entindex()];
    return state.owner.Get() == p && state.safeFall;
}

void ActionReset(CTFPlayer *p)
{
    if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS) return;
    ActionState &state = actions.players[p->entindex()];
    ClearShot(state);
    for (Flight &bomb : state.pumpkins) bomb.Clear();
    state.rare.orb.Clear();
    state.rare.eye.Clear();
    for (Flight &meteor : state.rare.meteors) meteor.Clear();
    for (Flight &rocket : state.rare.rockets) rocket.Clear();
    for (Flight &skull : state.rare.skulls) skull.Clear();
    for (Summon &actor : state.rare.skeletons) actor.Clear();
    if (state.owner.Get() == p)
    {
        EndTiny(p, state.rare.tiny);
        // A medigun or another weapon may have replaced a temporary buff.
        // Only cancel timers that still match our grant, allowing one tick.
        for (int i = 0; i < TF_COND_LAST; ++i)
        {
            if (!state.granted[i]) continue;
            const float left = p->m_Shared.GetConditionDuration(i);
            if (left > 0 && fabsf(gpGlobals->curtime + left - state.granted[i]) <= gpGlobals->interval_per_tick + 0.001f)
                p->m_Shared.RemoveCond(i);
        }
    }
    state = ActionState{};
}

void ActionTick(CTFPlayer *p, int definition, bool held)
{
    if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS) return;
    ActionState &state = actions.players[p->entindex()];
    if (definition < 0 || !p->IsAlive() || p->IsObserver())
    {
        if (state.definition >= 0) ActionReset(p);
        return;
    }
    if (state.owner.Get() != p || state.definition != definition)
    {
        ActionReset(p);
        state.owner = p;
        state.definition = definition;
        state.action = IdentifyAction(definition);
    }
    const bool pressed = held && !state.held;
    switch (state.action)
    {
    case Action::Hook: HookTick(p, state, held); break;
    case Action::Jack: JackTick(p, state, held); break;
    case Action::Book: BookTick(p, state, pressed); break;
    case Action::Canteen:
        if (pressed && p->CanAttack()) UseCanteen(p, state);
        break;
    case Action::None: break;
    }
    state.held = held;
}
}
#endif
