#ifndef PINS_H
#define PINS_H

// --- RFID RC522 (SPI2 - Fila izquierda ESP32-S3) ---
#define PIN_RC522_RST   9
#define PIN_RC522_CS    10  // SDA en el módulo
#define PIN_RC522_MOSI  11
#define PIN_RC522_CLK   12
#define PIN_RC522_MISO  13

// --- Amplificador MAX98357A (I2S) --- (se completan al conectarlo)
#define PIN_I2S_BCLK    15 // Reloj de bits (Bit Clock)
#define PIN_I2S_LRC     16 //Reloj de canal Izq/Der (Word Select)
#define PIN_I2S_DOUT    17 // Datos desde ESP32 (DOUT) hacia amplificador (DIN)
// pin SD sin conectar mezcla L+R/2
// pin gain sin conectar queda por defecto a 9db. Si lo conectas a Vin lo baja a 6db.

// --- Joystick / Botón ---
#define PIN_JOY_VRX     4
#define PIN_JOY_VRY     5
#define PIN_JOY_SW      6


// --- Anillo de leds WS2812B --
#define PIN_LED_RING_DATA 14

#endif // PINS_H