# Test 02: Anillo de LEDs WS2812B (`test_led_ring`)

Control de un anillo de **16 LEDs direccionables WS2812B** utilizando el periférico **RMT (Remote Control Transceiver)** nativo de ESP-IDF v5/v6, evitando librerías de terceros y librando a la CPU de generar los pulsos por software.

## Hardware y conexiones

El anillo posee 4 pads traseros: `5V`, `GND`, `DI` (suele leerse `OI` por la tipografía) y `DO`.

| Pad en el anillo | Pin en ESP32-S3 | Macro (`pins.h`) | Notas |
| :--- | :---: | :--- | :--- |
| `5V` | `3V3` (o `5V` dedicado) | — | Opera a 3,3 V con brillo acotado (`25/255`) |
| `GND` | `GND` | — | Masa común |
| `DI` (`OI`) | GPIO 14 | `PIN_LED_RING_DATA` | Entrada de datos desde el periférico RMT |
| `DO` | *Sin conectar* | — | Solo se usa para encadenar otro anillo |

## Dependencias entre archivos

* **Llamado desde:** `src/main.c` con `#define ACTIVE_TEST TEST_LED_RING` y `#include "tests/test_led_ring.h"`.
* **Registro de compilación:** `"tests/test_led_ring.c"` en `src/CMakeLists.txt`.
* **Headers incluidos por `test_led_ring.c`:**
  * `"test_led_ring.h"` y `"pins.h"` (firma pública y GPIO `PIN_LED_RING_DATA`).
  * `"driver/rmt_tx.h"` (creación del canal transmisor RMT y *bytes encoder*).
  * `<string.h>` (`memset` para limpiar el buffer de píxeles).
  * `"freertos/FreeRTOS.h"`, `"freertos/task.h"` y `"esp_log.h"`.

## Constantes y buffer de memoria

* `#define NUM_LEDS 16`: cantidad de LEDs físicos del anillo.
* `#define RMT_RES_HZ 10000000`: reloj del canal RMT a **10 MHz** ($\text{1 tick} = 100\text{ ns}$), que permite expresar con exactitud los tiempos del protocolo WS2812B.
* `static uint8_t led_pixels[NUM_LEDS * 3]`: buffer de 48 bytes en RAM con orden **GRB** (Verde, Rojo, Azul), que es el formato nativo del controlador WS2812B.

## Funciones y parámetros clave

### 1. Inicialización del periférico (`neopixel_init` / `led_ring_init`)
* **`rmt_tx_channel_config_t`:**
  * `.clk_src = RMT_CLK_SRC_DEFAULT`: deriva la señal del reloj APB interno del ESP32-S3.
  * `.gpio_num = PIN_LED_RING_DATA`: vincula el hardware RMT al GPIO 14.
  * `.mem_block_symbols = 64`: bloque mínimo de memoria dedicada del RMT para pulsos.
  * `.resolution_hz = RMT_RES_HZ`: resolución de 100 ns por tick.
  * `.trans_queue_depth = 4`: hasta 4 transmisiones encolables.
* **`rmt_bytes_encoder_config_t`:** traduce automáticamente cada byte en pulsos HIGH/LOW enviando primero el bit más significativo (`.flags.msb_first = 1`):
  * **Bit `0`:** `duration0 = 4` (`400 ns` HIGH) + `duration1 = 8` (`800 ns` LOW).
  * **Bit `1`:** `duration0 = 8` (`800 ns` HIGH) + `duration1 = 4` (`400 ns` LOW).
* **`rmt_enable(led_chan)`:** habilita el canal para empezar a transmitir.

### 2. Escritura de color (`neopixel_set_pixel` / `led_ring_set_pixel`)
* Recibe `(int idx, uint8_t r, uint8_t g, uint8_t b)`.
* Protege contra desbordamiento de índice (`idx < 0 || idx >= NUM_LEDS`).
* Asigna el color mapeando al orden GRB: `+0 = g`, `+1 = r`, `+2 = b`.

### 3. Transmisión por hardware (`neopixel_show` / `led_ring_show`)
* Configura `rmt_transmit_config_t tx_cfg = { .loop_count = 0 }` (envío único, sin repetición automática).
* Dispara `rmt_transmit(...)` para enviar los 48 bytes en segundo plano.
* Bloquea la tarea con `rmt_tx_wait_all_done(led_chan, portMAX_DELAY)` hasta completar el frame; la pausa posterior en LOW ($> 50\text{ }\mu\text{s}$) aplica el *latch* y actualiza todos los LEDs simultáneamente.

### 4. Secuencia principal (`void test_led_ring_run(void)`)
1. Barrido de un único LED verde recorriendo del índice `0` al `15` cada `100 ms` (limpiando el buffer con `memset(led_pixels, 0, sizeof(led_pixels))` en cada iteración).
2. Todos los LEDs en rojo (`600 ms`), luego todos en azul (`600 ms`) y finalmente todos apagados (`400 ms`).
3. Intensidad limitada a `25` sobre `255` (~10 %) para consumo seguro por USB y comodidad visual.

## Registro de diagnóstico de hardware

* Durante la primera puesta en marcha solo encendía el LED 1 (síntoma típico de corte en la línea en cascada `DOUT → DIN` entre el LED 1 y el LED 2 o soldadura fría en los pads del LED inicial).
* Tras verificar el capacitor de desacoplo vecino y reasentar el contacto en los pads del LED 1, el anillo completó todos los ciclos y se mantuvo estable tras múltiples cortes y reconexiones de alimentación. Si la falla reapareciera ante vibraciones del parlante en el gabinete final, la acción preventiva es retocar con flux y estaño las 4 patas del LED 1 y el pin `DIN` del LED 2.