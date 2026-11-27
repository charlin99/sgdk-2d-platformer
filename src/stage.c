#include "stage.h"
#include "resources.h"
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
static const StageDefinition stages[] = {
    {1, LEVEL_MAP_WIDTH_PIXELS, &level_map, &level_tileset, &level_map_collision,
     player_spawns, COUNT(player_spawns), slime_spawns, COUNT(slime_spawns),
     checkpoint_spawns, COUNT(checkpoint_spawns), cannon_spawns, COUNT(cannon_spawns),
     coin_spawns, COUNT(coin_spawns),
     extra_life_spawns, COUNT(extra_life_spawns),
     stage1_exits, COUNT(stage1_exits)},
    {2, STAGE2_MAP_WIDTH_PIXELS, &stage2_map, &level_tileset, &stage2_map_collision,
     stage2_players, COUNT(stage2_players), stage2_slimes, COUNT(stage2_slimes),
     stage2_checkpoints, COUNT(stage2_checkpoints), stage2_cannons, COUNT(stage2_cannons),
     stage2_coins, COUNT(stage2_coins),
     stage2_extra_lives, COUNT(stage2_extra_lives),
     stage2_exits, COUNT(stage2_exits)},
    {3, STAGE3_MAP_WIDTH_PIXELS, &stage3_map, &level_tileset, &stage3_map_collision,
     stage3_players, COUNT(stage3_players), stage3_slimes, COUNT(stage3_slimes),
     stage3_checkpoints, COUNT(stage3_checkpoints), stage3_cannons, COUNT(stage3_cannons),
     stage3_coins, COUNT(stage3_coins),
     stage3_extra_lives, COUNT(stage3_extra_lives),
     stage3_exits, COUNT(stage3_exits)}
};
const StageDefinition *current_stage = &stages[0];
const StageDefinition *STAGE_find(u16 id)
{
    for (u16 i = 0; i < COUNT(stages); i++) if (stages[i].id == id) return &stages[i];
    return NULL;
}
u16 STAGE_camera_limit(void) { return current_stage->width > 320 ? current_stage->width - 320 : 0; }
u16 STAGE_camera_at(u16 x)
{
    u16 camera = (x / 320) * 320;
    return camera > STAGE_camera_limit() ? STAGE_camera_limit() : camera;
}
u16 STAGE_exit_at(s32 x, s32 y, u16 width, u16 height)
{
    for (u16 i = 0; i < current_stage->exit_count; i++) {
        const StageExit *exit = current_stage->exits[i];
        if (exit->width && exit->height && x + width > exit->x && x < (s32)exit->x + exit->width &&
            y + height > exit->y && y < (s32)exit->y + exit->height) return i + 1;
    }
    return 0;
}
