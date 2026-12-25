//===== Copyright 2005-2009, Valve Corporation, All rights reserved. ======//
//
// Purpose: Helper methods + classes for sound
//
//===========================================================================//

#include "tier1/strtools.h" // SFM: included ahead of the public headers that pull it in
#include "tier1/utlrbtree.h" // SFM: included ahead of the public headers that pull it in
#include "tier1/functors.h" // SFM: included ahead of the public headers that pull it in
#include "tier1/utlbuffer.h" // SFM: included ahead of the public headers that pull it in
#include "tier1/utlvector.h"
#include "tier0/threadtools.h"
#include "tier2/soundutils.h"
#include "tier2/riff.h"
#include "tier2/tier2.h"
#include "filesystem.h"

#ifdef IS_WINDOWS_PC

#include <windows.h> // WAVEFORMATEX, WAVEFORMAT and ADPCM WAVEFORMAT!!!
#include <mmreg.h>

#else


#endif

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// The RIFF interfaces pass files around as int, which can't hold a FileHandle_t
// in 64-bit builds. They get a 1-based slot in this table instead, 0 is no file.
//-----------------------------------------------------------------------------
class CFSIOFileTable
{
public:
	int Add( FileHandle_t hFile );
	FileHandle_t Get( int file );
	FileHandle_t Remove( int file );

private:
	CThreadFastMutex m_Mutex;
	CUtlVector< FileHandle_t > m_Files;
};

int CFSIOFileTable::Add( FileHandle_t hFile )
{
	if ( !hFile )
		return 0;

	AUTO_LOCK( m_Mutex );
	int nSlot = m_Files.Find( (FileHandle_t)NULL );
	if ( nSlot == m_Files.InvalidIndex() )
	{
		nSlot = m_Files.AddToTail();
	}
	m_Files[ nSlot ] = hFile;
	return nSlot + 1;
}

FileHandle_t CFSIOFileTable::Get( int file )
{
	AUTO_LOCK( m_Mutex );
	return m_Files.IsValidIndex( file - 1 ) ? m_Files[ file - 1 ] : NULL;
}

FileHandle_t CFSIOFileTable::Remove( int file )
{
	AUTO_LOCK( m_Mutex );
	if ( !m_Files.IsValidIndex( file - 1 ) )
		return NULL;

	FileHandle_t hFile = m_Files[ file - 1 ];
	m_Files[ file - 1 ] = NULL;
	return hFile;
}


//-----------------------------------------------------------------------------
// RIFF reader/writers that use the file system
//-----------------------------------------------------------------------------
class CFSIOReadBinary : public IFileReadBinary
{
public:
	// inherited from IFileReadBinary
	virtual int open( const char *pFileName );
	virtual int read( void *pOutput, int size, int file );
	virtual void seek( int file, int pos );
	virtual unsigned int tell( int file );
	virtual unsigned int size( int file );
	virtual void close( int file );

private:
	CFSIOFileTable m_Files;
};

class CFSIOWriteBinary : public IFileWriteBinary
{
public:
	virtual int create( const char *pFileName );
	virtual int write( void *pData, int size, int file );
	virtual void close( int file );
	virtual void seek( int file, int pos );
	virtual unsigned int tell( int file );

private:
	CFSIOFileTable m_Files;
};


//-----------------------------------------------------------------------------
// Singletons
//-----------------------------------------------------------------------------
static CFSIOReadBinary s_FSIoIn;
static CFSIOWriteBinary s_FSIoOut;

IFileReadBinary *g_pFSIOReadBinary = &s_FSIoIn;
IFileWriteBinary *g_pFSIOWriteBinary = &s_FSIoOut;


//-----------------------------------------------------------------------------
// RIFF reader that use the file system
//-----------------------------------------------------------------------------
int CFSIOReadBinary::open( const char *pFileName )
{
	return m_Files.Add( g_pFullFileSystem->Open( pFileName, "rb" ) );
}

int CFSIOReadBinary::read( void *pOutput, int size, int file )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return 0;

	return g_pFullFileSystem->Read( pOutput, size, hFile );
}

void CFSIOReadBinary::seek( int file, int pos )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return;

	g_pFullFileSystem->Seek( hFile, pos, FILESYSTEM_SEEK_HEAD );
}

unsigned int CFSIOReadBinary::tell( int file )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return 0;

	return g_pFullFileSystem->Tell( hFile );
}

unsigned int CFSIOReadBinary::size( int file )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return 0;

	return g_pFullFileSystem->Size( hFile );
}

void CFSIOReadBinary::close( int file )
{
	FileHandle_t hFile = m_Files.Remove( file );
	if ( !hFile )
		return;

	g_pFullFileSystem->Close( hFile );
}


//-----------------------------------------------------------------------------
// RIFF writer that use the file system
//-----------------------------------------------------------------------------
int CFSIOWriteBinary::create( const char *pFileName )
{
	g_pFullFileSystem->SetFileWritable( pFileName, true );
	return m_Files.Add( g_pFullFileSystem->Open( pFileName, "wb" ) );
}

int CFSIOWriteBinary::write( void *pData, int size, int file )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return 0;

	return g_pFullFileSystem->Write( pData, size, hFile );
}

void CFSIOWriteBinary::close( int file )
{
	FileHandle_t hFile = m_Files.Remove( file );
	if ( !hFile )
		return;

	g_pFullFileSystem->Close( hFile );
}

void CFSIOWriteBinary::seek( int file, int pos )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return;

	g_pFullFileSystem->Seek( hFile, pos, FILESYSTEM_SEEK_HEAD );
}

unsigned int CFSIOWriteBinary::tell( int file )
{
	FileHandle_t hFile = m_Files.Get( file );
	if ( !hFile )
		return 0;

	return g_pFullFileSystem->Tell( hFile );
}


#ifndef POSIX
//-----------------------------------------------------------------------------
// Returns the duration of a wav file
//-----------------------------------------------------------------------------
float GetWavSoundDuration( const char *pWavFile )
{
	InFileRIFF riff( pWavFile, *g_pFSIOReadBinary );

	// UNDONE: Don't use printf to handle errors
	if ( riff.RIFFName() != RIFF_WAVE )
		return 0.0f;

	int nDataSize = 0;

	// set up the iterator for the whole file (root RIFF is a chunk)
	IterateRIFF walk( riff, riff.RIFFSize() );

	// This chunk must be first as it contains the wave's format
	// break out when we've parsed it
	char pFormatBuffer[ 1024 ];
	int nFormatSize;
	bool bFound = false;
	for ( ; walk.ChunkAvailable( ); walk.ChunkNext() )
	{
		switch ( walk.ChunkName() )
		{
		case WAVE_FMT:
			bFound = true;
			if ( walk.ChunkSize() > sizeof(pFormatBuffer) )
			{
				Warning( "oops, format tag too big!!!" );
				return 0.0f;
			}

			nFormatSize = walk.ChunkSize();
			walk.ChunkRead( pFormatBuffer );
			break;

		case WAVE_DATA:
			nDataSize += walk.ChunkSize();
			break;
		}
	}

	if ( !bFound )
		return 0.0f;

	const WAVEFORMATEX *pHeader = (const WAVEFORMATEX *)pFormatBuffer;

	int format = pHeader->wFormatTag;

	int nBits = pHeader->wBitsPerSample;
	int nRate = pHeader->nSamplesPerSec;
	int nChannels = pHeader->nChannels;
	int nSampleSize = ( nBits * nChannels ) / 8;

	// this can never be zero -- other functions divide by this. 
	// This should never happen, but avoid crashing
	if ( nSampleSize <= 0 )
	{
		nSampleSize = 1;
	}

	int nSampleCount = 0;
	float flTrueSampleSize = nSampleSize;

	if ( format == WAVE_FORMAT_ADPCM )
	{
		nSampleSize = 1;

		ADPCMWAVEFORMAT *pFormat = (ADPCMWAVEFORMAT *)pFormatBuffer;
		int blockSize = ((pFormat->wSamplesPerBlock - 2) * pFormat->wfx.nChannels ) / 2;
		blockSize += 7 * pFormat->wfx.nChannels;

		int blockCount = nSampleCount / blockSize;
		int blockRem = nSampleCount % blockSize;

		// total samples in complete blocks
		nSampleCount = blockCount * pFormat->wSamplesPerBlock;

		// add remaining in a short block
		if ( blockRem )
		{
			nSampleCount += pFormat->wSamplesPerBlock - (((blockSize - blockRem) * 2) / nChannels);
		}

		flTrueSampleSize = 0.5f;

	}
	else
	{
		nSampleCount = nDataSize / nSampleSize;
	}

	float flDuration = (float)nSampleCount / (float)nRate;
	return flDuration;
}
#endif
