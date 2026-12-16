#ifndef PONG_GAME_H
#define PONG_GAME_H

#include <stdint.h>

typedef enum {
    PONG_WAIT = 0,   /* szünet adogatás előtt */
    PONG_RUN  = 1,   /* megy a labda */
    PONG_OVER = 2    /* valaki elérte a WIN_SCORE-t */
} PongPhase_t;

typedef struct {
    int32_t  bx, by;        /* labda bal felső sarka, 8.8 fix pont (pálya-koordináta) */
    int32_t  vx, vy;        /* sebesség, 8.8 fix pont / tick */
    uint8_t  padL, padR;    /* ütők felső pixele */
    uint8_t  scoreL, scoreR;
    PongPhase_t phase;
    uint16_t timer;         /* tick-ek WAIT / OVER alatt */
    int8_t   serveDir;      /* -1: balra, +1: jobbra adogat */
} PongGame_t;

void PongGame_Init(PongGame_t *g);          /* teljes újrainduló meccs */
void PongGame_Seed(uint32_t seed);
void PongGame_Step(PongGame_t *g);          /* egy TICK_MS-nyi léptetés (csak a master hívja) */

#endif
