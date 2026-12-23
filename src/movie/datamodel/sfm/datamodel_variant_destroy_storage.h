#include "datamodel/dmattributetypes.h"

class CDmAttribute;

class CDmVariant
{
public:
	void ConstructValue();
	void Set( DmAttributeType_t type, const void *data );
	void Set( const CDmAttribute *attribute );
	template<class T> void CopyArray( const CUtlVector<T> &source );

public:
	void DestroyValue();

private:

	DmAttributeType_t m_Type;
	// Reserve word-aligned storage for the largest scalar value, VMatrix.
	int m_Value[sizeof(VMatrix) / sizeof(int)];
};
