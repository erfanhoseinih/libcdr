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

#define ISJSON(p) (*p == '{' || *p == '[')


int cdr_parse_chunk_txsm(CDR_Context *context, CDR_Context_Txsm *txsm, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        /* parsing root chunk */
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

    int pos = 0;

    if (context->state->current_shape_type != CDR_LODA_TEXT)
        return 0;

    if (context->version <= CDR_VER_600)
        return 0;

    /* ================= CDR 16 (JSON, UTF-16) ================= */
    if (context->version == CDR_VER_1600)
    {
        int json_offset = 119;
        uint32_t json_size = cdr_read_uint(ptr + json_offset, 4);
        json_size *= 2;

        int json_pos = 0;

        pos += json_offset + 4;

        const uint8_t CDR_TXSM_OBJ_2[3] = {0x7B, 0x00, 0x0A};

        txsm->styles = calloc((txsm->style_count + 1), sizeof(CDR_JSON *));

        /* اولین بلوک JSON (قبل از حلقه) */
        char *json_utf8 = cdr_utf16le_to_utf8(ptr + pos, json_size);
        if (json_utf8)
        {
            txsm->styles[txsm->style_count] = cdr_json_parse(json_utf8);
            txsm->style_count++;
            free(json_utf8);
        }

        pos += json_size;

        while (pos + json_pos < txsm->size)
        {
            if (CDR_MATCH(ptr + pos + json_pos, CDR_TXSM_OBJ_2, 3))
            {
                pos += json_pos;

                json_size = cdr_read_uint(ptr + pos - 4, 4);
                json_size *= 2;

                json_utf8 = cdr_utf16le_to_utf8(ptr + pos, json_size);
                if (json_utf8)
                {
                    txsm->styles = realloc(txsm->styles, (txsm->style_count + 1) * sizeof(CDR_JSON *));
                    txsm->styles[txsm->style_count] = cdr_json_parse(json_utf8);
                    txsm->style_count++;
                    free(json_utf8);
                }

                pos += json_size;
                json_pos = 0;
            }

            json_pos++;
        }

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 8 + 8);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= CDR 15 ================= */
    if (context->version == CDR_VER_1500)
    {
        pos = 137;

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        // printf("text_size %d\n", text_size);

        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 8 + 8);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= CDR 14 / 13 ================= */
    if (context->version == CDR_VER_1400 || context->version == CDR_VER_1300)
    {
        pos = 124;

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        // printf("text_size %d\n", text_size);

        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 8 + 8);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= CDR 12 ================= */
    if (context->version == CDR_VER_1200)
    {
        pos = 117;

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        // printf("text_size %d\n", text_size);

        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 8 + 8);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= CDR 11 / 10 ================= */
    if (context->version == CDR_VER_1100 || context->version == CDR_VER_1000)
    {
        pos = 117;

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        // printf("text_size %d\n", text_size);

        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 4 + 4);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= CDR 9 / 8 ================= */
    if (context->version == CDR_VER_900 || context->version == CDR_VER_800)
    {
        pos = 113;

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        // printf("text_size %d\n", text_size);

        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 4 + 4);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= CDR 7 ================= */
    if (context->version == CDR_VER_700)
    {
        pos = 112;

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        // printf("text_size %d\n", text_size);

        txsm->text = calloc((size_t)text_size + 1, sizeof(char));

        uint32_t text_offset = pos + (text_size * 4 + 4);
        memcpy(txsm->text, ptr + text_offset, text_size);
        txsm->text[text_size] = '\0';

        return 0;
    }

    /* ================= Older versions (JSON, UTF-8, multi-style) ================= */
    {
        int json_offset = 119;
        uint32_t json_size = cdr_read_uint(ptr + json_offset, 4);

        int json_pos = 0;

        char *json_utf8 = malloc(json_size + 1);
        txsm->styles = calloc((txsm->style_count + 1), sizeof(CDR_JSON *));
        pos += json_offset + 4;

        memcpy(json_utf8, ptr + pos, json_size);
        json_utf8[json_size] = '\0';
        txsm->styles[txsm->style_count] = cdr_json_parse(json_utf8);
        txsm->style_count++;

        free(json_utf8);
        pos += json_size;

        while (pos + json_pos < txsm->size)
        {
            if (CDR_MATCH(ptr + pos + json_pos, CDR_TXSM_OBJ, 2))
            {
                pos += json_pos;

                json_size = cdr_read_uint(ptr + pos - 4, 4);
                // printf("json_size %d\n", json_size);

                json_utf8 = malloc(json_size + 1);
                memcpy(json_utf8, ptr + pos, json_size);
                json_utf8[json_size] = '\0';

                txsm->styles = realloc(txsm->styles, (txsm->style_count + 1) * sizeof(CDR_JSON *));
                txsm->styles[txsm->style_count] = cdr_json_parse(json_utf8);
                txsm->style_count++;

                pos += json_size;
                json_pos = 0;
                free(json_utf8);
            }

            json_pos++;
        }

        uint32_t text_size = cdr_read_uint(ptr + pos, 4);
        txsm->text = ptr + pos + (text_size * 8 + 8);
    }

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