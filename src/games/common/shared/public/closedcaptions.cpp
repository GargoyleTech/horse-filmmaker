//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================
#include "closedcaptions.h"
#include "filesystem.h"
#include "tier1/utlbuffer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Assumed to be set up by calling code
bool AsyncCaption_t::LoadFromFile( char const *pchFullPath )
{
	FileHandle_t fh = g_pFullFileSystem->Open( pchFullPath, "rb" );
	if ( FILESYSTEM_INVALID_HANDLE == fh )
		return false;

	MEM_ALLOC_CREDIT();

	CUtlBuffer dirbuffer;

	// Read the header and the directory
	const char *pProblem = NULL;
	if ( g_pFullFileSystem->Read( &m_Header, sizeof( m_Header ), fh ) != sizeof( m_Header ) || m_Header.magic != COMPILED_CAPTION_FILEID )
		pProblem = "is not a compiled caption file";
	else if ( m_Header.version != COMPILED_CAPTION_VERSION )
		pProblem = "has an unknown version";
	else if ( m_Header.directorysize < 0 || m_Header.directorysize > 64 * 1024 || m_Header.blocksize <= 0 || m_Header.blocksize > 1024 * 1024 ||
			  m_Header.numblocks < 0 || m_Header.numblocks > 64 * 1024 )
		pProblem = "is damaged";
	else
	{
		int directoryBytes = m_Header.directorysize * sizeof( CaptionLookup_t );
		m_CaptionDirectory.EnsureCapacity( m_Header.directorysize );
		dirbuffer.EnsureCapacity( directoryBytes );
		if ( g_pFullFileSystem->Read( dirbuffer.Base(), directoryBytes, fh ) != directoryBytes )
			pProblem = "ends early";
	}
	g_pFullFileSystem->Close( fh );

	if ( pProblem )
	{
		Warning( "%s %s, its captions are not used\n", pchFullPath, pProblem );
		return false;
	}

	m_CaptionDirectory.CopyArray( (const CaptionLookup_t *)dirbuffer.PeekGet(), m_Header.directorysize );
	m_CaptionDirectory.RedoSort( true );

	m_DataBaseFile = pchFullPath;
	return true;
}
