#pragma once

#include <cstddef>
#include <cstdint>
#include <xmmintrin.h>

namespace sfm_particle_query005
{
struct Vector3
{
    float x, y, z;
};

// Stock TF copies fourteen words of CBaseTrace. The IFM fallback writes
// only the two endpoints, fraction, and the two solid flags.
struct BaseTrace
{
    Vector3 start;
    Vector3 end;
    std::uint8_t plane[20];
    float fraction;
    std::uint8_t contentsAndSurfaceFlags[6];
    std::uint8_t allSolid;
    std::uint8_t startSolid;
};
static_assert(sizeof(BaseTrace) == 0x38, "005 trace layout");
static_assert(offsetof(BaseTrace, fraction) == 0x2c, "005 fraction offset");
static_assert(offsetof(BaseTrace, allSolid) == 0x36, "005 solid flags offset");

struct ClientQuery
{
    void** vtable;
};

struct Color
{
    std::uint8_t r, g, b, a;
};

inline void GetLightingAtPoint(ClientQuery* client, const Vector3& origin, Color& tint)
{
    if (!client)
        return;
    using Method = void (__thiscall *)(ClientQuery*, const Vector3&, Color&);
    reinterpret_cast<Method>(client->vtable[10])(client, origin, tint);
}

inline int GetRayTraceEnvironmentFromName(ClientQuery* client, const char* name)
{
    using Method = int (__thiscall *)(ClientQuery*, const char*);
    return client ? reinterpret_cast<Method>(client->vtable[14])(client, name) : 0;
}

inline int GetCollisionGroupFromName(ClientQuery* client, const char* name)
{
    using Method = int (__thiscall *)(ClientQuery*, const char*);
    return client ? reinterpret_cast<Method>(client->vtable[15])(client, name) : 0;
}

inline float GetPixelVisibility(ClientQuery* client, int* handle, const Vector3& origin, float scale)
{
    using Method = float (__thiscall *)(ClientQuery*, int*, const Vector3&, float);
    return client ? reinterpret_cast<Method>(client->vtable[31])(client, handle, origin, scale) : 0.0f;
}

inline void DebugDrawLine(ClientQuery* client, const Vector3& start, const Vector3& end,
    int red, int green, int blue, bool noDepth, float duration)
{
    if (!client)
        return;
    using Method = void (__thiscall *)(ClientQuery*, const Vector3&, const Vector3&,
        int, int, int, bool, float);
    reinterpret_cast<Method>(client->vtable[35])(client, start, end, red, green, blue, noDepth, duration);
}

// The x86 return-by-value ABI supplies the destination as a hidden argument.
// IFM returns that destination even if the chained method returns another address.
enum class VectorSlot { LocalPlayerPos = 22, CurrentViewOrigin = 24 };

inline Vector3* GetViewVector(ClientQuery* client, VectorSlot slot, Vector3* destination)
{
    if (client)
    {
        using Method = Vector3* (__thiscall *)(ClientQuery*, Vector3*);
        reinterpret_cast<Method>(client->vtable[static_cast<int>(slot)])(client, destination);
    }
    else
    {
        *destination = {};
    }
    return destination;
}

inline void GetLocalPlayerEyeVectors(Vector3& forward, Vector3& right, Vector3& up)
{
    forward = {};
    right = {};
    up = {};
}

struct alignas(16) RayTracingResult
{
    __m128 normalX, normalY, normalZ;
    std::int32_t hitIds[4];
    __m128 distance;
};
static_assert(sizeof(RayTracingResult) == 0x50, "005 four-ray result layout");

// Four stack arguments accompany the ray bounds in xmm0 and xmm1.
inline void TraceAgainstRayTraceEnv(ClientQuery* client, int environment, const void* rays,
    __m128 minimum, __m128 maximum, RayTracingResult& result, int skipId)
{
    if (client)
    {
        using Method = void (__thiscall *)(ClientQuery*, int, const void*, __m128,
            __m128, RayTracingResult&, int);
        reinterpret_cast<Method>(client->vtable[21])(client, environment, rays, minimum,
            maximum, result, skipId);
        return;
    }
    result.distance = _mm_set1_ps(1.0f);
    result.normalX = _mm_setzero_ps();
    result.normalY = _mm_setzero_ps();
    result.normalZ = _mm_setzero_ps();
}

// The final word is part of the 005 calling convention. Its semantics
// have not been established. Slot 11 always clears the fourth word.
inline void TraceLine(ClientQuery* client, bool traceEnabled, const Vector3& start,
    const Vector3& end, std::uint32_t mask, const void* /*ignore*/, int collisionGroup,
    BaseTrace& result, std::uint32_t extra)
{
    if (client && traceEnabled)
    {
        using Trace = void (__thiscall *)(ClientQuery*, const Vector3&, const Vector3&,
            std::uint32_t, const void*, int, BaseTrace&, std::uint32_t);
        reinterpret_cast<Trace>(client->vtable[11])(client, start, end, mask, nullptr,
            collisionGroup, result, extra);
        return;
    }

    result.start = start;
    result.end = end;
    result.fraction = 1.0f;
    result.allSolid = 0;
    result.startSolid = 0;
}
}
