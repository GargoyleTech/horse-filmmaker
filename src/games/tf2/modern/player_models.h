#pragma once

#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"

namespace SfmTf
{
    // Class data supplies the server model as well as the client's HWM and
    // disguise variants. Only change the models picked by the TF game DLLs.
    // Existing shots still resolve their original unprefixed model names.
    template <size_t N>
    void UseMountedPlayerModel(char (&name)[N])
    {
        if (Q_strnicmp(name, "models/player/", 14)) return;
        char path[N];
        const int length = V_snprintf(path, sizeof(path), SFM_TF2_MODEL_PREFIX "%s", name + 7);
        if (length <= 0 || length >= int(N) - 1 || !filesystem->FileExists(path, "GAME")) return;
        V_strncpy(name, path, sizeof(name));
    }
}
