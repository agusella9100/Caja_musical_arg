# Test 04: Joystick Analógico + Pulsador (`test_joystick`)

Validación de lectura de dos ejes analógicos (`VRX` y `VRY`) con **ADC1** nativo (`esp_adc/adc_oneshot.h`) y un botón pulsador (`SW`) con *pull-up* interno en ESP-IDF v6.

## Hardware y conexiones

| Pin en Joystick | Conexión en ESP32-S3 | Macro (`pins.h`) | Notas |
| :--- | :---: | :--- | :--- |
| `GND` | `GND` | — | Masa común |
| `+5V` | `3V3` | — | Alimentación segura para no exceder 3,3 V en el ADC |
| `VRX` | GPIO 4 (`ADC1_CH3`) | `PIN_JOY_VRX` | Eje horizontal (`OESTE` / `ESTE`) |
| `VRY` | GPIO 5 (`ADC1_CH4`) | `PIN_JOY_VRY` | Eje vertical (`NORTE` / `SUR`) |
| `SW` | GPIO 6 | `PIN_JOY_SW` | Pulsador digital activo en `LOW` (`PULLUP` interno) |

## Dependencias entre archivos

* **Llamado desde:** `src/main.c` con `#define ACTIVE_TEST TEST_JOYSTICK` y `#include "tests/test_joystick.h"`.
* **Registro de compilación:** `"tests/test_joystick.c"` en `SRCS` (`src/CMakeLists.txt`).
* **Headers incluidos por `test_joystick.c`:** `"test_joystick.h"`, `"pins.h"`, `"driver/gpio.h"`, `"esp_adc/adc_oneshot.h"`, `"freertos/FreeRTOS.h"`, `"freertos/task.h"`, `"esp_log.h"`.

## Parámetros de robustez y discriminación

| Parámetro | Valor | Función |
| :--- | :---: | :--- |
| `ADC_SAMPLES` | `16` | Lecturas promediadas (*oversampling*) por eje |
| `STABLE_READS` | `3` | Lecturas consecutivas iguales para confirmar cambio de dirección |
| `ADC_LOW_THRESH` / `ADC_HIGH_THRESH` | `1100` / `3000` | Umbrales con zona muerta central (ADC 12-bit: `0..4095`) |
| `BTN_DEBOUNCE_MS` | `50` | Antirrebote del pulsador `SW` |
| `LOOP_DELAY_MS` | `30` | Período del bucle de muestreo |

## Funcionamiento

* **Sección Botón `SW`:** detecta flanco de bajada con antirrebote de `50 ms` para alternar el estado del test entre **`PLAY`** (monitoreo activo) y **`PAUSA`**.
* **Sección Ejes `VRX` / `VRY`:** solo en estado `PLAY`, promedia 16 lecturas por eje, clasifica las 8 direcciones (`NORTE`, `SUR`, `ESTE`, `OESTE`, diagonales y `CENTRO`) e imprime por monitor serial únicamente cuando la nueva dirección se mantiene estable 3 lecturas seguidas.