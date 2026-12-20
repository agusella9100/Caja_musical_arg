#include "task_app_fsm.h"
#include "app_types.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "esp_log.h"

static const char *TAG = "APP_FSM";

#define DEFAULT_VOLUME_PCT  50
#define VOLUME_STEP_PCT     10
#define MAX_TRACKS          2

// Tabla de asociación: UID RFID -> Pista de audio
typedef struct {
    uint8_t uid[7];
    uint8_t uid_len;
    uint8_t track_id;
    const char *label;
} tag_map_t;

static const tag_map_t TAG_MAP[] = {
    { .uid = {0xDE, 0xAD, 0xBE, 0xEF}, .uid_len = 4, .track_id = 1, .label = "Tarjeta A (Pista 1)" },
    { .uid = {0x11, 0x22, 0x33, 0x44}, .uid_len = 4, .track_id = 2, .label = "Tarjeta B (Pista 2)" },
};

static const char *state_to_str(app_state_t st) {
    switch (st) {
        case STATE_INIT:    return "INIT";
        case STATE_IDLE:    return "IDLE";
        case STATE_PLAYING: return "PLAYING";
        case STATE_PAUSED:  return "PAUSED";
        case STATE_ERROR:   return "ERROR";
        default:            return "UNKNOWN";
    }
}

static int find_track_by_uid(const uint8_t *uid, uint8_t len) {
    size_t count = sizeof(TAG_MAP) / sizeof(TAG_MAP[0]);
    for (size_t i = 0; i < count; i++) {
        if (TAG_MAP[i].uid_len == len && memcmp(TAG_MAP[i].uid, uid, len) == 0) {
            return (int)TAG_MAP[i].track_id;
        }
    }
    return -1; // Tag no registrado
}

static void send_audio_cmd(const app_queues_t *q, audio_cmd_type_t type, uint8_t value) {
    audio_cmd_t cmd = { .type = type, .value = value };
    if (xQueueSend(q->audio_cmd_q, &cmd, pdMS_TO_TICKS(50)) != pdPASS) {
        ESP_LOGW(TAG, "Cola audio_cmd_q llena, se descarto comando %d", (int)type);
    }
}

static void send_led_cmd(const app_queues_t *q, led_pattern_t pattern, uint8_t value) {
    led_cmd_t cmd = { .pattern = pattern, .value = value };
    if (xQueueSend(q->led_cmd_q, &cmd, pdMS_TO_TICKS(50)) != pdPASS) {
        ESP_LOGW(TAG, "Cola led_cmd_q llena, se descarto patron %d", (int)pattern);
    }
}

static void set_state(app_state_t *current, app_state_t next, const app_queues_t *q) {
    if (*current == next) {
        return;
    }
    ESP_LOGI(TAG, "TRANSICION: %s -> %s", state_to_str(*current), state_to_str(next));
    *current = next;

    switch (next) {
        case STATE_IDLE:    send_led_cmd(q, LED_PAT_IDLE, 0);    break;
        case STATE_PLAYING: send_led_cmd(q, LED_PAT_PLAYING, 0); break;
        case STATE_PAUSED:  send_led_cmd(q, LED_PAT_PAUSED, 0);  break;
        case STATE_ERROR:   send_led_cmd(q, LED_PAT_ERROR, 0);   break;
        default: break;
    }
}

void task_app_fsm(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;

    app_state_t state = STATE_INIT;
    uint8_t volume_pct = DEFAULT_VOLUME_PCT;
    uint8_t current_track = 0;

    // Secuencia de arranque: LED boot -> volumen inicial -> IDLE
    send_led_cmd(q, LED_PAT_BOOT, 0);
    send_audio_cmd(q, AUDIO_CMD_SET_VOLUME, volume_pct);
    set_state(&state, STATE_IDLE, q);

    app_event_t evt;
    while (1) {
        // Duerme sin consumir CPU hasta recibir un evento
        if (xQueueReceive(q->event_q, &evt, portMAX_DELAY) != pdPASS) {
            continue;
        }

        switch (evt.type) {
            case EVT_RFID_TAG_DETECTED: {
                int track = find_track_by_uid(evt.data.uid.bytes, evt.data.uid.len);
                if (track > 0) {
                    current_track = (uint8_t)track;
                    ESP_LOGI(TAG, "Tag reconocido -> Pista %u", (unsigned)current_track);
                    send_audio_cmd(q, AUDIO_CMD_PLAY_TRACK, current_track);
                    set_state(&state, STATE_PLAYING, q);
                } else {
                    ESP_LOGW(TAG, "Tag desconocido!");
                    set_state(&state, STATE_ERROR, q);
                }
                break;
            }

            case EVT_BTN_PLAY_PAUSE:
                if (state == STATE_PLAYING) {
                    send_audio_cmd(q, AUDIO_CMD_PAUSE, 0);
                    set_state(&state, STATE_PAUSED, q);
                } else if (state == STATE_PAUSED) {
                    send_audio_cmd(q, AUDIO_CMD_RESUME, 0);
                    set_state(&state, STATE_PLAYING, q);
                } else {
                    ESP_LOGI(TAG, "Boton SW ignorado en estado %s", state_to_str(state));
                }
                break;

            case EVT_JOY_DIR:
                if (evt.data.dir == DIR_NORTE) {
                    volume_pct = (volume_pct + VOLUME_STEP_PCT <= 100) ? (volume_pct + VOLUME_STEP_PCT) : 100;
                    ESP_LOGI(TAG, "Volumen -> %u%%", (unsigned)volume_pct);
                    send_audio_cmd(q, AUDIO_CMD_SET_VOLUME, volume_pct);
                    send_led_cmd(q, LED_PAT_VOLUME, volume_pct);
                } else if (evt.data.dir == DIR_SUR) {
                    volume_pct = (volume_pct >= VOLUME_STEP_PCT) ? (volume_pct - VOLUME_STEP_PCT) : 0;
                    ESP_LOGI(TAG, "Volumen -> %u%%", (unsigned)volume_pct);
                    send_audio_cmd(q, AUDIO_CMD_SET_VOLUME, volume_pct);
                    send_led_cmd(q, LED_PAT_VOLUME, volume_pct);
                } else if (evt.data.dir == DIR_ESTE && state == STATE_PLAYING) {
                    current_track = (current_track % MAX_TRACKS) + 1;
                    ESP_LOGI(TAG, "Siguiente pista -> %u", (unsigned)current_track);
                    send_audio_cmd(q, AUDIO_CMD_PLAY_TRACK, current_track);
                } else if (evt.data.dir == DIR_OESTE && state == STATE_PLAYING) {
                    current_track = (current_track > 1) ? (current_track - 1) : MAX_TRACKS;
                    ESP_LOGI(TAG, "Pista anterior -> %u", (unsigned)current_track);
                    send_audio_cmd(q, AUDIO_CMD_PLAY_TRACK, current_track);
                }
                break;

            case EVT_AUDIO_FINISHED:
                ESP_LOGI(TAG, "Reproduccion finalizada");
                current_track = 0;
                set_state(&state, STATE_IDLE, q);
                break;

            case EVT_AUDIO_ERROR:
                ESP_LOGE(TAG, "Error reportado por subsistema de audio");
                set_state(&state, STATE_ERROR, q);
                break;

            case EVT_RFID_TAG_REMOVED:
                // Decisión de diseño: por ahora al retirar el tag la música sigue sonando
                ESP_LOGI(TAG, "Tag retirado (la reproduccion continua)");
                break;

            default:
                break;
        }
    }
}