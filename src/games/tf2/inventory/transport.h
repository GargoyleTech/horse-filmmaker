#pragma once
#include "inventory.h"

namespace SfmTf
{
    using Completion = Status (*)(const char *data, int size, uint64_t owner);
    uint64_t CurrentOwner(uint32_t appId);
    bool Request(uint32_t appId, uint64_t owner, Completion complete);
    Status Poll();
    void Cancel();
}
