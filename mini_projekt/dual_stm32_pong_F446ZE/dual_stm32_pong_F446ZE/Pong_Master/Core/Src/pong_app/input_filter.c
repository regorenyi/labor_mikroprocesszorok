#include "input_filter.h"
void InputFilter_Init(InputFilter *f, uint16_t initial) {
    if (!f) return;
    f->filtered = initial > 4095u ? 4095u : initial;
    f->initialized = 1;
    f->last_y = 0;
}
uint8_t InputFilter_Update(InputFilter *f, uint16_t raw, uint8_t h, uint8_t paddle_h) {
    if (!f || h <= paddle_h) return 0;
    if (raw > 4095u) raw = 4095u;
    if (!f->initialized) InputFilter_Init(f, raw);
    /* EMA from the architecture notes: filtered = (3*filtered + raw)/4. */
    f->filtered = (uint16_t)((3u * f->filtered + raw) / 4u);
    uint8_t y = (uint8_t)(((uint32_t)f->filtered * (h-paddle_h)) / 4095u);
    /* One-pixel deadband reduces visible jitter. */
    if (y > f->last_y + 1u || y + 1u < f->last_y) f->last_y = y;
    return f->last_y;
}
