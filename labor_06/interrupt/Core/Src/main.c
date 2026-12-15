/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body - Labor 06: ADC (Polling, IT, Averaging)
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OLED.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 1: Megszakitásos (Interrupt) uzemmod | 0: Blokkoló (Polling) uzemmod */
#define USE_INTERRUPT_MODE   1

/* ADC konstansok (12-bit felbontas, V_REF = 3.3 V) */
#define ADC_MAX_VALUE        4095.0f
#define ADC_VREF_V           3.3f
#define ADC_VREF_MV          3300UL

/* Mozgoatlagszuro ablakmerete */
#define AVG_WINDOW_SIZE      16U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint32_t adc_raw = 0;
volatile uint32_t adc_avg = 0;
volatile uint8_t  adc_conv_done = 0;

static uint16_t avg_buffer[AVG_WINDOW_SIZE] = {0};
static uint32_t avg_sum = 0;
static uint8_t  avg_index = 0;
static uint8_t  avg_count = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static uint32_t ADC_UpdateMovingAverage(uint16_t new_sample);
static uint32_t ADC_ReadPolling(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
  * @brief  Mozgoatlagolo szuro frissitese uj ADC mintaval.
  */
static uint32_t ADC_UpdateMovingAverage(uint16_t new_sample)
{
  if (avg_count < AVG_WINDOW_SIZE)
  {
    avg_buffer[avg_index] = new_sample;
    avg_sum += new_sample;
    avg_count++;
  }
  else
  {
    avg_sum -= avg_buffer[avg_index];
    avg_buffer[avg_index] = new_sample;
    avg_sum += new_sample;
  }

  avg_index = (avg_index + 1U) % AVG_WINDOW_SIZE;
  return (avg_sum / avg_count);
}

/**
  * @brief  Egyetlen ADC konverzio vegrehajtasa blokkolo (Polling) modban.
  */
static uint32_t ADC_ReadPolling(void)
{
  uint32_t val = 0;

  HAL_ADC_Start(&hadc1);
  if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
  {
    val = HAL_ADC_GetValue(&hadc1);
  }
  HAL_ADC_Stop(&hadc1);

  return val;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */

  OLED_Init();

  char line_buf[24];

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#if (USE_INTERRUPT_MODE == 1)
    /* Megszakitásos meres inditasa (eredmeny a HAL_ADC_ConvCpltCallback-ben) */
    adc_conv_done = 0;
    HAL_ADC_Start_IT(&hadc1);

    /* A CPU itt mas feladatot is vegezhet; megvarjuk az aktualis mintat */
    while (adc_conv_done == 0)
    {
      __NOP();
    }
#else
    /* Blokkolo (Polling) meres */
    adc_raw = ADC_ReadPolling();
    adc_avg = ADC_UpdateMovingAverage((uint16_t)adc_raw);
#endif

    /* Feszultseg szamitasa: U = (ADC / 4095) * 3.3 V */
    uint32_t current_raw = adc_raw;
    uint32_t current_avg = adc_avg;
    uint32_t voltage_mv  = (current_avg * ADC_VREF_MV) / 4095UL;
    uint32_t v_int       = voltage_mv / 1000UL;
    uint32_t v_frac      = voltage_mv % 1000UL;

    /* OLED kijelzes: nyers vs. atlagolt ertek es feszultseg osszehasonlitasa */
    OLED_Fill(Black);

#if (USE_INTERRUPT_MODE == 1)
    OLED_SetCursor(2, 0);
    OLED_WriteString("ADC [IT+AVG]", Font_7x10, White);
#else
    OLED_SetCursor(2, 0);
    OLED_WriteString("ADC [POLL+AVG]", Font_7x10, White);
#endif

    snprintf(line_buf, sizeof(line_buf), "Raw:%4lu Avg:%4lu", current_raw, current_avg);
    OLED_SetCursor(2, 16);
    OLED_WriteString(line_buf, Font_7x10, White);

    snprintf(line_buf, sizeof(line_buf), "%lu.%03lu V (%lumV)", v_int, v_frac, voltage_mv);
    OLED_SetCursor(2, 34);
    OLED_WriteString(line_buf, Font_7x10, White);

    OLED_UpdateScreen();

    HAL_Delay(100);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 64;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV4;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
  if (hadc->Instance == ADC1)
  {
    /* Konverzio eredmenyenek kiolvasasa es atlagolasa */
    uint32_t sample = HAL_ADC_GetValue(hadc);
    adc_raw = sample;
    adc_avg = ADC_UpdateMovingAverage((uint16_t)sample);
    adc_conv_done = 1;
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
