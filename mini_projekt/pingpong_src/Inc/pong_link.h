#ifndef PONG_LINK_H
#define PONG_LINK_H

#include "main.h"

/* Keret (9 bájt): [0xA5][type][d0..d5][chk],  chk = 0x5A ^ type ^ d0 ^ ... ^ d5 */
#define PONG_FRAME_LEN   9
#define PONG_SOF         0xA5
#define PONG_TYPE_STATE  0x01   /* master -> slave: ballX, ballY, padL, scoreL, scoreR, phase */
#define PONG_TYPE_PADDLE 0x02   /* slave -> master: padR */

typedef struct {
    uint8_t type;
    uint8_t d[6];
} PongFrame_t;

void    PongLink_Init(UART_HandleTypeDef *huart);
/* Visszaad egy érvényes, a szerepnek megfelelő keretet (1), vagy nincs több (0). */
uint8_t PongLink_GetFrame(PongFrame_t *f);
void    PongLink_Send(uint8_t type, const uint8_t d[6]);
uint8_t PongLink_IsAlive(void);   /* az utolsó érvényes keret < LINK_TIMEOUT_MS ideje jött */

#endif
