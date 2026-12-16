#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

extern ADC_HandleTypeDef  hadc1;
extern I2C_HandleTypeDef  hi2c2;
extern UART_HandleTypeDef huart6;

void Error_Handler(void);

/* NUCLEO-F446ZE onboard LED-ek */
#define LD1_Pin        GPIO_PIN_0     /* zöld: ON = master */
#define LD1_GPIO_Port  GPIOB
#define LD2_Pin        GPIO_PIN_7     /* kék:  ON = UART link él */
#define LD2_GPIO_Port  GPIOB
#define LD3_Pin        GPIO_PIN_14    /* piros: ON = game over */
#define LD3_GPIO_Port  GPIOB

#ifdef __cplusplus
}
#endif

#endif
