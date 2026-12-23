// CompileKeyTimeList uses an int-indexed tree of DmeTime_t values.
#include "tier1/timeutils.h"
#include "tier1/utlrbtree.h"
typedef CUtlRBTree<DmeTime_t, int> TimeTree;
template int TimeTree::NextInorder(int) const;
template int TimeTree::Parent(int) const;
template int TimeTree::RightChild(int) const;
template bool TimeTree::IsRightChild(int) const;
