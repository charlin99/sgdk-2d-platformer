#ifndef _COIN_H_
#define _COIN_H_
#include <genesis.h>
#define MAX_COINS 128
#define COIN_POINTS 10
void COIN_init(void);
void COIN_update(void);
void COIN_update_sprites(void);
void COIN_clear_sprites(void);
#endif
