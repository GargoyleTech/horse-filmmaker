#include "movieobjects/dmetrack.h"
template CDmeTrack *CAttributeReferenceIterator::FilterReference<CDmeTrack>(CUtlSymbolLarge, bool, TraversalDepth_t) const;
template bool FindReferringElements<CDmeTrack>(CUtlVector<CDmeTrack *> &, const CDmElement *, CUtlSymbolLarge, bool, TraversalDepth_t);
