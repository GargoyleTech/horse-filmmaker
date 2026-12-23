//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Portal render limits shared by the portal render core and by light headers that must
//          size per-recursion-level arrays (glow_overlay.h) without pulling in portalrender.h.
//
//=============================================================================//

#ifndef PORTAL_RENDER_LIMITS_H
#define PORTAL_RENDER_LIMITS_H
#ifdef _WIN32
#pragma once
#endif

// Maximum number of recursions allowed when drawing views through portals. 5 is already very
// choppy and barely visible, so 10 is a safe limit; plus one because slot 0 is the primary view.
// This is the only definition: portalrender.h includes this header.
#define MAX_PORTAL_RECURSIVE_VIEWS 11

#endif // PORTAL_RENDER_LIMITS_H
