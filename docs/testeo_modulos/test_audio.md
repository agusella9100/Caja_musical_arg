# Test 03: Amplificador MAX98357A y Parlante (`test_audio`)

Validación de la salida de audio I2S usando el driver nativo **`driver/i2s_std.h`** de ESP-IDF v6 con un fragmento WAV embebido directamente en la Flash del microcontrolador.

## Hardware y conexiones

| Pin en MAX98357A | Conexión en ESP32-S3 | Macro (`pins.h`) | Notas |
| :--- | :---: | :--- | :--- |
| `VIN` | `3V3` (pruebas) / `5V` dedicado | — | Agregar electrolítico entre `VIN` y `GND` |
| `GND` | `GND` | — | Masa común |
| `BCLK` | GPIO 15 | `PIN_I2S_BCLK` | Reloj de bits (Bit Clock) |
| `LRC` | GPIO 16 | `PIN_I2S_LRC` | Word Select (L/R) |
| `DIN` | GPIO 17 | `PIN_I2S_DOUT` | Datos desde ESP32 (`DOUT`) |
| `GAIN` | *Sin conectar* | — | Por defecto `9 dB` (unido a `VIN` baja a `6 dB`) |
| `SD` | *Sin conectar* | — | Mezcla mono automática `(L + R) / 2` |
| Bornera `+` / `-` | Parlante (`+` / `-`) | — | Salida diferencial Clase D (no unir `-` a `GND`) |

## Dependencias entre archivos

* **Llamado desde:** `src/main.c` con `#define ACTIVE_TEST TEST_AUDIO` y `#include "tests/test_audio.h"`.
* **Registro de compilación:** `"tests/test_audio.c"` en `SRCS` y `"tests/test_song.wav"` en `EMBED_FILES` (`src/CMakeLists.txt`).
* **Configuración en `platformio.ini`:** `board_build.embed_files = src/tests/test_song.wav`.
* **Archivo de audio:** `src/tests/test_song.wav` (recorte de 15 s, PCM 16-bit, mono, 16000 Hz, ~468 KB).

## Parámetros clave en `test_audio.c`

| Parámetro | Valor probado | Función |
| :--- | :---: | :--- |
| `AUDIO_VOLUME_PCT` | `100` (recomendado `80–85`) | Escalado de volumen por software |
| `CHUNK_SAMPLES` | `512` | Muestras procesadas por bloque (~32 ms a 16 kHz) |
| `FILTER_LP_PCT` | `70` | Filtro pasa-bajos digital de 1er orden (suaviza *aliasing*) |
| `FADE_SAMPLES` | `800` | Rampa de entrada/salida (~50 ms) para evitar *clicks* |
| `dma_desc_num` / `dma_frame_num` | `8` / `512` | Descriptores y tamaño de buffer DMA I2S |

## Hallazgos y pruebas realizadas

* El WAV original completo pesaba **22,48 MB** (`test_song_full.wav`), excediendo el límite de la partición de app. Se recortó con Python (`trim_wav.py`) a **15 s, mono, 16 kHz, 16-bit PCM**.
* Se expandió la tabla de particiones en `sdkconfig.defaults` agregando `CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y` (junto con `16MB Flash` y `8MB PSRAM Octal`).
* **Desacoplo de alimentación:** el audio presentaba rasposidad y *clicks* en transitorios por caídas de tensión en el protoboard. Al colocar un **capacitor electrolítico de 47 µF** entre `VIN` y `GND` del MAX98357A la mejora fue notable (el cerámico solo casi no aportó), permitiendo reproducir al 100 % de volumen con muy pocos *clippings*.

## Próximas mejoras pendientes (en pausa)

* Probar capacitor electrolítico de **220 µF a 470 µF** soldado o ubicado pegado a `VIN`/`GND` del amplificador.
* Reconversión del WAV con *resample* real y filtro *anti-aliasing* (Audacity o `ffmpeg`) a **22050 Hz / 24000 Hz** normalizado a **-3.0 dB**.
* Bajar `AUDIO_VOLUME_PCT` a `80–85` para dejar *headroom* y evaluar alimentación dedicada de `5V` en `VIN` (con `GAIN` a `6 dB`).