#include "test_joystick.h"
#include "pins.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "JOYSTICK_TEST";

// defino los canales del adc1 del esp32 con un nombre identificativo a su pin del periferico
#define JOY_ADC_UNIT ADC_UNIT_1
#define JOY_CH_VRX ADC_CHANNEL_3 // gpio 4
#define JOY_CH_VRY ADC_CHANNEL_4 // gpio 5

// para que no agarre ruido, filtro muestras
#define ADC_SAMPLES 16 // leo 16 muestras para promediar
#define STABLE_READS 3 // lectura consecutivas con las que se decide que direccion es (2 de 3 para decidir)
#define LOOP_DELAY_MS 30 // periodo principal de muestreo (hace falta?)
#define BTN_DEBOUNCE_MS 50 // milisegundos que espera para leer y evitar el antirebote del boton sw

// Niveles del adc pero defino un thresshold para discernir (hay dos adc uno para norte y sur y el otro para este y oeste). Es como una grilla 3x3 donde el centro no decide nada y dsp esquinas es combinado de dos direcciones, centros laterales es coordenadas normales.
#define ADC_LOW_THRESH      1100
#define ADC_HIGH_THRESH     3000

typedef enum {
    DIR_CENTRO = 0,
    DIR_NORTE,
    DIR_SUR,
    DIR_ESTE,
    DIR_OESTE,
    DIR_NORESTE,
    DIR_NOROESTE,
    DIR_SURESTE,
    DIR_SUROESTE
} joy_dir_t;

static const char *dir_to_str(joy_dir_t dir) {
    switch (dir) {
        case DIR_NORTE:     return "NORTE";
        case DIR_SUR:       return "SUR";
        case DIR_ESTE:      return "ESTE";
        case DIR_OESTE:     return "OESTE";
        case DIR_NORESTE:   return "NORESTE";
        case DIR_NOROESTE:  return "NOROESTE";
        case DIR_SURESTE:   return "SURESTE";
        case DIR_SUROESTE:  return "SUROESTE";
        default:            return "CENTRO";
    }
}

static int read_adc_avg(adc_oneshot_unit_handle_t handle, adc_channel_t ch, int samples) {
    int32_t sum = 0;
    int valid = 0;
    for (int i = 0; i < samples; i++) {
        int val = 0;
        if (adc_oneshot_read(handle, ch, &val) == ESP_OK) {
            sum += val;
            valid++;
        }
    }
    return (valid > 0) ? (int)(sum / valid) : 2048;
}

static joy_dir_t classify_dir(int x, int y) {
    bool left  = (x < ADC_LOW_THRESH);
    bool right = (x > ADC_HIGH_THRESH);
    bool down    = (y < ADC_LOW_THRESH);   // Si Norte/Sur salen invertidos,
    bool up  = (y > ADC_HIGH_THRESH);  // invertí estas dos comparaciones

    if (up && right)   return DIR_NORESTE;
    if (up && left)    return DIR_NOROESTE;
    if (down && right) return DIR_SURESTE;
    if (down && left)  return DIR_SUROESTE;
    if (up)            return DIR_NORTE;
    if (down)          return DIR_SUR;
    if (right)         return DIR_ESTE;
    if (left)          return DIR_OESTE;
    return DIR_CENTRO;
}

void test_joystick_run(void) {
    // 1) Configurar botón SW con pull-up interno (presionado = 0)
    gpio_config_t btn_cfg = {
        .pin_bit_mask = (1ULL << PIN_JOY_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&btn_cfg));

    // 2) Configurar ADC1 (VRX y VRY)
    adc_oneshot_unit_handle_t adc_handle = NULL;
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = JOY_ADC_UNIT,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &adc_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,   // 12 bits (0..4095)
        .atten = ADC_ATTEN_DB_12,           // Rango completo ~0..3.3 V
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, JOY_CH_VRX, &chan_cfg));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, JOY_CH_VRY, &chan_cfg));

    ESP_LOGI(TAG, "Test de Joystick iniciado | Estado: PLAY | SW pausa/reanuda");

    bool paused = false;
    bool btn_prev_level = true;  // true = suelto (pull-up)
    joy_dir_t confirmed_dir = DIR_CENTRO;
    joy_dir_t candidate_dir = DIR_CENTRO;
    int stable_count = 0;

    while (1) {
        // --- Sección 1: Botón SW (Play / Pausa) ---
        bool btn_now = gpio_get_level(PIN_JOY_SW);
        if (btn_prev_level && !btn_now) {
            vTaskDelay(pdMS_TO_TICKS(BTN_DEBOUNCE_MS));
            if (gpio_get_level(PIN_JOY_SW) == 0) {
                paused = !paused;
                ESP_LOGI(TAG, "[BOTON SW] -> %s", paused ? "PAUSA" : "PLAY");
            }
        }
        btn_prev_level = btn_now;

        // --- Sección 2: Ejes VRX / VRY (solo cuando está en PLAY) ---
        if (!paused) {
            int raw_x = read_adc_avg(adc_handle, JOY_CH_VRX, ADC_SAMPLES);
            int raw_y = read_adc_avg(adc_handle, JOY_CH_VRY, ADC_SAMPLES);
            joy_dir_t detected = classify_dir(raw_x, raw_y);

            if (detected == candidate_dir) {
                if (stable_count < STABLE_READS) {
                    stable_count++;
                }
            } else {
                candidate_dir = detected;
                stable_count = 1;
            }

            if (stable_count >= STABLE_READS && candidate_dir != confirmed_dir) {
                confirmed_dir = candidate_dir;
                ESP_LOGI(TAG, "[DIRECCION] %-9s | VRX=%4d | VRY=%4d",
                         dir_to_str(confirmed_dir), raw_x, raw_y);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(LOOP_DELAY_MS));
    }
}