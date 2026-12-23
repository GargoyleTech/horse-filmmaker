// Round 6 (templates lane): soft stand-in for CDmeHandle< T, HT_WEAK > copies whose real CDmeHandle names are
// hard facts elsewhere (0x801c0). Same body as datamodel/dmehandle.h.
#pragma once
#include "datamodel/dmelement.h"
#include "datamodel/dmehandle.h"

// DECOMP: soft
template< class DmeType >
class SoftDmeHandle_r6 : public CDmeElementRefHelper
{
public:
	SoftDmeHandle_r6() : m_handle( DMELEMENT_HANDLE_INVALID ) {}
	SoftDmeHandle_r6( const SoftDmeHandle_r6 &handle ) : m_handle( DMELEMENT_HANDLE_INVALID )
	{
		Set( handle.m_handle );
	}
	~SoftDmeHandle_r6()
	{
		if ( !g_pDataModel )
			return;
		Unref( m_handle, HT_WEAK );
	}

	void Set( CDmElement *pObject )
	{
		Set( pObject ? pObject->GetHandle() : DMELEMENT_HANDLE_INVALID );
	}

	void Set( DmElementHandle_t h )
	{
		if ( h == m_handle )
			return;

		Unref( m_handle, HT_WEAK );

		m_handle = h;
		if ( h != DMELEMENT_HANDLE_INVALID )
		{
			CDmElement *pElement = g_pDataModel->GetElement( m_handle );
			if ( pElement && !pElement->IsA( DmeType::GetStaticTypeSymbol() ) )
			{
				m_handle = DMELEMENT_HANDLE_INVALID;
			}
		}

		Ref( m_handle, HT_WEAK );
	}

	SoftDmeHandle_r6 &operator=( CDmElement *pObject )
	{
		Set( pObject );
		return *this;
	}

	DmElementHandle_t m_handle;
};
// DECOMP: endsoft
