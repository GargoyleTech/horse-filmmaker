// SDK 2013's diagnostic callback ABI, shared by TF2 and Garry's Mod.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define API extern "C" __declspec(dllexport)
enum { Message, Warning, Assertion, ErrorMessage, LogMessage };
enum { Debugger, Continue, Abort };
typedef int (__cdecl *Output)(int, const char *);
struct ColorBytes { unsigned char rgba[4]; };
static const ColorBytes white = {{255,255,255,255}};
static __declspec(thread) const ColorBytes *current;
static __declspec(thread) int locationType, locationLine;
static __declspec(thread) char locationFile[MAX_PATH];

#ifdef TIER0_DLL_EXPORT
extern void SfmDonorMessage(int type, const char *text, const unsigned char *rgba);
#endif
API int DefaultSpewFunc(int type, const char *text)
{
#ifdef TIER0_DLL_EXPORT
    SfmDonorMessage(type,text,(current ? current : &white)->rgba);
#else
    OutputDebugStringA(text);
#endif
    return type==ErrorMessage ? Abort : Continue;
}
static Output volatile output = DefaultSpewFunc;
API void SpewOutputFunc(Output fn)
{
    InterlockedExchangePointer(reinterpret_cast<void *volatile *>(&output),
                               reinterpret_cast<void *>(fn ? fn : DefaultSpewFunc));
}
API Output GetSpewOutputFunc() { return output; }
API const ColorBytes *GetSpewOutputColor() { return current ? current : &white; }
API void _SpewInfo(int type,const char *file,int line)
{
    locationType=type;
    locationLine=line;
    const char *leaf = file ? file : "";
    for (const char *p=leaf; *p; ++p)
        if (*p=='/' || *p=='\\') leaf=p+1;
    strncpy_s(locationFile,sizeof(locationFile),leaf,_TRUNCATE);
}

struct Pending
{
    Pending *next;
    int type;
    ColorBytes color;
    char text[1];
};
static SRWLOCK lock = SRWLOCK_INIT;
static LONG depth;
static Pending *head, *tail;
static bool flushing;
static int deliver(int type,const ColorBytes *color,const char *text)
{
    const ColorBytes *prior=current;
    current=color;
    const int result=GetSpewOutputFunc()(type,text);
    current=prior;
    if (result==Abort) exit(1);
    if (result==Debugger && type!=Assertion) DebugBreak();
    return result;
}
API void GMOD_SpewBufferStart()
{
    AcquireSRWLockExclusive(&lock);
    ++depth;
    ReleaseSRWLockExclusive(&lock);
}
API void GMOD_SpewBufferFlush()
{
    AcquireSRWLockExclusive(&lock);
    if (depth || flushing) { ReleaseSRWLockExclusive(&lock); return; }
    flushing=true;
    while (head && !depth)
    {
        Pending *p=head;
        head=p->next;
        if (!head) tail=NULL;
        ReleaseSRWLockExclusive(&lock);
        deliver(p->type,&p->color,p->text);
        HeapFree(GetProcessHeap(),0,p);
        AcquireSRWLockExclusive(&lock);
    }
    flushing=false;
    ReleaseSRWLockExclusive(&lock);
}
API void GMOD_SpewBufferEnd()
{
    AcquireSRWLockExclusive(&lock);
    if (depth) --depth;
    const bool ready=!depth && head;
    ReleaseSRWLockExclusive(&lock);
    // SFM has no GMod frame pump to call Flush. Drain at the outermost End.
    if (ready) GMOD_SpewBufferFlush();
}
static int sendMessage(int type,const ColorBytes *color,const char *fmt,va_list args)
{
    char text[5020];
    size_t prefix=0;
    if (type==Assertion)
        prefix=sprintf_s(text,sizeof(text),"%s (%d) : ",locationFile,locationLine);
    int len=_vsnprintf_s(text+prefix,sizeof(text)-prefix-1,_TRUNCATE,fmt,args);
    if (len<0) return Abort;
    if (type==Assertion)
    {
        text[prefix+len]='\n';
        text[prefix+len+1]=0;
    }
    if (!color) color=&white;
    AcquireSRWLockExclusive(&lock);
    if (depth)
    {
        size_t n=strlen(text)+1;
        Pending *p=static_cast<Pending *>(HeapAlloc(GetProcessHeap(),0,sizeof(Pending)+n-1));
        if (p)
        {
            p->type=type==Assertion ? Warning : type;
            p->next=NULL;
            p->color=*color;
            memcpy(p->text,text,n);
            if (tail) tail->next=p;
            else head=p;
            tail=p;
            ReleaseSRWLockExclusive(&lock);
            return Continue;
        }
    }
    ReleaseSRWLockExclusive(&lock);
    return deliver(type,color,text);
}
API int ColorSpewMessage(int type,const ColorBytes *color,const char *fmt,...)
{
    va_list args;
    va_start(args,fmt);
    int result=sendMessage(type,color,fmt,args);
    va_end(args);
    return result;
}
API int _SpewMessage(const char *fmt,...)
{
    va_list args;
    va_start(args,fmt);
    int result=sendMessage(locationType,&white,fmt,args);
    va_end(args);
    return result;
}
