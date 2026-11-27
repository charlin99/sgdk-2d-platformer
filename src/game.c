#include "stage.h"
#include "psg_sfx.h"
#include "game.h"
#include "player.h"
#include "enemy.h"
#include "resources.h"
#include "resources_def.h"
#include "cannon.h"
#include "checkpoint.h"
#include "coin.h"
#include "extra_life.h"

#define PAUSE_TEXT_X 17
#define PAUSE_TEXT_Y 14
#define TITLE_PROMPT "Press Start"
#define TITLE_PROMPT_X 15
#define TITLE_PROMPT_Y 19
#define TITLE_PROMPT_LENGTH 11
#define SPLASH_DISPLAY_FRAMES 120
#define SPLASH_FADE_FRAMES 30
#define SPLASH_X 4
#define SPLASH_Y 2
#define CREDITS_DISPLAY_FRAMES 150
#define CREDITS_TEXT_X 8
#define CREDITS_NAME_X 16
#define CREDITS_TEXT_Y 12
#define STAGE_MESSAGE_SECONDS 2
#define STAGE_TIME_SCORE_PER_SECOND 2
#define STAGE_TIME_BONUS_TICKS_PER_SECOND 30

static void game_vblank(void)
{
    PSGSFX_update();
    SYS_doVBlankProcess();
}

static GameState currentState;
Map *bga;

static Sprite* hud_life_icon_sprite = NULL;

u16 camera_x = 0;

u16 game_time_seconds = HUD_TIMER;
u8 game_frame_counter = 0;
u16 score = 0;

static bool is_in_life_screen = FALSE;
static u16 life_screen_timer = 0;
static bool is_paused = FALSE;
static u16 splash_timer = 0;
static u16 credits_timer = 0;
static u16 title_blink_timer = 0;
static bool start_held;

static bool start_pressed(void)
{
    bool held = (JOY_readJoypad(JOY_1) & BUTTON_START) != 0;
    bool pressed = held && !start_held;
    start_held = held;
    return pressed;
}

static bool title_prompt_visible = TRUE;

extern Enemy enemies[MAX_ENEMIES];

static void title_init();
static void title_update();
static void splash_init();
static void splash_update();
static void credits_init();
static void credits_update();
static void advance_intro(u16 next_screen);
static void gameplay_init();
static void gameplay_update();
static void gameplay_handle_joy(u16 joy, u16 changed, u16 state);
static void check_room_transition();
static void goToGameplay();
static void check_enemy_collisions();
static void gameover_init();
static void gameover_update();
static void respawn_player();
static void hud_init();
static u16 pending_stage = 0;
static u16 rejected_exit = 0;
// Reset invalidates all sprite pointers together; only bullets release individually.
static void clear_stage_sprites()
{
    PSGSFX_stop_all();
    CANNON_clear();
    ENEMY_init();
    PLAYER_clear_sprite();
    CHECKPOINT_clear_sprites();
    COIN_clear_sprites();
    EXTRA_LIFE_clear_sprites();
    hud_life_icon_sprite = NULL;
    SPR_reset();
}
static void play_stage_music(void)
{
    switch (current_stage->id)
    {
        case 1: XGM_startPlay(music_stage1); break;
        case 3: XGM_startPlay(music_stage3); break;
        default: XGM_startPlay(music_stage2); break;
    }
}

static void load_stage(u16 id)
{
    const StageDefinition *destination = STAGE_find(id);
    if (destination == NULL || destination->cannon_count > STAGE_MAX_CANNONS) return;
    JOY_setEventHandler(NULL);
    VDP_setWindowOff();
    VDP_setEnable(FALSE);
    clear_stage_sprites();
    if (bga != NULL) { MAP_release(bga); bga = NULL; }
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    current_stage = destination;
    pending_stage = 0;
    rejected_exit = 0;
    gameplay_init();
    if (currentState != STATE_GAMEOVER)
    {
        SPR_update();
    }
    game_vblank();
    VDP_setEnable(TRUE);
}

static void hold_stage_message(u16 frames)
{
    // No gameplay or SPR_update here: physics, timer and sprite animations freeze.
    while (frames--) game_vblank();
}

static void tally_stage_time_bonus(u16 frames_per_second)
{
    u16 tick_accumulator = 0;

    // Each tick converts one timer second; keep the same pace on PAL and NTSC.
    // Gameplay and sprites stay frozen, with only the HUD changing.
    while (game_time_seconds > 0)
    {
        tick_accumulator += STAGE_TIME_BONUS_TICKS_PER_SECOND;
        if (tick_accumulator >= frames_per_second)
        {
            tick_accumulator -= frames_per_second;
            game_time_seconds--;
            score += STAGE_TIME_SCORE_PER_SECOND;
            PSGSFX_play(PSG_SFX_SCORE_TICK);
            GAME_update_hud();
        }
        game_vblank();
    }
}

static void transition_stage()
{
    const u16 destination = pending_stage;
    const u16 frames_per_second = SYS_isPAL() ? 50 : 60;
    const bool show_clear = currentState == STATE_PLAYING;
    char level_text[16];

    currentState = STATE_STAGE_TRANSITION;
    JOY_setEventHandler(NULL);
    PSGSFX_stop_all();
    XGM_stopPlay();
    XGM_stopPlayPCM(SOUND_PCM_CH2);
    XGM_stopPlayPCM(SOUND_PCM_CH3);
    XGM_stopPlayPCM(SOUND_PCM_CH4);

    // Commit the last gameplay frame once, then keep even sprite animations still.
    SPR_update();
    if (show_clear && destination > current_stage->id)
    {
        // BG_B has no camera scroll; priority keeps the text above the map.
        VDP_drawTextEx(BG_B, "LEVEL CLEAR!", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 14, 13, DMA);
        PSGSFX_play(PSG_SFX_VICTORY);
        hold_stage_message(frames_per_second / 2);
        tally_stage_time_bonus(frames_per_second);
        hold_stage_message(frames_per_second * STAGE_MESSAGE_SECONDS);
    }

    // Cut directly to the destination card, clearing the hardware sprite table.
    VDP_setEnable(FALSE);
    VDP_setWindowOff();
    clear_stage_sprites();
    SPR_clear();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_setBackgroundColor(0);
    // Dedicated white text on black, independent of gameplay palette colors.
    PAL_setPalette(PAL0, palette_black, CPU);
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFFFFF));
    if (destination == STAGE_EXIT_VICTORY)
    {
        char score_text[24];
        const u16 attr = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX);
        MAP_release(bga);
        bga = NULL;
        pending_stage = 0;
        currentState = STATE_VICTORY;
        sprintf(score_text, "FINAL SCORE: %u", (unsigned int)score);
        VDP_drawTextEx(BG_B, "YOU WIN!", attr, 16, 9, DMA);
        VDP_drawTextEx(BG_B, score_text, attr, (40 - strlen(score_text)) / 2, 13, DMA);
        VDP_drawTextEx(BG_B, "PRESS START FOR MENU", attr, 10, 19, DMA);
        game_vblank();
        VDP_setEnable(TRUE);
        PSGSFX_play(PSG_SFX_FINALE);
        start_held = (JOY_readJoypad(JOY_1) & BUTTON_START) != 0;
        return;
    }
    sprintf(level_text, "LEVEL %d", destination);
    VDP_drawTextEx(BG_B, level_text, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), (40 - strlen(level_text)) / 2, 12, DMA);
    VDP_drawTextEx(BG_B, "START!", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 17, 14, DMA);
    game_vblank();
    VDP_setEnable(TRUE);
    hold_stage_message(frames_per_second * STAGE_MESSAGE_SECONDS);

    // Reveal the complete destination in one cut after loading with display off.
    load_stage(destination);
    if (currentState == STATE_GAMEOVER) return;
    // Consume transition button edges before restoring the gameplay handler.
    JOY_setEventHandler(NULL);
    JOY_update();
    currentState = STATE_PLAYING;
    JOY_setEventHandler(gameplay_handle_joy);
}
static void check_stage_exit()
{
    u16 index = STAGE_exit_at(player_x, player_y, PLAYER_WIDTH, PLAYER_HEIGHT);
    if (!index) { rejected_exit = 0; return; }
    if (index == rejected_exit || pending_stage) return;
    const StageExit *exit = current_stage->exits[index - 1];
    if (exit->nextStage == STAGE_EXIT_VICTORY)
    {
        pending_stage = STAGE_EXIT_VICTORY;
        return;
    }
    const StageDefinition *destination = STAGE_find(exit->nextStage);
    if (destination == NULL || destination == current_stage || destination->cannon_count > STAGE_MAX_CANNONS) {
        rejected_exit = index;
        KLog("Stage exit rejected: invalid destination");
        return;
    }
    pending_stage = destination->id;
}

static void goToGameplay()
{
    XGM_stopPlay();
    score = 0;
    player_lives = PLAYER_STARTING_LIVES;
    pending_stage = STAGE_INITIAL_ID;
    transition_stage();
}

static void title_init()
{
    JOY_setEventHandler(NULL);
    VDP_drawImageEx(BG_A, &title_screen, TILE_ATTR(PAL0, FALSE, FALSE, FALSE), 0, 0, FALSE, TRUE);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    title_blink_timer = 0;
    title_prompt_visible = TRUE;
    VDP_drawText(TITLE_PROMPT, TITLE_PROMPT_X, TITLE_PROMPT_Y);
    XGM_startPlay(music_title);
    PAL_fadeIn(0, 15, game_palette.data, SPLASH_FADE_FRAMES, FALSE);
}

static void title_update()
{
    if (start_pressed())
    {
        goToGameplay();
        return;
    }

    // Half a second per visible/hidden phase on both PAL and NTSC.
    if (++title_blink_timer >= (SYS_isPAL() ? 25 : 30))
    {
        title_blink_timer = 0;
        title_prompt_visible = !title_prompt_visible;
        if (title_prompt_visible)
            VDP_drawText(TITLE_PROMPT, TITLE_PROMPT_X, TITLE_PROMPT_Y);
        else
            VDP_clearText(TITLE_PROMPT_X, TITLE_PROMPT_Y, TITLE_PROMPT_LENGTH);
    }
}

static void gameplay_init()
{
    is_paused = FALSE;
    is_in_life_screen = FALSE;
    life_screen_timer = 0;
    game_time_seconds = HUD_TIMER;
    game_frame_counter = 0;
    PAL_setPalette(PAL0, game_palette.data, DMA);
    // Load the exact tileset used to compile the TMX map (same tile order).
    VDP_loadTileSet(current_stage->tileset, TILE_USER_INDEX, CPU);
    // Checkpoints use TMX objects; no graphics tile needs to be erased.
    // Rescomp deduplicates tiles, so fixed graphics indices change with the art.

    bga = MAP_create(current_stage->map, BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX));

    if (!PLAYER_set_initial_spawn())
    {
        GAME_trigger_gameover();
        VDP_drawTextEx(BG_B, "SPAWN INVALIDO NO TILED", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 9, 22, DMA);
        VDP_drawTextEx(BG_B, "START PARA REINICIAR", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 10, 24, DMA);
        return;
    }

    camera_x = STAGE_camera_at(player_spawn_x);
    MAP_scrollToEx(bga, camera_x, 0, TRUE);
    VDP_setVerticalScrollVSync(BG_A, -LEVEL_SCREEN_Y);
    
    XGM_setPCM(SFX_CANNON_ID, sfx_cannon, sizeof(sfx_cannon));

    PLAYER_init();
    CANNON_init();
    CHECKPOINT_init();
    COIN_init();
    EXTRA_LIFE_init();

    game_vblank();

    ENEMY_populate_from_map();

    hud_init();
    GAME_update_hud();

    play_stage_music();

    JOY_setEventHandler(gameplay_handle_joy);
}

void gameplay_update()
{
    if (is_in_life_screen)
    {
        life_screen_timer++;
        
        if (life_screen_timer >= 180) 
        {
            respawn_player();
        }
        
        return; 
    }

    if (is_paused) return;

    PLAYER_handle_input();
    PLAYER_update();

    if (is_in_life_screen || currentState != STATE_PLAYING) return;

    CHECKPOINT_update();
    COIN_update();
    EXTRA_LIFE_update();

    PLAYER_update_anim();

    check_room_transition();

    check_enemy_collisions();

    if (is_in_life_screen || currentState != STATE_PLAYING) return;

    ENEMY_update_all();
    CANNON_update();

    if (is_in_life_screen || currentState != STATE_PLAYING) return;

    game_frame_counter++;
    if (game_frame_counter >= 60)
    {
        game_frame_counter = 0;

        if (game_time_seconds > 0)
        {
            game_time_seconds--;
            
            
            GAME_update_hud(); 
        }
        else
        {
            player_health = 1;
            PLAYER_die();
            return;
        }
    }

    check_stage_exit();
}

static void splash_init()
{
    JOY_setEventHandler(NULL);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);
    VDP_drawImageEx(BG_A, &splash_screen_utfpr, TILE_ATTR(PAL0, FALSE, FALSE, FALSE), SPLASH_X, SPLASH_Y, FALSE, TRUE);
    PAL_fadeIn(0, 15, game_palette.data, SPLASH_FADE_FRAMES, FALSE);
    splash_timer = 0;
}

static void splash_update()
{
    splash_timer++;

    if (splash_timer >= SPLASH_DISPLAY_FRAMES)
    {
        PAL_fadeOut(0, 15, SPLASH_FADE_FRAMES, FALSE);
        VDP_clearPlane(BG_A, TRUE);
        VDP_clearPlane(BG_B, TRUE);
        advance_intro(1);
    }
}

static void credits_init()
{
    JOY_setEventHandler(NULL);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);
    PAL_setPalette(PAL0, game_palette.data, DMA);
    VDP_drawTextEx(BG_B, "UM JOGO DESENVOLVIDO POR", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), CREDITS_TEXT_X, CREDITS_TEXT_Y, DMA);
    VDP_drawTextEx(BG_B, "CHARLIN99", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), CREDITS_NAME_X, CREDITS_TEXT_Y + 2, DMA);
    credits_timer = 0;
}

static void credits_update()
{
    credits_timer++;

    if (credits_timer >= CREDITS_DISPLAY_FRAMES)
    {
        PAL_fadeOut(0, 15, SPLASH_FADE_FRAMES, FALSE);
        VDP_clearPlane(BG_A, TRUE);
        VDP_clearPlane(BG_B, TRUE);
        advance_intro(2);
    }
}

void gameplay_handle_joy(u16 joy, u16 changed, u16 state)
{
    if (joy != JOY_1 || currentState != STATE_PLAYING || is_in_life_screen || pending_stage) return;

    if (changed & state & BUTTON_START)
    {
        is_paused = !is_paused;
        if (is_paused) PSGSFX_stop_all();
        PLAYER_set_animation_paused(is_paused);
        ENEMY_set_animations_paused(is_paused);

        if (is_paused)
        {
            XGM_pausePlay();
            XGM_stopPlayPCM(SOUND_PCM_CH3);
            PSGSFX_play(PSG_SFX_PAUSE);
            VDP_drawTextEx(BG_B, "PAUSE", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), PAUSE_TEXT_X, PAUSE_TEXT_Y, DMA);
        }
        else
        {
            PSGSFX_stop_all();
            XGM_resumePlay();
            VDP_drawTextEx(BG_B, "     ", TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), PAUSE_TEXT_X, PAUSE_TEXT_Y, DMA);
        }
        return;
    }

    if (!is_paused)
    {
        PLAYER_handle_joy(changed, state);
    }
}

/* 0: splash, 1: developer credits, 2: menu, 3: gameplay. */
static void advance_intro(u16 next_screen)
{
    if (next_screen <= 0 && !CONFIG_SKIP_SPLASH)
    {
        currentState = STATE_SPLASH;
        splash_init();
    }
    else if (next_screen <= 1 && !CONFIG_SKIP_LOGO)
    {
        currentState = STATE_CREDITS;
        credits_init();
    }
    else if (next_screen <= 2 && !CONFIG_SKIP_MENU)
    {
        currentState = STATE_TITLE;
        title_init();
    }
    else
    {
        currentState = STATE_TITLE;
        goToGameplay();
    }
}

void GAME_start()
{
    advance_intro(0);

    while(1)
    {
        JOY_update();

        switch (currentState)
        {
            case STATE_SPLASH:
                splash_update();
                break;

            case STATE_CREDITS:
                credits_update();
                break;

            case STATE_TITLE:
                title_update();
                break;

            case STATE_PLAYING:
                gameplay_update();
                if (pending_stage && currentState == STATE_PLAYING && !is_in_life_screen) transition_stage();
                break;

            case STATE_VICTORY:
                if (start_pressed())
                {
                    PSGSFX_stop_all();
                    VDP_clearPlane(BG_B, TRUE);
                    currentState = STATE_TITLE;
                    title_init();
                }
                break;

            case STATE_GAMEOVER:
                gameover_update();
                break;

            default:
                break;
        }
        
    if (currentState == STATE_PLAYING || currentState == STATE_TITLE)
    {
        SPR_update();
    }
    
    game_vblank();
    }

}

static void check_room_transition()
{
    if (currentState != STATE_PLAYING) return;

    u16 target_x = camera_x;
    bool transitioning = FALSE;

    if (player_x >= camera_x + SCREEN_WIDTH)
    {
        if (camera_x < STAGE_camera_limit())
        {
            target_x = STAGE_camera_at(camera_x + SCREEN_WIDTH);
            transitioning = TRUE;
        }
    }
    else if (player_x < camera_x)
    {
        if (camera_x > 0)
        {
            target_x = ((camera_x - 1) / SCREEN_WIDTH) * SCREEN_WIDTH;
            transitioning = TRUE;
        }
    }

    if (transitioning)
    {
        while (camera_x != target_x)
        {
            if (currentState != STATE_PLAYING) break;

            if (camera_x < target_x) {
                camera_x += target_x - camera_x < 10 ? target_x - camera_x : 10;
            } else {
                camera_x -= camera_x - target_x < 10 ? camera_x - target_x : 10;
            }

            MAP_scrollTo(bga, camera_x, 0);
            VDP_setVerticalScrollVSync(BG_A, -LEVEL_SCREEN_Y);
            SPR_setPosition(player, player_x - camera_x, player_y + LEVEL_SCREEN_Y);
            CHECKPOINT_update_sprites();
            COIN_update_sprites();
            EXTRA_LIFE_update_sprites();

            for(int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].active) {
                    SPR_setPosition(enemies[i].sprite, enemies[i].x - camera_x, enemies[i].y + LEVEL_SCREEN_Y);
                }
            }

            SPR_update();
            game_vblank();
        }

        if (player_x >= target_x + SCREEN_WIDTH) player_x = target_x + SCREEN_WIDTH - 16;
        if (player_x < target_x) player_x = target_x;

        ENEMY_populate_from_map();
        CANNON_init();
    }
}

static void check_enemy_collisions()
{
    u16 p_left = player_x + 2;
    u16 p_right = player_x + PLAYER_WIDTH - 2;
    u16 p_top = player_y + 2;
    u16 p_bottom = player_y + PLAYER_HEIGHT;

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active && enemies[i].death_timer == 0)
        {
            u16 e_left = enemies[i].x + 2;
            u16 e_right = enemies[i].x + 14;
            u16 e_top = enemies[i].y + 4;
            u16 e_bottom = enemies[i].y + 16;

            if (p_right > e_left && p_left < e_right && p_bottom > e_top && p_top < e_bottom)
            {
                u16 e_middle_y = e_top + ((e_bottom - e_top) / 2);

                if (!player_on_ground && (player_vy > FIX16(0)) && (p_bottom <= e_middle_y + 4))
                {
                    ENEMY_die(i);
                    PSGSFX_play(PSG_SFX_SQUISH);
                    
                    player_vy = FIX16(-2.5); 
                    player_jumps = 1;
                    score += 10;
                    GAME_update_hud();
                }
                else
                {
                    if (player_hurt_timer == 0 && player_invincible_timer == 0)
                    {
                        if (player_health > 1)
                        {
                            player_health--; 
                            PLAYER_take_damage(enemies[i].x);
                        }
                        else
                        {
                            PLAYER_die(); 
                            return;
                        }
                    }
                }
            }
        }
    }
}

void GAME_trigger_gameover()
{
    XGM_stopPlay();
    JOY_setEventHandler(NULL);
    VDP_setWindowOff();

    currentState = STATE_GAMEOVER;

    if (bga != NULL)
    {
        MAP_release(bga);
        bga = NULL;
    }
    
    camera_x = 0;
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    clear_stage_sprites();
    pending_stage = 0;
    SPR_end(); 

    VDP_clearTextArea(0, 0, 64, 32);

    gameover_init();
    PSGSFX_play(PSG_SFX_DEATH);
}

static void gameover_init()
{
    char final_score_text[16];
    PAL_setPalette(PAL0, game_palette.data, DMA);
    
    VDP_drawImageEx(BG_A, &game_over_screen, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    sprintf(final_score_text, "SCORE: %d", score);
    VDP_drawTextEx(BG_B, final_score_text,
                   TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX),
                   (40 - strlen(final_score_text)) / 2, 21, DMA);
}

static void gameover_update()
{
    u16 value = JOY_readJoypad(JOY_1);

    if (value & BUTTON_START)
    {
        SYS_hardReset(); 
    }
}

static void hud_init()
{
    // Allocate HUD tiles after the map, away from the sprite engine's VRAM area.
    u16 hud_tile_index = TILE_USER_INDEX + current_stage->tileset->numTile;
    VDP_clearPlane(WINDOW, TRUE);
    VDP_drawImageEx(WINDOW, &hud_image, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, hud_tile_index), 0, 0, FALSE, TRUE);
    VDP_setWindowOnTop(HUD_HEIGHT_TILES);
}

void GAME_update_hud()
{
    char tempo_texto[12];
    char score_texto[16];
    char lives_text[12];

    // Ten tiles (columns 29..38), leaving the HUD's right border at 39 intact.
    sprintf(tempo_texto, "TIMER: %3d", game_time_seconds);
    sprintf(score_texto, "SCORE: %d", score);
    // Fixed width clears the old digits when the life count decreases.
    sprintf(lives_text, "LIVES: %3d", player_lives);

    VDP_drawTextEx(WINDOW, score_texto, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 1, 1, DMA);
    VDP_drawTextEx(WINDOW, lives_text, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 16, 1, DMA);
    VDP_drawTextEx(WINDOW, tempo_texto, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 29, 1, DMA);
}

void GAME_show_life_screen()
{
    if (is_in_life_screen || currentState != STATE_PLAYING) return;

    XGM_stopPlay();
    XGM_stopPlayPCM(SOUND_PCM_CH3);
    is_in_life_screen = TRUE;
    VDP_setWindowOff();
    is_paused = FALSE;
    life_screen_timer = 0;
    JOY_setEventHandler(NULL);

    clear_stage_sprites();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    camera_x = 0;
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setBackgroundColor(0);
    VDP_setVerticalScrollVSync(BG_A, 0);

    hud_life_icon_sprite = SPR_addSprite(&life, 112, 98, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));

    char str[16];
    
    sprintf(str, "X  %d", player_lives);
    VDP_drawTextEx(BG_B, str, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_SYSTEM_INDEX), 18, 13, DMA);

    PSGSFX_play(PSG_SFX_DEATH);
    SPR_update();
}

bool GAME_is_life_screen_active()
{
    return is_in_life_screen;
}

static void respawn_player()
{
    if (hud_life_icon_sprite != NULL)
    {
        SPR_setVisibility(hud_life_icon_sprite, HIDDEN);
    }

    VDP_clearPlane(BG_B, TRUE);
    VDP_clearPlane(BG_A, TRUE);
    SPR_update();
    game_vblank();

    hud_life_icon_sprite = NULL;
    SPR_reset();

    camera_x = STAGE_camera_at(player_spawn_x);
    PLAYER_reset_at_spawn();
    game_time_seconds = HUD_TIMER;
    game_frame_counter = 0;

    MAP_scrollToEx(bga, camera_x, 0, TRUE);
    VDP_setVerticalScrollVSync(BG_A, -LEVEL_SCREEN_Y);

    PLAYER_init();
    ENEMY_populate_from_map();
    CANNON_init();
    CHECKPOINT_update_sprites();
    COIN_update_sprites();
    EXTRA_LIFE_update_sprites();
    hud_init();
    GAME_update_hud();

    is_in_life_screen = FALSE;
    play_stage_music();
    JOY_setEventHandler(gameplay_handle_joy);
}
