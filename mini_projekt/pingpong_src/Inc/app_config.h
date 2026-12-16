#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ------------------------------------------------------------------ */
/*  SZEREP / ROLE  -  EZT A SORT KELL ÁTÁLLÍTANI A KÉT LAPNÁL         */
/*  Master = bal játékos, bal pályafél;  Slave = jobb játékos         */
/*  (Vagy: Project Properties > C/C++ Build > Settings > Preprocessor  */
/*   > Defined symbols:  PONG_NODE_ROLE=1  vagy  PONG_NODE_ROLE=2)     */
/* ------------------------------------------------------------------ */
#define PONG_ROLE_MASTER   1
#define PONG_ROLE_SLAVE    2

#ifndef PONG_NODE_ROLE
#define PONG_NODE_ROLE     PONG_ROLE_MASTER
#endif

/* ---- Pálya: két 128x64-es kijelző egymás mellett = 256x64 ---- */
#define COURT_W            256
#define COURT_H            64
#define DISPLAY_W          128
/* Master a 0..127, slave a 128..255 oszlopokat rajzolja */
#define DISPLAY_X_OFFSET   ((PONG_NODE_ROLE == PONG_ROLE_MASTER) ? 0 : DISPLAY_W)

#define PADDLE_W           3
#define PADDLE_H           14
#define PADDLE_MARGIN      2          /* ütő távolsága a faltól */
#define PADDLE_X_L         (PADDLE_MARGIN)
#define PADDLE_X_R         (COURT_W - PADDLE_MARGIN - PADDLE_W)
#define BALL_SIZE          3

/* ---- Játékmenet ---- */
#define WIN_SCORE          5
#define TICK_MS            20         /* játéklogika / UART csomag periódus (50 Hz) */
#define WAIT_TICKS         50         /* adogatás előtti szünet: 1 s */
#define OVER_TICKS         250        /* game over kijelzés: 5 s, utána új meccs */

/* Sebesség 8.8 fix pontosan: 256 = 1 px / tick (= 50 px/s) */
#define BALL_SPEED_START   512        /* 2 px/tick */
#define BALL_SPEED_STEP    32         /* minden ütésnél gyorsul */
#define BALL_SPEED_MAX     1024       /* 4 px/tick */
#define BALL_VY_PER_PX     72         /* ütő-középtől való eltérés -> vy */
#define BALL_VY_MAX        640

/* ---- Link ---- */
#define LINK_TIMEOUT_MS    500

#endif
