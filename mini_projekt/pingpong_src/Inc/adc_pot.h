#ifndef ADC_POT_H
#define ADC_POT_H

#include "main.h"

void    AdcPot_Init(ADC_HandleTypeDef *hadc);
/* Szűrt potméter-állás -> ütő felső pixele (0 .. COURT_H - PADDLE_H).
   A 3V3 felé tekerve az ütő lefelé megy. */
uint8_t AdcPot_GetPaddleY(void);

#endif
