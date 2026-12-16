#include "test_led_ring.h"
#include "pins.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/rmt_tx.h" // es para usar el periferico RMT nativo de ESP-IDF v5, sin otras librerias externas.
#include "esp_log.h"

static const char *TAG = "NEOPIXEL_TEST";

#define NUM_LEDS        16     // Ajustar esto por la cantidad de LEDs de tu anillo/tira
#define RMT_RES_HZ      10000000 // 10 MHz -> 1 tick = 100 ns ¿hace falta esta tasa de frecuencia para resolucion?

static rmt_channel_handle_t led_chan = NULL;
static rmt_encoder_handle_t bytes_encoder = NULL;
static uint8_t led_pixels[NUM_LEDS * 3]; // Orden GRB para WS2812B (modelo del led rgb). Array con cada elemento un pixel R,G,B * n_leds
static void neopixel_init(void) {
    rmt_tx_channel_config_t tx_chan_cfg = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = PIN_LED_RING_DATA,
        .mem_block_symbols = 64,
        .resolution_hz = RMT_RES_HZ,
        .trans_queue_depth = 4,
    };
    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_cfg, &led_chan)); // to do : entender bien la estructura que inicializa, que parametros involucra

    // Tiempos WS2812B a 10 MHz:
    // Bit 0: 400 ns HIGH + 800 ns LOW | Bit 1: 800 ns HIGH + 400 ns LOW --> ver DS capaz aclara estos tiempos y como moldearlos
    rmt_bytes_encoder_config_t bytes_cfg = {
        .bit0 = { .duration0 = 4, .level0 = 1, .duration1 = 8, .level1 = 0 },
        .bit1 = { .duration0 = 8, .level0 = 1, .duration1 = 4, .level1 = 0 },
        .flags.msb_first = 1,
    };
    ESP_ERROR_CHECK(rmt_new_bytes_encoder(&bytes_cfg, &bytes_encoder));
    ESP_ERROR_CHECK(rmt_enable(led_chan));
}

static void neopixel_set_pixel(int idx, uint8_t r, uint8_t g, uint8_t b) {
    if (idx < 0 || idx >= NUM_LEDS) return;
    led_pixels[idx * 3 + 0] = g;
    led_pixels[idx * 3 + 1] = r;
    led_pixels[idx * 3 + 2] = b;
} // aca entiendo que pasa por cada "elemento de led_pixels" y luego a cada led grb particular (+0 +1 +2) para indicar su color

static void neopixel_show(void) {
    rmt_transmit_config_t tx_cfg = { .loop_count = 0 };
    ESP_ERROR_CHECK(rmt_transmit(led_chan, bytes_encoder, led_pixels, sizeof(led_pixels), &tx_cfg));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(led_chan, portMAX_DELAY));
} // aca arma la confifuracion para transmitir per no le entiendo bien como lo hizo

void test_led_ring_run(void) {
    neopixel_init();
    ESP_LOGI(TAG, "Probando %d NeoPixels en GPIO %d a 3.3V...", NUM_LEDS, PIN_LED_RING_DATA);

    while (1) {
        // 1. Barrido LED por LED en verde
        for (int i = 0; i < NUM_LEDS; i++) {
            memset(led_pixels, 0, sizeof(led_pixels)); // que es memset?
            neopixel_set_pixel(i, 0, 25, 0); // pone el codigo para el index "i", (r,g,b) con r y b en 0 y g en el maximo de intensodad recomendado de 25
            neopixel_show();
            vTaskDelay(pdMS_TO_TICKS(100));
        }

        // 2. Todos rojo -> todos azul -> apagado
        for (int i = 0; i < NUM_LEDS; i++) neopixel_set_pixel(i, 25, 0, 0);
        neopixel_show();
        vTaskDelay(pdMS_TO_TICKS(600));

        for (int i = 0; i < NUM_LEDS; i++) neopixel_set_pixel(i, 0, 0, 25);
        neopixel_show();
        vTaskDelay(pdMS_TO_TICKS(600));

        memset(led_pixels, 0, sizeof(led_pixels));
        neopixel_show();
        vTaskDelay(pdMS_TO_TICKS(400));
    } // este es el loop principal
}