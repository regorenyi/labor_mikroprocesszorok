#include "adc_pot.h"
#include "app_config.h"
#include <stdlib.h>

#define POT_RAW_MIN     64      /* a potméter végein kis holtsáv */
#define POT_RAW_MAX     4031
#define POT_SAMPLES     8
#define POT_DEADBAND    12      /* ADC lépés, ennél kisebb zajt nem követünk */

static ADC_HandleTypeDef *s_hadc;
static int32_t s_filt;          /* IIR-szűrt érték */
static int32_t s_commit;        /* holtsávval stabilizált érték */

static int32_t readRaw(int32_t fallback)
{
    uint32_t sum = 0;
    for (int i = 0; i < POT_SAMPLES; i++) {
        HAL_ADC_Start(s_hadc);
        if (HAL_ADC_PollForConversion(s_hadc, 2) != HAL_OK) {
            HAL_ADC_Stop(s_hadc);
            return fallback;
        }
        sum += HAL_ADC_GetValue(s_hadc);
        HAL_ADC_Stop(s_hadc);
    }
    return (int32_t)(sum / POT_SAMPLES);
}

void AdcPot_Init(ADC_HandleTypeDef *hadc)
{
    s_hadc = hadc;
    s_filt = readRaw(2048);
    s_commit = s_filt;
}

uint8_t AdcPot_GetPaddleY(void)
{
    int32_t raw = readRaw(s_filt);
    s_filt += (raw - s_filt) / 4;                       /* egyszerű IIR */
    if (abs(s_filt - s_commit) >= POT_DEADBAND) s_commit = s_filt;

    int32_t v = s_commit;
    if (v < POT_RAW_MIN) v = POT_RAW_MIN;
    if (v > POT_RAW_MAX) v = POT_RAW_MAX;
    /* y = (v - min) * (COURT_H - PADDLE_H) / (max - min) */
    return (uint8_t)(((uint32_t)(v - POT_RAW_MIN) * (COURT_H - PADDLE_H)) / (POT_RAW_MAX - POT_RAW_MIN));
}
