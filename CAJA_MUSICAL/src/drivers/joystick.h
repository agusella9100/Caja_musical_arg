#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdbool.h>
#include "driver/gpio.h"
#include "esp_err.h"

esp_err_t joystick_init(void);
esp_err_t joystick_attach_sw_isr(gpio_isr_t isr_handler, void *arg);
int       joystick_read_x_avg(int samples);
int       joystick_read_y_avg(int samples);
bool      joystick_is_sw_pressed(void);

#endif // JOYSTICK_H