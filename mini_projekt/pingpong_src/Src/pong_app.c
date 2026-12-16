#include "pong_app.h"
#include "app_config.h"
#include "OLED.h"
#include "adc_pot.h"
#include "pong_game.h"
#include "pong_link.h"

#define IS_MASTER  (PONG_NODE_ROLE == PONG_ROLE_MASTER)

static PongGame_t s_g;          /* master: a valódi állapot; slave: a kapott másolat */
static uint8_t    s_myPad;      /* saját potméterből számolt ütőpozíció */
static uint32_t   s_nextTick;

/* ---------------- bejövő csomagok ---------------- */
static void handleFrames(void)
{
    PongFrame_t f;
    while (PongLink_GetFrame(&f)) {
#if IS_MASTER
        uint8_t y = f.d[0];
        if (y > COURT_H - PADDLE_H) y = COURT_H - PADDLE_H;
        s_g.padR = y;
#else
        s_g.bx     = (int32_t)f.d[0] << 8;
        s_g.by     = (int32_t)f.d[1] << 8;
        s_g.padL   = f.d[2];
        s_g.scoreL = f.d[3];
        s_g.scoreR = f.d[4];
        s_g.phase  = (f.d[5] <= PONG_OVER) ? (PongPhase_t)f.d[5] : PONG_WAIT;
#endif
    }
}

/* ---------------- 50 Hz-es tick ---------------- */
static void tick(void)
{
    s_myPad = AdcPot_GetPaddleY();
#if IS_MASTER
    s_g.padL = s_myPad;
    if (PongLink_IsAlive()) PongGame_Step(&s_g);    /* link nélkül áll a játék */

    uint8_t d[6] = {
        (uint8_t)(s_g.bx >> 8), (uint8_t)(s_g.by >> 8), s_g.padL,
        s_g.scoreL, s_g.scoreR, (uint8_t)s_g.phase
    };
    PongLink_Send(PONG_TYPE_STATE, d);
#else
    s_g.padR = s_myPad;
    uint8_t d[6] = { s_myPad, 0, 0, 0, 0, 0 };
    PongLink_Send(PONG_TYPE_PADDLE, d);
#endif
}

/* ---------------- rajzolás ---------------- */
static void drawCentered(const char *s, int y, uint8_t scale)
{
    OLED_DrawString((DISPLAY_W - OLED_StringWidth(s, scale)) / 2, y, s, scale);
}

static void render(void)
{
    const int xo = DISPLAY_X_OFFSET;
    const uint8_t alive = PongLink_IsAlive();

    OLED_Clear();

    /* szaggatott középvonal a két kijelző találkozásánál */
    int lineX = IS_MASTER ? (DISPLAY_W - 1) : 0;
    for (int y = 0; y < COURT_H; y += 4) OLED_FillRect(lineX, y, 1, 2);

    /* saját pontszám a középvonal mellett (a másik kijelzőn a másiké) */
    uint8_t myScore = IS_MASTER ? s_g.scoreL : s_g.scoreR;
    if (myScore > 9) myScore = 9;
    OLED_DrawChar(IS_MASTER ? 108 : 10, 2, (char)('0' + myScore), 2);

    /* ütők: pálya-koordinátából kijelző-koordináta, a kivágást az OLED_FillRect intézi */
    OLED_FillRect(PADDLE_X_L - xo, s_g.padL, PADDLE_W, PADDLE_H);
    OLED_FillRect(PADDLE_X_R - xo, s_g.padR, PADDLE_W, PADDLE_H);

    if (!alive) {
        drawCentered("NO LINK", 26, 2);
    } else if (s_g.phase == PONG_OVER) {
        uint8_t iWin = IS_MASTER ? (s_g.scoreL > s_g.scoreR) : (s_g.scoreR > s_g.scoreL);
        drawCentered(iWin ? "YOU WIN" : "YOU LOSE", 26, 2);
    } else {
        /* a labda csak azon a kijelzőn látszik, amelyik pályafelén épp tartózkodik */
        OLED_FillRect((int)(s_g.bx >> 8) - xo, (int)(s_g.by >> 8), BALL_SIZE, BALL_SIZE);
    }
}

static void updateLeds(void)
{
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, PongLink_IsAlive() ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, (s_g.phase == PONG_OVER) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* ---------------- publikus API ---------------- */
void PongApp_Init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart, I2C_HandleTypeDef *hi2c)
{
    HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, IS_MASTER ? GPIO_PIN_SET : GPIO_PIN_RESET);

    AdcPot_Init(hadc);
    PongLink_Init(huart);
    OLED_Init(hi2c);                 /* ha nincs kijelző, a ciklus akkor is fut (LED-ekkel debugolható) */

    PongGame_Init(&s_g);
    PongGame_Seed(HAL_GetTick() * 2654435761u ^ SysTick->VAL);
    s_nextTick = HAL_GetTick() + TICK_MS;
}

void PongApp_Loop(void)
{
    handleFrames();

    uint32_t now = HAL_GetTick();
    if ((int32_t)(now - s_nextTick) >= 0) {
        s_nextTick += TICK_MS;
        if ((int32_t)(now - s_nextTick) >= 0) s_nextTick = now + TICK_MS;   /* nagy lemaradás -> újraszinkron */
        tick();
    }

    if (!OLED_IsBusy()) {
        render();
        OLED_FlushAsync();
    }
    updateLeds();
}
