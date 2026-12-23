// Incomplete diagnostic prefix only: never register as VEngineClient013.
// Include after the donor CEngineClient declaration. Engine types must already
// be visible. A caller can instantiate this with a CEngineClient*; it owns no
// backend and is valid only as long as that backend remains alive.
// The remaining SFM slots and their cross-module data layouts are not mapped.
#pragma once

#include "sfm_player_info013.h"

template <typename Backend>
class SfmEngineClient013Prefix
{
public:
    explicit SfmEngineClient013Prefix(Backend *backend) : backend_(backend) {}

    virtual int GetIntersectingSurfaces(const model_t *model, const Vector &center,
        float radius, bool onlyVisible, SurfInfo *infos, int maxInfos)
    {
        return backend_->GetIntersectingSurfaces(model, center, radius, onlyVisible, infos, maxInfos);
    }
    virtual Vector GetLightForPoint(const Vector &position, bool clamp)
    {
        return backend_->GetLightForPoint(position, clamp);
    }
    virtual IMaterial *TraceLineMaterialAndLighting(const Vector &start, const Vector &end,
        Vector &diffuse, Vector &base)
    {
        return backend_->TraceLineMaterialAndLighting(start, end, diffuse, base);
    }
    virtual const char *ParseFile(const char *data, char *token, int maxlen)
    {
        return backend_->ParseFile(data, token, maxlen);
    }
    virtual bool CopyFile(const char *source, const char *destination)
    {
        return backend_->CopyLocalFile(source, destination);
    }
    virtual void GetScreenSize(int &width, int &height)
    {
        backend_->GetScreenSize(width, height);
    }
    virtual void ServerCmd(const char *command, bool reliable)
    {
        backend_->ServerCmd(command, reliable);
    }
    virtual void ClientCmd(const char *command)
    {
        backend_->ClientCmd(command);
    }

    virtual bool GetPlayerInfo(int entity, SfmPlayerInfo013 *info)
    {
        player_info_t current;
        const bool found = backend_->GetPlayerInfo(entity, &current);
        Q_memset(info, 0, sizeof(*info));
        if (!found)
            return false;
        info->xuid = current.xuid;
        Q_strncpy(info->name, current.name, sizeof(info->name));
        info->userID = current.userID;
        Q_memcpy(info->guid, current.guid, sizeof(info->guid));
        info->friendsID = current.friendsID;
        Q_strncpy(info->friendsName, current.friendsName, sizeof(info->friendsName));
        info->fakeplayer = current.fakeplayer;
        info->ishltv = current.ishltv;
        // The donor player_info_t has no replay-proxy field.
        info->isreplay = false;
        Q_memcpy(info->customFiles, current.customFiles, sizeof(info->customFiles));
        info->filesDownloaded = current.filesDownloaded;
        return true;
    }
    virtual int GetPlayerForUserID(int userID) { return backend_->GetPlayerForUserID(userID); }
    virtual client_textmessage_t *TextMessageGet(const char *name) { return backend_->TextMessageGet(name); }
    virtual bool Con_IsVisible() { return backend_->Con_IsVisible(); }
    virtual int GetLocalPlayer() { return backend_->GetLocalPlayer(); }
    virtual const model_t *LoadModel(const char *name, bool prop) { return backend_->LoadModel(name, prop); }
    // Stock slot 14 is the timestamp. SDK2013's extra Time slot is absent.
    virtual float GetLastTimeStamp() { return backend_->GetLastTimeStamp(); }
    virtual CSentence *GetSentence(CAudioSource *source) { return backend_->GetSentence(source); }
    virtual float GetSentenceLength(CAudioSource *source) { return backend_->GetSentenceLength(source); }
    virtual bool IsStreaming(CAudioSource *source) const { return backend_->IsStreaming(source); }
    virtual void GetViewAngles(QAngle &angles) { backend_->GetViewAngles(angles); }
    virtual void SetViewAngles(QAngle &angles) { backend_->SetViewAngles(angles); }
    virtual int GetMaxClients() { return backend_->GetMaxClients(); }
    virtual const char *Key_LookupBinding(const char *binding) { return backend_->Key_LookupBinding(binding); }
    // Stock passes the argument directly to its integer-indexed key table,
    // although the Alien Swarm public declaration says ButtonCode_t &.
    virtual const char *Key_BindingForKey(ButtonCode_t code) { return backend_->Key_BindingForKey(code); }
    virtual void StartKeyTrapMode() { backend_->StartKeyTrapMode(); }
    virtual bool CheckDoneKeyTrapping(ButtonCode_t &code) { return backend_->CheckDoneKeyTrapping(code); }
    virtual bool IsInGame() { return backend_->IsInGame(); }
    virtual bool IsConnected() { return backend_->IsConnected(); }
    virtual bool IsDrawingLoadingImage() { return backend_->IsDrawingLoadingImage(); }
    virtual void HideLoadingPlaque() { backend_->HideLoadingPlaque(); }
    virtual void Con_NPrintf(int pos, const char *fmt, ...)
    {
        char text[4096];
        va_list args;
        va_start(args, fmt);
        Q_vsnprintf(text, sizeof(text), fmt, args);
        va_end(args);
        backend_->Con_NPrintf(pos, "%s", text);
    }
    virtual void Con_NXPrintf(const struct con_nprint_s *info, const char *fmt, ...)
    {
        char text[4096];
        va_list args;
        va_start(args, fmt);
        Q_vsnprintf(text, sizeof(text), fmt, args);
        va_end(args);
        backend_->Con_NXPrintf(info, "%s", text);
    }
    virtual int IsBoxVisible(const Vector &mins, const Vector &maxs)
    {
        return backend_->IsBoxVisible(mins, maxs);
    }
    virtual int IsBoxInViewCluster(const Vector &mins, const Vector &maxs)
    {
        return backend_->IsBoxInViewCluster(mins, maxs);
    }
    virtual bool CullBox(const Vector &mins, const Vector &maxs)
    {
        return backend_->CullBox(mins, maxs);
    }
    virtual void Sound_ExtraUpdate() { backend_->Sound_ExtraUpdate(); }
    virtual const char *GetGameDirectory() { return backend_->GetGameDirectory(); }
    virtual const VMatrix &WorldToScreenMatrix() { return backend_->WorldToScreenMatrix(); }
    virtual const VMatrix &WorldToViewMatrix() { return backend_->WorldToViewMatrix(); }
    virtual int GameLumpVersion(int lumpId) const { return backend_->GameLumpVersion(lumpId); }
    virtual int GameLumpSize(int lumpId) const { return backend_->GameLumpSize(lumpId); }
    virtual bool LoadGameLump(int lumpId, void *buffer, int size)
    {
        return backend_->LoadGameLump(lumpId, buffer, size);
    }
    virtual int LevelLeafCount() const { return backend_->LevelLeafCount(); }
    virtual ISpatialQuery *GetBSPTreeQuery() { return backend_->GetBSPTreeQuery(); }
    virtual void LinearToGamma(float *linear, float *gamma) { backend_->LinearToGamma(linear, gamma); }
    virtual float LightStyleValue(int style) { return backend_->LightStyleValue(style); }
    virtual void ComputeDynamicLighting(const Vector &point, const Vector *normal, Vector &color)
    {
        backend_->ComputeDynamicLighting(point, normal, color);
    }
    virtual void GetAmbientLightColor(Vector &color) { backend_->GetAmbientLightColor(color); }
    virtual int GetDXSupportLevel() { return backend_->GetDXSupportLevel(); }
    // The stock implementation at 0x10031620 returns false unconditionally.
    virtual bool SupportsHDR() { return false; }
    virtual void Mat_Stub(IMaterialSystem *materialSystem) { backend_->Mat_Stub(materialSystem); }
    virtual void GetChapterName(char *buffer, int maxLength) { backend_->GetChapterName(buffer, maxLength); }
    virtual const char *GetLevelName() { return backend_->GetLevelName(); }
    virtual const char *GetLevelNameShort() { return backend_->GetLevelNameShort(); }
    // Returns a donor-owned function table; its behavior uses donor voice state.
    virtual IVoiceTweak_s *GetVoiceTweakAPI() { return backend_->GetVoiceTweakAPI(); }
    virtual void EngineStats_BeginFrame() { backend_->EngineStats_BeginFrame(); }
    virtual void EngineStats_EndFrame() { backend_->EngineStats_EndFrame(); }
    virtual void FireEvents() { backend_->FireEvents(); }
    virtual int GetLeavesArea(unsigned short *leaves, int count)
    {
        return backend_->GetLeavesArea(leaves, count);
    }
    virtual bool DoesBoxTouchAreaFrustum(const Vector &mins, const Vector &maxs, int area)
    {
        return backend_->DoesBoxTouchAreaFrustum(mins, maxs, area);
    }
    virtual int GetFrustumList(Frustum_t **list, int maxCount) { return backend_->GetFrustumList(list, maxCount); }
    virtual void SetAudioState(const AudioState_t &state) { backend_->SetAudioState(state); }
    virtual int SentenceGroupPick(int group, char *name, int length)
    {
        return backend_->SentenceGroupPick(group, name, length);
    }
    virtual int SentenceGroupPickSequential(int group, char *name, int length, int sentence, int reset)
    {
        return backend_->SentenceGroupPickSequential(group, name, length, sentence, reset);
    }
    virtual int SentenceIndexFromName(const char *name) { return backend_->SentenceIndexFromName(name); }
    virtual const char *SentenceNameFromIndex(int index) { return backend_->SentenceNameFromIndex(index); }
    virtual int SentenceGroupIndexFromName(const char *name) { return backend_->SentenceGroupIndexFromName(name); }
    virtual const char *SentenceGroupNameFromIndex(int group) { return backend_->SentenceGroupNameFromIndex(group); }
    virtual float SentenceLength(int index) { return backend_->SentenceLength(index); }
    virtual void ComputeLighting(const Vector &point, const Vector *normal, bool clamp, Vector &color, Vector *boxColors)
    {
        backend_->ComputeLighting(point, normal, clamp, color, boxColors);
    }
    virtual void ActivateOccluder(int index, bool active) { backend_->ActivateOccluder(index, active); }
    virtual bool IsOccluded(const Vector &mins, const Vector &maxs)
    {
        return backend_->IsOccluded(backend_->GetOcclusionViewId(), mins, maxs);
    }
    virtual void *SaveAllocMemory(size_t count, size_t size) { return backend_->SaveAllocMemory(count, size); }
    virtual void SaveFreeMemory(void *memory) { backend_->SaveFreeMemory(memory); }

private:
    Backend *backend_;
};
