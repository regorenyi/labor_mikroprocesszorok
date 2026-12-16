#ifndef PONG_APP_H
#define PONG_APP_H

#include "main.h"

void PongApp_Init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart, I2C_HandleTypeDef *hi2c);
void PongApp_Loop(void);

#endif
