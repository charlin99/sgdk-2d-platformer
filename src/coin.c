#include "coin.h"
#include "stage.h"
#include "game.h"
#include "player.h"
#include "resources.h"

typedef struct { s16 x, y; } CoinSpawn;
typedef struct { s16 x, y; bool collected; Sprite *sprite; } Coin;
static Coin coins[MAX_COINS];
static u16 coin_count;
extern u16 score;

void COIN_clear_sprites(void)
{
    // Called before SPR_reset; keep collection state through death.
    for (u16 i = 0; i < coin_count; i++) coins[i].sprite = NULL;
}

void COIN_update_sprites(void)
{
    for (u16 i = 0; i < coin_count; i++)
    {
        Coin *coin = &coins[i];
        bool visible = !coin->collected && coin->x + 8 > camera_x &&
                       coin->x < camera_x + SCREEN_WIDTH;
        if (!visible)
        {
            if (coin->sprite != NULL) SPR_releaseSprite(coin->sprite);
            coin->sprite = NULL;
            continue;
        }
        if (coin->sprite == NULL)
            coin->sprite = SPR_addSprite(&coin_sprite, coin->x - camera_x,
                coin->y + LEVEL_SCREEN_Y, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        else
            SPR_setPosition(coin->sprite, coin->x - camera_x, coin->y + LEVEL_SCREEN_Y);
    }
}

void COIN_init(void)
{
    coin_count = 0;
    for (u16 i = 0; i < current_stage->coin_count && coin_count < MAX_COINS; i++)
    {
        const CoinSpawn *spawn = current_stage->coins[i];
        if (spawn->x < 0 || spawn->y < 0 || spawn->x + 8 > current_stage->width ||
            spawn->y + 8 > LEVEL_VIEW_HEIGHT) continue;
        Coin *coin = &coins[coin_count++];
        coin->x = spawn->x;
        coin->y = spawn->y;
        coin->collected = FALSE;
        coin->sprite = NULL;
    }
    COIN_update_sprites();
}

void COIN_update(void)
{
    bool changed = FALSE;
    for (u16 i = 0; i < coin_count; i++)
    {
        Coin *coin = &coins[i];
        if (coin->collected) continue;
        if (player_x + PLAYER_WIDTH > coin->x && player_x < coin->x + 8 &&
            player_y + PLAYER_HEIGHT > coin->y && player_y < coin->y + 8)
        {
            coin->collected = TRUE;
            score += COIN_POINTS;
            changed = TRUE;
        }
    }
    COIN_update_sprites();
    if (changed)
    {
        XGM_startPlayPCM(SFX_COIN_ID, 15, SOUND_PCM_CH3);
        GAME_update_hud();
    }
}
