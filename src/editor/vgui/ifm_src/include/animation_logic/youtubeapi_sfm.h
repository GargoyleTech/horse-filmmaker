// SFM's YouTube API (stock 0x2f1500..0x2f5400): the libcurl ancestor of
// hl2_src/game/client/youtubeapi.cpp. Job classes have RTTI names (hard vftables);
// CYouTubeSystem lives in an anonymous namespace in stock (.?AVCYouTubeSystem@?A0x68bb75f2@@),
// which cannot be reproduced, so it is declared here at global scope inside a soft region.
#ifndef ANIMLOGIC_YOUTUBEAPI_SFM_H
#define ANIMLOGIC_YOUTUBEAPI_SFM_H
#pragma once

#include "tier0/platform.h"
#include "tier0/threadtools.h"
#include "tier1/utlstring.h"
#include "tier1/utlmap.h"
#include "tier1/utlvector.h"
#include "tier1/convar.h"
#include "vstdlib/jobthread.h"

enum eYouTubeLoginStatus
{
	kYouTubeLogin_NotLoggedIn,
	kYouTubeLogin_LoggedIn,
	kYouTubeLogin_Pending,
	kYouTubeLogin_CouldNotConnect,
	kYouTubeLogin_Forbidden,
	kYouTubeLogin_GenericFailure,
	kYouTubeLogin_Cancelled,
};

enum eYouTubeAccessControl
{
	kYouTubeAccessControl_Public,
	kYouTubeAccessControl_Private,
	kYouTubeAccessControl_Unlisted,
};

DECLARE_POINTER_HANDLE( YouTubeUploadHandle_t );
DECLARE_POINTER_HANDLE( YouTubeInfoHandle_t );

class CYouTubeResponseHandler
{
public:
	virtual void HandleResponse( long responseCode, const char *pResponse ) = 0;
};

// DECOMP: soft
typedef void CURL;
struct curl_slist;
extern "C" int curl_easy_setopt( CURL *curl, int option, ... );
extern "C" CURL *curl_easy_init( void );
extern "C" int curl_easy_perform( CURL *curl );
extern "C" void curl_easy_cleanup( CURL *curl );
extern "C" int curl_easy_getinfo( CURL *curl, int info, ... );
extern "C" void curl_global_cleanup( void );
enum CURLcode { CURLE_OK = 0 };
extern "C" CURLcode curl_global_init( long flags );
extern "C" struct curl_slist *curl_slist_append( struct curl_slist *, const char * );
extern "C" void curl_slist_free_all( struct curl_slist * );
extern "C" char *curl_easy_escape( CURL *handle, const char *string, int length );
extern "C" void curl_free( void *p );
struct curl_httppost;
extern "C" int curl_formadd( struct curl_httppost **httppost, struct curl_httppost **last_post, ... );
extern "C" void curl_formfree( struct curl_httppost *form );

// SFM's ThreadPoolStartParams_t: two flag bits (portal2 has three)
struct SoftThreadPoolStartParams_t
{
	SoftThreadPoolStartParams_t( bool bIOThreads = false, unsigned nThreads = (unsigned)-1, int *pAffinities = NULL, ThreeState_t fDistribute = TRS_NONE, unsigned nStackSize = (unsigned)-1, int iThreadPriority = SHRT_MIN )
		: bIOThreads( bIOThreads ), nThreads( nThreads ), fDistribute( fDistribute ), nStackSize( nStackSize ), iThreadPriority( iThreadPriority )
	{
		bUseAffinityTable = ( pAffinities != NULL ) && ( fDistribute == TRS_TRUE ) && ( nThreads != (unsigned)-1 );
		if ( bUseAffinityTable )
		{
			nThreads = MIN( TP_MAX_POOL_THREADS, nThreads );
			for ( unsigned int i = 0; i < nThreads; i++ )
			{
				iAffinityTable[i] = pAffinities[i];
			}
		}
	}

	int				nThreads;
	ThreeState_t	fDistribute;
	int				nStackSize;
	int				iThreadPriority;
	int				iAffinityTable[TP_MAX_POOL_THREADS];

	bool			bIOThreads : 1;
	bool			bUseAffinityTable : 1;
};

// SFM's vstdlib IThreadPool has two more slots before AddJob than the portal2 header.
class SoftThreadPool_SFM
{
public:
	virtual void Slot0_00000000() = 0;
	virtual void Slot1_00000001() = 0;
	virtual void Slot2_00000002() = 0;
	virtual void Slot3_00000003() = 0;
	virtual bool Start( const SoftThreadPoolStartParams_t &startParams ) = 0;	// slot 4
	virtual bool Stop( int timeout ) = 0;									// slot 5
	virtual void Slot6_00000006() = 0;
	virtual void Slot7_00000007() = 0;
	virtual void Slot8_00000008() = 0;
	virtual void Slot9_00000009() = 0;
	virtual void Slot10_0000000a() = 0;
	virtual void Slot11_0000000b() = 0;
	virtual void Slot12_0000000c() = 0;
	virtual void Slot13_0000000d() = 0;
	virtual void Slot14_0000000e() = 0;
	virtual void Slot15_0000000f() = 0;
	virtual void AddJob( CJob * ) = 0;										// slot 16
};
inline SoftThreadPool_SFM *SFMPool( IThreadPool *p ) { return reinterpret_cast< SoftThreadPool_SFM * >( p ); }

class CYouTubeSystem
{
public:
	CYouTubeSystem();
	~CYouTubeSystem();

	virtual bool Init();					// slot 0, stock 0x2f3860
	virtual void PostInit();				// slot 1, stock 0x2f17e0 (waits for the curl init job)
	virtual void Shutdown();				// slot 2, stock 0x2f16d0
	virtual bool IsPerFrame() { return true; }	// slot 3 (ICF)
	virtual void Update( float frametime );	// slot 4, stock 0x2f1f30

	void Login( const char *pUserName, const char *pPassword, const char *pSource );
	void LoginCancel();
	YouTubeUploadHandle_t Upload( const char* pFilePath, const char *pMimeType, const char *pTitle, const char *pDescription, const char *pCategory, const char *pKeywords, eYouTubeAccessControl access, bool bUnk );

	bool IsUploadFinished( YouTubeUploadHandle_t handle );
	bool GetUploadProgress( YouTubeUploadHandle_t handle, double &ultotal, double &ulnow );
	bool GetUploadResults( YouTubeUploadHandle_t handle, bool &bSuccess, CUtlString &strURLToVideo, CUtlString &strURLToVideoStats, CUtlString &strUnk );
	void ClearUploadResults( YouTubeUploadHandle_t handle );
	void CancelUpload( YouTubeUploadHandle_t handle );

	void SetUploadFinished( YouTubeUploadHandle_t handle, bool bSuccess, const char *pURLToVideo, const char *pURLToVideoStats, const char *pUnk );
	void SetUserProfile( const char *pUserProfile );

	const char *GetDeveloperKey() const;
	const char *GetDeveloperTag() const;

	const char *GetLoginName() const { return m_strYouTubeUserName.Get(); }
	void SetDeveloperSettings( const char *pDeveloperKey, const char *pDeveloperTag );
	eYouTubeLoginStatus GetLoginStatus() const { return m_eLoginStatus; }
	void SetLoginStatus( eYouTubeLoginStatus status );

	const char* GetAuthToken() const;
	void SetAuthToken( const char *pAuthToken );

	struct uploadstatus_t
	{
		bool bFinished;
		bool bSuccess;
		CUtlString strURLToVideo;
		CUtlString strURLToVideoStats;
		CUtlString strUnk;
	};

	uploadstatus_t *GetStatus( YouTubeUploadHandle_t handle );

	eYouTubeLoginStatus m_eLoginStatus;		// +0x04
	CUtlString m_strYouTubeUserName;		// +0x08
	CUtlString m_strDeveloperKey;			// +0x18
	CUtlString m_strDeveloperTag;			// +0x28
	CUtlString m_strAuthToken;				// +0x38
	CUtlString m_strUserProfile;			// +0x48
	mutable CThreadMutex m_Mutex;			// +0x58
	IThreadPool* m_pThreadPool;				// +0x78
	CJob *m_pCurlInitJob;					// +0x7c
	CUtlMap< YouTubeUploadHandle_t, uploadstatus_t > m_mapUploads;	// +0x80
	CUtlVector< class CYouTubeRetrieveInfoJob * > m_vecRetrieveInfoJobs;	// +0x9c
};

extern CYouTubeSystem gYouTube;

// DECOMP: endsoft

#endif // ANIMLOGIC_YOUTUBEAPI_SFM_H
