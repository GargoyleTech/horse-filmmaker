// Source SDK 2013 uses a global class, unlike SFM's GenericThreadLocals.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

class CThreadLocalBase
{
public:
    __declspec(dllexport) CThreadLocalBase();
    __declspec(dllexport) ~CThreadLocalBase();
    __declspec(dllexport) void *Get() const;
    __declspec(dllexport) void Set(void *);
private:
    DWORD index;
};
static_assert(sizeof(CThreadLocalBase)==4,"Donor TLS index is 32-bit on both architectures");

CThreadLocalBase::CThreadLocalBase() : index(TlsAlloc())
{
    if (index==TLS_OUT_OF_INDEXES)
        RaiseException(ERROR_NO_SYSTEM_RESOURCES,EXCEPTION_NONCONTINUABLE,0,NULL);
}
CThreadLocalBase::~CThreadLocalBase()
{
    if (index!=TLS_OUT_OF_INDEXES) TlsFree(index);
    index=TLS_OUT_OF_INDEXES;
}
void *CThreadLocalBase::Get() const
{
    return index==TLS_OUT_OF_INDEXES ? NULL : TlsGetValue(index);
}
void CThreadLocalBase::Set(void *value)
{
    if (index!=TLS_OUT_OF_INDEXES) TlsSetValue(index,value);
}
