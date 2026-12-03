#include "DMA.h"
#include "stm32f407xx.h"
#include <stdint.h>

#define DMA_WAIT_LIMIT 2000000u
//                          FIFO err          Direct mode err     Transfer err       Half-trasnfer event   Transfer complete
#define DMA_STREAM0_FLAGS (DMA_LIFCR_CFEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CTEIF0 | DMA_LIFCR_CHTIF0   |  DMA_LIFCR_CTCIF0)


// Check if stream disabled - in-file only
static DMA_STATUS wait_stream_disabled(void) {
    uint32_t timeout = DMA_WAIT_LIMIT;

    // Checking to see if DMA is done with disabling stream
    while ((DMA2_Stream0->CR & DMA_SxCR_EN) != 0u) {
        if (timeout-- == 0u)  // Unless it times out
            return DMA_TIMEOUT;
    }
    return DMA_OK;
}

DMA_STATUS DMA2_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;     // Enable DMA2 Peripheral clock
    (void)RCC->AHB1ENR;                     // Makes sure clock-enable register (time to setup)

    // Disable stream 0
    DMA2_Stream0->CR &= ~DMA_SxCR_EN;

    // Wait until stream is actually disabled
    DMA_STATUS status = wait_stream_disabled();

    if (status != DMA_OK) 
        return status;

    // Clears DMA status flags 
    DMA2->LIFCR = DMA_STREAM0_FLAGS;
    return DMA_OK;
}

// Actual movement
DMA_STATUS DMA2_copy_words(const uint32_t *source, uint32_t *destination, uint16_t word_count) {
    // If pointers null, then self destruct
    if (source == 0 || destination == 0 || word_count == 0u)
        return DMA_BAD_ARG;

    // We want it divisible by 4 because transfer 32-bit words
    if (((uintptr_t)source & 3u) != 0u)
        return DMA_BAD_ARG;
    // & 3u extracts the lowest two bits of an address
    //  If either of those bits is 1, the address isn't four-byte aligned
    if (((uintptr_t)destination & 3u) != 0u)
        return DMA_BAD_ARG;

    // Error somewhere...
    if (source == destination) 
        return DMA_BAD_ARG;

    // Caller must have valid non-overlapping DMA-accessible ranges
    if ((DMA2_Stream0->CR & DMA_SxCR_EN) != 0u) 
        return DMA_BUSY;

    // Clears DMA status flags
    DMA2->LIFCR = DMA_STREAM0_FLAGS;

    DMA2_Stream0->CR = 0u;
    DMA2_Stream0->PAR = (uint32_t)(uintptr_t)source;        // Peripheral Address Register = PAR = Source (reused reg. by STM32)
    DMA2_Stream0->M0AR = (uint32_t)(uintptr_t)destination;  
    DMA2_Stream0->NDTR = word_count;                        // Number of words to transfer

    /* FIFO enabled (mandatory for memory-to-memory); full threshold */
    // DMDIS = Direct Mode DISabled
    // FTH = FULL THRESHOLD
    DMA2_Stream0->FCR = DMA_SxFCR_DMDIS | DMA_SxFCR_FTH;

    DMA2_Stream0->CR = DMA_SxCR_DIR_1 | /* memory-to-memory */
                       DMA_SxCR_PINC  | /* increment source (PAR) */
                       DMA_SxCR_MINC  | /* increment destination (M0AR) */
                       DMA_SxCR_PSIZE_1 | /* 32-bit source */
                       DMA_SxCR_MSIZE_1;  /* 32-bit destination */

    DMA2_Stream0->CR |= DMA_SxCR_EN;

    uint32_t timeout = DMA_WAIT_LIMIT;
    while (timeout-- != 0u) {
        uint32_t status = DMA2->LISR;
        if ((status & DMA_LISR_TEIF0) != 0u) 
            break;
        if ((status & DMA_LISR_FEIF0) != 0u) 
            break;
        if ((status & DMA_LISR_DMEIF0) != 0u) 
            break;
        if ((status & DMA_LISR_TCIF0) != 0u)
            break;
    }

    uint32_t flags = DMA2->LISR;
    DMA_STATUS result = DMA_TIMEOUT;
    if (flags & DMA_LISR_TEIF0) 
        result = DMA_TRANSFER_ERROR;
    else if (flags & DMA_LISR_FEIF0) 
        result = DMA_FIFO_ERROR;
    else if (flags & DMA_LISR_DMEIF0) 
        result = DMA_DIRECT_MODE_ERROR;
    else if (flags & DMA_LISR_TCIF0) 
        result = DMA_OK;

    DMA2_Stream0->CR &= ~DMA_SxCR_EN;
    DMA_STATUS disabled = wait_stream_disabled();
    DMA2->LIFCR = DMA_STREAM0_FLAGS;
    if (disabled != DMA_OK) 
        return disabled;
    return result;
}
