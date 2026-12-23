#pragma once

class C_BaseAnimating;
class C_BaseViewModel;
struct RenderableInstance_t;

namespace SfmTf
{
    void DrawWeapon(C_BaseViewModel *hands, int flags, const RenderableInstance_t &instance);
    const char *DrinkParticle(C_BaseViewModel *hands);
    int WeaponAttachmentIndex(C_BaseViewModel *hands, const char *name);
    C_BaseAnimating *WeaponAttachmentOwner(C_BaseViewModel *hands, int &index);
}
