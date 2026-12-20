# Arquitectura del Proyecto Completo y Mapa de Pines

El objetivo final del proyecto **Caja Musical** es integrar lectura de tarjetas/tags NFC/RFID, reproducción de audio I2S, retroalimentación visual con un anillo de LEDs y controles físicos en un equipo autónomo basado en la arquitectura de **ESPuino**.

## Microcontrolador seleccionado

* **Placa:** ESP32-S3-DevKitC-1-N16R8 (chip ESP32-S3 QFN56, rev v0.2).
* **CPU:** Dual-core Xtensa LX7 a 240 MHz.
* **Memoria:** **16 MB Flash** + **8 MB PSRAM Octal** embebida (`AP_3v3`).
* **Puertos USB-C:**
  * **`USB` (USB-Serial/JTAG nativo):** utilizado para carga de firmware y monitor serial (`COM11` en el entorno actual).
  * **`UART`:** puerto serie alternativo mediante puente USB-UART.

## Criterio de alimentación

* Todos los módulos de lógica trabajan referenciados al riel de **3,3 V** y **GND común**.
* **Advertencia crítica:** el lector **RC522** soporta únicamente **3,3 V**. Nunca conectar 5 V al riel compartido con el RC522.
* El anillo **WS2812B** admite alimentación en **3,3 V** para pruebas de bajo brillo (`25/255`), aunque su tensión nominal de hoja de datos es **5 V** (en caso de requerir 5 V, se debe llevar una línea dedicada solo al pad `5V` del anillo compartiendo `GND`).

## Mapa consolidado de pines (`src/pins.h`)

| Subsistema | Macro en `pins.h` | GPIO ESP32-S3 | Función / Pin en módulo |
| :--- | :--- | :---: | :--- |
| **RFID RC522** | `PIN_RC522_RST` | 9 | `RST` (Reset físico) |
| **RFID RC522** | `PIN_RC522_CS` | 10 | `SDA` / `CS` (Chip Select SPI) |
| **RFID RC522** | `PIN_RC522_MOSI` | 11 | `MOSI` (Master Out Slave In) |
| **RFID RC522** | `PIN_RC522_CLK` | 12 | `SCK` (Reloj SPI) |
| **RFID RC522** | `PIN_RC522_MISO` | 13 | `MISO` (Master In Slave Out) |
| **Anillo LED** | `PIN_LED_RING_DATA` | 14 | `DI` (Data In, serigrafiado `OI`) |
| **Audio MAX98357A** | `PIN_I2S_BCLK` / `LRC` / `DOUT` | 15 / 16 / 17 | Bus I2S hacia amplificador |
| **Joystick / Botón** | `PIN_JOY_VRX` / `VRY` / `SW` | 4 / 5 / 6 | `ADC1_CH3`, `ADC1_CH4` y pulsador (`PULLUP`) |