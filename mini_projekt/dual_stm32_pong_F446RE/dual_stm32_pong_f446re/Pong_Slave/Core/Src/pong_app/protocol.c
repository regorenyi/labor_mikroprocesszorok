#include "protocol.h"
#include <string.h>
uint8_t Protocol_Crc8(const uint8_t *d, uint16_t n) {
    uint8_t crc=0;
    for (uint16_t i=0;i<n;i++) { crc ^= d[i]; for(uint8_t b=0;b<8;b++) crc = (crc&0x80u) ? (uint8_t)((crc<<1)^0x07u) : (uint8_t)(crc<<1); }
    return crc;
}
uint8_t Protocol_EncodeInput(const InputPacket *p, uint8_t out[INPUT_PACKET_SIZE]) {
    if(!p||!out) return 0;
    out[0]=UART_SOF1; out[1]=UART_SOF2; out[2]=p->paddle_y;
    out[3]=p->flags; out[4]=p->seq; out[5]=Protocol_Crc8(out,5);
    return INPUT_PACKET_SIZE;
}
uint8_t Protocol_EncodeState(const GameState *s, uint8_t seq, uint8_t out[STATE_PACKET_SIZE]) {
    if(!s||!out) return 0;
    out[0]=UART_SOF1; out[1]=UART_SOF2;
    out[2]=(uint8_t)(((uint16_t)s->ball_x)>>8); out[3]=(uint8_t)s->ball_x;
    out[4]=(uint8_t)s->ball_y; out[5]=s->p1_y; out[6]=s->p2_y;
    out[7]=s->score1; out[8]=s->score2; out[9]=s->phase; out[10]=s->winner;
    out[11]=seq; out[12]=Protocol_Crc8(out,12); return STATE_PACKET_SIZE;
}
bool Protocol_DecodeInput(const uint8_t *b,uint16_t n,InputPacket *o) {
    if(!b||!o||n!=INPUT_PACKET_SIZE||b[0]!=UART_SOF1||b[1]!=UART_SOF2||Protocol_Crc8(b,n-1)!=b[n-1]) return false;
    o->paddle_y=b[2];o->flags=b[3];o->seq=b[4];return true;
}
bool Protocol_DecodeState(const uint8_t *b,uint16_t n,GameState *o) {
    if(!b||!o||n!=STATE_PACKET_SIZE||b[0]!=UART_SOF1||b[1]!=UART_SOF2||Protocol_Crc8(b,n-1)!=b[n-1]) return false;
    memset(o,0,sizeof(*o)); o->ball_x=(int16_t)(((uint16_t)b[2]<<8)|b[3]);o->ball_y=b[4];o->p1_y=b[5];o->p2_y=b[6];o->score1=b[7];o->score2=b[8];o->phase=b[9];o->winner=b[10];o->frame=b[11];return true;
}
void ProtocolParser_Init(ProtocolParser *p,uint8_t expected){if(p){memset(p,0,sizeof(*p));p->expected=expected;}}
bool ProtocolParser_Push(ProtocolParser *p,uint8_t c,uint8_t *packet,uint8_t *len){
    if(!p||!packet||!len)return false;
    if(p->sync==0){if(c==UART_SOF1){p->bytes[0]=c;p->used=1;p->sync=1;}return false;}
    if(p->sync==1){if(c==UART_SOF2){p->bytes[1]=c;p->used=2;p->sync=2;}else{p->sync=(c==UART_SOF1)?1:0;p->used=p->sync?1:0;if(p->sync)p->bytes[0]=c;}return false;}
    if(p->used>=STATE_PACKET_SIZE || p->expected<INPUT_PACKET_SIZE || p->expected>STATE_PACKET_SIZE){p->sync=0;p->used=0;return false;}
    p->bytes[p->used++]=c;
    uint8_t expected=p->expected;
    if(p->used==expected){memcpy(packet,p->bytes,expected);*len=expected;p->sync=0;p->used=0;return true;}
    return false;
}
