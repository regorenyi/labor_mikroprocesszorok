#ifndef RENDERER_H
#define RENDERER_H
#include <stdint.h>
#include "game_engine.h"
#include "ssd1306.h"
#include "confetti.h"
typedef enum { VIEW_LEFT=0, VIEW_RIGHT=1 } Viewport;
void Renderer_Draw(SSD1306 *display,const GameState *state,Viewport view,Confetti *confetti,uint32_t frame);
#endif
