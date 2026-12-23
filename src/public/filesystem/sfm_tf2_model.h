#ifndef SFM_TF2_MODEL_H
#define SFM_TF2_MODEL_H

// Preserve a separate model cache key for the TF2 version of a shared model.
// The filesystem resolves its .mdl and companions from the same archive set.
#define SFM_TF2_MODEL_PREFIX "models/__sfm_tf2/"
#define SFM_TF2_MATERIAL_PREFIX "materials/__sfm_tf2/"

// Private lookup for the modern TF profile. Leave SFM's manifest path alone.
#define SFM_TF2_WEAPON_SCENES "scenes/__sfm_tf2/scenes.image"
#define SFM_TF2_WEAPON_ICONS "scripts/__sfm_tf2/mod_textures.txt"
#define SFM_TF2_WEAPON_SOUNDS "scripts/__sfm_tf2/game_sounds_weapons.txt"
#define SFM_TF2_TAUNT_VO "scripts/__sfm_tf2/game_sounds_vo.txt"
#define SFM_TF2_TAUNT_VO_HANDMADE "scripts/__sfm_tf2/game_sounds_vo_handmade.txt"
#define SFM_TF2_TAUNT_PLAYER "scripts/__sfm_tf2/game_sounds_player.txt"
#define SFM_TF2_TAUNT_WORKSHOP "scripts/__sfm_tf2/game_sounds_taunt_workshop.txt"
#define SFM_TF2_BACKPACK_RES "resource/__sfm_tf2/backpackpanel.res"

#endif
