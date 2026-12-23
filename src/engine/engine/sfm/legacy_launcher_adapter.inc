// Shipped VENGINE_LAUNCHER_API_VERSION004 has the eight-slot IAppSystem
// prefix and a void SetStartupInfo. Delegate the actual work to the donor
// engine singleton, preserving the stock table as a separate view.
#include <stddef.h>
static_assert(sizeof(StartupInfo_t) == 24, "SFM startup record must be 24 bytes");
static_assert(offsetof(StartupInfo_t, m_pInstance) == 0 &&
    offsetof(StartupInfo_t, m_pBaseDirectory) == 4 &&
    offsetof(StartupInfo_t, m_pInitialMod) == 8 &&
    offsetof(StartupInfo_t, m_pInitialGame) == 12 &&
    offsetof(StartupInfo_t, m_pParentAppSystemGroup) == 16 &&
    offsetof(StartupInfo_t, m_bTextMode) == 20, "SFM startup record offsets changed");
class SfmLauncherEngineApi004
{
public:
    virtual bool Connect(CreateInterfaceFn factory) { return s_EngineAPI.Connect(factory); }
    virtual void Disconnect() { s_EngineAPI.Disconnect(); }
    virtual void *QueryInterface(const char *name) { return s_EngineAPI.QueryInterface(name); }
    virtual InitReturnVal_t Init() { return s_EngineAPI.Init(); }
    virtual void Shutdown() { s_EngineAPI.Shutdown(); }
    virtual const AppSystemInfo_t *GetDependencies() { return s_EngineAPI.GetDependencies(); }
    virtual AppSystemTier_t GetTier() { return s_EngineAPI.GetTier(); }
    virtual void Reconnect(CreateInterfaceFn factory, const char *name) { s_EngineAPI.Reconnect(factory, name); }
    virtual void SetStartupInfo(StartupInfo_t &info)
    {
        s_EngineAPI.SetSfmStartupInfo(info);
    }
    virtual int Run() { return s_EngineAPI.Run(); }
    virtual void SetEngineWindow(void *window) { s_EngineAPI.SetEngineWindow(window); }
    virtual void PostConsoleCommand(const char *command) { s_EngineAPI.PostConsoleCommand(command); }
    virtual bool IsRunningSimulation() const { return s_EngineAPI.IsRunningSimulation(); }
    virtual void ActivateSimulation(bool active) { s_EngineAPI.ActivateSimulation(active); }
    virtual void SetMap(const char *name) { s_EngineAPI.SetMap(name); }
};
static SfmLauncherEngineApi004 g_SfmLauncherEngineApi004;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(SfmLauncherEngineApi004, SfmLauncherEngineApi004,
    VENGINE_LAUNCHER_API_VERSION, g_SfmLauncherEngineApi004);
