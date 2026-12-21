#ifndef LED_RING_H
#define LED_RING_H

#include <stdint.h>
#include "esp_err.h"

#define LED_RING_NUM_LEDS   16

esp_err_t led_ring_init(void);
void      led_ring_clear(void);
void      led_ring_set_pixel(int idx, uint8_t r, uint8_t g, uint8_t b);
void      led_ring_fill(uint8_t r, uint8_t g, uint8_t b);
void      led_ring_show(void);

#endif // LED_RING_H