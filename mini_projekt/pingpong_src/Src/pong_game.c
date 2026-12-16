#include "pong_game.h"
#include "app_config.h"

#define FP            8
#define TO_FP(x)      ((int32_t)(x) << FP)

static uint32_t s_rng = 0x1234ABCDu;

void PongGame_Seed(uint32_t seed) { s_rng = seed ? seed : 0x1234ABCDu; }

static uint32_t rnd(void)           /* xorshift32 */
{
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return s_rng;
}

static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int32_t absi(int32_t v) { return v < 0 ? -v : v; }

static void centerBall(PongGame_t *g)
{
    g->bx = TO_FP((COURT_W - BALL_SIZE) / 2);
    g->by = TO_FP((COURT_H - BALL_SIZE) / 2);
    g->vx = 0;
    g->vy = 0;
}

static void startWait(PongGame_t *g)
{
    centerBall(g);
    g->phase = PONG_WAIT;
    g->timer = WAIT_TICKS;
}

static void serve(PongGame_t *g)
{
    int32_t vy = ((int32_t)(rnd() % 5) - 2) * 96;
    if (vy == 0) vy = 96;
    g->vx = g->serveDir * BALL_SPEED_START;
    g->vy = vy;
    g->phase = PONG_RUN;
}

void PongGame_Init(PongGame_t *g)
{
    g->scoreL = g->scoreR = 0;
    g->padL = g->padR = (COURT_H - PADDLE_H) / 2;
    g->serveDir = 1;
    startWait(g);
}

static void afterPoint(PongGame_t *g)
{
    if (g->scoreL >= WIN_SCORE || g->scoreR >= WIN_SCORE) {
        centerBall(g);
        g->phase = PONG_OVER;
        g->timer = OVER_TICKS;
    } else {
        startWait(g);
    }
}

static int hitY(int32_t py, int32_t pad)
{
    return (py + BALL_SIZE > pad) && (py < pad + PADDLE_H);
}

/* Visszapattanás az ütőről: vx előjelet vált és gyorsul, vy az ütő-középtől való eltéréstől függ */
static void paddleBounce(PongGame_t *g, int32_t py, int32_t pad, int dirAfter)
{
    int32_t speed = clampi(absi(g->vx) + BALL_SPEED_STEP, 0, BALL_SPEED_MAX);
    int32_t offset = (py + BALL_SIZE / 2) - (pad + PADDLE_H / 2);
    int32_t nvy = offset * BALL_VY_PER_PX;
    if (nvy == 0) nvy = g->vy;
    g->vx = dirAfter * speed;
    g->vy = clampi(nvy, -BALL_VY_MAX, BALL_VY_MAX);
}

void PongGame_Step(PongGame_t *g)
{
    if (g->phase == PONG_WAIT) {
        if (g->timer) g->timer--;
        if (g->timer == 0) serve(g);
        return;
    }
    if (g->phase == PONG_OVER) {
        if (g->timer) g->timer--;
        if (g->timer == 0) {
            g->scoreL = g->scoreR = 0;
            g->serveDir = (int8_t)-g->serveDir;
            startWait(g);
        }
        return;
    }

    /* ---- PONG_RUN ---- */
    g->bx += g->vx;
    g->by += g->vy;

    /* felső / alsó fal */
    if ((g->by >> FP) <= 0 && g->vy < 0) {
        g->by = 0;
        g->vy = -g->vy;
    } else if (((g->by >> FP) + BALL_SIZE) >= COURT_H && g->vy > 0) {
        g->by = TO_FP(COURT_H - BALL_SIZE);
        g->vy = -g->vy;
    }

    int32_t px = g->bx >> FP;
    int32_t py = g->by >> FP;

    if (g->vx < 0) {
        if (px <= PADDLE_X_L + PADDLE_W && px + BALL_SIZE > PADDLE_X_L && hitY(py, g->padL)) {
            g->bx = TO_FP(PADDLE_X_L + PADDLE_W);
            paddleBounce(g, py, g->padL, +1);
        } else if (px <= 0) {                       /* bal oldalon kiment */
            g->scoreR++;
            g->serveDir = -1;                       /* a vesztes felé adogat */
            afterPoint(g);
        }
    } else if (g->vx > 0) {
        if (px + BALL_SIZE >= PADDLE_X_R && px < PADDLE_X_R + PADDLE_W && hitY(py, g->padR)) {
            g->bx = TO_FP(PADDLE_X_R - BALL_SIZE);
            paddleBounce(g, py, g->padR, -1);
        } else if (px + BALL_SIZE >= COURT_W) {     /* jobb oldalon kiment */
            g->scoreL++;
            g->serveDir = +1;
            afterPoint(g);
        }
    }
}
