#pragma once

#include <cstdint>

namespace ifm_camera {

// Values read by IFM 0x1027ac10. The owner of these controls lives in the
// editor. This record represents their values, independently of its ABI.
struct EngineViewControls {
    std::int32_t element_handle;   // +0x468
    std::int32_t gate;             // +0x47c
    std::int32_t origin_mode;      // +0x480
    std::int32_t angles_mode;      // +0x484
    std::int32_t fov_mode;         // +0x488
    std::int32_t fourth_mode;      // +0x48c
    std::uint8_t flags;            // +0x6cc
};

// Stock looks up the controlling element, then looks up the handle at its
// +0xb8. Separate operations let the caller use its own DataModel ABI.
template<class CameraAccess>
bool SetupEngineView(const EngineViewControls* controls, CameraAccess& access,
                     float* origin, float* angles, float& fov) {
    if (!controls || (controls->flags & 4)) return false;
    if (!controls->gate && controls->origin_mode != 2 &&
        controls->angles_mode != 2 && controls->fov_mode != 2 &&
        controls->fourth_mode != 2) return false;

    auto* element = access.ResolveElement(controls->element_handle);
    if (!element) return false;
    auto* camera = access.ResolveElement(access.CameraHandle(element));
    if (!camera) return false;

    bool supplied = false;
    if (controls->fov_mode == 0) {
        fov = access.GetFov(camera);
        supplied = true;
    }
    float matrix[12];
    access.GetWorldMatrix(camera, matrix);
    if (controls->origin_mode == 0) {
        origin[0] = matrix[3];
        origin[1] = matrix[7];
        origin[2] = matrix[11];
        supplied = true;
    }
    if (controls->angles_mode == 0) {
        access.MatrixAngles(matrix, angles);
        supplied = true;
    }
    return supplied;
}

}  // namespace ifm_camera
