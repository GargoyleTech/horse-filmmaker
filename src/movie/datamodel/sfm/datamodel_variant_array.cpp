#include "datamodel/dmattribute.h"
#include "datamodel_variant_storage.h"

// Declare the linked destruction entry points without exposing definitions to
// the inliner. The donor binds them to the SDK destructors used by IFM.
template<class T> void DestructVariant( T *value );
template<class T> class VariantArray
{
public:
	~VariantArray();
};

__forceinline void CDmVariant::DestroyValue()
{
	switch ( m_Type )
	{
	case AT_ELEMENT:
	case AT_INT:
	case AT_FLOAT:
	case AT_BOOL:
	case AT_STRING:
	case AT_TIME:
	case AT_COLOR:
	case AT_VECTOR2:
	case AT_VECTOR3:
	case AT_VECTOR4:
	case AT_QANGLE:
	case AT_QUATERNION:
	case AT_VMATRIX:
		return;
	case AT_VOID:
		DestructVariant( reinterpret_cast<CUtlBinaryBlock *>(m_Value) );
		return;
	case AT_INT_ARRAY:
		reinterpret_cast<VariantArray<int> *>(m_Value)->~VariantArray();
		return;
	case AT_FLOAT_ARRAY:
		reinterpret_cast<VariantArray<float> *>(m_Value)->~VariantArray();
		return;
	case AT_BOOL_ARRAY:
		reinterpret_cast<VariantArray<bool> *>(m_Value)->~VariantArray();
		return;
	case AT_COLOR_ARRAY:
		reinterpret_cast<VariantArray<Color> *>(m_Value)->~VariantArray();
		return;
	case AT_VECTOR2_ARRAY:
		reinterpret_cast<VariantArray<Vector2D> *>(m_Value)->~VariantArray();
		return;
	case AT_VECTOR3_ARRAY:
		reinterpret_cast<VariantArray<Vector> *>(m_Value)->~VariantArray();
		return;
	case AT_VECTOR4_ARRAY:
		reinterpret_cast<VariantArray<Vector4D> *>(m_Value)->~VariantArray();
		return;
	case AT_QANGLE_ARRAY:
		reinterpret_cast<VariantArray<QAngle> *>(m_Value)->~VariantArray();
		return;
	case AT_QUATERNION_ARRAY:
		reinterpret_cast<VariantArray<Quaternion> *>(m_Value)->~VariantArray();
		return;
	case AT_VMATRIX_ARRAY:
		reinterpret_cast<VariantArray<VMatrix> *>(m_Value)->~VariantArray();
		return;
	case AT_STRING_ARRAY:
		reinterpret_cast<VariantArray<CUtlSymbolLarge> *>(m_Value)->~VariantArray();
		return;
	case AT_VOID_ARRAY:
		reinterpret_cast<VariantArray<CUtlBinaryBlock> *>(m_Value)->~VariantArray();
		return;
	case AT_TIME_ARRAY:
		reinterpret_cast<VariantArray<DmeTime_t> *>(m_Value)->~VariantArray();
		return;
	case AT_ELEMENT_ARRAY:
		reinterpret_cast<VariantArray<DmElementHandle_t> *>(m_Value)->~VariantArray();
		return;
	}
}

template<class T>
void CDmVariant::CopyArray( const CUtlVector<T> &source )
{
	const DmAttributeType_t type =
		static_cast<DmAttributeType_t>( CDmAttributeInfo<CUtlVector<T> >::ATTRIBUTE_TYPE );
	if ( type != m_Type )
	{
		DestroyValue();
		m_Type = type;
		ConstructValue();
	}
	*reinterpret_cast<CUtlVector<T> *>(m_Value) = source;
}

template void CDmVariant::CopyArray( const CUtlVector<int> & );
template void CDmVariant::CopyArray( const CUtlVector<Color> & );
template void CDmVariant::CopyArray( const CUtlVector<Quaternion> & );
template void CDmVariant::CopyArray( const CUtlVector<VMatrix> & );
template void CDmVariant::CopyArray( const CUtlVector<CUtlSymbolLarge> & );
template void CDmVariant::CopyArray( const CUtlVector<DmeTime_t> & );

void CDmVariant::Set( const CDmAttribute *attribute )
{
	if ( !attribute )
	{
		Set( AT_UNKNOWN, NULL );
		return;
	}
	Set( attribute->GetType(), attribute->GetValueUntyped() );
}
