#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "app_types.h"
#include "tasks/task_app_fsm.h"
#include "driver/uart.h"

static const char *TAG = "MAIN";

// Cambiar a 0 cuando reemplacemos los simuladores por tareas reales (Etapas 2 a 4)
#define ENABLE_STAGE1_SIM   1

// Estructura persistente (NUNCA declararla local dentro de app_main)
static app_queues_t g_queues;

#if ENABLE_STAGE1_SIM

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

static void task_mock_led(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;
    led_cmd_t cmd;

    while (1) {
        if (xQueueReceive(q->led_cmd_q, &cmd, portMAX_DELAY) == pdPASS) {
            switch (cmd.pattern) {
                case LED_PAT_BOOT:    ESP_LOGI("MOCK_LED", "* Patron: BOOT (barrido azul)"); break;
                case LED_PAT_IDLE:    ESP_LOGI("MOCK_LED", "* Patron: IDLE (respiracion tenue)"); break;
                case LED_PAT_PLAYING: ESP_LOGI("MOCK_LED", "* Patron: PLAYING (verde activo)"); break;
                case LED_PAT_PAUSED:  ESP_LOGI("MOCK_LED", "* Patron: PAUSED (ambar lento)"); break;
                case LED_PAT_VOLUME:  ESP_LOGI("MOCK_LED", "* Patron: BARRA VOLUMEN (%u%%)", (unsigned)cmd.value); break;
                case LED_PAT_ERROR:   ESP_LOGI("MOCK_LED", "* Patron: ERROR (3 destellos rojos)"); break;
            }
        }
    }
}

static void print_key_menu(void) {
    ESP_LOGI("CONSOLE_IN", "=== SIMULADOR POR TECLADO ===");
    ESP_LOGI("CONSOLE_IN", "[1] Tag A (Pista 1) | [2] Tag B (Pista 2) | [3] Tag invalido | [4] Quitar tag");
    ESP_LOGI("CONSOLE_IN", "[5/Espacio] Play/Pausa | [6/+] Vol+ | [7/-] Vol- | [8] Next | [9] Prev");
    ESP_LOGI("CONSOLE_IN", "[0] Fin de pista | [e] Error audio | [h] Mostrar menu");
}

static void task_console_inputs(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;
    app_event_t evt;

    vTaskDelay(pdMS_TO_TICKS(500));
    print_key_menu();

    if (!uart_is_driver_installed(UART_NUM_0)) {
        ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0));
    }

    while (1) {
        
        uint8_t byte = 0;
        int n = uart_read_bytes(UART_NUM_0, &byte, 1, portMAX_DELAY);
        if (n <= 0) {
            continue;
        }
        char ch = (char)byte;

        if (n <= 0) {
            vTaskDelay(pdMS_TO_TICKS(30));
            continue;
        }

        if (ch == '\r' || ch == '\n') {
            continue;
        }

        memset(&evt, 0, sizeof(evt));
        bool send_evt = true;

        switch (ch) {
            case '1': {
                const uint8_t uid_a[4] = {0xDE, 0xAD, 0xBE, 0xEF};
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid_a, 4);
                evt.data.uid.len = 4;
                ESP_LOGI("CONSOLE_IN", "[Tecla 1] -> Tarjeta A detectada");
                break;
            }
            case '2': {
                const uint8_t uid_b[4] = {0x11, 0x22, 0x33, 0x44};
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid_b, 4);
                evt.data.uid.len = 4;
                ESP_LOGI("CONSOLE_IN", "[Tecla 2] -> Tarjeta B detectada");
                break;
            }
            case '3': {
                const uint8_t uid_bad[4] = {0x99, 0x99, 0x99, 0x99};
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid_bad, 4);
                evt.data.uid.len = 4;
                ESP_LOGI("CONSOLE_IN", "[Tecla 3] -> Tarjeta desconocida");
                break;
            }
            case '4':
                evt.type = EVT_RFID_TAG_REMOVED;
                ESP_LOGI("CONSOLE_IN", "[Tecla 4] -> Tarjeta retirada");
                break;

            case '5':
            case ' ':
                evt.type = EVT_BTN_PLAY_PAUSE;
                ESP_LOGI("CONSOLE_IN", "[Tecla 5] -> Boton SW (Play/Pausa)");
                break;

            case '6':
            case '+':
                evt.type = EVT_JOY_DIR;
                evt.data.dir = DIR_NORTE;
                ESP_LOGI("CONSOLE_IN", "[Tecla 6] -> Joystick NORTE (Vol +)");
                break;

            case '7':
            case '-':
                evt.type = EVT_JOY_DIR;
                evt.data.dir = DIR_SUR;
                ESP_LOGI("CONSOLE_IN", "[Tecla 7] -> Joystick SUR (Vol -)");
                break;

            case '8':
                evt.type = EVT_JOY_DIR;
                evt.data.dir = DIR_ESTE;
                ESP_LOGI("CONSOLE_IN", "[Tecla 8] -> Joystick ESTE (Pista siguiente)");
                break;

            case '9':
                evt.type = EVT_JOY_DIR;
                evt.data.dir = DIR_OESTE;
                ESP_LOGI("CONSOLE_IN", "[Tecla 9] -> Joystick OESTE (Pista anterior)");
                break;

            case '0':
                evt.type = EVT_AUDIO_FINISHED;
                ESP_LOGI("CONSOLE_IN", "[Tecla 0] -> Fin de pista");
                break;

            case 'e':
            case 'E':
                evt.type = EVT_AUDIO_ERROR;
                ESP_LOGI("CONSOLE_IN", "[Tecla e] -> Error de audio");
                break;

            case 'h':
            case 'H':
            case '?':
                print_key_menu();
                send_evt = false;
                break;

            default:
                ESP_LOGW("CONSOLE_IN", "Tecla '%c' no asignada (presiona 'h' para ver el menu)", ch);
                send_evt = false;
                break;
        }

        if (send_evt) {
            if (xQueueSend(q->event_q, &evt, pdMS_TO_TICKS(50)) != pdPASS) {
                ESP_LOGW("CONSOLE_IN", "event_q llena, no se pudo encolar el evento");
            }
        }
    }
}

#endif // ENABLE_STAGE1_SIM

void app_main(void) {
    ESP_LOGI(TAG, "Iniciando Caja Musical (FreeRTOS - Etapa 1)");

    // 1. Crear colas de comunicacion
    g_queues.event_q     = xQueueCreate(16, sizeof(app_event_t));
    g_queues.audio_cmd_q = xQueueCreate(8,  sizeof(audio_cmd_t));
    g_queues.led_cmd_q   = xQueueCreate(8,  sizeof(led_cmd_t));

    if (!g_queues.event_q || !g_queues.audio_cmd_q || !g_queues.led_cmd_q) {
        ESP_LOGE(TAG, "Error critico creando colas FreeRTOS");
        return;
    }

    // 2. Lanzar la FSM en Core 0 (prioridad 5)
    xTaskCreatePinnedToCore(task_app_fsm, "app_fsm", 4096, &g_queues, 5, NULL, 0);

#if ENABLE_STAGE1_SIM
    // 3. Tareas simuladoras temporales (Core 1 salidas, Core 0 entradas)
    xTaskCreatePinnedToCore(task_mock_audio,     "mock_audio", 3072, &g_queues, 6, NULL, 1);
    xTaskCreatePinnedToCore(task_mock_led,       "mock_led",   3072, &g_queues, 2, NULL, 1);
    xTaskCreatePinnedToCore(task_console_inputs, "console_in", 4096, &g_queues, 3, NULL, 0);
#endif
}