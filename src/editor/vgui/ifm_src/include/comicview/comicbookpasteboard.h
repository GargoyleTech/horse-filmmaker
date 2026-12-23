// CComicBookPasteboard (vftable 0xa8a7c4, 4 slots): the comic maker's copy/paste store, owned by the comic
// manager (+0x20, getter 0x1440). Slot 1 reads the clipboard into KeyValues (unicode text) or the pasteboard
// element's children. Whole class soft (names are guesses).
#ifndef COMICVIEW_COMICBOOKPASTEBOARD_H
#define COMICVIEW_COMICBOOKPASTEBOARD_H

#include "tier1/utlvector.h"

class KeyValues;
class CDmElement;
class CDmeComicPage;

// DECOMP: soft
class CComicBookPasteboard
{
public:
	virtual void Clear();	// slot 0, 0x5970
	virtual void GetData( CUtlVector< KeyValues * > &data );	// slot 1, 0x5a50
	virtual void SetData( CUtlVector< KeyValues * > &data );	// slot 2, 0x5bd0
	virtual bool HasTextData();	// slot 3, 0x59f0

	void SetPages( CUtlVector< CDmeComicPage * > &pages );	// stock 0x20630

	CDmElement *m_pRoot;	// +0x4 (has the "children" element array)
};
CComicBookPasteboard *Soft_GetPasteboard();	// stock 0x1440 (comic manager +0x20)
void Soft_Unk_6d6c60( CUtlVector< KeyValues * > *pData );	// stock 0x6d6c60 (folded empty cdecl function)
void Soft_Unk_6d6c60( KeyValues *pParams );	// stock 0x6d6c60 (same folded empty function)
// DECOMP: endsoft

#endif // COMICVIEW_COMICBOOKPASTEBOARD_H
