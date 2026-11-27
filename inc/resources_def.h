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
// Jogador e coletas usam PSG; apenas o canhao permanece em PCM/XGM.
#define SFX_CANNON_ID   67

// Colisoes sao configuradas em res/tileset.tsx, propriedade collision.

// Constantes de HUD
#define HUD_TIMER 120
#define HUD_HEIGHT_TILES 3

#endif // _RESOURCES_DEF_H_
