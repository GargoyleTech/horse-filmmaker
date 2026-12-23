#pragma once
// Small shared helpers for the animation_qt lane.
#include "tier1/utlvector.h"

// DECOMP: soft
// A CUtlVector whose destructor stays out of line in stock (ICF'd CUtlVector<T>::~CUtlVector at 0xa38ec0).
class SoftUtlVector_a38ec0 : public CUtlVector< int >
{
public:
	~SoftUtlVector_a38ec0();				// 0xa38ec0
};
// The same for typed vectors. The template instance names are not soft: accept entries need
// --alias ??1?$SoftUtlVectorT@<T>@@QAE@XZ for each element type used.
template < class T >
class SoftUtlVectorT : public CUtlVector< T >
{
public:
	~SoftUtlVectorT();						// 0xa38ec0
};
// DECOMP: endsoft
