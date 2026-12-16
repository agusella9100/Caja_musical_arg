#ifndef PINS_H
#define PINS_H

// --- RFID RC522 (SPI2 - Fila izquierda ESP32-S3) ---
#define PIN_RC522_RST   9
#define PIN_RC522_CS    10  // SDA en el módulo
#define PIN_RC522_MOSI  11
#define PIN_RC522_CLK   12
#define PIN_RC522_MISO  13

// --- Amplificador MAX98357A (I2S) --- (se completan al conectarlo)
// #define PIN_I2S_BCLK    ...
// #define PIN_I2S_LRC     ...
// #define PIN_I2S_DOUT    ...

// --- Joystick / Botón ---
// #define PIN_JOY_VRX     ...
// #define PIN_JOY_VRY     ...
// #define PIN_JOY_SW      ...


// --- Anillo de leds WS2812B --
#define PIN_LED_RING_DATA 14

#endif // PINS_H