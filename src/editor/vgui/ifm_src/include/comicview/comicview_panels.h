// Includes the generated panels/panels_panels.h with the comicview lane's classes hidden (renamed to
// *_GeneratedDecl), so include/comicview/*.h can redeclare them with corrected layouts/signatures.
// Must be the first include of panels/panels_panels.h in a translation unit.
#ifndef COMICVIEW_PANELS_H
#define COMICVIEW_PANELS_H

#define CComicPageView CComicPageView_GeneratedDecl
#define CComicEditorOverlayView CComicEditorOverlayView_GeneratedDecl
#define CComicPageTransportView CComicPageTransportView_GeneratedDecl
#define CComicViewPortArea CComicViewPortArea_GeneratedDecl
#include "panels/panels_panels.h"
#undef CComicPageView
#undef CComicEditorOverlayView
#undef CComicPageTransportView
#undef CComicViewPortArea

#endif // COMICVIEW_PANELS_H
