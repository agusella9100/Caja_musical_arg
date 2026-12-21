#include "task_joystick.h"
#include "app_types.h"
#include "drivers/joystick.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "TASK_JOY";

#define ADC_SAMPLES         16
#define STABLE_READS        3
#define LOOP_DELAY_MS       30
#define ADC_CENTER          2048
#define ADC_LOW_THRESH      1100
#define ADC_HIGH_THRESH     3000
#define BTN_DEBOUNCE_MS     30
#define BTN_COOLDOWN_US     250000  // 250 ms mínimo entre pulsaciones válidas

static TaskHandle_t s_joy_task_handle = NULL;

static const char *dir_to_str(joy_dir_t dir) {
    switch (dir) {
        case DIR_NORTE:  return "NORTE";
        case DIR_SUR:    return "SUR";
        case DIR_ESTE:   return "ESTE";
        case DIR_OESTE:  return "OESTE";
        default:         return "CENTRO";
    }
}

// ISR en IRAM: solo despierta a task_joystick (nunca loguear ni bloquear acá)
static void IRAM_ATTR joy_sw_isr_handler(void *arg) {
    BaseType_t hpw = pdFALSE;
    if (s_joy_task_handle != NULL) {
        vTaskNotifyGiveFromISR(s_joy_task_handle, &hpw);
        if (hpw == pdTRUE) {
            portYIELD_FROM_ISR();
        }
    }
}

static joy_dir_t classify_cardinal_dir(int x, int y) {
    bool active_x = (x < ADC_LOW_THRESH || x > ADC_HIGH_THRESH);
    bool active_y = (y < ADC_LOW_THRESH || y > ADC_HIGH_THRESH);

    if (!active_x && !active_y) {
        return DIR_CENTRO;
    }

    int dx = abs(x - ADC_CENTER);
    int dy = abs(y - ADC_CENTER);

    // Resuelve diagonales tomando el eje más desplazado
    if (active_x && (!active_y || dx >= dy)) {
        return (x > ADC_HIGH_THRESH) ? DIR_ESTE : DIR_OESTE;
    }
    // Si Norte/Sur te quedan invertidos físicamente, intercambiá DIR_NORTE y DIR_SUR
    return (y < ADC_LOW_THRESH) ? DIR_NORTE : DIR_SUR;
}

void task_joystick(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;
    s_joy_task_handle = xTaskGetCurrentTaskHandle();

    if (joystick_init() != ESP_OK || joystick_attach_sw_isr(joy_sw_isr_handler, NULL) != ESP_OK) {
        ESP_LOGE(TAG, "Error inicializando joystick/ISR");
        vTaskDelete(NULL);
        return;
    }

    int init_x = joystick_read_x_avg(ADC_SAMPLES);
    int init_y = joystick_read_y_avg(ADC_SAMPLES);
    ESP_LOGI(TAG, "Joystick listo | Reposo inicial: %s (X=%4d, Y=%4d)",
             dir_to_str(classify_cardinal_dir(init_x, init_y)), init_x, init_y);

    joy_dir_t confirmed_dir = DIR_CENTRO;
    joy_dir_t candidate_dir = DIR_CENTRO;
    int stable_count = 0;
    int64_t last_btn_us = 0;

    while (1) {
        // Duerme hasta 30 ms, o despierta al instante si salta la ISR del botón SW
        uint32_t sw_notif = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(LOOP_DELAY_MS));

        if (sw_notif > 0) {
            int64_t now_us = esp_timer_get_time();
            if ((now_us - last_btn_us) >= BTN_COOLDOWN_US) {
                vTaskDelay(pdMS_TO_TICKS(BTN_DEBOUNCE_MS));
                if (joystick_is_sw_pressed()) {
                    last_btn_us = esp_timer_get_time();
                    app_event_t evt;
                    memset(&evt, 0, sizeof(evt));
                    evt.type = EVT_BTN_PLAY_PAUSE;
                    ESP_LOGI(TAG, "[ISR SW] -> EVT_BTN_PLAY_PAUSE");
                    xQueueSend(q->event_q, &evt, pdMS_TO_TICKS(50));
                }
                // Descarta rebotes que hayan entrado durante el debounce
                ulTaskNotifyTake(pdTRUE, 0);
            }
        }

        // Muestreo filtrado de ejes VRX / VRY
        int raw_x = joystick_read_x_avg(ADC_SAMPLES);
        int raw_y = joystick_read_y_avg(ADC_SAMPLES);
        joy_dir_t detected = classify_cardinal_dir(raw_x, raw_y);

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
            ESP_LOGI(TAG, "[EJE] %-6s (X=%4d, Y=%4d)", dir_to_str(confirmed_dir), raw_x, raw_y);

            if (confirmed_dir != DIR_CENTRO) {
                app_event_t evt;
                memset(&evt, 0, sizeof(evt));
                evt.type = EVT_JOY_DIR;
                evt.data.dir = confirmed_dir;
                xQueueSend(q->event_q, &evt, pdMS_TO_TICKS(50));
            }
        }
    }
}