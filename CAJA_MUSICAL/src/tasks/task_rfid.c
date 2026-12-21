#include "task_rfid.h"
#include "app_types.h"
#include "drivers/rc522.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "TASK_RFID";

#define RFID_POLL_MS        150
#define RFID_REMOVE_MISSES  6   // ~900 ms sin lectura para evitar falsos retiros


static void log_uid(const uint8_t *uid, uint8_t len) {
    if (len == 4) {
        ESP_LOGI(TAG, "Tag 4B -> {0x%02X, 0x%02X, 0x%02X, 0x%02X}",
                 uid[0], uid[1], uid[2], uid[3]);
    } else if (len == 7) {
        ESP_LOGI(TAG, "Tag 7B -> {0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X}",
                 uid[0], uid[1], uid[2], uid[3], uid[4], uid[5], uid[6]);
    }
}

void task_rfid(void *pvParameters) {
    const app_queues_t *q = (const app_queues_t *)pvParameters;

    uint8_t ver = 0;
    if (rc522_init(&ver) != ESP_OK) {
        ESP_LOGE(TAG, "RC522 no detectado (ver=0x%02X). Revisa SPI2 y 3.3V.", ver);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "RC522 listo (ver=0x%02X). Acerca tarjeta 4B o sticker 7B...", ver);

    bool tag_present = false;
    uint8_t last_uid[7] = { 0 };
    uint8_t last_len = 0;
    uint8_t miss_count = 0;

    while (1) {
        uint8_t uid[7] = { 0 };
        uint8_t len = 0;

        if (rc522_read_uid(uid, &len)) {
            miss_count = 0;

            bool is_new = (!tag_present) ||
                          (len != last_len) ||
                          (memcmp(uid, last_uid, len) != 0);

            if (is_new) {
                tag_present = true;
                last_len = len;
                memcpy(last_uid, uid, len);
                log_uid(uid, len);

                app_event_t evt;
                memset(&evt, 0, sizeof(evt));
                evt.type = EVT_RFID_TAG_DETECTED;
                memcpy(evt.data.uid.bytes, uid, len);
                evt.data.uid.len = len;
                xQueueSend(q->event_q, &evt, pdMS_TO_TICKS(50));
            }
        } else if (tag_present) {
            miss_count++;
            if (miss_count >= RFID_REMOVE_MISSES) {
                tag_present = false;
                last_len = 0;
                memset(last_uid, 0, sizeof(last_uid));

                app_event_t evt;
                memset(&evt, 0, sizeof(evt));
                evt.type = EVT_RFID_TAG_REMOVED;
                ESP_LOGI(TAG, "Tag retirado");
                xQueueSend(q->event_q, &evt, pdMS_TO_TICKS(50));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(RFID_POLL_MS));
    }
}