#include "cbase.h"
#include "weapon_runtime.h"
#include "weapon_sounds.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "soundchars.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"
#include "tier1/KeyValues.h"

extern ISoundEmitterSystemBase *soundemitterbase;

namespace SfmTf
{
namespace
{
// The installed taunt04.vcd uses 08. The skewer can also request 03.
constexpr char skewerVoice[] = "Sniper.MeleeDare03";
const char *const voices[] = {
    skewerVoice, "sniper.MeleeDare08", "Soldier.PickAxeTaunt04", "Medic.Taunts05"
};
const char *const handmadeVoices[] = { "Medic.Taunts16" };

// The attack code emits the first two. The remaining cues come from the
// corresponding player sequences (CL_EVENT_SOUND and AE_CL_PLAYSOUND).
const char *const playerCues[] = {
    "Taunt.WormsHHG", "TFPlayer.StunImpactRange",
    "Taunt.EngineerStrum", "Taunt.EngineerSwoosh", "Taunt.EngineerSmash", "Taunt.EngineerGunSlinger",
    "Taunt.PyroBalloonicorn", "Taunt.GasBlast", "Taunt.HeavyBell", "Taunt.HeavyUpperCut",
    "Taunt.SoldierClothesRustle", "Taunt.SoldierKnuckleCrack", "Taunt.SoldierGrenadePull",
    "Taunt.Demo02EquipmentJingle3", "Taunt.Scout02Run", "Taunt.Scout03Run"
};

// Exact SPEAK tokens from the workshop weapon scene in weapon_scenes.cpp.
const char *const trickshot[] = {
    "engineer_taunt_texan_trickshot_engineer_taunts05",
    "engineer_taunt_texan_trickshot_engineer_gunslingerpunch02",
    "engineer_taunt_texan_trickshot_taunt_western_shoot1",
    "engineer_taunt_texan_trickshot_taunt_moped_start_swoosh1",
    "engineer_taunt_texan_trickshot_taunt_moped_start_swoosh2",
    "engineer_taunt_texan_trickshot_taunt_bunnyhopper_catch",
    "engineer_taunt_texan_trickshot_boxing_gloves_swing4",
    "engineer_taunt_texan_trickshot_puff",
    "engineer_taunt_texan_trickshot_cyoa_pda_holster",
    "engineer_taunt_texan_trickshot_taunt_grenade_catch",
    "engineer_taunt_texan_trickshot_concrete1",
    "engineer_taunt_texan_trickshot_concrete2",
    "engineer_taunt_texan_trickshot_concrete3",
    "engineer_taunt_texan_trickshot_concrete4"
};

bool KnownSound(const char *name)
{
    return soundemitterbase->IsValidIndex(soundemitterbase->GetSoundIndex(name));
}

void AddTauntSound(const char *name, KeyValues *entry)
{
    // AddSound can replace a definition. Preserve SFM and any local overrides.
    if (KnownSound(name)) return;
    CSoundParametersInternal params;
    params.SetShouldPreload(false);
    params.SetShouldAutoCache(false);
    params.SetCached(false);
    params.ChannelFromString(entry->GetString("channel", "CHAN_AUTO"));
    params.VolumeFromString(entry->GetString("volume", "VOL_NORM"));
    params.PitchFromString(entry->GetString("pitch", "PITCH_NORM"));
    params.SoundLevelFromString(entry->GetString("soundlevel", "SNDLVL_NORM"));

    KeyValues *waves = entry->FindKey("rndwave");
    if (!waves) waves = entry;
    for (KeyValues *key = waves->GetFirstValue(); key; key = key->GetNextValue())
    {
        if (V_stricmp(key->GetName(), "wave")) continue;
        const char *wave = key->GetString();
        // Keep the stereo modifier for playback, strip it only for lookup.
        char path[MAX_PATH];
        const int length = V_snprintf(path, sizeof(path), "sound/%s", PSkipSoundChars(wave));
        if (length > 6 && length < MAX_PATH - 1 && filesystem->FileExists(path, "GAME"))
            soundemitterbase->ExpandSoundNameMacros(params, wave);
    }

    // AddSound requires a registered script and marks it dirty in memory.
    // Associate additions only with the private TF2 script, never an SFM file.
    if (params.NumSoundNames())
        soundemitterbase->AddSound(name, SFM_TF2_WEAPON_SOUNDS, params);
}

template <size_t N>
void LoadTauntSounds(const char *path, const char *const (&allowed)[N])
{
    KeyValues::AutoDelete script("");
    if (!script->LoadFromFile(filesystem, path, "GAME")) return;
    // Sound scripts consist of peer blocks, with no enclosing root.
    for (KeyValues *entry = script; entry; entry = entry->GetNextKey())
    {
        for (const char *name : allowed)
        {
            if (V_stricmp(name, entry->GetName())) continue;
            AddTauntSound(name, entry);
            break;
        }
    }
}
}

void PrepareWeaponSounds()
{
    // The listen server and client share an emitter. Its script list also
    // reflects a sound system flush, unlike a DLL-local initialization flag.
    if (!soundemitterbase || !filesystem ||
        soundemitterbase->FindSoundScript(SFM_TF2_WEAPON_SOUNDS) >= 0 ||
        !filesystem->FileExists(SFM_TF2_WEAPON_SOUNDS, "GAME")) return;

    // No preload, no overrides. The emitter skips existing SFM names.
    soundemitterbase->AddSoundsFromFile(SFM_TF2_WEAPON_SOUNDS, false, false);
    if (soundemitterbase->FindSoundScript(SFM_TF2_WEAPON_SOUNDS) < 0) return;
    LoadTauntSounds(SFM_TF2_TAUNT_VO, voices);
    LoadTauntSounds(SFM_TF2_TAUNT_VO_HANDMADE, handmadeVoices);
    LoadTauntSounds(SFM_TF2_TAUNT_PLAYER, playerCues);
    LoadTauntSounds(SFM_TF2_TAUNT_WORKSHOP, trickshot);
}

#ifdef GAME_DLL
void PrecacheWeaponSounds(const CTFWeaponBase *weapon)
{
    if (!soundemitterbase || !weapon || weapon->m_iSfmDefinition < 0) return;

    // Loadouts can change after level initialization. Use the same resolved
    // overrides as GetShootSound, including all waves of each rndwave entry.
    const bool allow = CBaseEntity::IsPrecacheAllowed();
    CBaseEntity::SetAllowPrecache(true);
    for (int index = EMPTY; index < NUM_SHOOT_SOUND_TYPES; ++index)
    {
        if (const char *name = ShootSound(weapon, index))
            CBaseEntity::PrecacheScriptSound(name);
    }
    // Scene and model precaching handle the remaining speech and events.
    if (IsItem(weapon, "tf_weapon_compound_bow") && KnownSound(skewerVoice))
        CBaseEntity::PrecacheScriptSound(skewerVoice);
    CBaseEntity::SetAllowPrecache(allow);
}
#endif
}
