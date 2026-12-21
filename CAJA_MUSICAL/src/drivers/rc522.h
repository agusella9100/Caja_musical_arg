#ifndef RC522_H
#define RC522_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

esp_err_t rc522_init(uint8_t *version_out);
bool      rc522_read_uid(uint8_t *uid_out, uint8_t *uid_len_out);

#endif // RC522_H