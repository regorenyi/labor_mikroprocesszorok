/* USER CODE BEGIN Header */
/**
  * @file           : main.c
  * @brief          : DAC + DMA + TIM2 TRGO: vicces alakzatok a szkopon
  *                   (szív / smiley XY módban, EKG YT módban)
  */
/* USER CODE END Header */
#include "main.h"
#include "dac.h"
#include "dma.h"
#include "tim.h"
#include "gpio.h"

/* USER CODE BEGIN Includes */
#include "math.h"
#include <stdint.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define FUNNY_HEART   1   /* XY: szív           */
#define FUNNY_SMILEY  2   /* XY: smiley         */
#define FUNNY_ECG     3   /* YT: EKG szívverés  */
#define FUNNY_MODE    FUNNY_SMILEY   /* <-- ezt válaszd */

#define POINTS        360
#define AMP           1850.0f       /* kitérés a 2048-as közép körül */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
static uint32_t x_data[POINTS];   /* DAC1 (PA4) */
static uint32_t y_data[POINTS];   /* DAC2 (PA5) */
/* USER CODE END PV */

void SystemClock_Config(void);

/* USER CODE BEGIN 0 */
/* -1..+1 -> 0..4095 */
static uint32_t to_code(float v)
{
	float c = 2048.0f + v * AMP;
	if (c < 0.0f)    c = 0.0f;
	if (c > 4095.0f) c = 4095.0f;
	return (uint32_t)(c + 0.5f);
}

static float gauss(float t, float c, float w)
{
	float d = (t - c) / w;
	return expf(-d * d);
}

/* Körív (cx,cy) középpont körül, cnt pont, a0..a1 szögtartomány [rad] */
static uint32_t put_arc(uint32_t *x, uint32_t *y, uint32_t k,
                        float cx, float cy, float r,
                        float a0, float a1, uint32_t cnt)
{
	for (uint32_t j = 0; j < cnt; j++)
	{
		float a = a0 + (a1 - a0) * (float)j / (float)cnt;
		x[k + j] = to_code(cx + r * cosf(a));
		y[k + j] = to_code(cy + r * sinf(a));
	}
	return k + cnt;
}

/* A "szinusz" generáló függvény: vicces alakzatot tölt az x / y tömbbe */
void GenerateSine(uint32_t *x, uint32_t *y, uint32_t n)
{
#if (FUNNY_MODE == FUNNY_HEART)
	for (uint32_t i = 0; i < n; i++)
	{
		float t  = 2.0f * (float)M_PI * (float)i / (float)n;
		float s  = sinf(t);
		float hx = 16.0f * s * s * s;
		float hy = 13.0f * cosf(t) - 5.0f * cosf(2.0f * t)
		         - 2.0f * cosf(3.0f * t) - cosf(4.0f * t);
		x[i] = to_code(hx / 17.0f);
		y[i] = to_code((hy + 2.5f) / 14.5f);
	}

#elif (FUNNY_MODE == FUNNY_SMILEY)
	const float PI2 = 2.0f * (float)M_PI;
	const float D2R = (float)M_PI / 180.0f;
	uint32_t k = 0;
	k = put_arc(x, y, k,  0.00f,  0.00f, 1.00f, 0.0f, PI2, 150);                  /* fej       */
	k = put_arc(x, y, k,  0.00f,  0.05f, 0.55f, 200.0f * D2R, 340.0f * D2R, 90);  /* száj      */
	k = put_arc(x, y, k, -0.35f,  0.35f, 0.10f, 0.0f, PI2, 60);                   /* bal szem  */
	k = put_arc(x, y, k,  0.35f,  0.35f, 0.10f, 0.0f, PI2, 60);                   /* jobb szem */
	(void)k;   /* k == 360 == POINTS */

#elif (FUNNY_MODE == FUNNY_ECG)
	for (uint32_t i = 0; i < n; i++)
	{
		float t = (float)i / (float)n;   /* 0..1 = egy szívverés */
		float v =  0.10f * gauss(t, 0.20f, 0.040f)   /* P */
		         - 0.12f * gauss(t, 0.37f, 0.012f)   /* Q */
		         + 1.00f * gauss(t, 0.40f, 0.012f)   /* R */
		         - 0.25f * gauss(t, 0.43f, 0.012f)   /* S */
		         + 0.25f * gauss(t, 0.65f, 0.060f);  /* T */
		y[i] = (uint32_t)(700.0f + v * 2800.0f);
		x[i] = y[i];
	}
#endif
}
/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_DMA_Init();      /* a DMA init a DAC/TIM init ELÖTT legyen */
  MX_DAC_Init();
  MX_TIM2_Init();

  /* USER CODE BEGIN 2 */
  GenerateSine(x_data, y_data, POINTS);

  HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1, x_data, POINTS, DAC_ALIGN_12B_R);
#if (FUNNY_MODE != FUNNY_ECG)
  HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_2, y_data, POINTS, DAC_ALIGN_12B_R);
#endif
  HAL_TIM_Base_Start(&htim2);   /* TRGO -> a csatornák egyszerre frissülnek */
  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */
    /* üres: a DMA mindent megcsinál */
    /* USER CODE END 3 */
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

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

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV4;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
