#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// =========================================================
// 1. Estados globales de la Máquina de Estados (FSM)
// =========================================================
typedef enum {
    STATE_INIT = 0,
    STATE_IDLE,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_ERROR
} app_state_t;

// =========================================================
// 2. Direcciones del Joystick (4 cardinales + centro)
// =========================================================
typedef enum {
    DIR_CENTRO = 0,
    DIR_NORTE,      // Subir volumen
    DIR_SUR,        // Bajar volumen
    DIR_ESTE,       // Pista siguiente
    DIR_OESTE       // Pista anterior
} joy_dir_t;

// =========================================================
// 3. Eventos de ENTRADA (Productores -> task_app_fsm)
// =========================================================
typedef enum {
    EVT_NONE = 0,
    EVT_RFID_TAG_DETECTED,
    EVT_RFID_TAG_REMOVED,
    EVT_JOY_DIR,
    EVT_BTN_PLAY_PAUSE,
    EVT_AUDIO_FINISHED,
    EVT_AUDIO_ERROR
} app_event_type_t;

typedef struct {
    app_event_type_t type;
    union {
        struct {
            uint8_t bytes[7];
            uint8_t len;
        } uid;
        joy_dir_t dir;
    } data;
} app_event_t;

// =========================================================
// 4. Comandos de SALIDA (task_app_fsm -> task_audio)
// =========================================================
typedef enum {
    AUDIO_CMD_PLAY_TRACK = 0,
    AUDIO_CMD_PAUSE,
    AUDIO_CMD_RESUME,
    AUDIO_CMD_STOP,
    AUDIO_CMD_SET_VOLUME
} audio_cmd_type_t;

typedef struct {
    audio_cmd_type_t type;
    uint8_t value;  // track_id (en PLAY_TRACK) o volumen 0..100 (en SET_VOLUME)
} audio_cmd_t;

// =========================================================
// 5. Comandos de SALIDA (task_app_fsm -> task_led)
// =========================================================
typedef enum {
    LED_PAT_BOOT = 0,
    LED_PAT_IDLE,
    LED_PAT_PLAYING,
    LED_PAT_PAUSED,
    LED_PAT_VOLUME,
    LED_PAT_ERROR
} led_pattern_t;

typedef struct {
    led_pattern_t pattern;
    uint8_t value;  // Ej: porcentaje de volumen (0..100) para LED_PAT_VOLUME
} led_cmd_t;

// =========================================================
// 6. Paquete de colas compartido entre tareas
// =========================================================
typedef struct {
    QueueHandle_t event_q;      // Cola de app_event_t
    QueueHandle_t audio_cmd_q;  // Cola de audio_cmd_t
    QueueHandle_t led_cmd_q;    // Cola de led_cmd_t
} app_queues_t;

#endif // APP_TYPES_H