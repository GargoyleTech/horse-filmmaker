//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef DMELEMENTFRAMEWORK_H
#define DMELEMENTFRAMEWORK_H

#ifdef _WIN32
#pragma once
#endif

#include "datamodel/idatamodel.h"
#include "tier1/utlvector.h"
#include "dependencygraph.h"


//-----------------------------------------------------------------------------
// element framework implementation
//-----------------------------------------------------------------------------
class CDmElementFramework : public CBaseAppSystem< IDmElementFramework >
{
public:
	CDmElementFramework();

public:
	// Methods of IAppSystem
	virtual bool Connect( CreateInterfaceFn factory );
	virtual void Disconnect();
	virtual void *QueryInterface( const char *pInterfaceName );
	virtual InitReturnVal_t Init();
	virtual void Shutdown();

	// Methods of IDmElementFramework
	virtual DmPhase_t GetPhase();
	virtual void SetOperators( const CUtlVector< IDmeOperator* > &operators );
	virtual void BeginEdit(); // ends in edit phase, forces apply/resolve if from edit phase
	virtual void Operate(); // ends in output phase

	// Get the sorted operators in their current order, does not perform sort.
	virtual const CUtlVector< IDmeOperator* > &GetSortedOperators() const; 

	
	// SFM: stock vtable slots 13/14
	virtual void InstallDataModelChangedListener( IDataModelChangedListener *pListener );
	virtual void RemoveDataModelChangedListener( IDataModelChangedListener *pListener );

public:
	// Other public methods
	void AddElementToDirtyList( DmElementHandle_t hElement );

	// SFM: lists fed by CDmElement::NotifyChangedInternal (stock 0x1038f580 / 0x1038f5e0); names are placeholders
	void AddElementToChangedList( DmElementHandle_t hElement );
	void AddElementToChangeNotifyList( DmElementHandle_t hElement );
	void RemoveCleanElementsFromDirtyList();

	// Non-virtual methods of identical virtual functions
	DmPhase_t FastGetPhase();


private:
	void EditApply();

	// Invoke the resolve method
	// SFM: always clears dirty flags and then flushes change notifications (stock 0x1038f210)
	void Resolve();
	// SFM: stock 0x1038f160; name is a placeholder
	void ProcessChangeNotifications();

	CDependencyGraph m_dependencyGraph;
	CUtlVector< DmElementHandle_t > m_dirtyElements;
	// SFM: three more vectors before m_phase (stock: +0x78 and +0x8c filled by 0x1038f580/0x1038f5e0, +0xa0 used by vtable slots 13/14, m_phase at +0xb4 per GetPhase 0x1038f0d0)
	CUtlVector< DmElementHandle_t > m_SFM_ChangedElements;
	CUtlVector< DmElementHandle_t > m_SFM_ChangeNotifyElements;
	CUtlVector< IDataModelChangedListener * > m_SFM_ChangeListeners;
	DmPhase_t m_phase;
};


//-----------------------------------------------------------------------------
// Singleton
//-----------------------------------------------------------------------------
extern CDmElementFramework *g_pDmElementFrameworkImp;


//-----------------------------------------------------------------------------
// Inline methods
//-----------------------------------------------------------------------------
inline DmPhase_t CDmElementFramework::FastGetPhase()
{
	return m_phase;
}


#endif // DMELEMENTFRAMEWORK_H