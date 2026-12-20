#ifndef PINS_H
#define PINS_H

// --- Lector RFID RC522 (SPI2) ---
#define PIN_RC522_RST       9
#define PIN_RC522_CS        10
#define PIN_RC522_MOSI      11
#define PIN_RC522_CLK       12
#define PIN_RC522_MISO      13

// --- Anillo LED WS2812B (RMT) ---
#define PIN_LED_RING_DATA   14

// --- Amplificador MAX98357A (I2S) ---
#define PIN_I2S_BCLK        15
#define PIN_I2S_LRC         16
#define PIN_I2S_DOUT        17

// --- Joystick (ADC1 + GPIO) ---
#define PIN_JOY_VRX         4   // ADC1_CH3
#define PIN_JOY_VRY         5   // ADC1_CH4
#define PIN_JOY_SW          6   // Pulsador activo en LOW (pull-up interno)

#endif // PINS_H