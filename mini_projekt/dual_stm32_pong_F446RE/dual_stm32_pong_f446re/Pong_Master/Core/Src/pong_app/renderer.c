#include "renderer.h"
#include <stdio.h>
static void draw_score(SSD1306*d,uint8_t score){char b[2]={(char)('0'+score),0};SSD1306_Text(d,61,1,b,true,1);}
void Renderer_Draw(SSD1306*d,const GameState*s,Viewport v,Confetti*c,uint32_t frame){
    if(!d||!s)return;
    SSD1306_Clear(d);
    if(s->phase==GAME_OVER){
        if((v==VIEW_LEFT&&s->winner==PLAYER_1)||(v==VIEW_RIGHT&&s->winner==PLAYER_2)){
            SSD1306_Text(d,35,20,"Winner",true,2);if(c){Confetti_Update(c);Confetti_Draw(c,d);}
        }else SSD1306_Text(d,41,26,"Loser",true,2);
        SSD1306_Update(d);return;
    }
    draw_score(d,v==VIEW_LEFT?s->score1:s->score2);
    /* A subtle divider separates the HUD from the court. */
    SSD1306_Rect(d,0,9,128,1,true);
    if(v==VIEW_LEFT){
        SSD1306_Rect(d,5,s->p1_y,PONG_PADDLE_W,PONG_PADDLE_H,true);
        if(s->ball_x>=0&&s->ball_x<PONG_SCREEN_W)SSD1306_Rect(d,s->ball_x,s->ball_y,PONG_BALL_SIZE,PONG_BALL_SIZE,true);
    }else{
        SSD1306_Rect(d,120,s->p2_y,PONG_PADDLE_W,PONG_PADDLE_H,true);
        int16_t local_x=s->ball_x-PONG_SCREEN_W;
        if(local_x+PONG_BALL_SIZE>0&&local_x<PONG_SCREEN_W)SSD1306_Rect(d,local_x,s->ball_y,PONG_BALL_SIZE,PONG_BALL_SIZE,true);
    }
    (void)frame;SSD1306_Update(d);
}
