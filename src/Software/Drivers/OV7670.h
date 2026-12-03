#ifndef REACH_OV7670_H
#define REACH_OV7670_H

#include <stdint.h>
#include <stdbool.h>
#include "I2C_status.h"

#define OV7670_ADDRESS7      0x21u
#define OV7670_PID_EXPECTED  0x76u
#define OV7670_WIDTH         160u
#define OV7670_HEIGHT        120u
#define OV7670_BYTES_PER_PIXEL  2u
#define OV7670_FRAME_BYTES   (OV7670_WIDTH * OV7670_HEIGHT * OV7670_BYTES_PER_PIXEL)
#define OV7670_FRAME_WORDS   (OV7670_FRAME_BYTES / 4u)

I2C_STATUS OV7670_write_reg(uint8_t reg, uint8_t value);
I2C_STATUS OV7670_read_reg(uint8_t reg, uint8_t *value);
I2C_STATUS OV7670_read_id(uint8_t *pid, uint8_t *version);
I2C_STATUS OV7670_configure_qqvga_rgb565(void);
I2C_STATUS OV7670_color_bars(bool enabled);

#endif
