// Included inside the portal-frustum branch after GetFrustumList. The
// renderer owns the planes until this synchronous call returns. The worker
// only reads them, the marker bits and the already computed world bounds.
if ( FilmPrep::run && nCount >= FilmPrep::cullThreshold() )
{
    struct Batch {
        RenderableInfo_t **entries;
        const BuildRenderListInfo_t *bounds;
        Frustum_t **frusta;
        unsigned char *reject;
    };
    unsigned char *reject = (unsigned char *)stackalloc( nCount );
    Batch batch = { ppRenderables, pRLInfo, list, reject };
    auto test = [](void *data, int first, int last) {
        Batch &b = *static_cast<Batch *>(data);
        for ( int i = first; i < last; ++i )
        {
            const auto &box = b.bounds[i];
            b.reject[i] = !IsLeafMarker(b.entries[i]) &&
                b.frusta[box.m_nArea + 1]->CullBox(box.m_vecMins,box.m_vecMaxs);
        }
    };
    int worked = FilmPrep::run(test,&batch,nCount);
    if ( worked )
    {
        FilmPrep::count(FilmPrep::Parallel,1);
        FilmPrep::count(FilmPrep::WorkerItems,worked);
        // All state mutations and stable compaction remain in source order.
        for ( int i = 0; i < nCount; ++i )
        {
            if ( reject[i] )
            {
                ppRenderables[i]->m_nRenderFrame--;
                continue;
            }
            if ( nUniqueCount != i )
            {
                ppRenderables[nUniqueCount] = ppRenderables[i];
                if ( !IsLeafMarker(ppRenderables[i]) )
                    pRLInfo[nUniqueCount] = pRLInfo[i];
            }
            ++nUniqueCount;
        }
    }
    stackfree(reject);
    if ( worked ) return nUniqueCount;
}
