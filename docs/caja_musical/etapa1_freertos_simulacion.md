# Etapa 1: Arquitectura FreeRTOS y Simulación por Teclado (`UART0`)

Primer hito funcional del proyecto **`CAJA_MUSICAL/`** en ESP-IDF v6 (PlatformIO), validando la comunicación desacoplada entre tareas FreeRTOS, las colas de eventos/comandos y la máquina de estados (FSM) **sin dependencias de hardware externo**, controlando todas las transiciones desde el teclado de la PC por el puerto serie `UART0`.

## Arquitectura de comunicación

Patrón **Productor → Cola → FSM → Consumidores** sin variables globales compartidas ni *superloop*:

```text
  [task_console_inputs (UART0)] ──► event_q (app_event_t) ──► [task_app_fsm] (Cerebro)
                                                                     │
                                               ┌─────────────────────┴─────────────────────┐
                                               ▼                                           ▼
                                         audio_cmd_q                                   led_cmd_q
                                      [task_mock_audio]                             [task_mock_led]



# Etapa 1: Arquitectura FreeRTOS y Simulación por Teclado (`UART0`)

Primer hito funcional del proyecto **`CAJA_MUSICAL/`** en ESP-IDF v6 (PlatformIO), validando la arquitectura orientada a eventos (**Productor → Cola → FSM → Consumidores**) en doble núcleo sin *superloop* ni dependencias de hardware externo.

---

## 1. Mapas del Sistema

### Mapa de Pines Consolidado (`src/pins.h`)

| Subsistema | Periférico / Bus | Macro | GPIO | Función / Notas |
| :--- | :--- | :--- | :---: | :--- |
| **RFID RC522** | SPI2 | `PIN_RC522_RST` | `9` | Reset por hardware |
| **RFID RC522** | SPI2 | `PIN_RC522_CS` | `10` | Chip Select (SS) |
| **RFID RC522** | SPI2 | `PIN_RC522_MOSI` | `11` | Master Out Slave In |
| **RFID RC522** | SPI2 | `PIN_RC522_CLK` | `12` | Reloj SPI |
| **RFID RC522** | SPI2 | `PIN_RC522_MISO` | `13` | Master In Slave Out |
| **Anillo LED WS2812B** | RMT TX | `PIN_LED_RING_DATA` | `14` | Línea de datos (16 LEDs) |
| **Audio MAX98357A** | I2S Estándar | `PIN_I2S_BCLK` | `15` | Bit Clock |
| **Audio MAX98357A** | I2S Estándar | `PIN_I2S_LRC` | `16` | Word Select (L/R) |
| **Audio MAX98357A** | I2S Estándar | `PIN_I2S_DOUT` | `17` | Datos PCM hacia el amplificador (`DIN`) |
| **Joystick** | ADC1 (`CH3`) | `PIN_JOY_VRX` | `4` | Eje horizontal (`OESTE` / `ESTE`) |
| **Joystick** | ADC1 (`CH4`) | `PIN_JOY_VRY` | `5` | Eje vertical (`NORTE` / `SUR`) |
| **Joystick** | GPIO Digital | `PIN_JOY_SW` | `6` | Pulsador activo en `LOW` (`PULLUP` interno) |

### Mapa de Estados de la FSM (`app_state_t`)

| Estado | Significado | Patrón LED enviado (`led_cmd_q`) | Comportamiento principal |
| :--- | :--- | :--- | :--- |
| `STATE_INIT` | Arranque del sistema | `LED_PAT_BOOT` | Fija volumen inicial (`50%`) y transiciona a `STATE_IDLE` |
| `STATE_IDLE` | En espera de tarjeta | `LED_PAT_IDLE` | Ignora Play/Pausa y Next/Prev; acepta volumen y tags |
| `STATE_PLAYING` | Reproduciendo pista | `LED_PAT_PLAYING` | Acepta pausa, volumen, cambio de pista y nuevo tag |
| `STATE_PAUSED` | Reproducción pausada | `LED_PAT_PAUSED` | Permite reanudar con `SW`, ajustar volumen o cambiar tag |
| `STATE_ERROR` | Tag inválido o fallo de audio | `LED_PAT_ERROR` | Señaliza error; se recupera al apoyar un tag válido o recibir `EVT_AUDIO_FINISHED` |

### Mapa de Contratos de Comunicación (`src/app_types.h`)

| Contrato (`enum` / `struct`) | Valores definidos | Carga útil (*payload*) | Dirección |
| :--- | :--- | :--- | :--- |
| `app_event_t` (`app_event_type_t`) | `EVT_NONE`, `EVT_RFID_TAG_DETECTED`, `EVT_RFID_TAG_REMOVED`, `EVT_JOY_DIR`, `EVT_BTN_PLAY_PAUSE`, `EVT_AUDIO_FINISHED`, `EVT_AUDIO_ERROR` | `union`: `uid` (`bytes[7]`, `len`) o `dir` (`joy_dir_t`) | Productores → `task_app_fsm` |
| `joy_dir_t` | `DIR_CENTRO`, `DIR_NORTE`, `DIR_SUR`, `DIR_ESTE`, `DIR_OESTE` | Dirección cardinal filtrada | Embebido en `app_event_t` |
| `audio_cmd_t` (`audio_cmd_type_t`) | `AUDIO_CMD_PLAY_TRACK`, `AUDIO_CMD_PAUSE`, `AUDIO_CMD_RESUME`, `AUDIO_CMD_STOP`, `AUDIO_CMD_SET_VOLUME` | `uint8_t value` (`track_id` o volumen `0..100`) | `task_app_fsm` → `task_audio` |
| `led_cmd_t` (`led_pattern_t`) | `LED_PAT_BOOT`, `LED_PAT_IDLE`, `LED_PAT_PLAYING`, `LED_PAT_PAUSED`, `LED_PAT_VOLUME`, `LED_PAT_ERROR` | `uint8_t value` (ej. `%` de volumen) | `task_app_fsm` → `task_led` |

### Mapa de Tags RFID Simulados (`TAG_MAP` en `task_app_fsm.c`)

| Etiqueta | UID (4 bytes) | `track_id` | Resultado esperado |
| :--- | :---: | :---: | :--- |
| Tarjeta A | `DE:AD:BE:EF` | `1` | Reproduce Pista 1 (`STATE_PLAYING`) |
| Tarjeta B | `11:22:33:44` | `2` | Reproduce Pista 2 (`STATE_PLAYING`) |
| Cualquier otro UID | *(ej. `99:99:99:99`)* | `-1` | No registrado → `STATE_ERROR` |

### Mapa de Teclas del Simulador (`UART_NUM_0`)

| Tecla | Evento inyectado en `event_q` | Efecto validado en la FSM |
| :---: | :--- | :--- |
| `1` | `EVT_RFID_TAG_DETECTED` (Tarjeta A) | Pasa a `PLAYING`, despacha `PLAY pista 1` y `LED_PAT_PLAYING` |
| `2` | `EVT_RFID_TAG_DETECTED` (Tarjeta B) | Pasa a `PLAYING`, despacha `PLAY pista 2` y `LED_PAT_PLAYING` |
| `3` | `EVT_RFID_TAG_DETECTED` (UID desconocido) | Pasa a `ERROR` y despacha `LED_PAT_ERROR` |
| `4` | `EVT_RFID_TAG_REMOVED` | Registra retiro; la reproducción continúa sin corte |
| `5` / `Espacio` | `EVT_BTN_PLAY_PAUSE` | Alterna `PLAYING` ↔ `PAUSED` (se ignora en `IDLE`/`ERROR`) |
| `6` / `+` | `EVT_JOY_DIR` (`DIR_NORTE`) | Sube volumen `+10%` (tope `100%`) y muestra barra LED |
| `7` / `-` | `EVT_JOY_DIR` (`DIR_SUR`) | Baja volumen `-10%` (piso `0%`) y muestra barra LED |
| `8` | `EVT_JOY_DIR` (`DIR_ESTE`) | Pista siguiente (solo activo en `PLAYING`) |
| `9` | `EVT_JOY_DIR` (`DIR_OESTE`) | Pista anterior (solo activo en `PLAYING`) |
| `0` | `EVT_AUDIO_FINISHED` | Finaliza reproducción (`current_track = 0`) y vuelve a `IDLE` |
| `e` / `E` | `EVT_AUDIO_ERROR` | Simula fallo de audio y pasa a `ERROR` |
| `h` / `H` / `?` | — | Reimprime el menú de teclas en consola |

---

## 2. Estructura de Archivos (`CAJA_MUSICAL/`)

| Ruta | Tipo | Responsabilidad |
| :--- | :--- | :--- |
| `platformio.ini` | Configuración PIO | Target `esp32-s3-devkitc-1`, ESP-IDF, Flash 16 MB, `monitor_speed = 115200`, `monitor_echo = yes` |
| `sdkconfig.defaults` | Configuración ESP-IDF | Flash 16 MB, PSRAM Octal 8 MB a 80 MHz y tabla de particiones `SINGLE_APP_LARGE` (3 MB app) |
| `CMakeLists.txt` | Build raíz | Declara el proyecto `CAJA_MUSICAL` para el sistema de compilación de ESP-IDF |
| `src/CMakeLists.txt` | Build componente | Registra `SRCS` (`main.c`, `tasks/task_app_fsm.c`) y `INCLUDE_DIRS` (`.`, `tasks`, `drivers`) |
| `src/pins.h` | Header hardware | Fuente única de verdad con todos los GPIOs validados |
| `src/app_types.h` | Header contratos | Define estados, eventos, comandos y `app_queues_t` compartidos entre tareas |
| `src/tasks/task_app_fsm.h` | Header tarea | Declara la firma `void task_app_fsm(void *pvParameters)` |
| `src/tasks/task_app_fsm.c` | Lógica de negocio | Implementa la FSM, búsqueda de UIDs y envío de comandos a Audio y LEDs |
| `src/main.c` | Orquestador | Crea `g_queues`, lanza `task_app_fsm` y aloja las tareas simuladoras (`ENABLE_STAGE1_SIM = 1`) |
| `src/drivers/` | Directorio reservado | Alojará drivers puros de hardware en Etapas 2–4 (sin dependencias de colas) |

---

## 3. Tareas y Colas FreeRTOS Validadas

### Tareas Activas en Etapa 1

| Tarea | Nombre RTOS | Core | Prioridad | Stack | Mecanismo de bloqueo | Rol en la arquitectura |
| :--- | :--- | :---: | :---: | :---: | :--- | :--- |
| `task_mock_audio` | `mock_audio` | `1` | `6` (Alta) | `3072 B` | `xQueueReceive(audio_cmd_q, ..., portMAX_DELAY)` | Consumidor (simula driver I2S en Core dedicado) |
| `task_app_fsm` | `app_fsm` | `0` | `5` (Media-Alta) | `4096 B` | `xQueueReceive(event_q, ..., portMAX_DELAY)` | Cerebro central; única dueña del estado |
| `task_console_inputs` | `console_in` | `0` | `3` (Baja-Media) | `4096 B` | `uart_read_bytes(UART_NUM_0, ..., portMAX_DELAY)` | Productor de eventos desde teclado PC por `UART0` |
| `task_mock_led` | `mock_led` | `1` | `2` (Baja) | `3072 B` | `xQueueReceive(led_cmd_q, ..., portMAX_DELAY)` | Consumidor (simula animaciones RMT WS2812B) |

### Colas FreeRTOS (`static app_queues_t g_queues`)

| Handle | Tipo de elemento | Capacidad | Productor(es) | Consumidor | Tiempo de espera al enviar |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `event_q` | `app_event_t` | `16` | `task_console_inputs` *(futuro: joystick, RFID, audio)* | `task_app_fsm` | `pdMS_TO_TICKS(50)` |
| `audio_cmd_q` | `audio_cmd_t` | `8` | `task_app_fsm` | `task_mock_audio` | `pdMS_TO_TICKS(50)` |
| `led_cmd_q` | `led_cmd_t` | `8` | `task_app_fsm` | `task_mock_led` | `pdMS_TO_TICKS(50)` |

---

## 4. Conceptos Clave de FreeRTOS y Objetos Usados

| Concepto / Objeto | Qué es y cómo se usó en Etapa 1 | Por qué importa |
| :--- | :--- | :--- |
| **`while (1)` bloqueante vs. *superloop*** | Toda tarea permanente lleva su propio `while (1)`, pero se detiene en una llamada bloqueante (`xQueueReceive` o `uart_read_bytes`). | A diferencia de un *busy-wait*, el *scheduler* saca la tarea del CPU y la pasa a estado **Blocked** (0 % CPU) hasta que llega un dato. Una tarea nunca debe hacer `return` sin llamar antes a `vTaskDelete(NULL)`. |
| **`xTaskCreatePinnedToCore(...)`** | Crea cada tarea fijando stack, prioridad, parámetro `pvParameters` (`&g_queues`) y núcleo (`0` o `1`). | Permite aislar el audio en **Core 1** con prioridad alta (`6`) mientras la FSM y entradas corren en **Core 0**, evitando micro-cortes de sonido. |
| **`QueueHandle_t` y `xQueueCreate(len, item_size)`** | Crea colas FIFO *thread-safe* que transfieren mensajes **por copia** de memoria. | Elimina condiciones de carrera y acoplamiento directo: ninguna tarea accede a variables internas de otra. |
| **`xQueueSend` / `xQueueReceive`** | Publican y consumen estructuras (`app_event_t`, `audio_cmd_t`, `led_cmd_t`) con timeout configurable. | `portMAX_DELAY` en recepción duerme la tarea indefinidamente sin consumir CPU; `pdMS_TO_TICKS(50)` en envío evita bloqueos eternos si una cola se llena. |
| **`pdMS_TO_TICKS(ms)`** | Macro que convierte milisegundos en *ticks* del sistema según `configTICK_RATE_HZ`. | Hace que los tiempos sean portables aunque cambie la frecuencia del tick de FreeRTOS. |
| **Persistencia de `static app_queues_t g_queues`** | Se declara `static` a nivel de archivo en `main.c`, nunca como variable local dentro de `app_main()`. | Cuando `app_main()` termina, su stack se libera; si `g_queues` fuera local, los punteros `pvParameters` recibidos por las tareas quedarían colgando (*dangling pointers*). |
| **Propiedad exclusiva del estado (FSM sin mutex)** | `state`, `volume_pct` y `current_track` son variables locales privadas dentro de `task_app_fsm`. | Al existir un único escritor/lector, no se requieren mutexes ni semáforos para proteger el estado global, simplificando el código y evitando *deadlocks*. |
| **`union` dentro de `app_event_t`** | Comparte memoria entre `uid` (8 bytes) y `dir` (enum) según el campo discriminador `evt.type`. | Mantiene un único tipo de mensaje para toda `event_q` ahorrando RAM en cada ranura de la cola. |
| **Timeout en colas para animaciones (preparación Etapa 3)** | Cambiar `portMAX_DELAY` por `pdMS_TO_TICKS(30)` en `task_led` permitirá refrescar ~33 FPS y reaccionar al instante a nuevos comandos. | Un mismo `xQueueReceive` reemplaza a `millis()` sin bloquear ni usar `vTaskDelay` extra. |

---

## 5. Aprendizajes y Notas Destacadas de la Etapa 1

| Área | Hallazgo / Problema encontrado | Solución aplicada y criterio para futuras etapas |
| :--- | :--- | :--- |
| **Puerto físico `UART` vs `USB` nativo** | Al conectar la ESP32-S3-DevKitC-1 por el puerto `USB` nativo (`COM11`), se veían los `ESP_LOGI` pero `UART_NUM_0` no recibía las teclas escritas. | Usar el puerto rotulado **`UART`** (`COM3`) para consola bidireccional por `UART_NUM_0` (o, de usar el puerto `USB` nativo, leer explícitamente con `driver/usb_serial_jtag.h`). |
| **Driver `driver/uart.h` vs `STDIN_FILENO`** | `read(STDIN_FILENO, ...)` en ESP-IDF trabaja sin buffer RX por interrupción y obliga a hacer sondeo con `vTaskDelay`. | Instalar `uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0)` y bloquear en `uart_read_bytes(..., portMAX_DELAY)` (0 % CPU y sin pérdida de caracteres). |
| **Monitor serial en Windows / VS Code** | Encadenar `pio run -t upload -t monitor` bloqueaba la terminal en Windows (sin responder a `Ctrl+C`) y ocultaba las teclas escritas. | Ejecutar `pio run -t upload` y `pio device monitor` por separado, habilitar `monitor_echo = yes` en `platformio.ini` y usar `Ctrl+T` → `Ctrl+X` si VS Code intercepta `Ctrl+C`. |
| **Puerto ocupado (`PermissionError 13`)** | Dejar un monitor abierto o que PlatformIO elija un puerto COM virtual genera `Acceso denegado`. | Verificar el puerto real con `pio device list`, cerrar terminales previas (Kill Terminal) y reconectar el USB si queda tomado. |
| **Mantenimiento de PlatformIO (`pio system prune`)** | `prune` limpió ~893 MB de caché sin riesgo, pero sugirió borrar toolchains RISC-V y GDB (~3,2 GB) usados por ESP-IDF v6. | Aceptar la limpieza de caché temporal y responder **`N`** al borrado de paquetes de plataforma para evitar redescargas de 3 GB en la siguiente compilación. |
| **Simulador conservable como herramienta de diagnóstico** | Probar combinaciones borde (ej. `SW` en `IDLE`, `Next` en `PAUSED`, tope de volumen `100%`, `ERROR` y recuperación) es mucho más rápido por teclado. | Mantener `task_console_inputs` detrás de `#define ENABLE_STAGE1_SIM` para poder inyectar eventos difíciles de reproducir manualmente (como `EVT_AUDIO_ERROR`) incluso con hardware conectado. |