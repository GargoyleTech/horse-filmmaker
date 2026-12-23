#include "cbase.h"
#ifdef SFM_TF_GAME
#include "weapon_runtime.h"
#include "covert.h"
#include "ordnance.h"
#include "support.h"
#include "throwables.h"
#include "tf_weapon_sniperrifle.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "ienginevgui.h"
#include "weapon_selection.h"
#include <vgui/IScheme.h>
#include <vgui/ISurface.h>
#include <vgui_controls/Panel.h>

extern bool ToolFramework_IsGameInputEnabled();

namespace SfmTf
{
// The same stock entity can back a shotgun, a lunchbox or a metal-powered
// gun. Use the live definition and keep the Engineer's existing metal panel.
bool ReplacesAmmoHud(const CTFWeaponBase *weapon)
{
    if (!weapon || weapon->m_iSfmDefinition < 0) return false;
    if (weapon->GetPrimaryAmmoType() == TF_AMMO_METAL || UsesMeter(weapon) || Passive(weapon))
        return true;

    // Display total arrows or bolts instead of the backing weapon's clip.
    return IsItem(weapon, "tf_weapon_compound_bow") || IsItem(weapon, "tf_weapon_crossbow");
}

namespace
{
// A negative fraction means text only. Never infer a percentage or deadline
// from a field without identifying the weapon first (e.g. shield Ready is a
// button latch, and a spun-up minigun's Meter holds a fractional ammo cost).
struct Readout
{
    const wchar_t *label = nullptr;
    wchar_t value[24]{};
    float fraction = -1.0f;
    bool warning = false;
    bool timed = false;
};

Readout Percent(const wchar_t *label, float fraction)
{
    Readout row{label};
    row.fraction = clamp(fraction, 0.0f, 1.0f);
    const int percent = row.fraction >= 1.0f ? 100 : MIN(99, int(row.fraction * 100.0f + 0.0001f));
    V_snwprintf(row.value, ARRAYSIZE(row.value), L"%d%%", percent);
    return row;
}

Readout Timer(const wchar_t *label, float left, float fraction = -1.0f)
{
    if (left <= 0.0f) return {};
    Readout row{label};
    row.timed = true;
    row.fraction = fraction;
    V_snwprintf(row.value, ARRAYSIZE(row.value), L"%.1fs", ceilf(left * 10.0f) * 0.1f);
    return row;
}

Readout Counter(const wchar_t *label, int count, int capacity = 0, float fraction = -1.0f)
{
    Readout row{label};
    row.fraction = fraction;
    if (capacity > 0)
        V_snwprintf(row.value, ARRAYSIZE(row.value), L"%d / %d", count, capacity);
    else
        V_snwprintf(row.value, ARRAYSIZE(row.value), L"%d", count);
    return row;
}

Readout StatusText(const wchar_t *label, const wchar_t *value, bool warning = false)
{
    Readout row{label};
    V_wcsncpy(row.value, value, sizeof(row.value));
    row.warning = warning;
    return row;
}

Readout ThrowableReadout(CTFWeaponBase *w, Throwables::Kind kind, bool active)
{
    using Throwables::Kind;
    const wchar_t *name = L"Food";
    switch (kind)
    {
    case Kind::Jar:      name = L"Jarate"; break;
    case Kind::Milk:     name = L"Milk"; break;
    case Kind::Gas:      name = L"Gas"; break;
    case Kind::Cleaver:  name = L"Cleaver"; break;
    case Kind::Baseball: name = L"Baseball"; break;
    case Kind::Ornament: name = L"Ornament"; break;
    case Kind::Bonk:     name = L"Bonk!"; break;
    case Kind::Cola:     name = L"Crit-a-Cola"; break;
    case Kind::Sandwich:
    case Kind::Robot:
    case Kind::Festive:  name = L"Sandvich"; break;
    case Kind::Chocolate: name = L"Dalokohs"; break;
    case Kind::Fishcake: name = L"Fishcake"; break;
    case Kind::Steak:    name = L"Steak"; break;
    case Kind::Banana:   name = L"Banana"; break;
    default: break;
    }
    const float now = gpGlobals->curtime;
    if (active && w->m_iSfmMode == Throwables::WindingUp) return StatusText(name, L"Throwing");
    if (active && w->m_iSfmMode == Throwables::Drinking) return StatusText(name, L"Drinking");
    if (active && w->m_iSfmMode >= Throwables::Bite1) return StatusText(name, L"Eating");
    // A food bonus can outlast the recharge. Show the item's availability
    // when held and the remaining effect while another weapon is equipped.
    if (!active && w->m_flSfmEnd > now)
        return Timer(Throwables::Bar(kind) ? L"Max health" : name, w->m_flSfmEnd - now);
    if (!w->m_iSfmCount)
    {
        const float meter = w->m_flSfmMeter * 0.01f;
        if (active && kind == Kind::Gas && w->m_flSfmReady == 0) return Percent(name, meter);
        return Timer(name, w->m_flSfmReady - now, meter);
    }
    return active && w->m_iSfmMode == Throwables::Idle ? StatusText(name, L"Ready") : Readout{};
}

Readout WeaponReadout(CTFPlayer *player, CTFWeaponBase *w, bool active)
{
    const char *entity = WeaponEntity(w->m_iSfmDefinition);
    const auto is = [entity](const char *name) { return !Q_stricmp(entity, name); };
    const float now = gpGlobals->curtime;
    const float ready = w->m_flSfmReady - now;
    const float left = w->m_flSfmEnd - now;
    const float meter = w->m_flSfmMeter * 0.01f;
    const int mode = w->m_iSfmMode;
    const int count = w->m_iSfmCount;

    if (is("tf_wearable_demoshield"))
        return Percent(L"Charge", meter);
    if (is("tf_wearable_razorback"))
        return Timer(L"Razorback", ready, meter);
    if (is("tf_weapon_parachute"))
        return mode == Support::Open ? StatusText(L"Parachute", L"Open") : Readout{};
    if (is("tf_weapon_rocketpack"))
    {
        if (active && (mode == Support::GroundLaunch || mode == Support::AirLaunch))
            return Timer(L"Launch", left);
        if (active || count < 2) return Counter(L"Jetpack", count, 2, meter);
        return {};
    }
    if (is("tf_weapon_buff_item"))
    {
        if (mode == Support::Draining) return Timer(L"Banner", left, meter);
        if (mode == Support::Raising || mode == Support::Sounded)
            return StatusText(L"Banner", ready > 0 ? L"Raising" : L"Release");
        return active || meter > 0 ? Percent(L"Rage", meter) : Readout{};
    }

    if (is("tf_weapon_compound_bow") && active)
    {
        const wchar_t *label = count ? L"Fire arrow" : L"Draw";
        if (w->m_flSfmStart <= 0)
            return count ? StatusText(label, L"Lit") : Timer(L"Nock arrow", ready);
        if (now - w->m_flSfmStart >= 5.0f) return StatusText(label, L"Unsteady", true);
        return Percent(label, w->m_flSfmMeter);
    }
    if (is("tf_weapon_crossbow")) return Timer(L"Crossbow", ready);
    if (w->GetWeaponID() == TF_WEAPON_BUILDER && active && mode == 1 && player->IsPlayerClass(TF_CLASS_ENGINEER))
        return StatusText(L"Building", L"Carrying");
    if (is("tf_weapon_cannon") && active && w->m_flSfmStart > 0)
        return Timer(L"Fuse", left, left / MAX(0.01f, w->m_flSfmEnd - w->m_flSfmStart));
    if (is("tf_weapon_particle_cannon") || is("tf_weapon_raygun") || is("tf_weapon_drg_pomson"))
    {
        if (!active) return {};
        if (mode == ChargingPlasma && left > 0)
            return Timer(L"Plasma", left, 1.0f - left / MAX(0.01f, w->m_flSfmEnd - w->m_flSfmStart));
        // All three start full and spend five of twenty energy per shot.
        // PomsonFrame maintains Count but doesn't populate Meter.
        const int shots = mode == OrdnanceNew ? 4 : clamp(count, 0, 4);
        Readout row = Counter(L"Energy", shots, 4, shots * 0.25f);
        const float next = w->m_flSfmNext - now;
        if (next > 0 && (mode == Recharging || is("tf_weapon_drg_pomson")))
            V_snwprintf(row.value, ARRAYSIZE(row.value), L"%d/4   %.1fs", shots, ceilf(next * 10.0f) * 0.1f);
        return row;
    }
    if (w->GetWeaponID() == TF_WEAPON_ROCKETLAUNCHER && active && Attr(w, "auto_fires_full_clip") &&
        (mode == LoadingRockets || mode == Overloading))
    {
        const bool full = mode == Overloading || w->Clip1() >= w->GetMaxClip1() ||
                          player->GetAmmoCount(w->GetPrimaryAmmoType()) <= 0;
        Readout row = Timer(full ? L"Overload" : L"Load rocket", w->m_flSfmNext - now);
        row.warning = full;
        return row;
    }
    if (is("tf_weapon_rocketlauncher_fireball") && active)
        return Percent(L"Pressure", meter);
    if (is("tf_weapon_flamethrower") && Attr(w, "burn_damage_earns_rage"))
    {
        if (mode == 2) return Timer(L"Crits", left, meter);
        if (mode == 1) return StatusText(L"Mmmph", L"Taunt");
        return active || meter > 0 ? Percent(L"Mmmph", meter) : Readout{};
    }

    if (is("tf_weapon_soda_popper") || is("tf_weapon_charged_smg") ||
        (w->GetWeaponID() == TF_WEAPON_SNIPERRIFLE && Attr(w, "set_buff_type") == 6))
    {
        const wchar_t *name = is("tf_weapon_soda_popper") ? L"Hype" :
                              is("tf_weapon_charged_smg") ? L"Mini-crits" : L"Focus";
        if (left > 0) return Timer(name, left, meter);
        return active || meter > 0 ? Percent(name, meter) : Readout{};
    }
    if (is("tf_weapon_pep_brawler_blaster") && (active || meter > 0))
        return Percent(L"Boost", meter);
    if (is("tf_weapon_sniperrifle_classic") && active && !player->m_Shared.InCond(TF_COND_ZOOMED))
    {
        auto *rifle = dynamic_cast<CTFSniperRifle *>(w);
        if (rifle && rifle->GetHUDDamagePerc() > 0) return Percent(L"Charge", rifle->GetHUDDamagePerc());
    }
    if (is("tf_weapon_sniperrifle_decap") || (is("tf_weapon_sword") && Attr(w, "decapitate_type")))
        return active || count > 0 ? Counter(L"Heads", count) : Readout{};
    if (is("tf_weapon_rocketlauncher_airstrike") && (active || count > 0))
        return Counter(L"Clip bonus", count, int(Attr(w, "clipsize_increase_on_kill")));
    if (w->GetWeaponID() == TF_WEAPON_BONESAW && (active || count > 0) && Attr(w, "ubercharge_preserved_on_spawn_max"))
        return Counter(L"Organs", count);
    if (active && mode && is("tf_weapon_stickbomb"))
        return StatusText(L"Caber", L"Spent");

    if (w->GetWeaponID() == TF_WEAPON_INVIS)
    {
        if (CovertFeignReady(player)) return StatusText(L"Dead Ringer", L"Armed");
        return Timer(L"Feign boost", left);
    }
    if (is("tf_weapon_revolver") && active && ready > 0 && Attr(w, "set_weapon_mode") == 1)
        return Timer(L"Headshot", ready, 1.0f - ready);
    if (w->GetWeaponID() == TF_WEAPON_KNIFE)
    {
        const float melt = Attr(w, "melts_in_fire");
        if (melt > 0) return Timer(L"Spy-cicle", ready, 1.0f - ready / melt);
        if (Attr(w, "speed_boost_on_kill")) return Timer(L"Speed boost", left);
    }
    if (w->GetWeaponID() == TF_WEAPON_MEDIGUN && active)
    {
        auto *gun = dynamic_cast<CWeaponMedigun *>(w);
        if (gun && ChargeKind(gun) == VaccinatorCharge && mode >= 0 && mode < ResistCount)
        {
            static const wchar_t *const resist[] = { L"Bullet resist", L"Blast resist", L"Fire resist" };
            return Counter(resist[mode], int(gun->GetChargeLevel() / ChargeThreshold(gun)), 4);
        }
    }
    if (active && mode && Attr(w, "alt_fire_teleport_to_spawn"))
        return Timer(mode == 1 ? L"Destination" : mode == 2 ? L"Spawn" : L"Exit", left);
    if ((active || count > 0) && is("tf_weapon_flaregun_revenge"))
        return Counter(L"Revenge crits", count);
    if (count > 0 && (Attr(w, "sentry_killed_revenge") || Attr(w, "sapper_kills_collect_crits")))
        return Counter(L"Revenge crits", count);

    if ((active || ready > 0 || left > 0) && (w->m_iSfmSlot == Secondary || w->m_iSfmSlot == Melee))
    {
        const auto kind = Throwables::Identify(w);
        if (kind != Throwables::Kind::None) return ThrowableReadout(w, kind, active);
    }
    return {};
}

// SFM can paint the editor's player camera without another HUD Think. The
// movie and poster exporters also disable game input before drawing samples.
bool GameView()
{
    return ToolFramework_IsGameInputEnabled() && !enginevgui->IsGameUIVisible() &&
           !engine->IsPlayingDemo() && !engine->IsTakingScreenshot() && !engine->IsDrawingLoadingImage();
}

bool SelectingWeapon()
{
    auto *selection = GetHudWeaponSelection();
    return selection && selection->IsActive();
}

class CHudSfmWeapons : public CHudElement, public vgui::Panel
{
    DECLARE_CLASS_SIMPLE(CHudSfmWeapons, vgui::Panel);

public:
    CHudSfmWeapons(const char *name) : CHudElement(name), BaseClass(GetClientMode()->GetViewport(), name)
    {
        SetVisible(false);
        SetMouseInputEnabled(false);
        SetKeyBoardInputEnabled(false);
        SetHiddenBits(HIDEHUD_PLAYERDEAD | HIDEHUD_WEAPONSELECTION | HIDEHUD_MISCSTATUS);
    }

    void Init() override
    {
        usermessages->HookMessage(SfmTf::FeignMessage, SfmTf::CovertFeignNotice);
    }

    bool WantsHudLayoutEntry() const override { return false; }

    bool ShouldDraw() override
    {
        if (!CHudElement::ShouldDraw() || !GameView()) return false;
        auto *player = CTFPlayer::GetLocalTFPlayer();
        if (!player || !player->IsAlive() || player->IsObserver()) return false;
        auto *held = player->GetActiveTFWeapon();
        const bool selecting = SelectingWeapon();
        if (selecting && !ReplacesAmmoHud(held)) return false;
        if (selecting != besideSelection)
        {
            besideSelection = selecting;
            InvalidateLayout();
        }

        // Keep the active item nearest the ammo HUD. A running timer gets
        // the other row ahead of stored heads, crits or a passive bonus.
        int priorities[2]{};
        const bool bow = IsItem(held, "tf_weapon_compound_bow");
        if (bow || IsItem(held, "tf_weapon_crossbow"))
        {
            // LoadRound transfers one round from reserve to the chamber.
            // The displayed total should only fall when a shot is fired.
            const int type = held->GetPrimaryAmmoType();
            const int reserve = type >= 0 ? player->GetAmmoCount(type) : 0;
            rows[0] = Counter(bow ? L"Arrows" : L"Bolts", reserve + MAX(0, held->Clip1()));
            priorities[0] = 4;
        }
        for (int i = 0; i < player->WeaponCount(); ++i)
        {
            auto *w = dynamic_cast<CTFWeaponBase *>(player->GetWeapon(i));
            if (!w || w->m_iSfmDefinition < 0) continue;
            const bool active = w == held;
            if (selecting && !active) continue;
            const Readout row = WeaponReadout(player, w, active);
            if (!row.label) continue;
            const int priority = active ? 3 : row.timed ? 2 : 1;
            if (priority > priorities[0])
            {
                rows[1] = rows[0];
                priorities[1] = priorities[0];
                rows[0] = row;
                priorities[0] = priority;
            }
            else if (priority > priorities[1])
            {
                rows[1] = row;
                priorities[1] = priority;
            }
        }
        if (!priorities[1]) rows[1] = {};
        return priorities[0] != 0;
    }

    void ApplySchemeSettings(vgui::IScheme *scheme) override
    {
        BaseClass::ApplySchemeSettings(scheme);
        SetPaintBackgroundEnabled(false);
        SetPaintBorderEnabled(false);
        font = scheme->GetFont("HudFontSmall", true);
        if (!font) font = scheme->GetFont("DefaultBold", true);
    }

    void PerformLayout() override
    {
        BaseClass::PerformLayout();
        int width, height;
        GetHudSize(width, height);
        padding = MAX(2, height * 3 / 480);
        const int rowHeight = (font ? vgui::surface()->GetFontTall(font) : 0) + padding * 3;
        int textWidth = 0, textHeight = 0;
        if (font) vgui::surface()->GetTextSize(font, L"Bullet resist   4 / 4", textWidth, textHeight);
        // Leave the right-hand slot column clear during the spawn demo and
        // weapon selection, without losing the held weapon's only ammo row.
        const int margin = height * (besideSelection ? 132 : 12) / 480;
        const int panelWidth = MIN(width - margin, MAX(height * 124 / 480, textWidth + 4 * padding));
        SetBounds(width - panelWidth - margin, height - height * 92 / 480 - rowHeight * 2,
                  panelWidth, rowHeight * 2);
    }

    void Paint() override
    {
        if (!font || !GameView() || besideSelection != SelectingWeapon()) return;
        auto *surface = vgui::surface();
        surface->DrawSetTextFont(font);
        const int width = GetWide();
        const int height = GetTall() / 2;
        for (int i = 0; i < 2; ++i)
        {
            const Readout &row = rows[i];
            if (!row.label) continue;
            const int y = (1 - i) * height;
            const Color accent = row.warning ? Color(255, 137, 96, 255) : Color(255, 208, 120, 255);
            surface->DrawSetColor(38, 34, 30, 184);
            surface->DrawFilledRect(0, y, width, y + height - 1);
            if (row.fraction >= 0)
            {
                const int barY = y + height - padding;
                surface->DrawSetColor(117, 105, 90, 210);
                surface->DrawFilledRect(0, barY, width, y + height - 1);
                surface->DrawSetColor(accent);
                surface->DrawFilledRect(0, barY, int(width * clamp(row.fraction, 0.0f, 1.0f)), y + height - 1);
            }
            int valueWidth, valueHeight;
            surface->GetTextSize(font, row.value, valueWidth, valueHeight);
            surface->DrawSetTextColor(245, 236, 216, 255);
            surface->DrawSetTextPos(padding * 2, y + padding);
            surface->DrawPrintText(row.label, int(wcslen(row.label)));
            surface->DrawSetTextColor(accent);
            surface->DrawSetTextPos(width - padding * 2 - valueWidth, y + padding);
            surface->DrawPrintText(row.value, int(wcslen(row.value)));
        }
    }

private:
    Readout rows[2];
    vgui::HFont font = 0;
    int padding = 2;
    bool besideSelection = false;
};

DECLARE_HUDELEMENT(CHudSfmWeapons);
}
}
#endif // SFM_TF_GAME
