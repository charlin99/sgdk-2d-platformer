#include "extra_life.h"
#include "psg_sfx.h"
#include "stage.h"
#include "game.h"
#include "player.h"
#include "resources.h"

typedef struct { s16 x, y; } ExtraLifeSpawn;
typedef struct { s16 x, y; bool collected; Sprite *sprite; } ExtraLife;
static ExtraLife extra_lives[MAX_EXTRA_LIVES];
static u16 extra_life_count;

void EXTRA_LIFE_clear_sprites(void)
{
    // Called before SPR_reset; keep collection state through death.
    for (u16 i = 0; i < extra_life_count; i++) extra_lives[i].sprite = NULL;
}

void EXTRA_LIFE_update_sprites(void)
{
    for (u16 i = 0; i < extra_life_count; i++)
    {
        ExtraLife *pickup = &extra_lives[i];
        bool visible = !pickup->collected && pickup->x + 16 > camera_x &&
                       pickup->x < camera_x + SCREEN_WIDTH;
        if (!visible)
        {
            if (pickup->sprite != NULL) SPR_releaseSprite(pickup->sprite);
            pickup->sprite = NULL;
            continue;
        }
        if (pickup->sprite == NULL)
            pickup->sprite = SPR_addSprite(&life, pickup->x - camera_x,
                pickup->y + LEVEL_SCREEN_Y, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        else
            SPR_setPosition(pickup->sprite, pickup->x - camera_x, pickup->y + LEVEL_SCREEN_Y);
    }
}

void EXTRA_LIFE_init(void)
{
    extra_life_count = 0;
    for (u16 i = 0; i < current_stage->extra_life_count && extra_life_count < MAX_EXTRA_LIVES; i++)
    {
        const ExtraLifeSpawn *spawn = current_stage->extra_lives[i];
        if (spawn->x < 0 || spawn->y < 0 || spawn->x + 16 > current_stage->width ||
            spawn->y + 16 > LEVEL_VIEW_HEIGHT) continue;
        ExtraLife *pickup = &extra_lives[extra_life_count++];
        pickup->x = spawn->x;
        pickup->y = spawn->y;
        pickup->collected = FALSE;
        pickup->sprite = NULL;
    }
    EXTRA_LIFE_update_sprites();
}

void EXTRA_LIFE_update(void)
{
    bool changed = FALSE;
    for (u16 i = 0; i < extra_life_count; i++)
    {
        ExtraLife *pickup = &extra_lives[i];
        if (pickup->collected) continue;
        if (player_x + PLAYER_WIDTH > pickup->x && player_x < pickup->x + 16 &&
            player_y + PLAYER_HEIGHT > pickup->y && player_y < pickup->y + 16)
        {
            pickup->collected = TRUE;
            if (player_lives < 255) player_lives++;
            changed = TRUE;
        }
    }
    EXTRA_LIFE_update_sprites();
    if (changed)
    {
        GAME_update_hud();
        PSGSFX_play(PSG_SFX_LIFE);
    }
}
