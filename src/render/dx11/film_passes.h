#pragma once

// Passes of the film export that the Direct3D 11 renderer does itself, with
// methods the Source materials cannot express. All calls come from the thread
// that renders, between draws, and refer to the current render target. A call
// that returns false has done nothing.
struct SfmOcclusion {
    // World space ray from the eye to the far plane through the center of the
    // first texel, and its change from one texel to the next.
    float ray[3], stepX[3], stepY[3];
    float zNear, zFar;
    float noise[2];
    int horizonSet;             // 0 all directions, 1 even, 2 odd
    float radius, bias, strength;
};

struct SfmFilmPasses {
    // The view that follows only has to leave what occlude() needs.
    virtual bool beginNormals() = 0;
    // Ends that view and writes its ambient occlusion to the current target.
    virtual bool occlude(const SfmOcclusion &how) = 0;
    // Does without the normal view. The current target becomes the mask, which
    // the materials bind as usual. The draws of the picture's opaque part go
    // between beginOpaque and endOpaque, straight after its depth is cleared,
    // and get their own occlusion. The picture has to be drawn again, with a
    // normal view, unless opaqueFinished returns true afterwards.
    virtual bool useMask() = 0;
    virtual bool beginOpaque() = 0;
    virtual void endOpaque(const SfmOcclusion &how) = 0;
    virtual bool opaqueFinished() = 0;
    // The current target holds one sample of the frame. Several are collected
    // before they are added up, so its contents are undefined afterwards.
    virtual bool collect(unsigned index) = 0;
    // Writes the average of the samples collected since index zero.
    virtual bool average() = 0;
    // Frees the surfaces that these passes keep between frames.
    virtual void release() = 0;
protected:
    ~SfmFilmPasses() = default;
};
