#include "cbase.h"
#include "MovieDoc.h"
#include "KeyValues.h"
#include "vgui_controls/Panel.h"
#include "toolviewportpage.h"
#include "ViewPortArea.h"
#include "moviemaker.h"

// The offline document has one active camera even when no panel is shown.
// Return a real interface object with a typed camera callback, since a
// CToolViewportPage is not itself a DocViewport_Soft.
class DocViewport_Soft
{
public:
	virtual void VSlot0() = 0;
	virtual void VSlot1() = 0;
	virtual CDmeDag *GetCamera_Slot2() = 0;
};
class DocViewportList_Soft
{
public:
	int GetViewportCount_2bda90();					// 0x2bda90
	DocViewport_Soft *GetViewport_2c0e70( int i );	// 0x2c0e70
};

class ActiveViewport final : public DocViewport_Soft {
public:
    void VSlot0() override {}
    void VSlot1() override {}
    CDmeDag* GetCamera_Slot2() override {
        CMovieDoc *doc = g_pMovieMaker ? g_pMovieMaker->GetDocument() : nullptr;
        return doc ? doc->GetCurrentCameraOrLight() : nullptr;
    }
    void Refresh() {
        auto page = g_pMovieMaker ? g_pMovieMaker->GetViewport() : nullptr;
        if (page) {
            page->SetShouldRebuildThumbnails(true);
            if (auto area = page->GetViewportArea()) area->Repaint();
            page->Repaint();
        }
    }
};

static ActiveViewport active;
int DocViewportList_Soft::GetViewportCount_2bda90() {
    return g_pMovieMaker && g_pMovieMaker->GetDocument() ? 1 : 0;
}
DocViewport_Soft *DocViewportList_Soft::GetViewport_2c0e70(int i) {
    return i==0 && GetViewportCount_2bda90() ? &active : nullptr;
}

void CMovieDoc::RefreshAll_275f50() {
    if (g_pMovieMaker && g_pMovieMaker->GetDocument()==this) active.Refresh();
}

bool CToolViewportBase::m_bRebuildThumbnails = false;
bool CToolViewportBase::ShouldRebuildThumbnails()
{
	return m_bRebuildThumbnails;
}
void CToolViewportBase::SetShouldRebuildThumbnails( bool state)
{
	m_bRebuildThumbnails = state;
}
CViewPortArea *CToolViewportBase::GetViewportArea()
{
	return m_pViewportArea;
}
const Vector &CViewPortArea::GetPivotPointWorldSpace() const
{
	return m_vWorldPivot;
}
static inline bool ScreenTransformFromMatrix_Inline( const VMatrix &worldToScreen, const Vector& point, Vector& screen )
{
	float w;

	screen.x = worldToScreen[0][0] * point[0] + worldToScreen[0][1] * point[1] + worldToScreen[0][2] * point[2] + worldToScreen[0][3];
	screen.y = worldToScreen[1][0] * point[0] + worldToScreen[1][1] * point[1] + worldToScreen[1][2] * point[2] + worldToScreen[1][3];
	w		 = worldToScreen[3][0] * point[0] + worldToScreen[3][1] * point[1] + worldToScreen[3][2] * point[2] + worldToScreen[3][3];

	screen.z = 0.0f;

	bool behind;
	if( w < 0.001f )
	{
		behind = true;
		screen.x *= 100000;
		screen.y *= 100000;
	}
	else
	{
		behind = false;
		float invw = 1.0f / w;
		screen.x *= invw;
		screen.y *= invw;
	}

	return behind;
}
bool ScreenTransformToPanelFromMatrix( const VMatrix &worldToScreen, const Vector& point, int w, int h, int &x, int &y )
{
	Vector screen;
	bool bClipped = ScreenTransformFromMatrix_Inline( worldToScreen, point, screen );
	float fx =  0.5f * screen[0] + 0.5f;
	float fy = -0.5f * screen[1] + 0.5f;

	x = (int)( fx * ( w - 1 ) + 0.5f );
	y = (int)( fy * ( h - 1 ) + 0.5f );
	return bClipped;
}
