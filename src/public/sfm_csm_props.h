#pragma once

// Additional IClientRenderable::GetRenderFlags bit for static props only.
// Keeps the shared IClientLeafSystem interface layout unchanged.
enum { SFM_RENDERFLAGS_DISABLE_SHADOW_DEPTH = 1 << 3 };
