#include <genesis.h>

#ifndef _RES_RESOURCES_H_
#define _RES_RESOURCES_H_

extern const u8 sfx_cannon[768];
extern const u8 music_title[7424];
extern const u8 music_stage1[9472];
extern const u8 music_stage2[13056];
extern const u8 music_stage3[9984];
extern const Palette game_palette;
extern const TileSet level_tileset;
extern const MapDefinition level_map;
extern const void* player_spawns[1];
extern const void* slime_spawns[3];
extern const void* checkpoint_spawns[1];
extern const void* cannon_spawns[0];
extern const void* stage1_exits[1];
extern const MapDefinition stage2_map;
extern const void* stage2_players[1];
extern const void* stage2_slimes[9];
extern const void* stage2_checkpoints[1];
extern const void* stage2_cannons[0];
extern const void* stage2_extra_lives[1];
extern const void* stage2_exits[1];
extern const SpriteDefinition player_sprite;
extern const SpriteDefinition slime;
extern const SpriteDefinition cannonball_sprite;
extern const void* extra_life_spawns[0];
extern const SpriteDefinition life;
extern const SpriteDefinition checkpoint_flag;
extern const SpriteDefinition checkpoint_pole;
extern const Image title_screen;
extern const Image splash_screen_utfpr;
extern const Image game_over_screen;
extern const Image hud_image;
extern const void* coin_spawns[27];
extern const void* stage2_coins[49];
extern const SpriteDefinition coin_sprite;
extern const MapDefinition stage3_map;
extern const void* stage3_players[1];
extern const void* stage3_slimes[3];
extern const void* stage3_checkpoints[1];
extern const void* stage3_cannons[7];
extern const void* stage3_extra_lives[0];
extern const void* stage3_exits[1];
extern const void* stage3_coins[16];

#endif // _RES_RESOURCES_H_
