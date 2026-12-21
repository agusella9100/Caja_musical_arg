#include "led_ring.h"
#include "pins.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "driver/rmt_tx.h"

#define RMT_RES_HZ  10000000 // 10 MHz -> 1 tick = 100 ns

static rmt_channel_handle_t s_led_chan = NULL;
static rmt_encoder_handle_t s_bytes_encoder = NULL;
static uint8_t s_pixels[LED_RING_NUM_LEDS * 3]; // Orden GRB para WS2812B

esp_err_t led_ring_init(void) {
    rmt_tx_channel_config_t tx_chan_cfg = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = PIN_LED_RING_DATA,
        .mem_block_symbols = 64,
        .resolution_hz = RMT_RES_HZ,
        .trans_queue_depth = 4,
    };
    esp_err_t err = rmt_new_tx_channel(&tx_chan_cfg, &s_led_chan);
    if (err != ESP_OK) return err;

    rmt_bytes_encoder_config_t bytes_cfg = {
        .bit0 = { .duration0 = 4, .level0 = 1, .duration1 = 8, .level1 = 0 },
        .bit1 = { .duration0 = 8, .level0 = 1, .duration1 = 4, .level1 = 0 },
        .flags.msb_first = 1,
    };
    err = rmt_new_bytes_encoder(&bytes_cfg, &s_bytes_encoder);
    if (err != ESP_OK) return err;

    err = rmt_enable(s_led_chan);
    if (err != ESP_OK) return err;

    led_ring_clear();
    led_ring_show();
    return ESP_OK;
}

void led_ring_clear(void) {
    memset(s_pixels, 0, sizeof(s_pixels));
}

void led_ring_set_pixel(int idx, uint8_t r, uint8_t g, uint8_t b) {
    if (idx < 0 || idx >= LED_RING_NUM_LEDS) return;
    s_pixels[idx * 3 + 0] = g;
    s_pixels[idx * 3 + 1] = r;
    s_pixels[idx * 3 + 2] = b;
}

void led_ring_fill(uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < LED_RING_NUM_LEDS; i++) {
        led_ring_set_pixel(i, r, g, b);
    }
}

void led_ring_show(void) {
    if (s_led_chan == NULL || s_bytes_encoder == NULL) return;
    rmt_transmit_config_t tx_cfg = { .loop_count = 0 };
    ESP_ERROR_CHECK(rmt_transmit(s_led_chan, s_bytes_encoder, s_pixels, sizeof(s_pixels), &tx_cfg));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(s_led_chan, portMAX_DELAY));
}