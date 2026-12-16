#include "main.h"

static DMA_HandleTypeDef hdma_i2c2_tx;

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
}

/* PC0 = ADC1_IN10 (Arduino A1) */
void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    GPIO_InitTypeDef gpio = {0};
    if (hadc->Instance == ADC1) {
        __HAL_RCC_ADC1_CLK_ENABLE();
        __HAL_RCC_GPIOC_CLK_ENABLE();
        gpio.Pin  = GPIO_PIN_0;
        gpio.Mode = GPIO_MODE_ANALOG;
        gpio.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOC, &gpio);
    }
}

/* PF1 = I2C2_SCL, PF0 = I2C2_SDA (AF4) + DMA1 Stream7 Channel7 (I2C2_TX) */
void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef gpio = {0};
    if (hi2c->Instance == I2C2) {
        __HAL_RCC_GPIOF_CLK_ENABLE();
        gpio.Pin       = GPIO_PIN_0 | GPIO_PIN_1;
        gpio.Mode      = GPIO_MODE_AF_OD;
        gpio.Pull      = GPIO_PULLUP;
        gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        gpio.Alternate = GPIO_AF4_I2C2;
        HAL_GPIO_Init(GPIOF, &gpio);

        __HAL_RCC_I2C2_CLK_ENABLE();
        __HAL_RCC_DMA1_CLK_ENABLE();

        hdma_i2c2_tx.Instance                 = DMA1_Stream7;
        hdma_i2c2_tx.Init.Channel             = DMA_CHANNEL_7;
        hdma_i2c2_tx.Init.Direction           = DMA_MEMORY_TO_PERIPH;
        hdma_i2c2_tx.Init.PeriphInc           = DMA_PINC_DISABLE;
        hdma_i2c2_tx.Init.MemInc              = DMA_MINC_ENABLE;
        hdma_i2c2_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
        hdma_i2c2_tx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
        hdma_i2c2_tx.Init.Mode                = DMA_NORMAL;
        hdma_i2c2_tx.Init.Priority            = DMA_PRIORITY_LOW;
        hdma_i2c2_tx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
        if (HAL_DMA_Init(&hdma_i2c2_tx) != HAL_OK) Error_Handler();
        __HAL_LINKDMA(hi2c, hdmatx, hdma_i2c2_tx);

        HAL_NVIC_SetPriority(DMA1_Stream7_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(DMA1_Stream7_IRQn);
        HAL_NVIC_SetPriority(I2C2_EV_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(I2C2_EV_IRQn);
        HAL_NVIC_SetPriority(I2C2_ER_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(I2C2_ER_IRQn);
    }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C2) {
        __HAL_RCC_I2C2_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOF, GPIO_PIN_0 | GPIO_PIN_1);
        HAL_NVIC_DisableIRQ(I2C2_EV_IRQn);
        HAL_NVIC_DisableIRQ(I2C2_ER_IRQn);
    }
}

/* PG14 = USART6_TX (D1), PG9 = USART6_RX (D0), AF8 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio = {0};
    if (huart->Instance == USART6) {
        __HAL_RCC_USART6_CLK_ENABLE();
        __HAL_RCC_GPIOG_CLK_ENABLE();
        gpio.Pin       = GPIO_PIN_14 | GPIO_PIN_9;
        gpio.Mode      = GPIO_MODE_AF_PP;
        gpio.Pull      = GPIO_PULLUP;            /* RX ne lebegjen, ha a kábel nincs bedugva */
        gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        gpio.Alternate = GPIO_AF8_USART6;
        HAL_GPIO_Init(GPIOG, &gpio);

        HAL_NVIC_SetPriority(USART6_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(USART6_IRQn);
    }
}
