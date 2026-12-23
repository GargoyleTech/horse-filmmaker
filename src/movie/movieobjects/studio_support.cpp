#include "studio.h"
#include "datacache/imdlcache.h"
// SFM's MDLCache does not have the newer preload-status slot. Requesting
// the block may synchronously populate the cache, but confirms availability.
bool studiohdr_t::hasAnimBlockBeenPreloaded(int block) const {
    return block==0 || (g_pMDLCache && block>0 && block<numanimblocks &&
        g_pMDLCache->GetAnimBlock(VoidPtrToMDLHandle(virtualModel),block)!=nullptr);
}


int Studio_FindAttachment( const CStudioHdr *pStudioHdr, const char *pAttachmentName )
{
	if ( pStudioHdr && pStudioHdr->SequencesAvailable() )
	{
		// Extract the bone index from the name
		for (int i = 0; i < pStudioHdr->GetNumAttachments(); i++)
		{
			if (!stricmp(pAttachmentName,((CStudioHdr *)pStudioHdr)->pAttachment(i).pszName( ))) 
			{
				return i;
			}
		}
	}

	return -1;
}
