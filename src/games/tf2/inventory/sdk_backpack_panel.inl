// SFM port of Source SDK 2013 game/client/econ/backpack_panel.cpp.
// The SDK's slot positions, control resource and page strip use the local
// inventory snapshot in place of the GC inventory manager.
class CBackpackPanel final : public vgui::EditablePanel
{
    DECLARE_CLASS_SIMPLE(CBackpackPanel, vgui::EditablePanel);
    static constexpr int columns = 10, rows = 5, perPage = columns * rows;
    struct Entry
    {
        int index = -1, stockSlot = -1;
        unsigned position = 0, quality = 0;
        uint64_t id = 0;
        char type[96]{};
    };
    std::vector<Entry> entries;
    KeyValues *resource = new KeyValues("Backpack");
    KeyValues *layout = nullptr;
    ItemButton *cells[perPage]{};
    CUtlVector<vgui::Button *> tabs;
    vgui::CheckButton *baseItems;
    vgui::ComboBox *rarity, *sort;
    vgui::TextEntry *search;
    vgui::Label *title, *nameLabel, *hint, *carat;
    vgui::Button *painted;
    int page = 0, playerClass = 1, sortMode = 0, qualityMode = 0;
    bool stock = false;
    wchar_t filter[65]{};
    unsigned revision = 0;
    float scale = 1.0f;
    int px(int value) const { return int(value * scale); }
    int pages() const { return MAX(1, (int(entries.size()) + perPage - 1) / perPage); }

    void position(vgui::Panel *control, const char *name)
    {
        KeyValues *settings = resource->FindKey(name);
        if (!settings) return;
        const char *x = settings->GetString("xpos");
        int left = *x == 'c' ? GetWide() / 2 + px(atoi(x + 1)) : px(atoi(x));
        control->SetBounds(left, px(settings->GetInt("ypos")), px(settings->GetInt("wide")), px(settings->GetInt("tall")));
    }

    void PerformLayout() override
    {
        BaseClass::PerformLayout();
        if (!layout) return;
        scale = MIN(GetWide() / 620.f, GetTall() / 393.f);
        position(carat, "CaratLabel");
        position(title, "ClassLabel");
        position(nameLabel, "NameFilterLabel");
        position(search, "NameFilterTextEntry");
        position(sort, "SortByComboBox");
        position(rarity, "ShowRarityComboBox");
        position(baseItems, "ShowBaseItemsCheckbox");
        painted->SetBounds(GetWide()/2 + px(232), px(15), px(65), px(19));
        const int offset = layout->GetInt("item_backpack_offcenter_x", -288);
        const int left = GetWide()/2 + px(offset);
        const int w = layout->GetInt("modelpanels_kv/wide", 54);
        const int h = layout->GetInt("modelpanels_kv/tall", 42);
        const int dx = w + layout->GetInt("item_backpack_xdelta", 4);
        const int dy = h + layout->GetInt("item_backpack_ydelta", 3);
        for (int n = 0; n < perPage; ++n)
            cells[n]->SetBounds(left + px(n % columns * dx), px(layout->GetInt("item_ypos", 60) + n / columns * dy),
                                px(w), px(h));
        const int across = clamp(layout->GetInt("page_button_per_row", 20), 1, 40);
        const int gap = layout->GetInt("page_button_x_delta", 3);
        const int rowHeight = layout->GetInt("page_button_height", 13);
        const float step = (2.f * abs(offset) + gap) / across;
        FOR_EACH_VEC(tabs, i)
        {
            int y = layout->GetInt("page_button_y", 288) + i / across * (rowHeight + layout->GetInt("page_button_y_delta", 3));
            tabs[i]->SetBounds(left + px(int(i % across * step)), px(y), px(int(step) - gap), px(rowHeight));
        }
        hint->SetBounds(8, GetTall() - px(32), GetWide()-16, px(29));
    }

    void populate()
    {
        entries.clear();
        const bool positional = !filter[0] && !sortMode && !stock;
        std::vector<Entry> extras;
        ItemView item{};
        auto add = [&](int index, int slot) {
            bool equipped = false;
            if (!_wcsicmp(filter, L"#equipped"))
            {
                ItemView current{};
                for (int i = 0; i < SlotCount; ++i)
                    if (Equipped(0, playerClass, i, current) && current.id == item.id) equipped = true;
                if (!equipped) return;
            }
            else if (!_wcsicmp(filter, L"#painted")) { if (!item.redPaint && item.paint.kit < 0) return; }
            else if (*filter && !matches(item, filter)) return;
            Entry entry{index, slot, item.position, item.quality, item.id};
            V_strncpy(entry.type, item.entity, sizeof(entry.type));
            // Position is one-based. Preserve the empty spaces on each page.
            if (positional && item.position && item.position <= 5000)
            {
                if (entries.size() < item.position) entries.resize(item.position);
                if (entries[item.position-1].index < 0) entries[item.position-1] = entry;
                else extras.push_back(entry);
            }
            else extras.push_back(entry);
        };
        for (int i = 0, count = Count(); i < count; ++i)
            if (Inspect(i, playerClass, item)) add(i, -1);
        if (stock)
            for (int i = 0; i < Cosmetic1; ++i)
                if (i != Utility && showSlot(playerClass, i) && Stock(playerClass, i, item)) add(-1, i);
        entries.insert(entries.end(), extras.begin(), extras.end());
        if (sortMode)
            std::stable_sort(entries.begin(), entries.end(), [this](const Entry &a, const Entry &b) {
                if (sortMode == 1) return a.quality > b.quality;
                if (sortMode == 2) return Q_stricmp(a.type, b.type) < 0;
                return a.id > b.id;
            });
        revision = Revision();
        display();
    }

    void display()
    {
        page = clamp(page, 0, pages()-1);
        uint64_t worn[SlotCount]{};
        ItemView item{};
        for (int s = 0; s < SlotCount; ++s)
            if (Equipped(0, playerClass, s, item)) worn[s] = item.id;
        for (int n = 0; n < perPage; ++n)
        {
            int pos = page * perPage + n;
            bool valid = false, equipped = false;
            if (pos < int(entries.size()))
            {
                const Entry &e = entries[pos];
                valid = e.stockSlot >= 0 ? Stock(playerClass, e.stockSlot, item) :
                    (e.index >= 0 && Inspect(e.index, playerClass, item) && item.id == e.id);
                if (valid && item.id)
                    for (auto id : worn) if (item.id == id) equipped = true;
            }
            cells[n]->backpackCell(valid ? &item : nullptr, equipped, !qualityMode);
        }
        while (tabs.Count() < MIN(pages(), 80))
        {
            int number = tabs.Count();
            char command[40], text[16];
            V_snprintf(command, sizeof(command), "goto_page_%d", number);
            V_snprintf(text, sizeof(text), "%d", number + 1);
            auto *tab = vgui::SETUP_PANEL(new vgui::Button(this, command, text, this, command));
            tab->SetContentAlignment(vgui::Label::a_center);
            tab->SetButtonBorderEnabled(false);
            tab->SetArmedColor(cream, orange);
            tabs.AddToTail(tab);
        }
        FOR_EACH_VEC(tabs, n)
        {
            tabs[n]->SetVisible(n < pages());
            tabs[n]->SetDefaultColor(cream, n == page ? orange : dim);
        }
        title->SetText(VarArgs("BACKPACK   /   %s     %d / %d", classes[playerClass], page + 1, pages()));
        painted->SetText(!_wcsicmp(filter,L"#painted") ? "Show all" : "Painted");
        hint->SetText(entries.empty() ? (Count() ? "No matching items" : statusText()) :
            "Select an item to open its loadout slot. Use the mouse wheel or page numbers to browse.");
        InvalidateLayout(true);
    }

public:
    explicit CBackpackPanel(vgui::Panel *parent) : BaseClass(parent, "backpack_panel")
    {
        SetVisible(false);
        if (!resource->LoadFromFile(filesystem, SFM_TF2_BACKPACK_RES, "GAME")) return;
        layout = resource->FindKey("backpack_panel");
        if (!layout || !layout->FindKey("modelpanels_kv") || !resource->FindKey("NameFilterTextEntry"))
        {
            layout = nullptr;
            return;
        }
        SetPaintBackgroundEnabled(true);
        SetBgColor(Color(46,43,42,255));
        carat = vgui::SETUP_PANEL(new vgui::Label(this, "CaratLabel", ">>"));
        title = vgui::SETUP_PANEL(new vgui::Label(this, "ClassLabel", "Backpack"));
        hint = vgui::SETUP_PANEL(new vgui::Label(this, "ItemDetails", ""));
        hint->SetContentAlignment(vgui::Label::a_center);
        nameLabel = vgui::SETUP_PANEL(new vgui::Label(this, "NameFilterLabel", "Name filter"));
        search = vgui::SETUP_PANEL(new vgui::TextEntry(this, "NameFilterTextEntry"));
        baseItems = vgui::SETUP_PANEL(new vgui::CheckButton(this, "ShowBaseItemsCheckbox", "Show stock items"));
        sort = vgui::SETUP_PANEL(new vgui::ComboBox(this, "SortByComboBox", 5, false));
        rarity = vgui::SETUP_PANEL(new vgui::ComboBox(this, "ShowRarityComboBox", 3, false));
        // Only construct the controls the community mod can service. The SDK
        // store, trading, deleting and crafting actions require the retail GC.
        KeyValues *controls = new KeyValues("Backpack");
        for (const char *name : {"CaratLabel","ClassLabel","NameFilterLabel","NameFilterTextEntry",
                                 "ShowBaseItemsCheckbox","SortByComboBox","ShowRarityComboBox"})
        {
            if (auto *kv = resource->FindKey(name)) controls->AddSubKey(kv->MakeCopy());
        }
        LoadControlSettings(SFM_TF2_BACKPACK_RES, "GAME", controls);
        controls->deleteThis();
        nameLabel->SetText("Name filter");
        baseItems->SetText("Show stock items");
        search->SetMaximumCharCount(64);
        search->SetCatchEnterKey(true);
        sort->AddItem("Backpack order", nullptr);
        sort->AddItem("Sort by quality", nullptr);
        sort->AddItem("Sort by type", nullptr);
        sort->AddItem("Newest first", nullptr);
        rarity->AddItem("Show quality borders", nullptr);
        rarity->AddItem("Hide quality borders", nullptr);
        sort->ActivateItemByRow(0);
        rarity->ActivateItemByRow(0);
        painted = vgui::SETUP_PANEL(new vgui::Button(this, "Painted", "Painted", this, "painted"));
        for (int i = 0; i < perPage; ++i)
        {
            char command[24];
            V_snprintf(command, sizeof(command), "inspect%d", i);
            cells[i] = vgui::SETUP_PANEL(new ItemButton(this, command, command));
        }
        TraceInventory("SDK backpack resource", 1);
    }
    ~CBackpackPanel() override { resource->deleteThis(); }
    bool available() const { return layout != nullptr; }
    bool typing() { return search->HasFocus(); }
    void open(int current)
    {
        playerClass = current;
        page = 0;
        filter[0] = 0;
        search->SetText("");
        SetVisible(true);
        MoveToFront();
        populate();
    }
    void OnThink() override
    {
        BaseClass::OnThink();
        if (!layout || !IsVisible()) return;
        wchar_t term[65]{};
        search->GetText(term, sizeof(term));
        const int nextSort = clamp(sort->GetActiveItem(), 0, 3);
        const int nextQuality = clamp(rarity->GetActiveItem(), 0, 1);
        if (revision != Revision() || wcscmp(term, filter) || baseItems->IsSelected() != stock ||
            sortMode != nextSort || qualityMode != nextQuality)
        {
            V_wcsncpy(filter, term, sizeof(filter));
            stock = baseItems->IsSelected();
            sortMode = nextSort;
            qualityMode = nextQuality;
            page = 0;
            populate();
        }
        for (auto *cell : cells)
            if (cell->IsArmed() && cell->IsEnabled()) hint->SetText(cell->hint(), true);
    }
    void OnMouseWheeled(int delta) override { page += delta < 0 ? 1 : -1; display(); }
    void OnKeyCodeTyped(vgui::KeyCode key) override
    {
        if (!typing() && key == KEY_P) return OnCommand("painted");
        if (!typing() && key == KEY_HOME) page = 0;
        else if (!typing() && key == KEY_END) page = pages()-1;
        else if (key == KEY_PAGEUP) --page;
        else if (key == KEY_PAGEDOWN) ++page;
        else return BaseClass::OnKeyCodeTyped(key);
        display();
    }
    void OnCommand(const char *cmd) override
    {
        if (!Q_stricmp(cmd,"painted"))
        {
            search->SetText(!_wcsicmp(filter,L"#painted") ? L"" : L"#painted");
            return;
        }
        if (!Q_strnicmp(cmd, "goto_page_", 10)) { page = atoi(cmd + 10); return display(); }
        if (Q_strnicmp(cmd,"inspect",7)) return BaseClass::OnCommand(cmd);
        if (revision != Revision()) return populate();
        const int index = page * perPage + atoi(cmd + 7);
        if (index < 0 || index >= int(entries.size())) return;
        const Entry &e = entries[index];
        if (e.stockSlot >= 0) GetParent()->OnCommand(VarArgs("slot%d", e.stockSlot));
        else if (e.index >= 0) GetParent()->OnCommand(VarArgs("browse%d", e.index));
    }
};
