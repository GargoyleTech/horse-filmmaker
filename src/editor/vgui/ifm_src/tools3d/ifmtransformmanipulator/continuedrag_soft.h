// Soft view declarations for OnContinueDrag 0x311030 (names invented; never edit other lanes' headers).
#ifndef BIGFN_311030_SOFT_H
#define BIGFN_311030_SOFT_H

class CBaseTrace;
class Vector;
struct LogPreview_t;
namespace vgui { class Panel; }

#define SFM_PIVOT_SNAP_PIXELS_F	( 100.0f )

// DECOMP: soft
// SFM trace helper 0x3101c0: three-argument form of TraceAgainstWorldAndPuppets (skips the selected puppets
// itself, CTraceFilterHitAll). Called on the manipulator.
class CIFMTransformManipulatorSoft_311030
{
public:
	void TraceAgainstWorldAndPuppets( const Vector &start, const Vector &fwd, CBaseTrace &tr );
};

// 0x2f9100: C3DMoveTransformTool nearest-control lookup (soft name kept from movetool_r2.cpp)
class C3DMoveTransformToolSoft_311030
{
public:
	LogPreview_t *Sub_2f9100( int x, int y, float flMaxDist, int a, int b, int c );
};

// 0x30bb30: world point -> panel pixel position (soft name kept from dmepuppet.cpp)
bool Sub_30bb30( vgui::Panel *pViewport, const Vector &point, int &x, int &y );
// DECOMP: endsoft

// hard facts: 0x2fdfd0 / 0x30b900
class CViewPortArea;
void CreatePickingRay( CViewPortArea *pArea, float x, float y, Vector &org, Vector &forward );
bool ScreenTransform( CViewPortArea *pArea, const Vector &point, Vector &screen );

#define SoftView() reinterpret_cast< CIFMTransformManipulatorSoft_311030 * >( this )
#define SoftTool() reinterpret_cast< C3DMoveTransformToolSoft_311030 * >( m_pParent )

#endif
