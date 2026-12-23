//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "DmElementFramework.h"
#include "datamodel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Singleton instance
//-----------------------------------------------------------------------------
static CDmElementFramework g_DmElementFramework;
CDmElementFramework *g_pDmElementFrameworkImp = &g_DmElementFramework;
IDmElementFramework *g_pDmElementFramework = &g_DmElementFramework;


//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CDmElementFramework::CDmElementFramework() : m_phase( PH_EDIT ), m_dirtyElements( 128, 256 ) 
{
}

	
//-----------------------------------------------------------------------------
// Methods of IAppSystem
//-----------------------------------------------------------------------------
bool CDmElementFramework::Connect( CreateInterfaceFn factory )
{
	return true;
}

void CDmElementFramework::Disconnect()
{
}

void *CDmElementFramework::QueryInterface( const char *pInterfaceName )
{
	if ( !V_strcmp( pInterfaceName, VDMELEMENTFRAMEWORK_VERSION ) )
		return (IDmElementFramework*)this;

	return NULL;
}

InitReturnVal_t CDmElementFramework::Init( )
{
	return INIT_OK;
}

void CDmElementFramework::Shutdown()
{
	m_dependencyGraph.Cleanup();
}


//-----------------------------------------------------------------------------
// element framework phase transition methods
//-----------------------------------------------------------------------------
void CDmElementFramework::EditApply()
{
	g_pDataModelImp->RemoveUnreferencedElements();
}

// SFM: no clearDirtyFlags argument; elements are always cleaned and change notifications flushed (stock 0x1038f210)
void CDmElementFramework::Resolve()
{
	int nCount = m_dirtyElements.Count();
	for ( int ei = 0; ei < nCount; ++ei )
	{
		DmElementHandle_t h = m_dirtyElements[ ei ];
		CDmElement *pElement = g_pDataModel->GetElement( h );
		if ( !pElement )
			continue;

		pElement->Resolve();
		CDmeElementAccessor::MarkAttributesClean( pElement ); // marks the element and all attributes clean
	}

	m_dirtyElements.RemoveAll();

	ProcessChangeNotifications();
}

// SFM: stock 0x1038f160
void CDmElementFramework::ProcessChangeNotifications()
{
	int nCount = m_SFM_ChangeNotifyElements.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		CDmElement *pElement = g_pDataModel->GetElement( m_SFM_ChangeNotifyElements[ i ] );
		if ( pElement )
		{
			pElement->DispatchChangeNotifications();
		}
	}
	m_SFM_ChangeNotifyElements.RemoveAll();

	nCount = m_SFM_ChangeListeners.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		m_SFM_ChangeListeners[ i ]->OnDataModelChanged();
	}

	nCount = m_SFM_ChangedElements.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		CDmElement *pElement = g_pDataModel->GetElement( m_SFM_ChangedElements[ i ] );
		if ( pElement )
		{
			pElement->ClearChangeState();
		}
	}
	m_SFM_ChangedElements.RemoveAll();
}


//-----------------------------------------------------------------------------
// Returns the current phase
//-----------------------------------------------------------------------------
DmPhase_t CDmElementFramework::GetPhase()
{
	return FastGetPhase();
}

void CDmElementFramework::SetOperators( const CUtlVector< IDmeOperator* > &operators )
{
	VPROF( "CDmElementFramework::SetOperators()" );
	m_dependencyGraph.Reset( operators );
}

void CDmElementFramework::BeginEdit()
{
	Assert( m_phase == PH_EDIT || m_phase == PH_OUTPUT );

	if ( m_phase == PH_EDIT )
	{
		m_phase = PH_EDIT_APPLY;
		EditApply();

		m_phase = PH_EDIT_RESOLVE;
		Resolve();
	}

	m_phase = PH_EDIT;
}

// SFM: always resolves (stock 0x1038f360)
void CDmElementFramework::Operate()
{
	VPROF( "CDmElementFramework::Operate" );

	Assert( m_phase == PH_EDIT || m_phase == PH_OUTPUT );

	if ( m_phase == PH_EDIT )
	{
		{
			VPROF( "CDmElementFramework::PH_EDIT_APPLY" );
			m_phase = PH_EDIT_APPLY;
			EditApply();
		}

		{
			VPROF( "CDmElementFramework::PH_EDIT_RESOLVE" );
			m_phase = PH_EDIT_RESOLVE;
			Resolve();
		}
	}

	{
		VPROF( "CDmElementFramework::PH_DEPENDENCY" );
		m_phase = PH_DEPENDENCY;
		bool cycle = m_dependencyGraph.CullAndSortOperators();
		if ( cycle )
		{
			Warning( "Operator cycle found during dependency graph traversal!\n" );
		}
	}

	{
		VPROF( "CDmElementFramework::PH_OPERATE" );
		m_phase = PH_OPERATE;
		const CUtlVector< IDmeOperator* > &operatorsToRun = m_dependencyGraph.GetSortedOperators();
		uint on = operatorsToRun.Count();
		for ( uint oi = 0; oi < on; ++oi )
		{
			operatorsToRun[ oi ]->Operate();
		}
	}

	{
		VPROF( "CDmElementFramework::PH_OPERATE_RESOLVE" );
		m_phase = PH_OPERATE_RESOLVE;
		Resolve();
	}

	g_pDataModelImp->CommitSymbols();
	m_phase = PH_OUTPUT; // SFM: set after the symbol commit (stock 0x1038f44a)
}

void CDmElementFramework::AddElementToDirtyList( DmElementHandle_t hElement )
{
	m_dirtyElements.AddToTail( hElement );
}

// SFM: stock 0x1038f580
void CDmElementFramework::AddElementToChangedList( DmElementHandle_t hElement )
{
	m_SFM_ChangedElements.AddToTail( hElement );
}

// SFM: stock 0x1038f5e0
void CDmElementFramework::AddElementToChangeNotifyList( DmElementHandle_t hElement )
{
	m_SFM_ChangeNotifyElements.AddToTail( hElement );
}

void CDmElementFramework::RemoveCleanElementsFromDirtyList()
{
	int nCount = m_dirtyElements.Count();
	while ( --nCount >= 0 )
	{
		DmElementHandle_t h = m_dirtyElements[ nCount ];
		CDmElement *pElement = g_pDataModel->GetElement( h );
		// SFM: stale handles are dropped as well (stock 0x38f100)
		if ( pElement && CDmeElementAccessor::IsDirty( pElement ) )
			continue;

		m_dirtyElements.FastRemove( nCount );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get the list of sorted operators in their current order. Note this
// function does not perform sort operation, merely retrieves the list of
// sorted operators generated by the last call to CullAndSortOperators().
//-----------------------------------------------------------------------------
const CUtlVector< IDmeOperator* > &CDmElementFramework::GetSortedOperators() const
{
	return m_dependencyGraph.GetSortedOperators();
}

// SFM: stock 0x1038f650
void CDmElementFramework::InstallDataModelChangedListener( IDataModelChangedListener *pListener )
{
	m_SFM_ChangeListeners.AddToTail( pListener );
}

// SFM: stock 0x1038f500
void CDmElementFramework::RemoveDataModelChangedListener( IDataModelChangedListener *pListener )
{
	m_SFM_ChangeListeners.FindAndRemove( pListener );
}

