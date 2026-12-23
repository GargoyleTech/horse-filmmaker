#include "cbase.h"
#include "toolutils/enginetools_int.h"
#include "materialsystem/imaterialsystem.h"
#include "tier1/convar.h"
#include "icvar.h"

IEngineTool *enginetools = nullptr;

// The full tool host owns these interfaces. Bind once before rendering. The
// host must detach on its main thread before unloading this module.
extern "C" __declspec(dllexport)
bool IFM_BindRenderInterfaces(IEngineTool *engine, IMaterialSystem *materials, ICvar *cvars)
{
    if (!engine || !materials || !cvars || enginetools)
        return false;
    enginetools = engine;
    g_pMaterialSystem = materials;
    g_pCVar = cvars;
    ConVar_Register(0);
    return true;
}

extern "C" __declspec(dllexport)
void IFM_UnbindRenderInterfaces()
{
    if (!enginetools)
        return;
    ConVar_Unregister();
    g_pCVar = nullptr;
    g_pMaterialSystem = nullptr;
    enginetools = nullptr;
}
