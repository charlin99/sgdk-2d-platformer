PALETTE game_palette "palette.png"
TILESET level_tileset "tileset.png" BEST ALL
MAP level_map "level1.tmx" LevelDesign BEST
OBJECTS player_spawns "level1.tmx" Spawns "x:s16;y:s16"
OBJECTS slime_spawns "level1.tmx" Slimes "x:s16;y:s16;speed:s16;moveDelay:s16;patrolRange:s16"
OBJECTS checkpoint_spawns "level1.tmx" Checkpoints "x:s16;y:s16;spawnX:s16;spawnY:s16"
OBJECTS cannon_spawns "level1.tmx" Cannons "x:s16;y:s16;direction:u16;shotSpeed:f16;fireInterval:u16;initialDelay:u16"

OBJECTS stage1_exits "level1.tmx" StageExits "x:s16;y:s16;width:u16;height:u16;nextStage:u16"
MAP stage2_map "level2.tmx" LevelDesign BEST
OBJECTS stage2_players "level2.tmx" Spawns "x:s16;y:s16"
OBJECTS stage2_slimes "level2.tmx" Slimes "x:s16;y:s16;speed:s16;moveDelay:s16;patrolRange:s16"
OBJECTS stage2_checkpoints "level2.tmx" Checkpoints "x:s16;y:s16;spawnX:s16;spawnY:s16"
OBJECTS stage2_cannons "level2.tmx" Cannons "x:s16;y:s16;direction:u16;shotSpeed:f16;fireInterval:u16;initialDelay:u16"
OBJECTS stage2_extra_lives "level2.tmx" ExtraLives "x:s16;y:s16"
OBJECTS stage2_exits "level2.tmx" StageExits "x:s16;y:s16;width:u16;height:u16;nextStage:u16"

SPRITE player_sprite "player_sprite.png" 2 2 FAST [[150,10,15,10][150,10,15,10][10,10,10,10,10,10][10,10,10,10,10,10][0][0][0][0]]
SPRITE slime "slime.png" 2 2 FAST 30
SPRITE cannonball_sprite "cannonball_sprite.png" 1 1 FAST
OBJECTS extra_life_spawns "level1.tmx" ExtraLives "x:s16;y:s16"
SPRITE life "life.png" 2 2 BEST
SPRITE checkpoint_flag "checkpoint_flag.png" 2 2 FAST
SPRITE checkpoint_pole "checkpoint_pole.png" 2 2 FAST

IMAGE title_screen "titlescreen.png" BEST
IMAGE splash_screen_utfpr "splash_screen_utfpr.png" BEST
IMAGE game_over_screen "gameoverscreen.png" BEST
IMAGE hud_image "hud.png" BEST

WAV sfx_cannon "sfx/cannon.wav" XGM
XGM music_title "music/alfie_title.vgm"
XGM music_stage1 "music/alfie_grassland.vgm"
XGM music_stage2 "music/underground.vgm"
XGM music_stage3 "music/castle.vgm"

OBJECTS coin_spawns "level1.tmx" Coins "x:s16;y:s16"
OBJECTS stage2_coins "level2.tmx" Coins "x:s16;y:s16"
SPRITE coin_sprite "coin.png" 1 1 FAST

MAP stage3_map "level3.tmx" LevelDesign BEST
OBJECTS stage3_players "level3.tmx" Spawns "x:s16;y:s16"
OBJECTS stage3_slimes "level3.tmx" Slimes "x:s16;y:s16;speed:s16;moveDelay:s16;patrolRange:s16"
OBJECTS stage3_checkpoints "level3.tmx" Checkpoints "x:s16;y:s16;spawnX:s16;spawnY:s16"
OBJECTS stage3_cannons "level3.tmx" Cannons "x:s16;y:s16;direction:u16;shotSpeed:f16;fireInterval:u16;initialDelay:u16"
OBJECTS stage3_extra_lives "level3.tmx" ExtraLives "x:s16;y:s16"
OBJECTS stage3_exits "level3.tmx" StageExits "x:s16;y:s16;width:u16;height:u16;nextStage:u16"
OBJECTS stage3_coins "level3.tmx" Coins "x:s16;y:s16"
