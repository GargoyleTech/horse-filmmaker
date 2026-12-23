#include "cbase.h"
#include "weapon_runtime.h"
#include "covert.h"
#include "tf_obj.h"
#include "igamesystem.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

#ifdef GAME_DLL
extern ISoundEmitterSystemBase *soundemitterbase;

namespace SfmTf
{
namespace
{
    bool VoiceAvailable(const char *name)
    {
        return soundemitterbase && soundemitterbase->IsValidIndex(soundemitterbase->GetSoundIndex(name));
    }

    void Voice(CTFPlayer *owner, CTFWeaponBase *weapon, const char *name)
    {
        // Some SFM mounts contain the weapon model without the Ap-Sap voice pack.
        if (!VoiceAvailable(name))
            return;
        CSingleUserRecipientFilter filter(owner);
        CBaseEntity::EmitSound(filter, weapon->entindex(), name);
    }

    void VoiceTick(CTFPlayer *spy, CTFWeaponBase *weapon)
    {
        const bool active = spy->GetActiveWeapon() == weapon;
        const float now = gpGlobals->curtime;
        if (active && weapon->m_iSfmMode != 1)
        {
            Voice(spy, weapon, !weapon->m_iSfmMode ? "PSap.DeployIntro" :
                now < weapon->m_flSfmEnd + 2.0f ? "PSap.DeployAgain" : "PSap.Deploy");
            weapon->m_iSfmMode = 1;
            weapon->m_flSfmStart = now;
            weapon->m_flSfmNext = now + 3.0f + Attr(weapon, "sapper_voice_pak_idle_wait", 3.0f);
        }
        else if (!active && weapon->m_iSfmMode == 1)
        {
            Voice(spy, weapon, "PSap.Holster");
            weapon->m_iSfmMode = 2;
            weapon->m_flSfmEnd = now;
        }
        else if (active && weapon->m_flSfmNext <= now)
        {
            Voice(spy, weapon, "PSap.Idle");
            weapon->m_flSfmNext = now + 3.0f + RandomFloat(10.0f, 20.0f);
        }
    }

    struct Attachment
    {
        CHandle<CBaseObject> sapper;
        CHandle<CBaseObject> building;
        CHandle<CTFPlayer> spy;
        CHandle<CTFWeaponBase> voice;
        float reverse;
        float finish;
        int level;
        bool attached;
    };

    void ReverseConstruction(Attachment &entry, CBaseObject *building, CBaseObject *sapper)
    {
        // Leave placement, disabling, wrench removal and detachment to the
        // regular attachment. Replace only its periodic crush damage.
        if (entry.finish == 0)
            sapper->SetNextThink(TICK_NEVER_THINK, "SapperThink");
        const int level = building->GetUpgradeLevel();
        if (entry.finish == 0 || entry.level != level)
        {
            building->m_iUpgradeMetal = 0;
            entry.level = level;
            const float duration = level > 1 ? GetObjectInfo(building->GetType())->m_flUpgradeDuration :
                                              building->GetTotalTime();
            entry.finish = gpGlobals->curtime + MAX(duration, 0.1f) / entry.reverse;
        }
        if (gpGlobals->curtime < entry.finish || building->IsUpgrading())
            return;

        if (level > 1)
        {
            // CBaseObject::StartUpgrading multiplies maximum health by 1.2.
            building->m_iUpgradeLevel = level - 1;
            const int cap = RoundFloatToInt(building->GetMaxHealth() / 1.2f);
            building->SetMaxHealth(cap);
            building->SetHealth(MIN(cap, building->GetHealth()));
            if (building->GetType() == OBJ_SENTRYGUN)
                building->SetModel(level == 3 ? "models/buildables/sentry2.mdl" : "models/buildables/sentry1.mdl");
            return;
        }

        // Use the same scorer and damage path as an ordinary sapper, so
        // building destruction still propagates to the owner and game rules.
        CTakeDamageInfo info(sapper, sapper, float(building->GetHealth() + 1), DMG_CRUSH);
        building->TakeDamage(info);
    }

    class SapperTracker : public CAutoGameSystemPerFrame
    {
    public:
        SapperTracker() : CAutoGameSystemPerFrame("SFM TF sapper attachments") {}

        void LevelInitPreEntity() override
        {
            const char *const lines[] = {
                "PSap.DeployIntro", "PSap.DeployAgain", "PSap.Deploy", "PSap.Holster",
                "PSap.Idle", "PSap.Attached", "PSap.Hacked", "PSap.Death"
            };
            for (const char *line : lines)
                if (VoiceAvailable(line)) CBaseEntity::PrecacheScriptSound(line);
        }

        void Observe(CTFPlayer *spy, CTFWeaponBase *weapon, CBaseObject *sapper)
        {
            CBaseObject *building = sapper->GetParentObject();
            if (!building || sapper->IsPlacing())
                return;
            for (int i = 0; i < entries.Count(); ++i)
                if (entries[i].sapper.Get() == sapper)
                    return;

            Attachment entry = {};
            entry.spy = spy;
            entry.sapper = sapper;
            entry.building = building;
            entry.reverse = Attr(weapon, "sapper_degenerates_buildings");
            if (Attr(weapon, "sapper_voice_pak"))
                entry.voice = weapon;
            entries.AddToTail(entry);
        }

        void FrameUpdatePostEntityThink() override
        {
            // Run independently of player commands once placed. The Spy may
            // have switched, died, or left the server in the meantime.
            for (int i = entries.Count() - 1; i >= 0; --i)
            {
                Attachment &entry = entries[i];
                CBaseObject *building = entry.building.Get();
                CBaseObject *sapper = entry.sapper.Get();
                const bool destroyed = !building || building->IsDying() || building->IsMarkedForDeletion();
                if (destroyed || !sapper || sapper->IsDying() || sapper->IsMarkedForDeletion() ||
                    sapper->GetParentObject() != building)
                {
                    // SapperThink also removes orphaned attachments. Restore that
                    // check once the recorder stops managing the building.
                    if (entry.finish > 0 && sapper && !sapper->IsDying() && !sapper->IsMarkedForDeletion())
                        sapper->SetNextThink(gpGlobals->curtime, "SapperThink");
                    if (destroyed && entry.attached)
                        StoreRevengeCrit(entry.spy.Get());
                    if (entry.attached && entry.voice.Get() && entry.spy.Get() && entry.spy->IsAlive())
                        Voice(entry.spy.Get(), entry.voice.Get(), destroyed ? "PSap.Hacked" : "PSap.Death");
                    entries.FastRemove(i);
                    continue;
                }
                if (sapper->IsBuilding() || !building->HasSapper())
                    continue;
                if (!entry.attached && entry.voice.Get() && entry.spy.Get())
                    Voice(entry.spy.Get(), entry.voice.Get(), "PSap.Attached");
                entry.attached = true;
                if (entry.reverse > 0)
                    ReverseConstruction(entry, building, sapper);
            }
        }

        void LevelShutdownPreEntity() override { entries.Purge(); }

    private:
        CUtlVector<Attachment> entries;
    };

    SapperTracker tracker;
}

void CovertSapperTick(CTFPlayer *spy, CTFWeaponBase *weapon)
{
    CTFWeaponBase *sapper = weapon->m_iSfmSlot == Building ? weapon : SlotWeapon(spy, Building);
    if (weapon != sapper && sapper && sapper->m_iSfmDefinition >= 0)
        return; // The equipped builder will visit these objects itself.
    if (Attr(sapper, "sapper_voice_pak"))
        VoiceTick(spy, sapper);
    for (int i = 0; i < spy->GetObjectCount(); ++i)
    {
        CBaseObject *object = spy->GetObject(i);
        if (object && object->GetType() == OBJ_ATTACHMENT_SAPPER)
            tracker.Observe(spy, sapper, object);
    }
}
}
#endif
