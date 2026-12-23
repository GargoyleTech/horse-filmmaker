// MSVC resolves the game declarations to template specializations. Forward
// them to the concrete overload emitted by the SFM script macros.
struct ScriptClassDesc_t;
template<class T> ScriptClassDesc_t *GetScriptDesc(T*);
#define PORTAL_SCRIPT(T) \
    class T; \
    ScriptClassDesc_t *GetScriptDesc(T*); \
    template<> ScriptClassDesc_t *GetScriptDesc<T>(T *p) { return GetScriptDesc(p); }

PORTAL_SCRIPT(CLinkedPortalDoor)
PORTAL_SCRIPT(CPlayerVoiceListener)
PORTAL_SCRIPT(CPortal_Player)
PORTAL_SCRIPT(CPropLinkedPortalDoor)
