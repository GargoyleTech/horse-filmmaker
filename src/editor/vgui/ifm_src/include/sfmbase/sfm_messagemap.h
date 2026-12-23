//====== SFM vgui message-map helpers (rebuild/sfm_ifm/decomp/bulk.py) ======
//
// MESSAGE_FUNC (vgui_controls/MessageMap.h) declares, per message function, a nested class
// PanelMessageFunc_<name> whose static InitVar() registers the function (AddToMap is inlined into
// it), a 1-byte member m_<name>_register whose constructor calls InitVar(), and the virtual itself.
// The reconstructed class headers declare the virtual at its stock vftable slot (a skeleton
// declaration), so this macro declares only the nested class with InitVar() out of line; the bulk
// emitter sources define InitVar() with exactly MESSAGE_FUNC's body. The register members are not
// placed: their offsets inside the stock layout are not known, and nothing reads them.
//==============================================================================
#ifndef SFM_MESSAGEMAP_H
#define SFM_MESSAGEMAP_H
#pragma once

#include "vgui_controls/MessageMap.h"

#define SFM_PANEL_MESSAGE_FUNC_DECL( name )			\
	class PanelMessageFunc_##name;					\
	friend class PanelMessageFunc_##name;			\
	class PanelMessageFunc_##name					\
	{												\
	public:											\
		static void InitVar();						\
	}

#endif // SFM_MESSAGEMAP_H
