#include "cbase.h"
#include "c_tf_player.h"
#include "igamesystem.h"
#include "ienginevgui.h"
#include "local_session.h"
#include "inventory.h"
#ifdef SFM_TF_PAINT
#include "paint/preview.h"
#endif
#include "diagnostics.h"
#include "tier0/icommandline.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/CheckButton.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include <algorithm>
#include <vector>

extern bool SfmClientTrace(const char *stage, bool result);

namespace
{
using namespace SfmTf;

const char *classes[] = {"", "Scout", "Sniper", "Soldier", "Demoman", "Medic", "Heavy", "Pyro", "Spy", "Engineer"};
const char *positions[] = {"Primary", "Secondary", "Melee", "Action", "Building", "PDA", "PDA 2", "Cosmetic 1", "Cosmetic 2", "Cosmetic 3"};
const int order[] = {1, 3, 7, 4, 6, 9, 5, 2, 8};
const Color cream(242, 234, 211, 255);
const Color orange(181, 84, 50, 255);
const Color dim(74, 68, 61, 255);
const Color muted(191, 179, 159, 255);
const Color charcoal(40, 37, 34, 255);

bool showSlot(int playerClass, int slot)
{
    if (slot == Primary) return playerClass != TF_CLASS_SPY;
    if (slot >= Building && slot < Cosmetic1)
        return playerClass == TF_CLASS_SPY || playerClass == TF_CLASS_ENGINEER;
    return true;
}

const char *slotTitle(int playerClass, int slot)
{
    if (playerClass == TF_CLASS_SPY)
    {
        if (slot == Secondary) return "Revolver";
        if (slot == Building) return "Sapper";
        if (slot == Pda) return "Disguise kit";
        if (slot == Pda2) return "Watch";
    }
    if (playerClass == TF_CLASS_ENGINEER && slot == Pda2) return "Destruction";
    return positions[slot];
}

void itemName(const ItemView &item, wchar_t (&name)[192])
{
    auto *localized = item.token[0] == '#' ? g_pVGuiLocalize->Find(item.token) : nullptr;
    if (localized) V_wcsncpy(name, localized, sizeof(name));
    else V_UTF8ToUnicode(item.name, name, sizeof(name));
}

bool matches(const ItemView &item, const wchar_t *term)
{
    wchar_t name[192]{};
    itemName(item, name);
    const auto length = wcslen(term);
    for (const wchar_t *cursor = name; *cursor; ++cursor)
        if (!_wcsnicmp(cursor, term, length)) return true;
    if (item.paintLabel[0])
    {
        V_UTF8ToUnicode(item.paintLabel, name, sizeof(name));
        for (const wchar_t *cursor = name; *cursor; ++cursor)
            if (!_wcsnicmp(cursor, term, length)) return true;
    }
    return false;
}

const char *statusText()
{
    switch (State())
    {
    case Status::NoContent: return "TF2 item schema unavailable. Check the mounted TF2 installation.";
    case Status::NoSdk: return "Offline build. Enable the TF2 SDK to load your backpack.";
    case Status::Offline: return "Sign in to Steam and launch SFM with Steam enabled.";
    case Status::Requesting: return "Loading your TF2 backpack from Steam...";
    case Status::Denied: return "Steam declined inventory access for this account or application.";
    case Status::Failed: return "Unable to load inventory. Try Refresh in a moment.";
    case Status::NoTicket: return "Steam gave no sign-in ticket. Restart Steam, then reopen SFM.";
    case Status::Ready: return Count() ? "" : "Your backpack is empty.";
    default: return "Inventory closed.";
    }
}

void requestInventory()
{
    bool offline = CommandLine()->FindParm("-nosteam") != 0;
    char language[64]{};
    engine->GetUILanguage(language, sizeof(language));
    Open(engine->GetGameDirectory(), offline, offline ? 0 : engine->GetAppID(), language);
}

class ItemButton : public vgui::Button
{
    DECLARE_CLASS_SIMPLE(ItemButton, vgui::Button);
    int texture = -1;
#ifdef SFM_TF_PAINT
    Paint::Preview *preview = nullptr;
#endif
    char icon[260]{};
    Color accent = cream;
    uint32_t redPaint = 0, bluePaint = 0;
    bool active = false;
    bool compact = false;
    wchar_t details[288]{};
public:
    uint64_t id = 0;

    ItemButton(vgui::Panel *parent, const char *name, const char *command)
        : BaseClass(parent, name, "", parent, command)
    {
        SetContentAlignment(vgui::Label::a_south);
        SetTextInset(0, -5);
        SetButtonBorderEnabled(false);
    }

    ~ItemButton()
    {
        if (texture >= 0 && vgui::surface()) vgui::surface()->DestroyTextureID(texture);
    }

    void assign(const ItemView *item, const char *fallback, bool selected)
    {
        id = item ? item->id : 0;
        redPaint = item ? item->redPaint : 0;
        bluePaint = item ? item->bluePaint : 0;
#ifdef SFM_TF_PAINT
        if (!preview && item && item->paint.kit >= 0)
            preview = vgui::SETUP_PANEL(new Paint::Preview(this));
        if (preview) preview->assign(item);
#endif
        active = selected;
        details[0] = 0;
        if (item)
        {
            wchar_t text[192]{};
            itemName(*item, text);
            SetText(text, true);
            if (item->paintLabel[0])
            {
                wchar_t finish[128]{};
                V_UTF8ToUnicode(item->paintLabel, finish, sizeof(finish));
                _snwprintf_s(details, _TRUNCATE, L"%s     /     %s     /     Backpack slot %u",
                             text, finish, item->position);
            }
            else if (item->id)
                swprintf_s(details, L"%s     /     Level %u     /     Quantity %u     /     Backpack slot %u",
                           text, item->level, item->quantity, item->position);
            else swprintf_s(details, L"%s     /     Stock", text);
        }
        else SetText(fallback);
        SetContentAlignment(item ? vgui::Label::a_south : vgui::Label::a_center);
        V_strncpy(icon, item ? item->icon : "", sizeof(icon));
        accent = item ? cream : muted;
        if (item && item->quality == 3) accent = Color(125, 168, 218, 255);
        if (item && item->quality == 5) accent = Color(201, 147, 243, 255);
        if (item && item->quality == 6) accent = Color(255, 215, 75, 255);
        if (item && item->quality == 11) accent = Color(245, 155, 85, 255);
        if (item && item->quality == 13) accent = Color(199, 223, 121, 255);
        SetDefaultColor(accent, active ? Color(85, 60, 46, 255) : Color(58, 53, 48, 255));
        SetArmedColor(cream, Color(116, 96, 76, 255));
        SetDepressedColor(cream, orange);
        SetVisible(true);
    }

    const wchar_t *hint() const { return details; }

    void backpackCell(const ItemView *item, bool equipped, bool colorBorder)
    {
        compact = true;
        assign(item, "", equipped);
        if (!colorBorder) accent = dim;
        if (icon[0]) SetText("");
        SetEnabled(item != nullptr);
        SetDefaultColor(accent, Color(36, 33, 31, 255));
    }

    void Paint() override
    {
        auto *surface = vgui::surface();
        if (compact && details[0])
        {
            surface->DrawSetColor(IsArmed() ? cream : accent);
            surface->DrawOutlinedRect(0, 0, GetWide(), GetTall());
        }
        if (active)
        {
            surface->DrawSetColor(232, 131, 77, 255);
            surface->DrawOutlinedRect(0, 0, GetWide(), GetTall());
            surface->DrawOutlinedRect(1, 1, GetWide() - 1, GetTall() - 1);
        }
        int width = MIN(GetWide() - 8, (GetTall() - (compact ? 4 : 24)) * 128 / 82);
        int left = (GetWide() - width) / 2;
        int top = compact ? (GetTall() - width * 82 / 128) / 2 : 2;
        bool showIcon = width > 0;
#ifdef SFM_TF_PAINT
        if (preview)
        {
            bool visible = width > 0 && preview->ready();
            if (visible) preview->SetBounds(left, top, width, width * 82 / 128);
            preview->SetVisible(visible);
            showIcon = showIcon && !visible;
        }
#endif
        if (icon[0] && showIcon)
        {
            if (texture < 0) texture = surface->CreateNewTextureID();
            surface->DrawSetTextureFile(texture, icon, 1, false);
            surface->DrawSetColor(255, 255, 255, 255);
            surface->DrawTexturedRect(left, top, left + width, top + width * 82 / 128);
        }
        if (redPaint)
        {
            const int right = GetWide() - 7;
            const int left = right - (redPaint == bluePaint ? 12 : 24);
            surface->DrawSetColor(cream);
            surface->DrawOutlinedRect(left - 1, 6, right + 1, 20);
            surface->DrawSetColor(redPaint >> 16, (redPaint >> 8) & 255, redPaint & 255, 255);
            surface->DrawFilledRect(left, 7, left + 12, 19);
            if (redPaint != bluePaint)
            {
                surface->DrawSetColor(bluePaint >> 16, (bluePaint >> 8) & 255, bluePaint & 255, 255);
                surface->DrawFilledRect(left + 12, 7, right, 19);
            }
        }
        BaseClass::Paint();
    }
};

#include "sdk_backpack_panel.inl"

class TfLoadout : public vgui::Frame
{
    DECLARE_CLASS_SIMPLE(TfLoadout, vgui::Frame);
    static const int columns = 6, rows = 4, pageSize = rows * columns;
    CBackpackPanel *backpackPanel = nullptr;
    bool browsing() const { return selectedSlot < 0 && backpackPanel && backpackPanel->available(); }
    vgui::Button *classButtons[10]{};
    vgui::Button *reset, *all, *painted, *prev, *next, *restore, *refresh, *done;
    vgui::Label *status, *caption, *pages, *description, *emptyTitle, *emptyHint, *searchLabel;
    vgui::TextEntry *search;
    wchar_t filter[65]{};
    ItemButton *hover = nullptr;
    bool hoveringRestore = false;
    vgui::Label *slotLabels[SlotCount];
    ItemButton *slots[SlotCount], *cells[pageSize];
    int playerClass = 1, selectedSlot = Primary, page = 0;
    unsigned displayed = 0;
    bool firstPaint = false;
    CUtlVector<int> visibleItems;

    bool includeItem(int index)
    {
        if (selectedSlot >= 0 && !Fits(index, playerClass, selectedSlot)) return false;
        if (!filter[0]) return true;
        ItemView item{};
        if (!Inspect(index, playerClass, item)) return false;
        if (!_wcsicmp(filter, L"#painted")) return item.redPaint != 0 || item.paint.kit >= 0;
        if (!_wcsicmp(filter, L"#equipped"))
        {
            for (auto *slot : slots)
                if (slot->IsVisible() && slot->id == item.id) return true;
            return false;
        }
        return matches(item, filter);
    }

    void resetHint()
    {
        description->SetText(selectedSlot < 0 ? "Choose an item to find a compatible slot." :
                                               "Choose a slot above, then select an item to equip.");
        description->SetVisible(visibleItems.Count() > 0);
    }

    vgui::Button *button(const char *title, const char *action)
    {
        auto *control = vgui::SETUP_PANEL(new vgui::Button(this, action, title, this, action));
        control->SetContentAlignment(vgui::Label::a_center);
        control->SetButtonBorderEnabled(false);
        control->SetDefaultColor(cream, dim);
        control->SetArmedColor(cream, orange);
        control->SetDepressedColor(cream, orange);
        return control;
    }

    vgui::Label *label(const char *title)
    {
        auto *control = vgui::SETUP_PANEL(new vgui::Label(this, title, title));
        control->SetFgColor(cream);
        return control;
    }

public:
    TfLoadout() : BaseClass(nullptr, "SfmTfLoadout")
    {
        SetParent(enginevgui->GetPanel(PANEL_GAMEUIDLL));
        SetAutoDelete(false);
        SetDeleteSelfOnClose(false);
        SetTitleBarVisible(false);
        SetMoveable(false);
        SetSizeable(false);
        SetPaintBorderEnabled(false);
        SetVisible(false);
        for (int current = 1; current < 10; ++current)
            classButtons[current] = button(classes[current], VarArgs("class%d", current));
        all = button("Backpack [B]", "backpack");
        painted = button("Painted [P]", "painted");
        prev = button("< Prev", "prev");
        next = button("Next >", "next");
        reset = button("Use stock", "reset");
        restore = button("Restore class", "restore");
        refresh = button("Refresh", "refresh");
        done = button("Done", "done");
        status = label("Inventory");
        caption = label("Loadout");
        pages = label("Page");
        description = label("Selection");
        emptyTitle = label("No items");
        emptyHint = label("Help");
        searchLabel = label("Search");
        search = vgui::SETUP_PANEL(new vgui::TextEntry(this, "ItemSearch"));
        search->SetMaximumCharCount(64);
        search->SetCatchEnterKey(true);
        emptyTitle->SetContentAlignment(vgui::Label::a_center);
        emptyHint->SetContentAlignment(vgui::Label::a_center);
        description->SetContentAlignment(vgui::Label::a_center);
        pages->SetContentAlignment(vgui::Label::a_center);
        for (int slot = 0; slot < SlotCount; ++slot)
        {
            slotLabels[slot] = label(positions[slot]);
            slotLabels[slot]->SetContentAlignment(vgui::Label::a_center);
            slots[slot] = vgui::SETUP_PANEL(new ItemButton(this, positions[slot], VarArgs("slot%d", slot)));
        }
        for (int cell = 0; cell < pageSize; ++cell)
        {
            char command[24];
            V_snprintf(command, sizeof(command), "pick%d", cell);
            cells[cell] = vgui::SETUP_PANEL(new ItemButton(this, command, command));
        }
        backpackPanel = vgui::SETUP_PANEL(new CBackpackPanel(this));
    }

    void PerformLayout() override
    {
        BaseClass::PerformLayout();
        int width, height;
        vgui::surface()->GetScreenSize(width, height);
        width = MIN(width, 1320);
        height = MIN(height, 900);
        SetSize(width, height);
        MoveToCenterOfScreen();
        if (backpackPanel) backpackPanel->SetBounds(0, 49, width, height - 109);
        const int step = (width - 28) / 10;
        for (int index = 0; index < 9; ++index)
            classButtons[order[index]]->SetBounds(16 + index * step, 12, step - 4, 34);
        all->SetBounds(16 + 9 * step, 12, step - 4, 34);
        int count = 0;
        for (int slot = 0; slot < SlotCount; ++slot)
            if (showSlot(playerClass, slot)) ++count;
        int slotWidth = (width - 28) / count;
        int slotHeight = (height - 215) / 5;
        int left = 16;
        for (int slot = 0; slot < SlotCount; ++slot)
        {
            if (!showSlot(playerClass, slot)) continue;
            slotLabels[slot]->SetBounds(left, 49, slotWidth - 4, 24);
            slots[slot]->SetBounds(left, 73, slotWidth - 4, slotHeight);
            left += slotWidth;
        }
        int top = 84 + slotHeight;
        const int searchWidth = MIN(255, width / 5);
        const int searchLeft = width - searchWidth - 150;
        caption->SetBounds(16, top, searchLeft - 82, 30);
        searchLabel->SetBounds(searchLeft - 56, top, 55, 30);
        search->SetBounds(searchLeft, top, searchWidth, 30);
        reset->SetBounds(width - 138, top, 122, 30);
        painted->SetBounds(width - 138, top, 122, 30);
        top += 41;
        int cellWidth = (width - 28) / columns;
        int cellHeight = (height - top - 84) / rows;
        for (int cell = 0; cell < pageSize; ++cell)
            cells[cell]->SetBounds(16 + (cell % columns) * cellWidth, top + (cell / columns) * cellHeight,
                                   cellWidth - 4, cellHeight - 4);
        const int middle = top + 2 * cellHeight;
        emptyTitle->SetBounds(16, middle - 28, width - 32, 34);
        emptyHint->SetBounds(16, middle + 9, width - 32, 24);
        description->SetBounds(16, height - 84, width - 32, 25);
        const int restoreWidth = clamp(width - 520, 100, 156);
        status->SetBounds(16, height - 47, width - 253 - restoreWidth, 34);
        prev->SetBounds(16, height - 47, 80, 34);
        pages->SetBounds(96, height - 47, 102, 34);
        next->SetBounds(198, height - 47, 80, 34);
        restore->SetBounds(width - 234 - restoreWidth, height - 47, restoreWidth, 34);
        refresh->SetBounds(width - 226, height - 47, 96, 34);
        done->SetBounds(width - 122, height - 47, 106, 34);
    }

    void show(int current, bool backpack)
    {
        if (current > 0 && current < 10) playerClass = current;
        selectedSlot = backpack ? -1 : (playerClass == TF_CLASS_SPY ? Secondary : Primary);
        page = 0;
        filter[0] = 0;
        search->SetText("");
        firstPaint = true;
        if (backpackPanel) backpackPanel->SetVisible(false);
        if (State() != Status::Ready) requestInventory();
        enginevgui->ActivateGameUI();
        Activate();
        SetBgColor(charcoal);
        SetKeyBoardInputEnabled(true);
        SetMouseInputEnabled(true);
        InvalidateLayout(true);
        rebuild();
    }

    void hide()
    {
        SfmClientTrace("TF loadout closed", true);
        SetVisible(false);
        engine->ClientCmd_Unrestricted("gameui_hide");
    }

    void Paint() override
    {
        auto *surface = vgui::surface();
        surface->DrawSetColor(charcoal);
        surface->DrawFilledRect(0, 0, GetWide(), GetTall());
        surface->DrawSetColor(51, 47, 43, 255);
        surface->DrawFilledRect(0, GetTall() - 60, GetWide(), GetTall());
        surface->DrawSetColor(92, 83, 74, 255);
        surface->DrawFilledRect(16, GetTall() - 60, GetWide() - 16, GetTall() - 59);
        if (firstPaint)
        {
            firstPaint = false;
            SfmClientTrace("TF loadout painted", true);
        }
    }

    void rebuild()
    {
        displayed = Revision();
        hover = nullptr;
        auto *scheme = vgui::scheme()->GetIScheme(vgui::scheme()->GetScheme("ClientScheme"));
        if (!scheme) scheme = vgui::scheme()->GetIScheme(GetScheme());
        const auto heading = scheme->GetFont("HudFontMediumBold");
        const auto tab = scheme->GetFont("HudFontMediumSmall");
        const auto body = scheme->GetFont("DefaultBold");
        if (heading)
        {
            caption->SetFont(heading);
            emptyTitle->SetFont(heading);
        }
        if (tab)
        {
            all->SetFont(tab);
            done->SetFont(tab);
            restore->SetFont(tab);
            refresh->SetFont(tab);
            reset->SetFont(tab);
            painted->SetFont(tab);
            prev->SetFont(tab);
            next->SetFont(tab);
        }
        caption->SetFgColor(cream);
        emptyTitle->SetFgColor(cream);
        emptyHint->SetFgColor(muted);
        status->SetFgColor(muted);
        description->SetFgColor(cream);
        searchLabel->SetFgColor(muted);
        search->SetBgColor(Color(57, 53, 48, 255));
        search->SetFgColor(cream);
        done->SetDefaultColor(cream, orange);
        for (int current = 1; current < 10; ++current)
        {
            if (tab) classButtons[current]->SetFont(tab);
            classButtons[current]->SetDefaultColor(cream, playerClass == current ? orange : dim);
        }
        all->SetDefaultColor(cream, selectedSlot < 0 ? orange : dim);
        ItemView item{};
        for (int slot = 0; slot < SlotCount; ++slot)
        {
            const bool visible = showSlot(playerClass, slot);
            slotLabels[slot]->SetVisible(visible);
            slots[slot]->SetVisible(visible);
            if (!visible) continue;
            slotLabels[slot]->SetText(slotTitle(playerClass, slot));
            slotLabels[slot]->SetFgColor(slot == selectedSlot ? Color(245, 155, 96, 255) : muted);
            if (body)
            {
                slots[slot]->SetFont(body);
                slotLabels[slot]->SetFont(body);
            }
            bool present = Equipped(0, playerClass, slot, item) || (slot != Utility && Stock(playerClass, slot, item));
            slots[slot]->assign(present ? &item : nullptr, slot < Cosmetic1 && slot != Utility ? "Stock" : "Empty", slot == selectedSlot);
        }
        reset->SetVisible(selectedSlot >= 0 && slots[selectedSlot]->id != 0);
        reset->SetText(selectedSlot >= Cosmetic1 || selectedSlot == Utility ? "Unequip" : "Use stock");
        visibleItems.RemoveAll();
        const int total = Count();
        painted->SetVisible(selectedSlot < 0 && total > 0);
        painted->SetText(!_wcsicmp(filter, L"#painted") ? "Show all" : "Painted [P]");
        for (int index = 0; index < total; ++index)
            if (includeItem(index)) visibleItems.AddToTail(index);
        const int count = visibleItems.Count();
        const int pageCount = MAX(1, (count + pageSize - 1) / pageSize);
        page = clamp(page, 0, pageCount - 1);
        const char *selection = selectedSlot < 0 ? "Backpack" : slotTitle(playerClass, selectedSlot);
        if (total) caption->SetText(VarArgs("%s   /   %s     (%d)", classes[playerClass], selection, count));
        else caption->SetText(VarArgs("%s   /   %s", classes[playerClass], selection));
        pages->SetText(VarArgs("%d / %d", page + 1, pageCount));
        prev->SetEnabled(page > 0);
        next->SetEnabled(page + 1 < pageCount);
        refresh->SetEnabled(CanRefresh());
        restore->SetVisible(State() == Status::Ready && total > 0);
        resetHint();
        prev->SetVisible(pageCount > 1);
        next->SetVisible(pageCount > 1);
        pages->SetVisible(pageCount > 1);
        search->SetVisible(total > 0);
        searchLabel->SetVisible(total > 0);
        emptyTitle->SetVisible(count == 0);
        emptyHint->SetVisible(count == 0);
        emptyTitle->SetText(total ? (filter[0] ? "No matching items" : "No compatible items") :
            State() == Status::Requesting ? "Connecting to Steam" :
            State() == Status::Offline ? "Steam offline" :
            State() == Status::Ready ? "Empty backpack" : "Backpack unavailable");
        emptyHint->SetText(total ? (filter[0] ? "Try a different search." : "Try another slot or open Backpack to browse all items.") : statusText());
        status->SetVisible(pageCount == 1);
        status->SetText(total ? statusText() : "Stock loadout   /   Esc to return to the game");
        if (browsing())
        {
            for (auto *slot : slots) slot->SetVisible(false);
            for (auto *title : slotLabels) title->SetVisible(false);
            for (auto *cell : cells) cell->SetVisible(false);
            for (auto *control : {caption, pages, description, emptyTitle, emptyHint, searchLabel})
                control->SetVisible(false);
            for (auto *control : {prev, next, reset, painted}) control->SetVisible(false);
            search->SetVisible(false);
            status->SetVisible(true);
            if (!backpackPanel->IsVisible()) backpackPanel->open(playerClass);
            return;
        }
        backpackPanel->SetVisible(false);
        caption->SetVisible(true);
        if (firstPaint)
        {
            SfmClientTrace(*statusText() ? statusText() : "TF2 backpack ready", true);
            TraceInventory("visible items", count);
        }
        for (int cell = 0; cell < pageSize; ++cell)
        {
            const int entry = page * pageSize + cell;
            if (entry < count && Inspect(visibleItems[entry], playerClass, item))
            {
                bool equipped = false;
                for (int slot = 0; slot < SlotCount; ++slot)
                    if (slots[slot]->IsVisible() && slots[slot]->id == item.id) equipped = true;
                if (body) cells[cell]->SetFont(body);
                cells[cell]->assign(&item, "", equipped);
            }
            else
            {
                cells[cell]->id = 0;
                cells[cell]->SetVisible(false);
            }
        }
    }

    void OnThink() override
    {
        BaseClass::OnThink();
        Tick();
        if (browsing())
        {
            if (displayed != Revision()) rebuild();
            refresh->SetEnabled(CanRefresh());
            return;
        }
        wchar_t term[65]{};
        search->GetText(term, sizeof(term));
        if (wcscmp(term, filter))
        {
            V_wcsncpy(filter, term, sizeof(filter));
            page = 0;
            rebuild();
        }
        if (displayed != Revision()) rebuild();
        if (refresh->IsEnabled() != CanRefresh()) refresh->SetEnabled(CanRefresh());
        ItemButton *current = nullptr;
        for (auto *cell : cells)
            if (cell->IsVisible() && cell->IsArmed()) current = cell;
        for (auto *slot : slots)
            if (slot->IsVisible() && slot->IsArmed()) current = slot;
        const bool overRestore = restore->IsArmed() && restore->IsVisible();
        if (overRestore && !hoveringRestore)
        {
            hover = nullptr;
            description->SetText("Replace this class's SFM choices with its loadout from TF2.");
            description->SetVisible(true);
        }
        else if (!overRestore && (current != hover || hoveringRestore))
        {
            hover = current;
            if (hover && hover->hint()[0])
            {
                description->SetText(hover->hint(), true);
                description->SetVisible(true);
            }
            else resetHint();
        }
        hoveringRestore = overRestore;
    }

    void OnMouseWheeled(int delta) override
    {
        if (browsing()) return backpackPanel->OnMouseWheeled(delta);
        page += delta < 0 ? 1 : -1;
        rebuild();
    }

    void OnKeyCodeTyped(vgui::KeyCode key) override
    {
        if (browsing())
        {
            if (key == KEY_ESCAPE) return hide();
            if (backpackPanel->typing()) return BaseClass::OnKeyCodeTyped(key);
            if (key == KEY_M) return OnCommand(VarArgs("class%d", playerClass));
            if (key == KEY_P || key == KEY_HOME || key == KEY_END || key == KEY_PAGEUP || key == KEY_PAGEDOWN)
                return backpackPanel->OnKeyCodeTyped(key);
        }
        if (key == KEY_ESCAPE || (key == KEY_M && !search->HasFocus())) return hide();
        if (key == KEY_B && !search->HasFocus()) return OnCommand("backpack");
        if (key == KEY_P && !search->HasFocus()) return OnCommand("painted");
        if (key == KEY_HOME && !search->HasFocus()) { page = 0; return rebuild(); }
        if (key == KEY_END && !search->HasFocus()) { page = (visibleItems.Count() - 1) / pageSize; return rebuild(); }
        if (key == KEY_PAGEUP && page > 0) return OnCommand("prev");
        if (key == KEY_PAGEDOWN && (page + 1) * pageSize < visibleItems.Count()) return OnCommand("next");
        BaseClass::OnKeyCodeTyped(key);
    }

    void OnCommand(const char *command) override
    {
        if (displayed != Revision()) return rebuild();
        if (!Q_stricmp(command, "done")) return hide();
        if (!Q_stricmp(command, "prev")) --page;
        else if (!Q_stricmp(command, "next")) ++page;
        else if (!Q_stricmp(command, "refresh")) requestInventory();
        else if (!Q_stricmp(command, "painted"))
        {
            search->SetText(!_wcsicmp(filter, L"#painted") ? L"" : L"#painted");
            return;
        }
        else if (!Q_stricmp(command, "restore"))
        {
            if (!RestoreClass(playerClass))
            {
                description->SetText("Could not restore this class. Check your local config and refresh.");
                description->SetVisible(true);
                return;
            }
        }
        else if (!Q_stricmp(command, "backpack")) { selectedSlot = -1; page = 0; }
        else if (!Q_strnicmp(command, "browse", 6) && browsing())
        {
            const int index = atoi(command + 6);
            for (int slot = 0; slot < SlotCount; ++slot)
            {
                if (!showSlot(playerClass, slot) || !Fits(index, playerClass, slot)) continue;
                selectedSlot = slot;
                if (!slots[slot]->id) break;
            }
            if (selectedSlot < 0)
            {
                status->SetText("No compatible slot for this class. Check your other equipment.");
                return;
            }
            filter[0] = 0;
            search->SetText("");
            int matchesBefore = 0;
            for (int i = 0; i < index; ++i) if (includeItem(i)) ++matchesBefore;
            page = matchesBefore / pageSize;
        }
        else if (!Q_strnicmp(command, "class", 5))
        {
            const int current = atoi(command + 5);
            if (browsing()) selectedSlot = current == TF_CLASS_SPY ? Secondary : Primary;
            if (current > 0 && current < 10) playerClass = current;
            if (selectedSlot >= 0 && !showSlot(playerClass, selectedSlot))
                selectedSlot = playerClass == TF_CLASS_SPY ? Secondary : Primary;
            InvalidateLayout(true);
            page = 0;
        }
        else if (!Q_strnicmp(command, "slot", 4))
        {
            const int slot = atoi(command + 4);
            if (slot >= 0 && slot < SlotCount && showSlot(playerClass, slot)) selectedSlot = slot;
            page = 0;
        }
        else if (!Q_strnicmp(command, "pick", 4) || !Q_stricmp(command, "reset"))
        {
            uint64_t id = 0;
            if (command[0] == 'p')
            {
                const int cell = atoi(command + 4);
                const int entry = page * pageSize + cell;
                if (cell < 0 || cell >= pageSize || !visibleItems.IsValidIndex(entry)) return;
                id = cells[cell]->id;
                if (selectedSlot < 0)
                {
                    for (int slot = 0; slot < SlotCount; ++slot)
                    {
                        if (!showSlot(playerClass, slot) || !Fits(visibleItems[entry], playerClass, slot)) continue;
                        selectedSlot = slot;
                        if (!slots[slot]->id) break;
                    }
                    if (selectedSlot < 0)
                    {
                        description->SetText("No compatible slot for this class. Check your other equipment.");
                        return;
                    }
                    page = 0;
                    for (int index = 0; index < visibleItems[entry]; ++index)
                        if (includeItem(index)) ++page;
                    page /= pageSize;
                    return rebuild();
                }
            }
            if (!Select(id, playerClass, selectedSlot))
            {
                description->SetText("Cannot equip or save that selection. Check your local config and refresh.");
                description->SetVisible(true);
                return;
            }
        }
        else return BaseClass::OnCommand(command);
        rebuild();
    }
};

vgui::DHANDLE<TfLoadout> panel;
bool actionDown = false;
int actionSent = 0;

void actionPress(const CCommand &)
{
    if (actionDown || !engine->IsInGame() || engine->IsPlayingDemo() ||
        (panel.Get() && panel->IsVisible()) || !LocalChannel(engine->GetNetChannelInfo())) return;
    actionDown = true;
    ++actionSent;
    engine->ServerCmd("sfm_tf_action_down");
}

void releaseAction()
{
    if (!actionDown) return;
    actionDown = false;
    if (engine->IsInGame() && !engine->IsPlayingDemo() && LocalChannel(engine->GetNetChannelInfo()))
        engine->ServerCmd("sfm_tf_action_up");
}

void actionRelease(const CCommand &) { releaseAction(); }
ConCommand useAction("+use_action_slot_item", actionPress, "Use the local TF action item");
ConCommand stopAction("-use_action_slot_item", actionRelease, "Release the local TF action item");

class InventorySystem : public CAutoGameSystemPerFrame
{
    unsigned sent = 0;
    bool applied = false;
public:
    InventorySystem() : CAutoGameSystemPerFrame("SFM TF inventory") {}
    void Update(float) override
    {
        Tick();
        if (sent != Revision() && engine->IsInGame() && !engine->IsPlayingDemo())
        {
            if (!LocalChannel(engine->GetNetChannelInfo()) || engine->GetLocalPlayer() <= 0) return;
            SetLocalPlayerIndex(engine->GetLocalPlayer());
            sent = Revision();
            if (State() == Status::Requesting) return;
            const bool ready = State() == Status::Ready;
            if (ready || applied)
                engine->ServerCmd("sfm_tf_loadout_changed");
            applied = ready;
        }
    }
    void LevelShutdownPreEntity() override
    {
        actionDown = false;
        if (panel.Get()) panel->SetVisible(false);
        sent = 0;
        SetLocalPlayerIndex(0);
        applied = false;
    }
    void Shutdown() override
    {
        if (panel.Get()) panel->DeletePanel();
        SetLocalPlayerIndex(0);
        SfmTf::Shutdown();
    }
} inventorySystem;
}

void SfmBeginTfGame()
{
    if (!engine->IsPlayingDemo() && LocalChannel(engine->GetNetChannelInfo()))
        SetLocalPlayerIndex(engine->GetLocalPlayer());
    if (State() == Status::Closed && !CommandLine()->FindParm("-nosteam") && !engine->IsPlayingDemo())
        requestInventory();
}

void SfmOpenTfLoadout(bool backpack, int playerClass)
{
    releaseAction();
    auto *local = C_TFPlayer::GetLocalTFPlayer();
    if (!playerClass && local) playerClass = local->GetPlayerClass()->GetClassIndex();
    if (!panel.Get()) panel = vgui::SETUP_PANEL(new TfLoadout);
    panel->show(playerClass, backpack);
}

extern "C" __declspec(dllexport) int SfmCloseTfLoadout()
{
    releaseAction();
    if (!panel.Get() || !panel->IsVisible()) return 0;
    panel->hide();
    return 1;
}

// Game Mode hooks trace (sfm_tf_game_mode_hooks.cpp).
int SfmTfLoadoutVisible() { return panel.Get() && panel->IsVisible() ? 1 : 0; }
int SfmTfActionSent() { return actionSent; }

CON_COMMAND(open_charinfo_direct, "Open this class's SFM loadout")
{
    SfmOpenTfLoadout(false, args.ArgC() > 1 ? atoi(args[1]) : 0);
}

CON_COMMAND(open_charinfo_backpack, "Browse this account's TF2 backpack")
{
    SfmOpenTfLoadout(true, 0);
}
