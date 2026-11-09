

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"
#include "png_write.h"
#include "context/context.h"


static char *base64_encode(const unsigned char *data, size_t input_length, size_t *output_length)
{
    static const char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    *output_length = 4 * ((input_length + 2) / 3);
    char *encoded = malloc(*output_length + 1);
    if (!encoded)
        return NULL;

    size_t j = 0;
    size_t i;

    /* Process 3-byte chunks */
    for (i = 0; i + 2 < input_length; i += 3)
    {
        unsigned int triple = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2];

        encoded[j++] = table[(triple >> 18) & 0x3F];
        encoded[j++] = table[(triple >> 12) & 0x3F];
        encoded[j++] = table[(triple >> 6) & 0x3F];
        encoded[j++] = table[triple & 0x3F];
    }

    /* Handle remaining bytes */
    size_t remaining = input_length - i;

    if (remaining == 1)
    {
        unsigned int triple = data[i] << 16;
        encoded[j++] = table[(triple >> 18) & 0x3F];
        encoded[j++] = table[(triple >> 12) & 0x3F];
        encoded[j++] = '=';
        encoded[j++] = '=';
    }
    else if (remaining == 2)
    {
        unsigned int triple = (data[i] << 16) | (data[i + 1] << 8);
        encoded[j++] = table[(triple >> 18) & 0x3F];
        encoded[j++] = table[(triple >> 12) & 0x3F];
        encoded[j++] = table[(triple >> 6) & 0x3F];
        encoded[j++] = '=';
    }

    encoded[j] = '\0';
    return encoded;
}

static void buffer_write(void *context, const void *data, size_t size)
{
    memory_buffer *buf = (memory_buffer *)context;

    if (buf->size + size > buf->capacity)
    {
        buf->capacity = (buf->size + size) * 2;
        buf->data = realloc(buf->data, buf->capacity);
    }

    memcpy(buf->data + buf->size, data, size);
    buf->size += size;
}

 
static unsigned char *strip_row_padding(const unsigned char *pixels,
                                        const unsigned char *alphas,
                                        int width,
                                        int height,
                                        CDR_Bitmap_Channel channel)
{
    int channels;

    switch (channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        channels = 1;
        break;

    case CDR_BITMAP_CHANNEL_GRAYA:
        channels = 2;
        break;

    case CDR_BITMAP_CHANNEL_RGB:
        channels = 3;
        break;

    case CDR_BITMAP_CHANNEL_RGBA:
        channels = 4;
        break;

    default:
        return NULL;
    }

    int color_channels = (channel == CDR_BITMAP_CHANNEL_GRAY || channel == CDR_BITMAP_CHANNEL_GRAYA) ? 1 : 3;
    int src_stride = (width * color_channels + 3) & ~3;

    // int src_stride = ((width * (channels > 2 ? channels - (alphas ? 1 : 0) : 1)) + 3) & ~3;
    int alpha_stride = (alphas != NULL) ? ((width + 3) & ~3) : 0;
    int dst_stride = width * channels;

    unsigned char *dst = malloc((size_t)dst_stride * height);
    if (!dst)
        return NULL;

    for (int y = 0; y < height; y++)
    {
        const unsigned char *src_row =
            pixels + (size_t)(height - 1 - y) * src_stride;

        const unsigned char *alpha_row =
            alphas ? alphas + (size_t)(height - 1 - y) * alpha_stride : NULL;

        unsigned char *dst_row =
            dst + (size_t)y * dst_stride;

        for (int x = 0; x < width; x++)
        {
            switch (channel)
            {
            case CDR_BITMAP_CHANNEL_GRAY:
            {
                dst_row[x] = src_row[x];
                break;
            }

            case CDR_BITMAP_CHANNEL_GRAYA:
            {
                dst_row[x * 2 + 0] = src_row[x];
                dst_row[x * 2 + 1] = alpha_row ? alpha_row[x] : 255;
                break;
            }

            case CDR_BITMAP_CHANNEL_RGB:
            {
                const unsigned char *s = src_row + x * 3;

                dst_row[x * 3 + 0] = s[2]; // B -> R
                dst_row[x * 3 + 1] = s[1]; // G
                dst_row[x * 3 + 2] = s[0]; // R -> B
                break;
            }

            case CDR_BITMAP_CHANNEL_RGBA:
            {
                const unsigned char *s;
                unsigned char a;
                if (alphas)
                {
                    s = src_row + x * 3;
                    a = alpha_row[x];
                }
                else
                {
                    s = src_row + x * 4;
                    a = s[3];
                }
                dst_row[x * 4 + 0] = s[2];
                dst_row[x * 4 + 1] = s[1];
                dst_row[x * 4 + 2] = s[0];
                dst_row[x * 4 + 3] = a;
                break;
            }

            default:
                free(dst);
                return NULL;
            }
        }
    }

    return dst;
}

static int cdr_bitmap_channel_count(CDR_Bitmap_Channel channel)
{
    switch (channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        return 1;
    case CDR_BITMAP_CHANNEL_GRAYA:
        return 2;
    case CDR_BITMAP_CHANNEL_RGB:
        return 3;
    case CDR_BITMAP_CHANNEL_RGBA:
        return 4;
    default:
        return 0;
    }
}

static unsigned char *bitmap_to_png(const unsigned char *pixels,
                                    int width,
                                    int height,
                                    CDR_Bitmap_Channel channel,
                                    size_t *out_size)
{
    int channels = cdr_bitmap_channel_count(channel);

    if (channels == 0)
    {
        *out_size = 0;
        return NULL;
    }

    memory_buffer buf = {0};

    buf.capacity = (size_t)width * height * channels + 1024;
    buf.data = malloc(buf.capacity);

    if (!buf.data)
    {
        *out_size = 0;
        return NULL;
    }

    if (!cdr_png_write_to_func(buffer_write,
                               &buf,
                               width,
                               height,
                               channels,
                               pixels,
                               width * channels))
    {
        free(buf.data);
        *out_size = 0;
        return NULL;
    }

    *out_size = buf.size;
    return buf.data;
}



static void cdr_bitmap_local_size(CDR_Object *obj, double *w_local, double *h_local)
{
 CDR_Bitmap *bmp = &obj->data.bitmap;

    *w_local = fabs(svg_unit(bmp->display_height));
    *h_local = fabs(svg_unit(bmp->display_width));
}

void write_svg_image_transform(FILE *f, CDR_Object *obj)
{
    CDR_Transform *t = &obj->transform;

    double w_local, h_local;
    cdr_bitmap_local_size(obj, &w_local, &h_local);

    double a = t->m[0];
    double b = t->m[1];
    double c = t->m[2];
    double d = t->m[3];

    double cx = svg_unit(t->x);
    double cy = g_page_h - svg_unit(t->y);

    double half_w = w_local / 2.0;
    double half_h = h_local / 2.0;

    double e = cx - (a * half_w + c * half_h);
    double ff = cy - (b * half_w + d * half_h);

    if (fabs(a - 1.0) < 1e-9 && fabs(b) < 1e-9 &&
        fabs(c) < 1e-9 && fabs(d - 1.0) < 1e-9 &&
        fabs(e) < 1e-9 && fabs(ff) < 1e-9)
        return;

    fprintf(f,
        "transform=\"matrix(%0.10f %0.10f %0.10f %0.10f %0.10f %0.10f)\" ",
        a, b, c, d, e, ff);
}

void svg_write_image(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile,CDR_Version version)
{
    CDR_Bitmap *bmp = &obj->data.bitmap;

    if (!bmp || !bmp->pixels || bmp->width <= 0 || bmp->height <= 0)
        return;

    int channels = cdr_bitmap_channel_count(bmp->channel);
    if (channels == 0)
        return;

    unsigned char *pixels = strip_row_padding(
        bmp->pixels, bmp->alphas, bmp->width, bmp->height, bmp->channel);
    if (!pixels)
        return;

    size_t png_size;
    unsigned char *png_data = bitmap_to_png(
        pixels, bmp->width, bmp->height, bmp->channel, &png_size);
    free(pixels);
    if (!png_data)
        return;

    size_t b64_len;
    char *b64 = base64_encode(png_data, png_size, &b64_len);
    free(png_data);
    if (!b64)
        return;

    double w_local, h_local;
    cdr_bitmap_local_size(obj, &w_local, &h_local);

    fprintf(f,
            "  <image   "
            "width=\"%.4f\" height=\"%.4f\" ",
            w_local, h_local);
    write_svg_image_transform(f, obj);
    fprintf(f,
            "href=\"data:image/png;base64,%s\" />\n",
            b64);
    free(b64);
}