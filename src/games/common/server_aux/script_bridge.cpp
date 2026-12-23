struct ScriptClassDesc_t;
template<class T> ScriptClassDesc_t *GetScriptDesc(T*);
class CBaseAnimating;
ScriptClassDesc_t *GetScriptDesc(CBaseAnimating*);
template<> ScriptClassDesc_t *GetScriptDesc<CBaseAnimating>(CBaseAnimating *p) {
    return GetScriptDesc(p);
}
class CBaseEntity;
ScriptClassDesc_t *GetScriptDesc(CBaseEntity*);
template<> ScriptClassDesc_t *GetScriptDesc<CBaseEntity>(CBaseEntity *p) {
    return GetScriptDesc(p);
}
class CBaseFlex;
ScriptClassDesc_t *GetScriptDesc(CBaseFlex*);
template<> ScriptClassDesc_t *GetScriptDesc<CBaseFlex>(CBaseFlex *p) {
    return GetScriptDesc(p);
}
class CBaseMultiplayerPlayer;
ScriptClassDesc_t *GetScriptDesc(CBaseMultiplayerPlayer*);
template<> ScriptClassDesc_t *GetScriptDesc<CBaseMultiplayerPlayer>(CBaseMultiplayerPlayer *p) {
    return GetScriptDesc(p);
}
class CBasePlayer;
ScriptClassDesc_t *GetScriptDesc(CBasePlayer*);
template<> ScriptClassDesc_t *GetScriptDesc<CBasePlayer>(CBasePlayer *p) {
    return GetScriptDesc(p);
}
class CEnvEntityMaker;
ScriptClassDesc_t *GetScriptDesc(CEnvEntityMaker*);
template<> ScriptClassDesc_t *GetScriptDesc<CEnvEntityMaker>(CEnvEntityMaker *p) {
    return GetScriptDesc(p);
}
class CSceneEntity;
ScriptClassDesc_t *GetScriptDesc(CSceneEntity*);
template<> ScriptClassDesc_t *GetScriptDesc<CSceneEntity>(CSceneEntity *p) {
    return GetScriptDesc(p);
}
class CScriptKeyValues;
ScriptClassDesc_t *GetScriptDesc(CScriptKeyValues*);
template<> ScriptClassDesc_t *GetScriptDesc<CScriptKeyValues>(CScriptKeyValues *p) {
    return GetScriptDesc(p);
}
class CTriggerCamera;
ScriptClassDesc_t *GetScriptDesc(CTriggerCamera*);
template<> ScriptClassDesc_t *GetScriptDesc<CTriggerCamera>(CTriggerCamera *p) {
    return GetScriptDesc(p);
}
