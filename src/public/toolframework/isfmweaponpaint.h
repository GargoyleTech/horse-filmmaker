#pragma once

#include <cstring>

class ITexture;

#define SFM_WEAPON_PAINT_INTERFACE_VERSION "SfmWeaponPaint001"

// The host and client share this reserved texture name in recorded sessions.
// Keep only the pattern seed, never an inventory ID or a file path.
namespace MovieWeaponPaint
{
    constexpr char prefix[] = "sfm_tf/warpaint/";

    inline bool reserved(const char *name)
    {
        return name && !_strnicmp(name, prefix, sizeof(prefix) - 1);
    }

    // Canonical kit_item_wear_pattern_team in decimal.
    inline bool parse(const char *name, unsigned (&fields)[5])
    {
        if (!name || std::strncmp(name, prefix, sizeof(prefix) - 1)) return false;
        const char *p = name + sizeof(prefix) - 1;
        constexpr unsigned limits[] = {0x7fffffffu, 0x7fffffffu, 5u, 0xffffffffu, 1u};
        for (int i = 0; i < 5; ++i)
        {
            if (*p < '0' || *p > '9') return false;
            const char *start = p;
            unsigned long long field = 0;
            do
            {
                field = 10 * field + (*p++ - '0');
                if (field > limits[i]) return false;
            } while (*p >= '0' && *p <= '9');
            if ((*start == '0' && p - start > 1) || (i == 2 && !field)) return false;
            if (*p++ != (i < 4 ? '_' : '\0')) return false;
            fields[i] = static_cast<unsigned>(field);
        }
        return true;
    }

    inline bool valid(const char *name)
    {
        unsigned fields[5];
        return parse(name, fields);
    }
}

class ISfmWeaponPaint
{
public:
    // Borrowed from the current client's texture cache. Retain before storing.
    virtual ITexture *ResolvePaintTexture(const char *name) = 0;
};
