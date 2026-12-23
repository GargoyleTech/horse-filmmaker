#include "cbase.h"
#include "weapon_runtime.h"
#include "marksman.h"
#include "tf_gamerules.h"
#include "tf_weapon_sniperrifle.h"
#ifdef GAME_DLL
#include "support.h"
#endif

namespace SfmTf
{
bool Shortstop(const CTFWeaponBase *w)
{
    return IsItem(w, "tf_weapon_handgun_scout_primary");
}

bool ClassicRifle(const CTFWeaponBase *w)
{
    return IsItem(w, "tf_weapon_sniperrifle_classic");
}

bool RifleFocus(const CTFWeaponBase *w)
{
    return w->m_flSfmEnd > gpGlobals->curtime && Attr(w, "set_buff_type") == 6;
}

float RifleChargeRate(CTFWeaponBase *w, float base)
{
    if (w->m_iSfmDefinition < 0)
        return base;
    float rate = base * Attr(w, "mult_sniper_charge_per_sec", 1);
    if (IsItem(w, "tf_weapon_sniperrifle_decap"))
        rate += base * 0.25f * (MIN(6, w->m_iSfmCount.Get()) - 2);
    if (RifleFocus(w))
        rate *= 1.25f;
    return clamp(rate, 0.0f, base * 2);
}

#ifdef CLIENT_DLL
// Use the same strength when SFM records the dot as when the game draws it.
// Only the local owner receives the rifle's exact predicted charge.
float RifleDotStrength(CTFPlayer *p, float lifetime, float fallback)
{
    CTFSniperRifle *rifle = dynamic_cast<CTFSniperRifle *>(p->GetActiveTFWeapon());
    if (!rifle || rifle->m_iSfmDefinition < 0)
        return fallback;
    if (C_BasePlayer::IsLocalPlayer(p))
        return clamp(rifle->GetHUDDamagePerc(), 0.1f, 1.0f);
    return clamp(lifetime * RifleChargeRate(rifle, 50.0f) / 150.0f, 0.1f, 1.0f);
}
#endif

// Avoid borrowing the state of drinks, jars, passives or engineer tools that
// happen to be equipped on the same legacy entities.
static bool Scattergun(const CTFWeaponBase *w)
{
    return IsItem(w, "tf_weapon_scattergun") || IsItem(w, "tf_weapon_soda_popper") ||
           IsItem(w, "tf_weapon_pep_brawler_blaster") || Shortstop(w);
}

static bool Automatic(const CTFWeaponBase *w)
{
    if (w->GetWeaponID() == TF_WEAPON_PISTOL_SCOUT)
        return IsItem(w, "tf_weapon_pistol") || IsItem(w, "tf_weapon_handgun_scout_secondary");
    return w->GetWeaponID() == TF_WEAPON_SMG &&
           (IsItem(w, "tf_weapon_smg") || IsItem(w, "tf_weapon_charged_smg"));
}

void MarksmanPellet(CTFWeaponBase *w, int pellet, int count, float &x, float &y)
{
    if (!w || w->m_iSfmDefinition < 0 || count <= 1)
        return;

    if (IsItem(w, "tf_weapon_shotgun") && Attr(w, "fixed_shot_pattern"))
    {
        // Panic Attack uses the SDK's wide 5 x 3 rectangle, with a small
        // variation from the per-pellet seed shared by prediction and server.
        static const float columns[] = { 0, -0.5f, -1, 0.5f, 1 };
        static const float rows[] = { 0, 0.5f, -0.5f };
        x = columns[pellet % 5] + RandomFloat(-0.07f, 0.07f);
        y = rows[(pellet / 5) % 3] + RandomFloat(-0.07f, 0.07f);
    }
    else if (pellet == 0 && gpGlobals->curtime >= w->m_flSfmNext &&
             (IsItem(w, "tf_weapon_shotgun") || Scattergun(w)))
    {
        x = y = 0;
    }
}

float MarksmanSpread(CTFWeaponBase *w, float spread)
{
    if (w->m_iSfmDefinition < 0)
        return spread;
    if (Automatic(w) && gpGlobals->curtime >= w->m_flSfmNext)
        return 0;
    if (w->m_iSfmCount > 0 && w->m_flSfmStart > 0 && Attr(w, "mult_spread_scales_consecutive"))
        spread *= RemapValClamped(float(w->m_iSfmCount.Get()), 1, 5, 1.125f, 1.5f);
    return spread;
}

// Called after a real shot, never on an empty chamber or a blocked attack.
void MarksmanShot(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || w->m_iSfmDefinition < 0)
        return;
    if (Automatic(w))
    {
        w->m_flSfmNext = gpGlobals->curtime + 1.25f;
        return;
    }
    if (!IsItem(w, "tf_weapon_shotgun") && !Scattergun(w))
        return;

    w->m_flSfmNext = gpGlobals->curtime + 0.25f;
    if (Attr(w, "mult_spread_scales_consecutive"))
    {
        w->m_iSfmCount = w->m_flSfmStart > 0 ? MIN(w->m_iSfmCount + 1, 5) : 1;
        w->m_flSfmStart = MAX(w->m_flNextPrimaryAttack.Get(), w->m_flTimeWeaponIdle.Get());
    }

    if (!Attr(w, "set_scattergun_has_knockback") || w->m_iSfmMode ||
        (p->GetFlags() & FL_ONGROUND) || (TFGameRules() && TFGameRules()->State_Get() == GR_STATE_PREROUND))
        return;

    // Replace only the forward component in view space. Strafing and the
    // vertical lift from aiming down survive the Force-a-Nature jump.
    Vector forward;
    AngleVectors(p->EyeAngles(), &forward);
    Vector velocity = p->GetAbsVelocity();
    velocity -= forward * (DotProduct(velocity, forward) + 300.0f);
    velocity.z += 50.0f;
    p->SetAbsVelocity(velocity);
#ifdef GAME_DLL
    // Legacy movement stun takes the retained fraction of movement input.
    p->m_Shared.StunPlayerMovement(0.3f, 0.0f);
#endif
    w->m_iSfmMode = 1;
}

float MarksmanSpeed(CTFPlayer *p, float speed)
{
    if (p->IsPlayerClass(TF_CLASS_SCOUT))
    {
        CTFWeaponBase *primary = SlotWeapon(p, Primary);
        if (primary && IsItem(primary, "tf_weapon_pep_brawler_blaster"))
            speed *= RemapValClamped(primary->m_flSfmMeter.Get(), 0, 100, 1.0f, 1.45f);
    }
    return speed;
}

static void DrainMeter(CTFWeaponBase *w, float perSecond)
{
    if (w->m_flSfmEnd <= 0)
        return;
    w->m_flSfmMeter = clamp((w->m_flSfmEnd - gpGlobals->curtime) * perSecond, 0.0f, 100.0f);
    if (w->m_flSfmMeter <= 0)
        w->m_flSfmEnd = 0;
}

void MarksmanTick(CTFPlayer *p, CTFWeaponBase *w)
{
    const bool active = p->GetActiveTFWeapon() == w;
    if (w->m_iSfmDefinition < 0)
        return;

    const float now = gpGlobals->curtime;
    if (w->GetWeaponID() == TF_WEAPON_SCATTERGUN)
    {
        if (IsItem(w, "tf_weapon_soda_popper"))
        {
            // Hype is available even in ItemBusyFrame during a reload. Movement
            // checks the primary's end time, including when it is holstered.
            const float drain = 12.5f * 0.75f;
            DrainMeter(w, drain);
            if (active && (p->m_nButtons & IN_ATTACK2))
            {
                if (w->m_flSfmMeter >= 100 && !w->m_flSfmEnd && p->CanAttack())
                    w->m_flSfmEnd = now + 100.0f / drain;
                p->m_nButtons &= ~IN_ATTACK2;
            }
        }
        else if (Shortstop(w) && active && w->m_flSfmStart > 0 && now >= w->m_flSfmStart)
        {
            w->m_flSfmStart = 0;
#ifdef GAME_DLL
            if (p->CanAttack())
                MarksmanPush(p, w);
#endif
        }
        else if ((p->GetFlags() & FL_ONGROUND) && w->m_iSfmMode && Attr(w, "set_scattergun_has_knockback"))
        {
            w->m_iSfmMode = 0;
        }
    }
    else if (w->GetWeaponID() == TF_WEAPON_SMG && IsItem(w, "tf_weapon_charged_smg"))
    {
        const float duration = Attr(w, "minicrit_boost_when_charged");
        if (duration > 0)
            DrainMeter(w, 100.0f / duration);
    }
    else if (w->GetWeaponID() == TF_WEAPON_SNIPERRIFLE && Attr(w, "set_buff_type") == 6)
    {
        DrainMeter(w, 10.0f);
    }
    else if (w->m_iSfmCount && IsItem(w, "tf_weapon_shotgun") && Attr(w, "mult_spread_scales_consecutive"))
    {
        if (!active || w->m_bInReload || !w->m_flSfmStart ||
            (now >= w->m_flSfmStart && !(p->m_nButtons & IN_ATTACK)))
        {
            w->m_iSfmCount = 0;
            w->m_flSfmStart = 0;
        }
    }
}

bool MarksmanFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmDefinition < 0)
        return false;

    const float now = gpGlobals->curtime;
    if (w->GetWeaponID() == TF_WEAPON_SNIPERRIFLE)
    {
        if ((p->m_nButtons & IN_RELOAD) && w->m_flSfmMeter > 1 && !RifleFocus(w) &&
            Attr(w, "set_buff_type") == 6 && p->CanAttack())
            w->m_flSfmEnd = now + w->m_flSfmMeter * 0.1f;
        return false;
    }

    if (!(p->m_nButtons & IN_ATTACK2) || w->m_flNextSecondaryAttack > now || !w->CanAttack())
        return false;

    if (w->GetWeaponID() == TF_WEAPON_SCATTERGUN && Shortstop(w))
    {
        // Stock CheckReload normally runs just after this hook. Finish a
        // completed reload before setting the timers for the shove.
        w->CheckReload();
        // The modern Scout hands have an alt-attack sequence the legacy
        // activity enum lacks. Keep the ordinary animation as a fallback.
        const int shove = w->m_iSfmHandRole >= 0 ? w->LookupActivity("ACT_SECONDARY_VM_ALTATTACK") : -1;
        if (shove > 0 && w->SendWeaponAnim(shove))
        {
            p->DoAnimationEvent(PLAYERANIMEVENT_ATTACK_SECONDARY);
            w->m_flNextPrimaryAttack = now + 0.6f;
            w->SetWeaponIdleTime(now + 0.6f);
        }
        else
            Animate(p, w, 0.6f, ACT_VM_SECONDARYATTACK);
        w->m_flNextSecondaryAttack = now + 1.5f;
        w->m_flSfmStart = now + 0.2f;
#ifdef GAME_DLL
        Support::Play(p, "Weapon_Hands.Push");
#endif
        return true;
    }
    if (w->GetWeaponID() == TF_WEAPON_SMG && IsItem(w, "tf_weapon_charged_smg"))
    {
        const float duration = Attr(w, "minicrit_boost_when_charged");
        if (w->m_flSfmMeter >= 100 && !w->m_flSfmEnd && duration > 0)
        {
            w->CheckReload();
            w->m_flSfmEnd = now + duration;
            w->m_flNextSecondaryAttack = now + 0.5f;
            return true;
        }
        // An unavailable secondary shouldn't suppress primary fire.
        p->m_nButtons &= ~IN_ATTACK2;
    }
    return false;
}
}
