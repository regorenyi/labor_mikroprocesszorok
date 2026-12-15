
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "gpio.h"

/* USER CODE BEGIN Includes */
#include "OLED.h"
#include "stdio.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* USER CODE BEGIN PV */
#define ADC_USE_IT   1      /* 0 = polling, 1 = interrupt */
#define AVG_SIZE     25     /* mozgóátlag ablakmérete */

volatile uint32_t adc = 0;        /* nyers ADC eredmény */
volatile uint8_t  adc_ready = 0;  /* a callback ezzel jelez: kész a minta */
uint8_t  adc_busy = 0;            /* épp fut-e konverzió (IT módban) */
uint32_t adc_avg = 0;             /* átlagolt érték */
uint32_t adc_buf[AVG_SIZE] = {0}; /* az utolsó 25 minta */
uint8_t  adc_idx = 0;             /* hova írjuk a következő mintát */
/* USER CODE END PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE BEGIN 0 */
static uint32_t Avg_Update(uint32_t sample)
{
  static uint32_t sum = 0;   /* futó összeg */
  static uint8_t  cnt = 0;   /* hány minta van eddig a pufferben */

  sum -= adc_buf[adc_idx];          /* kiesik a legrégebbi minta */
  adc_buf[adc_idx] = sample;        /* beírjuk az újat a helyére */
  sum += sample;                    /* hozzáadjuk az összeghez */
  adc_idx = (adc_idx + 1) % AVG_SIZE;   /* mutató léptetése, 25 után vissza 0-ra */
  if (cnt < AVG_SIZE) cnt++;        /* indulásnál csak a meglévő mintákból átlagol */
  return sum / cnt;
}
/* USER CODE END 0 */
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
  /* USER CODE BEGIN 2 */
  OLED_Init();

  char adc_char[11];       /* szövegpuffer a kijelzőhöz */
  uint32_t last_draw = 0;  /* mikor frissítettük utoljára a kijelzőt */
  /* USER CODE END 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  /* Start the conversion in blocking mode */
	  /* USER CODE BEGIN 3 */
	  #if ADC_USE_IT
	      /* --- Interrupt mód --- */
	      if (!adc_busy)                 /* ha nem fut konverzió, indítunk egyet */
	      {
	        adc_busy = 1;
	        HAL_ADC_Start_IT(&hadc1);    /* indítás, utána a CPU szabad */
	      }
	      if (adc_ready)                 /* a callback jelezte: megvan az eredmény */
	      {
	        adc_ready = 0;
	        adc_busy  = 0;               /* jöhet a következő konverzió */
	        adc_avg   = Avg_Update(adc); /* átlag frissítése */
	      }
	  #else
	      /* --- Polling mode --- */
	      HAL_ADC_Start(&hadc1);
	      if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
	      {
	        adc     = HAL_ADC_GetValue(&hadc1);
	        adc_avg = Avg_Update(adc);
	      }
	      HAL_ADC_Stop(&hadc1);
	  #endif

	      /* --- Kijelző frissítése 200 ms-onként --- */
	      if (HAL_GetTick() - last_draw >= 200)
	      {
	        last_draw = HAL_GetTick();

	        OLED_Fill(Black);

	        sprintf(adc_char, "raw %d", (uint16_t)adc);
	        OLED_SetCursor(2, 0);
	        OLED_WriteString(adc_char, Font_11x18, White);

	        sprintf(adc_char, "avg %d", (uint16_t)adc_avg);
	        OLED_SetCursor(2, 18);
	        OLED_WriteString(adc_char, Font_11x18, White);

	        /* mV = ADC * 3300 / 4095 */
	        sprintf(adc_char, "%dmV", (uint16_t)((adc_avg * 3300UL) / 4095UL));
	        OLED_SetCursor(2, 36);
	        OLED_WriteString(adc_char, Font_11x18, White);

	        OLED_UpdateScreen();
	      }
	  /* USER CODE END 3 */
  }
  /* USER CODE END 3 */
}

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
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1)
  {
    adc = HAL_ADC_GetValue(hadc);  /* eredmény kiolvasása */
    adc_ready = 1;                 /* jelzés a főprogramnak */
  }
}
/* USER CODE END 4 */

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
