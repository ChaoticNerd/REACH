#ifndef DMA_H
#define DMA_H

#include <stdint.h>
#include "DMA_status.h"

typedef enum {
    DMA_OK = 0,
    DMA_BAD_ARG = -1,
    DMA_TIMEOUT = -2,
    DMA_BUSY = -3,
    DMA_TRANSFER_ERROR = -4,
    DMA_FIFO_ERROR = -5,
    DMA_DIRECT_MODE_ERROR = -6
} DMA_STATUS;

/* STM32F407: DMA2 Stream 0, 32-bit memory-to-memory copying */
DMA_STATUS DMA2_init(void);
DMA_STATUS DMA2_copy_words(const uint32_t *source, uint32_t *destination, uint16_t word_count);

#endif
