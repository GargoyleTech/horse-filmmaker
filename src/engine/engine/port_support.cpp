// Win32 SFM engine integration of functions that the original fixed-address
// build provided through different translation units.
#include "quakedef.h"
#include "server.h"
#include "host.h"
#include "keys.h"
#include "cdll_int.h"
#include "inputsystem/iinputsystem.h"
#include "tier3/tier3.h"
#include "tier1/convar.h"
#include "tier1/utlvector.h"
#include "networksystem/inetworksystem.h"
#include "net.h"
#include "zone.h"
#include "collisionutils.h"
#include "gl_model_private.h"
#include "gl_rsurf.h"
#include "filesystem_engine.h"

CUtlVector<unsigned char> g_DispLMAlpha;
model_t *g_pSimpleWorldModel = NULL;
model_t *g_pSimpleWorldModelWater = NULL;
ConVar r_screen_size_expansion("r_screen_size_expansion", "0", FCVAR_DEVELOPMENTONLY);


ESocketIndex_t NS_CLIENT = NS_INVALID;
ESocketIndex_t NS_SERVER = NS_INVALID;
ESocketIndex_t NS_HLTV = NS_INVALID;
void NET_SendQueuedPackets() { g_pNetworkSystem->SendQueuedPackets(); }
void NET_SetMutiplayer(bool multi) { g_pNetworkSystem->SetMultiplayer(multi); }
bool NET_IsDedicated() { return g_pNetworkSystem->IsDedicated(); }
bool NET_IsMultiplayer() { return g_pNetworkSystem->IsMultiplayer(); }
void NET_SetTime(double t) { g_pNetworkSystem->ProcessFrame(t); }
void NET_RunFrame(double t) { g_pNetworkSystem->RunFrame(t); }
bool NET_StringToAdr(const char *s, netadr_t *a) { return s && a && a->SetFromString(s,true); }
// The offline editor does not allocate extra HLTV stress-test sockets.
int NET_AddExtraSocket(int) { return NS_INVALID; }

void *Hunk_Alloc(int bytes,bool clear) { return Hunk_AllocName(bytes, "engine", clear); }
bool HostState_GameHasShutDownAndFlushedMemory() { return !host_state.worldbrush; }
bool CGameServer::ShouldSyncClientUpdates() { return IsActive() && !IsDedicated(); }
void CL_GetStartupImage(char *dest,int size) { V_strncpy(dest,"console/background01",size); }
int Key_CodeForBinding(const char *binding,int user,int count,BindingLookupOption_t flags) {
    const char *name=Key_NameForBinding(binding,user,count,flags);
    return (name && g_pInputSystem) ? g_pInputSystem->StringToButtonCode(name) : BUTTON_CODE_INVALID;
}
// Offline editor does not issue HTTP requests. Only report locally mounted files.
bool HttpFileExists(const char *name) {
    return name && !V_strstr(name,"://") && g_pFileSystem && g_pFileSystem->FileExists(name,"GAME");
}

void R_DrawBrushModel(IClientEntity* entity, model_t *model, const Vector& origin,
                       const QAngle& angles, bool sort, bool shadow) {
    matrix3x4a_t mat;
    AngleMatrix(angles,origin,mat);
    R_DrawBrushModel(entity,model,mat,shadow,true,!shadow);
}
bool FASTCALL IsBoxIntersectingRay(const fltx4 &mins,const fltx4 &maxs,const Ray_t &ray,float tol) {
    return IsBoxIntersectingRay(Vector(SubFloat(mins,0),SubFloat(mins,1),SubFloat(mins,2)),
                               Vector(SubFloat(maxs,0),SubFloat(maxs,1),SubFloat(maxs,2)),ray,tol);
}

#include <windows.h>
#include "tier1/keyvalues.h"
int _V_UTF8ToUnicode( const char *pUTF8, wchar_t *pwchDest, int cubDestSizeInBytes )
{
	Assert( cubDestSizeInBytes >= sizeof( *pwchDest ) );
	pwchDest[0] = 0;
	if ( !pUTF8 )
		return 0;
#ifdef _WIN32
	int cchResult = MultiByteToWideChar( CP_UTF8, 0, pUTF8, -1, pwchDest, cubDestSizeInBytes / sizeof(wchar_t) );
#elif POSIX
	int cchResult = mbstowcs( pwchDest, pUTF8, cubDestSizeInBytes / sizeof(wchar_t) );
#endif
	pwchDest[(cubDestSizeInBytes / sizeof(wchar_t)) - 1] = 0;
	return cchResult;
}
int _V_UnicodeToUTF8( const wchar_t *pUnicode, char *pUTF8, int cubDestSizeInBytes )
{
	if ( cubDestSizeInBytes > 0 )
	{
		pUTF8[0] = 0;
	}

#ifdef _WIN32
	int cchResult = WideCharToMultiByte( CP_UTF8, 0, pUnicode, -1, pUTF8, cubDestSizeInBytes, NULL, NULL );
#elif POSIX
	int cchResult = 0;
	if ( pUnicode && pUTF8 )
		cchResult = wcstombs( pUTF8, pUnicode, cubDestSizeInBytes );
#endif

	if ( cubDestSizeInBytes > 0 )
	{
		pUTF8[cubDestSizeInBytes - 1] = 0;
	}

	return cchResult;
}
bool KeyValues::IsEqual( KeyValues *pRHS )
{
	if ( !pRHS )
		return false;

	// check our key
	if ( m_iDataType != pRHS->m_iDataType )
		return false;

	switch ( m_iDataType )
	{
	case TYPE_STRING:
		return V_strcmp( GetString(), pRHS->GetString() ) == 0;
	case TYPE_WSTRING:
		return V_wcscmp( GetWString(), pRHS->GetWString() ) == 0;
	case TYPE_FLOAT:
		return m_flValue == pRHS->m_flValue;
	case TYPE_UINT64:
		return GetUint64() == pRHS->GetUint64();
	case TYPE_NONE:
		{
			// walk through the subkeys - does it in order right now
			KeyValues *pkv = GetFirstSubKey();
			KeyValues *pkvRHS = pRHS->GetFirstSubKey();
			bool bRet = false;
			while ( 1 )
			{
				// ended at the same time, good
				if ( !pkv && !pkvRHS )
				{
					bRet = true;
					break;
				}

				// uneven number of keys, failure
				if ( !pkv || !pkvRHS )
					break;

				// recursively compare
				if ( !pkv->IsEqual( pkvRHS ) )
					break;

				pkv = pkv->GetNextKey();
				pkvRHS = pkvRHS->GetNextKey();
			}

			return bRet;
		}		
	case TYPE_PTR:
        return m_pValue == pRHS->m_pValue;
    case TYPE_COLOR:
        return memcmp(m_Color, pRHS->m_Color, sizeof(m_Color)) == 0;
    case TYPE_INT:
		return m_iValue == pRHS->m_iValue;
	default:
		Assert( false );
	}

	return true;
}
