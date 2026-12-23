// tools3d lane: include the SFM-era lane copies of donor headers first. Donor headers include each other with
// quoted includes, which resolve in the donor directory first; the shared include guards make these copies win.
#ifndef TOOLS3D_LANE_PRE_H
#define TOOLS3D_LANE_PRE_H
#include "animationseteditorcontroller.h"	// SFM: pivot getter (0x1defa0)
#include "dmetransformpath.h"	// SFM: path settings at +0 (0x305480)
#include "moviemaker.h"
#include "moviedoc.h"
#include "camerahelper.h"
#include "i3dviewporttool.h"
#include "base3dviewporttool.h"
#include "viewportarea.h"
#include "toolviewportbase.h"
#include "clipeditorbasepage.h"
#include "clipeditortimelinepage.h"
#include "animsettimelineoverlaypanel.h"
#include "3dcameratool.h"	// SFM: m_PuppetList removed (sizeof 0x338)
#include "3dmovetransformtool.h"
#include "dmearcballrenderable.h"
#include "transformmanipulator.h"
#endif
