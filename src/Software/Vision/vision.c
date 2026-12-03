#include "vision.h"
#include <stddef.h>

/* 
 * Set to 0 if a color-bar test shows the other order is correct
 * This swaps the two BYTES within each 16-bit pixel
 */
#define VISION_SWAP_PIXEL_BYTES 1
#define FOREGROUND_THRESHOLD 180

static uint16_t get_pixel(const uint32_t *frame, uint16_t x, uint16_t y){
    uint32_t pixel_index = (uint32_t)y * VISION_WIDTH + x;
    uint32_t word = frame[pixel_index / 2u];

    // Each 32-bit word holds two 16-bit pixels
    uint16_t pixel = (uint16_t)(word >> (16u * (pixel_index % 2u)));

#if VISION_SWAP_PIXEL_BYTES
    pixel = (uint16_t)((pixel << 8) | (pixel >> 8));
#endif
    return pixel;
}

/* 
 * RGB565 
 * The channels are in ranges R=0..31, G=0..63, B=0..31
 */
static bool is_foreground(uint16_t pixel){
    uint8_t red   = (uint8_t)((pixel >> 11) & 0x1Fu);
    uint8_t green = (uint8_t)((pixel >> 5)  & 0x3Fu);
    uint8_t blue  = (uint8_t)(pixel & 0x1Fu);

    uint32_t red8_bit   = (red * 255u) / 31u;
    uint32_t green8_bit = (green * 255u) / 63u;
    uint32_t blue8_bit  = (blue * 255u) / 31u;

    uint64_t luminance = (299 * red8_bit + 587 * green8_bit + 114 * blue8_bit) / 1000;

    return luminance < FOREGROUND_THRESHOLD;
}

bool find_bottle(const uint32_t *frame, uint16_t *out_x, uint16_t *out_y){
    if (frame == NULL || out_x == NULL || out_y == NULL)
        return false;

    uint16_t min_x = VISION_WIDTH;
    uint16_t min_y = VISION_HEIGHT;
    uint16_t max_x = 0;
    uint16_t max_y = 0;
    uint32_t foreground_count = 0;

    for (uint16_t y = 0; y < VISION_HEIGHT; ++y) {
        for (uint16_t x = 0; x < VISION_WIDTH; ++x) {
            uint16_t pixel = get_pixel(frame, x, y);

            if (!is_foreground(pixel))
                continue;

            foreground_count++;

            // Update min_x, max_x, min_y, max_y
            if(x < min_x)
                min_x = x;
            
            if(y < min_y)
                min_y = y;
            
            if(x > max_x)
                max_x = x;
            
            if(y > max_y)
                max_y = y;
            
        }
    }

    // Everything is white/no foreground detected/foreground is incredibly small
    if(foreground_count < 200)
        return false;

    // Check if shape is bottle shaped
    uint16_t box_width = max_x - min_x + 1;
    uint16_t box_height = max_y - min_y + 1;

    // Bottle = taller than wide
    if (box_height <= box_width)
        return false; // not bottle
    
    *out_x = (min_x + max_x) / 2
    *out_y = (min_y + max_y) / 2
    
    return true;
}

/* Example of a complete small function: 5-pixel tolerance in each axis */
bool is_centered(uint16_t x, uint16_t y){
    const int32_t target_x = (int32_t)(VISION_WIDTH / 2u);
    const int32_t target_y = (int32_t)(VISION_HEIGHT / 2u);
    const int32_t tolerance = 5;

    int32_t error_x = (int32_t)x - target_x;
    int32_t error_y = (int32_t)y - target_y;

    return (error_x >= -tolerance && error_x <= tolerance && error_y >= -tolerance && error_y <= tolerance);
}
