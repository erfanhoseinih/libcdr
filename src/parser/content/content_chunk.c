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
#include "./content.h"

#include "math/measure.h"

#define ISJSON(p) (*p == '{' || *p == '[')

int cdr_parse_chunk_bbox(CDR_Context *context, CDR_Context_Bbox *bbox, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        bbox->file_id = cdr_read_uint(ptr + 0, 4);
        bbox->size = cdr_read_uint(ptr + 4, 4);
        bbox->offset = cdr_read_uint(ptr + 8, 4);

        bbox->root_size = node->size;
        bbox->root_offset = node->offset;

        ptr = context->content_files[bbox->file_id].raw.data + bbox->offset;
    }
    else
    {

        bbox->size = node->size;
        bbox->offset = node->offset;
    }

    int32_t raw_x1 = (int32_t)cdr_read_uint(ptr + 0, 4);
    int32_t raw_y1 = (int32_t)cdr_read_uint(ptr + 4, 4);
    int32_t raw_x2 = (int32_t)cdr_read_uint(ptr + 8, 4);
    int32_t raw_y2 = (int32_t)cdr_read_uint(ptr + 12, 4);

    // convert to double with scale
    double x1 = raw_x1;
    double y1 = raw_y1;
    double x2 = raw_x2;
    double y2 = raw_y2;

    // normalized bbox (correct)
    bbox->xmin = (x1 < x2) ? x1 : x2;
    bbox->xmax = (x1 > x2) ? x1 : x2;
    bbox->ymin = (y1 < y2) ? y1 : y2;
    bbox->ymax = (y1 > y2) ? y1 : y2;

    double width = bbox->xmax - bbox->xmin;
    double height = bbox->ymax - bbox->ymin;
}

int cdr_parse_chunk_obbx(CDR_Context *context, CDR_Context_OBBX *obbx, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        obbx->file_id = cdr_read_uint(ptr + 0, 4);
        obbx->size = cdr_read_uint(ptr + 4, 4);
        obbx->offset = cdr_read_uint(ptr + 8, 4);

        obbx->root_size = node->size;
        obbx->root_offset = node->offset;

        ptr = context->content_files[obbx->file_id].raw.data + obbx->offset;
    }
    else
    {

        obbx->size = node->size;
        obbx->offset = node->offset;
    }

    int32_t raw_x = cdr_read_uint(ptr + 0, 4);
    int32_t raw_y = cdr_read_uint(ptr + 4, 4);
    int32_t raw_w = cdr_read_uint(ptr + 8, 4);
    int32_t raw_h = cdr_read_uint(ptr + 12, 4);
    int32_t raw_angle = cdr_read_uint(ptr + 16, 4);

    double x = raw_x;
    double y = raw_y;
    double w = raw_w;
    double h = raw_h;
    double angle = raw_angle;

    obbx->xmin = x;
    obbx->ymin = y;
    obbx->xmax = w;
    obbx->ymax = h;

    obbx->param1 = cdr_read_uint(ptr + 20, 4);
    obbx->param2 = cdr_read_uint(ptr + 24, 4);
    obbx->param3 = cdr_read_uint(ptr + 28, 4);
    obbx->param4 = cdr_read_uint(ptr + 32, 4);

    return 0;
}

int cdr_parse_chunk_spid(CDR_Context *context, CDR_Context_Spid *spid, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        spid->file_id = cdr_read_uint(ptr + 0, 4);
        spid->size = cdr_read_uint(ptr + 4, 4);
        spid->offset = cdr_read_uint(ptr + 8, 4);

        spid->root_size = node->size;
        spid->root_offset = node->offset;

        ptr = context->content_files[spid->file_id].raw.data + spid->offset;
    }
    else
    {

        spid->size = node->size;
        spid->offset = node->offset;
    }

    memcpy(spid->guid, ptr, 16);

    return 0;
}

int cdr_parse_chunk_ftil(CDR_Context *context, CDR_Context_Ftil *ftil, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        ftil->file_id = cdr_read_uint(ptr + 0, 4);
        ftil->size = cdr_read_uint(ptr + 4, 4);
        ftil->offset = cdr_read_uint(ptr + 8, 4);

        ftil->root_size = node->size;
        ftil->root_offset = node->offset;

        ptr = context->content_files[ftil->file_id].raw.data + ftil->offset;
    }
    else
    {

        ftil->size = node->size;
        ftil->offset = node->offset;
    }

    memcpy(&ftil->data, ptr, sizeof(CDR_Context_Ftil_Data));

    // printf("ftil values  4 bytes");
    // for (int i = 0; i < ftil->root_size; i += 4)
    // {
    //     if ((i) % 16 == 0)
    //     {
    //         printf("\n");
    //     }
    //     printf("%d   ", cdr_read_uint(ptr + i, 4));
    // }
    // printf("\n\n");
    // printf("ftil values  8 bytes");
    // for (int i = 0; i < ftil->root_size; i += 8)
    // {
    //     if ((i) % 16 == 0)
    //     {
    //         printf("\n");
    //     }
    //     printf("%d   ", cdr_read_uint(ptr + i, 8));
    // }
    // printf("\n\n");
    return 0;
}

int cdr_parse_chunk_trfd(CDR_Context *context, CDR_Context_Trfd *trfd, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        trfd->file_id = cdr_read_uint(ptr + 0, 4);
        trfd->size = cdr_read_uint(ptr + 4, 4);
        trfd->offset = cdr_read_uint(ptr + 8, 4);

        trfd->root_size = node->size;
        trfd->root_offset = node->offset;

        ptr = context->content_files[trfd->file_id].raw.data + trfd->offset;
    }
    else
    {

        trfd->size = node->size;
        trfd->offset = node->offset;
    }

    if (context->version > CDR_VER_1200)
    {
        memcpy(&trfd->data, ptr, sizeof(CDR_Context_Trfd_Data));
    }
    else
    {

        int pos = 0;
        pos += 32;

        trfd->data.matrix_a = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.matrix_b = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.translate_x = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.matrix_c = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.matrix_d = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.translate_y = cdr_read_double(ptr + pos);
        pos += 8;
    }

    return 0;
}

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

        ptr = context->content_files[txsm->file_id].raw.data + txsm->offset;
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

        ptr = context->content_files[txtj->file_id].raw.data + txtj->offset;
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

int cdr_parse_json_style(CDR_Context *context, CDR_Context_Loda *loda, const uint32_t tsize, const uint8_t *tdata)
{
    if (context->version == CDR_VER_1600 ||
        context->version == CDR_VER_1500 ||
        context->version == CDR_VER_1400)
    {

        int json_size = tsize;

        uint8_t *json_utf16 = malloc(json_size + sizeof(uint8_t));
        if (!json_utf16)
            return 1;

        memcpy(json_utf16, tdata + 8, json_size);

        json_utf16[json_size / sizeof(uint8_t)] = 0;

        tdata = cdr_utf16le_to_utf8(json_utf16, json_size);

        // cdr_parse_json_style(loda, tsize, tdata);
    }
    else
    {
        // cdr_parse_json_style(loda, tsize, tdata + 8);

        tdata += 8;
    }

    switch (loda->shape_type)
    {
    case CDR_LODA_ELLIPSE:

        loda->data.ellipse.styles = cdr_json_parse(tdata);
        break;

    case CDR_LODA_POLYGON:

        loda->data.polygon.styles = cdr_json_parse(tdata);
        break;
    case CDR_LODA_RECT:

        loda->data.rect.styles = cdr_json_parse(tdata);

        break;

    case CDR_LODA_CURVE:

        loda->data.curve.styles = cdr_json_parse(tdata);
        break;

    case CDR_LODA_TEXT:

        loda->data.text.styles = cdr_json_parse(tdata);
        break;

    case CDR_LODA_TABLE:

        loda->data.table.styles = cdr_json_parse(tdata);
        break;

    case CDR_LODA_BITMAP:

        loda->data.bitmap.styles = cdr_json_parse(tdata);
        break;

    case CDR_LODA_COMMON_SHAPE:

        loda->data.common_shape.styles = cdr_json_parse(tdata);
        break;
    default:
        break;
    }
}

int cdr_parse_chunk_flgs(CDR_Context *context, CDR_Context_Flgs *flgs, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    uint8_t locked = ptr[8];
    uint8_t visible = ptr[9];
    // for (int i = 0; i < 16; i++)
    // {
    //     printf("%d   ", ptr[i]);
    // }
    // printf(" \n");
    // printf("%d   ", visible);
    // printf(" \n");
    flgs->visible = visible ? 0 : 1;
    flgs->locked = locked == 16 ? 1 : 0;
}

int cdr_parse_chunk_mcfg(CDR_Context *context, CDR_Context_Mcfg *mcfg, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        mcfg->file_id = cdr_read_uint(ptr + 0, 4);
        mcfg->size = cdr_read_uint(ptr + 4, 4);
        mcfg->offset = cdr_read_uint(ptr + 8, 4);

        mcfg->root_size = node->size;
        mcfg->root_offset = node->offset;

        ptr = context->content_files[mcfg->file_id].raw.data + mcfg->offset;

        mcfg->width = cdr_read_uint(ptr + 12, 4);
        mcfg->height = cdr_read_uint(ptr + 16, 4);
    }
    else
    {

        mcfg->size = node->size;
        mcfg->offset = node->offset;
    }

    if (context->version >= CDR_VER_1300)
    {
        mcfg->width = cdr_read_uint(ptr + 12, 4);
        mcfg->height = cdr_read_uint(ptr + 16, 4);
    }

    else if (context->version == CDR_VER_600)
    {

        mcfg->width = cdr_read_uint(ptr + 28, 4);
        mcfg->height = cdr_read_uint(ptr + 32, 4);
    }
    else if (context->version == CDR_VER_700 || context->version == CDR_VER_800)
    {
        mcfg->width = cdr_read_uint(ptr + 0, 4);
        mcfg->height = cdr_read_uint(ptr + 4, 4);
    }

    else if (context->version == CDR_VER_900 || context->version == CDR_VER_1000 || context->version == CDR_VER_1100 || context->version == CDR_VER_1200)
    {
        mcfg->width = cdr_read_uint(ptr + 4, 4);
        mcfg->height = cdr_read_uint(ptr + 8, 4);
    }

    else // CDR_VER_500 , CDR_VER_400 , CDR_VER_300 , CDR_VER_200 , CDR_VER_100
    {
        mcfg->width = cdr_read_uint(ptr, 2);
        mcfg->width = cdr_in_to_cm(mcfg->width * 100);
        mcfg->height = cdr_read_uint(ptr + 2, 2);
        mcfg->height = cdr_in_to_cm(mcfg->height * 100);
    }
}

// #include <dirent.h>
// #include <string.h>
// #include <stdio.h>

// int cdr_parse_chunk_fild(CDR_Context *context, CDR_Context_Fild *fild, CDR_Riff_Node *node)
// {
//     printf("cdr_parse_chunk_fild\n");

//     uint8_t *ptr = node->data;

//     if (context->generation == CDR_FORMAT_GEN_4)
//     {
//         // parsing root chunck
//         fild->file_id = cdr_read_uint(ptr + 0, 4);
//         fild->size = cdr_read_uint(ptr + 4, 4);
//         fild->offset = cdr_read_uint(ptr + 8, 4);

//         fild->root_size = node->size;
//         fild->root_offset = node->offset;

//         ptr = context->content_files[fild->file_id].raw.data + fild->offset;
//     }
//     else
//     {

//         fild->size = node->size;
//         fild->offset = node->offset;
//     }

//     // printf("fild->size %d fild->offset %d\n", fild->size, fild->offset);
//     int pos = 0;
//     fild->id = cdr_read_uint(ptr + pos, 4);
//     pos += 4;
//     // printf("fild->id %d\n", fild->id);

//     fild->param2 = cdr_read_uint(ptr + pos, 4);
//     pos += 4;
//     // printf("fild->param2 %d\n", fild->param2);
//     fild->param3 = cdr_read_uint(ptr + pos, 4);
//     pos += 4;
//     // printf("fild->param3 %d\n", fild->param3);

//     fild->mode = cdr_read_uint(ptr + pos, 2);
//     printf("fild->mode  %d\n", fild->mode); // no fill = 0 , uniform fill = 1 ,
//     //  gradiant fill = 2 , pattern fill = 10 , bitmap fill = 9 ,
//     // 2color - fill = 8 , texture fill = 11 , archimedes = 6

//     if (fild->mode == 1)
//     {
//         pos = 27;
//         fild->uniform_fill_mode = cdr_read_uint(ptr + pos, 2);
//         printf("fild->uniform_fill_mode %d\n", fild->uniform_fill_mode);

//         pos = 29;
//         fild->palette_id = cdr_read_uint(ptr + pos, 2);
//         printf("fild->palette_id %d\n", fild->palette_id);

//         //  normal color = 17
//         // pantone ... CV = 1 , pantone  color  = 25 , 165, 5
//     }

//     pos = 35;
//     if (context->version == CDR_VER_1200 ||
//         context->version == CDR_VER_1100 ||
//         context->version == CDR_VER_1000 ||
//         context->version == CDR_VER_900 ||
//         context->version == CDR_VER_800 ||
//         context->version == CDR_VER_700 ||
//         context->version == CDR_VER_600 ||
//         context->version == CDR_VER_500)
//         pos = 16;

//     // we have 2 mode in fill option  color , pantone

//     if (fild->mode == 1 && (fild->uniform_fill_mode == 17)) // normal color  ||    fild->uniform_fill_mode  == 3
//     {
//         fild->c = cdr_read_uint(ptr + pos, 1);
//         pos += 1;
//         printf("fild->c %f\n", ((float)fild->c / 255.0) * 100);
//         fild->m = cdr_read_uint(ptr + pos, 1);
//         pos += 1;
//         printf("fild->m %f\n", ((float)fild->m / 255.0) * 100);
//         fild->y = cdr_read_uint(ptr + pos, 1);
//         pos += 1;
//         printf("fild->y %f\n", ((float)fild->y / 255.0) * 100);
//         fild->k = cdr_read_uint(ptr + pos, 1);
//         pos += 1;
//         printf("fild->k %f\n", ((float)fild->k / 255.0) * 100);
//     }
//     else if (fild->mode == 1 && fild->uniform_fill_mode != 17) // pantone color
//     {

//         fild->palette_color_id = cdr_read_uint(ptr + pos, 1);
//         pos += 1;

//         fild->palette_color_id2 = cdr_read_uint(ptr + pos, 1);
//         pos += 1;

//         fild->palette_color_tint = cdr_read_uint(ptr + pos, 1);
//         pos += 1;

//         printf("fild->palette_color_id %u\n",
//                (unsigned)fild->palette_color_id);
//         printf("fild->palette_color_id2 %u\n",
//                (unsigned)fild->palette_color_id2);
//         printf("fild->palette_color_tint %u\n",
//                (unsigned)fild->palette_color_tint);

//         /* Read palette GUID */
//         pos = 44;

//         if (!ptr || node->size < pos + 16)
//         {
//             fprintf(stderr, "[FILD] Invalid palette GUID offset\n");
//             return -1;
//         }

//         fild->palette_guid = malloc(16);

//         if (!fild->palette_guid)
//         {
//             fprintf(stderr, "[FILD] Failed to allocate palette GUID\n");
//             return -1;
//         }

//         memcpy(fild->palette_guid, ptr + pos, 16);
//         fild->palette_has_guid = 1;

//         /* Convert binary GUID to string */
//         char guid_string[37];
//         cdr_guid_to_string(fild->palette_guid, guid_string);

//         printf("palette_guid: %s\n", guid_string);

//         /* Find palette by GUID string */
//         const CDR_Palette *palette =
//             cdr_palette_get_by_guid(guid_string);

//         if (!palette)
//         {
//             fprintf(stderr, "[FILD] Palette not found by GUID\n");

//             for (int i = 0; i < 16; i++)
//                 printf("%02X", fild->palette_guid[i]);

//             printf("\n");
//             return 0;
//         }

//         printf("palette_name: %s\n",
//                palette->name ? palette->name : "(unnamed)");

//         /* Find color in palette */
//         const CDR_Palette_Color *palette_color =
//             cdr_palette_find(palette, fild->palette_color_id);

//         if (!palette_color)
//         {
//             fprintf(stderr,
//                     "[FILD] Color ID %u not found in palette '%s'\n",
//                     (unsigned)fild->palette_color_id,
//                     palette->name ? palette->name : "(unnamed)");
//             return 0;
//         }

//         printf("palette_name_color: %s\n",
//                palette_color->name ? palette_color->name : "(unnamed)");

//         printf("fild->c %u\n", (unsigned)palette_color->c);
//         printf("fild->m %u\n", (unsigned)palette_color->m);
//         printf("fild->y %u\n", (unsigned)palette_color->y);
//         printf("fild->k %u\n", (unsigned)palette_color->k);
//         float c, m, y, k;

//         const char *icc_dir = "tests/icc";
//         DIR *dir = opendir(icc_dir);

//         if (!dir)
//         {
//             perror("opendir tests/icc");
//         }
//         else
//         {
//             struct dirent *entry;

//             printf("\n========== ICC PROFILE TEST ==========\n");
//             printf("Input CMYK: C=%u M=%u Y=%u K=%u\n",
//                    palette_color->c,
//                    palette_color->m,
//                    palette_color->y,
//                    palette_color->k);

//             while ((entry = readdir(dir)) != NULL)
//             {
//                 size_t len = strlen(entry->d_name);

//                 if (len < 4 ||
//                     strcmp(entry->d_name + len - 4, ".icc") != 0)
//                 {
//                     continue;
//                 }

//                 char path[1024];

//                 snprintf(path, sizeof(path), "%s/%s",
//                          icc_dir, entry->d_name);

//                 CDR_ColorEngine *icc = cdr_icc_init_from_file(path);

//                 if (!icc)
//                 {
//                     printf("[SKIP] %s (not a usable CMYK profile)\n",
//                            entry->d_name);
//                     continue;
//                 }

//                 cdr_icc_cmyk_to_cmyk(
//                     icc,
//                     (float)palette_color->c,
//                     (float)palette_color->m,
//                     (float)palette_color->y,
//                     (float)palette_color->k,
//                     &c, &m, &y, &k);

//                 printf("[RESULT] %-45s C=%8.3f M=%8.3f Y=%8.3f K=%8.3f\n",
//                        entry->d_name, c, m, y, k);

//                 cdr_icc_destroy(icc);
//             }

//             closedir(dir);
//             printf("========== ICC TEST FINISHED ==========\n\n");
//         }
//     }
//     return 0;
// }

typedef enum
{
    CDR_FILL_DOC_PALETTE = 3,
    CDR_FILL_CMY = 4,
    CDR_FILL_RGB = 5,
    CDR_FILL_HSB = 6,
    CDR_FILL_HLS = 7,
    CDR_FILL_GRAY = 9,
    CDR_FILL_YIQ = 11,
    CDR_FILL_PALETTE_LAB = 12,
    CDR_FILL_CMYK = 17,
    CDR_FILL_LAB = 18,
    CDR_FILL_PALETTE = 25,
    CDR_FILL_REG = 356,
} CDR_Uniform_Fill;

static const char *cdr_uniform_fill_name(uint16_t mode)
{
    switch (mode)
    {

    case CDR_FILL_DOC_PALETTE:
        return "DOC_PALETTE";

    case CDR_FILL_PALETTE_LAB:
        return "CDR_FILL_PALETTE_LAB";

    case CDR_FILL_RGB:
        return "RGB";

    case CDR_FILL_CMY:
        return "CMY";

    case CDR_FILL_HSB:
        return "HSB";

    case CDR_FILL_HLS:
        return "HLS";

    case CDR_FILL_GRAY:
        return "GRAY";

    case CDR_FILL_YIQ:
        return "YIQ";

    case CDR_FILL_CMYK:
        return "CMYK";

    case CDR_FILL_LAB:
        return "LAB";

    case CDR_FILL_PALETTE:
        return "PALETTE";

    case CDR_FILL_REG:
        return "REGISTRATION";

    default:
        return "UNKNOWN";
    }
}

int cdr_parse_chunk_fild(CDR_Context *context, CDR_Context_Fild *fild, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;
    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        fild->file_id = cdr_read_uint(ptr + 0, 4);
        fild->size = cdr_read_uint(ptr + 4, 4);
        fild->offset = cdr_read_uint(ptr + 8, 4);
        fild->root_size = node->size;
        fild->root_offset = node->offset;
        ptr = context->content_files[fild->file_id].raw.data + fild->offset;
    }
    else
    {
        fild->size = node->size;
        fild->offset = node->offset;
    }

    int pos = 0;
    fild->id = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
    {
        fild->param2 = cdr_read_uint(ptr + pos, 4);
        pos += 4;
        fild->param3 = cdr_read_uint(ptr + pos, 4);
        pos += 4;
        fild->mode = cdr_read_uint(ptr + pos, 2);
        if (fild->mode == 1)
        {
            pos = 27;
            fild->uniform_fill_mode = cdr_read_uint(ptr + pos, 2);
            pos = 29;
            fild->palette_id = cdr_read_uint(ptr + pos, 2);
        }
    }
    else if (context->version == CDR_VER_1200 || context->version == CDR_VER_1100)
    {

        fild->mode = cdr_read_uint(ptr + pos, 2);
        if (fild->mode == 1)
        {
            pos = 8;
            fild->uniform_fill_mode = cdr_read_uint(ptr + pos, 2);
            pos = 10;
            fild->palette_id = cdr_read_uint(ptr + pos, 2);
        }
    }

    printf("fild->mode  %d\n", fild->mode);
    // no fill = 0 , uniform fill = 1 ,
    // gradiant fill = 2 , pattern fill = 10 , bitmap fill = 9 ,
    // 2color - fill = 8 , texture fill = 11 , archimedes = 6
    printf(
        "fild->uniform_fill_mode: %s (%u)\n",
        cdr_uniform_fill_name(fild->uniform_fill_mode),
        (unsigned)fild->uniform_fill_mode);
    printf("fild->palette_id %d\n", fild->palette_id);
    //  normal color = 17
    // pantone ... CV = 1 , pantone  color  = 25 , 165, 5

    if (context->version <= CDR_VER_1200 && context->version >= CDR_VER_500)
        pos = 16;
    else
        pos = 35;

    if (fild->mode == 1 && fild->uniform_fill_mode == CDR_FILL_CMYK)
    {
        fild->c = cdr_read_uint(ptr + pos, 1);
        pos += 1;
        fild->m = cdr_read_uint(ptr + pos, 1);
        pos += 1;
        fild->y = cdr_read_uint(ptr + pos, 1);
        pos += 1;
        fild->k = cdr_read_uint(ptr + pos, 1);
        pos += 1;

        printf("fild->c %f\n", ((float)fild->c / 255.0) * 100);
        printf("fild->m %f\n", ((float)fild->m / 255.0) * 100);
        printf("fild->y %f\n", ((float)fild->y / 255.0) * 100);
        printf("fild->k %f\n", ((float)fild->k / 255.0) * 100);
    }
    else if (fild->mode == 1 && fild->uniform_fill_mode == CDR_FILL_PALETTE) // pantone color
    {

        fild->palette_color_id = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        fild->palette_color_tint = cdr_read_uint(ptr + pos, 1);
        pos += 1;

        printf("fild->palette_color_id %u\n",
               (unsigned)fild->palette_color_id);

        printf("fild->palette_color_tint %u\n",
               (unsigned)fild->palette_color_tint);

        /* Read palette GUID */
        pos = 44;
        const CDR_Palette *palette = NULL;

        if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
        {
            fild->palette_guid = malloc(16);
            memcpy(fild->palette_guid, ptr + pos, 16);
            fild->palette_has_guid = 1;

            char guid_string[37];
            cdr_guid_to_string(fild->palette_guid, guid_string);

            palette = cdr_palette_get_by_guid(guid_string);
        }
        else if (context->version == CDR_VER_1200 || context->version == CDR_VER_1100)
        {
            palette = cdr_palette_get(fild->palette_id);
        }

        if (!palette)
        {
            fprintf(stderr, "[FILD] Palette not found by GUID\n");

            for (int i = 0; i < 16; i++)
                printf("%02X", fild->palette_guid[i]);

            printf("\n");
            return 0;
        }

        printf("palette_name: %s\n",
               palette->name ? palette->name : "(unnamed)");

        /* Find color in palette */
        const CDR_Palette_Color *palette_color =
            cdr_palette_find(palette, fild->palette_color_id);

        if (!palette_color)
        {
            fprintf(stderr,
                    "[FILD] Color ID %u not found in palette '%s'\n",
                    (unsigned)fild->palette_color_id,
                    palette->name ? palette->name : "(unnamed)");
            return 0;
        }

        printf("palette_name_color: %s\n",
               palette_color->name ? palette_color->name : "(unnamed)");

        printf("fild->c %u\n", (unsigned)palette_color->c);
        printf("fild->m %u\n", (unsigned)palette_color->m);
        printf("fild->y %u\n", (unsigned)palette_color->y);
        printf("fild->k %u\n", (unsigned)palette_color->k);

        float c, m, y, k;

        CDR_ColorEngine *swop_icc =
            cdr_icc_init_from_file("tests/icc/USWebCoatedSWOP.icc");

        if (swop_icc)
        {
            cdr_icc_cmyk_to_cmyk(
                swop_icc,
                (float)palette_color->c,
                (float)palette_color->m,
                (float)palette_color->y,
                (float)palette_color->k,
                &c, &m, &y, &k);

            printf("SWOP CMYK: C=%f M=%f Y=%f K=%f\n",
                   c, m, y, k);
            fild->c = c;
            fild->y = y;
            fild->k = k;
            fild->m = m;

            cdr_icc_destroy(swop_icc);
        }
    }
    return 0;
}

int cdr_parse_chunk_fill(CDR_Context *context, CDR_Context_Fill *fill, CDR_Riff_Node *node)
{
    // printf("cdr_parse_chunk_fild\n");

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        fill->file_id = cdr_read_uint(ptr + 0, 4);
        fill->size = cdr_read_uint(ptr + 4, 4);
        fill->offset = cdr_read_uint(ptr + 8, 4);

        fill->root_size = node->size;
        fill->root_offset = node->offset;

        ptr = context->content_files[fill->file_id].raw.data + fill->offset;
    }
    else
    {

        fill->size = node->size;
        fill->offset = node->offset;
    }

    // printf("fill->size %d fill->offset %d\n", fill->size, fill->offset);
    int pos = 0;
    fill->id = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    //   printf("fill->id %d\n", fill->id);

    fill->param2 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("fill->param2 %d\n", fill->param2);
    fill->param3 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("fill->param3 %d\n", fill->param3);

    pos = 35;
    if (context->version == CDR_VER_1200 ||
        context->version == CDR_VER_1100 ||
        context->version == CDR_VER_1000 ||
        context->version == CDR_VER_900 ||
        context->version == CDR_VER_800 ||
        context->version == CDR_VER_700 ||
        context->version == CDR_VER_600 ||
        context->version == CDR_VER_500)
        pos = 16;

    fill->c = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->c %d\n", fill->c);
    fill->m = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->m %d\n", fill->m);
    fill->y = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->y %d\n", fill->y);
    fill->k = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->k %f\n", ((float)fill->k / 255.0) * 100);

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

        ptr = context->content_files[outl->file_id].raw.data + outl->offset;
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

    outl->param2 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    //  printf("outl->param2 %d\n", outl->param2);
    outl->param3 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("outl->param3 %d\n", outl->param3);

    pos = 37;
    if (context->version == CDR_VER_1200 ||
        context->version == CDR_VER_1100 ||
        context->version == CDR_VER_1000 ||
        context->version == CDR_VER_900 ||
        context->version == CDR_VER_800 ||
        context->version == CDR_VER_700 ||
        context->version == CDR_VER_600 ||
        context->version == CDR_VER_500)
        pos = 84;

    outl->c = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    //  printf("outl->c %d\n", outl->c);
    outl->m = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    //  printf("outl->m %d\n", outl->m);
    outl->y = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    //  printf("outl->y %d\n", outl->y);
    outl->k = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("outl->k %d\n", outl->k);

    pos = 81;
    if (context->version == CDR_VER_1200 ||
        context->version == CDR_VER_1100 ||
        context->version == CDR_VER_1000 ||
        context->version == CDR_VER_900 ||
        context->version == CDR_VER_800 ||
        context->version == CDR_VER_700 ||
        context->version == CDR_VER_600 ||
        context->version == CDR_VER_500)
        pos = 12;

    outl->width = cdr_read_int(ptr + pos, 4);
    // printf(" outl->width  %d\n", outl->width);
}

int cdr_parse_chunk_loda(CDR_Context *context, CDR_Context_Loda *loda, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;
    int version = context->version;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        loda->file_id = cdr_read_uint(ptr + 0, 4);
        loda->size = cdr_read_uint(ptr + 4, 4);
        loda->offset = cdr_read_uint(ptr + 8, 4);

        loda->root_size = node->size;
        loda->root_offset = node->offset;

        ptr = context->content_files[loda->file_id].raw.data + loda->offset;
    }
    else
    {

        loda->size = node->size;
        loda->offset = node->offset;
    }

    int pos = 0;

    if (version >= CDR_VER_600)
    {

        int size = cdr_read_uint(ptr + pos, 4);
        pos += 4;

        loda->table_count = cdr_read_uint(ptr + pos, 4);

        pos += 4;

        loda->table_offset = cdr_read_uint(ptr + pos, 4);
        pos += 4;

        loda->table_size = cdr_read_uint(ptr + pos, 4);
        pos += 4;

        loda->shape_type = cdr_read_uint(ptr + pos, 4);
        pos += 4;

        loda->tables = calloc(loda->table_count + 1, sizeof(CDR_Context_Table));
        size_t table_count = 0;

        for (int i = 0; i < loda->table_size - loda->table_offset; i += 4)
        {
            loda->tables[table_count].offset = cdr_read_uint(ptr + pos + i, 4);
            table_count++;
        }
        for (int i = 0; i < loda->table_count; i++)
        {
            loda->tables[i].size = loda->tables[i + 1].offset - loda->tables[i].offset;
            loda->tables[i].data = ptr + loda->tables[i].offset;
        }
        pos += loda->table_size - loda->table_offset;

        int value4 = cdr_read_uint(ptr + pos, 4);
        // printf("loda value4 %d\n", value4);
        pos += 4;

        int value5 = cdr_read_uint(ptr + pos, 4);
        // printf("loda value5 %d\n", value5);
        pos += 4;

        int value6 = cdr_read_uint(ptr + pos, 4);
        // printf("loda value6 %d\n", value6);
        pos += 4;

        int value7 = cdr_read_uint(ptr + pos, 4);
        // printf("loda value7 %d\n", value7);
        pos += 4;

        int value8 = cdr_read_uint(ptr + pos, 4);

        // printf("\n\n");
        switch (loda->shape_type)
        {
        case CDR_LODA_ELLIPSE:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.ellipse.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.ellipse.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                // printf("offset %ld\n", loda->tables[i].offset);
                // ---- Geometry (Ellipse) ----
                if (tsize == sizeof(CDR_Context_Loda_Geometry_Ellipse))
                {
                    memcpy(&loda->data.ellipse.geometry,
                           tdata,
                           sizeof(CDR_Context_Loda_Geometry_Ellipse));
                    continue;
                }

                // ---- JSON styles ----
                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;

        case CDR_LODA_POLYGON:
            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.polygon.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.polygon.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                if (tsize == sizeof(CDR_Context_Loda_Setting_Polygon))
                {
                    memcpy(&loda->data.polygon.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Polygon));
                    continue;
                }

                uint32_t node_count = cdr_read_uint(tdata, 4);

                int isNode = node_count * 8 + node_count + 4 == tsize || node_count * 8 + node_count + 4 + 8 == tsize;
                if (isNode)
                {
                    loda->data.polygon.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.polygon.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_uint(coord_ptr, 4);
                        int32_t y = cdr_read_uint(coord_ptr + 4, 4);

                        coord_ptr += 8;

                        loda->data.polygon.geometry.points[n].x = x;
                        loda->data.polygon.geometry.points[n].y = y;
                        loda->data.polygon.geometry.points[n].type = flag_ptr[n];
                    }
                    continue;
                }

                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;
        case CDR_LODA_RECT:
            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.rect.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.rect.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                if (tsize == sizeof(CDR_Context_Loda_Geometry_Rect))
                {
                    memcpy(&loda->data.rect.geometry,
                           tdata,
                           sizeof(CDR_Context_Loda_Geometry_Rect));
                    continue;
                }

                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;

        case CDR_LODA_CURVE:
        {
            for (int i = 0; i < loda->table_count; i++)
            {
                uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                uint32_t node_count = cdr_read_uint(tdata, 4);

                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.curve.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.curve.outline_id = cdr_read_uint(tdata, 4);
                    }
                }
                // printf("node_count %d\n",node_count);
                int isNode = node_count * 8 + node_count + 4 == tsize || node_count * 8 + node_count + 4 + 8 == tsize;

                if (isNode)
                {
                    loda->data.curve.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.curve.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_uint(coord_ptr, 4);
                        int32_t y = cdr_read_uint(coord_ptr + 4, 4);

                        coord_ptr += 8;

                        loda->data.curve.geometry.points[n].x = x;
                        loda->data.curve.geometry.points[n].y = y;
                        loda->data.curve.geometry.points[n].type = flag_ptr[n];
                    }
                }

                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }
        }
        break;

        case CDR_LODA_TEXT:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.text.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.text.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                if (loda->tables[i].size + loda->tables[i + 1].size + loda->tables[i + 2].size == 20)
                {

                    memcpy(&loda->data.text.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Text));
                }

                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;

        case CDR_LODA_TABLE:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.table.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.table.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;

        case CDR_LODA_BITMAP:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                // printf("tsize %d\n", tsize);
                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.bitmap.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.bitmap.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                if (tsize == 125)
                {
                    memcpy(&loda->data.bitmap.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Bitmap));

                    uint32_t node_count = cdr_read_uint(tdata + 18 * 4, 4);

                    loda->data.bitmap.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4 + 18 * 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.bitmap.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_uint(coord_ptr, 4);
                        int32_t y = cdr_read_uint(coord_ptr + 4, 4);

                        coord_ptr += 8;

                        loda->data.bitmap.geometry.points[n].x = x;
                        loda->data.bitmap.geometry.points[n].y = y;
                        loda->data.bitmap.geometry.points[n].type = flag_ptr[n];
                    }

                    continue;
                }
                else if (tsize == 121) // cdr_ver_16
                {
                    memcpy(&loda->data.bitmap.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Bitmap));

                    uint32_t node_count = cdr_read_uint(tdata + 18 * 4, 4);

                    loda->data.bitmap.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4 + 18 * 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.bitmap.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_uint(coord_ptr, 4);
                        int32_t y = cdr_read_uint(coord_ptr + 4, 4);

                        coord_ptr += 8;

                        loda->data.bitmap.geometry.points[n].x = x;
                        loda->data.bitmap.geometry.points[n].y = y;
                        loda->data.bitmap.geometry.points[n].type = flag_ptr[n];
                    }

                    continue;
                }
                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;

        case CDR_LODA_COMMON_SHAPE:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                if (version <= CDR_VER_1500 && version >= CDR_VER_600)
                {
                    if (loda->table_count - 2 == i)
                    {
                        loda->data.common_shape.fill_id = cdr_read_uint(tdata, 4);
                    }

                    if (loda->table_count - 1 == i)
                    {
                        loda->data.common_shape.outline_id = cdr_read_uint(tdata, 4);
                    }
                }

                if (tsize > 8)
                {
                    const uint8_t *p = tdata + 8;
                    if (ISJSON(p))
                    {
                        cdr_parse_json_style(context, loda, tsize, tdata);
                        continue;
                    }
                }
            }

            break;
        default:
            break;
        }
    }

    else
    {

        int size = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        int param1 = cdr_read_uint(ptr + pos, 2);

        pos += 2;

        int param2 = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        int param3 = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        loda->shape_type = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        int param4 = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        int param5 = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        int param6 = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        switch (loda->shape_type)
        {
        case CDR_LODA_ELLIPSE:
            pos += 14;

            int raw_width = cdr_read_int(ptr + pos, 2);
            pos += 2;
            int raw_height = cdr_read_int(ptr + pos, 2);

            pos = 34;
            int start_angle = cdr_read_int(ptr + pos, 2);
            pos += 2;
            int end_angle = cdr_read_int(ptr + pos, 2);
            pos += 2;

            loda->data.ellipse.geometry.width = cdr_in_to_cm(raw_width) * 100;
            loda->data.ellipse.geometry.height = cdr_in_to_cm(raw_height) * 100;
            loda->data.ellipse.geometry.start_angle = start_angle;
            loda->data.ellipse.geometry.end_angle = end_angle;

            break;

        case CDR_LODA_POLYGON:

            // printf("param1 %d param2 %d param3 %d\n", param1, param2, param3);
            pos = param3;
            const uint8_t *tdata = ptr + pos;
            uint32_t node_count = cdr_read_int(tdata, 4);

            // printf("node_count %d\n", node_count);

            loda->data.polygon.geometry.point_count = node_count;

            // const uint8_t *coord_ptr = tdata + 4;
            // const uint8_t *flag_ptr = coord_ptr + node_count * 4;

            // loda->data.polygon.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

            // for (uint32_t n = 0; n < node_count; n++)
            // {
            //     int32_t x = cdr_read_int(coord_ptr, 2);
            //     int32_t y = cdr_read_int(coord_ptr + 2, 2);

            //     coord_ptr += 4;

            //     loda->data.polygon.geometry.points[n].x = x;
            //     loda->data.polygon.geometry.points[n].y = y;
            //     loda->data.polygon.geometry.points[n].type = flag_ptr[n];
            // }

            break;

        case CDR_LODA_RECT:

            break;

        case CDR_LODA_CURVE:
        {

            pos = param3 + 12;

            const uint8_t *tdata = ptr + pos;
            uint32_t node_count = cdr_read_int(tdata, 4);

            // printf("node_count %d\n", node_count);

            loda->data.curve.geometry.point_count = node_count;

            const uint8_t *coord_ptr = tdata + 4;
            const uint8_t *flag_ptr = coord_ptr + node_count * 4;

            loda->data.curve.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

            for (uint32_t n = 0; n < node_count; n++)
            {
                int32_t x = cdr_read_int(coord_ptr, 2);
                int32_t y = cdr_read_int(coord_ptr + 2, 2);

                coord_ptr += 4;

                loda->data.curve.geometry.points[n].x = x;
                loda->data.curve.geometry.points[n].y = y;
                loda->data.curve.geometry.points[n].type = flag_ptr[n];
            }
        }
        break;

        case CDR_LODA_TEXT:
            //     for (int i = 0; i < loda->table_count - 1; i++)
            //     {
            //         const uint32_t tsize = loda->tables[i].size;
            //         const uint8_t *tdata = loda->tables[i].data;

            //         const uint8_t *p = tdata + 8;

            //         // check JSON
            //         if (ISJSON(p))
            //         {
            //             cdr_parse_json_style(loda, tsize, tdata + 8);
            //             continue;
            //         }
            //         if (loda->tables[i].size + loda->tables[i + 1].size + loda->tables[i + 2].size == 20)
            //         {

            //             memcpy(&loda->data.text.setting,
            //                    tdata,
            //                    sizeof(CDR_Context_Loda_Setting_Text));
            //         }
            //     }

            break;

        case CDR_LODA_BITMAP:
            //     for (int i = 0; i < loda->table_count - 1; i++)
            //     {
            //         const uint32_t tsize = loda->tables[i].size;
            //         const uint8_t *tdata = loda->tables[i].data;

            //         const uint8_t *p = tdata + 8;
            //         if (tsize == 125)
            //         {
            //             memcpy(&loda->data.bitmap.setting,
            //                    tdata,
            //                    sizeof(CDR_Context_Loda_Setting_Bitmap));

            //             uint32_t node_count = cdr_read_uint(tdata + 18 * 4, 4);

            //             loda->data.bitmap.geometry.point_count = node_count;

            //             const uint8_t *coord_ptr = tdata + 4 + 18 * 4;
            //             const uint8_t *flag_ptr = coord_ptr + node_count * 8;

            //             loda->data.bitmap.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

            //             for (uint32_t n = 0; n < node_count; n++)
            //             {
            //                 int32_t x = cdr_read_uint(coord_ptr, 4);
            //                 int32_t y = cdr_read_uint(coord_ptr + 4, 4);

            //                 coord_ptr += 8;

            //                 loda->data.bitmap.geometry.points[n].x = x;
            //                 loda->data.bitmap.geometry.points[n].y = y;
            //                 loda->data.bitmap.geometry.points[n].type = flag_ptr[n];
            //             }

            //             continue;
            //         }
            //         // check JSON
            //         if (ISJSON(p))
            //         {
            //             cdr_parse_json_style(loda, tsize, tdata + 8);
            //             continue;
            //         }
            //     }

            break;

        // case CDR_LODA_COMMON_SHAPE:
        //     for (int i = 0; i < loda->table_count - 1; i++)
        //     {
        //         const uint32_t tsize = loda->tables[i].size;
        //         const uint8_t *tdata = loda->tables[i].data;

        //         const uint8_t *p = tdata + 8;

        //         // check JSON
        //         if (ISJSON(p))
        //         {
        //             cdr_parse_json_style(loda, tsize, tdata + 8);
        //             continue;
        //         }
        //     }

        //     break;
        default:
            break;
        }
    }

    context->state->current_shape_type = loda->shape_type;

    return 0;
}

int cdr_parse_chunk_iccd(
    CDR_Context *context,
    CDR_Context_Iccd *iccd,
    CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        iccd->file_id = cdr_read_uint(ptr + 0, 4);
        iccd->size = cdr_read_uint(ptr + 4, 4);
        iccd->offset = cdr_read_uint(ptr + 8, 4);

        iccd->root_size = node->size;
        iccd->root_offset = node->offset;

        if (iccd->file_id >= context->content_file_count)
            return -1;

        uint8_t *raw = context->content_files[iccd->file_id].raw.data;

        if (!raw)
            return -1;

        iccd->data = raw + iccd->offset;
    }
    else
    {
        iccd->size = node->size;
        iccd->offset = node->offset;
        iccd->data = node->data;
    }

    if (!iccd->data || iccd->size == 0)
        return -1;

    // context->color->icc = cdr_icc_init(iccd->data, iccd->size);

    return context->color->icc ? 0 : -1;
}