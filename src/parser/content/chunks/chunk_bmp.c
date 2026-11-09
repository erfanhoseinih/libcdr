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
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        bmp->file_id = cdr_read_uint(ptr + 0, 4);
        bmp->size = cdr_read_uint(ptr + 4, 4);
        bmp->offset = cdr_read_uint(ptr + 8, 4);

        bmp->root_size = node->size;
        bmp->root_offset = node->offset;

        if (bmp->file_id >= context->resources.content_file_count)
            return -1;

        uint8_t *raw = context->resources.content_files[bmp->file_id].raw.data;

        if (!raw)
            return -1;

        // bmp->data = raw + bmp->offset;
    }
    else
    {
        bmp->size = node->size;
        bmp->offset = node->offset;
        // bmp->data = node->data;
    }

    if (bmp->size == 0)
        return -1;

    printf("CDR_TOKEN_BMP \n");

    uint8_t *data = (uint8_t *)node->data;
    size_t size = node->size;

    size_t pos = 0;

    // while (pos < size)
    // {
    //     /* need at least 16 bytes of header (id + param1 + param2 + size) */

    //     if (pos + 16 > size)
    //     {
    //         fprintf(stderr, "cdr_parse_bitmaps: truncated data at offset %zu\n", pos);
    //         break;
    //     }

    CDR_Context_Bitmap bitmap;

    if (context->version >= CDR_VER_700)
    {
        bitmap.id = cdr_read_uint(data + pos, 4);
        pos += 4;
    }
    else
    {
        bitmap.id = cdr_read_uint(data + pos, 2);
        pos += 4;
    }

    if (context->version >= CDR_VER_700)
    {
        bitmap.param1 = cdr_read_uint(data + pos, 4);
        pos += 4;
    }
    else
    {
        bitmap.param1 = 0;
    }
    if (context->version >= CDR_VER_600)
    {
        bitmap.param2 = cdr_read_uint(data + pos, 4);
        pos += 4;
    }
    else
    {
        bitmap.param2 = 0;
    }

    bitmap.size = cdr_read_uint(data + pos, 4);
    pos += 4;

    printf("CDR_TOKEN_BMP id %d size %d \n", bitmap.id, bitmap.size);
    /* size must be at least 8 (it includes part of the header itself) */
    // if (bitmap.size < 8)
    // {
    //     fprintf(stderr, "cdr_parse_bitmaps: invalid bitmap.size (%u) at offset %zu\n",
    //             bitmap.size, pos);
    //     break;
    // }

    size_t payload_size = (size_t)bitmap.size - 8;

    /* make sure the payload doesn't run past the end of the buffer */
    // if (pos + payload_size > size)
    // {
    //     fprintf(stderr, "cdr_parse_bitmaps: payload out of bounds at offset %zu\n", pos);
    //     break;
    // }

    printf("bitmap pos %ld\n", pos);

    bitmap.data = data;

    bitmap.param3 = cdr_read_uint(data + pos + 4, 4);
    bitmap.param4 = cdr_read_uint(data + pos + 8, 4);
    bitmap.raw_image_size = cdr_read_uint(data + pos + 26, 4);

    int width_offset = context->version >= CDR_VER_600 ? 46 : 16;
    bitmap.width = cdr_read_uint(data + pos + width_offset, 4);

    bitmap.height = cdr_read_uint(data + pos + width_offset + 4, 4);

    bitmap.pixel_count = cdr_read_uint(data + pos + width_offset + 20, 4);

    if (context->version < CDR_VER_600)
    {
        bitmap.raw_image_size = bitmap.pixel_count;
    }

    printf("bitmap.width %d height %d pixel_count %d raw_image_size %d\n", bitmap.width, bitmap.height, bitmap.pixel_count, bitmap.raw_image_size);
    // bitmap.height = cdr_read_uint(data + pos + 50, 4);

    // bitmap.pixel_count = cdr_read_uint(data + pos + 66, 4);

    if (context->version >= CDR_VER_600)
    {
        bitmap.pixels = data + pos + 102;
        printf("bitmap.pixels pos %ld  %02X %02X %02X %02X \n", pos + 102,
               bitmap.pixels[0], bitmap.pixels[1], bitmap.pixels[2], bitmap.pixels[3]);

        if (CDR_MATCH2(data + pos + 102 + bitmap.pixel_count, "RI"))
        {
            int RI_len = cdr_read_uint(data + 46, 4);
            printf("RI_len %d\n", RI_len);
            bitmap.alphas = data + pos + 102 + bitmap.pixel_count + RI_len;
            bitmap.alpha_count = cdr_read_uint(data + pos + 102 + bitmap.pixel_count + 2, 4) - RI_len;
            bitmap.has_alpha = true;
        }
        else
        {
            bitmap.alpha_count = 0;
            bitmap.has_alpha = false;
        }
    }
    else
    {
        bitmap.pixels = data + pos + 72;
        printf("bitmap.pixels pos %ld  %02X %02X %02X %02X        %ld \n", pos + 72,
               bitmap.pixels[0], bitmap.pixels[1], bitmap.pixels[2], bitmap.pixels[3], pos + 72 + bitmap.pixel_count);

        if (CDR_MATCH2(data + 2 + bitmap.pixel_count, "RI"))
        {
            int RI_len = cdr_read_uint(data + 12, 4);
            printf("RI_len %d\n", RI_len);
            bitmap.alphas = data + bitmap.pixel_count + RI_len;
            bitmap.alpha_count = cdr_read_uint(data + bitmap.pixel_count + 2, 4) - RI_len;
            bitmap.has_alpha = true;
        }
        else
        {
            bitmap.alpha_count = 0;
            bitmap.has_alpha = false;
        }
    }
    pos += payload_size;

    CDR_Context_Bitmap *new_bitmaps = realloc(
        context->resources.bitmaps,
        (context->resources.bitmap_count + 1) * sizeof(CDR_Context_Bitmap));

    if (!new_bitmaps)
    {
        fprintf(stderr, "cdr_parse_bitmaps: realloc failed\n");
        return -1; /* previous context->bitmaps is still valid and untouched */
    }

    // printf("bitmap id %d size %d width %d height %d pixel_count %d raw_image_size %d param1 %d param2 %d param3 %d param4 %d  \n",
    //        bitmap.id, bitmap.size, bitmap.width, bitmap.height, bitmap.pixel_count, bitmap.raw_image_size, bitmap.param1, bitmap.param2, bitmap.param3, bitmap.param4);
    context->resources.bitmaps = new_bitmaps;
    context->resources.bitmaps[context->resources.bitmap_count] = bitmap;
    context->resources.bitmap_count++;
    // }

    return 0;
}