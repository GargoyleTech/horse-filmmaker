#pragma once

#include "tf_weaponbase.h"
#ifdef CLIENT_DLL
#include "c_tf_player.h"
#else
#include "tf_player.h"
#endif
#include "inventory.h"
#include "in_buttons.h"
#include "takedamageinfo.h"

namespace SfmTf
{
    // A weapon's definition follows the equipped server entity. Pending GUI
    // changes must not affect prediction until the server applies the loadout.
    float Attr(const CTFWeaponBase *weapon, const char *attributeClass, float fallback = 0.0f);
    bool IsItem(const CTFWeaponBase *weapon, const char *entity);
    CTFWeaponBase *SlotWeapon(CTFPlayer *player, int slot);
    bool Ready(CTFPlayer *player, CTFWeaponBase *weapon);
    void Animate(CTFPlayer *player, CTFWeaponBase *weapon, float delay, int activity = ACT_VM_PRIMARYATTACK);
    bool Passive(const CTFWeaponBase *weapon);
    bool UsesMeter(const CTFWeaponBase *weapon);
    void ClearWeaponState(CTFWeaponBase *weapon);
    int ClipSize(const CTFWeaponBase *weapon, int base);
    int MaxAmmo(CTFPlayer *player, int index, int base);
    float PlayerSpeed(CTFPlayer *player, float speed);
    float JumpMultiplier(CTFPlayer *player);
    bool CanAirDash(CTFPlayer *player);
    void AirDashUsed(CTFPlayer *player);
    float DeployTime(CTFWeaponBase *weapon, float time);
    float ReloadTime(CTFWeaponBase *weapon, float time);
    float FireDelay(CTFWeaponBase *weapon, float time);
    float GunDamage(CTFWeaponBase *weapon, float damage);
    int BulletCount(CTFPlayer *player, int weaponID, int count);
    const char *ShootSound(const CTFWeaponBase *weapon, int index);
    void WeaponTick(CTFPlayer *player);
    bool WeaponFrame(CBaseCombatWeapon *active);

    // Frame replaces normal ItemPostFrame only for weapons with distinct
    // actions. Tick also runs for holstered equipment and passive wearables.
    bool ArcheryFrame(CTFPlayer *, CTFWeaponBase *);
    bool ThrowableFrame(CTFPlayer *, CTFWeaponBase *);
    bool MeleeFrame(CTFPlayer *, CTFWeaponBase *);
    bool EngineerFrame(CTFPlayer *, CTFWeaponBase *);
    bool OrdnanceFrame(CTFPlayer *, CTFWeaponBase *);
    bool FlamesFrame(CTFPlayer *, CTFWeaponBase *);
    bool SupportFrame(CTFPlayer *, CTFWeaponBase *);
    bool CovertFrame(CTFPlayer *, CTFWeaponBase *);
    bool MarksmanFrame(CTFPlayer *, CTFWeaponBase *);
    void ThrowableTick(CTFPlayer *, CTFWeaponBase *);
    void MeleeTick(CTFPlayer *, CTFWeaponBase *);
    void EngineerTick(CTFPlayer *, CTFWeaponBase *);
    void OrdnanceTick(CTFPlayer *, CTFWeaponBase *);
    void FlamesTick(CTFPlayer *, CTFWeaponBase *);
    void SupportTick(CTFPlayer *, CTFWeaponBase *);
    void CovertTick(CTFPlayer *, CTFWeaponBase *);
    void MarksmanTick(CTFPlayer *, CTFWeaponBase *);
    float MeleeSpeed(CTFPlayer *, float);
    float SupportSpeed(CTFPlayer *, float);
    float MarksmanSpeed(CTFPlayer *, float);
    int MeleeHealth(CTFPlayer *, int);

#ifdef GAME_DLL
    void PrecacheEquipment();
    void PrecacheArchery();
    void PrecacheThrowables();
    void PrecacheEngineer();
    void PrecacheFlames();
    void PrecacheOrdnance();
    void PrecacheSupport();
    int PlayerHealth(CTFPlayer *player, int base);
    void RegenerateEquipment(CTFPlayer *player, float &healthRemainder, float &nextAmmo);
    // A single hit may qualify for several mini-crits. Keep the request local
    // to this damage call, including when the hit triggers secondary damage.
    struct WeaponDamage : CTakeDamageInfo
    {
        explicit WeaponDamage(const CTakeDamageInfo &hit) : CTakeDamageInfo(hit) {}
        bool miniCrit = false;
    };
    void BeforeDamage(CTFPlayer *victim, CTakeDamageInfo &info);
    void AfterDamage(CTFPlayer *victim, const CTakeDamageInfo &info, int previousHealth);
    void OnKill(CTFPlayer *victim, CTFPlayer *attacker, const CTakeDamageInfo &info);
    // Victim is always valid. World and self damage may lack an attacker or weapon.
    void ThrowableDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, WeaponDamage &);
    void MeleeDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, WeaponDamage &);
    void EngineerDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, CTakeDamageInfo &);
    void OrdnanceDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, WeaponDamage &);
    void FlamesDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, WeaponDamage &);
    void CovertDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, CTakeDamageInfo &);
    void MarksmanDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, WeaponDamage &);
    void SupportDamage(CTFPlayer *, CTFPlayer *, CTFWeaponBase *, WeaponDamage &);
    void ThrowableDealt(CTFPlayer *victim, CTFPlayer *attacker, float damage);
    void FlamesDealt(CTFPlayer *attacker, int type, float damage);
    void MarksmanDealt(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, int type, float damage);
    void SupportDealt(CTFPlayer *attacker, float damage);
    void MeleeKill(CTFPlayer *, CTFPlayer *, CTFWeaponBase *);
    void CovertKill(CTFPlayer *, CTFPlayer *, CTFWeaponBase *);
    void MarksmanKill(CTFPlayer *, CTFPlayer *, CTFWeaponBase *);
#endif
}
