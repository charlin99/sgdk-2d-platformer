#include "stage.h"
#include "psg_sfx.h"
#include "resources_def.h"
#include "player.h"
#include <resources.h>
#include <game.h>

Sprite *player;
u16 player_x = 0;
u16 player_y = 0;
fix16 player_vy = FIX16(0);
bool player_on_ground = FALSE;
u8 player_jumps = 0;
u16 player_current_anim = -1;
u8 player_hurt_timer = 0;
u8 player_invincible_timer = 0;

u8 player_lives = PLAYER_STARTING_LIVES;
u8 player_health = 2;
u16 player_spawn_x = 0;
u16 player_spawn_y = 0;

static bool jump_active = FALSE;
static bool jump_released = FALSE;
static s8 knockback_direction = 0;
static fix16 run_remainder = 0;

static u8 walk_sfx_timer = 0;

// --- Funções do Jogador ---
void PLAYER_init()
{
    player = SPR_addSprite(&player_sprite, player_x - camera_x, player_y + LEVEL_SCREEN_Y, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    player_current_anim = (u16) -1;
}

void PLAYER_reset_at_spawn()
{
    player_x = player_spawn_x;
    player_y = player_spawn_y;
    player_vy = FIX16(0);
    player_jumps = 0;
    jump_active = FALSE;
    jump_released = FALSE;
    player_hurt_timer = 0;
    player_invincible_timer = 0;
    player_on_ground = FALSE;
    player_health = 2;
    player_current_anim = (u16) -1;
    knockback_direction = 0;
    run_remainder = 0;
}

bool PLAYER_set_initial_spawn()
{
    const u16 count = current_stage->player_count;
    if (count != 1) return FALSE;

    const PlayerSpawn *spawn = (const PlayerSpawn*)current_stage->players[0];
    // Spawns marks the player's top-left corner. Starting in the air is allowed.
    if (spawn->x < 0 || spawn->y < 0 ||
        (u32)spawn->x + PLAYER_WIDTH > (u32)current_stage->width ||
        (u32)spawn->y + PLAYER_HEIGHT > LEVEL_VIEW_HEIGHT) return FALSE;

    // Check every occupied tile, including hazards at the body's edges.
    for (u16 y = spawn->y / 8; y <= (spawn->y + PLAYER_HEIGHT - 1) / 8; y++)
    {
        for (u16 x = spawn->x / 8; x <= (spawn->x + PLAYER_WIDTH - 1) / 8; x++)
        {
            if (is_hard_solid_at(x * 8, y * 8) || is_spike_at(x * 8, y * 8)) return FALSE;
        }
    }

    player_spawn_x = spawn->x;
    player_spawn_y = spawn->y;
    PLAYER_reset_at_spawn();
    return TRUE;
}

void PLAYER_clear_sprite()
{
    walk_sfx_timer = 0;
    player = NULL;
}

/* Collision is exported from Tiled; graphics optimization cannot change it. */
static u8 collision_at(u16 x, u16 y)
{
    const CollisionMap *map = current_stage->collision;
    u16 tx = x / 8, ty = y / 8;
    if (tx >= map->width || ty >= map->height) return COLLISION_NONE;
    return map->cells[(u32)ty * map->width + tx];
}

bool is_hard_solid_at(u16 x, u16 y)
{
    if (x >= current_stage->width) return TRUE;
    if (y >= LEVEL_VIEW_HEIGHT) return FALSE;
    return collision_at(x, y) == COLLISION_SOLID;
}

bool is_platform_at(u16 x, u16 y)
{
    if (y >= LEVEL_VIEW_HEIGHT) return FALSE;
    return collision_at(x, y) == COLLISION_ONE_WAY;
}

bool is_spike_at(u16 x, u16 y)
{
    if (y >= LEVEL_VIEW_HEIGHT) return FALSE;
    u8 kind = collision_at(x, y);
    return kind == COLLISION_SPIKE_FLOOR || kind == COLLISION_SPIKE_WALL || kind == COLLISION_SPIKE_CEILING;
}

bool is_spike_floor_at(u16 x, u16 y)
{
    return y < LEVEL_VIEW_HEIGHT && collision_at(x, y) == COLLISION_SPIKE_FLOOR;
}

bool is_spike_wall_at(u16 x, u16 y)
{
    return y < LEVEL_VIEW_HEIGHT && collision_at(x, y) == COLLISION_SPIKE_WALL;
}

bool is_spike_ceiling_at(u16 x, u16 y)
{
    return y < LEVEL_VIEW_HEIGHT && collision_at(x, y) == COLLISION_SPIKE_CEILING;
}

void PLAYER_handle_input()
{
    if (player_hurt_timer > 0)
    {
        run_remainder = 0;
        return;
    }

    u16 value = JOY_readJoypad(JOY_1);

    u16 h_speed = PLAYER_H_SPEED;
    if ((value & BUTTON_A) && (value & (BUTTON_LEFT | BUTTON_RIGHT)))
    {
        run_remainder += PLAYER_RUN_SPEED;
        h_speed = F16_toInt(run_remainder);
        run_remainder -= FIX16(h_speed);
    }
    else
    {
        run_remainder = 0;
    }

    u16 check_y_top = player_y + 2;
    u16 check_y_center = player_y + (PLAYER_HEIGHT / 2);
    u16 check_y_bottom = player_y + PLAYER_HEIGHT - 3;

    if (value & BUTTON_LEFT)
    {
        if (player_x >= h_speed)
        {
            u16 next_x = player_x - h_speed;
            if (!is_hard_solid_at(next_x, check_y_top) && !is_hard_solid_at(next_x, check_y_center) && !is_hard_solid_at(next_x, check_y_bottom))
            {
                player_x -= h_speed;
            }
        }
        SPR_setHFlip(player, TRUE);
    }
    else if (value & BUTTON_RIGHT)
    {
        u16 next_x = player_x + PLAYER_WIDTH - 1 + h_speed;
        if (!is_hard_solid_at(next_x, check_y_top) && !is_hard_solid_at(next_x, check_y_center) && !is_hard_solid_at(next_x, check_y_bottom))
        {
            player_x += h_speed;
        }
        SPR_setHFlip(player, FALSE);
    }
}

void PLAYER_update()
{
    if (player_hurt_timer > 0)
    {
        player_hurt_timer--;
        u16 check_y_top = player_y + 2;
        u16 check_y_center = player_y + (PLAYER_HEIGHT / 2);
        u16 check_y_bottom = player_y + PLAYER_HEIGHT - 3;
        if (knockback_direction < 0) // Sendo arrastado para a esquerda
        {
            u16 next_x = player_x - 2; // Arrastando 2 pixels por frame
            if (!is_hard_solid_at(next_x, check_y_top) && 
                !is_hard_solid_at(next_x, check_y_center) && 
                !is_hard_solid_at(next_x, check_y_bottom))
            {
                player_x -= 2;
            }
        }
        else if (knockback_direction > 0) // Sendo arrastado para a direita
        {
            u16 next_x = player_x + PLAYER_WIDTH - 1 + 2;
            if (!is_hard_solid_at(next_x, check_y_top) && 
                !is_hard_solid_at(next_x, check_y_center) && 
                !is_hard_solid_at(next_x, check_y_bottom))
            {
                player_x += 2;
            }
        }

        if (knockback_direction == 0)
        {
            player_vy = FIX16(2.5);
        }
        else
        {
            player_vy += GRAVITY; 
            if (player_vy > MAX_FALL_SPEED) player_vy = MAX_FALL_SPEED;
        }
    }
    else
    {
        fix16 gravity = GRAVITY;
        if (jump_active && !(JOY_readJoypad(JOY_1) & BUTTON_B))
            jump_released = TRUE;
        if (!player_on_ground && player_vy >= -PLAYER_APEX_SPEED)
        {
            // Suaviza o topo; na descida, a gravidade cresce ate o valor original.
            gravity = PLAYER_APEX_GRAVITY;
            if (player_vy > 0) gravity += player_vy / 4;
            if (gravity > GRAVITY) gravity = GRAVITY;
        }
        // Releasing B increases gravity until the apex; re-pressing cannot undo it.
        if (jump_active && jump_released && player_vy < 0)
            gravity = PLAYER_JUMP_RELEASE_GRAVITY;
        player_vy += gravity;
        if (player_vy > MAX_FALL_SPEED) player_vy = MAX_FALL_SPEED;
    }

    // --- PASSO 2: MOVIMENTO E COLISÃO VERTICAL ---
    s16 move_y = F16_toInt(player_vy);

    u16 check_x_left = player_x + 2;
    u16 check_x_center = player_x + (PLAYER_WIDTH / 2);
    u16 check_x_right = player_x + PLAYER_WIDTH - 2;

    if (move_y > 0) // Caindo
    {
        for (int i = 0; i < move_y; i++)
        {
            u16 old_feet_y = player_y + PLAYER_HEIGHT;

            player_y++;
            u16 feet_y = player_y + PLAYER_HEIGHT;
            
            if (is_hard_solid_at(check_x_left, feet_y - 1) || 
                is_hard_solid_at(check_x_center, feet_y - 1) || 
                is_hard_solid_at(check_x_right, feet_y - 1))
            {
                player_y--;
                player_vy = FIX16(0);
                break;
            }
            else if (is_platform_at(check_x_left, feet_y - 1) || 
                     is_platform_at(check_x_center, feet_y - 1) || 
                     is_platform_at(check_x_right, feet_y - 1))
            {
                u16 tile_top_y = ((feet_y - 1) / 8) * 8;

                if (player_vy > 0 && old_feet_y <= tile_top_y && !(JOY_readJoypad(JOY_1) & BUTTON_DOWN))
                {
                    player_y = tile_top_y - PLAYER_HEIGHT;
                    player_vy = FIX16(0);
                    break;
                }
            }
        }
    }
    else if (move_y < 0) // Subindo
    {
        s16 abs_move_y = -move_y;
        for (int i = 0; i < abs_move_y; i++)
        {
            if (player_y == 0)
            {
                player_vy = FIX16(0);
                break;
            }
            player_y--;
            u16 head_y = player_y;
            
            if (is_hard_solid_at(check_x_left, head_y) || 
                is_hard_solid_at(check_x_center, head_y) || 
                
                is_hard_solid_at(check_x_right, head_y))
            {
                player_y++;
                player_vy = FIX16(0);
                break;
            }
        }
    }

    if (player_vy >= 0) jump_active = FALSE;

    // --- PASSO 3: VERIFICAÇÃO DE ESTADO ON_GROUND ---
    u16 feet_y_check = player_y + PLAYER_HEIGHT;
    u16 spike_y_check = feet_y_check - 4;
    u16 head_y_check = player_y + 2;
    u16 body_y_center = player_y + (PLAYER_HEIGHT / 2);
    
    bool on_hard_floor = is_hard_solid_at(check_x_left, feet_y_check) || 
                         is_hard_solid_at(check_x_center, feet_y_check) || 
                         is_hard_solid_at(check_x_right, feet_y_check);
                         
    bool on_platform = is_platform_at(check_x_left, feet_y_check) || 
                       is_platform_at(check_x_center, feet_y_check) || 
                       is_platform_at(check_x_right, feet_y_check);

    bool on_spike = is_spike_at(check_x_left, spike_y_check) || 
                    is_spike_at(check_x_center, spike_y_check) || 
                    is_spike_at(check_x_right, spike_y_check) ||
                    is_spike_at(check_x_left, feet_y_check - 1) ||
                    is_spike_at(check_x_right, feet_y_check - 1) ||
                    is_spike_at(check_x_center, head_y_check) ||
                    is_spike_at(check_x_left, body_y_center) ||
                    is_spike_at(check_x_right, body_y_center);

    if (on_spike)
    {
        if (player_hurt_timer == 0 && player_invincible_timer == 0)
        {
            bool hit_ceiling_spike = is_spike_ceiling_at(check_x_center, player_y + 2);

            u16 body_y_center = player_y + (PLAYER_HEIGHT / 2);
            bool hit_wall_spike = is_spike_wall_at(check_x_left, body_y_center) || is_spike_wall_at(check_x_right, body_y_center);

            if (hit_ceiling_spike)
            {
                if (player_health > 1)
                {
                    player_health--;
                    PLAYER_take_damage(-999);
                    player_y += 4;
                    player_vy = FIX16(4.0);
                }
                else
                {
                    PLAYER_die();
                    return;
                }
            }
            else if (hit_wall_spike)
            {
                if (player_health > 1)
                {
                    player_health--;
                    if (is_spike_wall_at(check_x_left, body_y_center))
                    {
                        PLAYER_take_damage(player_x - 32);
                    }
                    else
                    {
                        PLAYER_take_damage(player_x + 32);
                    }
                }
                else
                {
                    PLAYER_die();
                    return;
                }
            }
            else
            {
                if (player_health > 1)
                {
                    player_health--;
                
                    if ((player->attribut & TILE_ATTR_HFLIP_MASK) == 0)
                    {
                        PLAYER_take_damage(player_x + 32); 
                    }
                    else
                    {
                        PLAYER_take_damage(player_x - 32); 
                    } 
                }
                else
                {
                    PLAYER_die();
                    return;
                }
            }
        }
    }

    if ((player_vy >= 0) && (on_hard_floor || on_platform))
    {
        if (!player_on_ground)
        {
            player_on_ground = TRUE;
            player_jumps = 0;
        }
    }
    else
    {
        if (player_hurt_timer == 0)
        {
            player_on_ground = FALSE;
            if (player_jumps == 0)
            {
                player_jumps = 1;
            }
        }
    }

    if (player_invincible_timer > 0)
    {
        player_invincible_timer--;

        if (player_invincible_timer & 1)
        {
            SPR_setVisibility(player, HIDDEN);
        }
        else
        {
            SPR_setVisibility(player, VISIBLE);
        }
    }
    else
    {
        SPR_setVisibility(player, VISIBLE);
    }
    
    if (player_y > LEVEL_VIEW_HEIGHT + 16)
    {
        player_health = 1;
        PLAYER_die();
        return;
    }

    // --- PASSO 4: ATUALIZAR O SPRITE NA TELA (Respeitando o sistema de salas) ---
    SPR_setPosition(player, player_x - camera_x, player_y + LEVEL_SCREEN_Y);
}

void PLAYER_try_jump()
{
    if (player_jumps < PLAYER_JUMP_COUNT)
    {
        PSGSFX_play(PSG_SFX_JUMP);
        player_vy = PLAYER_JUMP_FORCE;
        jump_active = TRUE;
        jump_released = FALSE;
        player_on_ground = FALSE;
        player_jumps++;
    }
}

void PLAYER_update_anim()
{
    u16 new_anim = player_current_anim;
    if (walk_sfx_timer) walk_sfx_timer--;

    if (player_on_ground)
    {
        u16 value = JOY_readJoypad(JOY_1);
        if ((value & BUTTON_LEFT) || (value & BUTTON_RIGHT))
        {
            if (walk_sfx_timer == 0 && player_hurt_timer == 0)
            {
                PSGSFX_play(PSG_SFX_STEP);
                walk_sfx_timer = SYS_isPAL() ? 12 : 15;
            }
            if (player_health == 2) new_anim = ANIM_WALK;
            else new_anim = ANIM_WALK_ALT;

        }
        else
        {
            if (player_health == 2) new_anim = ANIM_IDLE;
            else new_anim = ANIM_IDLE_ALT;
        }
    }
    else
    {
        if (player_vy < 0)
        {
            if (player_health == 2) new_anim =  ANIM_JUMP;
            else new_anim = ANIM_JUMP_ALT;
        }
        else if (player_vy > 60)
        {
            if (player_health == 2) new_anim =  ANIM_FALL;
            else new_anim = ANIM_FALL_ALT;
        }
    }

    if (new_anim != player_current_anim)
    {
        player_current_anim = new_anim;
        SPR_setAnim(player, player_current_anim);
    }
}

void PLAYER_set_animation_paused(bool paused)
{
    if (paused) walk_sfx_timer = 0;
    if (player != NULL)
    {
        SPR_setAutoAnimation(player, !paused);
    }
}

void PLAYER_handle_joy(u16 changed, u16 state)
{
    if (jump_active && (changed & BUTTON_B) && !(state & BUTTON_B))
        jump_released = TRUE;

    if (changed & state & BUTTON_B)
    {
        if (state & BUTTON_DOWN)
        {
            if (player_on_ground)
            {
                u16 check_x_left = player_x + 2;
                u16 check_x_center = player_x + (PLAYER_WIDTH / 2);
                u16 check_x_right = player_x + PLAYER_WIDTH - 2;
                u16 feet_y = player_y + PLAYER_HEIGHT;
                
                if (is_platform_at(check_x_left, feet_y) || 
                    is_platform_at(check_x_center, feet_y) || 
                    is_platform_at(check_x_right, feet_y))
                {
                    player_y += 2;
                    player_on_ground = FALSE;
                }
            }
        }
        else
        {
            PLAYER_try_jump();
        }
    }
}

void PLAYER_take_damage(s16 enemy_x)
{
    jump_active = FALSE;
    walk_sfx_timer = 0;
    player_hurt_timer = 20;
    player_invincible_timer = 120;
    player_on_ground = FALSE;

    PSGSFX_play(PSG_SFX_HURT);

    if (enemy_x == -999)
    {
        player_vy = FIX16(3.0); 
        knockback_direction = 0; 
    }
    else
    {
        player_vy = FIX16(-1.8);


        if (player_x + (PLAYER_WIDTH / 2) < enemy_x)
        {
            knockback_direction = -1;
            SPR_setHFlip(player, FALSE);
        }
        else
        {
            knockback_direction = 1;
            SPR_setHFlip(player, TRUE);
        }
    }
}

void PLAYER_die()
{
    if (GAME_is_life_screen_active()) return;

    if (player_lives > 0)
    {
        player_lives--;
    }

    if (player_lives > 0)
    {
        GAME_show_life_screen();
    }
    else
    {
        GAME_trigger_gameover();
    }
}
