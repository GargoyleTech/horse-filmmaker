#include <stdio.h>
#include <stdlib.h>

// Client DLL init trace. Steps are written only when SFM_CLIENT_INIT_LOG names a file (the same
// opt-in as the TF inventory and paint traces), so a normal launch writes nothing; a failed step
// is always written, to client-dllinit.log in the working directory when the variable is unset,
// because that is the one line needed to diagnose a client that does not start.
bool SfmClientTrace(const char *stage, bool result)
{
    const char *path = getenv("SFM_CLIENT_INIT_LOG");
    if (!path || !path[0])
    {
        if (result) return result;
        path = "client-dllinit.log";
    }
    FILE *file = fopen(path, "a");
    if (file)
    {
        fprintf(file, "%s %s\n", result ? "step" : "FAIL", stage);
        fclose(file);
    }
    return result;
}


#include <windows.h>
extern "C" IMAGE_DOS_HEADER __ImageBase;

// Only client-owned vtables implement Portal's extended renderable ABI.
bool SfmClientOwnsVtable(const void *table)
{
    const BYTE *base = reinterpret_cast<const BYTE *>(&__ImageBase);
    const IMAGE_NT_HEADERS *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + __ImageBase.e_lfanew);
    return reinterpret_cast<ULONG_PTR>(table) - reinterpret_cast<ULONG_PTR>(base) < nt->OptionalHeader.SizeOfImage;
}
