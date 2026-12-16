#include "main.h"

/* Ha a projektben már van stm32f4xx_it.c (CubeMX), csak az alábbi handlereket másold bele. */

void SysTick_Handler(void)           { HAL_IncTick(); }

void USART6_IRQHandler(void)         { HAL_UART_IRQHandler(&huart6); }
void I2C2_EV_IRQHandler(void)        { HAL_I2C_EV_IRQHandler(&hi2c2); }
void I2C2_ER_IRQHandler(void)        { HAL_I2C_ER_IRQHandler(&hi2c2); }
void DMA1_Stream7_IRQHandler(void)   { HAL_DMA_IRQHandler(hi2c2.hdmatx); }   /* I2C2_TX */
