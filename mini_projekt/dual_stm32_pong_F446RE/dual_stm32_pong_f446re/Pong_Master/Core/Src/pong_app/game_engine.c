#include "game_engine.h"
#include <string.h>

#define BALL_MIN_Y (PONG_HUD_H + 1)
#define BALL_MAX_Y (PONG_SCREEN_H - PONG_BALL_SIZE - 1)
#define P1_X 5
#define P2_X (PONG_WORLD_W - 5 - PONG_PADDLE_W)

static void ball_serve(GameState *s, int8_t direction) {
    s->ball_x = (PONG_WORLD_W - PONG_BALL_SIZE) / 2;
    s->ball_y = (PONG_SCREEN_H - PONG_BALL_SIZE) / 2;
    s->ball_vx = direction;
    s->ball_vy = (s->frame & 1u) ? 1 : -1;
}
static uint8_t clamp_paddle(uint8_t y) {
    const uint8_t max_y = PONG_SCREEN_H - PONG_PADDLE_H;
    return y > max_y ? max_y : y;
}
void Game_Init(GameEngine *g, uint32_t now_ms) {
    if (!g) return;
    memset(g, 0, sizeof(*g));
    g->state.phase = GAME_PLAYING;
    g->state.winner = PLAYER_NONE;
    g->state.p1_y = g->state.p2_y = (PONG_SCREEN_H-PONG_PADDLE_H)/2;
    g->state.frame = 0;
    ball_serve(&g->state, 1);
    g->last_tick = now_ms;
    g->initialized = 1;
}
void Game_SetPaddles(GameEngine *g, uint8_t p1_y, uint8_t p2_y) {
    if (!g) return;
    g->state.p1_y = clamp_paddle(p1_y);
    g->state.p2_y = clamp_paddle(p2_y);
}
static void score_point(GameEngine *g, PlayerId scorer, uint32_t now_ms) {
    GameState *s = &g->state;
    if (scorer == PLAYER_1 && s->score1 < PONG_WIN_SCORE) s->score1++;
    if (scorer == PLAYER_2 && s->score2 < PONG_WIN_SCORE) s->score2++;
    if (s->score1 >= PONG_WIN_SCORE || s->score2 >= PONG_WIN_SCORE) {
        s->phase = GAME_OVER;
        s->winner = (s->score1 >= PONG_WIN_SCORE) ? PLAYER_1 : PLAYER_2;
        g->game_over_started = now_ms;
    } else {
        ball_serve(s, scorer == PLAYER_1 ? 1 : -1);
    }
}
static int overlaps_paddle(int ball_y, int paddle_y) {
    return ball_y + PONG_BALL_SIZE >= paddle_y && ball_y <= paddle_y + PONG_PADDLE_H;
}
static void step(GameEngine *g, uint32_t now_ms) {
    GameState *s = &g->state;
    if (s->phase == GAME_OVER) {
        if ((uint32_t)(now_ms - g->game_over_started) >= PONG_GAME_OVER_MS) {
            s->score1 = s->score2 = 0;
            s->winner = PLAYER_NONE;
            s->phase = GAME_PLAYING;
            ball_serve(s, 1);
        }
        return;
    }
    s->ball_x += s->ball_vx;
    s->ball_y += s->ball_vy;
    if (s->ball_y <= BALL_MIN_Y) { s->ball_y = BALL_MIN_Y; s->ball_vy = 1; }
    if (s->ball_y >= BALL_MAX_Y) { s->ball_y = BALL_MAX_Y; s->ball_vy = -1; }

    /* Paddles are located near the outer edges of the combined court. */
    if (s->ball_vx < 0 && s->ball_x <= P1_X + PONG_PADDLE_W &&
        s->ball_x >= P1_X - PONG_BALL_SIZE && overlaps_paddle(s->ball_y, s->p1_y)) {
        s->ball_x = P1_X + PONG_PADDLE_W;
        s->ball_vx = 1;
        if (s->ball_y + 1 < s->p1_y + PONG_PADDLE_H/2) s->ball_vy = -1;
        else if (s->ball_y > s->p1_y + PONG_PADDLE_H/2) s->ball_vy = 1;
    }
    if (s->ball_vx > 0 && s->ball_x + PONG_BALL_SIZE >= P2_X &&
        s->ball_x <= P2_X + PONG_PADDLE_W && overlaps_paddle(s->ball_y, s->p2_y)) {
        s->ball_x = P2_X - PONG_BALL_SIZE;
        s->ball_vx = -1;
        if (s->ball_y + 1 < s->p2_y + PONG_PADDLE_H/2) s->ball_vy = -1;
        else if (s->ball_y > s->p2_y + PONG_PADDLE_H/2) s->ball_vy = 1;
    }
    if (s->ball_x < 0) score_point(g, PLAYER_2, now_ms);
    else if (s->ball_x + PONG_BALL_SIZE >= PONG_WORLD_W) score_point(g, PLAYER_1, now_ms);
}
void Game_Update(GameEngine *g, uint32_t now_ms) {
    if (!g || !g->initialized) return;
    /* Catch up at most four frames; this prevents a long stall causing a huge simulation jump. */
    unsigned catchup = 0;
    while ((uint32_t)(now_ms - g->last_tick) >= PONG_TICK_MS && catchup < 4u) {
        g->last_tick += PONG_TICK_MS;
        step(g, g->last_tick);
        g->state.frame++;
        catchup++;
    }
    if (catchup == 4u && (uint32_t)(now_ms-g->last_tick) >= PONG_TICK_MS) g->last_tick = now_ms;
}
const GameState *Game_GetState(const GameEngine *g) { return g ? &g->state : 0; }
void Game_ApplyRemoteState(GameEngine *g, const GameState *state) {
    if (g && state) g->state = *state;
}
