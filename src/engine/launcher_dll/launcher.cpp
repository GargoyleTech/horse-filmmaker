void SfmStage(const char *, const char *);
//===== Copyright (c) Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// Defines the entry point for the application.
//
//==================================================================//

#if defined( _WIN32 )
#include <windows.h>
#include "shlwapi.h" // registry stuff
#include <direct.h>
#elif defined ( OSX ) 
#include <Carbon/Carbon.h>
#elif defined ( LINUX )
#define O_EXLOCK 0
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#else
#error
#endif
#include "appframework/ilaunchermgr.h"
#include <stdio.h>
#include "tier0/icommandline.h"
#include "engine_launcher_api.h"
#include "networksystem/inetworksystem.h"
static_assert(sizeof(StartupInfo_t)==48, "native startup record");
#include "ifilesystem.h"
#include "tier1/interface.h"
#include "tier0/dbg.h"
#include "iregistry.h"
#include "appframework/iappsystem.h"
#include "appframework/appframework.h"
#include <vgui/vgui.h>
#include <vgui/isurface.h>
#include "tier0/platform.h"
#include "tier0/memalloc.h"
#include "datacache/iresourceaccesscontrol.h"
#include "filesystem.h"
#include "tier1/utlrbtree.h"
#include "materialsystem/imaterialsystem.h"
#include "istudiorender.h"
#include "vgui/ivgui.h"
#include "ihammer.h"
#include "datacache/idatacache.h"
#include "datacache/imdlcache.h"
#include "vphysics_interface.h"
#include "filesystem_init.h"
#include "vstdlib/iprocessutils.h"
#include "avi/iavi.h"
#include "avi/ibik.h"
#include "avi/iquicktime.h"
#include "tier1/tier1.h"
#include "tier2/tier2.h"
#include "tier3/tier3.h"
#include "inputsystem/iinputsystem.h"
#include "filesystem/iqueuedloader.h"
#include "reslistgenerator.h"
#include "tier1/fmtstr.h"
#include "steam/steam_api.h"
#include "vscript/ivscript.h"
#include "tier0/miniprofiler.h"
#include "vstdlib/jobthread.h"


#ifdef POSIX
#define RELAUNCH_FILE "/tmp/hl2_relaunch"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define DEFAULT_HL2_GAMEDIR	"hl2"

// A logging channel used during engine initialization
DEFINE_LOGGING_CHANNEL_NO_TAGS( LOG_EngineInitialization, "EngineInitialization" );

#ifdef OSX
extern void* CreateCCocoaMgr();
#endif

#ifdef USE_SDL
extern void* CreateSDLMgr();
#endif

#define SIXENSE
#ifdef SIXENSE
extern bool DoesFileExistIn( const char *pDirectoryName, const char *pFilename );
#endif

//-----------------------------------------------------------------------------
// Modules...
//-----------------------------------------------------------------------------
static IEngineAPI *g_pEngineAPI;
static IHammer *g_pHammer;

bool g_bTextMode = false;

static char g_szBasedir[MAX_PATH];
static char g_szGamedir[MAX_PATH];

// copied from sys.h
struct FileAssociationInfo
{
	char const  *extension;
	char const  *command_to_issue;
};

static FileAssociationInfo g_FileAssociations[] =
{
	{ ".dem", "playdemo" },
	{ ".sav", "load" },
	{ ".bsp", "map" },
};

#ifdef _WIN32
#pragma warning(disable:4073)
#pragma init_seg(lib)
#endif

class CLeakDump
{
public:
	CLeakDump()
	 :	m_bCheckLeaks( false )
	{
	}

	~CLeakDump()
	{
		if ( m_bCheckLeaks )
		{
			g_pMemAlloc->DumpStats();
		}
	}

	bool m_bCheckLeaks;
} g_LeakDump;

class CLauncherLoggingListener : public ILoggingListener
{
public:
	virtual void Log( const LoggingContext_t *pContext, const tchar *pMessage )
	{
#if !defined( _CERT )
#ifdef WIN32
		if (pContext->m_Severity >= LS_WARNING) SfmStage("warning", pMessage);
        if ( pContext->m_Severity == LS_WARNING && pContext->m_ChannelID == LOG_EngineInitialization )
		{
			::MessageBox( NULL, pMessage, "Warning!", MB_OK | MB_SYSTEMMODAL | MB_ICONERROR );
		}
		else if ( pContext->m_Severity == LS_ASSERT && !ShouldUseNewAssertDialog() )
		{
			::MessageBox( NULL, pMessage, "Assert!", MB_OK | MB_SYSTEMMODAL | MB_ICONERROR );
		}
		else if ( pContext->m_Severity == LS_ERROR )
		{
			::MessageBox( NULL, pMessage, "Error!", MB_OK | MB_SYSTEMMODAL | MB_ICONERROR );
		}
#elif defined(OSX)
		CFOptionFlags responseFlags;
		CFStringRef message;
		message = CFStringCreateWithCString(NULL, pMessage, CFStringGetSystemEncoding() ) ;
		
		if ( pContext->m_Severity == LS_WARNING && pContext->m_ChannelID == LOG_EngineInitialization )
		{
			CFUserNotificationDisplayAlert(0, kCFUserNotificationCautionAlertLevel, 0, 0, 0, CFSTR( "Warning" ), message, NULL, NULL, NULL, &responseFlags);
		}
		else if ( pContext->m_Severity == LS_ASSERT && !ShouldUseNewAssertDialog() )
		{
			CFUserNotificationDisplayAlert(0, kCFUserNotificationNoteAlertLevel, 0, 0, 0, CFSTR( "Assert" ), message, NULL, NULL, NULL, &responseFlags);
		}
		else if ( pContext->m_Severity == LS_ERROR )
		{
			CFUserNotificationDisplayAlert(0,  kCFUserNotificationStopAlertLevel, 0, 0, 0, CFSTR( "Error" ), message, NULL, NULL, NULL, &responseFlags);
		}	
		CFRelease(message);
#else
//$ TODO mikesart: use xmessage?
		fprintf( stderr, "%s\n", pMessage );
#endif
#endif // CERT
	}
};

//-----------------------------------------------------------------------------
// Purpose: Return the game directory
// Output : char
//-----------------------------------------------------------------------------
char *GetGameDirectory( void )
{
	return g_szGamedir;
}

void SetGameDirectory( const char *game )
{
	Q_strncpy( g_szGamedir, game, sizeof(g_szGamedir) );
}

//-----------------------------------------------------------------------------
// Gets the executable name
//-----------------------------------------------------------------------------
bool GetExecutableName( char *out, int outSize )
{
#ifdef WIN32
	if ( !::GetModuleFileName( ( HINSTANCE )GetModuleHandle( NULL ), out, outSize ) )
	{
		return false;
	}
	return true;
#else
	return false;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Return the executable name
// Output : char
//-----------------------------------------------------------------------------
const char * GetExecutableFilename()
{
	char exepath[MAX_PATH];
	static char filename[MAX_PATH];

#ifdef WIN32
	filename[0] = 0;
	if ( GetExecutableName( exepath, sizeof( exepath ) ) )
	{
		_splitpath
		( 
			exepath, // Input
			NULL,  // drive
			NULL,  // dir
			filename, // filename
			NULL // extension
		);
	}

	Q_strlower( filename );
#else
	filename[0] = 0;
#endif
	return filename;
}

//-----------------------------------------------------------------------------
// Purpose: Return the base directory
// Output : char
//-----------------------------------------------------------------------------
char *GetBaseDirectory( void )
{
	return g_szBasedir;
}

//-----------------------------------------------------------------------------
// Purpose: Determine the directory where this .exe is running from
//-----------------------------------------------------------------------------
void UTIL_ComputeBaseDir()
{
	g_szBasedir[0] = 0;

	if ( IsX360() )
	{
		char const *pBaseDir = CommandLine()->ParmValue( "-basedir" );
		if ( pBaseDir )
		{
			strcpy( g_szBasedir, pBaseDir );
		}
	}

	if ( !g_szBasedir[0] && GetExecutableName( g_szBasedir, sizeof( g_szBasedir ) ) )
	{
		char *pBuffer = strrchr( g_szBasedir, '\\' );
		if ( *pBuffer )
		{
			*(pBuffer+1) = '\0';
		}

		int j = strlen( g_szBasedir );
		if (j > 0)
		{
			if ( ( g_szBasedir[j-1] == '\\' ) || 
				 ( g_szBasedir[j-1] == '/' ) )
			{
				g_szBasedir[j-1] = 0;
			}
		}
	}

	if ( IsPC() )
	{
		char const *pOverrideDir = CommandLine()->CheckParm( "-basedir" );
		if ( pOverrideDir )
		{
			strcpy( g_szBasedir, pOverrideDir );
		}
	}

#ifdef WIN32
	Q_strlower( g_szBasedir );
#endif
	Q_FixSlashes( g_szBasedir );

}

#ifdef WIN32
BOOL WINAPI MyHandlerRoutine( DWORD dwCtrlType )
{
	TerminateProcess( GetCurrentProcess(), 2 );
	return TRUE;
}
#endif

void InitTextMode()
{
#ifdef WIN32
	AllocConsole();

	SetConsoleCtrlHandler( MyHandlerRoutine, TRUE );

	freopen( "CONIN$", "rb", stdin );		// reopen stdin handle as console window input
	freopen( "CONOUT$", "wb", stdout );		// reopen stout handle as console window output
	freopen( "CONOUT$", "wb", stderr );		// reopen stderr handle as console window output
#endif
}

void SortResList( char const *pchFileName, char const *pchSearchPath );

#define ALL_RESLIST_FILE	"all.lst"
#define ENGINE_RESLIST_FILE  "engine.lst"


// create file to dump out to
class CLogAllFiles
{
public:
	CLogAllFiles();
	void Init();
	void Shutdown();
	void LogFile( const char *fullPathFileName, const char *options );

private:
	static void LogAllFilesFunc( const char *fullPathFileName, const char *options );
	void LogToAllReslist( char const *line );

	bool		m_bActive;
	char		m_szCurrentDir[_MAX_PATH];

	// persistent across restarts
	CUtlRBTree< CUtlString, int > m_Logged;
	CUtlString	m_sResListDir;
	CUtlString	m_sFullGamePath;
};

static CLogAllFiles g_LogFiles;

static bool AllLogLessFunc( CUtlString const &pLHS, CUtlString const &pRHS )
{
	return CaselessStringLessThan( pLHS.Get(), pRHS.Get() );
}

CLogAllFiles::CLogAllFiles() :
	m_bActive( false ),
	m_Logged( 0, 0, AllLogLessFunc )
{
	MEM_ALLOC_CREDIT();
	m_sResListDir = "reslists";
}

void CLogAllFiles::Init()
{
	if ( IsX360() )
	{
		return;
	}

	// Can't do this in edit mode
	if ( CommandLine()->CheckParm( "-edit" ) )
	{
		return;
	}

	if ( !CommandLine()->CheckParm( "-makereslists" ) )
	{
		return;
	}

	m_bActive = true;

	char const *pszDir = NULL;
	if ( CommandLine()->CheckParm( "-reslistdir", &pszDir ) && pszDir )
	{
		char szDir[ MAX_PATH ];
		Q_strncpy( szDir, pszDir, sizeof( szDir ) );
		Q_StripTrailingSlash( szDir );
#ifdef WIN32
		Q_strlower( szDir );
#endif
		Q_FixSlashes( szDir );
		if ( Q_strlen( szDir ) > 0 )
		{
			m_sResListDir = szDir;
		}
	}

	// game directory has not been established yet, must derive ourselves
	char path[MAX_PATH];
	Q_snprintf( path, sizeof(path), "%s/%s", GetBaseDirectory(), CommandLine()->ParmValue( "-game", "hl2" ) );
	Q_FixSlashes( path );
#ifdef WIN32
	Q_strlower( path );
#endif
	m_sFullGamePath = path;

	// create file to dump out to
	char szDir[ MAX_PATH ];
	V_snprintf( szDir, sizeof( szDir ), "%s\\%s", m_sFullGamePath.String(), m_sResListDir.String() );
	g_pFullFileSystem->CreateDirHierarchy( szDir, "GAME" );

	g_pFullFileSystem->AddLoggingFunc( &LogAllFilesFunc );

	if ( !CommandLine()->FindParm( "-startmap" ) && !CommandLine()->FindParm( "-startstage" ) )
	{
		m_Logged.RemoveAll();
		g_pFullFileSystem->RemoveFile( CFmtStr( "%s\\%s\\%s", m_sFullGamePath.String(), m_sResListDir.String(), ALL_RESLIST_FILE ), "GAME" );
	}

#ifdef WIN32
	::GetCurrentDirectory( sizeof(m_szCurrentDir), m_szCurrentDir );
	Q_strncat( m_szCurrentDir, "\\", sizeof(m_szCurrentDir), 1 );
	_strlwr( m_szCurrentDir );
#else
	getcwd( m_szCurrentDir, sizeof(m_szCurrentDir) );
	Q_strncat( m_szCurrentDir, "/", sizeof(m_szCurrentDir), 1 );
#endif
}

void CLogAllFiles::Shutdown()
{
	if ( !m_bActive )
		return;

	m_bActive = false;

	if ( CommandLine()->CheckParm( "-makereslists" ) )
	{
		g_pFullFileSystem->RemoveLoggingFunc( &LogAllFilesFunc );
	}

	// Now load and sort all.lst
	SortResList( CFmtStr( "%s\\%s\\%s", m_sFullGamePath.String(), m_sResListDir.String(), ALL_RESLIST_FILE ), "GAME" );
	// Now load and sort engine.lst
	SortResList( CFmtStr( "%s\\%s\\%s", m_sFullGamePath.String(), m_sResListDir.String(), ENGINE_RESLIST_FILE ), "GAME" );

	m_Logged.Purge();
}

void CLogAllFiles::LogToAllReslist( char const *line )
{
	// Open for append, write data, close.
	FileHandle_t fh = g_pFullFileSystem->Open( CFmtStr( "%s\\%s\\%s", m_sFullGamePath.String(), m_sResListDir.String(), ALL_RESLIST_FILE ), "at", "GAME" );
	if ( fh != FILESYSTEM_INVALID_HANDLE )
	{
		g_pFullFileSystem->Write("\"", 1, fh);
		g_pFullFileSystem->Write( line, Q_strlen(line), fh );
		g_pFullFileSystem->Write("\"\n", 2, fh);
		g_pFullFileSystem->Close( fh );
	}
}

void CLogAllFiles::LogFile(const char *fullPathFileName, const char *options)
{
	if ( !m_bActive )
	{
		Assert( 0 );
		return;
	}

	// write out to log file
	Assert( fullPathFileName[1] == ':' );

	int idx = m_Logged.Find( fullPathFileName );
	if ( idx != m_Logged.InvalidIndex() )
	{
		return;
	}

	m_Logged.Insert( fullPathFileName );

	// make it relative to our root directory
	const char *relative = Q_stristr( fullPathFileName, GetBaseDirectory() );
	if ( relative )
	{
		relative += ( Q_strlen( GetBaseDirectory() ) + 1 );

		char rel[ MAX_PATH ];
		Q_strncpy( rel, relative, sizeof( rel ) );
#ifdef WIN32
		Q_strlower( rel );
#endif
		Q_FixSlashes( rel );
		
		LogToAllReslist( rel );
	}
}

//-----------------------------------------------------------------------------
// Purpose: callback function from filesystem
//-----------------------------------------------------------------------------
void CLogAllFiles::LogAllFilesFunc(const char *fullPathFileName, const char *options)
{
	g_LogFiles.LogFile( fullPathFileName, options );
}

//-----------------------------------------------------------------------------
// Purpose: Figure out if Steam is running, then load the GameOverlayRenderer.dll
//-----------------------------------------------------------------------------
void TryToLoadSteamOverlayDLL()
{
#if defined( WIN32 )
	// First, check if the module is already loaded, perhaps because we were run from Steam directly
	HMODULE hMod = GetModuleHandle( "GameOverlayRenderer64.dll" );
	if ( hMod )
	{
		return;
	}

#if !defined( NO_STEAM )
	const char *pchSteamInstallPath = SteamAPI_GetSteamInstallPath();
	if ( pchSteamInstallPath )
	{
		char rgchSteamPath[MAX_PATH];
		V_ComposeFileName( pchSteamInstallPath, "GameOverlayRenderer64.dll", rgchSteamPath, Q_ARRAYSIZE(rgchSteamPath) );
		// This could fail, but we can't fix it if it does so just ignore failures
		LoadLibrary( rgchSteamPath );
	}
#endif

#endif
}


//-----------------------------------------------------------------------------
// Inner loop: initialize, shutdown main systems, load steam to 
//-----------------------------------------------------------------------------
class CSourceAppSystemGroup : public CSteamAppSystemGroup
{
public:
	// Methods of IApplication
	virtual bool Create();
	virtual bool PreInit();
	virtual int Main();
	virtual void PostShutdown();
	virtual void Destroy();

private:
	const char *DetermineDefaultMod();
	const char *DetermineDefaultGame();

	bool m_bEditMode;
};


//-----------------------------------------------------------------------------
// The dirty disk error report function
//-----------------------------------------------------------------------------
void ReportDirtyDiskNoMaterialSystem()
{
}



//-----------------------------------------------------------------------------
// Instantiate all main libraries
//-----------------------------------------------------------------------------
bool CSourceAppSystemGroup::Create()
{
	COM_TimestampedLog( "CSourceAppSystemGroup::Create()" );

	double start, elapsed;
	start = Plat_FloatTime();

	SfmStage("find filesystem",nullptr);
	IFileSystem *pFileSystem = (IFileSystem*)FindSystem( FILESYSTEM_INTERFACE_VERSION );
	SfmStage("install dirty disk callback",nullptr);
	pFileSystem->InstallDirtyDiskReportFunc( ReportDirtyDiskNoMaterialSystem );

#ifdef WIN32
	CoInitialize( NULL );
#endif

	// Are we running in edit mode?
	m_bEditMode = CommandLine()->CheckParm( "-edit" ) ? true : false;

	AppSystemInfo_t appSystems[] =
	{
#define LAUNCHER_APPSYSTEM( name ) name DLL_EXT_STRING
		{ "engine.dll", "VCvarQuery001" },
		{ "networksystem.dll", "NetworkSystemVersion001" },
		{ "inputsystem.dll", "InputSystemVersion001" },
		{ "materialsystem.dll", "VMaterialSystem080" },
		{ "datacache.dll", "VDataCache003" },
		{ "datacache.dll", "MDLCache004" },
		{ "datacache.dll", "VStudioDataCache005" },
		{ "studiorender.dll", "VStudioRender026" },
		{ "soundemittersystem.dll", "VSoundEmitter003" },
		{ "vphysics.dll", "VPhysics031" },
		{ "vscript.dll", "VScriptManager009" },
		{ "valve_avi.dll", "VAvi001" },
		{ "valve_avi.dll", "VBik001" },
		{ "video_services.dll", "IVideoServices002" },
		{ "vguimatsurface.dll", "VGUI_Surface031" },
		{ "vgui2.dll", "VGUI_ivgui008" },
		{ "engine.dll", "VENGINE_LAUNCHER_API_VERSION004" },
		{ "", "" }
	};

#ifdef OSX
	AddSystem( (IAppSystem *)CreateCCocoaMgr(), COCOAMGR_INTERFACE_VERSION );
#endif

#ifdef USE_SDL
	AddSystem( (IAppSystem *)CreateSDLMgr(),	SDLMGR_INTERFACE_VERSION );
#endif

	for (AppSystemInfo_t *item=appSystems; *item->m_pModuleName; ++item)
    {
        AppModule_t mod=LoadModule(item->m_pModuleName);
        if (!AddSystem(mod, item->m_pInterfaceName))
        {
            if (V_strcmp(item->m_pInterfaceName,BIK_INTERFACE_VERSION)) return false;
            SfmStage("optional interface unavailable",BIK_INTERFACE_VERSION);
        }
    }

	if ( CommandLine()->FindParm( "-tools" ) )
	{
		AppModule_t vstdlibModule = LoadModule( LAUNCHER_APPSYSTEM( "vstdlib" ) );
		IProcessUtils *processUtils = ( IProcessUtils* )AddSystem( vstdlibModule, PROCESS_UTILS_INTERFACE_VERSION );
		if ( !processUtils )
			return false;
	}

    if ( IsPC() && IsPlatformOSX() )
	{
		AppModule_t vstdlibModule = LoadModule( LAUNCHER_APPSYSTEM( "libvstdlib" ) );
		IProcessUtils *processUtils = ( IProcessUtils* )AddSystem( vstdlibModule, PROCESS_UTILS_INTERFACE_VERSION );
		if ( !processUtils )
			return false;
	}

#ifdef LINUX
	{
		AppModule_t vstdlibModule = LoadModule( LAUNCHER_APPSYSTEM( "libvstdlib" ) );
		IProcessUtils *processUtils = ( IProcessUtils* )AddSystem( vstdlibModule, PROCESS_UTILS_INTERFACE_VERSION );
		if ( !processUtils )
			return false;
	}
#endif

	if ( CommandLine()->FindParm( "-dev" ) )
	{
		// Used to guarantee precache consistency
		AppModule_t datacacheModule = LoadModule( LAUNCHER_APPSYSTEM( "datacache" ) );
		IResourceAccessControl *pResourceAccess = (IResourceAccessControl*)AddSystem( datacacheModule, RESOURCE_ACCESS_CONTROL_INTERFACE_VERSION );
		if ( !pResourceAccess )
			return false;
	}

	// Connect to iterfaces loaded in AddSystems that we need locally
	IMaterialSystem *pMaterialSystem = (IMaterialSystem*)FindSystem( MATERIAL_SYSTEM_INTERFACE_VERSION );
	if ( !pMaterialSystem )
		return false;

	g_pEngineAPI = (IEngineAPI*)FindSystem( VENGINE_LAUNCHER_API_VERSION );

	// Load the hammer DLL if we're in editor mode
	if ( m_bEditMode )
	{
		AppModule_t hammerModule = LoadModule( "hammer_dll.dll" );
		g_pHammer = (IHammer*)AddSystem( hammerModule, INTERFACEVERSION_HAMMER );
		if ( !g_pHammer )
		{
			return false;
		}
	}

	// Load up the appropriate shader DLL
	// This has to be done before connection.
	char const *pDLLName = "shaderapidx9" DLL_EXT_STRING;
	const char* pArg = NULL;
	if ( CommandLine()->FindParm( "-noshaderapi" ) )
	{
		pDLLName = "shaderapiempty" DLL_EXT_STRING;
	}
	if ( CommandLine()->CheckParm( "-shaderapi", &pArg ))
	{
		pDLLName = pArg;
	}
	SfmStage("shader API",pDLLName);
	pMaterialSystem->SetShaderAPI( pDLLName );
    auto *network = static_cast<INetworkSystem *>(FindSystem(NETWORKSYSTEM_INTERFACE_VERSION));
    if (!network || !g_pEngineAPI) return false;
    SfmStage("network SetDedicated",nullptr);
	network->SetDedicated(false);

	elapsed = Plat_FloatTime() - start;
	COM_TimestampedLog( "CSourceAppSystemGroup::Create() - Took %.4f secs to load libraries and get factories.", (float)elapsed );

	return true;
}

bool CSourceAppSystemGroup::PreInit()
{
	CreateInterfaceFn factory = GetFactory();
	ConnectTier1Libraries( &factory, 1 );
	ConVar_Register( );
	ConnectTier2Libraries( &factory, 1 );
	ConnectTier3Libraries( &factory, 1 );

	if ( !g_pFullFileSystem || !g_pMaterialSystem )
		return false;

	CFSSteamSetupInfo steamInfo;
	steamInfo.m_bToolsMode = false;
	steamInfo.m_bSetSteamDLLPath = false;
	steamInfo.m_bSteam = g_pFullFileSystem->IsSteam();
	steamInfo.m_bOnlyUseDirectoryName = true;
	steamInfo.m_pDirectoryName = DetermineDefaultMod();
	if ( !steamInfo.m_pDirectoryName )
	{
		steamInfo.m_pDirectoryName = DetermineDefaultGame();
		if ( !steamInfo.m_pDirectoryName )
		{
			Error( "FileSystem_LoadFileSystemModule: no -defaultgamedir or -game specified." );
		}
	}
	SfmStage("steam environment",steamInfo.m_pDirectoryName);
	if ( FileSystem_SetupSteamEnvironment( steamInfo ) != FS_OK )
		return false;

	CFSMountContentInfo fsInfo;
	fsInfo.m_pFileSystem = g_pFullFileSystem;
	fsInfo.m_bToolsMode = m_bEditMode;
	fsInfo.m_pDirectoryName = steamInfo.m_GameInfoPath;
	SfmStage("mount content",fsInfo.m_pDirectoryName);
	if ( FileSystem_MountContent( fsInfo ) != FS_OK )
		return false;

#if defined( SUPPORT_VPK )
	Msg( "start timing %f\n", Plat_FloatTime() );
	char const *pVPKName = CommandLine()->ParmValue( "-vpk" );
	if ( pVPKName )
	{
		fsInfo.m_pFileSystem->AddVPKFile( pVPKName );
	}
#endif

	if ( IsPC() || !IsX360() )
	{
		fsInfo.m_pFileSystem->AddSearchPath( "platform", "PLATFORM" );
	}
	else
	{
		// 360 needs absolute paths
		FileSystem_AddSearchPath_Platform( g_pFullFileSystem, steamInfo.m_GameInfoPath );
	}

	if ( IsPC() )
	{
		// This will get called multiple times due to being here, but only the first one will do anything
		reslistgenerator->Init( GetBaseDirectory(), CommandLine()->ParmValue( "-game", "hl2" ) );

		// This MUST get called each time, but will actually fix up the command line as needed
		reslistgenerator->TickAndFixupCommandLine();
	}

	// FIXME: Logfiles is mod-specific, needs to move into the engine.
	g_LogFiles.Init();

	// Required to run through the editor
	if ( m_bEditMode )
	{
		g_pMaterialSystem->EnableEditorMaterials();	
	}


	StartupInfo_t info = {};
	info.m_pInstance = GetAppInstance();
	info.m_pBaseDirectory = GetBaseDirectory();
	info.m_pInitialMod = DetermineDefaultMod();
	info.m_pInitialGame = DetermineDefaultGame();
	info.m_pParentAppSystemGroup = this;
	info.m_bTextMode = g_bTextMode;

	SfmStage("engine startup",info.m_pInitialMod);
	g_pEngineAPI->SetStartupInfo( info );
	return true;
}

int CSourceAppSystemGroup::Main()
{
	return g_pEngineAPI->Run();
}

void CSourceAppSystemGroup::PostShutdown()
{
	// FIXME: Logfiles is mod-specific, needs to move into the engine.
	g_LogFiles.Shutdown();

	reslistgenerator->Shutdown();

	DisconnectTier3Libraries();
	DisconnectTier2Libraries();
	ConVar_Unregister( );
	DisconnectTier1Libraries();
}

void CSourceAppSystemGroup::Destroy() 
{
	g_pEngineAPI = NULL;
	g_pMaterialSystem = NULL;
	g_pHammer = NULL;

#ifdef WIN32
	CoUninitialize();
#endif
}


//-----------------------------------------------------------------------------
// Determines the initial mod to use at load time.
// We eventually (hopefully) will be able to switch mods at runtime
// because the engine/hammer integration really wants this feature.
//-----------------------------------------------------------------------------
const char *CSourceAppSystemGroup::DetermineDefaultMod()
{
	if ( !m_bEditMode )
	{   		 
		return CommandLine()->ParmValue( "-game", DEFAULT_HL2_GAMEDIR );
	}
	return g_pHammer->GetDefaultMod();
}

const char *CSourceAppSystemGroup::DetermineDefaultGame()
{
	if ( !m_bEditMode )
	{
		return CommandLine()->ParmValue( "-defaultgamedir", DEFAULT_HL2_GAMEDIR );
	}
	return g_pHammer->GetDefaultGame();
}

//-----------------------------------------------------------------------------
// MessageBox for OSX
//-----------------------------------------------------------------------------
#if defined(OSX)
#include "CoreFoundation/CoreFoundation.h"

int MessageBox( HWND hWnd, const char *message, const char *header, unsigned uType )
{
    //convert the strings from char* to CFStringRef
    CFStringRef header_ref      = CFStringCreateWithCString( NULL, header,     strlen(header)    );
    CFStringRef message_ref  = CFStringCreateWithCString( NULL, message,  strlen(message) );

    CFOptionFlags result;  //result code from the message box
  
    //launch the message box
    CFUserNotificationDisplayAlert( 0, // no timeout
                                    kCFUserNotificationNoteAlertLevel, //change it depending message_type flags ( MB_ICONASTERISK.... etc.)
									NULL, //icon url, use default, you can change it depending message_type flags
									NULL, //not used
									NULL, //localization of strings
									header_ref, //header text 
									message_ref, //message text
									NULL, //default "ok" text in button
									NULL,
									NULL, //other button title, null--> no other button
									&result //response flags
									);

    //Clean up the strings
    CFRelease( header_ref );
    CFRelease( message_ref );

    //Convert the result
    if( result == kCFUserNotificationDefaultResponse )
        return 0;
    else
        return 1;

}
#endif // OSX

//-----------------------------------------------------------------------------
// Allow only one windowed source app to run at a time
//-----------------------------------------------------------------------------
#ifdef WIN32
HANDLE g_hMutex = NULL;
#elif defined(OSX)
int g_lockfd = -1;
char g_lockFilename[MAX_PATH];
#endif
bool GrabSourceMutex()
{
#ifdef WIN32
	if ( IsPC() )
	{
		// don't allow more than one instance to run
		g_hMutex = ::CreateMutex(NULL, FALSE, TEXT("hl2_singleton_mutex"));

		unsigned int waitResult = ::WaitForSingleObject(g_hMutex, 0);

		// Here, we have the mutex
		if (waitResult == WAIT_OBJECT_0 || waitResult == WAIT_ABANDONED)
			return true;

		// couldn't get the mutex, we must be running another instance
		::CloseHandle(g_hMutex);

		// If there is a VPROJECT defined, we assume you are a developer and know the risks
		// of running multiple copies of the engine
		if ( getenv( "VPROJECT" ) && CommandLine()->FindParm( "-allowmultiple" ) )
		{
			return true;
		}

		return false;
	}
#elif defined(OSX)
	// Under OSX use flock in /tmp/source_engine_<game>.lock, create the file if it doesn't exist
	const char *pchGameParam = CommandLine()->ParmValue( "-game", DEFAULT_HL2_GAMEDIR );
	CRC32_t gameCRC;
	CRC32_Init(&gameCRC);
	CRC32_ProcessBuffer( &gameCRC, (void *)pchGameParam, Q_strlen( pchGameParam ) );
	CRC32_Final( &gameCRC );
	
	V_snprintf( g_lockFilename, sizeof(g_lockFilename), "/tmp/source_engine_%lu.lock", gameCRC );
	g_lockfd = open( g_lockFilename, O_CREAT | O_WRONLY | O_EXLOCK | O_NONBLOCK | O_TRUNC, 0777 );
	if (g_lockfd >= 0)
	{
		// make sure we give full perms to the file, we only one instance per machine
		fchmod( g_lockfd, 0777 );

		// we leave the file open, under unix rules when we die we'll automatically close and remove the locks
		return true;
	}   		 

	// We were unable to open the file, it should be because we are unable to retain a lock
	if ( errno != EWOULDBLOCK)
	{
		fprintf( stderr, "unexpected error %d trying to exclusively lock %s\n", errno, g_lockFilename );
	}

	return false;
#endif
	return true;
}

void ReleaseSourceMutex()
{
#ifdef WIN32
	if ( IsPC() && g_hMutex )
	{
		::ReleaseMutex( g_hMutex );
		::CloseHandle( g_hMutex );
		g_hMutex = NULL;
	}
#elif defined(OSX)
	if ( g_lockfd != -1 )
	{
		close( g_lockfd );
		g_lockfd = -1;
		unlink( g_lockFilename ); 
	}
#endif
}

// Remove all but the last -game parameter.
// This is for mods based off something other than Half-Life 2 (like HL2MP mods).
// The Steam UI does 'steam -applaunch 320 -game c:\steam\steamapps\sourcemods\modname', but applaunch inserts
// its own -game parameter, which would supercede the one we really want if we didn't intercede here.
void RemoveSpuriousGameParameters()
{
	// Find the last -game parameter.
	int nGameArgs = 0;
	char lastGameArg[MAX_PATH];
	for ( int i=0; i < CommandLine()->ParmCount()-1; i++ )
	{
		if ( Q_stricmp( CommandLine()->GetParm( i ), "-game" ) == 0 )
		{
			Q_snprintf( lastGameArg, sizeof( lastGameArg ), "\"%s\"", CommandLine()->GetParm( i+1 ) );
			++nGameArgs;
			++i;
		}
	}

	// We only care if > 1 was specified.
	if ( nGameArgs > 1 )
	{
		CommandLine()->RemoveParm( "-game" );
		CommandLine()->AppendParm( "-game", lastGameArg );
	}
}

/*
============
va

does a varargs printf into a temp buffer, so I don't need to have
varargs versions of all text functions.
============
*/
static char *va( char *format, ... )
{
	va_list		argptr;
	static char	string[8][512];
	static int	curstring = 0;

	curstring = ( curstring + 1 ) % 8;

	va_start (argptr, format);
	Q_vsnprintf( string[curstring], sizeof( string[curstring] ), format, argptr );
	va_end (argptr);

	return string[curstring];  
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *param - 
// Output : static char const
//-----------------------------------------------------------------------------
static char const *Cmd_TranslateFileAssociation(char const *param )
{
	static char sz[ 512 ];
	char *retval = NULL;

	char temp[ 512 ];
	Q_strncpy( temp, param, sizeof( temp ) );
	Q_FixSlashes( temp );
#ifdef WIN32
	Q_strlower( temp );
#endif
	const char *extension = V_GetFileExtension(temp);
	// must have an extension to map
	if (!extension)
		return retval;
	extension--; // back up so we have the . in the extension

	int c = ARRAYSIZE( g_FileAssociations );
	for ( int i = 0; i < c; i++ )
	{
		FileAssociationInfo& info = g_FileAssociations[ i ];

		if ( ! Q_strcmp( extension, info.extension ) && 
			! CommandLine()->FindParm(va( "+%s", info.command_to_issue ) ) )
		{
			// Translate if haven't already got one of these commands			
			Q_strncpy( sz, temp, sizeof( sz ) );
			Q_FileBase( sz, temp, sizeof( sz ) );

			Q_snprintf( sz, sizeof( sz ), "%s %s", info.command_to_issue, temp );
			retval = sz;
			break;
		}		
	}

	// return null if no translation, otherwise return commands
	return retval;
}

//-----------------------------------------------------------------------------
// Purpose: Converts all the convar args into a convar command
// Input  : none 
// Output : const char * series of convars
//-----------------------------------------------------------------------------
static const char *BuildCommand()
{
	static CUtlBuffer build( 0, 0, CUtlBuffer::TEXT_BUFFER );
	build.Clear();

	// arg[0] is the executable name
	for ( int i=1; i < CommandLine()->ParmCount(); i++ )
	{
		const char *szParm = CommandLine()->GetParm(i);
		if (!szParm) continue;

		if (szParm[0] == '-') 
		{
			// skip -XXX options and eat their args
			const char *szValue = CommandLine()->ParmValue(szParm);
			if ( szValue ) i++;
			continue;
		}
		if (szParm[0] == '+')
		{
			// convert +XXX options and stuff them into the build buffer
			const char *szValue = CommandLine()->ParmValue(szParm);
			if (szValue)
			{
				build.PutString(va("%s %s;", szParm+1, szValue));
				i++;
			}
			else
			{
				build.PutString(szParm+1);
				build.PutChar(';');
			}
		}
		else 
		{
			// singleton values, convert to command
			char const *translated = Cmd_TranslateFileAssociation( CommandLine()->GetParm( i ) );
			if (translated)
			{
				build.PutString(translated);
				build.PutChar(';');
			}
		}
	}

	build.PutChar( '\0' );

	return (const char *)build.Base();
}

DLL_IMPORT CLinkedMiniProfiler *g_pPhysicsMiniProfilers;
DLL_IMPORT CLinkedMiniProfiler *g_pOtherMiniProfilers;

CLauncherLoggingListener g_LauncherLoggingListener;


// #define LOADING_MEMORY_WATCHDOG 100

// This block enables a thread that dumps memory stats at regular 
// intervals from the moment the thread pool is initialized until the
// game halts. LOADING_MEMORY_WATCHDOG, if defined, specifies the 
// interval in milliseconds
#if LOADING_MEMORY_WATCHDOG 
namespace
{
	/// a thread that's meant to run intermittently at regular intervals
	class CThreadWatchdog : public CThread
	{
	public:
		CThreadWatchdog( unsigned nIntervalInMilliseconds, const char *pszName, int nAffinity );

		// You will need to call Start() and Stop() on this class externally.



		// for debugging purposes -- record how long it took the payload to execute. 
		// (circular buffer of four samples)
		CCycleCount m_nPayloadTimers[4];
		unsigned int m_nPayloadTimersNextIdx; //< next timer to write into.

	protected:
		virtual bool Init();

		// the "run" function for this thread, gets called once every nIntervalInMilliseconds.
		// return true to keep running, false to stop.
		virtual bool Payload() = 0;

		unsigned m_nIntervalMsec; /// the watchdog will run once every this many msec
		int m_nAffinityMask;

	private:
		// from CThread. !!DO NOT!! override this in inheritors -- your work should be done in Payload().
		virtual int Run();
	};

	CThreadWatchdog::CThreadWatchdog( unsigned nIntervalInMilliseconds, const char *pszName, int nAffinity ) : 
	m_nIntervalMsec(nIntervalInMilliseconds),
		m_nAffinityMask(nAffinity),
		m_nPayloadTimersNextIdx(0)
	{
		SetName( pszName ); // the thread name must be set before calling Start(), or subsequent thread management calls will crash. I don't know why. That's just what happens.
	}

	bool CThreadWatchdog::Init()
	{
		if (!CThread::Init()) 
			return false;

		ThreadSetAffinity( GetThreadHandle(), m_nAffinityMask );
		return true;

	}

	int CThreadWatchdog::Run()
	{
		bool bContinue;
		do 
		{
			CFastTimer payloadtime;
			payloadtime.Start();

			bContinue = Payload();

			payloadtime.End();
			m_nPayloadTimers[ m_nPayloadTimersNextIdx++ & 3 ] = payloadtime.GetDuration();

			Sleep( m_nIntervalMsec );
		} while ( bContinue );
		return 0;
	}

	class CLoadMemoryWatchdog : public CThreadWatchdog
	{
	public:
		CLoadMemoryWatchdog( unsigned nIntervalInMilliseconds, const char *pszFilename ); // filename is assumed to be into a static COMDAT (don't make it in a temp buffer)

	private:
		bool Payload();

		const char *m_pszFilename;
	};

	CLoadMemoryWatchdog::CLoadMemoryWatchdog( unsigned nIntervalInMilliseconds, const char *pszFilename ) : 
	CThreadWatchdog( nIntervalInMilliseconds, "LoadMemWatchdog", IsX360() ? XBOX_CORE_0_HWTHREAD_1 : 0 ),
		m_pszFilename(pszFilename)
	{	
	}

	bool CLoadMemoryWatchdog::Payload()
	{
		g_pMemAlloc->DumpStatsFileBase( m_pszFilename );
		return true;
	}

	CLoadMemoryWatchdog g_MemWatchdog( LOADING_MEMORY_WATCHDOG, "loadingmemory" );
}
#endif

// this class automatically handles the initialization and uninitialization
// of the vpbdm library. It's RAII because we absolutely positively have
// to guarantee that the library cleans up after itself on shutdown, 
// even if we early out of LauncherMain.

//-----------------------------------------------------------------------------
// Purpose: The real entry point for the application
// Input  : hInstance - 
//			hPrevInstance - 
//			lpCmdLine - 
//			nCmdShow - 
// Output : int APIENTRY
//-----------------------------------------------------------------------------
#ifdef WIN32
extern "C" __declspec(dllexport) int LauncherMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow )
#else
extern "C" DLL_EXPORT int LauncherMain( int argc, char **argv )
#endif
{
#ifdef WIN32
	SfmStage("LauncherMain",nullptr);
	SetAppInstance( hInstance );
#endif

	// Hook the debug output stuff.
	LoggingSystem_RegisterLoggingListener( &g_LauncherLoggingListener );

	// Quickly check the hardware key, essentially a warning shot.  
	if ( !Plat_VerifyHardwareKeyPrompt() )
	{
		return -1;
	}

#ifdef WIN32
	CommandLine()->CreateCmdLine( IsPC() ? GetCommandLine() : lpCmdLine );
#else
	CommandLine()->CreateCmdLine( argc, argv );
#endif

#ifdef WIN32
	ICommandLine *command = CommandLine();
	if ( !command->CheckParm( "-noqtport" ) )
		command->AppendParm( "-useqtport", NULL );
	if ( !command->CheckParm( "-notools" ) )
		command->AppendParm( "-tools", NULL );
	command->AppendParm( "-dev", NULL );
	command->AppendParm( "-sw", NULL );
	command->RemoveParm( "-full" );
	if ( !command->CheckParm( "-w" ) || command->ParmValue( "-w", 1280 ) < 1280 )
	{
		command->RemoveParm( "-w" );
		command->AppendParm( "-w", "1280" );
		command->RemoveParm( "-h" );
		command->AppendParm( "-h", "720" );
	}
	if ( !command->CheckParm( "+mat_hdr_level" ) )
		command->AppendParm( "+mat_hdr_level", "3" );
	command->AppendParm( "+mat_queue_mode", "0" );
	if ( !command->CheckParm( "-game" ) )
	{
		const char *mod = getenv( "VMOD" );
		command->AppendParm( "-game", mod ? mod : "usermod" );
	}
	UTIL_ComputeBaseDir();
#endif

	bool bDvdDev, bSpewDllInfo, bWaitForConsole;
	bDvdDev         = CommandLine()->CheckParm( "-dvddev"    ) != NULL;
	bSpewDllInfo    = CommandLine()->CheckParm( "-dllinfo"   ) != NULL;
	bWaitForConsole = CommandLine()->CheckParm( "-vxconsole" ) != NULL;


#if LOADING_MEMORY_WATCHDOG 
	g_MemWatchdog.Start();
#endif


	// check for a named executable
	const char *exeFilename = GetExecutableFilename();
	if ( !IsGameConsole() && exeFilename[0] && Q_strcmp( exeFilename, "hl2" ) && !CommandLine()->FindParm( "-game" ) )
	{
		CommandLine()->RemoveParm( "-game" );
		CommandLine()->AppendParm( "-game", exeFilename );
	}

#ifdef SIXENSE
	// If the game arg is currently portal2
	char const *game_param_val = NULL;
	CommandLine()->CheckParm( "-game", &game_param_val );

	if( game_param_val && !Q_strcmp( game_param_val, "portal2" ) )
	{
		// and if there is a portal2_sixense dir that contains a valid gameinfo.txt, then override the game parameter to use that instead
		if( !CommandLine()->CheckParm( "-nosixense" ) && DoesFileExistIn( ".", "portal2_sixense/gameinfo.txt" ) ) 
		{
			CommandLine()->RemoveParm( "-game" );
			CommandLine()->AppendParm( "-game", "portal2_sixense" );
		}
	}
#endif

	
#ifndef _CERT
	if ( CommandLine()->CheckParm( "-tslist" ) )
	{
		//TestThreads(1);
		int nTests = 10000;
		DevMsg("Running TSList tests\n");
		RunTSListTests( nTests );
		DevMsg("Running TSQueue tests\n");
		RunTSQueueTests( nTests );
		DevMsg("Running Thread Pool tests\n");
		RunThreadPoolTests();
	}
#endif

	// This call is to emulate steam's injection of the GameOverlay DLL into our process if we
	// are running from the command line directly, this allows the same experience the user gets
	// to be present when running from perforce, the call has no effect on X360
	if (!CommandLine()->FindParm("-nosteam")) TryToLoadSteamOverlayDLL();

	// See the function for why we do this.
	RemoveSpuriousGameParameters();

#ifdef WIN32
	if ( IsPC() )
	{
		// initialize winsock
		WSAData wsaData;
		int	nError = ::WSAStartup( MAKEWORD(2,0), &wsaData );
		if ( nError )
		{
			Msg( "Warning! Failed to start Winsock via WSAStartup = 0x%x.\n", nError);
		}
	}
#endif

	// Run in text mode? (No graphics or sound).
	if ( CommandLine()->CheckParm( "-textmode" ) )
	{
		g_bTextMode = true;
		InitTextMode();
	}
#ifdef WIN32
	else if ( !IsX360() )
	{
		int retval = -1;
		// Can only run one windowed source app at a time
		if ( !GrabSourceMutex() )
		{
			// We're going to hijack the existing session and load a new savegame into it. This will mainly occur when users click on links in Bugzilla that will automatically copy saves and load them
			// directly from the web browser. The -hijack command prevents the launcher from objecting that there is already an instance of the game.
			if (CommandLine()->CheckParm( "-hijack" ))
			{
				HWND hwndEngine = FindWindow( "Valve001", NULL );

				// Can't find the engine
				if ( hwndEngine == NULL )
				{
					::MessageBox( NULL, "The modified entity keyvalues could not be sent to the Source Engine because the engine does not appear to be running.", "Source Engine Not Running", MB_OK | MB_ICONEXCLAMATION );
				}
				else
				{			
					const char *szCommand = BuildCommand();

					//
					// Fill out the data structure to send to the engine.
					//
					COPYDATASTRUCT copyData;
					copyData.cbData = strlen( szCommand ) + 1;
					copyData.dwData = 0;
					copyData.lpData = ( void * )szCommand;

					if ( !::SendMessage( hwndEngine, WM_COPYDATA, 0, (LPARAM)&copyData ) )
					{
						::MessageBox( NULL, "The Source Engine was found running, but did not accept the request to load a savegame. It may be an old version of the engine that does not support this functionality.", "Source Engine Declined Request", MB_OK | MB_ICONEXCLAMATION );
					}
					else
					{
						retval = 0;
					}

					free((void *)szCommand);
				}
			}
			else
			{
				::MessageBox(NULL, "Only one instance of the game can be running at one time.", "Source - Warning", MB_ICONINFORMATION | MB_OK);
			}

			return retval;
		}
	}
#elif defined( OSX )
	else
	{
		if ( !GrabSourceMutex() )
		{
			::MessageBox(NULL, "Only one instance of the game can be running at one time.", "Source - Warning", 0 );
			return -1;
		}
	}
#endif

	if ( !IsX360() )
	{
#ifdef WIN32
		// Make low priority?
		if ( CommandLine()->CheckParm( "-low" ) )
		{
			SetPriorityClass( GetCurrentProcess(), IDLE_PRIORITY_CLASS );
		}
		else if ( CommandLine()->CheckParm( "-high" ) )
		{
			SetPriorityClass( GetCurrentProcess(), HIGH_PRIORITY_CLASS );
		}
#endif

		// If game is not run from Steam then add -insecure in order to avoid client timeout message
		if ( NULL == CommandLine()->CheckParm( "-steam" ) )
		{
			CommandLine()->AppendParm( "-insecure", NULL );
		}
	}

	// Figure out the directory the executable is running from
	// and make that be the current working directory
	// on the PS3, however, there is no concept of current directories
	_chdir( GetBaseDirectory() );

	// When building cubemaps, we don't need sound and can't afford to have async I/O - cubemap writes to the BSP can collide with async bsp reads
	if ( CommandLine()->CheckParm( "-buildcubemaps") )
	{
		CommandLine()->AppendParm( "-nosound", NULL );
		CommandLine()->AppendParm( "-noasync", NULL );
	}

	g_LeakDump.m_bCheckLeaks = CommandLine()->CheckParm( "-leakcheck" ) ? true : false;

	bool bRestart = true;
	while ( bRestart )
	{
		bRestart = false;

		SfmStage("launch",GetBaseDirectory());
	CSourceAppSystemGroup sourceSystems;
		CSteamApplication steamApplication( &sourceSystems );
#ifdef OSX
		extern int ValveCocoaMain( CAppSystemGroup *pApp );
		int nRetval = ValveCocoaMain( &steamApplication ); 
#else
		int nRetval = steamApplication.Run();
        char report[128];
        V_snprintf(report, sizeof(report), "result %d stage %d", nRetval, (int)steamApplication.GetCurrentStage());
        SfmStage("steamApplication returned",report);
#endif		
#if ENABLE_HARDWARE_PROFILER 
		// Hack fix, causes memory leak, but prevents crash due to bad coding not doing proper teardown
		// need to ensure these list anchors don't anchor stale pointers
		g_pPhysicsMiniProfilers = NULL;
		g_pOtherMiniProfilers = NULL;
#endif

		if ( steamApplication.GetCurrentStage() == CSourceAppSystemGroup::INITIALIZATION )
		{
			bRestart = (nRetval == INIT_RESTART);
		}
		else if ( nRetval == RUN_RESTART )
		{
			bRestart = true;
		}

		bool bReslistCycle = false;
		if ( !bRestart )
		{
			bReslistCycle = reslistgenerator->ShouldContinue();
			bRestart = bReslistCycle;
		}
		
		if ( !bReslistCycle )
		{
			// Remove any overrides in case settings changed
			CommandLine()->RemoveParm( "-w" );
			CommandLine()->RemoveParm( "-h" );
			CommandLine()->RemoveParm( "-width" );
			CommandLine()->RemoveParm( "-height" );
			CommandLine()->RemoveParm( "-sw" );
			CommandLine()->RemoveParm( "-startwindowed" );
			CommandLine()->RemoveParm( "-windowed" );
			CommandLine()->RemoveParm( "-window" );
			CommandLine()->RemoveParm( "-full" );
			CommandLine()->RemoveParm( "-fullscreen" );
			CommandLine()->RemoveParm( "-autoconfig" );
			CommandLine()->RemoveParm( "+mat_hdr_level" );
		}
	}

#ifdef WIN32
	if ( IsPC() )
	{
		// shutdown winsock
		int nError = ::WSACleanup();
		if ( nError )
		{
			Msg( "Warning! Failed to complete WSACleanup = 0x%x.\n", nError );
		}
	}
#endif

	// Allow other source apps to run
	ReleaseSourceMutex();

#if defined( WIN32 )
	// Now that the mutex has been released, check HKEY_CURRENT_USER\Software\Valve\Source\Relaunch URL. If there is a URL here, exec it.
	// This supports the capability of immediately re-launching the the game via Steam in a different audio language 
	HKEY hKey; 
	if ( RegOpenKeyEx( HKEY_CURRENT_USER, "Software\\Valve\\Source", NULL, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS )
	{
		char szValue[MAX_PATH];
		DWORD dwValueLen = MAX_PATH;

		if ( RegQueryValueEx( hKey, "Relaunch URL", NULL, NULL, (unsigned char*)szValue, &dwValueLen ) == ERROR_SUCCESS )
		{
			ShellExecute (0, "open", szValue, 0, 0, SW_SHOW);
			RegDeleteValue( hKey, "Relaunch URL" );
		}

		RegCloseKey(hKey);
	}
#elif defined( POSIX )
	struct stat st;
	if ( stat( RELAUNCH_FILE, &st ) == 0 ) 
	{
		FILE *fp = fopen( RELAUNCH_FILE, "r" );
		if ( fp )
		{
			char szCmd[256];
			int nChars = fread( szCmd, 1, sizeof(szCmd), fp );
			if ( nChars > 0 )
			{
				if ( nChars > (sizeof(szCmd)-1) )
				{
					nChars = (sizeof(szCmd)-1);
				}
				szCmd[nChars] = 0;
				char szOpenLine[ MAX_PATH ];
				#if defined( LINUX )
					Q_snprintf( szOpenLine, sizeof(szOpenLine), "xdg-open \"%s\"", szCmd );
				#else
					Q_snprintf( szOpenLine, sizeof(szOpenLine), "open \"%s\"", szCmd );
				#endif
				system( szOpenLine );
			}
			fclose( fp );
			unlink( RELAUNCH_FILE );
		}
	}

#endif

	return 0;
}
