// Includes the generated comic/comic_panels.h with the comicview lane's classes hidden (renamed to
// *_GeneratedDecl), so include/comicview/*.h can redeclare them. Must be the first include of comic_panels.h.
#ifndef COMICVIEW_COMICPANELS_H
#define COMICVIEW_COMICPANELS_H

#define CComicPageTransportPage CComicPageTransportPage_GeneratedDecl
#define CComicToggleButton CComicToggleButton_GeneratedDecl
#define CComicEditorPage CComicEditorPage_GeneratedDecl
#include "comic/comic_panels.h"
#undef CComicPageTransportPage
#undef CComicToggleButton
#undef CComicEditorPage

#endif // COMICVIEW_COMICPANELS_H
