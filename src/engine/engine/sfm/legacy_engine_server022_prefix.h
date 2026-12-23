// Diagnostic prefix only. Do not register or expose as VEngineServer022:
// the rest of the table and cross-module types remain unaudited.
#pragma once

#include <cstddef>

class KeyValues;
class Vector;
struct edict_t;
class INetChannelInfo;

// Pass the SDK soundlevel_t as SoundLevel when exact source-level typing matters.
template <typename Backend, typename SoundLevel = int>
class SfmEngineServer022Prefix
{
public:
    explicit SfmEngineServer022Prefix(Backend *backend) : backend_(backend) {}
    virtual void ChangeLevel(const char *map, const char *landmark) { backend_->ChangeLevel(map, landmark); }
    virtual int IsMapValid(const char *map) { return backend_->IsMapValid(map); }
    virtual bool IsDedicatedServer() { return backend_->IsDedicatedServer(); }
    virtual int IsInEditMode() { return backend_->IsInEditMode(); }
    virtual KeyValues *GetLaunchOptions() { return backend_->GetLaunchOptions(); }
    virtual int PrecacheModel(const char *name, bool preload = false) { return backend_->PrecacheModel(name, preload); }
    virtual int PrecacheSentenceFile(const char *name, bool preload = false) { return backend_->PrecacheSentenceFile(name, preload); }
    virtual int PrecacheDecal(const char *name, bool preload = false) { return backend_->PrecacheDecal(name, preload); }
    virtual int PrecacheGeneric(const char *name, bool preload = false) { return backend_->PrecacheGeneric(name, preload); }
    virtual bool IsModelPrecached(const char *name) const { return backend_->IsModelPrecached(name); }
    virtual bool IsDecalPrecached(const char *name) const { return backend_->IsDecalPrecached(name); }
    virtual bool IsGenericPrecached(const char *name) const { return backend_->IsGenericPrecached(name); }
    virtual int GetClusterForOrigin(const Vector &origin) { return backend_->GetClusterForOrigin(origin); }
    virtual int GetPVSForCluster(int cluster, int outputLength, unsigned char *output) { return backend_->GetPVSForCluster(cluster, outputLength, output); }
    virtual bool CheckOriginInPVS(const Vector &origin, const unsigned char *pvs, int size) { return backend_->CheckOriginInPVS(origin, pvs, size); }
    virtual bool CheckBoxInPVS(const Vector &mins, const Vector &maxs, const unsigned char *pvs, int size) { return backend_->CheckBoxInPVS(mins, maxs, pvs, size); }
    virtual int GetPlayerUserId(const edict_t *edict) { return backend_->GetPlayerUserId(edict); }
    virtual const char *GetPlayerNetworkIDString(const edict_t *edict) { return backend_->GetPlayerNetworkIDString(edict); }
    virtual bool IsUserIDInUse(int userId) { return backend_->IsUserIDInUse(userId); }
    virtual int GetLoadingProgressForUserID(int userId) { return backend_->GetLoadingProgressForUserID(userId); }
    virtual int GetEntityCount() { return backend_->GetEntityCount(); }
    virtual INetChannelInfo *GetPlayerNetInfo(int playerIndex) { return backend_->GetPlayerNetInfo(playerIndex); }
    virtual edict_t *CreateEdict(int forceIndex = -1) { return backend_->CreateEdict(forceIndex); }
    virtual void RemoveEdict(edict_t *edict) { backend_->RemoveEdict(edict); }
    virtual void *PvAllocEntPrivateData(long bytes) { return backend_->PvAllocEntPrivateData(bytes); }
    virtual void FreeEntPrivateData(void *data) { backend_->FreeEntPrivateData(data); }
    virtual void *SaveAllocMemory(std::size_t count, std::size_t size) { return backend_->SaveAllocMemory(count, size); }
    virtual void SaveFreeMemory(void *data) { backend_->SaveFreeMemory(data); }
    virtual void EmitAmbientSound(int entityIndex, const Vector &position, const char *sample, float volume, SoundLevel level, int flags, int pitch, float delay = 0.0f) { backend_->EmitAmbientSound(entityIndex, position, sample, volume, level, flags, pitch, delay); }
    virtual void FadeClientVolume(const edict_t *edict, float fadePercent, float fadeOutSeconds, float holdTime, float fadeInSeconds) { backend_->FadeClientVolume(edict, fadePercent, fadeOutSeconds, holdTime, fadeInSeconds); }
    virtual int SentenceGroupPick(int groupIndex, char *name, int nameBufferLength) { return backend_->SentenceGroupPick(groupIndex, name, nameBufferLength); }
    virtual int SentenceGroupPickSequential(int groupIndex, char *name, int nameBufferLength, int sentenceIndex, int reset) { return backend_->SentenceGroupPickSequential(groupIndex, name, nameBufferLength, sentenceIndex, reset); }
    virtual int SentenceIndexFromName(const char *name) { return backend_->SentenceIndexFromName(name); }
    virtual const char *SentenceNameFromIndex(int index) { return backend_->SentenceNameFromIndex(index); }
    virtual int SentenceGroupIndexFromName(const char *name) { return backend_->SentenceGroupIndexFromName(name); }
    virtual const char *SentenceGroupNameFromIndex(int index) { return backend_->SentenceGroupNameFromIndex(index); }
    virtual float SentenceLength(int index) { return backend_->SentenceLength(index); }
    virtual void ServerCommand(const char *command) { backend_->ServerCommand(command); }
    virtual void ServerExecute() { backend_->ServerExecute(); }
private:
    Backend *backend_;
};
