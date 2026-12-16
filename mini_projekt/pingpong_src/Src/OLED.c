#include "OLED.h"
#include "OLED_conf.h"
#include <string.h>

#define OLED_BUF_SIZE  (OLED_WIDTH * OLED_HEIGHT / 8)

static uint8_t            s_buf[OLED_BUF_SIZE];
static I2C_HandleTypeDef *s_hi2c;
static volatile uint8_t   s_busy;
static uint8_t            s_needRecover;
static uint32_t           s_flushStart;

/* ---------- 5x7 betűtípus (oszlop-sorrend, bit0 = felső sor) ---------- */
typedef struct { char c; uint8_t col[5]; } Glyph_t;
static const Glyph_t s_font[] = {
    {' ', {0x00,0x00,0x00,0x00,0x00}}, {'!', {0x00,0x00,0x5F,0x00,0x00}},
    {':', {0x00,0x36,0x36,0x00,0x00}}, {'-', {0x08,0x08,0x08,0x08,0x08}},
    {'0', {0x3E,0x51,0x49,0x45,0x3E}}, {'1', {0x00,0x42,0x7F,0x40,0x00}},
    {'2', {0x42,0x61,0x51,0x49,0x46}}, {'3', {0x21,0x41,0x45,0x4B,0x31}},
    {'4', {0x18,0x14,0x12,0x7F,0x10}}, {'5', {0x27,0x45,0x45,0x45,0x39}},
    {'6', {0x3C,0x4A,0x49,0x49,0x30}}, {'7', {0x01,0x71,0x09,0x05,0x03}},
    {'8', {0x36,0x49,0x49,0x49,0x36}}, {'9', {0x06,0x49,0x49,0x29,0x1E}},
    {'A', {0x7E,0x11,0x11,0x11,0x7E}}, {'E', {0x7F,0x49,0x49,0x49,0x41}},
    {'G', {0x3E,0x41,0x49,0x49,0x7A}}, {'I', {0x00,0x41,0x7F,0x41,0x00}},
    {'K', {0x7F,0x08,0x14,0x22,0x41}}, {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'M', {0x7F,0x02,0x0C,0x02,0x7F}}, {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'O', {0x3E,0x41,0x41,0x41,0x3E}}, {'R', {0x7F,0x09,0x19,0x29,0x46}},
    {'S', {0x46,0x49,0x49,0x49,0x31}}, {'U', {0x3F,0x40,0x40,0x40,0x3F}},
    {'V', {0x1F,0x20,0x40,0x20,0x1F}}, {'W', {0x3F,0x40,0x38,0x40,0x3F}},
    {'Y', {0x07,0x08,0x70,0x08,0x07}},
};

static const uint8_t *glyph(char c)
{
    for (unsigned i = 0; i < sizeof(s_font) / sizeof(s_font[0]); i++)
        if (s_font[i].c == c) return s_font[i].col;
    return s_font[0].col;   /* ismeretlen -> szóköz */
}

/* ---------- Rajzolás ---------- */
void OLED_Clear(void) { memset(s_buf, 0, sizeof(s_buf)); }

void OLED_SetPixel(int x, int y)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;
    s_buf[(y >> 3) * OLED_WIDTH + x] |= (uint8_t)(1u << (y & 7));
}

void OLED_FillRect(int x, int y, int w, int h)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > OLED_WIDTH  ? OLED_WIDTH  : (x + w);
    int y1 = (y + h) > OLED_HEIGHT ? OLED_HEIGHT : (y + h);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            s_buf[(yy >> 3) * OLED_WIDTH + xx] |= (uint8_t)(1u << (yy & 7));
}

void OLED_DrawChar(int x, int y, char c, uint8_t scale)
{
    const uint8_t *g = glyph(c);
    for (int col = 0; col < 5; col++)
        for (int row = 0; row < 7; row++)
            if (g[col] & (1u << row))
                OLED_FillRect(x + col * scale, y + row * scale, scale, scale);
}

void OLED_DrawString(int x, int y, const char *s, uint8_t scale)
{
    for (; *s; s++, x += 6 * scale) OLED_DrawChar(x, y, *s, scale);
}

int OLED_StringWidth(const char *s, uint8_t scale)
{
    int n = (int)strlen(s);
    return n ? n * 6 * scale - scale : 0;
}

/* ---------- I2C ---------- */
static HAL_StatusTypeDef writeCmds(const uint8_t *cmd, uint16_t n)
{
    return HAL_I2C_Mem_Write(s_hi2c, OLED_I2C_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT,
                             (uint8_t *)cmd, n, OLED_I2C_TIMEOUT_MS);
}

static void recover(void)
{
    HAL_DMA_Abort(s_hi2c->hdmatx);
    HAL_I2C_DeInit(s_hi2c);
    HAL_I2C_Init(s_hi2c);
    s_busy = 0;
    s_needRecover = 0;
}

HAL_StatusTypeDef OLED_Init(I2C_HandleTypeDef *hi2c)
{
    static const uint8_t init[] = {
        0xAE,             /* display off */
        0xD5, 0x80,       /* clock div */
        0xA8, 0x3F,       /* multiplex 64 */
        0xD3, 0x00,       /* display offset */
        0x40,             /* start line 0 */
        0x8D, 0x14,       /* charge pump on */
        0x20, 0x00,       /* horizontális címzési mód */
#if OLED_FLIP
        0xA1, 0xC8,
#else
        0xA0, 0xC0,
#endif
        0xDA, 0x12,       /* COM pins */
        0x81, 0xCF,       /* kontraszt */
        0xD9, 0xF1,       /* precharge */
        0xDB, 0x40,       /* VCOMH */
        0xA4,             /* RAM tartalom */
        0xA6,             /* normál (nem invertált) */
        0xAF              /* display on */
    };
    s_hi2c = hi2c;
    s_busy = 0;
    s_needRecover = 0;

    HAL_Delay(100);       /* OLED tápfeszültség-felfutás */
    if (writeCmds(init, sizeof(init)) != HAL_OK) return HAL_ERROR;

    OLED_Clear();
    return OLED_FlushAsync();
}

uint8_t OLED_IsBusy(void)
{
    if (s_busy && (HAL_GetTick() - s_flushStart) > OLED_FLUSH_TIMEOUT_MS) {
        s_busy = 0;
        s_needRecover = 1;
    }
    return s_busy;
}

HAL_StatusTypeDef OLED_FlushAsync(void)
{
    static const uint8_t win[] = { 0x21, 0, OLED_WIDTH - 1, 0x22, 0, OLED_HEIGHT / 8 - 1 };

    if (OLED_IsBusy()) return HAL_BUSY;
    if (s_needRecover) recover();

    if (writeCmds(win, sizeof(win)) != HAL_OK) { s_needRecover = 1; return HAL_ERROR; }

    s_busy = 1;
    s_flushStart = HAL_GetTick();
    if (HAL_I2C_Mem_Write_DMA(s_hi2c, OLED_I2C_ADDR, 0x40, I2C_MEMADD_SIZE_8BIT,
                              s_buf, OLED_BUF_SIZE) != HAL_OK) {
        s_busy = 0;
        s_needRecover = 1;
        return HAL_ERROR;
    }
    return HAL_OK;
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == s_hi2c) s_busy = 0;
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == s_hi2c) { s_busy = 0; s_needRecover = 1; }
}
