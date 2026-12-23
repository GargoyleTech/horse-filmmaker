#pragma once
// Candidate stock SFM Win32 VDebugOverlay005 layout; see the accompanying analysis.
// This is a raw MSVC x86 vtable description, not a C++ implementation or donor alias.
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error This candidate describes the MSVC Win32 x86 ABI only.
#endif
namespace sfm_overlay005 {
struct Vector; struct QAngle; struct matrix3x4_t; struct Color; struct OverlayText;
struct Object;
struct Table {
 void (__cdecl *entityText)(Object*, int, int, float, int, int, int, int, const char*, ...); // 0
 void (__thiscall *box)(Object*, const Vector&, const Vector&, const Vector&, const QAngle&, int, int, int, int, float);
 void (__thiscall *sphere)(Object*, const Vector&, float, int, int, int, int, int, int, float);
 void (__thiscall *triangle)(Object*, const Vector&, const Vector&, const Vector&, int, int, int, int, bool, float);
 void (__thiscall *line)(Object*, const Vector&, const Vector&, int, int, int, bool, float);
 void (__cdecl *textLine)(Object*, const Vector&, int, float, const char*, ...); // 5
 void (__cdecl *text)(Object*, const Vector&, float, const char*, ...);
 void (__thiscall *screenText)(Object*, float, float, float, int, int, int, int, const char*);
 void (__thiscall *screenTextLine)(Object*, float, float, int, float, int, int, int, int, const char*);
 void (__thiscall *sweptBox)(Object*, const Vector&, const Vector&, const Vector&, const Vector&, const QAngle&, int, int, int, int, float);
 void (__thiscall *grid)(Object*, const Vector&); // 10
 void (__thiscall *coordFrame)(Object*, const matrix3x4_t&, float, int (*)[3]);
 int (__thiscall *screenPositionXY)(Object*, float, float, Vector&);
 int (__thiscall *screenPositionWorld)(Object*, const Vector&, Vector&);
 OverlayText* (__thiscall *first)(Object*);
 OverlayText* (__thiscall *next)(Object*, OverlayText*); // 15
 void (__thiscall *clearDead)(Object*);
 void (__thiscall *clearAll)(Object*);
 void (__cdecl *textRGBInt)(Object*, const Vector&, int, float, int, int, int, int, const char*, ...);
 void (__cdecl *textRGBFloat)(Object*, const Vector&, int, float, float, float, float, float, const char*, ...);
 void (__thiscall *lineAlpha)(Object*, const Vector&, const Vector&, int, int, int, int, bool, float); // 20
 void (__thiscall *box2)(Object*, const Vector&, const Vector&, const Vector&, const QAngle&, const Color&, const Color&, float);
 void (__thiscall *purgeText)(Object*);
 void (__thiscall *circle)(Object*, const Vector&, float, int, int, int, int, int, float); // 23: candidate argument types
};
struct Object { const Table* vtable; };
static_assert(sizeof(Table) == 24 * 4, "unexpected table packing");
} // namespace sfm_overlay005
