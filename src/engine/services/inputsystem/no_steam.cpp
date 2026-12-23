#include "inputsystem.h"
// The editor button table ends at JOYSTICK_LAST, before Steam pad codes.
bool CInputSystem::InitializeSteamControllers() { return false; }
bool CInputSystem::IsSteamControllerActive() { return false; }
uint32 CInputSystem::GetNumSteamControllersConnected() { return 0; }
void CInputSystem::PollSteamControllers() {}
void CInputSystem::ActivateSteamControllerActionSetForSlot(uint64,GameActionSet_t) {}
ControllerActionSetHandle_t CInputSystem::GetActionSetHandle(GameActionSet_t) { return 0; }
void CInputSystem::PulseHapticOnSteamController(uint32,ESteamControllerPad,unsigned short) {}
int CInputSystem::GetSteamControllerIndexForSlot(int) { return -1; }
bool CInputSystem::GetRadialMenuStickValues(int,float &x,float &y) { x = y = 0; return false; }
