#pragma once

#include <cstdio>
#include <cstdlib>

namespace SfmTf
{
    inline void TraceInventory(const char *stage, unsigned value)
    {
        const char *path = std::getenv("SFM_CLIENT_INIT_LOG");
        if (!path || !*path) return;
        FILE *output = nullptr;
        if (!fopen_s(&output, path, "a"))
        {
            std::fprintf(output, "TF inventory %s %u\n", stage, value);
            std::fclose(output);
        }
    }
}
