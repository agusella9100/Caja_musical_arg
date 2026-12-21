#include "task_app_fsm.h"
#include "app_types.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "APP_FSM";

#define DEFAULT_VOLUME_PCT  50
#define VOLUME_STEP_PCT     10
#define ERROR_TIMEOUT_MS    3000    // Tiempo en STATE_ERROR antes de volver al estado previo

// Tabla de asociación: UID RFID -> Pista de audio
typedef struct {
    uint8_t uid[7];
    uint8_t uid_len;
    uint8_t track_id;
    const char *label;
} tag_map_t;

static const tag_map_t TAG_MAP[] = {
    // Tags MIFARE 4 bytes
    { .uid = {0xA2, 0x64, 0x97, 0x1A},                   .uid_len = 4, .track_id = 1,  .label = "Tag 4B #1 (Pista 1)" },
    { .uid = {0x52, 0x97, 0x46, 0x1B},                   .uid_len = 4, .track_id = 2,  .label = "Tag 4B #2 (Pista 2)" },

    // Stickers NTAG213 7 bytes
    { .uid = {0x53, 0xCF, 0x74, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 3,  .label = "NTAG #1 (Pista 3)" },
    { .uid = {0x53, 0x61, 0x68, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 4,  .label = "NTAG #2 (Pista 4)" },
    { .uid = {0x53, 0x31, 0x61, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 5,  .label = "NTAG #3 (Pista 5)" },
    { .uid = {0x53, 0xF0, 0x57, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 6,  .label = "NTAG #4 (Pista 6)" },
    { .uid = {0x53, 0xC1, 0x50, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 7,  .label = "NTAG #5 (Pista 7)" },
    { .uid = {0x53, 0x30, 0x45, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 8,  .label = "NTAG #6 (Pista 8)" },
    { .uid = {0x53, 0x53, 0x40, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 9,  .label = "NTAG #7 (Pista 9)" },
    { .uid = {0x53, 0x78, 0x37, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 10, .label = "NTAG #8 (Pista 10)" },
    { .uid = {0x53, 0x55, 0x30, 0x66, 0x15, 0x00, 0x01}, .uid_len = 7, .track_id = 11, .label = "NTAG #9 (Pista 11)" },
};

#define MAX_TRACKS  ((uint8_t)(sizeof(TAG_MAP) / sizeof(TAG_MAP[0])))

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

static const tag_map_t *find_tag_by_uid(const uint8_t *uid, uint8_t len) {
    for (size_t i = 0; i < (sizeof(TAG_MAP) / sizeof(TAG_MAP[0])); i++) {
        if (TAG_MAP[i].uid_len == len && memcmp(TAG_MAP[i].uid, uid, len) == 0) {
            return &TAG_MAP[i];
        }
    }
    return NULL;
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

static void enter_temp_error(app_state_t *state,
                             app_state_t *return_state,
                             int64_t *error_deadline_us,
                             app_state_t fallback_state,
                             const app_queues_t *q) {
    if (*state != STATE_ERROR) {
        *return_state = fallback_state;
    }
    *error_deadline_us = esp_timer_get_time() + ((int64_t)ERROR_TIMEOUT_MS * 1000LL);
    set_state(state, STATE_ERROR, q);
}

void task_app_fsm(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;

    app_state_t state = STATE_INIT;
    app_state_t return_state = STATE_IDLE;
    int64_t error_deadline_us = 0;
    uint8_t volume_pct = DEFAULT_VOLUME_PCT;
    uint8_t current_track = 0;

    // Secuencia de arranque: LED boot -> volumen inicial -> IDLE
    send_led_cmd(q, LED_PAT_BOOT, 0);
    send_audio_cmd(q, AUDIO_CMD_SET_VOLUME, volume_pct);
    set_state(&state, STATE_IDLE, q);

    app_event_t evt;
    while (1) {
        // Si estamos en ERROR, dormimos solo hasta el vencimiento del timeout
        TickType_t wait_ticks = portMAX_DELAY;
        if (state == STATE_ERROR) {
            int64_t now_us = esp_timer_get_time();
            if (now_us >= error_deadline_us) {
                ESP_LOGI(TAG, "Fin de aviso ERROR -> restaurando estado %s", state_to_str(return_state));
                set_state(&state, return_state, q);
                continue;
            }
            int64_t rem_ms = (error_deadline_us - now_us + 999) / 1000;
            wait_ticks = pdMS_TO_TICKS((uint32_t)rem_ms);
            if (wait_ticks == 0) wait_ticks = 1;
        }

        if (xQueueReceive(q->event_q, &evt, wait_ticks) != pdPASS) {
            continue; // Venció el timeout de ERROR: se procesa al reiniciar el while
        }

        switch (evt.type) {
            case EVT_RFID_TAG_DETECTED: {
                const tag_map_t *tag = find_tag_by_uid(evt.data.uid.bytes, evt.data.uid.len);
                if (tag != NULL) {
                    bool same_track = (tag->track_id == current_track);

                    if (same_track && (state == STATE_PLAYING || state == STATE_PAUSED)) {
                        ESP_LOGI(TAG, "Mismo tag (%s) en estado %s -> ignorado",
                                 tag->label, state_to_str(state));
                    } else if (same_track && state == STATE_ERROR &&
                               (return_state == STATE_PLAYING || return_state == STATE_PAUSED)) {
                        ESP_LOGI(TAG, "Mismo tag (%s) cancela aviso ERROR -> restaurando %s",
                                 tag->label, state_to_str(return_state));
                        set_state(&state, return_state, q);
                    } else {
                        current_track = tag->track_id;
                        ESP_LOGI(TAG, "Tag reconocido: %s -> Pista %u", tag->label, (unsigned)current_track);
                        send_audio_cmd(q, AUDIO_CMD_PLAY_TRACK, current_track);
                        set_state(&state, STATE_PLAYING, q);
                    }
                } else {
                    ESP_LOGW(TAG, "Tag desconocido! Aviso de error por %d ms", ERROR_TIMEOUT_MS);
                    app_state_t fallback = (state == STATE_PLAYING || state == STATE_PAUSED)
                                           ? state : STATE_IDLE;
                    enter_temp_error(&state, &return_state, &error_deadline_us, fallback, q);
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
                } else if (state == STATE_ERROR) {
                    ESP_LOGI(TAG, "Boton SW cancela aviso ERROR -> volviendo a %s", state_to_str(return_state));
                    set_state(&state, return_state, q);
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
                } else if (evt.data.dir == DIR_ESTE) {
                    if (state == STATE_PLAYING) {
                        current_track = (current_track % MAX_TRACKS) + 1;
                        ESP_LOGI(TAG, "Siguiente pista -> %u", (unsigned)current_track);
                        send_audio_cmd(q, AUDIO_CMD_PLAY_TRACK, current_track);
                    } else {
                        ESP_LOGI(TAG, "Siguiente pista ignorada en estado %s", state_to_str(state));
                    }
                } else if (evt.data.dir == DIR_OESTE) {
                    if (state == STATE_PLAYING) {
                        current_track = (current_track > 1) ? (current_track - 1) : MAX_TRACKS;
                        ESP_LOGI(TAG, "Pista anterior -> %u", (unsigned)current_track);
                        send_audio_cmd(q, AUDIO_CMD_PLAY_TRACK, current_track);
                    } else {
                        ESP_LOGI(TAG, "Pista anterior ignorada en estado %s", state_to_str(state));
                    }
                }
                break;

            case EVT_AUDIO_FINISHED:
                ESP_LOGI(TAG, "Reproduccion finalizada");
                current_track = 0;
                set_state(&state, STATE_IDLE, q);
                break;

            case EVT_AUDIO_ERROR:
                ESP_LOGE(TAG, "Error reportado por subsistema de audio");
                current_track = 0;
                enter_temp_error(&state, &return_state, &error_deadline_us, STATE_IDLE, q);
                break;

            case EVT_RFID_TAG_REMOVED:
                ESP_LOGI(TAG, "Tag retirado (la reproduccion continua)");
                break;

            default:
                break;
        }
    }
}