#ifndef REACH_VISION_H
#define REACH_VISION_H

#include <stdbool.h>
#include <stdint.h>

/* OV7670 QQVGA frame: 160 x 120, two RGB565 pixels per uint32_t. */
#define VISION_WIDTH       160u
#define VISION_HEIGHT      120u
#define VISION_FRAME_WORDS ((VISION_WIDTH * VISION_HEIGHT) / 2u)

/* 'true' means that the algorithm found a bottle
 * out_x and out_y receive the detected region's center coordinates
 * The input must be a COMPLETE frame in DMA-accessible SRAM
 */
bool find_bottle(const uint32_t *frame, uint16_t *out_x, uint16_t *out_y);

/* Checks whether a detected position is near the optical-image center. */
bool is_centered(uint16_t x, uint16_t y);

#endif
