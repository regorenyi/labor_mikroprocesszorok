#ifndef OLED_CONF_H
#define OLED_CONF_H

#define OLED_I2C_ADDR          (0x3C << 1)   /* HAL 8 bites forma */
#define OLED_WIDTH             128
#define OLED_HEIGHT            64
#define OLED_FLIP              1             /* 1: A1/C8 (általános modulok), 0: 180 fokkal elforgatva */
#define OLED_I2C_TIMEOUT_MS    50
#define OLED_FLUSH_TIMEOUT_MS  100           /* ennél tovább tartó DMA átvitel = hiba */

#endif
