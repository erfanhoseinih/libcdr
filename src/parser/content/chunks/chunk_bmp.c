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

int cdr_parse_chunk_bmp(
    CDR_Context *context,
    CDR_Context_Bmp *bmp,
    CDR_Riff_Node *node)
{
    uint8_t *data = node->data;
    size_t pos = 0;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        bmp->file_id = cdr_read_uint(data, 4);
        bmp->size = cdr_read_uint(data + 4, 4);
        bmp->offset = cdr_read_uint(data + 8, 4);
        bmp->root_size = node->size;
        bmp->root_offset = node->offset;

        if (bmp->file_id >= context->resources.content_file_count ||
            !context->resources.content_files[bmp->file_id].raw.data)
            return -1;
    }
    else
    {
        bmp->size = node->size;
        bmp->offset = node->offset;
    }

    if (!bmp->size)
        return -1;

    CDR_Context_Bitmap bitmap = {0};

    bitmap.id = cdr_read_uint(data + pos, context->version >= CDR_VER_700 ? 4 : 2);
    pos += 4;

    if (context->version >= CDR_VER_700)
    {
        bitmap.param1 = cdr_read_uint(data + pos, 4);
        pos += 4;
    }

    if (context->version >= CDR_VER_600)
    {
        bitmap.param2 = cdr_read_uint(data + pos, 4);
        pos += 4;
    }

    bitmap.size = cdr_read_uint(data + pos, 4);
    pos += 4;

    bitmap.data = data;

    bitmap.param3 = cdr_read_uint(data + pos + 4, 4);
    bitmap.param4 = cdr_read_uint(data + pos + 8, 4);
    bitmap.raw_image_size = cdr_read_uint(data + pos + 26, 4);

    int width_offset = context->version >= CDR_VER_600 ? 46 : 16;

    bitmap.width = cdr_read_uint(data + pos + width_offset, 4);
    bitmap.height = cdr_read_uint(data + pos + width_offset + 4, 4);
    bitmap.pixel_count = cdr_read_uint(data + pos + width_offset + 20, 4);

    if (context->version < CDR_VER_600)
        bitmap.raw_image_size = bitmap.pixel_count;

    if (context->version >= CDR_VER_600)
    {
        size_t pixels_offset = context->version > CDR_VER_600 ? 118 : 114;
        size_t alpha_offset = pixels_offset + bitmap.pixel_count;

        bitmap.pixels = data + pixels_offset;

        if (CDR_MATCH2(data + alpha_offset, "RI"))
        {
            size_t ri_length = cdr_read_uint(data + alpha_offset + 10, 4);

            bitmap.alphas = data + alpha_offset + ri_length;
            bitmap.alpha_count = cdr_read_uint(data + alpha_offset + 42, 4);
            // printf("bitmap.alpha_count %d\n", bitmap.alpha_count);
            bitmap.has_alpha = true;

        }
    }
    else
    {
        bitmap.pixels = data + pos + 72;

        if (CDR_MATCH2(data + 2 + bitmap.pixel_count, "RI"))
        {
            size_t ri_length = cdr_read_uint(data + 12, 4);

            bitmap.alphas = data + bitmap.pixel_count + ri_length;
            bitmap.alpha_count = cdr_read_uint(data + bitmap.pixel_count + 2, 4) - ri_length;
            bitmap.has_alpha = true;
        }
    }

    size_t count = context->resources.bitmap_count;

    CDR_Context_Bitmap *bitmaps = realloc(
        context->resources.bitmaps,
        (count + 1) * sizeof(*bitmaps));

    if (!bitmaps)
    {
        fprintf(stderr, "cdr_parse_chunk_bmp: realloc failed\n");
        return -1;
    }

    context->resources.bitmaps = bitmaps;
    context->resources.bitmaps[count] = bitmap;
    context->resources.bitmap_count++;

    return 0;
}