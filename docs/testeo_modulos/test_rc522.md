### `docs/testeo_modulos/test_rc522.md`

```markdown
# Test 01: Lector RFID RC522 (`test_rc522`)

Validación del lector RFID de 13,56 MHz mediante el driver **SPI maestro nativo de ESP-IDF**, sin dependencias de librerías de Arduino.

## Hardware y conexiones

| Pin en RC522 | Pin en ESP32-S3 | Macro (`pins.h`) | Notas |
| :--- | :---: | :--- | :--- |
| `3.3V` | `3V3` | — | **Estricto 3,3 V** (5 V daña el módulo) |
| `GND` | `GND` | — | Masa común |
| `RST` | GPIO 9 | `PIN_RC522_RST` | Reset por hardware |
| `SDA` (CS) | GPIO 10 | `PIN_RC522_CS` | Selección de esclavo SPI |
| `MOSI` | GPIO 11 | `PIN_RC522_MOSI` | Datos ESP32 → RC522 |
| `SCK` | GPIO 12 | `PIN_RC522_CLK` | Reloj SPI |
| `MISO` | GPIO 13 | `PIN_RC522_MISO` | Datos RC522 → ESP32 |
| `IRQ` | *Sin conectar* | — | No utilizado en modo polling |

## Dependencias entre archivos

* **Llamado desde:** `src/main.c` con `#define ACTIVE_TEST TEST_RC522` y `#include "tests/test_rc522.h"`.
* **Registro de compilación:** `"tests/test_rc522.c"` en `src/CMakeLists.txt`.
* **Headers incluidos por `test_rc522.c`:**
  * `"test_rc522.h"` y `"pins.h"` (definición de interfaz y pines).
  * `"driver/spi_master.h"` y `"driver/gpio.h"` (periférico SPI2 y pin `RST`).
  * `"freertos/FreeRTOS.h"`, `"freertos/task.h"` y `"esp_log.h"` (temporización y consola).

## Funciones, parámetros y características clave

* **Inicialización SPI (`spi_bus_initialize` + `spi_bus_add_device`):**
  * Usa el host **SPI2 (`SPI2_HOST`)** del ESP32-S3 en modo SPI 0 (`CPOL=0, CPHA=0`) con el pin `PIN_RC522_CS` gestionado por el driver SPI.
  * Realiza el pulso inicial de reset sobre `PIN_RC522_RST` y configura los registros internos del chip MFRC522 (temporizador, modulación ASK 100 %, ganancia y encendido de antena).
* **Lectura de registros y comandos ISO 14443A:**
  * Transferencias full-duplex por SPI aplicando la máscara de dirección del MFRC522 (bit 7 en `1` para lectura, `0` para escritura, dirección desplazada 1 bit a la izquierda).
  * Secuencia de detección: envío de `REQA` (`0x26`) para despertar tags en el campo RF, seguido del procedimiento de anticolisión (`SEL_CL1` para UIDs de 4 bytes y cascada `SEL_CL2` cuando aparece el *Cascade Tag* `0x88` en UIDs de 7 bytes).
* **Punto de entrada (`void test_rc522_run(void)`):**
  * Inicializa el bus y el lector, luego entra en un bucle periódico (`vTaskDelay`) escaneando etiquetas y mostrando por monitor serial (`ESP_LOGI`) el tipo y el UID completo en hexadecimal.

## Resultados verificados

* Lectura estable de tarjetas/llaveros **MIFARE Classic (UID de 4 bytes)**.
* Lectura estable de etiquetas/stickers **NTAG213 (UID de 7 bytes)**.