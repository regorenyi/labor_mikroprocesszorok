/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* Pergésmentesítés küszöbértéke (egymást követő azonos minták száma) */
#define DEBOUNCING_TRESHOLD 20

/* Futófény sebessége ms-ban */
#define FUTOFENY_DELAY 150

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
  * @brief  A 4 LED együttes vezérlése egy 4 bites minta alapján.
  * @param  pattern: 4 bites minta (bit3..bit0 -> LED1..LED4)
  * @note   A LED-ek közös katódosak: 1 = világít, 0 = nem világít.
  */
static void Set_LEDs(uint8_t pattern)
{
    HAL_GPIO_WritePin(HMI_LED_1_GPIO_Port, HMI_LED_1_Pin,
                      (pattern & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HMI_LED_2_GPIO_Port, HMI_LED_2_Pin,
                      (pattern & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HMI_LED_3_GPIO_Port, HMI_LED_3_Pin,
                      (pattern & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HMI_LED_4_GPIO_Port, HMI_LED_4_Pin,
                      (pattern & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
  * @brief  Futófény (ping-pong) algoritmus balra és jobbra.
  */
static void Run_Futofeny(void)
{
    /* Balra: LED1 -> LED2 -> LED3 -> LED4 */
    for (int i = 0; i < 4; i++)
    {
        Set_LEDs(1u << (3 - i));   // 0x08, 0x04, 0x02, 0x01
        HAL_Delay(FUTOFENY_DELAY);
    }

    /* Jobbra: LED4 -> LED3 -> LED2 -> LED1 */
    for (int i = 3; i >= 0; i--)
    {
        Set_LEDs(1u << (3 - i));
        HAL_Delay(FUTOFENY_DELAY);
    }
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
  /* USER CODE BEGIN 2 */
  /* --- Változók a pergésmentesítéshez és a számlálóhoz --- */
  uint32_t count_debounce = 0;          // egymást követő azonos állapotok száma
  uint8_t  previous_state_debounce;     // előző minta (pergésmentesítéshez)
  uint8_t  current_state_debounce = HAL_GPIO_ReadPin(HMI_BTN_1_GPIO_Port, HMI_BTN_1_Pin);

  uint8_t  previous_state_edge = HAL_GPIO_ReadPin(HMI_BTN_1_GPIO_Port, HMI_BTN_1_Pin);  // él-detektáláshoz
  uint32_t counter = 0;                 // 4 bites számláló (0..15)

  /* --- Módváltó változók --- */
  uint8_t  mode = 0;                    // 0 = futófény, 1 = számláló
  uint8_t  prev_btn = 0;                // az előző (pergésmentesített) gombállapot
  uint32_t press_count = 0;             // hány gombnyomás történt összesen
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* ============================================================
     *  GOMB BEOLVASÁSA PERGÉSMENTESÍTÉSSEL
     * ============================================================ */
    count_debounce = 0;

    while (count_debounce < DEBOUNCING_TRESHOLD)
    {
        previous_state_debounce = current_state_debounce;
        current_state_debounce  = HAL_GPIO_ReadPin(HMI_BTN_1_GPIO_Port, HMI_BTN_1_Pin);

        if (previous_state_debounce == current_state_debounce)
        {
            count_debounce++;
        }
        else
        {
            count_debounce = 0;   // eltért -> újraindítjuk a számlálást
        }
    }

    /* ============================================================
     *  ÉLDETEKTÁLÁS (felfutó él: 0 -> 1)
     * ============================================================ */
    if (current_state_debounce && !previous_state_edge)
    {
        press_count++;

        /* --- Módváltás minden 5. gombnyomásra --- */
        if ((press_count % 5) == 0)
        {
            mode = !mode;
            if (mode == 1)
            {
                counter = 0;
                Set_LEDs(0x00);   // számláló mód induláskor minden LED ki
            }
        }
        else if (mode == 1)
        {
            /* --- Számláló mód: léptetés és bináris kijelzés --- */
            counter = (counter + 1) & 0x0F;   // 0..15 tartományban marad
            Set_LEDs((uint8_t)counter);
        }
    }

    previous_state_edge = current_state_debounce;   // él-állapot frissítése

    /* ============================================================
     *  MÓD SZERINTI MŰKÖDÉS
     * ============================================================ */
    if (mode == 0)
    {
        /* --- 1. FELADAT: FUTÓFÉNY --- */
        Run_Futofeny();
    }
    else
    {
        /* --- 2. FELADAT: SZÁMLÁLÓ MÓD --- */
        /* A LED-ek a gombnyomásra frissülnek; itt csak rövid késleltetés,
           hogy a ciklus ne pörögjön feleslegesen. */
        HAL_Delay(10);
    }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
