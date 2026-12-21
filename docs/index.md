# Caja Musical (ESP32-S3)

Documentación de diseño, pruebas unitarias de hardware y flujo de desarrollo de una caja musical DIY basada en **ESP32-S3-N16R8** y el framework nativo **ESP-IDF** sobre PlatformIO.

## Organización de la documentación

* **Caja Musical (Proyecto Completo):** visión general del dispositivo integrado, especificaciones del microcontrolador, criterios de alimentación y mapa consolidado de pines.
* **Testeo de Módulos (`MODULE_TEST_CM/`):** pruebas aisladas de cada periférico antes de la integración final, con detalle de funciones, parámetros y dependencias entre archivos.
* **Guía y Machete de Trabajo:** paso a paso didáctico para crear y compilar pruebas desde cero, junto con los comandos esenciales de terminal (`penv`, PlatformIO, `esptool`, MkDocs y Git).

## Estado actual de validación

| Módulo | Periférico / Bus | Estado | Documento |
| :--- | :--- | :--- | :--- |
| Lector RFID RC522 | SPI2 (ESP-IDF nativo) | Validado (4 y 7 bytes) | [Test RC522](testeo_modulos/test_rc522.md) |
| Anillo LED 16x WS2812B | RMT TX (ESP-IDF nativo) | Validado | [Test LED Ring](testeo_modulos/test_led_ring.md) |
| Amplificador MAX98357A + Parlante | I2S | En ajuste (funciona, pulir clipping) | [Test Audio](testeo_modulos/test_audio.md) |
| Joystick / Botón | ADC1 + GPIO | En validación | [Test Joystick](testeo_modulos/test_joystick.md) |


## Avance del Proyecto Final (`CAJA_MUSICAL`)

* **Etapa 1 (Completada):** Esqueleto FreeRTOS con colas, FSM y simulador por teclado vía `UART0` — [Ver documentación](caja_musical/etapa1_freertos_simulacion.md).
* **Etapa 2A (Completada):** Integración real de Joystick (`ADC1` + ISR en `GPIO 6`), RFID RC522 (4 y 7 bytes), Anillo LED WS2812B (RMT) y FSM con recuperación automática de `STATE_ERROR` — [Ver documentación](caja_musical/etapa2_integracion_perifericos.md).
* **Etapa 2B (Próxima):** Integración de audio real I2S (`MAX98357A`).