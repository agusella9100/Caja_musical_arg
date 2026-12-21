#include "joystick.h"
#include "pins.h"
#include <stdint.h>
#include "esp_adc/adc_oneshot.h"

// Canales ADC1 para GPIO 4 (VRX) y GPIO 5 (VRY) en ESP32-S3
#define JOY_ADC_UNIT    ADC_UNIT_1
#define JOY_CH_VRX      ADC_CHANNEL_3
#define JOY_CH_VRY      ADC_CHANNEL_4

static adc_oneshot_unit_handle_t s_adc_handle = NULL;

esp_err_t joystick_init(void) {
    // 1. Botón SW con pull-up interno e interrupción por flanco de bajada
    gpio_config_t btn_cfg = {
        .pin_bit_mask = (1ULL << PIN_JOY_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    esp_err_t err = gpio_config(&btn_cfg);
    if (err != ESP_OK) return err;

    // 2. Configurar ADC1 (12 bits, rango ~0..3.3V)
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = JOY_ADC_UNIT,
    };
    err = adc_oneshot_new_unit(&unit_cfg, &s_adc_handle);
    if (err != ESP_OK) return err;

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    err = adc_oneshot_config_channel(s_adc_handle, JOY_CH_VRX, &chan_cfg);
    if (err != ESP_OK) return err;

    return adc_oneshot_config_channel(s_adc_handle, JOY_CH_VRY, &chan_cfg);
}

esp_err_t joystick_attach_sw_isr(gpio_isr_t isr_handler, void *arg) {
    esp_err_t err = gpio_install_isr_service(0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    return gpio_isr_handler_add(PIN_JOY_SW, isr_handler, arg);
}

static int read_channel_avg(adc_channel_t ch, int samples) {
    int32_t sum = 0;
    int valid = 0;
    for (int i = 0; i < samples; i++) {
        int val = 0;
        if (adc_oneshot_read(s_adc_handle, ch, &val) == ESP_OK) {
            sum += val;
            valid++;
        }
    }
    return (valid > 0) ? (int)(sum / valid) : 2048;
}

int joystick_read_x_avg(int samples) {
    return read_channel_avg(JOY_CH_VRX, samples);
}

int joystick_read_y_avg(int samples) {
    return read_channel_avg(JOY_CH_VRY, samples);
}

bool joystick_is_sw_pressed(void) {
    return (gpio_get_level(PIN_JOY_SW) == 0);
}