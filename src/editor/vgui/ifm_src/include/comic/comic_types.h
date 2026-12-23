//====== SFM comic-book editor: shared helpers (reconstructed; hand-written) ======
//
// Included first by the generated comic/comic_elements.h (and the other comic headers). Merged from
// the pilot header sfm_comic_elements.h (removed) and pilot1/dmecomicsettings.cpp.
//==============================================================================
#ifndef COMIC_TYPES_H
#define COMIC_TYPES_H
#pragma once

// SFM: stock 0x100475d0, a free function that caches the IFM render width (default 1280)
// from CIFMTool::GetRenderResolution; called from comic element code. Name is a placeholder.
int GetComicRenderWidth();

// SFM: stock 0x10022e70 (sole caller CDmeComicSettings::OnUserSettingsChanged, 0xc880) stores the
// "CCEditor\renderCacheCountMinimum" user setting, never below 48. Name is a reconstruction.
void SetComicRenderCacheCountMinimum( int nCount );

#define COMIC_RENDER_CACHE_COUNT_MINIMUM_KEY "CCEditor\\renderCacheCountMinimum"

#endif // COMIC_TYPES_H
