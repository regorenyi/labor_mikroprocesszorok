#ifndef OLED_H
#define OLED_H

#include "main.h"

HAL_StatusTypeDef OLED_Init(I2C_HandleTypeDef *hi2c);

/* Rajzolás a RAM-pufferbe (koordináták: bal felső = 0,0; kivágás automatikus) */
void OLED_Clear(void);
void OLED_SetPixel(int x, int y);
void OLED_FillRect(int x, int y, int w, int h);
void OLED_DrawChar(int x, int y, char c, uint8_t scale);
void OLED_DrawString(int x, int y, const char *s, uint8_t scale);
int  OLED_StringWidth(const char *s, uint8_t scale);

/* Puffer kiküldése I2C DMA-val (nem blokkol). Rajzolni csak akkor szabad,
   ha OLED_IsBusy() == 0, különben szakadozik a kép. */
HAL_StatusTypeDef OLED_FlushAsync(void);
uint8_t           OLED_IsBusy(void);

#endif
