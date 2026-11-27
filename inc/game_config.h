#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

/* Configuracao rapida: 0 = mostrar; 1 = pular. Recompile a ROM ao alterar. */
#define CONFIG_SKIP_SPLASH 0  /* Logo da UTFPR. */
#define CONFIG_SKIP_LOGO   0  /* Creditos do desenvolvedor (CHARLIN99). */
#define CONFIG_SKIP_MENU   0  /* Tela inicial com Press Start. */

/* Fase inicial: 1 = level1.tmx; 2 = level2.tmx; 3 = level3.tmx. Usa o Spawns do mapa. */
#define CONFIG_START_STAGE 1

#if CONFIG_START_STAGE != 1 && CONFIG_START_STAGE != 2 && CONFIG_START_STAGE != 3
#error CONFIG_START_STAGE deve ser 1, 2 ou 3
#endif

#endif
