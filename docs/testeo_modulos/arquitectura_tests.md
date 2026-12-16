# Arquitectura de `testeo_modulos` (`MODULE_TEST_CM`)

Antes de mezclar todos los periféricos en el firmware final, cada componente se prueba de forma aislada dentro del proyecto `MODULE_TEST_CM/`. Esto permite detectar errores de cableado, pines o drivers sin interferencia de otros módulos.

## Mapa de dependencias entre archivos

```text
MODULE_TEST_CM/
├── platformio.ini                ──► Define placa, framework (espidf) y flash (16MB)
├── sdkconfig.defaults            ──► Fuerza 16MB Flash + 8MB PSRAM Octal en ESP-IDF
└── src/
    ├── CMakeLists.txt            ──► Registra todos los .c que debe compilar CMake
    ├── pins.h                    ──► Única fuente de verdad de los GPIOs
    ├── main.c                    ──► Selector manual (#define ACTIVE_TEST ...)
    └── tests/
        ├── test_rc522.h          ──► Declara void test_rc522_run(void)
        ├── test_rc522.c          ──► Implementa prueba RFID (incluye pins.h + spi_master.h)
        ├── test_led_ring.h       ──► Declara void test_led_ring_run(void)
        └── test_led_ring.c       ──► Implementa prueba LEDs (incluye pins.h + rmt_tx.h)