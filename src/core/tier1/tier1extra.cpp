#include "tier1/KeyValues.h"
#include "tier1/strtools.h"
#include <windows.h>
int _V_UnicodeToUTF8(const wchar_t *s,char *out,int bytes) {
    if (!s || bytes<0 || (!out && bytes)) return 0;
    if (bytes) out[0]=0;
    int n=WideCharToMultiByte(CP_UTF8,0,s,-1,out,bytes,nullptr,nullptr);
    if (bytes) out[bytes-1]=0;
    return n;
}
int _V_UTF8ToUnicode(const char *s,wchar_t *out,int bytes) {
    if (!s || bytes<0 || (!out && bytes)) return 0;
    const int count=bytes/sizeof(wchar_t);
    if (count) out[0]=0;
    int n=MultiByteToWideChar(CP_UTF8,0,s,-1,out,count);
    if (count) out[count-1]=0;
    return n;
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
		return wcscmp( GetWString(), pRHS->GetWString() ) == 0;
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
	case TYPE_COLOR: return memcmp(m_Color,pRHS->m_Color,sizeof(m_Color))==0;
	case TYPE_PTR: return m_pValue == pRHS->m_pValue;
	case TYPE_INT:
		return m_iValue == pRHS->m_iValue;
	default:
		Assert( false );
	}

	return true;
}