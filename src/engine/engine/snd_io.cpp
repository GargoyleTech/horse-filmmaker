//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//
//===========================================================================//
#include "tier1/utlvector.h"
#include "tier2/riff.h"
#include "snd_io.h"
#include "filesystem.h"
#include "filesystem_engine.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Implements Audio IO on the engine's COMMON filesystem
//-----------------------------------------------------------------------------
class COM_IOReadBinary : public IFileReadBinary
{
public:
	int open( const char *pFileName );
	int read( void *pOutput, int size, int file );
	void seek( int file, int pos );
	unsigned int tell( int file );
	unsigned int size( int file );
	void close( int file );
private:
    CThreadFastMutex m_guard;
    CUtlVector<FileHandle_t> m_files;
    FileHandle_t lookup(int token, bool release=false)
    {
        AUTO_LOCK(m_guard);
        if (token <= 0 || token > m_files.Count()) return nullptr;
        FileHandle_t h = m_files[token-1];
        if (release) m_files[token-1] = nullptr;
        return h;
    }
};


// prepend sound/ to the filename -- all sounds are loaded from the sound/ directory
int COM_IOReadBinary::open( const char *pFileName )
{
	char namebuffer[512];
	FileHandle_t hFile;
	Q_strncpy( namebuffer, "sound", sizeof( namebuffer ) );

	// the server is sending back sound names with slashes in front... 
	if ( pFileName[0] != '/' && pFileName[0] != '\\' )
	{
		Q_strncat( namebuffer, "/", sizeof( namebuffer ), COPY_ALL_CHARACTERS );
	}

	Q_strncat( namebuffer, pFileName, sizeof( namebuffer ), COPY_ALL_CHARACTERS );

	hFile = g_pFileSystem->Open( namebuffer, "rb", "GAME" );

	if (!hFile) return 0;
    AUTO_LOCK(m_guard);
    for (int i=0; i<m_files.Count(); ++i)
    {
        if (!m_files[i]) { m_files[i] = hFile; return i+1; }
    }
    return m_files.AddToTail(hFile)+1;
}

int COM_IOReadBinary::read( void *pOutput, int size, int file )
{
	FileHandle_t handle=lookup(file);
    if (!handle)
		return 0;

	return g_pFileSystem->Read( pOutput, size, handle );
}

void COM_IOReadBinary::seek( int file, int pos )
{
	FileHandle_t handle=lookup(file);
    if (!handle)
		return;

	g_pFileSystem->Seek( handle, pos, FILESYSTEM_SEEK_HEAD );
}

unsigned int COM_IOReadBinary::tell( int file )
{
	FileHandle_t handle=lookup(file);
    if (!handle)
		return 0;

	return g_pFileSystem->Tell( handle );
}

unsigned int COM_IOReadBinary::size( int file )
{
	FileHandle_t handle=lookup(file);
    if (!handle)
		return 0;

	return g_pFileSystem->Size( handle );
}

void COM_IOReadBinary::close( int file )
{
	FileHandle_t handle=lookup(file,true);
    if (!handle)
		return;

	g_pFileSystem->Close( handle );
}

static COM_IOReadBinary io;
IFileReadBinary *g_pSndIO = &io;

