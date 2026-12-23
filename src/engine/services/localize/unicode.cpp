// The public V_* templates forward to these functions. Calling those templates
// from here recurses, so convert directly with the native Unicode API.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
int _V_UnicodeToUTF8(const wchar_t *src, char *out, int bytes)
{
    if (!out || bytes<=0) return 0;
    int result = src ? WideCharToMultiByte(CP_UTF8,0,src,-1,out,bytes,nullptr,nullptr) : 0;
    if (!result) out[0] = 0;
    return result;
}
int _V_UTF8ToUnicode(const char *src, wchar_t *out, int bytes)
{
    if (!out || bytes<2) return 0;
    int result = src ? MultiByteToWideChar(CP_UTF8,0,src,-1,out,bytes/sizeof(*out)) : 0;
    if (!result) out[0] = 0;
    return result;
}
