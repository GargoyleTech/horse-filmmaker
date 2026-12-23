// Normal, non-recording operation of the SDK 2013 VCR service.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <time.h>
#define BUILD_DONOR_DATA
#include "donor_data.h"
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"ws2_32.lib")

namespace {
int start(const char *,bool,IVCRHelpers *) { SetLastError(ERROR_NOT_SUPPORTED); return 0; }
void end() {}
IVCRTrace *trace() { return NULL; }
int mode() { return 0; } // VCR_Disabled
void enable(int) {}
void sync(const char *) {}
double clockValue(double value) { return value; }
int peek(MSG *m,void *w,unsigned low,unsigned high,unsigned remove)
{ return PeekMessageA(m,static_cast<HWND>(w),low,high,remove); }
void recordGame(const InputEvent_t &) {}
bool playGame(InputEvent_t *) { return false; }
int receiveFrom(int s,char *buf,int length,int flags,sockaddr *from,int *fromlen)
{ return recvfrom(static_cast<SOCKET>(s),buf,length,flags,from,fromlen); }
void cursor(POINT *p) { GetCursorPos(p); }
void client(void *w,POINT *p) { ScreenToClient(static_cast<HWND>(w),p); }
void command(char **) {}
char *cmdline() { return GetCommandLineA(); }
long openKey(void *k,const char *sub,DWORD options,DWORD access,void *result)
{ return RegOpenKeyExA(static_cast<HKEY>(k),sub,options,access,static_cast<PHKEY>(result)); }
long setValue(void *k,const char *name,DWORD reserved,DWORD type,const BYTE *bytes,DWORD cb)
{ return RegSetValueExA(static_cast<HKEY>(k),name,reserved,type,bytes,cb); }
long queryValue(void *k,const char *name,DWORD *reserved,DWORD *type,BYTE *bytes,DWORD *cb)
{ return RegQueryValueExA(static_cast<HKEY>(k),name,reserved,type,bytes,cb); }
long createKey(void *k,const char *sub,DWORD reserved,char *cls,DWORD opts,DWORD access,
               void *attrs,void *result,DWORD *disposition)
{ return RegCreateKeyExA(static_cast<HKEY>(k),sub,reserved,cls,opts,access,
                        static_cast<LPSECURITY_ATTRIBUTES>(attrs),static_cast<PHKEY>(result),disposition); }
void closeKey(void *k) { RegCloseKey(static_cast<HKEY>(k)); }
int inputCount(void *h,DWORD *count) { return GetNumberOfConsoleInputEvents(h,count); }
int readInput(void *h,void *out,int count,DWORD *read)
{ return ReadConsoleInputA(h,static_cast<PINPUT_RECORD>(out),count,read); }
void localClock(tm *out) { time_t now=time(NULL); localtime_s(out,&now); }
short key(int vk) { return GetKeyState(vk); }
int receive(int s,char *buf,int length,int flags) { return recv(static_cast<SOCKET>(s),buf,length,flags); }
int transmit(int s,const char *buf,int length,int flags) { return send(static_cast<SOCKET>(s),buf,length,flags); }
void record(const char *,const void *,int) {}
int playback(const char *,void *,int,bool) { return 0; }
void value(const char *,void *,int) {}
double progress() { return 0.0; }
void *create(void *attrs,DWORD stack,void *proc,void *param,DWORD flags,UINT_PTR *id)
{
    DWORD tid=0;
    HANDLE h=CreateThread(static_cast<LPSECURITY_ATTRIBUTES>(attrs),stack,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(proc),param,flags,&tid);
    if (id) *id=tid;
    return h;
}
DWORD waitOne(void *handle,DWORD timeout) { return WaitForSingleObject(handle,timeout); }
void enter(void *cs) { EnterCriticalSection(static_cast<LPCRITICAL_SECTION>(cs)); }
void seconds(long *out) { *out=static_cast<long>(time(NULL)); }
void text(const char *,const char *) {}
DWORD waitMany(unsigned n,const void **handles,int all,unsigned timeout)
{
    return WaitForMultipleObjects(n, const_cast<HANDLE const *>(handles), all, timeout);
}
VCR_t table = {
    start,end,trace,mode,enable,sync,clockValue,peek,recordGame,end,playGame,receiveFrom,
    cursor,client,command,cmdline,openKey,setValue,queryValue,createKey,closeKey,
    inputCount,readInput,localClock,key,receive,transmit,record,playback,value,progress,
    create,waitOne,enter,seconds,text,record,waitMany
};
}

// Context handles are null until a telemetry provider is available.
extern "C" {
__declspec(dllexport) TelemetryData g_Telemetry = {};
__declspec(dllexport) VCR_t *g_pVCR = &table;
}
