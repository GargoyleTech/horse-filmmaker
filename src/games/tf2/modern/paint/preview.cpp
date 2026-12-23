#include "cbase.h"
#include "c_tf_player.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "preview.h"
#include "sfm_weapon_paint.h"

namespace SfmTf
{
namespace Paint
{
Preview::Preview(vgui::Panel *parent) : BaseClass(parent, "PaintedWeapon")
{
    SetVisible(false);
    SetMouseInputEnabled(false);
    SetKeyBoardInputEnabled(false);
    SetPaintBorderEnabled(false);
    SetPaintBackgroundEnabled(false);
    SetLookAtCamera(false);
    SetCameraFOV(54); // resource/ui/econ/itemmodelpanel.res
}

void Preview::assign(const ItemView *item)
{
    SetVisible(false);
    path[0] = 0;
    if (!item || item->paint.kit < 0) return;
    const auto &paint = item->paint;
    auto *player = C_TFPlayer::GetLocalTFPlayer();
    bool blue = player && player->GetTeamNumber() == TF_TEAM_BLUE;
    finish = {paint.kit, paint.item, wearCategory(paint.wear), patternSeed(paint.seed), blue};
    skin = blue ? item->blueSkin : item->redSkin;
    const char *model = item->model;
    // The backpack also displays other classes' weapons. Their model
    // path is empty in the active class view, but their slot remains locked.
    ItemView other{};
    for (int cls = 1; !*model && cls < TF_CLASS_COUNT_ALL; ++cls)
        if (ViewDefinition(item->definition, cls, other) && *other.model)
            model = other.model;
    if (!*model && paint.item == 9536) model = "models/items/paintkit_tool.mdl";
    if (V_strnicmp(model, "models/", 7)) return;
    V_snprintf(path, sizeof(path), SFM_TF2_MODEL_PREFIX "%s", model + 7);
    loaded = false;
}

bool Preview::ready()
{
    if (!path[0] || !resolve(finish, filesystem, materials, Usage::Preview)) return false;
    if (loaded) return true;

    MDLCACHE_CRITICAL_SECTION();
    if (!filesystem->FileExists(path, "GAME")) { path[0] = 0; return false; }
    MDLHandle_t handle = g_pMDLCache->FindMDL(path);
    if (handle == MDLHANDLE_INVALID) { path[0] = 0; return false; }
    auto *header = g_pMDLCache->GetStudioHdr(handle);
    bool valid = header && !g_pMDLCache->IsErrorModel(handle) &&
        header->numbones > 0 && header->numbones <= MAXSTUDIOBONES;
    if (valid) SetMDL(handle);
    g_pMDLCache->Release(handle);
    if (!valid) { path[0] = 0; return false; }
    SetSkin(skin);
    matrix3x4a_t bones[MAXSTUDIOBONES];
    m_RootMDL.m_MDL.SetUpBones(m_RootMDL.m_MDLToWorld, MAXSTUDIOBONES, bones);
    matrix3x4_t camera;
    if (!GetAttachment("icon_camera", camera)) { path[0] = 0; return false; }
    Vector position;
    QAngle angles;
    MatrixAngles(camera, angles, position);
    SetCameraOffset(vec3_origin);
    SetCameraPositionAndAngles(position, angles);
    loaded = true;
    return true;
}

void Preview::Paint()
{
    if (!loaded) return;
    const auto *entry = resolve(finish, filesystem, materials, Usage::Preview);
    if (!entry) return;
    SetBackgroundColor(GetParent()->GetBgColor());
    Draw paint(m_RootMDL.m_MDL.GetMDL(), skin, *entry);
    BaseClass::Paint();
}
}
}
