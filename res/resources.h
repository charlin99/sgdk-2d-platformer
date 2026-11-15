#include <genesis.h>

#ifndef _RES_RESOURCES_H_
#define _RES_RESOURCES_H_

extern const u8 sfx_jump[2304];
extern const u8 sfx_walk[2560];
extern const u8 sfx_hurt[1536];
extern const u8 sfx_cannon[768];
extern const u8 sfx_coin[2560];
extern const Palette game_palette;
extern const TileSet level_tileset;
extern const MapDefinition level_map;
extern const void* player_spawns[1];
extern const void* slime_spawns[0];
extern const void* checkpoint_spawns[0];
extern const void* cannon_spawns[0];
extern const void* stage1_exits[0];
extern const MapDefinition stage2_map;
extern const void* stage2_players[1];
extern const void* stage2_exits[1];
extern const SpriteDefinition player_sprite;
extern const SpriteDefinition slime;
extern const SpriteDefinition cannonball_sprite;
extern const SpriteDefinition life;
extern const SpriteDefinition checkpoint_flag;
extern const SpriteDefinition checkpoint_pole;
extern const Image title_screen;
extern const Image splash_screen_utfpr;
extern const Image game_over_screen;
extern const Image hud_image;
extern const void* coin_spawns[0];
extern const void* stage2_coins[7];
extern const SpriteDefinition coin_sprite;

#endif // _RES_RESOURCES_H_
