// The int-indexed DmeTime_t tree used when compiling a channel's key times.
#include "tier1/timeutils.h"
#include "tier1/utlrbtree.h"

typedef CUtlRBTree<DmeTime_t, int> TimeTree;
template int TimeTree::NewNode();
template int TimeTree::FirstInorder() const;
template int TimeTree::LastInorder() const;
template int TimeTree::InsertIfNotFound(DmeTime_t const &);
template void TimeTree::LinkToParent(int, int, bool);
template void CUtlMemory<UtlRBTreeNode_t<DmeTime_t, int>, int>::Grow(int);
