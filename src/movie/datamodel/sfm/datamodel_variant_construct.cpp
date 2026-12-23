#include "datamodel_variant_storage.h"

void CDmVariant::ConstructValue()
{
	switch ( m_Type )
	{
	case AT_ELEMENT:
	case AT_INT:
	case AT_FLOAT:
	case AT_BOOL:
		return;
	case AT_COLOR:
		Construct( reinterpret_cast<Color *>(m_Value) );
		return;
	case AT_STRING:
		Construct( reinterpret_cast<CUtlSymbolLarge *>(m_Value) );
		return;
	case AT_VOID:
		Construct( reinterpret_cast<CUtlBinaryBlock *>(m_Value) );
		return;
	case AT_TIME:
		Construct( reinterpret_cast<DmeTime_t *>(m_Value) );
		return;
	case AT_INT_ARRAY:
		Construct( reinterpret_cast<CUtlVector<int> *>(m_Value) );
		return;
	case AT_FLOAT_ARRAY:
		Construct( reinterpret_cast<CUtlVector<float> *>(m_Value) );
		return;
	case AT_BOOL_ARRAY:
		Construct( reinterpret_cast<CUtlVector<bool> *>(m_Value) );
		return;
	case AT_COLOR_ARRAY:
		Construct( reinterpret_cast<CUtlVector<Color> *>(m_Value) );
		return;
	case AT_VECTOR2_ARRAY:
		Construct( reinterpret_cast<CUtlVector<Vector2D> *>(m_Value) );
		return;
	case AT_VECTOR3_ARRAY:
		Construct( reinterpret_cast<CUtlVector<Vector> *>(m_Value) );
		return;
	case AT_VECTOR4_ARRAY:
		Construct( reinterpret_cast<CUtlVector<Vector4D> *>(m_Value) );
		return;
	case AT_QANGLE_ARRAY:
		Construct( reinterpret_cast<CUtlVector<QAngle> *>(m_Value) );
		return;
	case AT_QUATERNION_ARRAY:
		Construct( reinterpret_cast<CUtlVector<Quaternion> *>(m_Value) );
		return;
	case AT_VMATRIX_ARRAY:
		Construct( reinterpret_cast<CUtlVector<VMatrix> *>(m_Value) );
		return;
	case AT_STRING_ARRAY:
		Construct( reinterpret_cast<CUtlVector<CUtlSymbolLarge> *>(m_Value) );
		return;
	case AT_VOID_ARRAY:
		Construct( reinterpret_cast<CUtlVector<CUtlBinaryBlock> *>(m_Value) );
		return;
	case AT_TIME_ARRAY:
		Construct( reinterpret_cast<CUtlVector<DmeTime_t> *>(m_Value) );
		return;
	case AT_ELEMENT_ARRAY:
		Construct( reinterpret_cast<CUtlVector<DmElementHandle_t> *>(m_Value) );
		break;
	}
}
