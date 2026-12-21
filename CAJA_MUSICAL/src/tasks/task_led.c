#include "task_led.h"
#include "app_types.h"
#include "drivers/led_ring.h"
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

static const char *TAG = "TASK_LED";

#define LED_FRAME_MS        40      // ~25 FPS
#define LED_MAX_BRIGHT      25      // Brillo seguro a 3.3V (~10%)
#define VOL_OVERLAY_FRAMES  38      // ~1.5 s mostrando la barra de volumen

// Onda triangular suave (0..max_val..0) para respiraciones sin usar sin()/float
static uint8_t triangle_wave(uint32_t step, uint32_t period, uint8_t min_val, uint8_t max_val) {
    uint32_t half = period / 2;
    uint32_t pos = step % period;
    uint32_t tri = (pos < half) ? pos : (period - pos);
    return (uint8_t)(min_val + ((tri * (max_val - min_val)) / half));
}

static void render_volume_bar(uint8_t vol_pct) {
    led_ring_clear();
    int lit = (vol_pct * LED_RING_NUM_LEDS + 50) / 100;
    if (vol_pct > 0 && lit == 0) lit = 1;
    if (lit > LED_RING_NUM_LEDS) lit = LED_RING_NUM_LEDS;

    for (int i = 0; i < lit; i++) {
        // Degradé simple: verde -> ámbar -> rojo según nivel
        if (i < 10) {
            led_ring_set_pixel(i, 0, LED_MAX_BRIGHT, 6);
        } else if (i < 14) {
            led_ring_set_pixel(i, LED_MAX_BRIGHT, 14, 0);
        } else {
            led_ring_set_pixel(i, LED_MAX_BRIGHT, 0, 0);
        }
    }
    led_ring_show();
}

static void render_base_pattern(led_pattern_t pat, uint32_t frame) {
    switch (pat) {
        case LED_PAT_BOOT: {
            int head = (int)(frame % LED_RING_NUM_LEDS);
            led_ring_clear();
            led_ring_set_pixel(head, 0, 8, LED_MAX_BRIGHT);
            led_ring_show();
            break;
        }
        case LED_PAT_IDLE: {
            uint8_t b = triangle_wave(frame, 80, 2, 16);
            led_ring_fill(0, b / 3, b);
            led_ring_show();
            break;
        }
        case LED_PAT_PLAYING: {
            int head = (int)((frame / 2) % LED_RING_NUM_LEDS);
            led_ring_clear();
            led_ring_set_pixel(head, 0, LED_MAX_BRIGHT, 4);
            led_ring_set_pixel((head + LED_RING_NUM_LEDS - 1) % LED_RING_NUM_LEDS, 0, 12, 2);
            led_ring_set_pixel((head + LED_RING_NUM_LEDS - 2) % LED_RING_NUM_LEDS, 0, 4, 0);
            led_ring_show();
            break;
        }
        case LED_PAT_PAUSED: {
            uint8_t a = triangle_wave(frame, 60, 3, LED_MAX_BRIGHT);
            led_ring_fill(a, (uint8_t)(a / 2), 0);
            led_ring_show();
            break;
        }
        case LED_PAT_ERROR: {
            bool on = ((frame / 6) % 2) == 0;
            led_ring_fill(on ? LED_MAX_BRIGHT : 0, 0, 0);
            led_ring_show();
            break;
        }
        default:
            led_ring_clear();
            led_ring_show();
            break;
    }
}

void task_led(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;

    if (led_ring_init() != ESP_OK) {
        ESP_LOGE(TAG, "Error inicializando anillo WS2812B (RMT)");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Anillo WS2812B listo (%d LEDs en RMT)", LED_RING_NUM_LEDS);

    led_pattern_t base_pat = LED_PAT_IDLE;
    uint8_t vol_pct = 50;
    uint32_t vol_overlay_frames = 0;
    uint32_t frame = 0;
    led_cmd_t cmd;

    while (1) {
        // Espera comando hasta 40 ms (0% CPU mientras espera; despierta al instante si llega orden)
        if (xQueueReceive(q->led_cmd_q, &cmd, pdMS_TO_TICKS(LED_FRAME_MS)) == pdPASS) {
            if (cmd.pattern == LED_PAT_VOLUME) {
                vol_pct = cmd.value;
                vol_overlay_frames = VOL_OVERLAY_FRAMES;
            } else {
                base_pat = cmd.pattern;
                vol_overlay_frames = 0;
                frame = 0;
            }
        }

        if (vol_overlay_frames > 0) {
            render_volume_bar(vol_pct);
            vol_overlay_frames--;
        } else {
            render_base_pattern(base_pat, frame);
            frame++;
        }
    }
}