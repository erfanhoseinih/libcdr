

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

 
static void cdr_blur_pass(const uint8_t *src, uint8_t *dst, size_t w, size_t h, int r, int horizontal)
{
    long size = 2L * r + 1;
    size_t len = horizontal ? w : h;         
    size_t lines = horizontal ? h : w;       
    size_t step = horizontal ? 1 : w;        
    size_t line_step = horizontal ? w : 1;   

    for (size_t l = 0; l < lines; l++)
    {
        const uint8_t *s = src + l * line_step;
        uint8_t *d = dst + l * line_step;

        long sum = 0;
        for (long k = -r; k <= r; k++)
        {
            long idx = k < 0 ? 0 : (k >= (long)len ? (long)len - 1 : k);
            sum += s[idx * step];
        }

        for (size_t i = 0; i < len; i++)
        {
            d[i * step] = (uint8_t)((sum + size / 2) / size);

            long out_idx = (long)i - r;
            long in_idx = (long)i + r + 1;
            if (out_idx < 0) out_idx = 0;
            if (in_idx >= (long)len) in_idx = (long)len - 1;
            sum += s[in_idx * step] - s[out_idx * step];
        }
    }
}

static void cdr_smooth_alpha(uint8_t *a, size_t w, size_t h, int radius, int passes)
{
    if (!a || !w || !h || radius < 1 || passes < 1)
        return;

    uint8_t *tmp = malloc(w * h);
    if (!tmp)
        return;

    for (int p = 0; p < passes; p++)
    {
        cdr_blur_pass(a, tmp, w, h, radius, 1);   
        cdr_blur_pass(tmp, a, w, h, radius, 0);    
    }

    free(tmp);
}

CDR_Object *cdr_builder_bitmap(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);
    (void)has_bbox;

    CDR_Context_Loda_Bitmap *bl = &src_obj->loda.data.bitmap;

    CDR_Context_Bitmap *codec_bitmap = NULL;
    cdr_context_bitmap_get_by_id(context, bl->setting.id, &codec_bitmap);
    if (!codec_bitmap)
        return NULL;

    CDR_Bitmap_Channel channel = cdr_get_bitmap_channel(codec_bitmap);

    if (context->version < CDR_VER_600)
    {
        bl->setting.display_width = cdr_in_to_cm(abs(bl->setting.display_width * 100));
        bl->setting.display_height = cdr_in_to_cm(abs(bl->setting.display_height * 100));
    }

    // printf("bitmap channel %d\n", channel);
    // printf("bitmap width %d height %d\n", bl->setting.pixel_width, bl->setting.pixel_height);
    // printf("bitmap display width %d height %d\n", bl->setting.display_width, bl->setting.display_height);
    // printf("bitmap pixel_count %d alpha_count %d has_alpha %d\n",
    //        codec_bitmap->pixel_count, codec_bitmap->alpha_count, codec_bitmap->has_alpha);

    const uint8_t *alphas = (const uint8_t *)codec_bitmap->alphas;
    size_t alpha_count = codec_bitmap->alpha_count;
    uint8_t *alpha_buf = NULL;

    if (context->version == CDR_VER_600 && codec_bitmap->has_alpha)
    {
      
        size_t bw = codec_bitmap->width;
        size_t bh = codec_bitmap->height;
        size_t stride = ((bw + 31) / 32) * 4;       // 164 -> 24
        size_t mask_size = stride * bh;             // 3792

        if (bw && bh && alphas && alpha_count >= mask_size)
        {
            alpha_buf = malloc(bw * bh);
            if (alpha_buf)
            {
                for (size_t row = 0; row < bh; row++)
                {
                    const uint8_t *src = alphas + row * stride;
                    uint8_t *dst = alpha_buf + row * bw;

                    for (size_t col = 0; col < bw; col++)
                    {
                        int bit = (src[col >> 3] >> (7 - (col & 7))) & 1;
                        dst[col] = bit ? 255 : 0;   
                    }
                }

                alpha_count = bw * bh;              
                cdr_smooth_alpha(alpha_buf, bw, bh, 2, 3);  
                alphas = alpha_buf;
            }
            else
            {
                alphas = NULL;
                alpha_count = 0;
            }
        }
        else
        {
            alphas = NULL;
            alpha_count = 0;
        }

        printf("bitmap v6 expanded alpha_count %zu\n", alpha_count);
    }

    CDR_Object *bitmap = cdr_bitmap(
        dst_layer,
        codec_bitmap->pixels,
        codec_bitmap->pixel_count,
        (int8_t *)alphas,
        alpha_count,
        0,
        0,
        codec_bitmap->width,
        codec_bitmap->height,
        channel);

 
    free(alpha_buf);

    if (!bitmap)
        return NULL;

    bitmap->data.bitmap.display_width = bl->setting.display_width;
    bitmap->data.bitmap.display_height = bl->setting.display_height;

    return bitmap;
}