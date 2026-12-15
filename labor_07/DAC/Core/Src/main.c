/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body - Labor 07: DAC (Fix feszultseg es LUT szinusz)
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
#include "dac.h"
#include "i2c.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
#include <stdio.h>
#include "OLED.h"

#if defined(__has_include) && __has_include("tim.h")
#include "tim.h"
#define HAS_TIM_PERIPH 1
#else
#define HAS_TIM_PERIPH 0
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Uzemmod valasztas a README feladatai alapjan:
 * 1: Fix kimeneti feszultseg (1. Feladat - multimeters mereshez)
 * 2: 100 pontos szinuszjel szoftveres idozitessel, HAL_Delay(1) -> 10 Hz (2. Feladat / 1. modszer)
 * 3: 100 pontos szinuszjel hardveres Timer TRGO + DMA-val (2. Feladat / 2. modszer)
 */
#define DAC_MODE             2

/* Fix feszultseg beallitasa (1. Feladat: pl. 1.0f, 2.0f, 3.3f) */
#define FIXED_VOLTAGE_V      1.0f

/* DAC es LUT parameterek */
#define DAC_VREF_V           3.3f
#define DAC_MAX_CODE         4095U
#define SINE_SAMPLES         100U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint32_t sine_data[SINE_SAMPLES];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void GenerateSine(uint32_t *sine, uint32_t length);
static uint32_t DAC_VoltageToCode(float voltage_v);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
  * @brief  100 pontos szinusz Look-Up Table generalasa a README keplete alapjan:
  *         D[i] = (sin(2 * pi * i / length) + 1) * 2048  (12-bites 4095 korlattal)
  */
void GenerateSine(uint32_t *sine, uint32_t length)
{
  for (uint32_t i = 0; i < length; i++)
  {
    double val = (sin((2.0 * M_PI * (double)i) / (double)length) + 1.0) * 2048.0;
    if (val > (double)DAC_MAX_CODE)
    {
      val = (double)DAC_MAX_CODE;
    }
    sine[i] = (uint32_t)(val + 0.5);
  }
}

/**
  * @brief  Kimeneti feszultseg atszamitasa 12-bites DAC kodra: D = (Uout / Vref) * 4095
  */
static uint32_t DAC_VoltageToCode(float voltage_v)
{
  if (voltage_v <= 0.0f)
  {
    return 0U;
  }
  if (voltage_v >= DAC_VREF_V)
  {
    return DAC_MAX_CODE;
  }
  return (uint32_t)(((voltage_v / DAC_VREF_V) * (float)DAC_MAX_CODE) + 0.5f);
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
  MX_DAC_Init();
  MX_I2C2_Init();
#if (HAS_TIM_PERIPH == 1)
  MX_TIM6_Init(); /* Ha masik timert (pl. TIM2) allitottal be az .ioc-ban, ird at erre */
#endif
  /* USER CODE BEGIN 2 */

  OLED_Init();
  OLED_Fill(Black);

  char line_buf[24];

  /* 100 pontos szinusz tabla kiszamitasa */
  GenerateSine(sine_data, SINE_SAMPLES);

#if (DAC_MODE == 1)
  /* 1. Feladat: Fix kimeneti feszultseg beallitasa a PA4 (J2/2) labon */
  uint32_t d_bemenet = DAC_VoltageToCode(FIXED_VOLTAGE_V);
  uint32_t mv = (uint32_t)(FIXED_VOLTAGE_V * 1000.0f + 0.5f);

  HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
  HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, d_bemenet);

  OLED_SetCursor(2, 0);
  OLED_WriteString("DAC: FIX U_OUT", Font_7x10, White);
  snprintf(line_buf, sizeof(line_buf), "U = %lu.%03lu V", mv / 1000UL, mv % 1000UL);
  OLED_SetCursor(2, 16);
  OLED_WriteString(line_buf, Font_7x10, White);
  snprintf(line_buf, sizeof(line_buf), "Kod D = %lu", d_bemenet);
  OLED_SetCursor(2, 32);
  OLED_WriteString(line_buf, Font_7x10, White);
  OLED_UpdateScreen();

#elif (DAC_MODE == 2)
  /* 2. Feladat (1. modszer): DAC inditasa szoftveres pontrol-pontra lepteteshez */
  HAL_DAC_Start(&hdac, DAC_CHANNEL_1);

  OLED_SetCursor(2, 0);
  OLED_WriteString("DAC: SINUS (SW)", Font_7x10, White);
  OLED_SetCursor(2, 16);
  OLED_WriteString("100 pont, 1ms", Font_7x10, White);
  OLED_SetCursor(2, 32);
  OLED_WriteString("f = 10 Hz (PA4)", Font_7x10, White);
  OLED_UpdateScreen();

#elif (DAC_MODE == 3)
  /* 2. Feladat (2. modszer): Hardveres Timer TRGO + DMA szinusz generalas
   * CubeMX beallitas: DAC1 Out1 -> Trigger: Timer 6 Trigger Out event,
   * DMA Settings -> Circular, Word/HalfWord; TIM6 -> Trigger Event Selection: Update Event
   */
#if (HAS_TIM_PERIPH == 1)
  HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1, sine_data, SINE_SAMPLES, DAC_ALIGN_12B_R);
  HAL_TIM_Base_Start(&htim6);
#else
  /* Fallback, ha a Timer meg nincs engedelyezve az .ioc-ban */
  HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
#endif

  OLED_SetCursor(2, 0);
  OLED_WriteString("DAC: SINUS (TRGO)", Font_7x10, White);
  OLED_SetCursor(2, 16);
  OLED_WriteString("Timer + DMA", Font_7x10, White);
  OLED_SetCursor(2, 32);
  OLED_WriteString("PA4 (J2 pin 2)", Font_7x10, White);
  OLED_UpdateScreen();
#endif

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#if (DAC_MODE == 2)
    /* Pontrol pontra leptetes 1 ms kesleltetessel -> 100 * 1 ms = 100 ms periodus (10 Hz) */
    for (uint32_t i = 0; i < SINE_SAMPLES; i++)
    {
      HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, sine_data[i]);
      HAL_Delay(1);
    }
#else
    /* Fix feszultseg (1. mod) vagy DMA+Timer (3. mod) eseten a CPU szabadon marad */
    HAL_Delay(100);
#endif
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
