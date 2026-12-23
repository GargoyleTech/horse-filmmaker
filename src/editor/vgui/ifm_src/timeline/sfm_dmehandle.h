// Lane "timeline": soft stand-in for CDmeHandle< CDmeClip >.
// SFM: the ifm code calls its CDmeHandle<CDmeClip>::Set copy at 0x166480 (CTimeLinePanel::AttachClipToPanel 0x210ac0 +0x2b,
// SetClipNeighbors 0x210ff0 +0x21, OnStartDragging 0x21d950 +0xfc, CFilmStripPanel::SetSequenceClip 0x2470f0 +0x33), while the
// fact table binds the real CDmeHandle<CDmeClip,0>::Set name to the movieobjects copy at 0x801c0. 0x166480 is already
// bound to the soft SoftDmeHandle_r6<CDmeClip>::Set (include/templates/softdmehandle_r6.h), so this class reuses that
// Set and adds the rest of the CDmeHandle interface (same bodies as datamodel/dmehandle.h).
#ifndef IFM_SFM_TIMELINE_SFM_DMEHANDLE_H
#define IFM_SFM_TIMELINE_SFM_DMEHANDLE_H
#include "datamodel/dmelement.h"
#include "datamodel/dmehandle.h"
#include "templates/softdmehandle_r6.h"

// DECOMP: soft
template< class DmeType >
class CDmeHandleSFM : public SoftDmeHandle_r6< DmeType >
{
	typedef SoftDmeHandle_r6< DmeType > BaseClass;
public:
	CDmeHandleSFM() {}
	explicit CDmeHandleSFM( CDmElement *pObject ) { this->Set( pObject ); }
	CDmeHandleSFM( DmElementHandle_t h ) { this->Set( h ); }
	CDmeHandleSFM( const CDmeHandleSFM &handle ) { this->Set( handle.m_handle ); }
	template < class T, HandleType_t HT >
	CDmeHandleSFM( const CDmeHandle< T, HT > &handle ) { this->Set( handle.GetHandle() ); }

	template < class T, HandleType_t HT >
	CDmeHandleSFM& operator=( const CDmeHandle< T, HT > &handle ) { this->Set( handle.GetHandle() ); return *this; }
	// (no user copy-assignment: like CDmeHandle, whose operator= is a template, same-type assignment is a bitwise copy;
	// stock OnDroppablePanelPaint 0x221250 +0x4f5 copies ClipDropPos_t with movq)

	DmeType *Get() { return static_cast< DmeType* >( g_pDataModel->GetElement( this->m_handle ) ); }
	const DmeType *Get() const { return static_cast< DmeType* >( g_pDataModel->GetElement( this->m_handle ) ); }
	DmElementHandle_t GetHandle() const { return this->m_handle; }

	operator DmeType*() { return Get(); }
	operator const DmeType*() const { return Get(); }
	operator DmElementHandle_t() const { return this->m_handle; }
	DmeType* operator->() { return Get(); }
	const DmeType* operator->() const { return Get(); }

	CDmeHandleSFM& operator=( DmElementHandle_t h ) { this->Set( h ); return *this; }
	CDmeHandleSFM& operator=( CDmElement *pObject ) { this->Set( pObject ); return *this; }

	bool operator==( const CDmeHandleSFM &h ) const { return this->m_handle == h.m_handle; }
	bool operator!=( const CDmeHandleSFM &h ) const { return !operator==( h ); }
	bool operator==( DmeType *pObject ) const
	{
		DmElementHandle_t h = pObject ? pObject->GetHandle() : DMELEMENT_HANDLE_INVALID;
		return this->m_handle == h;
	}
	bool operator!=( DmeType *pObject ) const { return !operator==( pObject ); }
	bool operator==( DmElementHandle_t h ) const { return ( this->m_handle == h ); }
	bool operator!=( DmElementHandle_t h ) const { return ( this->m_handle != h ); }
	operator bool() const { return ( Get() != NULL ); }
	bool operator!() const { return ( Get() == NULL ); }
};
// DECOMP: endsoft

#endif
