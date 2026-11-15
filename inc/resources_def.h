#ifndef _RESOURCES_DEF_H_
#define _RESOURCES_DEF_H_

// Constantes de animação
#define ANIM_IDLE   0
#define ANIM_IDLE_ALT 1
#define ANIM_WALK   2
#define ANIM_WALK_ALT 3
#define ANIM_JUMP   4
#define ANIM_JUMP_ALT 5
#define ANIM_FALL   6
#define ANIM_FALL_ALT 7

// Constantes de som
#define SFX_JUMP_ID     64
#define SFX_WALK_ID     65
#define SFX_HURT_ID     66
#define SFX_CANNON_ID   67
#define SFX_COIN_ID     68

// IDs do tileset otimizado pelo rescomp (nao sao os GIDs do Tiled).
// Ao editar tileset.png, confira a deduplicacao, inclusive de tiles espelhados.
#define TILE_INDEX_PLATFORM 2
#define TILE_INDEX_SPIKE_FLOOR 3
#define TILE_INDEX_SPIKE_CEILING 4
#define TILE_INDEX_SPIKE_WALL 5
#define TILE_INDEX_GRASS_1 12
#define TILE_INDEX_GRASS_2 13

// Tile 63 no Tiled -> indice 26 apos deduplicacao; 24 e 25 sao cenario.
#define TILE_INDEX_CHECKPOINT_SPAWN 26

// Constantes de HUD
#define HUD_TIMER 120
#define HUD_HEIGHT_TILES 3

#endif // _RESOURCES_DEF_H_
