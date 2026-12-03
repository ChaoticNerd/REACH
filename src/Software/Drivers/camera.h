#ifndef CAMERA_H
#define CAMERA_H

#include <stdint.h>

typedef enum {
    CAM_OK = 0,
    CAM_BAD_ARG = -1,
    CAM_I2C_ERROR = -2,
    CAM_ID_MISMATCH = -3, /* Reserved for application-level validation. */
    CAM_TIMEOUT = -4,
    CAM_BUSY = -5,
    CAM_DMA_ERROR = -6,
    CAM_DCMI_OVERRUN = -7,
    CAM_UNSUPPORTED = -8
} cam_status_t;

extern volatile uint32_t camera_diag_dcmi_risr;
extern volatile uint32_t camera_diag_dma_lisr;
extern volatile uint32_t camera_diag_dma_ndtr;
extern volatile uint32_t camera_diag_dcmi_cr;
extern volatile uint32_t camera_diag_dma_cr;

/* PA8 MCO1: 16 MHz HSI, assuming standard 16 MHz HSI calibration
 * Invoke before SCCB sensor communication. */
cam_status_t camera_xclk_hsi_init(void);

/* Legacy compatibility only: 8 MHz is below OV7670 specified 10 MHz min */
cam_status_t camera_xclk_hsi_div2_init(void);

/* Route SCCB to OV7670 #0 / #1 through TCA9548A at 0x70 */
cam_status_t camera_select_sccb(uint8_t index);

/* Configure STM32 DCMI / DMA2 Stream1 Channel1, GPIO AF13. */
cam_status_t camera_capture_init(void);

/* One snapshot into 4-byte aligned, DMA-accessible SRAM. Buffer must hold at least OV7670_FRAME_WORDS 32-bit words (defined in OV7670.h). */
cam_status_t camera_capture(uint32_t *buffer,
                            uint32_t word_capacity,
                            uint32_t timeout_polls);

/* Optional TMUX1574 parallel selector; disabled until real SEL wiring known.
 * Return CAM_UNSUPPORTED by default. */
cam_status_t camera_select_parallel(uint8_t index);

#endif
