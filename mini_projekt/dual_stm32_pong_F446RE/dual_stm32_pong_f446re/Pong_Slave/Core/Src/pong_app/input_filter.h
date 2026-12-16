#ifndef INPUT_FILTER_H
#define INPUT_FILTER_H
#include <stdint.h>
typedef struct { uint16_t filtered; uint8_t initialized; uint8_t last_y; } InputFilter;
void InputFilter_Init(InputFilter *f, uint16_t initial);
uint8_t InputFilter_Update(InputFilter *f, uint16_t raw_adc, uint8_t screen_h, uint8_t paddle_h);
#endif
