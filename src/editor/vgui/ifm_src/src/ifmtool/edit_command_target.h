#pragma once

#include "vgui_controls/Panel.h"

class CEditCommandTarget
{
    char precedingFields[0x330];
    vgui::Panel *m_pCommandPanel;

public:
    void PostEditCommand( KeyValues *message, float delay );
};
