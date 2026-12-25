//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#ifndef VGUI_ILOCALIZE_H
#define VGUI_ILOCALIZE_H

#ifdef _WIN32
#pragma once
#endif

// The interface is declared in one place only: localize.dll is built against that file,
// so a second copy with another method order would call the wrong functions.
#include "localize/ilocalize.h"

// Everything moved to localize lib; this is here for backward compat.
namespace vgui
{
// direct references to localized strings
typedef uint32 StringIndex_t;
const uint32 INVALID_STRING_INDEX = (uint32) -1;

class IVGUILocalize : public ::ILocalize { };		// backwards compatability with vgui::IVGUILocalize declarations

}; // namespace vgui

#endif // VGUI_ILOCALIZE_H
