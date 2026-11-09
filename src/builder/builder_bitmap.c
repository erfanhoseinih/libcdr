

#include <stdlib.h>
#include <math.h>
#include "cdr.h"
#include "builder.h"
#include "utils.h"
#include "context/context.h"
#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"
#include "transform.h"
#include "measure.h"

#include "builder_common.h"

CDR_Bitmap_Channel cdr_get_bitmap_channel(const CDR_Context_Bitmap *b)
{
    if (!b || b->width <= 0 || b->height <= 0)
        return CDR_BITMAP_CHANNEL_UNKNOWN;

    size_t channels = b->pixel_count / ((size_t)b->width * b->height);

    // printf("channels %d\n",channels);
    /* Corel stores alpha as a separate RI block */
    if (b->has_alpha)
        channels++;

    switch (channels)
    {
    case 1:
        return CDR_BITMAP_CHANNEL_GRAY;
    case 2:
        return CDR_BITMAP_CHANNEL_GRAYA;
    case 3:
        return CDR_BITMAP_CHANNEL_RGB;
    case 4:
        return CDR_BITMAP_CHANNEL_RGBA;
    case 5:
        return CDR_BITMAP_CHANNEL_RGBA;
    case 6:
        return CDR_BITMAP_CHANNEL_CMYKA;
    case 7:
        return CDR_BITMAP_CHANNEL_LAB;
    case 8:
        return CDR_BITMAP_CHANNEL_LABA;
    case 9:
        return CDR_BITMAP_CHANNEL_INDEXED;
    default:
        return CDR_BITMAP_CHANNEL_UNKNOWN;
    }
}

CDR_Object *cdr_builder_bitmap(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);

    CDR_Context_Loda_Bitmap *bl = &src_obj->loda.data.bitmap;
    CDR_Context_Bitmap *codec_bitmap = malloc(sizeof(CDR_Context_Bitmap));
    cdr_context_bitmap_get_by_id(context, bl->setting.id, &codec_bitmap);

    CDR_Bitmap_Channel channel = cdr_get_bitmap_channel(codec_bitmap);
    if (context->version < CDR_VER_600)
    {
        bl->setting.display_width = cdr_in_to_cm(abs(bl->setting.display_width * 100));
        bl->setting.display_height = cdr_in_to_cm(abs(bl->setting.display_height * 100));
    }
    printf("bitmap channel %d\n", channel);
    printf("bitmap width %d height %d\n", bl->setting.pixel_width, bl->setting.pixel_height);
    printf("bitmap display width %d height %d\n", bl->setting.display_width, bl->setting.display_height);
    printf("bitmap pixel_count %d alpha_count %d has_alpha %d\n", codec_bitmap->pixel_count, codec_bitmap->alpha_count, codec_bitmap->has_alpha);
    CDR_Object *bitmap = cdr_bitmap(
        dst_layer,
        codec_bitmap->pixels,
        codec_bitmap->pixel_count,
        codec_bitmap->alphas,
        codec_bitmap->alpha_count,
        0,
        0,

        codec_bitmap->width,
        codec_bitmap->height,
        channel);

    bitmap->data.bitmap.display_width = bl->setting.display_width;
    bitmap->data.bitmap.display_height = bl->setting.display_height;

    if (!bitmap)
        return NULL;

    return bitmap;
}