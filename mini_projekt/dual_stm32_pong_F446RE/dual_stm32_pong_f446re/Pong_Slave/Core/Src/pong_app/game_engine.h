#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H
#include <stdint.h>
#include <stdbool.h>

#define PONG_SCREEN_W       128
#define PONG_SCREEN_H       64
#define PONG_WORLD_W        256
#define PONG_WIN_SCORE      5
#define PONG_PADDLE_H       14
#define PONG_PADDLE_W       3
#define PONG_BALL_SIZE      3
#define PONG_HUD_H          9
#define PONG_TICK_MS        16u
#define PONG_GAME_OVER_MS   5000u

typedef enum { GAME_PLAYING=0, GAME_OVER=1 } GamePhase;
typedef enum { PLAYER_NONE=0, PLAYER_1=1, PLAYER_2=2 } PlayerId;
typedef struct {
    int16_t ball_x, ball_y;
    int8_t ball_vx, ball_vy;
    uint8_t p1_y, p2_y;
    uint8_t score1, score2;
    uint8_t phase, winner;
    uint16_t frame;
} GameState;
typedef struct {
    GameState state;
    uint32_t game_over_started;
    uint32_t last_tick;
    uint8_t initialized;
} GameEngine;

void Game_Init(GameEngine *g, uint32_t now_ms);
void Game_SetPaddles(GameEngine *g, uint8_t p1_y, uint8_t p2_y);
void Game_Update(GameEngine *g, uint32_t now_ms);
const GameState *Game_GetState(const GameEngine *g);
void Game_ApplyRemoteState(GameEngine *g, const GameState *state);
#endif
