//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "undomanager.h"
#include "datamodel.h"
#include "tier0/minidump.h"
#include "tier0/icommandline.h"

extern CDataModel *g_pDataModelImp;

CUndoManager::CUndoManager( ) :
	m_bEnabled( true ),
	m_bDiscarded( false ),
	m_nMaxUndoDepth( 4096 ),
	m_nNesting( 0 ),
	m_nNotifyNesting( 0 ),
	m_bStreamStart( false ),
	m_bTrace( false ),
	m_bSuppressingNotify( false ),
	m_nItemsAddedSinceStartOfStream( 0 ),
	m_nNotifySource( 0 ),
	m_nNotifyFlags( 0 ),
	m_nChainingID( 0 ),
	m_PreviousChainingID( 0 )
{
}

CUndoManager::~CUndoManager()
{
}

void CUndoManager::Shutdown()
{
	WipeUndo();
	WipeRedo();
}

bool CUndoManager::InstallNotificationCallback( IDmNotify *pNotify )
{
	if ( m_Notifiers.Find( pNotify ) >= 0 )
		return false;
	m_Notifiers.AddToTail( pNotify );
	return true;
}

void CUndoManager::RemoveNotificationCallback( IDmNotify *pNotify )
{
	m_Notifiers.FindAndRemove( pNotify );
}

// SFM: stock 0x10390f60
bool CUndoManager::InstallUndoListChangedNotify( IUndoListChangedNotify *pNotify )
{
	if ( m_UndoListChangedNotifiers.Find( pNotify ) >= 0 )
		return false;
	m_UndoListChangedNotifiers.AddToTail( pNotify );
	return true;
}

void CUndoManager::RemoveUndoListChangedNotify( IUndoListChangedNotify *pNotify )
{
	m_UndoListChangedNotifiers.FindAndRemove( pNotify );
}

// SFM: stock 0x103908b0
void CUndoManager::NotifyUndoListChanged()
{
	int nCount = m_UndoListChangedNotifiers.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		m_UndoListChangedNotifiers[ i ]->OnUndoListChanged();
	}
}

// SFM: stock 0x103906b0
bool CUndoManager::HasItemsSinceStartOfStream() const
{
	return m_nItemsAddedSinceStartOfStream > 0;
}

// SFM: stock 0x10390840; inlined into WipeUndo/Undo/Redo
void CUndoManager::ResetChaining()
{
	if ( m_nNesting <= 0 )
	{
		m_nChainingID = 0;
		m_PreviousChainingID = 0;
	}
}

bool CUndoManager::IsSuppressingNotify( ) const
{
	return m_bSuppressingNotify;
}

void CUndoManager::SetSuppressingNotify( bool bSuppress )
{
	m_bSuppressingNotify = bSuppress;
}

void CUndoManager::Trace( const char *fmt, ... )
{
	if ( !m_bTrace )
		return;

	char str[ 2048 ];
	va_list argptr;
	va_start( argptr, fmt );
	_vsnprintf( str, sizeof( str ) - 1, fmt, argptr );
	va_end( argptr );
	str[ sizeof( str ) - 1 ] = 0;

	char spaces[ 128 ];
	Q_memset( spaces, 0, sizeof( spaces ) );
	for ( int i = 0; i < ( m_nNesting * 3 ); ++i )
	{
		if ( i >= 127 )
			break;
		spaces[ i ] = ' ';
	}

	Msg( "%s%s", spaces, str );
}

void CUndoManager::SetUndoDepth( int nMaxUndoDepth )
{
	Assert( !HasUndoData() );
	m_nMaxUndoDepth = nMaxUndoDepth;
}

void CUndoManager::EnableUndo()
{
	m_bEnabled = true;
}

void CUndoManager::DisableUndo()
{
	m_bEnabled = false;
}

bool CUndoManager::HasUndoData() const
{
	return m_UndoList.Count() != 0;
}

bool CUndoManager::UndoDataDiscarded() const
{
	return m_bDiscarded;
}

bool CUndoManager::HasRedoData() const
{
	return m_RedoStack.Count() > 0;
}

void CUndoManager::PushNotificationScope( const char *pReason, int nNotifySource, int nNotifyFlags )
{
	if ( m_nNotifyNesting++ == 0 )
	{
		m_pNotifyReason = pReason;
		m_nNotifySource = nNotifySource;
		m_nNotifyFlags = nNotifyFlags;
	}
}

void CUndoManager::PopNotificationScope( bool bAbort )
{
	--m_nNotifyNesting;
	Assert( m_nNotifyNesting >= 0 );
	if ( m_nNotifyNesting == 0 )
	{
		if ( !bAbort && // If aborting, then everything should be unchanged, so no need to notify.
			 !m_bSuppressingNotify && 
			 ( ( m_nNotifyFlags & NOTIFY_CHANGE_MASK ) != 0 ) )
		{
			int nNotifyCount = m_Notifiers.Count();
			for( int i = 0; i < nNotifyCount; ++i )
			{
				m_Notifiers[i]->NotifyDataChanged( m_pNotifyReason, m_nNotifySource, m_nNotifyFlags );
			}
		}
		m_nNotifySource = 0;
		m_nNotifyFlags = 0;

		// SFM: closing the outermost scope while editing flushes the element framework (stock 0x10390937..0x10390953)
		if ( g_pDmElementFramework->GetPhase() == PH_EDIT )
		{
			g_pDmElementFramework->BeginEdit();
		}
	}
}



void CUndoManager::PushUndo( const char *udesc, const char *rdesc, int nChainingID )
{
	if ( !IsEnabled() )
		return;

	Trace( "[%d] Pushing undo '%s'\n", m_nNesting + 1, udesc );

	if ( m_nNesting++ == 0 )
	{
		m_PreviousChainingID = m_nChainingID;
		m_nChainingID = nChainingID;
		m_UndoDesc = g_pDataModel->GetSymbol( udesc );
		m_RedoDesc = ( udesc == rdesc ) ? m_UndoDesc : g_pDataModel->GetSymbol( rdesc );
		m_bStreamStart = true;
		m_nItemsAddedSinceStartOfStream = 0;
	}
}

// SFM: returns true when an undo stream with items was closed (stock 0x10391080)
bool CUndoManager::PushRedo()
{
	if ( !IsEnabled() )
		return false;

	Trace( "[%d] Popping undo '%s'\n", m_nNesting, m_UndoDesc.String() );

	bool bClosedStream = false;
	--m_nNesting;
	Assert( m_nNesting >= 0 );
	if ( m_nNesting == 0 )
	{
		if ( m_nItemsAddedSinceStartOfStream > 0 )
		{
			bClosedStream = true;
			WipeRedo();

			// Accumulate this operation into the previous "undo" operation if there is one
			if ( m_nChainingID != 0 &&
				m_PreviousChainingID == m_nChainingID )
			{
				// Walk undo list backward looking for previous end of stream and unmark that indicator
				for ( int i = m_UndoList.Count() - 1; i >= 0; --i )
				{
					IUndoElement *e = m_UndoList[ i ];
					if ( e && e->IsEndOfStream() )
					{
						e->SetEndOfStream( false );
						break;
					}
				}
			}
		}

		m_nItemsAddedSinceStartOfStream = 0;
	}
	return bClosedStream;
}

// SFM: returns true when the aborted stream was rolled back (stock 0x10391130)
bool CUndoManager::AbortUndoableOperation()
{
	if ( !IsEnabled() )
		return false;

	bool hasItems = m_nItemsAddedSinceStartOfStream > 0 ? true : false;
	
	Trace( "[%d] Aborting undo '%s'\n", m_nNesting, m_UndoDesc.String() );

	// Close off context
	PushRedo();

	if ( m_nNesting == 0 && hasItems )
	{
		Undo();
		WipeRedo();
		return true;
	}
	return false;
}

// SFM: undo-list accessors are out of line (stock 0x390a50)
int CUndoManager::GetUndoElementCount() const
{
	return m_UndoList.Count();
}

IUndoElement *CUndoManager::GetUndoElement( int i )
{
	return m_UndoList[ i ];
}

void CUndoManager::WipeUndo()
{
	CDisableUndoScopeGuard sg;

	for ( int i = 0; i < m_UndoList.Count(); ++i )
	{
		Trace( "WipeUndo '%s'\n", m_UndoList[ i ]->GetDesc() );

		m_UndoList[ i ]->Release();
	}
	m_UndoList.Clear();
	ResetChaining(); // SFM: stock 0x10390ac3
}

void CUndoManager::WipeRedo()
{
	int c = m_RedoStack.Count();
	if ( c == 0 )
		return;

	CUtlVector< DmElementHandle_t > handles;
	g_pDataModelImp->GetInvalidHandles( handles );
	g_pDataModelImp->MarkHandlesValid( handles );

	CDisableUndoScopeGuard sg;

	for ( int i = 0; i < c ; ++i )
	{
		IUndoElement *elem;
		elem = m_RedoStack[ i ];
		
		Trace( "WipeRedo '%s'\n", elem->GetDesc() );

		elem->Release();
	}

	m_RedoStack.Clear();

	g_pDataModelImp->MarkHandlesInvalid( handles );
}

void CUndoManager::AddUndoElement( IUndoElement *pElement )
{
	Assert( IsEnabled() );

	if ( !pElement )
		return;

	++m_nItemsAddedSinceStartOfStream;

	WipeRedo();

	/*
	// For later
	if ( m_UndoList.Count() >= m_nMaxUndos )
	{
		m_bDiscarded = true;
	}
	*/
	
	Trace( "AddUndoElement '%s'\n", pElement->GetDesc() );

	m_UndoList.Push( pElement );

	if ( m_bStreamStart )
	{
		pElement->SetEndOfStream( true );
		m_bStreamStart = false;
	}
}

void CUndoManager::Undo()
{
	CNotifyScopeGuard notify( "CUndoManager::Undo", NOTIFY_SOURCE_UNDO, NOTIFY_SETDIRTYFLAG );

	Trace( "Undo\n======\n" );

	bool saveEnabled = m_bEnabled;
	m_bEnabled = false;
	// SFM: pops from the undo stack, counting down from the top (stock 0x10390d97..0x10390e06)
	for ( int i = m_UndoList.Count() - 1; i >= 0; --i )
	{
		IUndoElement *action = NULL;
		m_UndoList.Pop( action );
		Assert( action );

		Trace( "  %s\n", action->GetDesc() );

		action->Undo();
		m_RedoStack.Push( action );
		if ( action->IsEndOfStream() )
			break;
	}

	Trace( "======\n\n" );

	m_bEnabled = saveEnabled;
	ResetChaining(); // SFM: stock 0x10390e2b
}

void CUndoManager::Redo()
{
	CNotifyScopeGuard notify( "CUndoManager::Redo", NOTIFY_SOURCE_UNDO, NOTIFY_SETDIRTYFLAG );

	Trace( "Redo\n======\n" );

	bool saveEnabled = m_bEnabled;
	m_bEnabled = false;
	// SFM: no end-of-stream flag; the loop breaks at the next stream start (stock 0x10390eea..0x10390f09)
	while ( m_RedoStack.Count() > 0 )
	{
		IUndoElement *action = NULL;
		m_RedoStack.Pop( action );
		Assert( action );

		Trace( "  %s\n", action->GetDesc() );

		action->Redo();
		m_UndoList.Push( action );
		if ( m_RedoStack.Count() > 0 && m_RedoStack.Top()->IsEndOfStream() )
			break;
	}

	Trace( "======\n\n" );

	m_bEnabled = saveEnabled;
	ResetChaining(); // SFM: stock 0x10390f2b
}

const char *CUndoManager::UndoDesc() const
{
	if ( m_UndoList.Count() <= 0 )
		return "";

	IUndoElement *action = m_UndoList.Top();
	return action->UndoDesc();
}

const char *CUndoManager::RedoDesc() const
{
	if ( m_RedoStack.Count() <= 0 )
	{
		return "";
	}

	IUndoElement *action = m_RedoStack.Top();
	return action->RedoDesc();
}

CUtlSymbolLarge CUndoManager::GetUndoDescInternal( const char *context )
{
	if ( m_nNesting <= 0 )
	{
		// SFM: the first missing CUndoScopeGuard raises an error through a temporary logging state and writes a minidump (stock 0x10390980)
		static bool s_bFirstTime = true;
		if ( s_bFirstTime )
		{
			s_bFirstTime = false;
			LoggingSystem_PushLoggingState( false, true );
			static CNonFatalLoggingResponsePolicy s_NonFatalLoggingResponsePolicy;
			LoggingSystem_SetLoggingResponsePolicy( &s_NonFatalLoggingResponsePolicy );
			static CSimpleWindowsLoggingListener s_SimpleWindowsLoggingListener;
			LoggingSystem_RegisterLoggingListener( &s_SimpleWindowsLoggingListener );
			Error( "Error in the undo system! Writing minidump...\n\nWhile you should be able to continue to work,\nit would be safer to save, quit and restart.\n" );
			LoggingSystem_PopLoggingState( false );
			WriteMiniDump();
		}
		return g_pDataModel->GetSymbol( context );
	}
	return m_UndoDesc;
}

CUtlSymbolLarge CUndoManager::GetRedoDescInternal( const char *context )
{
	if ( m_nNesting <= 0 )
	{
		// Warning( "CUndoManager::GetRedoDescInternal:  undoable operation missing CUndoScopeGuard in application\nContext( %s )", context );
		return g_pDataModel->GetSymbol( context );
	}
	return m_RedoDesc;
}

void CUndoManager::GetUndoInfo( CUtlVector< UndoInfo_t >& list )
{
	// Needs to persist after function returns...
	static CUtlSymbolTable table;

	int ops = 0;
	for ( int i = m_UndoList.Count() - 1; i >= 0; --i )
	{
		++ops;
		IUndoElement *action = m_UndoList[ i ];
		Assert( action );
		bool bEndOfStream = action->IsEndOfStream();

		UndoInfo_t info;
		info.undo = action->UndoDesc();
		info.redo = action->RedoDesc();

		// This is a hack because GetDesc() returns a static char buf[] and so the last one will clobber them all
		// So we have the requester pass in a temporary string table so we can get a ptr to a CUtlSymbol in the table
		// and use that.  Sigh.
		const char *desc = action->GetDesc();
		CUtlSymbol sym = table.AddString( desc );
		info.desc = table.String( sym );
		info.terminator = bEndOfStream;
		info.numoperations = bEndOfStream ? ops : 1;

		list.AddToTail( info );

		if ( bEndOfStream )
		{
			ops = 0;
		}
	}
}

void CUndoManager::TraceUndo( bool state )
{
	m_bTrace = state;
}
