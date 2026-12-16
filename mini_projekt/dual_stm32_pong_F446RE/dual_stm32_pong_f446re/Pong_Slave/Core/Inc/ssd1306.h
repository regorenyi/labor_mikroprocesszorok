#ifndef SSD1306_H
#define SSD1306_H
#include "stm32f4xx_hal.h" /* Replace with the exact device HAL header, e.g. stm32f4xx_hal.h. */
#include <stdint.h>
#include <stdbool.h>
#define SSD1306_WIDTH 128
#define SSD1306_HEIGHT 64
#define SSD1306_I2C_ADDR (0x3Cu << 1)
typedef struct { I2C_HandleTypeDef *hi2c; uint8_t buffer[SSD1306_WIDTH*SSD1306_HEIGHT/8]; } SSD1306;
bool SSD1306_Init(SSD1306 *d, I2C_HandleTypeDef *hi2c);
void SSD1306_Clear(SSD1306 *d);
void SSD1306_Pixel(SSD1306 *d,int16_t x,int16_t y,bool on);
void SSD1306_Rect(SSD1306 *d,int16_t x,int16_t y,int16_t w,int16_t h,bool on);
void SSD1306_Text(SSD1306 *d,int16_t x,int16_t y,const char *text,bool on,uint8_t scale);
bool SSD1306_Update(SSD1306 *d);
#endif
