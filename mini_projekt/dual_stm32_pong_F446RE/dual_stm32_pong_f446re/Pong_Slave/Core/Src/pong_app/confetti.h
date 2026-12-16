#ifndef CONFETTI_H
#define CONFETTI_H
#include <stdint.h>
#include "ssd1306.h"
#define CONFETTI_COUNT 20
typedef struct { int16_t x,y; int8_t vx,vy; uint8_t active; } ConfettiParticle;
typedef struct { ConfettiParticle p[CONFETTI_COUNT]; uint16_t rng; uint8_t initialized; } Confetti;
void Confetti_Init(Confetti *c,uint16_t seed);
void Confetti_Update(Confetti *c);
void Confetti_Draw(Confetti *c,SSD1306 *d);
#endif
