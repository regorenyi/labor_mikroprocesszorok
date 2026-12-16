#include "pong_role.h"
#include "pong_app.h"
#include "game_engine.h"
#include "input_filter.h"
#include "protocol.h"
#include "renderer.h"
#include <string.h>

/* Build exactly one role per board: -DPONG_ROLE_MASTER or -DPONG_ROLE_SLAVE. */
#if !defined(PONG_ROLE_MASTER) && !defined(PONG_ROLE_SLAVE)
#error "Define PONG_ROLE_MASTER or PONG_ROLE_SLAVE in the build settings."
#endif
#if defined(PONG_ROLE_MASTER) && defined(PONG_ROLE_SLAVE)
#error "Select only one Pong role per board."
#endif

static ADC_HandleTypeDef *s_adc;
static UART_HandleTypeDef *s_uart;
static SSD1306 s_oled;
static InputFilter s_filter;
static uint8_t s_rx_byte;
static uint8_t s_rx_packet[STATE_PACKET_SIZE];
static uint8_t s_rx_len;
static ProtocolParser s_parser;
static uint8_t s_tx_seq;
static uint32_t s_last_render;
static uint32_t s_last_state_tx;
static uint32_t s_last_input_tx;
static uint8_t s_remote_paddle=(PONG_SCREEN_H-PONG_PADDLE_H)/2;
static uint8_t s_local_paddle=(PONG_SCREEN_H-PONG_PADDLE_H)/2;
static uint32_t s_last_adc_sample;
static GameEngine s_game;
static GameState s_remote_state;
static Confetti s_confetti;
static uint8_t s_confetti_started;

static uint16_t read_adc(void){
    if(HAL_ADC_Start(s_adc)!=HAL_OK)return 2048;
    if(HAL_ADC_PollForConversion(s_adc,5)!=HAL_OK){HAL_ADC_Stop(s_adc);return 2048;}
    uint16_t v=(uint16_t)HAL_ADC_GetValue(s_adc);HAL_ADC_Stop(s_adc);return v;
}
static void uart_receive_next(void){(void)HAL_UART_Receive_IT(s_uart,&s_rx_byte,1);}
void PongApp_Init(ADC_HandleTypeDef *hadc,UART_HandleTypeDef *huart,I2C_HandleTypeDef *hi2c){
    s_adc=hadc;s_uart=huart;
    InputFilter_Init(&s_filter,2048);
    (void)SSD1306_Init(&s_oled,hi2c);
#if defined(PONG_ROLE_MASTER)
    Game_Init(&s_game,HAL_GetTick());ProtocolParser_Init(&s_parser,INPUT_PACKET_SIZE);
#else
    ProtocolParser_Init(&s_parser,STATE_PACKET_SIZE);memset(&s_remote_state,0,sizeof(s_remote_state));
#endif
    uart_receive_next();
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
    if(huart!=s_uart)return;
    if(ProtocolParser_Push(&s_parser,s_rx_byte,s_rx_packet,&s_rx_len)){
#if defined(PONG_ROLE_MASTER)
        InputPacket p;if(Protocol_DecodeInput(s_rx_packet,s_rx_len,&p))s_remote_paddle=p.paddle_y;
#else
        GameState st;if(Protocol_DecodeState(s_rx_packet,s_rx_len,&st))s_remote_state=st;
#endif
    }
    uart_receive_next();
}
void PongApp_Loop(void){
    if(!s_adc||!s_uart)return;
    uint32_t now=HAL_GetTick();
    if((uint32_t)(now-s_last_adc_sample)>=PONG_TICK_MS){
        s_last_adc_sample=now;
        s_local_paddle=InputFilter_Update(&s_filter,read_adc(),PONG_SCREEN_H,PONG_PADDLE_H);
    }
    uint8_t local_y=s_local_paddle;
#if defined(PONG_ROLE_MASTER)
    Game_SetPaddles(&s_game,local_y,s_remote_paddle);
    Game_Update(&s_game,now);
    const GameState *st=Game_GetState(&s_game);
    if((uint32_t)(now-s_last_state_tx)>=PONG_TICK_MS){
        s_last_state_tx=now;
        uint8_t packet[STATE_PACKET_SIZE];
        Protocol_EncodeState(st,s_tx_seq++,packet);
        (void)HAL_UART_Transmit(s_uart,packet,STATE_PACKET_SIZE,5);
    }
    /* Full 1 KiB I2C framebuffer transfer is slower than a 60 Hz game tick.
       Refresh the OLED at ~30 Hz while the simulation and UART run at ~60 Hz. */
    if((uint32_t)(now-s_last_render)>=33u){
        s_last_render=now;
        if(st->phase==GAME_OVER&&!s_confetti_started){Confetti_Init(&s_confetti,(uint16_t)(now^st->frame));s_confetti_started=1;}
        if(st->phase!=GAME_OVER)s_confetti_started=0;
        Renderer_Draw(&s_oled,st,VIEW_LEFT,&s_confetti,st->frame);
    }
#else
    if((uint32_t)(now-s_last_input_tx)>=PONG_TICK_MS){
        s_last_input_tx=now;InputPacket in={local_y,0,s_tx_seq++};uint8_t packet[INPUT_PACKET_SIZE];
        Protocol_EncodeInput(&in,packet);(void)HAL_UART_Transmit(s_uart,packet,INPUT_PACKET_SIZE,5);
    }
    if((uint32_t)(now-s_last_render)>=33u){
        s_last_render=now;
        if(s_remote_state.phase==GAME_OVER&&s_remote_state.winner==PLAYER_2&&!s_confetti_started){Confetti_Init(&s_confetti,(uint16_t)(now^s_remote_state.frame));s_confetti_started=1;}
        if(s_remote_state.phase!=GAME_OVER)s_confetti_started=0;
        Renderer_Draw(&s_oled,&s_remote_state,VIEW_RIGHT,&s_confetti,s_remote_state.frame);
    }
#endif
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart){
    if(huart==s_uart){
        (void)HAL_UART_AbortReceive(huart);
        uart_receive_next();
    }
}
