#include <assert.h>
#include <stdio.h>
#include "protocol.h"
#include "input_filter.h"
#include "game_engine.h"
int main(void){
    InputPacket in={37,0,9}, decoded={0}; uint8_t ib[INPUT_PACKET_SIZE];
    assert(Protocol_EncodeInput(&in,ib)==INPUT_PACKET_SIZE);
    assert(Protocol_DecodeInput(ib,sizeof ib,&decoded));
    assert(decoded.paddle_y==37 && decoded.seq==9);
    ib[2]^=1; assert(!Protocol_DecodeInput(ib,sizeof ib,&decoded));

    GameState s={0}, out={0}; s.ball_x=200;s.ball_y=22;s.ball_vx=-1;s.ball_vy=1;
    s.p1_y=20;s.p2_y=30;s.score1=3;s.score2=4;s.phase=GAME_PLAYING;s.winner=PLAYER_NONE;
    uint8_t sb[STATE_PACKET_SIZE]; assert(Protocol_EncodeState(&s,44,sb)==STATE_PACKET_SIZE);
    assert(Protocol_DecodeState(sb,sizeof sb,&out));
    assert(out.ball_x==200 && out.score2==4 && out.frame==44);

    ProtocolParser parser; ProtocolParser_Init(&parser,INPUT_PACKET_SIZE);
    uint8_t packet[STATE_PACKET_SIZE], plen=0; int complete=0;
    for(unsigned i=0;i<sizeof ib;i++) complete |= ProtocolParser_Push(&parser,ib[i],packet,&plen);
    assert(complete && plen==INPUT_PACKET_SIZE);

    InputFilter f; InputFilter_Init(&f,0); uint8_t y=InputFilter_Update(&f,4095,64,PONG_PADDLE_H);
    assert(y<=64-PONG_PADDLE_H);
    GameEngine g; Game_Init(&g,0); Game_Update(&g,16); assert(Game_GetState(&g)->phase==GAME_PLAYING);
    /* Force five clean misses by Player 2: Player 1 must win at five. */
    GameEngine match; Game_Init(&match,0);
    for (uint32_t t=16; t<=80; t+=16) {
        match.state.ball_x=253;
        match.state.ball_y=50;
        match.state.ball_vx=1;
        match.state.ball_vy=0;
        match.state.p2_y=0;
        Game_Update(&match,t);
    }
    assert(match.state.score1==5);
    assert(match.state.phase==GAME_OVER && match.state.winner==PLAYER_1);
    puts("core tests passed"); return 0;
}
