// First occurrence wins in the normal path. Alternate sorting needs
// duplicate counts, and detail props need boundaries even for empty leaves.
const bool compact = FilmPrep::optimized && !m_nAlternateSortCount &&
    !detailRenderables.Count() && !(info.m_nViewID != VIEW_3DSKY && r_drawallrenderables.GetBool());
int rawEntries = 0;
if ( compact )
{
    FilmPrep::count(FilmPrep::Compact,1);
    rawEntries = info.m_pWorldListInfo->m_LeafCount;
    for ( int i = 0; i < info.m_pWorldListInfo->m_LeafCount; ++i )
    {
        int leaf = info.m_pWorldListInfo->m_pLeafDataList[i].leafIndex;
        bool first = true;
        for ( unsigned short idx = m_RenderablesInLeaf.FirstElement(leaf);
              idx != m_RenderablesInLeaf.InvalidIndex(); idx = m_RenderablesInLeaf.NextElement(idx) )
        {
            ++rawEntries;
            auto *entry = &m_Renderables[m_RenderablesInLeaf.Element(idx)];
            if ( entry->m_Flags & (RENDER_FLAGS_RENDER_WITH_VIEWMODELS | RENDER_FLAGS_DISABLE_RENDERING) )
                continue;
            if ( entry->m_nRenderFrame == info.m_nRenderFrame ) continue;
            entry->m_nRenderFrame = info.m_nRenderFrame;
            if ( first )
            {
                // Preserve the world-list ordinal used by translucent drawing.
                orderedList.AddToTail(LeafToMarker(i));
                first = false;
            }
            orderedList.AddToTail(entry);
        }
    }
}
else
