

#include <stdlib.h>
#include "cdr.h"

#include "context/context.h"

#include "riff/riff.h"
#include "deflate/deflate.h"
#include "zip.h"

#include "io.h"
#include "color.h"
#include "utils.h"
#include "tokens.h"

#include "parser.h"

 

int cdr_parse_list_bitmaps(CDR_Context *context, CDR_Riff_Node *node)
{

    while (node)
    {

        if (node->token == CDR_TOKEN_BMP)
        {

            // printf("CDR_TOKEN_BMP \n");

            uint8_t *data = (uint8_t *)node->data;
            size_t size = node->size;

            size_t pos = 0;

            while (pos < size)
            {
                /* need at least 16 bytes of header (id + param1 + param2 + size) */
                if (pos + 16 > size)
                {
                    fprintf(stderr, "cdr_parse_bitmaps: truncated data at offset %zu\n", pos);
                    break;
                }

                CDR_Context_Bitmap bitmap;

                bitmap.id = cdr_read_uint(data + pos, 4);
                pos += 4;

                bitmap.param1 = cdr_read_uint(data + pos, 4);
                pos += 4;

                bitmap.param2 = cdr_read_uint(data + pos, 4);
                pos += 4;

                bitmap.size = cdr_read_uint(data + pos, 4);
                pos += 4;

                /* size must be at least 8 (it includes part of the header itself) */
                if (bitmap.size < 8)
                {
                    fprintf(stderr, "cdr_parse_bitmaps: invalid bitmap.size (%u) at offset %zu\n",
                            bitmap.size, pos);
                    break;
                }

                size_t payload_size = (size_t)bitmap.size - 8;

                /* make sure the payload doesn't run past the end of the buffer */
                if (pos + payload_size > size)
                {
                    fprintf(stderr, "cdr_parse_bitmaps: payload out of bounds at offset %zu\n", pos);
                    break;
                }

                bitmap.data = data + pos - 16;

                bitmap.param3 = cdr_read_uint(data + pos + 4, 4);
                bitmap.param4 = cdr_read_uint(data + pos + 8, 4);
                bitmap.raw_image_size = cdr_read_uint(data + pos + 26, 4);
                bitmap.width = cdr_read_uint(data + pos + 46, 4);

                bitmap.height = cdr_read_uint(data + pos + 50, 4);

                bitmap.pixel_count = cdr_read_uint(data + pos + 66, 4);

                bitmap.pixels = data + pos + 102;

                if (CDR_MATCH2(data + pos + 102 + bitmap.pixel_count, "RI"))
                {

                    bitmap.alphas = data + pos + 102 + bitmap.pixel_count + 78;
                    bitmap.alpha_count = cdr_read_uint(data + pos + 102 + bitmap.pixel_count + 2, 4) - 78;
                    bitmap.has_alpha = true;
                }
                else
                {
                    bitmap.alpha_count = 0;
                    bitmap.has_alpha = false;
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
            }
        }

        node = node->next;
    }
}

int cdr_parser_cmpr_bitmaps(CDR_Context *context)
{
    if (!context)
        return -1;

    for (int i = 0; i < context->source.riff_cmpr_count; i++)
    {
        if (!context->source.riffs_cmpr[i])
            continue;

        CDR_Riff_Node *root = context->source.riffs_cmpr[i]->root;

        if (!root)
            continue;

        CDR_Riff_Node *node = root->children;

        while (node)
        {
            if (CDR_MATCH4(node->name, CDR_LIST_BMPT))
            {
                if (node->children)
                {
                    cdr_parse_list_bitmaps(
                        context,
                        node->children
                    );
                }
            }

            node = node->next;
        }
    }

    return 0;
}

int cdr_parser_content_bitmaps(CDR_Context *context)
{
    /* find the Bitmaps.dat file in the whole array, not just index 0 */
    int file_index = -1;
    for (size_t i = 0; i < context->resources.content_file_count; i++)
    {
        if (strcmp(context->resources.content_files[i].filename, "Bitmaps.dat") == 0)
        {
            file_index = (int)i;
            break;
        }
    }

    if (file_index < 0)
        return -1; /* file not found */

    uint8_t *data = context->resources.content_files[file_index].raw.data;
    size_t size = context->resources.content_files[file_index].raw.size;

    size_t pos = 0;

    while (pos < size)
    {
        /* need at least 16 bytes of header (id + param1 + param2 + size) */
        if (pos + 16 > size)
        {
            fprintf(stderr, "cdr_parse_bitmaps: truncated data at offset %zu\n", pos);
            break;
        }

        CDR_Context_Bitmap bitmap;

        bitmap.id = cdr_read_uint(data + pos, 4);
        pos += 4;

        bitmap.param1 = cdr_read_uint(data + pos, 4);
        pos += 4;

        bitmap.param2 = cdr_read_uint(data + pos, 4);
        pos += 4;

        bitmap.size = cdr_read_uint(data + pos, 4);
        pos += 4;

        /* size must be at least 8 (it includes part of the header itself) */
        if (bitmap.size < 8)
        {
            fprintf(stderr, "cdr_parse_bitmaps: invalid bitmap.size (%u) at offset %zu\n",
                    bitmap.size, pos);
            break;
        }

        size_t payload_size = (size_t)bitmap.size - 8;

        /* make sure the payload doesn't run past the end of the buffer */
        if (pos + payload_size > size)
        {
            fprintf(stderr, "cdr_parse_bitmaps: payload out of bounds at offset %zu\n", pos);
            break;
        }

        bitmap.data = data + pos - 16;

        bitmap.param3 = cdr_read_uint(data + pos + 4, 4);
        bitmap.param4 = cdr_read_uint(data + pos + 8, 4);
        bitmap.raw_image_size = cdr_read_uint(data + pos + 26, 4);
        bitmap.width = cdr_read_uint(data + pos + 46, 4);

        bitmap.height = cdr_read_uint(data + pos + 50, 4);

        bitmap.pixel_count = cdr_read_uint(data + pos + 66, 4);

        bitmap.pixels = data + pos + 102;

        if (CDR_MATCH2(data + pos + 102 + bitmap.pixel_count, "RI"))
        {

            bitmap.alphas = data + pos + 102 + bitmap.pixel_count + 78;
            bitmap.alpha_count = cdr_read_uint(data + pos + 102 + bitmap.pixel_count + 2, 4) - 78;
            bitmap.has_alpha = true;
        }
        else
        {
            bitmap.alpha_count = 0;
            bitmap.has_alpha = false;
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
    }

    return 0;
}

int cdr_parser_bitmaps(CDR_Context *context)
{

    if (context->version == CDR_VER_1500)
    {

        cdr_parser_cmpr_bitmaps(context);
    }
    else
    {
        cdr_parser_content_bitmaps(context);
    }

    return 0;
}