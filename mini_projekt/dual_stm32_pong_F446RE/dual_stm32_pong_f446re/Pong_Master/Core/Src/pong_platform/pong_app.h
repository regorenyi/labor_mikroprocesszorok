#ifndef PONG_APP_H
#define PONG_APP_H
#include "stm32f4xx_hal.h" /* Replace with the exact STM32 HAL header. */
/* Call PongApp_Init() once after CubeMX peripheral initialization, then PongApp_Loop() continuously. */
void PongApp_Init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart, I2C_HandleTypeDef *hi2c);
void PongApp_Loop(void);
/* This callback is implemented here. If your project already defines it, merge its body instead. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
#endif
