#include "cbase.h"
#include "weapon_runtime.h"
#include "covert.h"
#include "filesystem.h"
#include "func_respawnroom.h"
#include "igamesystem.h"
#include "melee.h"
#include "mp_shareddefs.h"
#include "physics_prop_ragdoll.h"
#include "recipientfilter.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"
#include "tf_ammo_pack.h"
#include "tf_gamerules.h"
#include "tf_weaponbase_grenadeproj.h"
#include "throwables.h"
#include "usermessages.h"

#ifdef GAME_DLL
extern ConVar tf_damage_range;
extern ConVar tf_weapon_ragdoll_velocity_min;
extern ConVar tf_weapon_ragdoll_velocity_max;
extern ConVar tf_weapon_ragdoll_maxspeed;
extern ISoundEmitterSystemBase *soundemitterbase;

// Inherit the existing ammo pack send table, physics and 30 second lifetime.
// Its normal PackTouch refills ammo even on a completely unstocked pack.
class CSfmFeignPack : public CTFAmmoPack
{
public:
    void Touch(CBaseEntity *other) override
    {
        CTFPlayer *player = ToTFPlayer(other);
        if (!player || !player->IsAlive() || IsMarkedForDeletion())
            return;
        if (player == GetOwnerEntity() && (gpGlobals->curtime < GetCreationTime() + 0.75f ||
            player->m_Shared.InCond(TF_COND_STEALTHED) || player->m_Shared.InCond(TF_COND_STEALTHED_BLINK)))
            return;
        UTIL_Remove(this);
    }
};
LINK_ENTITY_TO_CLASS(sfm_tf_feign_pack, CSfmFeignPack);
LINK_ENTITY_TO_CLASS(sfm_tf_covert_pose, CBaseAnimating);

namespace SfmTf
{
namespace
{
    const char packModel[] = "models/items/ammopack_medium.mdl";

    bool HasSound(const char *name)
    {
        return soundemitterbase && soundemitterbase->IsValidIndex(soundemitterbase->GetSoundIndex(name));
    }

    struct IceStatue
    {
        CHandle<CBaseAnimating> pose;
        float start, freeze, collapse, cycleRate;
    };

    class CovertEffects : public CAutoGameSystemPerFrame
    {
    public:
        CovertEffects() : CAutoGameSystemPerFrame("SFM TF Spy effects") {}

        void LevelInitPreEntity() override
        {
            if (filesystem && filesystem->FileExists(packModel, "GAME"))
                CBaseEntity::PrecacheModel(packModel);
            const char *const sounds[] = { "Icicle.Melt", "Icicle.TurnToIce", "TFPlayer.FlameOut",
                "BaseCombatCharacter.StopWeaponSounds", "Player.Spy_UnCloakFeignDeath" };
            for (const char *name : sounds)
                if (HasSound(name)) CBaseEntity::PrecacheScriptSound(name);
        }
        void FrameUpdatePostEntityThink() override;
        void LevelShutdownPreEntity() override;
        CUtlVector<IceStatue> statues;
    } covertEffects;

    struct Feign
    {
        CHandle<CTFPlayer> spy;
        CHandle<CTFWeaponBase> weapon;
        CHandle<CRagdollProp> body;
        float spawn;
        int tick;
    };
    Feign feigns[MAX_PLAYERS + 1];

    void EmptyPack(CTFPlayer *spy)
    {
        if (TFGameRules()->IsInArenaMode() && !TFGameRules()->InStalemate())
            return;
        const char *model = packModel;
        if (modelinfo->GetModelIndex(model) <= 0)
        {
            // Older mounts use the dropped gun itself as the ammo pack.
            CTFWeaponBase *gun = SlotWeapon(spy, Secondary);
            model = gun ? gun->GetWorldModel() : nullptr;
            if (!model || !*model || modelinfo->GetModelIndex(model) <= 0)
                return;
        }

        Vector origin = spy->WorldSpaceCenter();
        QAngle angles = spy->GetAbsAngles();
        const int hand = spy->LookupBone("weapon_bone");
        if (hand >= 0)
            spy->GetBonePosition(hand, origin, angles);
        auto *pack = static_cast<CSfmFeignPack *>(CBaseEntity::CreateNoSpawn("sfm_tf_feign_pack", origin, angles, spy));
        if (!pack)
            return;
        pack->SetModelName(AllocPooledString(model));
        if (DispatchSpawn(pack) < 0)
            return;

        Vector right, up;
        AngleVectors(spy->EyeAngles(), nullptr, &right, &up);
        Vector impulse = up * RandomFloat(-0.25f, 0.25f) + right * RandomFloat(-0.25f, 0.25f);
        impulse.NormalizeInPlace();
        impulse *= RandomFloat(tf_weapon_ragdoll_velocity_min.GetFloat(), tf_weapon_ragdoll_velocity_max.GetFloat());
        impulse += spy->GetAbsVelocity();
        const float speed = impulse.Length();
        if (speed > tf_weapon_ragdoll_maxspeed.GetFloat() && speed > 0.0f)
            impulse *= tf_weapon_ragdoll_maxspeed.GetFloat() / speed;
        if (IPhysicsObject *physics = pack->VPhysicsGetObject())
        {
            AngularImpulse spin(0, RandomFloat(0, 100), 0);
            physics->SetMass(25.0f);
            physics->SetVelocityInstantaneous(&impulse, &spin);
        }
        else
            pack->SetAbsVelocity(impulse);
        pack->SetInitialVelocity(impulse);
        pack->SetCollisionGroup(COLLISION_GROUP_DEBRIS);
        pack->m_takedamage = DAMAGE_YES;
        pack->SetHealth(900);
    }

    CTFPlayer *FeignIdentity(CTFPlayer *spy)
    {
        if (spy->m_Shared.InCond(TF_COND_DISGUISED) && spy->m_Shared.GetDisguiseTeam() == spy->GetTeamNumber())
        {
            CTFPlayer *target = ToTFPlayer(spy->m_Shared.GetDisguiseTarget().Get());
            if (target && target->InSameTeam(spy) && target->GetUserID() > 0)
                return target;
        }
        return spy;
    }

    void FeignFeedback(CTFPlayer *spy, const CTakeDamageInfo &info)
    {
        CTFPlayer *identity = FeignIdentity(spy);
        CBaseEntity *inflictor = info.GetInflictor();
        CBaseEntity *attacker = info.GetAttacker();
        CTFWeaponBase *source = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
        CTFGameRules *rules = TFGameRules();
        const int enemy = spy->GetTeamNumber() == TF_TEAM_RED ? TF_TEAM_BLUE : TF_TEAM_RED;

        // Legacy GetDeathScorer can reset live reflected stickies. Resolve
        // those locally. Use the same scorer and icon lookup as real notices
        // for sentries, projectiles, world damage and direct attacks.
        auto *grenade = dynamic_cast<CTFWeaponBaseGrenadeProj *>(inflictor);
        CTFPlayer *killer = nullptr;
        int weapon = TF_WEAPON_NONE;
        const char *icon = "world";
        if (grenade && grenade->GetReflected() && grenade->GetWeaponID() == TF_WEAPON_GRENADE_PIPEBOMB)
        {
            killer = ToTFPlayer(grenade->GetReflectOwner());
            if (!killer || killer->InSameTeam(spy))
                killer = ToTFPlayer(attacker);
            weapon = TF_WEAPON_GRENADE_PIPEBOMB;
            icon = "deflect_sticky";
        }
        else
        {
            killer = ToTFPlayer(rules->GetDeathScorer(attacker, inflictor, spy));
            // A bleed can outlive a weapon switch. Use the weapon that
            // caused it without modifying the real hit or its attribution.
            if (source && killer && killer == inflictor && killer->GetActiveWeapon() != source)
            {
                CTakeDamageInfo notice(info);
                notice.SetInflictor(source);
                icon = rules->GetKillingWeaponName(notice, spy, &weapon);
            }
            else if (!killer || killer != inflictor || !killer->GetActiveWeapon() || killer->GetActiveTFWeapon())
                icon = rules->GetKillingWeaponName(info, spy, &weapon);
        }
        CTFPlayer *assist = ToTFPlayer(rules->GetAssister(spy, killer, inflictor));
        if (!killer || killer->GetTeamNumber() != enemy || !assist || assist == killer || assist->GetTeamNumber() != enemy)
            assist = nullptr;

        if (killer && killer->GetTeamNumber() == enemy && killer->IsAlive())
        {
            const int custom = info.GetDamageCustom();
            const char *cause = inflictor && inflictor->IsBaseObject() ? "sentrygun" :
                custom == TF_DMG_CUSTOM_HEADSHOT ? "headshot" :
                custom == TF_DMG_CUSTOM_BACKSTAB ? "backstab" :
                custom == TF_DMG_CUSTOM_BURNING ? "burning" :
                custom == TF_DMG_CUSTOM_BURNING_FLARE ? "flareburn" : "none";
            char modifiers[128];
            Q_snprintf(modifiers, sizeof(modifiers), "customdeath:%s,domination:none,victimclass:%s",
                cause, g_aPlayerClassNames_NonLocalized[identity->GetPlayerClass()->GetClassIndex()]);
            killer->SpeakConceptIfAllowed(MP_CONCEPT_KILLED_PLAYER, modifiers);
        }

        if (!usermessages || usermessages->LookupUserMessage(FeignMessage) < 0 || identity->GetUserID() <= 0)
            return;
        CRecipientFilter enemies;
        enemies.MakeReliable();
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            CBasePlayer *player = UTIL_PlayerByIndex(i);
            if (player && player->GetTeamNumber() == enemy && !player->IsFakeClient())
                enemies.AddRecipient(player);
        }
        if (!enemies.GetRecipientCount())
            return;
        char name[64];
        Q_strncpy(name, icon && *icon ? icon : "world", sizeof(name));
        UserMessageBegin(enemies, FeignMessage);
            WRITE_BYTE(enemy);
            WRITE_LONG(identity->GetUserID());
            WRITE_LONG(killer == spy ? identity->GetUserID() : killer ? killer->GetUserID() : 0);
            WRITE_LONG(assist ? assist->GetUserID() : -1);
            WRITE_LONG(weapon);
            WRITE_LONG(info.GetDamageType());
            WRITE_LONG(info.GetDamageCustom());
            WRITE_STRING(name);
        MessageEnd();

        // The melee HUD folds this into the matching death row. Keep the
        // same recipient list and never broadcast a real melee kill event.
        if (!killer || killer->GetTeamNumber() != enemy || !source || !(info.GetDamageType() & DMG_CLUB) ||
            usermessages->LookupUserMessage("SfmMeleeNotice") < 0)
            return;
        MeleeFeed::Kind kind;
        if (IsItem(source, "tf_weapon_bat_fish"))
            kind = Attr(source, "fish_damage_override") ? MeleeFeed::Arm : MeleeFeed::Fish;
        else if (IsItem(source, "tf_weapon_slap"))
            kind = MeleeFeed::Slap;
        else
            return;
        UserMessageBegin(enemies, "SfmMeleeNotice");
            WRITE_BYTE(kind);
            WRITE_BYTE(1);
            WRITE_SHORT(killer->GetUserID());
            WRITE_SHORT(identity->GetUserID());
            WRITE_SHORT(assist ? assist->GetUserID() : -1);
        MessageEnd();
    }

    // CovertKill receives no damage info. Match the actual hit in this command,
    // including a stock knife backstab while the Diamondback is holstered.
    struct Stab
    {
        CHandle<CTFWeaponBase> knife;
        CHandle<CTFPlayer> victim;
        int tick;
        int health;
    };
    Stab stabs[MAX_PLAYERS + 1];

    void CovertEffects::LevelShutdownPreEntity()
    {
        statues.Purge();
        for (auto &entry : feigns)
            entry = Feign{};
        for (auto &hit : stabs)
            hit = Stab{};
    }

    void Extinguish(CTFPlayer *spy)
    {
        if (spy->m_Shared.InCond(TF_COND_BURNING))
            spy->m_Shared.RemoveCond(TF_COND_BURNING);
        MeleeBurnTime(spy, 0.0f);
    }

    void PreventAfterburn(CTakeDamageInfo &info)
    {
        const int type = info.GetDamageType();
        const int custom = info.GetDamageCustom();
        // Direct flame and flare damage can share an afterburn custom code.
        if ((type & DMG_BURN) && !(type & DMG_IGNITE) &&
            (custom == TF_DMG_CUSTOM_BURNING || custom == TF_DMG_CUSTOM_BURNING_FLARE))
            info.SetDamage(0);
        info.SetDamageType(type & ~DMG_IGNITE);
    }

    // Create a disposable copy. CTFPlayer::CreateRagdollEntity would also
    // disable movement and collision on the living Spy.
    CRagdollProp *BodyCopy(CBaseAnimating *player, const CTakeDamageInfo &hit, float lifetime = 8.0f)
    {
        if (!player->GetModelPtr() || !modelinfo->GetVCollide(player->GetModelIndex()) ||
            player->GetSequence() < 0 || player->SequenceDuration() <= 0)
            return nullptr;
        CTakeDamageInfo copy = hit;
        copy.SetDamageType(DMG_GENERIC);
        auto *body = dynamic_cast<CRagdollProp *>(CreateServerRagdoll(player, 0, copy, COLLISION_GROUP_DEBRIS));
        if (body)
        {
            // A backstab victim already has EF_NODRAW from CreateRagdollEntity.
            body->RemoveEffects(EF_NODRAW | EF_NOSHADOW);
            body->SetOwnerEntity(nullptr);
            body->FadeOut(lifetime, 1.0f);
        }
        return body;
    }

    CBaseAnimating *PoseCopy(CTFPlayer *player, CTFPlayer *appearance)
    {
        if (!appearance->GetModelPtr() || appearance->GetModelIndex() <= 0)
            return nullptr;
        auto *pose = static_cast<CBaseAnimating *>(CBaseEntity::CreateNoSpawn("sfm_tf_covert_pose",
            player->GetAbsOrigin(), player->GetAbsAngles()));
        if (!pose)
            return nullptr;
        pose->CopyAnimationDataFrom(appearance);
        pose->SetEffects(0);
        pose->SetSolid(SOLID_NONE);
        pose->SetMoveType(MOVETYPE_NONE);
        pose->SetCollisionBounds(player->CollisionProp()->OBBMins(), player->CollisionProp()->OBBMaxs());
        pose->m_takedamage = DAMAGE_NO;
        if (DispatchSpawn(pose) < 0)
            return nullptr;
        return pose;
    }

    CRagdollProp *FeignBody(CTFPlayer *spy, const CTakeDamageInfo &info)
    {
        CTFPlayer *identity = FeignIdentity(spy);
        if (identity != spy)
        {
            // Copy only the friendly disguise's appearance. Never move or
            // change the animation of the player whose identity is shown.
            if (CBaseAnimating *pose = PoseCopy(spy, identity))
            {
                pose->SetAbsVelocity(spy->GetAbsVelocity());
                CRagdollProp *body = BodyCopy(pose, info);
                UTIL_Remove(pose);
                if (body)
                    return body;
            }
        }
        return BodyCopy(spy, info);
    }

    void CovertEffects::FrameUpdatePostEntityThink()
    {
        const float now = gpGlobals->curtime;
        for (int i = statues.Count() - 1; i >= 0; --i)
        {
            IceStatue &ice = statues[i];
            CBaseAnimating *pose = ice.pose.Get();
            if (!pose || pose->IsMarkedForDeletion())
            {
                statues.FastRemove(i);
                continue;
            }
            if (now < ice.collapse)
            {
                const float elapsed = MIN(now - ice.start, ice.freeze);
                pose->SetCycle(clamp(elapsed * ice.cycleRate, 0.0f, 0.999f));
                continue;
            }
            // The older ragdoll system has no ice constraints. Release the
            // held pose into the ordinary debris simulation when it thaws.
            CTakeDamageInfo hit(pose, pose, 0.0f, DMG_GENERIC);
            if (CRagdollProp *body = BodyCopy(pose, hit, 2.0f))
                body->SetRenderColor(135, 210, 255);
            UTIL_Remove(pose);
            statues.FastRemove(i);
        }
    }

    bool FreezeVictim(CTFPlayer *victim, CTFWeaponBase *knife)
    {
        const float duration = RandomFloat(9.0f, 11.0f);
        if (victim->GetFlags() & FL_ONGROUND)
        {
            if (CBaseAnimating *pose = PoseCopy(victim, victim))
            {
                const int sequence = pose->LookupSequence("primary_death_backstab");
                if (sequence >= 0 && pose->SequenceDuration(sequence) > 0)
                {
                    pose->ResetSequence(sequence);
                    pose->SetCycle(0);
                    pose->SetPlaybackRate(0);
                    pose->SetRenderColor(135, 210, 255);
                    IceStatue ice = {};
                    ice.pose = pose;
                    ice.start = gpGlobals->curtime;
                    ice.freeze = RandomFloat(0.1f, 0.75f);
                    ice.collapse = ice.start + duration;
                    ice.cycleRate = 1.0f / pose->SequenceDuration();
                    covertEffects.statues.AddToTail(ice);
                    return true;
                }
                UTIL_Remove(pose);
            }
        }
        // Airborne victims must still fall. If there is no usable collision
        // model, leave the original TF ragdoll alone.
        CTakeDamageInfo hit(knife, knife->GetOwner(), knife, 0.0f, DMG_GENERIC);
        CRagdollProp *body = BodyCopy(victim, hit, duration);
        if (!body)
            return false;
        if (victim->GetFlags() & FL_ONGROUND)
            body->DisableMotion();
        body->SetRenderColor(135, 210, 255);
        return true;
    }

    void LowerMeltedKnife(CTFPlayer *spy, CTFWeaponBase *knife)
    {
        const float attack = spy->GetNextAttack();
        CTFWeaponBase *sapper = SlotWeapon(spy, Building);
        if (!sapper || !spy->Weapon_Switch(sapper))
            spy->SwitchToNextBestWeapon(knife);
        // Legacy melee Holster overwrites the timer even if the switch
        // fails. Preserve a longer stun and retry after it wears off.
        if (spy->GetNextAttack() < attack)
            spy->SetNextAttack(attack);
    }

    void MeltKnife(CTFPlayer *spy)
    {
        CTFWeaponBase *knife = spy->GetActiveTFWeapon();
        const float meltTime = Attr(knife, "melts_in_fire");
        if (meltTime <= 0 || knife->m_flSfmReady > gpGlobals->curtime)
            return;
        knife->m_flSfmReady = gpGlobals->curtime + meltTime;
        knife->m_flSfmNext = gpGlobals->curtime + 1.0f;
        knife->m_flSfmEnd = gpGlobals->curtime + Attr(knife, "become_fireproof_on_hit_by_fire");
        if (HasSound("Icicle.Melt"))
            spy->EmitSound("Icicle.Melt");
        if (spy->m_Shared.InCond(TF_COND_BURNING) && HasSound("TFPlayer.FlameOut"))
            spy->EmitSound("TFPlayer.FlameOut");
        Extinguish(spy);
        LowerMeltedKnife(spy, knife);
    }

    void SpyCicleProtection(CTFWeaponBase *knife, CTakeDamageInfo &info)
    {
        if (!(info.GetDamageType() & (DMG_BURN | DMG_IGNITE)) || Attr(knife, "melts_in_fire") <= 0)
            return;
        if (knife->m_flSfmNext > gpGlobals->curtime)
            info.SetDamage(0);
        if (knife->m_flSfmEnd > gpGlobals->curtime)
            PreventAfterburn(info);
    }

    bool BypassWatch(const CTakeDamageInfo &info)
    {
        if (info.GetDamageCustom() == TF_DMG_CUSTOM_SUICIDE)
            return true;
        // This branch has no custom telefrag enum. Both teleporter paths
        // pass the building as the inflictor and use DMG_CRUSH.
        CBaseEntity *object = info.GetInflictor();
        return (info.GetDamageType() & DMG_CRUSH) && object &&
            (FClassnameIs(object, "obj_teleporter_exit") || FClassnameIs(object, "obj_teleporter_entrance"));
    }

    bool CanFeign(CTFPlayer *spy)
    {
        return spy->IsAlive() && spy->GetHealth() > 0 && !spy->IsObserver() &&
            (spy->GetTeamNumber() == TF_TEAM_RED || spy->GetTeamNumber() == TF_TEAM_BLUE) &&
            CovertFeignReady(spy) && spy->m_Shared.GetSpyCloakMeter() >= 100.0f &&
            !spy->m_Shared.InCond(TF_COND_STEALTHED) && !spy->m_Shared.InCond(TF_COND_INVULNERABLE) &&
            !spy->m_Shared.InCond(TF_COND_TAUNTING) && !spy->HasTheFlag() && spy->CanGoInvisible();
    }

    void WatchDamage(CTFPlayer *spy, CTFWeaponBase *source, CTakeDamageInfo &info)
    {
        CTFWeaponBase *watch = spy->Weapon_OwnsThisID(TF_WEAPON_INVIS);
        if (!watch || watch->m_iSfmDefinition < 0 || BypassWatch(info))
            return;
        const bool pierces = Attr(source, "mod_pierce_resists_absorbs") != 0;
        if (CanFeign(spy))
        {
            // Range, critical damage and final health are resolved later.
            // Never create a second death notice for a lethal activation.
            if (!pierces)
                info.ScaleDamage(0.25f);
        }
        else if (!pierces && spy->m_Shared.InCond(TF_COND_STEALTHED))
        {
            const float scale = watch->m_flSfmEnd > gpGlobals->curtime ?
                RemapValClamped(spy->m_Shared.GetSpyCloakMeter(), 0.0f, 50.0f, 0.8f, 0.35f) : 0.8f;
            info.ScaleDamage(scale);
        }

        if (watch->m_flSfmEnd > gpGlobals->curtime)
            PreventAfterburn(info);
    }

    void AmbassadorDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *gun, CTakeDamageInfo &info)
    {
        if (Attr(gun, "set_weapon_mode") != 1 || !(info.GetDamageType() & DMG_CRITICAL))
            return;
        // Legacy CanFireCriticalShot knows the hitgroup but not the victim.
        const Vector offset = victim->GetAbsOrigin() - attacker->GetAbsOrigin();
        if (info.GetDamageCustom() == TF_DMG_CUSTOM_HEADSHOT && offset.Length2DSqr() > 1200.0f * 1200.0f &&
            !attacker->m_Shared.InCond(TF_COND_CRITBOOSTED))
        {
            info.SetDamageType(info.GetDamageType() & ~DMG_CRITICAL);
            info.SetDamageCustom(TF_DMG_CUSTOM_NONE);
            return;
        }

        // The legacy crit path skips distance modifiers. Use the SDK's
        // no-spread center and spline for long-range Ambassador crits.
        const float distance = (victim->WorldSpaceCenter() - attacker->WorldSpaceCenter()).Length();
        const float center = RemapValClamped(distance, 512.0f, 1024.0f, 0.5f, 0.0f);
        const float range = tf_damage_range.GetFloat();
        info.ScaleDamage(1.0f + SimpleSplineRemapValClamped(center, 0.0f, 1.0f, -range, range));
    }
}

bool CovertFeignedHit(CTFPlayer *victim, CTFWeaponBase *weapon)
{
    if (!victim || !victim->IsPlayerClass(TF_CLASS_SPY))
        return false;
    const Feign &entry = feigns[victim->entindex()];
    return entry.spy.Get() == victim && entry.spawn == victim->GetSpawnTime() &&
        entry.tick == gpGlobals->tickcount && entry.weapon.Get() == weapon;
}

bool CovertAfterDamage(CTFPlayer *spy, const CTakeDamageInfo &info)
{
    if (!spy || !spy->IsPlayerClass(TF_CLASS_SPY) || !TFGameRules() || !spy->IsAlive() ||
        spy->GetHealth() <= 0 || info.GetDamage() <= 0 || spy->m_Shared.InCond(TF_COND_INVULNERABLE))
        return false;

    // ApplyOnInjuredAttributes runs after the initial hit in the SDK. The
    // one-second immunity protects against subsequent fire damage.
    if (info.GetDamageType() & (DMG_BURN | DMG_IGNITE))
        MeltKnife(spy);
    if (BypassWatch(info) || !CovertFeignReady(spy))
        return false;

    // Even a blocked activation (e.g. taunting) lowers an armed watch.
    // Only a successful activation spends cloak or creates any feedback.
    CTFWeaponBase *watch = spy->Weapon_OwnsThisID(TF_WEAPON_INVIS);
    const bool activate = CanFeign(spy);
    watch->m_iSfmMode = 0;
    if (!activate)
    {
        if (!spy->m_Shared.InCond(TF_COND_STEALTHED))
            spy->HolsterOffHandWeapon();
        return false;
    }
    watch->m_flSfmEnd = gpGlobals->curtime + 3.0f;
    const float cost = Attr(watch, "cloak_consume_on_feign_death_activate", 0.5f);
    spy->m_Shared.SetSpyCloakMeter(clamp(100.0f * (1.0f - cost), 0.0f, 100.0f));

    Feign &entry = feigns[spy->entindex()];
    if (entry.spy.Get() == spy && entry.body.Get())
        UTIL_Remove(entry.body.Get());
    entry.spy = spy;
    entry.weapon = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    entry.tick = gpGlobals->tickcount;
    entry.spawn = spy->GetSpawnTime();
    entry.body = FeignBody(spy, info);

    Extinguish(spy);
    Throwables::StopBleeding(spy);
    MeleeStopBleeding(spy);
    spy->RemoveTeleportEffect();
    if (spy->m_Shared.InCond(TF_COND_STEALTHED_BLINK))
        spy->m_Shared.RemoveCond(TF_COND_STEALTHED_BLINK);
    if (HasSound("BaseCombatCharacter.StopWeaponSounds"))
        spy->EmitSound("BaseCombatCharacter.StopWeaponSounds");
    spy->SpeakConceptIfAllowed(MP_CONCEPT_DIED);
    spy->DeathSound(info);
    FeignFeedback(spy, info);
    EmptyPack(spy);
    spy->m_Shared.AddCond(TF_COND_STEALTHED);
    spy->m_Shared.SetNextStealthTime(gpGlobals->curtime + 0.5f);
    return true;
}

void StoreRevengeCrit(CTFPlayer *spy)
{
    if (!spy || !spy->IsAlive() || !spy->IsPlayerClass(TF_CLASS_SPY))
        return;
    CTFWeaponBase *revolver = SlotWeapon(spy, Secondary);
    if (Attr(revolver, "sapper_kills_collect_crits"))
        revolver->m_iSfmCount = MIN(35, revolver->m_iSfmCount + 1);
}

void CovertDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, CTakeDamageInfo &info)
{
    if (info.GetDamage() <= 0 || victim->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;
    if (source && attacker && victim != attacker)
    {
        if (source->GetWeaponID() == TF_WEAPON_REVOLVER)
            AmbassadorDamage(victim, attacker, source, info);
        else if (source->GetWeaponID() == TF_WEAPON_KNIFE && info.GetDamageCustom() == TF_DMG_CUSTOM_BACKSTAB)
        {
            Stab &hit = stabs[attacker->entindex()];
            hit.knife = source;
            hit.victim = victim;
            hit.tick = gpGlobals->tickcount;
            hit.health = victim->GetHealth();
        }
    }
    CovertMedicDamage(victim, attacker, source, info);
    if (victim->IsPlayerClass(TF_CLASS_SPY))
    {
        SpyCicleProtection(SlotWeapon(victim, Melee), info);
        if (info.GetDamage() > 0)
            WatchDamage(victim, source, info);
    }
}

void CovertKill(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source)
{
    if (!attacker || !source || attacker == victim || !attacker->IsAlive() ||
        source->GetWeaponID() != TF_WEAPON_KNIFE || attacker->GetTeamNumber() == victim->GetTeamNumber())
        return;

    const float cloak = Attr(source, "add_cloak_on_kill");
    if (cloak)
        attacker->m_Shared.SetSpyCloakMeter(MIN(100.0f, attacker->m_Shared.GetSpyCloakMeter() + cloak));
    const float boost = Attr(source, "speed_boost_on_kill");
    if (boost > 0)
    {
        source->m_flSfmEnd = gpGlobals->curtime + boost;
        attacker->TeamFortress_SetSpeed();
    }

    Stab &hit = stabs[attacker->entindex()];
    if (hit.knife.Get() != source || hit.victim.Get() != victim || hit.tick != gpGlobals->tickcount)
        return;
    hit.knife = nullptr;
    StoreRevengeCrit(attacker);
    if (Attr(source, "sanguisuge"))
    {
        const int gain = MIN(3 * attacker->GetMaxHealth() - attacker->GetHealth(), MAX(75, hit.health));
        if (gain > 0)
        {
            attacker->TakeHealth(gain, DMG_IGNORE_MAXHEALTH);
            MeleeCleanse(attacker);
        }
    }
    if (Attr(source, "set_disguise_on_backstab") && attacker->CanDisguise())
    {
        // Keep the victim's role even if they respawn or disconnect during the delay.
        source->m_iSfmCount = victim->GetTeamNumber() * TF_CLASS_COUNT + victim->GetPlayerClass()->GetClassIndex();
        source->m_flSfmNext = gpGlobals->curtime + 0.2f;
    }
}

void CovertAfterStab(CTFWeaponBase *knife, CTFPlayer *victim)
{
    if (Attr(knife, "set_silent_killer"))
        victim->DestroyRagdoll();
    else if (Attr(knife, "freeze_backstab_victim"))
    {
        // Use the networked ice effect whenever a normal body was created.
        if (!victim->m_hRagdoll.Get()) FreezeVictim(victim, knife);
        if (HasSound("Icicle.TurnToIce"))
            victim->EmitSound("Icicle.TurnToIce");
    }
}

void CovertKnifeTick(CTFPlayer *spy, CTFWeaponBase *knife)
{
    if (knife->m_flSfmReady > gpGlobals->curtime && spy->GetActiveWeapon() == knife &&
        spy->GetNextAttack() <= gpGlobals->curtime && Attr(knife, "melts_in_fire") > 0)
        LowerMeltedKnife(spy, knife);
    if (!Attr(knife, "mod_disguise_consumes_cloak"))
        return;
    if (knife->m_iSfmCount && gpGlobals->curtime >= knife->m_flSfmNext)
    {
        const int identity = knife->m_iSfmCount;
        knife->m_iSfmCount = 0;
        if (spy->CanDisguise())
        {
            spy->m_Shared.Disguise(identity / TF_CLASS_COUNT, identity % TF_CLASS_COUNT);
            if (spy->m_Shared.InCond(TF_COND_DISGUISING))
                spy->m_Shared.CompleteDisguise();
        }
    }
    if (!spy->m_Shared.InCond(TF_COND_DISGUISING))
    {
        knife->m_iSfmMode = 0;
        return;
    }

    // A manual disguise takes several commands. Charge it just once and
    // exempt the instantaneous victim disguise above.
    const int identity = spy->m_Shared.GetDesiredDisguiseTeam() * TF_CLASS_COUNT +
                         spy->m_Shared.GetDesiredDisguiseClass();
    if (knife->m_iSfmMode == identity)
        return;
    if (spy->m_Shared.GetSpyCloakMeter() < 100.0f)
    {
        spy->m_Shared.RemoveCond(TF_COND_DISGUISING);
        return;
    }
    knife->m_iSfmMode = identity;
    if (!PointInRespawnRoom(spy, spy->WorldSpaceCenter()))
        spy->m_Shared.SetSpyCloakMeter(0.0f);
}
}
#endif
