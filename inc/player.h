#ifndef _PLAYER_H_
#define _PLAYER_H_

#include <genesis.h>

// --- Constantes de Configuração do Personagem ---
#define PLAYER_WIDTH        16
#define PLAYER_HEIGHT       16
#define PLAYER_H_SPEED      1           // Pixels por frame
#define PLAYER_RUN_SPEED    FIX16(1.75) // Pixels por frame, em media
#define PLAYER_JUMP_FORCE   FIX16(-3.0)
// Early release: about 24 px of rise instead of 32 px (one 8 px tile less).
#define PLAYER_JUMP_RELEASE_GRAVITY FIX16(0.24)
#define GRAVITY             FIX16(0.2)
#define PLAYER_APEX_GRAVITY FIX16(0.1)
#define PLAYER_APEX_SPEED   FIX16(0.5)
#define MAX_FALL_SPEED      FIX16(5.0)
#define PLAYER_JUMP_COUNT   1

// Field order matches player_spawns in resources.res.
typedef struct
{
    s16 x;
    s16 y;
} PlayerSpawn;

// --- Constantes de Áudio ---

// --- Variáveis Globais (Expostas para outros arquivos) ---
extern Sprite *player;
extern u16 player_x;
extern u16 player_y;
extern fix16 player_vy;
extern bool player_on_ground;
extern u8 player_jumps;
extern u16 player_current_anim;
extern u8 player_hurt_timer;
extern u8 player_invincible_timer;
#define PLAYER_STARTING_LIVES 3
extern u8 player_lives;
extern u8 player_health;
extern u16 player_spawn_x;
extern u16 player_spawn_y;

// --- Mapas Externos ---
extern Map *bga;
extern u16 camera_x;

// --- Assinaturas das Funções ---
void PLAYER_init();
void PLAYER_reset_at_spawn();
bool PLAYER_set_initial_spawn();
void PLAYER_clear_sprite();
void PLAYER_handle_input();
void PLAYER_update();
void PLAYER_update_anim();
void PLAYER_set_animation_paused(bool paused);
void PLAYER_try_jump();
void PLAYER_handle_joy(u16 changed, u16 state);
void PLAYER_take_damage(s16 enemy_x);
void PLAYER_die();

// --- Funções de Checagem de Bloco ---
bool is_hard_solid_at(u16 x, u16 y);
bool is_platform_at(u16 x, u16 y);
bool is_spike_at(u16 x, u16 y);
bool is_spike_floor_at(u16 x, u16 y);
bool is_spike_wall_at(u16 x, u16 y);
bool is_spike_ceiling_at(u16 x, u16 y);

#endif // _PLAYER_H_
