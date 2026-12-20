#include "test_audio.h"
#include "pins.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include "esp_log.h"

static const char *TAG = "AUDIO_TEST";

// Volumen inicial seguro (0 a 100). Subirlo de a poco para probar distorsión del parlante.
#define AUDIO_VOLUME_PCT    85
#define CHUNK_SAMPLES       512 // son los bloques en que fracciona para ... ???
// Ajustes rápidos para afinar el oído (0 a 100)
#define FILTER_LP_PCT     70 // Pasa-bajos: 100 = sin filtrar, menor = más suave/menos rasposo (probá 25..50)
#define FADE_SAMPLES    800  // ~50 ms a 16 kHz para evitar clicks al arrancar y terminar


// Símbolos generados por CMake/PlatformIO para src/tests/test_song.wav
extern const uint8_t test_song_wav_start[] asm("_binary_test_song_wav_start");
extern const uint8_t test_song_wav_end[]   asm("_binary_test_song_wav_end"); // convierte al lenguaje de ensamblador (assembly). Es necesario por la velocidad y control de ciclos asi se tiene un timing mas exacto


// creo la estructura para indicar la tasa de sampleo, numero de canales, cuantos bits es una muestra, pcm data (amplitudes crudas sin comprimir) y size (numero de bytes del bloque) es de estructura riff (archivo wav) 


typedef struct { 
    uint32_t sample_rate;
    uint16_t num_channels;
    uint16_t bits_per_sample;
    const uint8_t *pcm_data;
    size_t pcm_size;
} wav_info_t;

static i2s_chan_handle_t tx_handle = NULL;

static uint16_t read_u16_le(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t read_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool parse_wav(const uint8_t *buf, size_t len, wav_info_t *out) {
    if (len < 44 || memcmp(buf, "RIFF", 4) != 0 || memcmp(buf + 8, "WAVE", 4) != 0) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    size_t pos = 12;

    while (pos + 8 <= len) {
        uint32_t chunk_size = read_u32_le(buf + pos + 4);

        if (memcmp(buf + pos, "fmt ", 4) == 0 && chunk_size >= 16 && pos + 8 + chunk_size <= len) {
            uint16_t audio_fmt = read_u16_le(buf + pos + 8);
            if (audio_fmt != 1) return false; // Solo PCM sin compresión
            out->num_channels    = read_u16_le(buf + pos + 10);
            out->sample_rate     = read_u32_le(buf + pos + 12);
            out->bits_per_sample = read_u16_le(buf + pos + 22);
        } else if (memcmp(buf + pos, "data", 4) == 0) {
            out->pcm_data = buf + pos + 8;
            size_t avail = len - (pos + 8);
            out->pcm_size = (chunk_size <= avail) ? chunk_size : avail;
            break;
        }

        if (pos + 8 + chunk_size > len) break;
        pos += 8 + chunk_size + (chunk_size & 1);
    }

    return (out->pcm_data != NULL && out->pcm_size > 0 && out->bits_per_sample == 16);
}

static void audio_i2s_init(uint32_t sample_rate, uint16_t num_channels) {
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    chan_cfg.dma_desc_num = 8;     // Más descriptores para evitar micro-cortes
    chan_cfg.dma_frame_num = 512;  // Buffer más holgado por descriptor
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_handle, NULL));

    i2s_slot_mode_t slot_mode = (num_channels == 1) ? I2S_SLOT_MODE_MONO : I2S_SLOT_MODE_STEREO;
    i2s_std_slot_config_t slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, slot_mode);
    if (num_channels == 1) {
        slot_cfg.slot_mask = I2S_STD_SLOT_BOTH; // Replica mono en L y R para evitar pérdida de -6 dB
    }

    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate),
        .slot_cfg = slot_cfg,
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = PIN_I2S_BCLK,
            .ws   = PIN_I2S_LRC,
            .dout = PIN_I2S_DOUT,
            .din  = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false,
            },
        },
    };

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_handle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(tx_handle));
}

void test_audio_run(void) {
    size_t wav_len = (size_t)(test_song_wav_end - test_song_wav_start);
    wav_info_t wav;

    if (!parse_wav(test_song_wav_start, wav_len, &wav)) {
        ESP_LOGE(TAG, "WAV invalido o no es PCM 16-bit (tamano: %u bytes)", (unsigned)wav_len);
        while (1) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    ESP_LOGI(TAG, "WAV OK: %lu Hz | %u ch | %u-bit | %u bytes PCM | Vol: %d%%",
             (unsigned long)wav.sample_rate, wav.num_channels,
             wav.bits_per_sample, (unsigned)wav.pcm_size, AUDIO_VOLUME_PCT);

    audio_i2s_init(wav.sample_rate, wav.num_channels);


    int16_t chunk[CHUNK_SAMPLES];
    size_t total_samples = wav.pcm_size / 2;

    while (1) {
        ESP_LOGI(TAG, "Reproduciendo fragmento...");
        size_t idx = 0;

        // Estado de los filtros (se reinicia en cada reproducción)
        int32_t lp_state = 0;
        int32_t hp_prev_in = 0;
        int32_t hp_prev_out = 0;

        while (idx < total_samples) {
            size_t count = total_samples - idx;
            if (count > CHUNK_SAMPLES) count = CHUNK_SAMPLES;

            for (size_t i = 0; i < count; i++) {
                size_t sample_pos = idx + i;
                int32_t x = (int16_t)read_u16_le(wav.pcm_data + sample_pos * 2);

                // 1) Pasa-altos suave (quita DC y subgraves que hacen raspar el parlante)
                int32_t hp = x - hp_prev_in + (hp_prev_out * 97) / 100;
                hp_prev_in = x;
                hp_prev_out = hp;

                // 2) Pasa-bajos 1er orden (suaviza el grano/aliasing del 16 kHz)
                lp_state += ((hp - lp_state) * FILTER_LP_PCT) / 100;

                // 3) Volumen + fade-in / fade-out
                int32_t vol = AUDIO_VOLUME_PCT;
                if (sample_pos < FADE_SAMPLES) {
                    vol = (vol * (int32_t)sample_pos) / FADE_SAMPLES;
                } else if (total_samples - sample_pos < FADE_SAMPLES) {
                    vol = (vol * (int32_t)(total_samples - sample_pos)) / FADE_SAMPLES;
                }

                int32_t y = (lp_state * vol) / 100;

                // 4) Protección contra overflow / clipping duro
                if (y > 32767) y = 32767;
                if (y < -32768) y = -32768;

                chunk[i] = (int16_t)y;
            }

            size_t bytes_written = 0;
            ESP_ERROR_CHECK(i2s_channel_write(tx_handle, chunk, count * sizeof(int16_t),
                                              &bytes_written, portMAX_DELAY));
            idx += count;
        }

        ESP_LOGI(TAG, "Fin del fragmento. Pausa de 1.5 s...");
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}
