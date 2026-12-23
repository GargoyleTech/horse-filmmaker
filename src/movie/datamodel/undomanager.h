//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef UNDOMANAGER_H
#define UNDOMANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/utlsymbollarge.h"
#include "tier1/utllinkedlist.h"
#include "tier1/utlstack.h"


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class IUndoElement;
struct UndoInfo_t;
class IDmNotify;
class IUndoListChangedNotify;


//-----------------------------------------------------------------------------
// Undo/Redo stuff:
//-----------------------------------------------------------------------------
class CUndoManager
{
public:
	CUndoManager();
	~CUndoManager();

	void			Shutdown();
	void			SetUndoDepth( int nMaxUndoDepth );
	void			AddUndoElement( IUndoElement *pElement );
	void			Undo();
	void			Redo();
	void			TraceUndo( bool state );

	void			EnableUndo();
	void			DisableUndo();
	bool			IsEnabled() const;
	bool			HasUndoData() const;
	bool			UndoDataDiscarded() const;
	bool			HasRedoData() const;

	void			WipeUndo();
	void			WipeRedo();

	const char		*UndoDesc() const;
	const char		*RedoDesc() const;

	void			PushUndo( char const *udesc, char const *rdesc, int nChainingID );
	// SFM: PushRedo and AbortUndoableOperation report whether an undo stream was closed / rolled back (stock 0x10391080, 0x10391130 return al)
	bool			PushRedo();
	bool			AbortUndoableOperation();

	// SFM: undo-list access and change notification (stock 0x10390a50, 0x103906b0, 0x10390840, 0x10390f60, 0x103908b0); names are placeholders
	// SFM: out of line in undomanager.cpp (stock 0x390a50; CDataModel forwarders 0x353e00/0x353e10 tail-call them)
	int				GetUndoElementCount() const;
	IUndoElement	*GetUndoElement( int i );
	bool			HasItemsSinceStartOfStream() const;
	void			ResetChaining();
	bool			InstallUndoListChangedNotify( IUndoListChangedNotify *pNotify );
	void			RemoveUndoListChangedNotify( IUndoListChangedNotify *pNotify );
	void			NotifyUndoListChanged();

	CUtlSymbolLarge		GetUndoDescInternal( const char *context );
	CUtlSymbolLarge		GetRedoDescInternal( const char *context );

	void			GetUndoInfo( CUtlVector< UndoInfo_t >& list );

	bool			InstallNotificationCallback( IDmNotify *pNotify );
	void			RemoveNotificationCallback( IDmNotify *pNotify );
	bool			IsSuppressingNotify( ) const;
	void			SetSuppressingNotify( bool bSuppress );
	void			PushNotificationScope( const char *pReason, int nNotifySource, int nNotifyFlags );
	void			PopNotificationScope( bool bAbort );

	void			NotifyState( int nNotifyFlags );

private:
	void			Trace( const char *fmt, ... );

	// SFM: the undo list is a stack (stock layout: undo stack +0x00, redo stack +0x14, notifiers +0x28,
	// undo-list listeners +0x3c; AddUndoElement 0x10390ce0 pushes, Undo 0x10390d50 pops)
	CUtlStack< IUndoElement * >			m_UndoList;
	CUtlStack< IUndoElement * >			m_RedoStack;
	CUtlVector< IDmNotify* >			m_Notifiers;
	CUtlVector< IUndoListChangedNotify* >	m_UndoListChangedNotifiers; // SFM: stock +0x3c
	int				m_nMaxUndoDepth;
	int				m_nNesting;
	int				m_nNotifyNesting;
	CUtlSymbolLarge		m_UndoDesc;
	CUtlSymbolLarge		m_RedoDesc;
	int				m_nNotifySource;
	int				m_nNotifyFlags;
	const char*		m_pNotifyReason;
	int				m_nItemsAddedSinceStartOfStream;
	// Signals that next undo operation is the "Start" of a stream
	bool			m_bStreamStart : 1;
	bool			m_bTrace : 1;
	bool			m_bDiscarded : 1;
	bool			m_bEnabled : 1;
	bool			m_bSuppressingNotify : 1;

	int				m_nChainingID;
	int				m_PreviousChainingID;
};


//-----------------------------------------------------------------------------
// Is undo enabled
//-----------------------------------------------------------------------------
inline bool CUndoManager::IsEnabled() const
{
	return m_bEnabled;
}

inline void CUndoManager::NotifyState( int nNotifyFlags )
{
	// FIXME: Should suppress prevent notification being sent,
	// or prevent notification flags from being set in the first place?
	m_nNotifyFlags |= nNotifyFlags;
}


#endif // UNDOMANAGER_H
