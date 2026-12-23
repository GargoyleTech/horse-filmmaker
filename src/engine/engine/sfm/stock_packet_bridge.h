#pragma once

#include <cstddef>
#include "inetchannel.h"

// Win32 packet layout: fields through wiresize are supported by SFM
// networksystem.dll FUN_1000dab0.  The tail is source-inferred only and must
// not be read or written by the bridge until independently verified.
// Both views borrow the same data buffer; neither extends its lifetime.
struct SfmStockNetPacket
{
    netadr_t from;
    int source;
    double received;
    unsigned char *data;
    bf_read message;
    int size;
    int wiresize;
    bool stream;
    SfmStockNetPacket *next;
};
static_assert(sizeof(netadr_t) == 0x0c, "Stock address must be 12 bytes");
static_assert(sizeof(bf_read) == 0x24, "Stock bit reader must be 36 bytes");
static_assert(offsetof(SfmStockNetPacket, source) == 0x0c, "source offset");
static_assert(offsetof(SfmStockNetPacket, received) == 0x10, "time offset");
static_assert(offsetof(SfmStockNetPacket, data) == 0x18, "data offset");
static_assert(offsetof(SfmStockNetPacket, message) == 0x1c, "bit reader offset");
static_assert(offsetof(SfmStockNetPacket, size) == 0x40, "size offset");
static_assert(offsetof(SfmStockNetPacket, wiresize) == 0x44, "wire size offset");
static_assert(offsetof(SfmStockNetPacket, stream) == 0x48, "stream offset");
static_assert(offsetof(SfmStockNetPacket, next) == 0x4c, "next offset");
static_assert(sizeof(SfmStockNetPacket) == 0x50, "stock packet size");

// Translate one verified prefix. The caller supplies stream status from an
// independently known source; no stock tail fields are accessed. The donor
// list link is cleared, while the stock tail is left untouched. Both views
// borrow the payload. Bit-reader state is copied, not shared: a call site must
// explicitly propagate read position after a callback if required. No
// Steam-ID/proxy address can be converted to the old netadr form. A failed
// donor-to-stock conversion leaves the entire destination untouched.
void SfmPacketToDonor(const SfmStockNetPacket &stock, netpacket_t &donor, bool stream);
bool SfmPacketToStock(const netpacket_t &donor, SfmStockNetPacket &stock);
