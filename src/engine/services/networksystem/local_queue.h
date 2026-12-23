#include <deque>
#include <stdarg.h>
#include <stdio.h>
#include "local_channel.h"
#include "inetmsghandler.h"

// Single-process local game. Packets have owned, padded storage for bf_read.
// No external socket descriptors are allocated or accepted.
struct LocalPacket {
    int dest, size;
    double ready;
    netadr_t from;
    bool connected;
    std::vector<unsigned char> bytes;
};

static void traceLocal(const char *fmt,...) {
    const char *path=getenv("SFM_LOCAL_LOG");
    if (!path || !*path) return;
    FILE *log=fopen(path,"a");
    if (!log) return;
    va_list v; va_start(v,fmt); vfprintf(log,fmt,v); va_end(v);
    fputc('\n',log);
    fclose(log);
}

static unsigned portOf(const netadr_t &a) {
    return (unsigned short)((a.port<<8)|(a.port>>8));
}
static bool localOnly(const netadr_t &a) {
    return a.type==NA_LOOPBACK || (a.type==NA_IP && a.ip[0]==127);
}
