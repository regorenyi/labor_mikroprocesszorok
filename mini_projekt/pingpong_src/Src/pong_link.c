#include "pong_link.h"
#include "app_config.h"
#include <string.h>

#define RX_RING_SIZE   128u              /* 2 hatványa */

#if PONG_NODE_ROLE == PONG_ROLE_MASTER
#define ACCEPT_TYPE    PONG_TYPE_PADDLE  /* a master a slave ütőpozícióját várja */
#else
#define ACCEPT_TYPE    PONG_TYPE_STATE   /* a slave a master játékállapotát várja */
#endif

static UART_HandleTypeDef *s_huart;
static uint8_t             s_rxByte;
static uint8_t             s_ring[RX_RING_SIZE];
static volatile uint8_t    s_head, s_tail;
static volatile uint32_t   s_lastRx;
static volatile uint8_t    s_everRx;

static uint8_t checksum(const uint8_t *frame)   /* frame[1..7] */
{
    uint8_t c = 0x5A;
    for (int i = 1; i < PONG_FRAME_LEN - 1; i++) c ^= frame[i];
    return c;
}

void PongLink_Init(UART_HandleTypeDef *huart)
{
    s_huart = huart;
    s_head = s_tail = 0;
    s_everRx = 0;
    HAL_UART_Receive_IT(s_huart, &s_rxByte, 1);
}

/* ---- megszakításból hívott callbackek ---- */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != s_huart) return;
    uint8_t next = (uint8_t)((s_head + 1u) & (RX_RING_SIZE - 1u));
    if (next != s_tail) { s_ring[s_head] = s_rxByte; s_head = next; }   /* tele -> eldobjuk */
    HAL_UART_Receive_IT(s_huart, &s_rxByte, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart != s_huart) return;
    HAL_UART_Receive_IT(s_huart, &s_rxByte, 1);   /* overrun / zaj után újra fülelünk */
}

/* ---- főciklusból ---- */
uint8_t PongLink_GetFrame(PongFrame_t *f)
{
    static uint8_t buf[PONG_FRAME_LEN];
    static uint8_t n;

    while (s_tail != s_head) {
        uint8_t b = s_ring[s_tail];
        s_tail = (uint8_t)((s_tail + 1u) & (RX_RING_SIZE - 1u));

        if (n == 0) {
            if (b == PONG_SOF) buf[n++] = b;
            continue;
        }
        buf[n++] = b;
        if (n < PONG_FRAME_LEN) continue;

        if (checksum(buf) == buf[PONG_FRAME_LEN - 1]) {
            n = 0;
            if (buf[1] != ACCEPT_TYPE) continue;   /* másik szerep csomagja: két azonos szerep esetén ide jutunk */
            f->type = buf[1];
            memcpy(f->d, &buf[2], 6);
            s_lastRx = HAL_GetTick();
            s_everRx = 1;
            return 1;
        }
        /* rossz checksum: keressük a következő SOF-ot a már beolvasott bájtok között */
        uint8_t k = 1;
        while (k < PONG_FRAME_LEN && buf[k] != PONG_SOF) k++;
        if (k < PONG_FRAME_LEN) { n = (uint8_t)(PONG_FRAME_LEN - k); memmove(buf, &buf[k], n); }
        else n = 0;
    }
    return 0;
}

void PongLink_Send(uint8_t type, const uint8_t d[6])
{
    uint8_t fr[PONG_FRAME_LEN];
    fr[0] = PONG_SOF;
    fr[1] = type;
    memcpy(&fr[2], d, 6);
    fr[PONG_FRAME_LEN - 1] = checksum(fr);
    HAL_UART_Transmit(s_huart, fr, PONG_FRAME_LEN, 5);
}

uint8_t PongLink_IsAlive(void)
{
    return s_everRx && ((HAL_GetTick() - s_lastRx) <= LINK_TIMEOUT_MS);
}
