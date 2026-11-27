#ifndef PSG_SFX_H
#define PSG_SFX_H
#include <genesis.h>
typedef enum { PSG_SFX_JUMP, PSG_SFX_COIN, PSG_SFX_HURT, PSG_SFX_LIFE, PSG_SFX_STEP,
               PSG_SFX_SQUISH, PSG_SFX_CHECKPOINT, PSG_SFX_PAUSE, PSG_SFX_DEATH,
               PSG_SFX_VICTORY, PSG_SFX_SCORE_TICK, PSG_SFX_FINALE } PSGSound;
void PSGSFX_play(PSGSound sound);
void PSGSFX_update(void);
void PSGSFX_stop_all(void);
#endif
