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
#include "parser_content.h"

#include "math/measure.h"

#define ISJSON(p) (*p == '{' || *p == '[')

uint32_t *cdr_cmpr_decode_sizes_part(const uint8_t *buf, size_t size, size_t *out_count)
{
    if (!buf || size < 4 || (size % 4) != 0)
        return NULL;

    size_t count = size / 4;

    uint32_t *table = malloc(count * sizeof(uint32_t));
    if (!table)
        return NULL;

    const uint8_t *p = buf;

    for (size_t i = 0; i < count; i++)
    {
        table[i] =
            ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
        p += 4;
    }

    if (out_count)
        *out_count = count;

    return table;
}

int cdr_decode_cmpr(CDR_Riff_Node *node, CDR_Riff **out_riff)
{
    int err;
    uint8_t *ptr = node->data;

    uint32_t C1 = cdr_read_uint(ptr + 0, 4);
    uint32_t U1 = cdr_read_uint(ptr + 4, 4);
    uint32_t C2 = cdr_read_uint(ptr + 8, 4);
    uint32_t U2 = cdr_read_uint(ptr + 12, 4);

    uint8_t *cmp_part1 = ptr + 16 + 8;
    uint8_t *cmp_part2 = ptr + 16 + 8 + C1;

    CDR_Buffer part1;
    part1.data = malloc(U1);
    part1.size = U1;

    CDR_Buffer part2;
    part2.data = malloc(U2);
    part2.size = U2;

    err = cdr_deflate_decompress(cmp_part1, C1, &part1.data, &part1.size);
    if (err)
    {
        printf("error deflate cmp_part1, err: %d\n", err);
        return 1;
    }
    err = cdr_deflate_decompress(cmp_part2, C2, &part2.data, &part2.size);
    if (err)
    {
        printf("error deflate cmp_part2, err: %d\n", err);
        return 1;
    }
    uint32_t *riff_sizes = NULL;

    if (part2.size > 0)
    {

        CDR_Riff *riff2 = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(riff2, part2);

        size_t riff_sizes_count;
        riff_sizes = cdr_cmpr_decode_sizes_part(part2.data, part2.size, &riff_sizes_count);
        // for (int i = 0; i < riff_sizes_count; i++)
        // {
        //     printf("%d : %d\n", i, riff_sizes[i]);
        // }
    }

    if (part1.size > 0)
    {

        CDR_Riff *riff = calloc(1, sizeof(CDR_Riff));
        //   printf("part1 %ld\n",part1.size);
        cdr_riff_decode_with_sizes(riff, part1, riff_sizes);

        if (!CDR_MATCH4(riff->root->id, CDR_MAGIC_RIFF))
        {
            CDR_Riff_Node *riff_node = cdr_riff_create_riff("CDR", riff->raw.size + 4);
            riff_node->token = CDR_TOKEN_CDR;
            cdr_riff_add_child(riff_node, riff->root);
            riff->root = riff_node;
        }

        *out_riff = riff;

        // char path[256];

        // snprintf(path, sizeof(path),
        //          "./%s.riff.dat", "sasdada");
        // cdr_riff_write_to_path(path, riff);
    }

    // free(part1.data);
    // free(part2.data);
    free(riff_sizes);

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

/**
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */

int cdr_parse_chuck_bbox(CDR_Context *context, CDR_Context_Bbox *bbox, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

int cdr_parse_chuck_obbx(CDR_Context *context, CDR_Context_OBBX *obbx, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

int cdr_parse_chuck_spid(CDR_Context *context, CDR_Context_Spid *spid, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

int cdr_parse_chuck_ftil(CDR_Context *context, CDR_Context_Ftil *ftil, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

int cdr_parse_chuck_trfd(CDR_Context *context, CDR_Context_Trfd *trfd, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

    memcpy(&trfd->data, ptr, sizeof(CDR_Context_Trfd_Data));

    return 0;
}

int cdr_parse_chuck_txsm(CDR_Context *context, CDR_Context_Txsm *txsm, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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
        printf("text_size %d\n", text_size);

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
        printf("text_size %d\n", text_size);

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
        printf("text_size %d\n", text_size);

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
        printf("text_size %d\n", text_size);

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
        printf("text_size %d\n", text_size);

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
        printf("text_size %d\n", text_size);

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

int cdr_parse_chuck_txtj(CDR_Context *context, CDR_Context_Txtj *txtj, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

int cdr_parse_chuck_loda(CDR_Context *context, CDR_Context_Loda *loda, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

    if (context->version >= CDR_VER_600)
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
        for (int i = 0; i < loda->table_count - 1; i++)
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
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                // ---- Geometry (Ellipse) ----
                if (tsize == sizeof(CDR_Context_Loda_Geometry_Ellipse))
                {
                    memcpy(&loda->data.ellipse.geometry,
                           tdata,
                           sizeof(CDR_Context_Loda_Geometry_Ellipse));
                    continue;
                }

                // ---- JSON styles ----
                // skip whitespace

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_POLYGON:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (tsize == sizeof(CDR_Context_Loda_Setting_Polygon))
                {
                    memcpy(&loda->data.polygon.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Polygon));
                    continue;
                }

                uint32_t node_count = cdr_read_uint(tdata, 4);

                int isNode = node_count * 8 + node_count + 4 == tsize;
                if (context->version == CDR_VER_1600 ||
                    context->version == CDR_VER_1500 ||
                    context->version == CDR_VER_1400 ||
                    context->version == CDR_VER_1300 ||
                    context->version == CDR_VER_1200 ||
                    context->version == CDR_VER_1100 ||
                    context->version == CDR_VER_1000 ||
                    context->version == CDR_VER_900 ||
                    context->version == CDR_VER_800 ||
                    context->version == CDR_VER_700 ||
                    context->version == CDR_VER_600 ||
                    context->version == CDR_VER_500)
                {
                    isNode = node_count * 8 + node_count + 4 + 8 == tsize;
                }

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

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;
        case CDR_LODA_RECT:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (tsize == sizeof(CDR_Context_Loda_Geometry_Rect))
                {
                    memcpy(&loda->data.rect.geometry,
                           tdata,
                           sizeof(CDR_Context_Loda_Geometry_Rect));
                    continue;
                }

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_CURVE:
        {
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                uint32_t node_count = cdr_read_uint(tdata, 4);

                // printf("node_count %d\n",node_count);
                int isNode = node_count * 8 + node_count + 4 == tsize || node_count * 8 + node_count + 4 + 8 == tsize;

                // if (context->version == CDR_VER_1600 ||
                //     context->version == CDR_VER_1500 ||
                //     context->version == CDR_VER_1400 ||
                //     // context->version == CDR_VER_1300 ||
                //     context->version == CDR_VER_1200 ||
                //     context->version == CDR_VER_1100 ||
                //     context->version == CDR_VER_1000 ||
                //     context->version == CDR_VER_900 ||
                //     context->version == CDR_VER_800 ||
                //     context->version == CDR_VER_700 ||
                //     context->version == CDR_VER_600 ||
                //     context->version == CDR_VER_500)
                // {
                //     isNode = node_count * 8 + node_count + 4 + 8 == tsize;
                // }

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

                // JSON styles table
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }
        }
        break;

        case CDR_LODA_TEXT:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                if (loda->tables[i].size + loda->tables[i + 1].size + loda->tables[i + 2].size == 20)
                {

                    memcpy(&loda->data.text.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Text));
                }

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_TABLE:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_BITMAP:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                printf("tsize %d\n", tsize);
                const uint8_t *p = tdata + 8;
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
                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_COMMON_SHAPE:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;
        default:
            break;
        }
    }

    else
    {
        // for (int i = 0; i < 10; i++)
        // {
        //     printf("%02X ", ptr[i]);
        // }
        // printf(" \n");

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
            pos += 22;

            int raw_width = cdr_read_int(ptr + pos, 2);
            pos += 2;
            int raw_height = cdr_read_int(ptr + pos, 2);
            pos += 2;
            int start_angle = cdr_read_int(ptr + pos, 2);
            pos += 2;
            int end_angle = cdr_read_int(ptr + pos, 2);
            pos += 2;

            loda->data.ellipse.geometry.width = cdr_in_to_cm(raw_width);
            loda->data.ellipse.geometry.height = cdr_in_to_cm(raw_height);
            loda->data.ellipse.geometry.start_angle = start_angle;
            loda->data.ellipse.geometry.end_angle = end_angle;

            break;

        case CDR_LODA_POLYGON:

            printf("param1 %d param2 %d param3 %d\n", param1, param2, param3);
            pos = param3;
            const uint8_t *tdata = ptr + pos;
            uint32_t node_count = cdr_read_int(tdata, 4);

            printf("node_count %d\n", node_count);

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

            // case CDR_LODA_RECT:
            //     for (int i = 0; i < loda->table_count - 1; i++)
            //     {
            //         const uint32_t tsize = loda->tables[i].size;
            //         const uint8_t *tdata = loda->tables[i].data;

            //         if (tsize == sizeof(CDR_Context_Loda_Geometry_Rect))
            //         {
            //             memcpy(&loda->data.rect.geometry,
            //                    tdata,
            //                    sizeof(CDR_Context_Loda_Geometry_Rect));
            //             continue;
            //         }

            //         const uint8_t *p = tdata + 8;

            //         // check JSON
            //         if (ISJSON(p))
            //         {
            //             cdr_parse_json_style(loda, tsize, tdata + 8);
            //             continue;
            //         }
            //     }

            //     break;

        case CDR_LODA_CURVE:
        {

            pos = param3 + 12;
            printf("param1 %d param2 %d param3 %d param4 %d param5 %d param6 %d pos %d\n", param1, param2, param3, param4, param5, param6, pos);

            const uint8_t *tdata = ptr + pos;
            uint32_t node_count = cdr_read_int(tdata, 4);

            printf("node_count %d\n", node_count);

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

            //     break;

            // case CDR_LODA_TABLE:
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

int cdr_parse_chuck_flgs(CDR_Context *context, CDR_Context_Flags *flags, CDR_Riff_Node *node)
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
    flags->visible = visible ? 0 : 1;
    flags->locked = locked == 16 ? 1 : 0;
}

int cdr_parse_chuck_mcfg(CDR_Context *context, CDR_Context_Mcfg *mcfg, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

    else
    {
        mcfg->width = cdr_read_uint(ptr, 2);
        mcfg->height = cdr_read_uint(ptr + 2, 2);
    }
}

int cdr_parse_chuck_outl(CDR_Context *context, CDR_Context_Outl *outl, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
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

    if (current_gen == CDR_FORMAT_GEN_3)
    {
    }

    int pos = 0;

    int param1 = cdr_read_uint(ptr + pos, 4);
    pos += 4;

    printf("param1 %d\n", param1);
}

int cdr_parse_list_obj(CDR_Context *context, CDR_Context_Object *obj, CDR_Riff_Node *node)
{

    // int i =0;

    while (node)
    {

        // cdr_riff_print_node(node);

        switch (node->token)
        {
        case CDR_TOKEN_SPID:
        {

            cdr_parse_chuck_spid(context, &obj->spid, node);

            break;
        }
        case CDR_TOKEN_BBOX:
        {

            cdr_parse_chuck_bbox(context, &obj->bbox, node);

            break;
        }

        case CDR_TOKEN_OBBX:
        {

            cdr_parse_chuck_obbx(context, &obj->obbx, node);

            break;
        }

        case CDR_TOKEN_LODA:
        {

            cdr_parse_chuck_loda(context, &obj->loda, node);

            break;
        }
        case CDR_TOKEN_FTIL:
        {

            cdr_parse_chuck_ftil(context, &obj->ftil, node);

            break;
        }
        case CDR_TOKEN_TRFD:
        {

            cdr_parse_chuck_trfd(context, &obj->trfd, node);

            break;
        }
        case CDR_TOKEN_TXSM:
        {

            cdr_parse_chuck_txsm(context, &obj->txsm, node);
            obj->has_txsm = true;

            break;
        }
        case CDR_TOKEN_TXTJ:
        {

            cdr_parse_chuck_txtj(context, &obj->txtj, node);
            obj->has_txtj = true;

            break;
        }
        default:
            break;
        }

        if (node->children)
            cdr_parse_list_obj(context, obj, node->children);

        node = node->next;
    }
    return 0;
}

int cdr_parse_list_grp(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chuck_flgs(context, &lyr->flags, node);
        }

        else if (node->token == CDR_TOKEN_OBJ)
        {

            CDR_Context_Object *object = cdr_create_context_object();
            object->size = node->size;
            object->offset = node->offset;
            context->state->current_object = object;
            context->state->node_parent = CDR_TOKEN_OBJ;

            cdr_parse_list_obj(context, object, node->children);
            cdr_add_context_object(context->state->current_layer, object);
        }
        else if (node->token == CDR_TOKEN_GRP)
        {

            cdr_parse_list_grp(context, lyr, node->children);
        }
        node = node->next;
    }

    return 0;
}

int cdr_parse_list_layr(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {

        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chuck_flgs(context, &lyr->flags, node);
        }
        else if (node->token == CDR_TOKEN_GRP)
        {

            cdr_parse_list_grp(context, lyr, node->children);
        }
        else if (node->token == CDR_TOKEN_OBJ)
        {

            CDR_Context_Object *object = cdr_create_context_object();
            object->size = node->size;
            object->offset = node->offset;
            context->state->current_object = object;
            context->state->node_parent = CDR_TOKEN_OBJ;

            cdr_parse_list_obj(context, object, node->children);
            cdr_add_context_object(context->state->current_layer, object);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_otlt(CDR_Context *context, CDR_Context_Otlt *otlt, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (current_gen == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        otlt->file_id = cdr_read_uint(ptr + 0, 4);
        otlt->size = cdr_read_uint(ptr + 4, 4);
        otlt->offset = cdr_read_uint(ptr + 8, 4);

        otlt->root_size = node->size;
        otlt->root_offset = node->offset;

        ptr = context->content_files[otlt->file_id].raw.data + otlt->offset;
    }
    else
    {

        otlt->size = node->size;
        otlt->offset = node->offset;
    }

    if (current_gen == CDR_FORMAT_GEN_3)
    {
    }

    // while (node)
    // {
    //     uint8_t *ptr = (uint8_t *)node->data;
    //     switch (node->token)
    //     {
    //     case CDR_TOKEN_MCFG:
    //     {
    //         cdr_parse_chuck_mcfg(context, &context->root->doc.mcfg, ptr);
    //         break;
    //     }
    //     case CDR_TOKEN_OTLT:
    //     {
    //         cdr_parse_chuck_otlt(context, &context->root->doc.otlt, ptr);
    //         break;
    //     }

    //     case CDR_TOKEN_OUTL:
    //     {
    //         printf("sadasdasdasdasda\n");
    //         cdr_parse_chuck_outl(context, &context->root->doc.otlt.outl, ptr);
    //         break;
    //     }

    //     default:
    //     {
    //         if (node->children && node->token != CDR_TOKEN_OBJ)
    //             cdr_parse_doc_chunks(context, node->children);

    //         break;
    //     }
    //     }

    //     node = node->next;
    // }

    // case CDR_TOKEN_OUTL:
    // {
    //     printf("sadasdasdasdasda\n");
    //     cdr_parse_chuck_outl(context, &context->root->doc.otlt.outl, ptr);
    //     break;
    // }
}

int cdr_parse_list_page(CDR_Context *context, CDR_Context_Page *page, CDR_Riff_Node *node)
{
    while (node)
    {
        switch (node->token)
        {
        case CDR_TOKEN_LAYR:
        {
            CDR_Context_Layer *layer = cdr_create_context_layer();

            context->state->current_layer = layer;
            context->state->node_parent = CDR_TOKEN_LAYR;

            cdr_parse_list_layr(context, layer, node->children);

            cdr_add_context_layer(context->state->current_page, layer);

            context->state->node_parent = CDR_TOKEN_PAGE;
            break;
        }

        default:
        {

            if (node->children && node->token != CDR_TOKEN_OBJ)
                cdr_parse_list_page(context, page, node->children);

            break;
        }
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_doc(CDR_Context *context, CDR_Riff_Node *node)
{

    while (node)
    {
        uint8_t *ptr = (uint8_t *)node->data;

        if (node->token == CDR_TOKEN_MCFG)
        {

            cdr_parse_chuck_mcfg(context, &context->root->doc.mcfg, node);
            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_OTLT)
        {
            cdr_parse_list_otlt(context, &context->root->doc.otlt, node);
            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_PAGE)

        {

            CDR_Context_Page *page = cdr_create_context_page();
            context->state->current_page = page;
            context->state->node_parent = CDR_TOKEN_PAGE;

            cdr_parse_list_page(context, page, node->children);
            cdr_add_context_page(context, page);
            node = node->next;
            continue;
        }

        if (node->children && node->token != CDR_TOKEN_OBJ)
            cdr_parse_list_doc(context, node->children);

        node = node->next;
    }

    return 0;
}

int cdr_parse_content_tree(CDR_Context *context, CDR_Riff_Node *node)
{
    while (node)
    {

        uint8_t *ptr = (uint8_t *)node->data;

        if (node->token == CDR_TOKEN_CMPR)
        {
            CDR_Riff *riff_cmpr = calloc(1, sizeof(CDR_Riff));
            cdr_decode_cmpr(node, &riff_cmpr);
            cdr_riff_dump_raw_data(riff_cmpr, "./riff_cmpr.dat");
            context->riff_cmpr = riff_cmpr;

            if (riff_cmpr->root)
            {
                node = riff_cmpr->root;
                continue;
            }
        }

        else if (node->token == CDR_TOKEN_DOC)
        {
            cdr_parse_list_doc(context, node->children);

            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_PAGE)
        {

            CDR_Context_Page *page = cdr_create_context_page();
            context->state->current_page = page;
            context->state->node_parent = CDR_TOKEN_PAGE;

            cdr_parse_list_page(context, page, node->children);

            cdr_add_context_page(context, page);

            node = node->next;
            continue;
        }

        if (node->children)
            cdr_parse_content_tree(context, node->children);

        node = node->next;
    }

    return 0;
}

int cdr_parse_content(CDR_Context *context)
{
    CDR_Riff_Node *root = context->riff->root;
    cdr_parse_content_tree(context, root);
}
