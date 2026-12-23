#pragma once

#include "inventory.h"
#include "matsys_controls/mdlpanel.h"
#include "paint/texture_cache.h"

namespace SfmTf
{
namespace Paint
{
    // Kept as a child of the existing VGUI button so hover, keyboard
    // navigation, selection borders and the stock icon fallback still work.
    class Preview : public CMDLPanel
    {
        DECLARE_CLASS_SIMPLE(Preview, CMDLPanel);
        Finish finish;
        int skin = 0;
        char path[MAX_PATH]{};
        bool loaded = false;

    public:
        explicit Preview(vgui::Panel *parent);
        void assign(const ItemView *item);
        bool ready();
        void Paint() override;
        void OnTick() override {}
    };
}
}
