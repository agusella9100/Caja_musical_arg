#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "pins.h" // los pines para el RC522 son PIN_RC522_<pin_name>


static const char *TAG = "RC522_TEST";




// Registros del MFRC522
#define REG_COMMAND       0x01
#define REG_COM_IRQ       0x04
#define REG_DIV_IRQ       0x05
#define REG_ERROR         0x06
#define REG_FIFO_DATA     0x09
#define REG_FIFO_LEVEL    0x0A
#define REG_BIT_FRAMING   0x0D
#define REG_MODE          0x11
#define REG_TX_MODE       0x12
#define REG_RX_MODE       0x13
#define REG_TX_CONTROL    0x14
#define REG_TX_ASK        0x15
#define REG_CRC_RESULT_H  0x21
#define REG_CRC_RESULT_L  0x22
#define REG_MOD_WIDTH     0x24
#define REG_RF_CFG        0x26
#define REG_T_MODE        0x2A
#define REG_T_PRESCALER   0x2B
#define REG_T_RELOAD_H    0x2C
#define REG_T_RELOAD_L    0x2D
#define REG_VERSION       0x37

// Comandos del MFRC522
#define CMD_IDLE          0x00
#define CMD_CALC_CRC      0x03
#define CMD_TRANSCEIVE    0x0C
#define CMD_SOFT_RESET    0x0F

static spi_device_handle_t spi_handle;

static void rc522_write_reg(uint8_t reg, uint8_t val) {
    uint8_t tx[2] = { (uint8_t)((reg << 1) & 0x7E), val };
    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(spi_handle, &t));
}

static uint8_t rc522_read_reg(uint8_t reg) {
    uint8_t tx[2] = { (uint8_t)(((reg << 1) & 0x7E) | 0x80), 0x00 };
    uint8_t rx[2] = { 0 };
    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(spi_handle, &t));
    return rx[1];
}

// Calcula el CRC_A de 2 bytes usando el coprocesador interno del RC522
static esp_err_t rc522_calc_crc(const uint8_t *data, uint8_t len, uint8_t *crc_out) {
    rc522_write_reg(REG_COMMAND, CMD_IDLE);
    rc522_write_reg(REG_DIV_IRQ, 0x04);      // Limpiar bandera CRCIRq
    rc522_write_reg(REG_FIFO_LEVEL, 0x80);   // Vaciar FIFO

    for (uint8_t i = 0; i < len; i++) {
        rc522_write_reg(REG_FIFO_DATA, data[i]);
    }
    rc522_write_reg(REG_COMMAND, CMD_CALC_CRC);

    int timeout = 20;
    while (timeout--) {
        if (rc522_read_reg(REG_DIV_IRQ) & 0x04) {
            rc522_write_reg(REG_COMMAND, CMD_IDLE);
            crc_out[0] = rc522_read_reg(REG_CRC_RESULT_L); // LSB primero
            crc_out[1] = rc522_read_reg(REG_CRC_RESULT_H); // MSB segundo
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    return ESP_ERR_TIMEOUT;
}

static esp_err_t rc522_transceive(const uint8_t *tx_data, uint8_t tx_len,
                                  uint8_t *rx_data, uint8_t *rx_len,
                                  uint8_t tx_last_bits) {
    rc522_write_reg(REG_COMMAND, CMD_IDLE);
    rc522_write_reg(REG_COM_IRQ, 0x7F);
    rc522_write_reg(REG_FIFO_LEVEL, 0x80);

    for (uint8_t i = 0; i < tx_len; i++) {
        rc522_write_reg(REG_FIFO_DATA, tx_data[i]);
    }

    rc522_write_reg(REG_BIT_FRAMING, tx_last_bits & 0x07);
    rc522_write_reg(REG_COMMAND, CMD_TRANSCEIVE);
    rc522_write_reg(REG_BIT_FRAMING, 0x80 | (tx_last_bits & 0x07));

    int timeout = 30;
    uint8_t irq = 0;
    while (timeout--) {
        irq = rc522_read_reg(REG_COM_IRQ);
        if (irq & 0x30) break;
        if (irq & 0x01) return ESP_ERR_TIMEOUT;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    if (timeout < 0) return ESP_ERR_TIMEOUT;

    uint8_t err = rc522_read_reg(REG_ERROR);
    if (err & 0x13) return ESP_FAIL;

    uint8_t n = rc522_read_reg(REG_FIFO_LEVEL);
    if (n > *rx_len) n = *rx_len;
    for (uint8_t i = 0; i < n; i++) {
        rx_data[i] = rc522_read_reg(REG_FIFO_DATA);
    }
    *rx_len = n;
    return ESP_OK;
}

static void rc522_init(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << PIN_RC522_RST),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&io_conf);
    gpio_set_level(PIN_RC522_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_RC522_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(50));

    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_RC522_MISO,
        .mosi_io_num = PIN_RC522_MOSI,
        .sclk_io_num = PIN_RC522_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = PIN_RC522_CS,
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi_handle));

    rc522_write_reg(REG_COMMAND, CMD_SOFT_RESET);
    vTaskDelay(pdMS_TO_TICKS(50));

    rc522_write_reg(REG_TX_MODE, 0x00);
    rc522_write_reg(REG_RX_MODE, 0x00);
    rc522_write_reg(REG_MOD_WIDTH, 0x26);
    rc522_write_reg(REG_T_MODE, 0x80);
    rc522_write_reg(REG_T_PRESCALER, 0xA9);
    rc522_write_reg(REG_T_RELOAD_H, 0x03);
    rc522_write_reg(REG_T_RELOAD_L, 0xE8);
    rc522_write_reg(REG_TX_ASK, 0x40);
    rc522_write_reg(REG_MODE, 0x3D);

    // Ganancia máxima de antena (48 dB) para mejorar lectura de stickers de 25 mm
    rc522_write_reg(REG_RF_CFG, 0x70);

    uint8_t tx_ctrl = rc522_read_reg(REG_TX_CONTROL);
    if ((tx_ctrl & 0x03) != 0x03) {
        rc522_write_reg(REG_TX_CONTROL, tx_ctrl | 0x03);
    }
}

void test_rc522_run(void) {
    rc522_init();

    uint8_t ver = rc522_read_reg(REG_VERSION);
    ESP_LOGI(TAG, "Version del chip RC522: 0x%02X", ver);
    if (ver == 0x00 || ver == 0xFF) {
        ESP_LOGE(TAG, "No se detecta el RC522. Revisa los cables SPI y los 3.3V.");
        return;
    }

    ESP_LOGI(TAG,"Estoy en el test_rc522_run.");
    ESP_LOGI(TAG, "Acerca un tag MIFARE (4 bytes) o NTAG213 (7 bytes)...");

    while (1) {
        uint8_t reqa = 0x26;
        uint8_t atqa[2] = { 0 };
        uint8_t atqa_len = sizeof(atqa);

        if (rc522_transceive(&reqa, 1, atqa, &atqa_len, 7) == ESP_OK && atqa_len == 2) {
            // Cascade Level 1 (CL1)
            uint8_t anticoll1[2] = { 0x93, 0x20 };
            uint8_t cl1[5] = { 0 };
            uint8_t cl1_len = sizeof(cl1);

            if (rc522_transceive(anticoll1, 2, cl1, &cl1_len, 0) == ESP_OK &&
                cl1_len == 5 &&
                ((cl1[0] ^ cl1[1] ^ cl1[2] ^ cl1[3]) == cl1[4])) {

                if (cl1[0] != 0x88) {
                    // Tag de 4 bytes (tarjeta o llavero MIFARE Classic)
                    ESP_LOGI(TAG, "Tag 4 bytes (MIFARE) - UID: %02X %02X %02X %02X",
                             cl1[0], cl1[1], cl1[2], cl1[3]);
                } else {
                    // Tag de 7 bytes (NTAG213 / Ultralight): seleccionar CL1 y pedir CL2
                    uint8_t sel1[9] = { 0x93, 0x70 };
                    memcpy(&sel1[2], cl1, 5);
                    if (rc522_calc_crc(sel1, 7, &sel1[7]) == ESP_OK) {
                        uint8_t sak[3] = { 0 };
                        uint8_t sak_len = sizeof(sak);

                        if (rc522_transceive(sel1, 9, sak, &sak_len, 0) == ESP_OK && sak_len >= 1) {
                            // Cascade Level 2 (CL2)
                            uint8_t anticoll2[2] = { 0x95, 0x20 };
                            uint8_t cl2[5] = { 0 };
                            uint8_t cl2_len = sizeof(cl2);

                            if (rc522_transceive(anticoll2, 2, cl2, &cl2_len, 0) == ESP_OK &&
                                cl2_len == 5 &&
                                ((cl2[0] ^ cl2[1] ^ cl2[2] ^ cl2[3]) == cl2[4])) {

                                ESP_LOGI(TAG, "Tag 7 bytes (NTAG213) - UID: %02X %02X %02X %02X %02X %02X %02X",
                                         cl1[1], cl1[2], cl1[3],
                                         cl2[0], cl2[1], cl2[2], cl2[3]);
                            }
                        }
                    }
                }
            }
            vTaskDelay(pdMS_TO_TICKS(800));
        } else {
            vTaskDelay(pdMS_TO_TICKS(150));
        }
    }
}