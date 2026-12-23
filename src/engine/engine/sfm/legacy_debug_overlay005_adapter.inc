#include <cstddef>

static_assert(sizeof(OverlayText_t) == 0x23c, "SFM overlay text size");
static_assert(offsetof(OverlayText_t, lineOffset) == 0x10, "SFM overlay line offset");
static_assert(offsetof(OverlayText_t, text) == 0x1c, "SFM overlay text offset");
static_assert(offsetof(OverlayText_t, m_flEndTime) == 0x21c, "SFM overlay end time offset");
static_assert(offsetof(OverlayText_t, nextOverlayText) == 0x238, "SFM overlay next pointer offset");

// Keep method names distinct so MSVC does not reorder overloaded slots.
// The diagnostic is retrieved by its own export while the donor retains 004.
class SfmDebugOverlay005
{
public:
    virtual void AddEntityText(int entity, int line, float duration,
                               int r, int g, int b, int a, const char *format, ...)
    {
        char text[1024];
        va_list args;
        va_start(args, format);
        Q_vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        CDebugOverlay::AddEntityTextOverlay(entity, line, duration, r, g, b, a, text);
    }

    virtual void AddBox(const Vector& origin, const Vector& mins, const Vector& maxs,
                        const QAngle& angles, int r, int g, int b, int a, float duration)
    {
        g_DebugOverlay.AddBoxOverlay(origin, mins, maxs, angles, r, g, b, a, duration);
    }

    virtual void AddSphere(const Vector& origin, float radius, int theta, int phi,
                           int r, int g, int b, int a, float duration)
    {
        g_DebugOverlay.AddSphereOverlay(origin, radius, theta, phi, r, g, b, a, duration);
    }

    virtual void AddTriangle(const Vector& first, const Vector& second, const Vector& third,
                             int r, int g, int b, int a, bool noDepthTest, float duration)
    {
        g_DebugOverlay.AddTriangleOverlay(first, second, third, r, g, b, a, noDepthTest, duration);
    }

    virtual void AddOpaqueLine(const Vector& origin, const Vector& dest,
                               int r, int g, int b, bool noDepthTest, float duration)
    {
        g_DebugOverlay.AddLineOverlay(origin, dest, r, g, b, noDepthTest, duration);
    }

    virtual void AddWorldTextAtLine(const Vector& origin, int line, float duration, const char *format, ...)
    {
        char text[1024];
        va_list args;
        va_start(args, format);
        Q_vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        CDebugOverlay::AddTextOverlay(origin, line, duration, text);
    }

    virtual void AddWorldText(const Vector& origin, float duration, const char *format, ...)
    {
        char text[1024];
        va_list args;
        va_start(args, format);
        Q_vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        CDebugOverlay::AddTextOverlay(origin, duration, text);
    }

    virtual void AddScreenText(float x, float y, float duration, int r, int g, int b, int a, const char *text)
    {
        CDebugOverlay::AddScreenTextOverlay(x, y, 0, duration, r, g, b, a, text);
    }

    virtual void AddScreenTextAtLine(float x, float y, int line, float duration,
                                     int r, int g, int b, int a, const char *text)
    {
        CDebugOverlay::AddScreenTextOverlay(x, y, line, duration, r, g, b, a, text);
    }

    virtual void AddSweptBox(const Vector& origin, const Vector& dest, const Vector& mins, const Vector& maxs,
                             const QAngle& angles, int r, int g, int b, int a, float duration)
    {
        g_DebugOverlay.AddSweptBoxOverlay(origin, dest, mins, maxs, angles, r, g, b, a, duration);
    }

    virtual void AddGrid(const Vector& origin)
    {
        g_DebugOverlay.AddGridOverlay(origin);
    }

    virtual void AddCoordinateFrame(const matrix3x4_t& frame, float scale, int colors[3][3])
    {
        g_DebugOverlay.AddCoordFrameOverlay(frame, scale, colors);
    }

    virtual int ScreenPositionFromXY(float x, float y, Vector& screen)
    {
        return g_DebugOverlay.ScreenPosition(x, y, screen);
    }

    virtual int ScreenPositionFromWorld(const Vector& origin, Vector& screen)
    {
        return g_DebugOverlay.ScreenPosition(origin, screen);
    }

    virtual OverlayText_t *GetFirstText()
    {
        return g_DebugOverlay.GetFirst();
    }

    virtual OverlayText_t *GetNextText(OverlayText_t *overlay)
    {
        return g_DebugOverlay.GetNext(overlay);
    }

    virtual void ClearDeadOverlays()
    {
        g_DebugOverlay.ClearDeadOverlays();
    }

    virtual void ClearAllOverlays()
    {
        g_DebugOverlay.ClearAllOverlays();
    }

    virtual void AddIntegerColorText(const Vector& origin, int line, float duration,
                                     int r, int g, int b, int a, const char *format, ...)
    {
        char text[1024];
        va_list args;
        va_start(args, format);
        Q_vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        constexpr float colorScale = 1.0f / 255.0f;
        CDebugOverlay::AddTextOverlay(origin, line, duration,
                                     r * colorScale, g * colorScale, b * colorScale, a * colorScale, text);
    }

    virtual void AddFloatColorText(const Vector& origin, int line, float duration,
                                   float r, float g, float b, float a, const char *format, ...)
    {
        char text[1024];
        va_list args;
        va_start(args, format);
        Q_vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        CDebugOverlay::AddTextOverlay(origin, line, duration, r, g, b, a, text);
    }

    virtual void AddAlphaLine(const Vector& origin, const Vector& dest,
                              int r, int g, int b, int a, bool noDepthTest, float duration)
    {
        g_DebugOverlay.AddLineOverlayAlpha(origin, dest, r, g, b, a, noDepthTest, duration);
    }

    virtual void AddColoredBox(const Vector& origin, const Vector& mins, const Vector& maxs,
                               const QAngle& angles, const Color& face, const Color& edge, float duration)
    {
        g_DebugOverlay.AddBoxOverlay2(origin, mins, maxs, angles, face, edge, duration);
    }

    virtual void PurgeText()
    {
        g_DebugOverlay.PurgeTextOverlays();
    }

    virtual void AddCircle(const Vector& center, float radius, int r, int g, int b,
                           int fillAlpha, int noDepthTest, float duration)
    {
        matrix3x4_t basis;
        AngleMatrix(QAngle(-90.0f, 0.0f, 0.0f), center, basis);
        Vector axisU, axisV;
        MatrixGetColumn(basis, 2, axisU);
        MatrixGetColumn(basis, 1, axisV);

        const Vector first = center + axisU * radius;
        Vector previous = first;
        constexpr int segments = 16;
        constexpr float step = 6.2831853071795864769f / segments;
        for (int segment = 1; segment <= segments; ++segment)
        {
            const float angle = segment * step;
            const Vector current = center + axisU * cosf(angle) * radius + axisV * sinf(angle) * radius;
            CDebugOverlay::AddLineOverlay(previous, current, r, g, b, 255, noDepthTest != 0, duration);
            if (fillAlpha && segment > 1)
                CDebugOverlay::AddTriangleOverlay(first, previous, current, r, g, b, fillAlpha, noDepthTest != 0, duration);
            previous = current;
        }
    }
};

extern "C" __declspec(dllexport) void *SfmDiagnosticDebugOverlay005()
{
    static SfmDebugOverlay005 overlay;
    return &overlay;
}
