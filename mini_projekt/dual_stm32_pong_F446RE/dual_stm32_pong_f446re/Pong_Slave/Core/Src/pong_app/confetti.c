#include "confetti.h"
static uint16_t rnd(Confetti*c){uint16_t x=c->rng;if(!x)x=0xACE1u;x^=x<<7;x^=x>>9;x^=x<<8;c->rng=x;return x;}
void Confetti_Init(Confetti*c,uint16_t seed){if(!c)return;c->rng=seed?seed:0xBEEF;c->initialized=1;for(uint8_t i=0;i<CONFETTI_COUNT;i++){c->p[i].x=rnd(c)%128;c->p[i].y=-(int16_t)(rnd(c)%64);c->p[i].vx=(int8_t)((int)(rnd(c)%3)-1);c->p[i].vy=(int8_t)(1+(rnd(c)%2));c->p[i].active=1;}}
void Confetti_Update(Confetti*c){if(!c||!c->initialized)return;for(uint8_t i=0;i<CONFETTI_COUNT;i++){ConfettiParticle*p=&c->p[i];p->x+=p->vx;p->y+=p->vy;if(p->x<0)p->x=127;if(p->x>127)p->x=0;if(p->y>=64){p->x=rnd(c)%128;p->y=-(int16_t)(rnd(c)%20);p->vx=(int8_t)((int)(rnd(c)%3)-1);p->vy=(int8_t)(1+(rnd(c)%2));}}}
void Confetti_Draw(Confetti*c,SSD1306*d){if(!c||!d)return;for(uint8_t i=0;i<CONFETTI_COUNT;i++){ConfettiParticle*p=&c->p[i];if(p->y>=0&&p->y<64){SSD1306_Pixel(d,p->x,p->y,true);SSD1306_Pixel(d,p->x+1,p->y+1,true);}}}
