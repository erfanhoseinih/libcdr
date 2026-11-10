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

 

int cdr_parse_chunk_txsm(CDR_Context *context, CDR_Context_Txsm *txsm, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;
    int version = context->version;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        /* root chunk: points into a content file */
        txsm->file_id = cdr_read_uint(ptr + 0, 4);
        txsm->size = cdr_read_uint(ptr + 4, 4);
        txsm->offset = cdr_read_uint(ptr + 8, 4);

        txsm->root_size = node->size;
        txsm->root_offset = node->offset;

        ptr = context->resources.content_files[txsm->file_id].raw.data + txsm->offset;
    }
    else
    {
        txsm->size = node->size;
        txsm->offset = node->offset;
    }

    txsm->style_count = 0;

    if (context->state->current_shape_type != CDR_LODA_TEXT || version <= CDR_VER_600)
        return 0;

    size_t pos = 0;      /* offset of text_size */
    size_t stride = 8;   /* bytes per character slot */

    if (version == CDR_VER_1500)
        pos = 137;
    else if (version == CDR_VER_1400 || version == CDR_VER_1300)
        pos = 124;
    else if (version == CDR_VER_1200)
        pos = 117;
    else if (version == CDR_VER_1100 || version == CDR_VER_1000)
        pos = 117, stride = 4;
    else if (version == CDR_VER_900 || version == CDR_VER_800)
        pos = 113, stride = 4;
    else if (version == CDR_VER_700)
        pos = 112, stride = 4;
    else
    {
        /* CDR 16 (JSON, UTF-16) and 17+ (JSON, UTF-8): multi-style */
        static const uint8_t obj_utf16[3] = {0x7B, 0x00, 0x0A};

        bool utf16 = (version == CDR_VER_1600);
        const uint8_t *pattern = utf16 ? obj_utf16 : (const uint8_t *)CDR_TXSM_OBJ;
        size_t pattern_len = utf16 ? 3 : 2;
        uint32_t unit = utf16 ? 2 : 1;

        uint32_t json_size = cdr_read_uint(ptr + 119, 4) * unit;
        pos = 119 + 4;

        txsm->styles = NULL;

        for (;;)
        {
            char *json = NULL;

            if (utf16)
            {
                json = cdr_utf16le_to_utf8(ptr + pos, json_size);
            }
            else if ((json = malloc((size_t)json_size + 1)))
            {
                memcpy(json, ptr + pos, json_size);
                json[json_size] = '\0';
            }

            if (json)
            {
                CDR_JSON **styles = realloc(txsm->styles, (txsm->style_count + 1) * sizeof(*styles));
                if (styles)
                {
                    txsm->styles = styles;
                    txsm->styles[txsm->style_count++] = cdr_json_parse(json);
                }
                free(json);
            }

            pos += json_size;

            /* next JSON: its 4-byte size field comes right before it */
            size_t next = pos + 4;
            while (next + pattern_len <= txsm->size && !CDR_MATCH(ptr + next, pattern, pattern_len))
                next++;

            if (next + pattern_len > txsm->size)
                break;

            json_size = cdr_read_uint(ptr + next - 4, 4) * unit;
            pos = next;
        }
    }

    /* text: size at ptr+pos, bytes at pos + (size + 1) * stride */
    uint32_t text_size = cdr_read_uint(ptr + pos, 4);
    size_t text_offset = pos + ((size_t)text_size + 1) * stride;

    txsm->text = calloc((size_t)text_size + 1, 1);
    if (!txsm->text)
        return -1;

    memcpy(txsm->text, ptr + text_offset, text_size);

    return 0;
}

int cdr_parse_chunk_txtj(CDR_Context *context, CDR_Context_Txtj *txtj, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        txtj->file_id = cdr_read_uint(ptr + 0, 4);
        txtj->size = cdr_read_uint(ptr + 4, 4);
        txtj->offset = cdr_read_uint(ptr + 8, 4);

        txtj->root_size = node->size;
        txtj->root_offset = node->offset;

        ptr = context->resources.content_files[txtj->file_id].raw.data + txtj->offset;
    }
    else
    {

        txtj->size = node->size;
        txtj->offset = node->offset;
    }

    // for (int i = 0; i < txtj->size; i += 2)
    // {
    //     int value = cdr_read_uint(ptr + i, 2);
    //     printf("  %d \n", value);
    // }

    return 0;
}