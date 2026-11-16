#ifndef CDR_BITMAP_H
#define CDR_BITMAP_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "layer.h"

typedef struct CDR_Layer CDR_Layer;
typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_BITMAP_CHANNEL_UNKNOWN = 0,
    CDR_BITMAP_CHANNEL_GRAY = 1,
    CDR_BITMAP_CHANNEL_GRAYA = 2,
    CDR_BITMAP_CHANNEL_RGB = 3,
    CDR_BITMAP_CHANNEL_RGBA = 4,
    CDR_BITMAP_CHANNEL_CMYK = 5,
    CDR_BITMAP_CHANNEL_CMYKA = 6,
    CDR_BITMAP_CHANNEL_LAB = 7,
    CDR_BITMAP_CHANNEL_LABA = 8,
    CDR_BITMAP_CHANNEL_INDEXED = 9
} CDR_Bitmap_Channel;

typedef struct
{
    unsigned char *pixels;
    size_t pixel_count;
    unsigned char *alphas;
    size_t alpha_count;
    bool has_alpha;
    float x, y;
    int display_width, display_height;
    int width, height;
    CDR_Bitmap_Channel channel;
} CDR_Bitmap;

CDR_Object *cdr_bitmap(CDR_Layer *layer,
                       const uint8_t *pixels, size_t pixel_count,
                       const uint8_t *alphas, size_t alpha_count,
                       float x, float y, int width, int height,
                       CDR_Bitmap_Channel channel);

#endif