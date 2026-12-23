#pragma once

#include "animation_datamodel.h"

// Caller-driven, deliberately restricted channel application. All elements and
// attributes belong to the donor DataModel and must outlive this call. This is
// not a scheduler and does not discover clips or convert global time.
namespace sfm_anim_resume {
inline bool ApplyVectorChannel(CDmElement* channel, std::int32_t localTicks) {
    using namespace sfm_animation_vector;
    if (!ElementType(channel, "DmeChannel") ||
        !HasType(channel, "toElement", AT_ELEMENT) ||
        !HasType(channel, "toAttribute", AT_STRING) ||
        !HasType(channel, "toIndex", AT_INT)) return false;
    CDmElement* target = channel->GetValueElement<CDmElement>("toElement");
    const char* name = channel->GetValueString("toAttribute");
    if (!target || !name || !*name) return false;
    CDmAttribute* attribute = target->GetAttribute(name);
    if (!attribute) return false;
    const bool arrayTarget = attribute->GetType() == AT_VECTOR3_ARRAY;
    if (!arrayTarget && attribute->GetType() != AT_VECTOR3) return false;
    const int index = channel->GetValue<int>("toIndex");
    if (arrayTarget) {
        CDmrArrayConst<Vector> array(attribute);
        if (index < 0 || index >= array.Count()) return false;
    }
    Vec3 value{};
    if (!EvaluateChannel(channel, localTicks, value)) return false;
    const Vector output(value.x, value.y, value.z);
    // Stock layer writer 0x10578fe0 ignores toIndex for scalar attributes.
    // Its array branch at 0x10579017 forwards the requested index.
    if (arrayTarget) {
        CDmrArray<Vector> array(attribute);
        array.Set(index, output);
    } else {
        attribute->SetValue(AT_VECTOR3, &output);
    }
    return true;
}
}
