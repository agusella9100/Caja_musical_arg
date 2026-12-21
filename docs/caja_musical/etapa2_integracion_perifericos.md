# Etapa 2: Integración de Periféricos (Joystick, RFID RC522 y LED Ring)

Integración de los tres primeros módulos de hardware real sobre la arquitectura FreeRTOS de **`CAJA_MUSICAL/`**, manteniendo una separación estricta entre **drivers puros (`src/drivers/`)** y **tareas con colas (`src/tasks/`)**. El subsistema de audio (`task_mock_audio`) y la consola de diagnóstico (`UART0`) se conservan detrás de directivas `#define` hasta el Paso 2.4 (`MAX98357A`).

---

## 1. Arquitectura de hardware y tareas FreeRTOS

```text
  [GPIO 6 (SW)] ──(ISR)──► vTaskNotifyGiveFromISR ──┐
  [ADC1 VRX/VRY] ────────────────────────────────► [task_joystick] ──┐
  [SPI2 RC522]   ────────────────────────────────► [task_rfid]     ──┼──► event_q ──► [task_app_fsm]
  [UART0 Diag]   ────────────────────────────────► [task_console]  ──┘                     │
                                                                         ┌─────────────────┴─────────────────┐
                                                                         ▼                                   ▼
                                                                    audio_cmd_q                          led_cmd_q
                                                                [task_mock_audio]                       [task_led]
                                                                    (Core 1)                         (RMT TX Core 1)
```

## 2. Tareas implementadas:
Tarea,Core,Prioridad,Stack,Periférico / Bus,Mecanismo de sincronización
task_mock_audio,1,6,3072 B,Simulado (futuro I2S),"xQueueReceive(audio_cmd_q, ..., portMAX_DELAY)"
task_app_fsm,0,5,4096 B,Lógica central,"xQueueReceive(event_q, ..., wait_ticks) (timeout en ERROR)"
task_joystick,0,4,4096 B,ADC1 (CH3/CH4) + GPIO 6,"ulTaskNotifyTake(pdTRUE, 30 ms) despertado por ISR"
task_rfid,0,3,4096 B,"SPI2 (RC522, 1 MHz)",Sondeo periódico con vTaskDelay(150 ms)
task_led,1,2,4096 B,"RMT TX (16x WS2812B, 10 MHz)","xQueueReceive(led_cmd_q, ..., 40 ms) (~25 FPS)"
task_console_inputs,0,2,4096 B,UART0,"uart_read_bytes(..., portMAX_DELAY) (diagnóstico)"

## 3. Maquinas de estado FSM y transiciones validadas:

Estado actual	Evento recibido	Condición	Acción ejecutada	Estado siguiente	Patrón LED
STATE_INIT	Arranque	—	Fija volumen inicial 50%	STATE_IDLE	LED_PAT_BOOT → LED_PAT_IDLE
STATE_IDLE	EVT_RFID_TAG_DETECTED	Tag válido en TAG_MAP	PLAY track_id	STATE_PLAYING	LED_PAT_PLAYING
STATE_IDLE	EVT_RFID_TAG_DETECTED	Tag desconocido	Inicia timer ERROR_TIMEOUT_MS (3000 ms)	STATE_ERROR (return_state = IDLE)	LED_PAT_ERROR
STATE_PLAYING	EVT_RFID_TAG_DETECTED	Mismo tag (same_track)	Ignorado (no reinicia pista)	STATE_PLAYING	LED_PAT_PLAYING
STATE_PLAYING	EVT_RFID_TAG_DETECTED	Tag diferente válido	PLAY nueva_pista	STATE_PLAYING	LED_PAT_PLAYING
STATE_PLAYING	EVT_RFID_TAG_DETECTED	Tag desconocido	Aviso rojo 3000 ms (mantiene audio)	STATE_ERROR (return_state = PLAYING)	LED_PAT_ERROR
STATE_PLAYING	EVT_BTN_PLAY_PAUSE	—	PAUSE	STATE_PAUSED	LED_PAT_PAUSED
STATE_PLAYING	EVT_JOY_DIR (ESTE/OESTE)	—	Pista siguiente / anterior	STATE_PLAYING	LED_PAT_PLAYING
STATE_PAUSED	EVT_RFID_TAG_DETECTED	Mismo tag (same_track)	Ignorado (permanece en pausa)	STATE_PAUSED	LED_PAT_PAUSED
STATE_PAUSED	EVT_RFID_TAG_DETECTED	Tag diferente válido	PLAY nueva_pista	STATE_PLAYING	LED_PAT_PLAYING
STATE_PAUSED	EVT_BTN_PLAY_PAUSE	—	RESUME	STATE_PLAYING	LED_PAT_PLAYING
STATE_ERROR	Timeout 3000 ms	now_us >= error_deadline_us	Restaura estado previo	return_state	Patrón de return_state
STATE_ERROR	EVT_BTN_PLAY_PAUSE	—	Cancela aviso de error al instante	return_state	Patrón de return_state
STATE_ERROR	EVT_RFID_TAG_DETECTED	Mismo tag activo	Cancela aviso sin reiniciar pista	return_state	Patrón de return_state
Cualquiera	EVT_JOY_DIR (NORTE/SUR)	—	Volumen ±10% (0..100%)	Sin cambio	LED_PAT_VOLUME (overlay 1,5 s)
Cualquiera	EVT_AUDIO_ERROR	—	current_track = 0, aviso 3000 ms	STATE_ERROR (return_state = IDLE)	LED_PAT_ERROR


## 4. Observaciones de interrupciones y filtrado de impulsos:
Aclaración: lo detallado en esta sección es lo probado y aplicado en esta etapa, no significa que sea aplicado en la versión final sino que sirvió como prueba y verificacion del funcionamiento del flujo de estados ademas de las interrupciones.

### Joystick:
#### Boton SW:
*    La tarea task_joystick despierta al instante, aplica debounce (30 ms), cooldown (250 ms) y limpia rebotes residuales con ulTaskNotifyTake(pdTRUE, 0).
* Trigger por flanco descendiente y con un pullup interno.
* De interes: La rutina joy_sw_isr_handler reside en IRAM (IRAM_ATTR) y únicamente ejecuta vTaskNotifyGiveFromISR() + portYIELD_FROM_ISR(), sin logs, sin malloc y sin bloqueos.
#### EJES VRY VRX:
* Promediado (oversampling) de 16 muestras por lectura y confirmación tras 3 lecturas consecutivas iguales (STABLE_READS).

* Valores medidos en reposo con el módulo real: CENTRO (X ≈ 1824, Y ≈ 1942), ampliamente centrados dentro de la zona muerta (ADC_LOW_THRESH = 1100, ADC_HIGH_THRESH = 3000).

### Lector RFID RC522 spi2
* RFID_REMOVE_MISSES = 6 (~900 ms sin lectura) para filtrar micro-cortes al apoyar o mover ligeramente la etiqueta.

* Mapa validado (TAG_MAP): 2 tags de 4 bytes (Pistas 1–2) y 9 stickers NTAG213 de 7 bytes (Pistas 3–11). El 10° sticker ({0x53, 0x08, 0x24, 0x66, 0x15, 0x00, 0x01}) se dejó sin registrar intencionalmente para validar STATE_ERROR.


### Anillo LED WS2812B (RMT TX)
* Controlado a 10 MHz (1 tick = 100 ns) con brillo limitado a 25/255 (~10%) para operación estable en 3,3 V.

* Animaciones no bloqueantes a ~25 FPS (LED_FRAME_MS = 40 ms) y superposición temporal de barra de volumen (VOL_OVERLAY_FRAMES = 38, ~1,5 s) que retorna automáticamente al patrón base.

## 5. Conceptos clave Freertos aplicados en etapa 2:

Concepto / Primitiva,Uso en Etapa 2,Ventaja técnica
Direct-to-Task Notifications (vTaskNotifyGiveFromISR / ulTaskNotifyTake),Comunicación entre la ISR de GPIO 6 y task_joystick.,Más rápido y liviano en RAM que un semáforo binario o cola para un único consumidor.
IRAM_ATTR y API FromISR,Rutina de interrupción del botón SW.,Garantiza ejecución rápida desde RAM interna incluso si la memoria Flash está ocupada; portYIELD_FROM_ISR() fuerza cambio de contexto inmediato si la tarea despertada tiene mayor prioridad.
Timeout dinámico en xQueueReceive,Espera acotada en task_app_fsm (durante STATE_ERROR) y en task_led (40 ms).,Implementa temporizadores de recuperación y animación sin crear tareas extra ni bloquear el resto de los eventos.
Separación drivers/ vs tasks/,Hardware puro aislado de colas y lógica de negocio.,"Permite testear o reutilizar rc522.c, joystick.c y led_ring.c sin acoplarlos a app_types.h."
Interruptores de compilación (ENABLE_*),En main.c se enciende/apaga cada periférico real o mock.,Facilita aislar fallas de hardware manteniendo la consola UART0 como herramienta de diagnóstico.