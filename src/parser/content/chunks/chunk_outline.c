#include <stdlib.h>
#include "cdr.h"
#include "utils.h"

#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"
#include "icc.h"
#include "palette.h"

#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#include "utils.h"
#include "zip.h"
#include "cdr.h"
#include "context/context.h"
#include "xml/xml.h"
#include "json/json.h"
#include "content/content.h"

#include "math/measure.h"

static const char *cdr_uniform_fill_name(uint16_t mode)
{
    switch (mode)
    {

    case CDR_CONTEXT_COLOR_CMYK100:
        return "CMYK";
    case CDR_CONTEXT_COLOR_CMYK255:
        return "CMYK";

    case CDR_CONTEXT_COLOR_PALETTE_LAB:
        return "PALETTE_LAB";

    case CDR_CONTEXT_COLOR_RGB:
        return "RGB";

    case CDR_CONTEXT_COLOR_CMY:
        return "CMY";

    case CDR_CONTEXT_COLOR_HSB:
        return "HSB";

    case CDR_CONTEXT_COLOR_HLS:
        return "HLS";

    case CDR_CONTEXT_COLOR_GRAY:
        return "GRAY";

    case CDR_CONTEXT_COLOR_YIQ:
        return "YIQ";

    case CDR_CONTEXT_COLOR_CMYK:
        return "CMYK";

    case CDR_CONTEXT_COLOR_LAB:
        return "LAB";

    case CDR_CONTEXT_COLOR_PALETTE:
        return "PALETTE";

    case CDR_CONTEXT_COLOR_REG:
        return "REGISTRATION";

    default:
        return "UNKNOWN";
    }
}

static size_t cdr_color_mode_size(uint16_t mode)
{
    switch (mode)
    {
    case CDR_CONTEXT_COLOR_RGB:
    case CDR_CONTEXT_COLOR_CMY:
    case CDR_CONTEXT_COLOR_LAB:
    case CDR_CONTEXT_COLOR_YIQ:
        return 3;
    case CDR_CONTEXT_COLOR_CMYK:
    case CDR_CONTEXT_COLOR_CMYK100:
    case CDR_CONTEXT_COLOR_CMYK255:
    case CDR_CONTEXT_COLOR_HSB:
    case CDR_CONTEXT_COLOR_HLS:
        return 4;
    case CDR_CONTEXT_COLOR_GRAY:
        return 1;
    default:
        return 0;
    }
}

static void cdr_print_color_value(const char *prefix, const CDR_Context_Outl *v)
{
    if (!prefix)
        prefix = "";

    size_t n = cdr_color_mode_size(v->mode);
    if (n == 0 || n > sizeof v->raw)
        n = sizeof v->raw;

    /* بایت‌های خام به صورت یک رشته‌ی hex */
    char raw[4 * 3 + 1] = {0};
    for (size_t i = 0; i < n; i++)
        snprintf(raw + i * 3, sizeof raw - i * 3, "%02X ", v->raw[i]);
    if (n > 0)
        raw[n * 3 - 1] = '\0'; /* حذف فاصله‌ی آخر */

    const char *name = cdr_uniform_fill_name(v->mode);

    switch (v->mode)
    {
    case CDR_CONTEXT_COLOR_RGB:
        printf("%s %s r=%u g=%u b=%u  hex=#%02X%02X%02X  [raw %s]\n",
               prefix, name, v->r, v->g, v->b, v->r, v->g, v->b, raw);
        break;

    case CDR_CONTEXT_COLOR_CMYK:
        printf("%s %s c=%.1f%% m=%.1f%% y=%.1f%% k=%.1f%%  [raw %s]\n",
               prefix, name,
               v->c / 255.0 * 100, v->m / 255.0 * 100,
               v->y / 255.0 * 100, v->k / 255.0 * 100, raw);
        break;

    case CDR_CONTEXT_COLOR_CMYK100:
        printf("%s %s c=%u%% m=%u%% y=%u%% k=%u%%  [raw %s]\n",
               prefix, name, v->c, v->m, v->y, v->k, raw);
        break;
    case CDR_CONTEXT_COLOR_CMYK255:
        printf("%s %s c=%d m=%d y=%d k=%d  [raw %s]\n",
               prefix, name,
               v->c, v->m,
               v->y, v->k, raw);
        break;

    case CDR_CONTEXT_COLOR_CMY:
        printf("%s %s c=%.1f%% m=%.1f%% y=%.1f%%  [raw %s] (scale unverified)\n",
               prefix, name,
               v->c / 255.0 * 100, v->m / 255.0 * 100, v->y / 255.0 * 100, raw);
        break;

    case CDR_CONTEXT_COLOR_GRAY:
        printf("%s %s k=%u (%.1f%%)  [raw %s] (scale unverified)\n",
               prefix, name, v->k, v->k / 255.0 * 100, raw);
        break;

    case CDR_CONTEXT_COLOR_HSB:
        printf("%s %s h=%u s=%.1f%% b=%.1f%%  [raw %s]\n",
               prefix, name, v->h,
               v->s / 255.0 * 100, v->b / 255.0 * 100, raw);
        break;

    case CDR_CONTEXT_COLOR_HLS:
        printf("%s %s h=%u l=%.1f%% s=%.1f%%  [raw %s]\n",
               prefix, name, v->h,
               v->l / 255.0 * 100, v->s / 255.0 * 100, raw);
        break;

    case CDR_CONTEXT_COLOR_LAB:
        printf("%s %s L=%.1f a=%.1f b=%d  [raw %s]\n",
               prefix, name,
               v->l / 255.0 * 100,
               v->a / 255.0 * 100 / 2,
               (int)v->b - 128, raw);
        break;

    case CDR_CONTEXT_COLOR_YIQ:
        printf("%s %s y=%u i=%u q=%u  [raw %s] (scale unverified)\n",
               prefix, name, v->y, v->i, v->q, raw);
        break;

    default:
        printf("%s %s (mode=%u) unsupported  [raw %s]\n",
               prefix, name, (unsigned)v->mode, raw);
        break;
    }
}

static int cdr_read_color_by_mode(uint16_t mode, const uint8_t *p, size_t avail, CDR_Context_Outl *out)
{

    out->mode = mode;

    size_t need = cdr_color_mode_size(mode);
    if (need == 0 || avail < need)
        return -1;

    memcpy(out->raw, p, need);

    switch (mode)
    {
    case CDR_CONTEXT_COLOR_RGB: /* ترتیب فایل: B, G, R */
        out->b = p[0];
        out->g = p[1];
        out->r = p[2];
        break;
    case CDR_CONTEXT_COLOR_CMYK:
        out->c = p[0];
        out->m = p[1];
        out->y = p[2];
        out->k = p[3];
        break;
    case CDR_CONTEXT_COLOR_CMYK100:
        out->c = p[0];
        out->m = p[1];
        out->y = p[2];
        out->k = p[3];
        break;
    case CDR_CONTEXT_COLOR_CMYK255:
        out->c = p[0];
        out->m = p[1];
        out->y = p[2];
        out->k = p[3];
        break;
    case CDR_CONTEXT_COLOR_CMY:
        out->c = p[0];
        out->m = p[1];
        out->y = p[2];
        break;
    case CDR_CONTEXT_COLOR_GRAY:
        out->k = p[0]; /* نیاز به تأیید با dump */
        break;
    case CDR_CONTEXT_COLOR_HSB:
        out->h = (uint16_t)cdr_read_uint(p, 2);
        out->s = p[2];
        out->b = p[3];
        break;
    case CDR_CONTEXT_COLOR_HLS:
        out->h = (uint16_t)cdr_read_uint(p, 2);
        out->l = p[2];
        out->s = p[3];
        break;
    case CDR_CONTEXT_COLOR_LAB:
        out->l = p[0];
        out->a = p[1];
        out->b = p[2];
        break;
    case CDR_CONTEXT_COLOR_YIQ:
        out->y = p[0];
        out->i = p[1];
        out->q = p[2];
        break;
    default:
        return -1;
    }
    return 0;
}

int cdr_parse_chunk_outl(CDR_Context *context, CDR_Context_Outl *outl, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        outl->file_id = cdr_read_uint(ptr + 0, 4);
        outl->size = cdr_read_uint(ptr + 4, 4);
        outl->offset = cdr_read_uint(ptr + 8, 4);

        outl->root_size = node->size;
        outl->root_offset = node->offset;

        ptr = context->resources.content_files[outl->file_id].raw.data + outl->offset;
    }
    else
    {

        outl->size = node->size;
        outl->offset = node->offset;
    }

    if (context->generation == CDR_FORMAT_GEN_3)
    {
    }

    int pos = 0;
    outl->id = cdr_read_uint(ptr + pos, 4);
    pos += 4;

    // printf("outl->id %d\n", outl->id);

    // it works util 13 vers

    if (context->version >= CDR_VER_1300)
    {
        // that loop data sorted
        // 4 byte id , 4 byte size , other data by the size value
        while (pos < outl->size)
        {
            int table_id = cdr_read_uint(ptr + pos, 4);
            if (!table_id)
                break;
            pos += 4;
            int table_size = cdr_read_uint(ptr + pos, 4);
            pos += 4;
            // printf("outl table_id %d  pos %d\n", table_id, pos);

            if (table_id == 2)
            {
                outl->mode = cdr_read_uint(ptr + pos + 5, 2);
                // printf("outl->mode %d\n", outl->mode);

                cdr_read_color_by_mode(outl->mode, ptr + pos + 13, outl->size - (size_t)pos, outl);
                // cdr_print_color_value("outl", outl);
            }

            if (table_id == 1)
            {
                outl->width = cdr_read_int(ptr + pos + 6, 4);
                // printf("outl->width  %d  pos %d\n", outl->width, pos + 6);
                outl->mode = cdr_read_uint(ptr + pos + 64, 2);

                if (outl->mode != CDR_CONTEXT_COLOR_UNKNOW)
                {
                    // printf("outl->mode %d\n", outl->mode);
                    cdr_read_color_by_mode(outl->mode, ptr + pos + 72, outl->size - (size_t)pos, outl);
                    // cdr_print_color_value("outl", outl);
                }
            }

            if (table_size > 0)
                pos += table_size;
            else
                pos++;
        }
    }
    else if (context->version <= CDR_VER_1200 && context->version >= CDR_VER_600)
    {

        pos = 12;
        outl->width = cdr_read_int(ptr + pos, 4);
        // printf("outl->width  %d  pos %d\n", outl->width, pos);
        pos = 76;
        outl->mode = cdr_read_uint(ptr + pos, 2);
        // printf("outl->mode %d\n", outl->mode);
        pos = 84;
        cdr_read_color_by_mode(outl->mode, ptr + pos, outl->size - (size_t)pos, outl);
        // cdr_print_color_value("outl", outl);
    }
    else if (context->version <= CDR_VER_600 && context->version >= CDR_VER_500)
    {

        pos = 10;
        outl->width = cdr_read_int(ptr + pos, 2);
        // printf("outl->width  %d  pos %d\n", outl->width, pos);
        pos = 16;
        outl->mode = cdr_read_uint(ptr + pos, 2);
        // printf("outl->mode %d\n", outl->mode);
        pos = 24;
        cdr_read_color_by_mode(outl->mode, ptr + pos, outl->size - (size_t)pos, outl);
        // cdr_print_color_value("outl", outl);
    }
    else if (context->version < CDR_VER_500 && context->version >= CDR_VER_400)
    {

        pos = 10;
        outl->width = cdr_read_int(ptr + pos, 2);
        // printf("outl->width  %d  pos %d\n", outl->width, pos);

        // pos 18 is color 1 reverse value 0 means 255  and same thing happend in pos 20 and pos 22 but in 24 is k or black same value

        // pos = 16;
        outl->mode = 3; // cdr_read_uint(ptr + pos, 2)
        // printf("outl->mode %d\n", outl->mode);
        pos = 24;

        outl->c = (float)(cdr_read_uint(ptr + 18, 2) / 100.0) * 255;
        outl->m = (float)(cdr_read_uint(ptr + 20, 2) / 100.0) * 255;
        outl->y = (float)(cdr_read_uint(ptr + 22, 2) / 100.0) * 255;
        outl->k = (float)(cdr_read_uint(ptr + 24, 2) / 100.0) * 255;

        // printf("%s %s c=%.1f m=%.1f y=%.1f k=%.1f \n",
        //        "outl", "CMYK",
        //        (float)outl->c, (float)outl->m,
        //        (float)outl->y, (float)outl->k);
    }

    return 0;
}