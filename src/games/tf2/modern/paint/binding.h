#pragma once

#include "inventory.h"

namespace SfmTf
{
    // SendProxy_EHandleToInt transmits only the low bits of the server serial.
    inline int PaintSerial(const CBaseHandle &handle)
    {
        return handle.GetSerialNumber() & ((1 << NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS) - 1);
    }

    inline bool BoundPaint(CBaseEntity *entity, WeaponPaint &paint, bool &blue)
    {
        if (!entity || entity->entindex() <= 0) return false;
        const auto &handle = entity->GetRefEHandle();
        return handle.IsValid() && handle.GetEntryIndex() == entity->entindex() &&
            GetEntityPaint(handle.GetEntryIndex(), PaintSerial(handle), paint, blue);
    }

#ifdef GAME_DLL
    inline void BindPaint(CBaseEntity *entity, const WeaponPaint &paint, bool blue)
    {
        const auto &handle = entity->GetRefEHandle();
        if (handle.IsValid() && handle.GetEntryIndex() > 0 && handle.GetEntryIndex() < MAX_EDICTS)
            SetEntityPaint(handle.GetEntryIndex(), PaintSerial(handle), paint, blue);
    }
#endif
}
