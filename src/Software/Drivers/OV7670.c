#include "OV7670.h"
#include "i2c.h"
#include "stm32f407xx.h"
#include <stddef.h>

typedef struct { uint8_t reg; uint8_t value; } OV7670_reg_t;

static void reset_settle_delay(void){
    for (volatile uint32_t n = 0u; n < 500000u; ++n) __NOP();
}

I2C_STATUS OV7670_write_reg(uint8_t reg, uint8_t value){
    const uint8_t bytes[2] = {reg, value};
    return I2C1_write(OV7670_ADDRESS7, bytes, 2u);
}

I2C_STATUS OV7670_read_reg(uint8_t reg, uint8_t *value){
    if (value == NULL) return I2C_BAD_ARG;
    I2C_STATUS s = I2C1_write(OV7670_ADDRESS7, &reg, 1u);
    if (s != I2C_OK) return s;
    return I2C1_read_byte(OV7670_ADDRESS7, value);
}

I2C_STATUS OV7670_read_id(uint8_t *pid, uint8_t *version){
    if (pid == NULL || version == NULL) return I2C_BAD_ARG;
    I2C_STATUS s = OV7670_read_reg(0x0Au, pid); /* PID */
    if (s != I2C_OK) return s;
    return OV7670_read_reg(0x0Bu, version);        /* VER */
}

I2C_STATUS OV7670_configure_qqvga_rgb565(void){
    /* Reset first; configuration applies only to selected SCCB channel */
    I2C_STATUS s = OV7670_write_reg(0x12u, 0x80u); /* COM7 RESET */
    if (s != I2C_OK) return s;
    reset_settle_delay();

    /* Minimal QQVGA 160x120 / RGB565 bring-up sequence. Depending on module
     * optics and register defaults, image colors may require later tuning.
     * Output uses HREF=high for valid pixels and VSYNC=high in blanking.
     */
    static const OV7670_reg_t config[] = {
        {0x11u, 0x01u}, /* CLKRC: internal camera clock divider */
        {0x12u, 0x04u}, /* COM7: RGB mode, test color bars off */
        {0x8Cu, 0x00u}, /* RGB444 disabled */
        {0x40u, 0xD0u}, /* COM15: RGB565, full output range */
        {0x04u, 0x00u}, /* COM1: CCIR656 disabled */
        {0x15u, 0x00u}, /* COM10: HREF not HSYNC; default sync polarity */
        {0x3Au, 0x04u}, /* TSLB: component / byte ordering baseline */
        {0x0Cu, 0x04u}, /* COM3: DCW downsampling */
        {0x3Eu, 0x1Au}, /* COM14: QQVGA scaler / PCLK divider */
        {0x70u, 0x3Au}, /* SCALING_XSC */
        {0x71u, 0x35u}, /* SCALING_YSC */
        {0x72u, 0x22u}, /* SCALING_DCWCTR: divide image by 4 */
        {0x73u, 0xF2u}, /* SCALING_PCLK_DIV */
        {0xA2u, 0x02u}, /* SCALING_PCLK_DELAY */
        {0x17u, 0x16u}, /* HSTART */
        {0x18u, 0x04u}, /* HSTOP */
        {0x32u, 0xA4u}, /* HREF low bits */
        {0x19u, 0x02u}, /* VSTART */
        {0x1Au, 0x7Au}, /* VSTOP */
        {0x03u, 0x0Au},  /* VREF */

        {0x13u, 0x8Fu}  /* COM8: enable AEC, AGC, AWB */
    };
    for (unsigned n = 0u; n < sizeof config / sizeof config[0]; ++n) {
        s = OV7670_write_reg(config[n].reg, config[n].value);
        if (s != I2C_OK) 
            return s;
    }
    return I2C_OK;
}

I2C_STATUS OV7670_color_bars(bool enabled){
    uint8_t com17 = 0u;
    I2C_STATUS s = OV7670_read_reg(0x42u, &com17);
    if (s != I2C_OK) 
        return s;
    if (enabled) 
        com17 |= 0x08u;   /* COM17 color-bar test pattern */
    else         
        com17 &= ~0x08u;
    return OV7670_write_reg(0x42u, com17);
}
