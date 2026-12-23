#include "particles/particles.h"

__declspec(noinline) CParticleSnapshot *CParticleSystemMgr::FindOrLoadSnapshot(const char *name)
{
    if (!m_bShouldLoadSheets)
        return NULL;

    int oldCount = m_SnapshotList.GetNumStrings();
    CUtlSymbol symbol = m_SnapshotList.AddString(name);
    CParticleSnapshot *snapshot;
    if (symbol < oldCount)
    {
        snapshot = m_SnapshotList[symbol];
    }
    else
    {
        snapshot = new CParticleSnapshot;
        if (!snapshot->Unserialize(name))
        {
            delete snapshot;
            snapshot = NULL;
        }
        m_SnapshotList[symbol] = snapshot;
    }
    return snapshot;
}

CParticleSnapshot *CParticleSystemMgr::FindOrLoadSnapshot(CParticleSystemDefinition *definition)
{
    if (!m_bShouldLoadSheets)
        return NULL;
    if (definition->m_bSnapshotSymbolCached)
    {
        if (!definition->m_SnapshotSymbol.IsValid())
            return NULL;
        return m_SnapshotList[definition->m_SnapshotSymbol];
    }
    definition->m_SnapshotSymbol = UTL_INVAL_SYMBOL;
    bool hasName = definition->m_pszSnapshotName[0] != '\0';
    definition->m_bSnapshotSymbolCached = true;
    if (!hasName)
        return NULL;
    const char *name = definition->m_pszSnapshotName;
    CParticleSnapshot *snapshot = FindOrLoadSnapshot(name);
    definition->m_SnapshotSymbol = m_SnapshotList.AddString(name);
    definition->m_bSnapshotSymbolCached = true;
    return snapshot;
}
