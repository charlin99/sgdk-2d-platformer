#include "stage.h"
#include "game.h"
#include "enemy.h"
#include "resources.h"

extern u16 camera_x;

#define SLIME_DEATH_FRAMES 24

Enemy enemies[MAX_ENEMIES];

void ENEMY_init()
{
    for(int i = 0; i < MAX_ENEMIES; i++)
    {
        enemies[i].active = FALSE;
        enemies[i].death_timer = 0;
        enemies[i].sprite = NULL;
    }
}

void ENEMY_add(const SlimeSpawn* spawn)
{
    s16 range = spawn->patrolRange > 0 ? spawn->patrolRange : 0;
    s32 min_x = (s32)spawn->x - range;
    s32 max_x = (s32)spawn->x + range;
    s32 map_right = (s32)current_stage->width - 16;

    for(int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active)
        {
            enemies[i].x = spawn->x;
            enemies[i].y = spawn->y;
            enemies[i].min_x = min_x < 0 ? 0 : min_x;
            enemies[i].max_x = max_x > map_right ? map_right : max_x;
            enemies[i].speed = spawn->speed > 0 ? spawn->speed : 0;
            enemies[i].vel_x = enemies[i].speed;
            enemies[i].move_delay = spawn->moveDelay > 0 ? spawn->moveDelay : 1;
            enemies[i].move_timer = enemies[i].move_delay;
            enemies[i].death_timer = 0;

            enemies[i].sprite = SPR_addSprite(&slime, enemies[i].x - camera_x, enemies[i].y + LEVEL_SCREEN_Y, TILE_ATTR(PAL0, TRUE, FALSE, TRUE));
            if (enemies[i].sprite == NULL) return;
            enemies[i].active = TRUE;
            SPR_setAnim(enemies[i].sprite, 0);
            return;
        }
    }
}

void ENEMY_update_all()
{
    for(int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active)
        {
            if (enemies[i].death_timer > 0)
            {
                Enemy *enemy = &enemies[i];
                enemy->death_timer--;
                if (enemy->death_timer == 0)
                {
                    ENEMY_remove(i);
                    continue;
                }

                // Shake around the original position; blink faster near the end.
                s16 screen_x = enemy->x - camera_x;
                s16 shake = (enemy->death_timer / 3) % 2 ? 1 : -1;
                bool visible = screen_x >= -32 && screen_x <= SCREEN_WIDTH &&
                               (enemy->death_timer > 16 || (enemy->death_timer / 2) % 2);
                SPR_setVisibility(enemy->sprite, visible ? VISIBLE : HIDDEN);
                SPR_setPosition(enemy->sprite, screen_x + shake, enemy->y + LEVEL_SCREEN_Y);
                continue;
            }
            enemies[i].move_timer--;

            if (enemies[i].move_timer <= 0)
            {
                enemies[i].move_timer = enemies[i].move_delay;
                s32 next_x = (s32)enemies[i].x + enemies[i].vel_x;

                if (next_x <= enemies[i].min_x) {
                    enemies[i].x = enemies[i].min_x;
                    enemies[i].vel_x = enemies[i].speed;
                    SPR_setHFlip(enemies[i].sprite, TRUE);
                }
                else if (next_x >= enemies[i].max_x) {
                    enemies[i].x = enemies[i].max_x;
                    enemies[i].vel_x = -enemies[i].speed;
                    SPR_setHFlip(enemies[i].sprite, FALSE);
                }
                else {
                    enemies[i].x = next_x;
                }
            }

            s16 screen_x = enemies[i].x - camera_x;

            if (screen_x < -32 || screen_x > 320) {
                SPR_setVisibility(enemies[i].sprite, HIDDEN);
            } else {
                SPR_setVisibility(enemies[i].sprite, VISIBLE);
                SPR_setPosition(enemies[i].sprite, screen_x, enemies[i].y + LEVEL_SCREEN_Y);
            }
        }
    }
}

void ENEMY_clear()
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].sprite != NULL)
        {
            SPR_releaseSprite(enemies[i].sprite);
        }

        enemies[i].active = FALSE;
        enemies[i].death_timer = 0;
        enemies[i].sprite = NULL;
    }
}

void ENEMY_set_animations_paused(bool paused)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active && enemies[i].sprite != NULL)
        {
            SPR_setAutoAnimation(enemies[i].sprite, !paused && enemies[i].death_timer == 0);
        }
    }
}

void ENEMY_die(u16 index)
{
    if (index >= MAX_ENEMIES || !enemies[index].active || enemies[index].death_timer > 0) return;

    enemies[index].death_timer = SLIME_DEATH_FRAMES;
    SPR_setAutoAnimation(enemies[index].sprite, FALSE);
}

void ENEMY_remove(u16 index)
{
    if (index < MAX_ENEMIES && enemies[index].active)
    {
        enemies[index].active = FALSE;
        enemies[index].death_timer = 0;
        if (enemies[index].sprite != NULL)
        {
            SPR_releaseSprite(enemies[index].sprite);
            enemies[index].sprite = NULL;
        }
    }
}

void ENEMY_populate_from_map()
{
    ENEMY_clear();


    const u16 count = current_stage->slime_count;
    for (u16 i = 0; i < count; i++)
    {
        const SlimeSpawn* spawn = (const SlimeSpawn*)current_stage->slimes[i];
        if (spawn->x >= camera_x && spawn->x < camera_x + SCREEN_WIDTH)
        {
            ENEMY_add(spawn);
        }
    }
}
