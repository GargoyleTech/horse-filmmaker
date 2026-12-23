#include "cbase.h"
#include "weapon_runtime.h"
#include "hauling.h"
#include "engineer.h"
#include "igamesystem.h"
#include "tf_gamerules.h"
#include "tf_obj.h"
#include "tf_obj_dispenser.h"
#include "tf_obj_sentrygun.h"
#include "tf_obj_teleporter.h"
#include "tf_weapon_builder.h"
#include "triggers.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

#ifdef CreateEvent
#undef CreateEvent
#endif

namespace
{
    constexpr float PickupRange = 150.0f;
    constexpr float RescueMinimum = 250.0f;
    constexpr float RescueRange = 5500.0f;

    struct Carry
    {
        CHandle<CTFPlayer> owner;
        CHandle<CTFWeaponBuilder> builder;
        CHandle<CBaseObject> object;
        bool active = false;
        bool lifted = false;
        char damage = DAMAGE_NO;
        int health = 0;
    };

    struct Rebuild
    {
        CHandle<CBaseObject> object;
        float healthLimit = 0;
        float upgrades = 0;
    };

    bool LiveObject(CBaseObject *object)
    {
        return object && !object->IsMarkedForDeletion() && !object->IsDying() && object->GetHealth() > 0;
    }

    bool Transferring(CObjectTeleporter *pad)
    {
        return pad && pad->GetState() >= TELEPORTER_STATE_SENDING &&
            pad->GetState() <= TELEPORTER_STATE_RECEIVING_RELEASE;
    }

    void Sound(CBaseEntity *entity, const char *name)
    {
        CSoundParameters params;
        if (CBaseEntity::GetParametersForSound(name, params, nullptr)) entity->EmitSound(name);
    }

    void Notify(CTFPlayer *player, CBaseObject *object, const char *name)
    {
        if (auto *event = gameeventmanager->CreateEvent(name))
        {
            event->SetInt("userid", player->GetUserID());
            event->SetInt("object", object->ObjectType());
            event->SetInt("index", object->entindex());
            gameeventmanager->FireEvent(event, true);
        }
    }

    // SDK CTargetOnlyFilter ignores players and other objects but honors world
    // geometry and solid brush doors. The owner's list is at most four buildings.
    class PickupFilter : public CTraceFilterSimple
    {
        CBaseObject *target;
    public:
        PickupFilter(CTFPlayer *player, CBaseObject *object)
            : CTraceFilterSimple(player, COLLISION_GROUP_NONE), target(object) {}

        bool ShouldHitEntity(IHandleEntity *handle, int contents) override
        {
            CBaseEntity *entity = EntityFromEntityHandle(handle);
            if (entity == target) return true;
            return entity && entity->IsBSPModel() && entity->IsSolid() &&
                CTraceFilterSimple::ShouldHitEntity(handle, contents);
        }
    };

    CBaseObject *PickupTarget(CTFPlayer *player, float range)
    {
        Vector forward;
        AngleVectors(player->EyeAngles(), &forward);
        const Vector start = player->EyePosition();
        const Vector end = start + forward * range;
        CBaseObject *target = nullptr;
        float nearest = range * range;
        for (int i = 0; i < player->GetObjectCount(); ++i)
        {
            auto *object = player->GetObject(i);
            if (!LiveObject(object) || object->GetBuilder() != player ||
                object->GetTeamNumber() != player->GetTeamNumber()) continue;
            const float distance = player->GetAbsOrigin().DistToSqr(object->GetAbsOrigin());
            if (distance > nearest) continue;
            PickupFilter filter(player, object);
            trace_t trace;
            UTIL_TraceLine(start, end, MASK_SOLID | CONTENTS_HITBOX, &filter, &trace);
            if (trace.m_pEnt != object) continue;
            nearest = distance;
            target = object;
        }
        return target;
    }

    bool Compatible(CTFWeaponBase *weapon)
    {
        switch (weapon->GetWeaponID())
        {
        case TF_WEAPON_SHOTGUN_PRIMARY:
        case TF_WEAPON_PDA_ENGINEER_BUILD:
        case TF_WEAPON_PDA_ENGINEER_DESTROY:
            return true;
        case TF_WEAPON_PISTOL:
            return !SfmTf::IsItem(weapon, "tf_weapon_laser_pointer") &&
                !SfmTf::IsItem(weapon, "tf_weapon_mechanical_arm");
        case TF_WEAPON_WRENCH:
            return !SfmTf::Attr(weapon, "alt_fire_teleport_to_spawn") || !weapon->m_iSfmMode;
        default:
            return false;
        }
    }

    bool CanAct(CTFPlayer *player)
    {
        return player->IsAlive() && !player->IsObserver() && player->CanAttack() &&
            !player->m_Shared.InCond(TF_COND_TAUNTING) &&
            player->m_Shared.GetAmountMovementStunned() < 1.0f;
    }

    bool PickupAllowed(CTFPlayer *player)
    {
        if (!TFGameRules() || !CanAct(player)) return false;
        const auto state = TFGameRules()->State_Get();
        // The legacy round enum has no BETWEEN_RNDS. A solo SFM session
        // can stay in pregame while the player is free to build.
        if (state != GR_STATE_RND_RUNNING && state != GR_STATE_STALEMATE &&
            state != GR_STATE_PREGAME) return false;
        for (int i = 0; i < player->WeaponCount(); ++i)
        {
            auto *item = dynamic_cast<CTFWeaponBase *>(player->GetWeapon(i));
            if (SfmTf::Attr(item, "cannot_pick_up_buildings") &&
                (item == player->GetActiveWeapon() || !SfmTf::Attr(item, "provide_on_active"))) return false;
        }
        return true;
    }

    // The legacy dispenser owns a separate touch entity which is not parented.
    CBaseTrigger *DispenserTrigger(CBaseObject *object)
    {
        CBaseEntity *trigger = nullptr;
        while ((trigger = gEntList.FindEntityByClassname(trigger, "dispenser_touch_trigger")) != nullptr)
        {
            if (trigger->GetOwnerEntity() == object && !trigger->IsMarkedForDeletion())
                return dynamic_cast<CBaseTrigger *>(trigger);
        }
        return nullptr;
    }
}

// Granted access by CBaseObject and CObjectSentrygun in the modern profile.
// Reuse the placement bounds, construction fields and turret of the existing
// object. Its Spawn/StartBuilding/OnGoActive paths reset ammo and ownership.
struct CSfmHauling
{
    static bool CanLift(CBaseObject *object)
    {
        if (object->m_bWasMapPlaced || object->HasSapper() || object->IsDisabled() ||
            object->IsBuilding() || object->IsPlacing() || object->IsUpgrading() ||
            object->m_flUpgradeCompleteTime > gpGlobals->curtime ||
            object->IsSolidFlagSet(FSOLID_NOT_SOLID) || object->MustBeBuiltOnAttachmentPoint())
            return false;
        switch (object->ObjectType())
        {
        case OBJ_SENTRYGUN:
        case OBJ_DISPENSER:
            return true;
        case OBJ_TELEPORTER_ENTRANCE:
        case OBJ_TELEPORTER_EXIT:
        {
            auto *pad = dynamic_cast<CObjectTeleporter *>(object);
            return pad && !Transferring(pad) && !Transferring(pad->GetMatchingTeleporter());
        }
        default:
            return false;
        }
    }

    static void Lift(Carry &carry)
    {
        CBaseObject *object = carry.object.Get();
        auto *entity = static_cast<CBaseEntity *>(object);
        carry.damage = entity->m_takedamage;
        carry.health = object->GetHealth();
        entity->m_takedamage = DAMAGE_NO;
        object->SetDisabled(true);
        object->SetControlPanelsActive(false);
        if (auto *dispenser = dynamic_cast<CObjectDispenser *>(object))
        {
            dispenser->StopSound("Building_Dispenser.Idle");
            if (auto *trigger = DispenserTrigger(dispenser)) trigger->Disable();
            for (int i = dispenser->m_hHealingTargets.Count() - 1; i >= 0; --i)
                dispenser->StopHealing(dispenser->m_hHealingTargets[i].Get());
        }
        if (auto *control = SfmTf::EngineerSentry(object))
        {
            // Drop Wrangler control without losing assists used by Frontier Justice.
            control->shieldUntil = control->lockUntil = 0;
            control->lock = nullptr;
            control->target = nullptr;
            control->controlled = control->shellQueued = control->shells = control->rockets = false;
        }
        if (object->GetMoveParent()) object->SetParent(nullptr);
        if (object->VPhysicsGetObject()) object->VPhysicsDestroyObject();
        object->AddSolidFlags(FSOLID_NOT_SOLID);
        object->m_bPlacing = true;
        object->m_iDesiredBuildRotations = 0;
        object->m_flCurrentBuildRotation = 0;
        object->m_RepairerList.RemoveAll();
        if (auto *sentry = dynamic_cast<CObjectSentrygun *>(object))
        {
            sentry->m_iState = SENTRY_STATE_INACTIVE;
            sentry->m_hEnemy = nullptr;
        }
        object->m_bServerOverridePlacement = object->UpdatePlacement();
    }

    static void FaceSentry(CObjectSentrygun *sentry)
    {
        // OnGoActive would replace a level 2/3 model and refill the ammo.
        const float yaw = UTIL_AngleMod(sentry->GetAbsAngles().y);
        const int left = int(UTIL_AngleMod(int(yaw) + 50));
        const int right = int(UTIL_AngleMod(int(yaw) - 50));
        sentry->m_iRightBound = MIN(left, right);
        sentry->m_iLeftBound = MAX(left, right);
        sentry->m_vecCurAngles.Init(0, yaw, 0);
        sentry->m_vecGoalAngles.Init(0, float(sentry->m_iRightBound), 0);
        sentry->m_bTurningRight = true;
        sentry->m_iState = SENTRY_STATE_SEARCHING;
    }

    static void EndPreview(CBaseObject *object, const Carry &carry)
    {
        object->m_bPlacing = false;
        static_cast<CBaseEntity *>(object)->m_takedamage = carry.damage;
    }

    static void Place(CBaseObject *object, const Carry &carry, Rebuild &rebuild)
    {
        EndPreview(object, carry);
        object->m_bBuilding = true;
        object->m_flPercentageConstructed = 0;
        object->m_vecBuildOrigin = object->GetAbsOrigin();
        object->RemoveSolidFlags(FSOLID_NOT_SOLID);
        object->SetWaterLevel((UTIL_PointContents(object->EyePosition(), MASK_WATER) & MASK_WATER) ? 3 : 0);
        trace_t trace;
        const Vector lift(0, 0, 2);
        UTIL_TraceLine(object->GetAbsOrigin() + lift, object->GetAbsOrigin() - lift,
            MASK_PLAYERSOLID_BRUSHONLY, object, COLLISION_GROUP_PLAYER_MOVEMENT, &trace);
        if (trace.m_pEnt && FClassnameIs(trace.m_pEnt, "func_tracktrain"))
            object->SetParent(trace.m_pEnt);
        rebuild.object = object;
        rebuild.healthLimit = float(carry.health);
        const auto *info = GetObjectInfo(object->ObjectType());
        rebuild.upgrades = MAX(0, object->GetUpgradeLevel() - 1) * MAX(0.0f, info->m_flUpgradeDuration);
        const float duration = MAX(0.1f, object->GetTotalTime());
        object->m_flTotalConstructionTime = object->m_flConstructionTimeLeft = duration;
        object->SetActivity(ACT_OBJ_ASSEMBLING);
    }

    static void BuildThink(CBaseObject *object, Rebuild &rebuild)
    {
        // SDK Construct restores damage taken while assembling only up to
        // the health on pickup. Legacy FinishedBuilding spawns new support entities.
        if (!object->IsDisabled()) object->SetDisabled(true);
        if (object->m_flConstructionTimeLeft > 0)
        {
            const bool sentry = object->ObjectType() == OBJ_SENTRYGUN;
            const float rate = object->GetRepairMultiplier() + (sentry ? 2.0f : 3.0f);
            const float step = float(OBJECT_CONSTRUCTION_INTERVAL) * rate;
            object->m_flConstructionTimeLeft = MAX(0.0f, object->m_flConstructionTimeLeft - step);
            object->m_flPercentageConstructed = 1.0f - object->m_flConstructionTimeLeft / object->m_flTotalConstructionTime;
            if (object->m_flHealth < rebuild.healthLimit)
            {
                float health = (object->GetMaxHealth() - float(OBJECT_CONSTRUCTION_STARTINGHEALTH)) *
                    step / object->m_flTotalConstructionTime;
                if (SfmTf::EngineerMini(object)) health *= 0.5f;
                object->SetHealth(MIN(rebuild.healthLimit, object->m_flHealth + health));
            }
            if (object->m_flConstructionTimeLeft > 0) return;
        }
        // Keep the original level and counters while its automatic upgrade
        // intervals elapse. There is no second purchase or upgrade payment.
        if (rebuild.upgrades > 0)
        {
            rebuild.upgrades -= float(OBJECT_CONSTRUCTION_INTERVAL);
            if (rebuild.upgrades > 0) return;
        }
        rebuild = Rebuild();
        object->m_bBuilding = false;
        if (auto *sentry = dynamic_cast<CObjectSentrygun *>(object)) FaceSentry(sentry);
        if (!object->VPhysicsGetObject()) object->VPhysicsInitStatic();
        object->SetControlPanelsActive(true);
        object->SetActivity(ACT_OBJ_RUNNING);
        object->UpdateDisabledState();
        if (object->ObjectType() == OBJ_DISPENSER)
        {
            if (auto *trigger = DispenserTrigger(object))
            {
                trigger->Teleport(&object->GetAbsOrigin(), nullptr, nullptr);
                trigger->Enable();
            }
            Sound(object, "Building_Dispenser.Idle");
        }
    }
};

namespace SfmTf
{
namespace
{
    void ClearCarry(Carry &carry)
    {
        auto *player = carry.owner.Get();
        auto *builder = carry.builder.Get();
        const bool wasCarrying = carry.lifted;
        if (builder && !builder->IsMarkedForDeletion())
        {
            if (builder->m_hObjectBeingBuilt.Get() == carry.object.Get())
                builder->m_hObjectBeingBuilt = nullptr;
            builder->m_iSfmMode = 0;
            builder->SetCurrentState(BS_IDLE);
        }
        carry = Carry();
        if (!player || player->IsMarkedForDeletion() || !player->IsAlive()) return;
        if (wasCarrying)
        {
            auto *primary = SlotWeapon(player, Primary);
            if (Attr(primary, "mark_for_death_on_building_pickup"))
                primary->m_flSfmEnd = gpGlobals->curtime + 3.0f;
        }
        player->TeamFortress_SetSpeed();
    }

    // A forced reset consumes a carried object, as in CTFPlayerShared::Reset.
    // Clear the handles before dispatching damage or removal callbacks.
    void Cancel(Carry &carry, const CTakeDamageInfo *death = nullptr)
    {
        auto *object = carry.object.Get();
        auto *player = carry.owner.Get();
        const bool remove = carry.lifted && LiveObject(object) &&
            (!object->GetBuilder() || object->GetBuilder() == player);
        if (remove) CSfmHauling::EndPreview(object, carry);
        ClearCarry(carry);
        if (!remove) return;
        if (!player || !object->GetBuilder() || player->IsMarkedForDeletion() ||
            player->GetTeamNumber() != object->GetTeamNumber())
        {
            object->DestroyObject();
            return;
        }
        object->Teleport(&player->GetAbsOrigin(), nullptr, nullptr);
        if (death) object->Killed(*death);
        else object->DetonateObject();
    }

    bool Valid(const Carry &carry)
    {
        auto *player = carry.owner.Get();
        auto *builder = carry.builder.Get();
        auto *object = carry.object.Get();
        return player && !player->IsMarkedForDeletion() && player->IsAlive() &&
            builder && !builder->IsMarkedForDeletion() && builder->GetOwner() == player &&
            player->GetActiveWeapon() == builder && IsHauling(player) &&
            LiveObject(object) && builder->m_hObjectBeingBuilt.Get() == object &&
            object->GetBuilder() == player && object->GetTeamNumber() == player->GetTeamNumber() &&
            object->IsPlacing() && !object->HasSapper() && player->CanAttack();
    }

    class HaulingSystem : public CAutoGameSystemPerFrame
    {
    public:
        Carry slots[MAX_PLAYERS + 1];
        Rebuild builds[MAX_EDICTS];

        Carry *Find(CTFPlayer *player)
        {
            const int i = player ? player->entindex() : 0;
            if (i < 1 || i > MAX_PLAYERS || !slots[i].active || slots[i].owner.Get() != player)
                return nullptr;
            return &slots[i];
        }

        void FrameUpdatePostEntityThink() override
        {
            for (auto &carry : slots)
            {
                if (!carry.active || Valid(carry)) continue;
                auto *player = carry.owner.Get();
                auto *builder = carry.builder.Get();
                Cancel(carry);
                if (builder && !builder->IsMarkedForDeletion() && player && player->IsAlive() &&
                    !player->IsMarkedForDeletion() && player->GetActiveWeapon() == builder)
                    builder->SwitchOwnersWeaponToLast();
            }
        }

        void LevelShutdownPreEntity() override
        {
            // The engine owns level teardown. Do not touch entities or spawn
            // gibs from a game system while the entity list is being cleared.
            for (auto &carry : slots) carry = Carry();
            for (auto &build : builds) build = Rebuild();
        }
    } hauling;

    bool Pickup(CTFPlayer *player, CTFWeaponBase *weapon)
    {
        auto *builder = dynamic_cast<CTFWeaponBuilder *>(player->Weapon_OwnsThisID(TF_WEAPON_BUILDER));
        if (!builder || builder->IsMarkedForDeletion() || builder->m_hObjectBeingBuilt.Get()) return false;
        const int remoteCost = int(Attr(weapon, "building_teleporting_pickup"));
        auto *object = PickupTarget(player, remoteCost > 0 ? RescueRange : PickupRange);
        if (!object) return false;
        const float distance = player->EyePosition().DistToSqr(object->GetAbsOrigin());
        const bool remote = distance > PickupRange * PickupRange;
        if (!PickupAllowed(player) || !CSfmHauling::CanLift(object) ||
            (remote && (remoteCost <= 0 || distance < RescueMinimum * RescueMinimum ||
                distance > RescueRange * RescueRange || player->GetBuildResources() < remoteCost)))
        {
            Sound(player, "Player.UseDeny");
            return false;
        }

        // Publish the pending object for CanDeploy and StartPlacement. Only
        // commit the lift and resource payment after a successful switch.
        Carry &carry = hauling.slots[player->entindex()];
        carry.active = true;
        carry.owner = player;
        carry.builder = builder;
        carry.object = object;
        builder->SetSubType(object->ObjectType());
        if (!player->Weapon_Switch(builder) || builder->m_hObjectBeingBuilt.Get() != object)
        {
            ClearCarry(carry);
            if (player->GetActiveWeapon() == builder) player->Weapon_Switch(weapon);
            return false;
        }
        if (remote)
        {
            player->RemoveBuildResources(remoteCost);
            EngineerBeam(player->GetTeamNumber(), object->WorldSpaceCenter(), player->WorldSpaceCenter(), 4.0f);
            Sound(object, "Building_Teleporter.Send");
            Sound(player, "Building_Teleporter.Receive");
        }
        carry.lifted = true;
        builder->m_iSfmMode = 1;
        builder->m_flNextSecondaryAttack = gpGlobals->curtime + 0.5f;
        CSfmHauling::Lift(carry);
        player->TeamFortress_SetSpeed();
        Notify(player, object, "player_carryobject");
        return true;
    }

    void PlacementFrame(Carry &carry)
    {
        CTFPlayer *player = carry.owner.Get();
        CTFWeaponBuilder *builder = carry.builder.Get();
        CBaseObject *object = carry.object.Get();
        const float now = gpGlobals->curtime;
        const bool canAct = CanAct(player);
        if (canAct && (player->m_afButtonPressed & IN_ATTACK2) && now >= builder->m_flNextSecondaryAttack)
        {
            player->StopHintTimer(HINT_ALTFIRE_ROTATE_BUILDING);
            object->RotateBuildAngles();
            builder->m_flNextSecondaryAttack = now + 0.2f;
        }
        // Includes the teleporter exit clearance test, respawn rooms, no-build
        // volumes, player overlap, slope and line of sight from the owner.
        builder->UpdatePlacementState();
        if (canAct && (player->m_nButtons & IN_ATTACK) && now >= builder->m_flNextPrimaryAttack)
        {
            builder->m_flNextPrimaryAttack = now + 0.2f;
            const int index = object->entindex();
            if (builder->m_iBuildState == BS_PLACING && index > 0 && index < MAX_EDICTS)
            {
                CSfmHauling::Place(object, carry, hauling.builds[index]);
                ClearCarry(carry);
                builder->SwitchOwnersWeaponToLast();
                Notify(player, object, "player_dropobject");
                return;
            }
            if (now >= builder->m_flNextDenySound)
            {
                Sound(player, "Player.UseDeny");
                builder->m_flNextDenySound = now + 0.5f;
            }
        }
        builder->WeaponIdle();
    }
}

CBaseObject *HaulingObject(CTFWeaponBuilder *builder)
{
    auto *carry = builder ? hauling.Find(ToTFPlayer(builder->GetOwner())) : nullptr;
    return carry && carry->builder.Get() == builder ? carry->object.Get() : nullptr;
}

bool StopHauling(CTFWeaponBuilder *builder)
{
    auto *carry = builder ? hauling.Find(ToTFPlayer(builder->GetOwner())) : nullptr;
    if (!carry || carry->builder.Get() != builder) return false;
    Cancel(*carry);
    return true;
}

void HaulingDeath(CTFPlayer *player, const CTakeDamageInfo &info)
{
    if (auto *carry = hauling.Find(player)) Cancel(*carry, &info);
}

bool HaulingBuildThink(CBaseObject *object)
{
    const int index = object->entindex();
    if (index <= 0 || index >= MAX_EDICTS) return false;
    auto &rebuild = hauling.builds[index];
    if (rebuild.object.Get() != object) return false;
    CSfmHauling::BuildThink(object, rebuild);
    return true;
}

bool HaulingFrame(CTFWeaponBase *weapon)
{
    auto *player = weapon ? weapon->GetTFPlayerOwner() : nullptr;
    if (!player || player->entindex() < 1 || player->entindex() > MAX_PLAYERS) return false;
    if (auto *carry = hauling.Find(player))
    {
        // Invalid state is torn down by the frame system even if the owner
        // sends no further commands. Never enter the normal purchase path.
        if (Valid(*carry)) PlacementFrame(*carry);
        return true;
    }
    if (!player->IsPlayerClass(TF_CLASS_ENGINEER) || !(player->m_afButtonPressed & IN_ATTACK2) || !Compatible(weapon) ||
        player->m_flNextAttack > gpGlobals->curtime || weapon->m_flNextSecondaryAttack > gpGlobals->curtime ||
        !player->IsAlive() || player->GetActiveWeapon() != weapon) return false;
    if (hauling.slots[player->entindex()].active) return false;
    return Pickup(player, weapon);
}
}
