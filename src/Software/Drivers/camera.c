#include "camera.h"
#include "OV7670.h"
#include "I2C.h"
#include "stm32f407xx.h"
#include <stdint.h>
#include <stddef.h>

/* RM0090 bit locations, kept local to avoid CMSIS-version macro changes. */
#define CAM_DCMI_CAPTURE   (1u << 0)
#define CAM_DCMI_SNAPSHOT  (1u << 1)
#define CAM_DCMI_PCLK_RISE (1u << 5)
#define CAM_DCMI_VS_BLANK_HI (1u << 7)
#define CAM_DCMI_ENABLE    (1u << 14)

/* DCMI raw status: FRAME bit0, OVR bit1, ERR bit2. */
#define CAM_DCMI_FRAME   (1u << 0)
#define CAM_DCMI_OVR     (1u << 1)
#define CAM_DCMI_ERR     (1u << 2)
#define CAM_DCMI_CLEAR_ALL 0x1Fu

/* DMA2 stream 1 status bits in LISR, and matching write-1-clear in LIFCR. */
#define CAM_DMA_FE1 (1u << 6)
#define CAM_DMA_DME1 (1u << 8)
#define CAM_DMA_TE1 (1u << 9)
#define CAM_DMA_HT1 (1u << 10)
#define CAM_DMA_TC1 (1u << 11)
#define CAM_DMA_ALL1 (CAM_DMA_FE1 | CAM_DMA_DME1 | CAM_DMA_TE1 | \
                      CAM_DMA_HT1 | CAM_DMA_TC1)

#define CAM_DMA_STREAM_ENABLE (1u << 0)
#define CAM_DMA_STREAM_DISABLE_POLL 200000u

/* Last snapshot attempt: raw hardware state saved BEFORE flags are cleared
 * These globals can be inspected with GDB after camera_test_failed()
 */
volatile uint32_t camera_diag_dcmi_risr = 0u;
volatile uint32_t camera_diag_dma_lisr = 0u;
volatile uint32_t camera_diag_dma_ndtr = 0u;
volatile uint32_t camera_diag_dcmi_cr = 0u;
volatile uint32_t camera_diag_dma_cr = 0u;

static void gpio_af13(GPIO_TypeDef *port, unsigned pin){
    unsigned shift = pin * 2u;
    port->MODER = (port->MODER & ~(3u << shift)) | (2u << shift);
    port->PUPDR &= ~(3u << shift);
    port->OSPEEDR = (port->OSPEEDR & ~(3u << shift)) | (3u << shift);
    unsigned index = pin / 8u;
    unsigned afrshift = (pin % 8u) * 4u;
    port->AFR[index] = (port->AFR[index] & ~(15u << afrshift)) |
                       (13u << afrshift);
}

static cam_status_t wait_stream1_off(void){
    for (uint32_t n = CAM_DMA_STREAM_DISABLE_POLL; n != 0u; --n) {
        if ((DMA2_Stream1->CR & CAM_DMA_STREAM_ENABLE) == 0u) return CAM_OK;
    }
    return CAM_TIMEOUT;
}

static cam_status_t camera_dcmi_init(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                    RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN |
                    RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_DMA2EN;
    RCC->AHB2ENR |= (1u << 0); /* DCMIEN */
    (void)RCC->AHB2ENR;

    /* Camera pixel signal -> STM32 DCMI alternate-function input.
     * The chosen D6/D7 pins are PE5/PE6, leaving PB8/PB9 free for I2C1.
     */
    gpio_af13(GPIOC, 6u);  /* D0 */
    gpio_af13(GPIOC, 7u);  /* D1 */
    gpio_af13(GPIOC, 8u);  /* D2 */
    gpio_af13(GPIOC, 9u);  /* D3 */
    gpio_af13(GPIOC, 11u); /* D4 */
    gpio_af13(GPIOB, 6u);  /* D5 -> PB6, AF13 */
    gpio_af13(GPIOE, 5u);  /* D6 -> PE5, AF13 */
    gpio_af13(GPIOE, 6u);  /* D7 */
    gpio_af13(GPIOA, 4u);  /* HREF -> DCMI_HSYNC (high = valid line) */
    gpio_af13(GPIOB, 7u);  /* VSYNC (high = blanking) */
    gpio_af13(GPIOA, 6u);  /* PCLK (sample on rising edge) */

    /* Stop capture/stream before reconfiguration. */
    DCMI->CR = 0u;
    DMA2_Stream1->CR &= ~CAM_DMA_STREAM_ENABLE;
    cam_status_t s = wait_stream1_off();
    if (s != CAM_OK) return s;

    DMA2->LIFCR = CAM_DMA_ALL1;
    DCMI->ICR = CAM_DCMI_CLEAR_ALL;
    /* 8-bit mode, external synchronization, snapshot
     * OV7670 HREF is HIGH during valid pixels, LOW during blanking
     * RM0090 defines HSPOL as the HSYNC level when data are INVALID
     * HSPOL=0 therefore matches the OV7670 HREF blanking level
     * VSYNC is HIGH during blanking, so VSPOL=1
     * PCLK sampling edge remains rising, as in the existing driver
     */
    DCMI->CR = CAM_DCMI_SNAPSHOT | CAM_DCMI_PCLK_RISE | CAM_DCMI_VS_BLANK_HI;
    return CAM_OK;
}

static cam_status_t validate_dma_buffer(const uint32_t *buf, uint32_t word_capacity){
    if (buf == 0 || word_capacity < OV7670_FRAME_WORDS) return CAM_BAD_ARG;
    uintptr_t start = (uintptr_t)buf;
    uintptr_t end_exclusive = start + OV7670_FRAME_BYTES;
    /* F407 128 KiB contiguous DMA SRAM at 0x20000000 */
    if ((start & 3u) != 0u || end_exclusive < start ||
        start < (uintptr_t)0x20000000u ||
        end_exclusive > (uintptr_t)0x20020000u) return CAM_BAD_ARG;
    return CAM_OK;
}

static cam_status_t camera_dcmi_snapshot(uint32_t *buffer, uint32_t word_capacity, uint32_t timeout_polls){
    /* Clean up*/
    camera_diag_dcmi_risr = 0u;
    camera_diag_dma_lisr = 0u;
    camera_diag_dma_ndtr = 0u;
    camera_diag_dcmi_cr = 0u;
    camera_diag_dma_cr = 0u;

    cam_status_t s = validate_dma_buffer(buffer, word_capacity);
    if (s != CAM_OK || timeout_polls == 0u) return CAM_BAD_ARG;
    if ((DMA2_Stream1->CR & CAM_DMA_STREAM_ENABLE) != 0u ||
        (DCMI->CR & CAM_DCMI_CAPTURE) != 0u) return CAM_BUSY;

    DMA2->LIFCR = CAM_DMA_ALL1;
    DCMI->ICR = CAM_DCMI_CLEAR_ALL;

    DMA2_Stream1->CR = 0u;
    DMA2_Stream1->FCR = 0u; /* Direct mode, peripheral-to-memory. */
    DMA2_Stream1->PAR = (uint32_t)(uintptr_t)&DCMI->DR;
    DMA2_Stream1->M0AR = (uint32_t)(uintptr_t)buffer;
    DMA2_Stream1->NDTR = OV7670_FRAME_WORDS;

    /* Channel 1; priority HIGH; peripheral and memory 32-bit; MINC; P2M */
    DMA2_Stream1->CR = (1u << 25) | (2u << 16) |
                       (2u << 11) | (2u << 13) | (1u << 10);
    /* DCMI DMA request will fill the buffer after the next frame */
    DMA2_Stream1->CR |= CAM_DMA_STREAM_ENABLE;
    DCMI->CR |= CAM_DCMI_ENABLE;
    DCMI->CR |= CAM_DCMI_CAPTURE;

    cam_status_t outcome = CAM_TIMEOUT;
    uint32_t got_tc = 0u;
    uint32_t got_frame = 0u;
    for (uint32_t polls = 0u; polls < timeout_polls; ++polls) {
        uint32_t dcmi_flags = DCMI->RISR;
        uint32_t dma_flags = DMA2->LISR;

        if (dcmi_flags & CAM_DCMI_OVR) {
            outcome = CAM_DCMI_OVERRUN;
            break;
        }
        if (dcmi_flags & CAM_DCMI_ERR) {
            outcome = CAM_DCMI_OVERRUN; /* Unexpected sync error. */
            break;
        }
        if (dma_flags & (CAM_DMA_FE1 | CAM_DMA_DME1 | CAM_DMA_TE1)) {
            outcome = CAM_DMA_ERROR;
            break;
        }
        if (dma_flags & CAM_DMA_TC1) got_tc = 1u;
        if (dcmi_flags & CAM_DCMI_FRAME) got_frame = 1u;
        if (got_tc && got_frame) {
            outcome = CAM_OK;
            break;
        }
    }

    /* Preserve evidence before disabling and clearing peripheral flags */
    camera_diag_dcmi_risr = DCMI->RISR;
    camera_diag_dma_lisr = DMA2->LISR;
    camera_diag_dma_ndtr = DMA2_Stream1->NDTR;
    camera_diag_dcmi_cr = DCMI->CR;
    camera_diag_dma_cr = DMA2_Stream1->CR;

    DCMI->CR &= ~CAM_DCMI_CAPTURE;
    DMA2_Stream1->CR &= ~CAM_DMA_STREAM_ENABLE;
    s = wait_stream1_off();
    __DSB(); /* Ensure DMA memory writes are observed before buffer inspection */
    DMA2->LIFCR = CAM_DMA_ALL1;
    DCMI->ICR = CAM_DCMI_CLEAR_ALL;
    if (s != CAM_OK) return s;
    return outcome;
}

/* IMPORTANT: Set to 1 ONLY if all three TMUX1574 SEL pins are wired to PC0
 * AND the TMUX EN signals are biased correctly for normal operation
 */
#ifndef REACH_TMUX_ALL_SEL_ON_PC0
#define REACH_TMUX_ALL_SEL_ON_PC0 0
#endif

static cam_status_t from_I2C(I2C_STATUS s){
    if (s == I2C_OK) 
        return CAM_OK;
    if (s == I2C_BAD_ARG) 
        return CAM_BAD_ARG;
    if (s == I2C_TIMEOUT) 
        return CAM_TIMEOUT;
    if (s == I2C_BUSY) 
        return CAM_BUSY;
    return CAM_I2C_ERROR;
}

static cam_status_t configure_hsi_mco1(uint32_t div2){
    RCC->CR |= RCC_CR_HSION;
    uint32_t n = 200000u;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u && n-- != 0u) { }
    if ((RCC->CR & RCC_CR_HSIRDY) == 0u) 
        return CAM_TIMEOUT;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;

    /* PA8 = AF0, push-pull, high speed, no pull */
    GPIOA->MODER = (GPIOA->MODER & ~(3u << 16)) | (2u << 16);
    GPIOA->OTYPER &= ~(1u << 8);
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3u << 16)) | (3u << 16);
    GPIOA->PUPDR &= ~(3u << 16);
    GPIOA->AFR[1] &= ~0xFu;

    /* RCC CFGR MCO1 [22:21] = 00 = HSI
     * MCO1PRE [26:24] = 000 => /1 or 100 => /2 */
    RCC->CFGR = (RCC->CFGR & ~((3u << 21) | (7u << 24))) |
                (div2 ? (4u << 24) : 0u);
    return CAM_OK;
}

cam_status_t camera_xclk_hsi_init(void){
    return configure_hsi_mco1(0u);
}

cam_status_t camera_xclk_hsi_div2_init(void){
    return configure_hsi_mco1(1u);
}

cam_status_t camera_select_sccb(uint8_t index){
    if (index > 1u) return CAM_BAD_ARG;
    const uint8_t mask = (uint8_t)(1u << index);
    return from_I2C(I2C1_write(0x70u, &mask, 1u));
}

cam_status_t camera_capture_init(void){
    return camera_dcmi_init();
}

cam_status_t camera_capture(uint32_t *buffer, uint32_t buffer_words, uint32_t timeout_polls){
    return camera_dcmi_snapshot(buffer, buffer_words, timeout_polls);
}

cam_status_t camera_select_parallel(uint8_t index){
    if (index > 1u) return CAM_BAD_ARG;
#if REACH_TMUX_ALL_SEL_ON_PC0
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    GPIOC->MODER = (GPIOC->MODER & ~(3u << 0)) | (1u << 0);
    GPIOC->OTYPER &= ~(1u << 0);
    GPIOC->PUPDR &= ~(3u << 0);
    GPIOC->BSRR = index ? (1u << 0) : (1u << 16);
    return CAM_OK;
#else
    (void)index;
    return CAM_UNSUPPORTED; /* Specify real SEL wiring first. */
#endif
}
