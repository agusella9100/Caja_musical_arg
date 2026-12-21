#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "app_types.h"
#include "tasks/task_app_fsm.h"
#include "tasks/task_joystick.h"
#include "tasks/task_rfid.h"
#include "tasks/task_led.h"

static const char *TAG = "MAIN";

// --- Interruptores de integración (Etapa 2) ---
#define ENABLE_JOYSTICK_TASK    1   // Hardware real: ADC1 + ISR en GPIO 6
#define ENABLE_RFID_TASK        1   // Hardware real: RC522 por SPI2
#define ENABLE_LED_TASK         1   // Hardware real: WS2812B por RMT
#define ENABLE_MOCK_AUDIO       1   // Mock temporal hasta Paso 2.4 (MAX98357A)
#define ENABLE_CONSOLE_SIM      0   // Teclado por UART0 como herramienta de diagnóstico

static app_queues_t g_queues;

#if ENABLE_MOCK_AUDIO
static void task_mock_audio(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;
    audio_cmd_t cmd;

    while (1) {
        if (xQueueReceive(q->audio_cmd_q, &cmd, portMAX_DELAY) == pdPASS) {
            switch (cmd.type) {
                case AUDIO_CMD_PLAY_TRACK: ESP_LOGI("MOCK_AUDIO", ">> PLAY pista %u", (unsigned)cmd.value); break;
                case AUDIO_CMD_PAUSE:      ESP_LOGI("MOCK_AUDIO", ">> PAUSE"); break;
                case AUDIO_CMD_RESUME:     ESP_LOGI("MOCK_AUDIO", ">> RESUME"); break;
                case AUDIO_CMD_STOP:       ESP_LOGI("MOCK_AUDIO", ">> STOP"); break;
                case AUDIO_CMD_SET_VOLUME: ESP_LOGI("MOCK_AUDIO", ">> VOLUMEN = %u%%", (unsigned)cmd.value); break;
            }
        }
    }
}
#endif

#if ENABLE_CONSOLE_SIM
static void print_key_menu(void) {
    ESP_LOGI("CONSOLE_IN", "=== CONSOLA DIAGNOSTICO UART0 ===");
    ESP_LOGI("CONSOLE_IN", "[1] Tag A | [2] Tag B | [3] Tag invalido | [4] Quitar tag");
    ESP_LOGI("CONSOLE_IN", "[5/Espacio] Play/Pausa | [6/+] Vol+ | [7/-] Vol- | [8] Next | [9] Prev");
    ESP_LOGI("CONSOLE_IN", "[0] Fin de pista | [e] Error audio | [h] Menu");
}

static void task_console_inputs(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;
    app_event_t evt;

    if (!uart_is_driver_installed(UART_NUM_0)) {
        ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0));
    }

    vTaskDelay(pdMS_TO_TICKS(500));
    print_key_menu();

    while (1) {
        uint8_t byte = 0;
        int n = uart_read_bytes(UART_NUM_0, &byte, 1, portMAX_DELAY);
        if (n <= 0) continue;

        char ch = (char)byte;
        if (ch == '\r' || ch == '\n') continue;

        memset(&evt, 0, sizeof(evt));
        bool send_evt = true;

        switch (ch) {
            case '1': {
                const uint8_t uid_a[4] = {0xDE, 0xAD, 0xBE, 0xEF};
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid_a, 4);
                evt.data.uid.len = 4;
                break;
            }
            case '2': {
                const uint8_t uid_b[4] = {0x11, 0x22, 0x33, 0x44};
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid_b, 4);
                evt.data.uid.len = 4;
                break;
            }
            case '3': {
                const uint8_t uid_bad[4] = {0x99, 0x99, 0x99, 0x99};
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid_bad, 4);
                evt.data.uid.len = 4;
                break;
            }
            case '4': evt.type = EVT_RFID_TAG_REMOVED; break;
            case '5':
            case ' ': evt.type = EVT_BTN_PLAY_PAUSE; break;
            case '6':
            case '+': evt.type = EVT_JOY_DIR; evt.data.dir = DIR_NORTE; break;
            case '7':
            case '-': evt.type = EVT_JOY_DIR; evt.data.dir = DIR_SUR; break;
            case '8': evt.type = EVT_JOY_DIR; evt.data.dir = DIR_ESTE; break;
            case '9': evt.type = EVT_JOY_DIR; evt.data.dir = DIR_OESTE; break;
            case '0': evt.type = EVT_AUDIO_FINISHED; break;
            case 'e':
            case 'E': evt.type = EVT_AUDIO_ERROR; break;
            case 'h':
            case 'H':
            case '?': print_key_menu(); send_evt = false; break;
            default:  send_evt = false; break;
        }

        if (send_evt) {
            xQueueSend(q->event_q, &evt, pdMS_TO_TICKS(50));
        }
    }
}
#endif

void app_main(void) {
    ESP_LOGI(TAG, "Iniciando Caja Musical (FreeRTOS - Etapa 2)");

    g_queues.event_q     = xQueueCreate(16, sizeof(app_event_t));
    g_queues.audio_cmd_q = xQueueCreate(8,  sizeof(audio_cmd_t));
    g_queues.led_cmd_q   = xQueueCreate(8,  sizeof(led_cmd_t));

    if (!g_queues.event_q || !g_queues.audio_cmd_q || !g_queues.led_cmd_q) {
        ESP_LOGE(TAG, "Error critico creando colas FreeRTOS");
        return;
    }

    // Cerebro (Core 0, prioridad 5)
    xTaskCreatePinnedToCore(task_app_fsm, "app_fsm", 4096, &g_queues, 5, NULL, 0);

    // Salidas (Core 1)
#if ENABLE_MOCK_AUDIO
    xTaskCreatePinnedToCore(task_mock_audio, "mock_audio", 3072, &g_queues, 6, NULL, 1);
#endif
#if ENABLE_LED_TASK
    xTaskCreatePinnedToCore(task_led, "led_ring", 4096, &g_queues, 2, NULL, 1);
#endif

    // Entradas (Core 0)
#if ENABLE_JOYSTICK_TASK
    xTaskCreatePinnedToCore(task_joystick, "joystick", 4096, &g_queues, 4, NULL, 0);
#endif
#if ENABLE_RFID_TASK
    xTaskCreatePinnedToCore(task_rfid, "rfid", 4096, &g_queues, 3, NULL, 0);
#endif
#if ENABLE_CONSOLE_SIM
    xTaskCreatePinnedToCore(task_console_inputs, "console_in", 4096, &g_queues, 2, NULL, 0);
#endif
}