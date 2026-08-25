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

    uint32_t C1 = cdr_read_int(ptr + 0, 4);
    uint32_t U1 = cdr_read_int(ptr + 4, 4);
    uint32_t C2 = cdr_read_int(ptr + 8, 4);
    uint32_t U2 = cdr_read_int(ptr + 12, 4);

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
        //          "./%s.riff.dat", filename);
        // cdr_riff_write_to_path(path, riff);
        // cdr_print_riff(riff, current_gen);
        // printf("\n\n");
    }

    free(part1.data);
    free(part2.data);
    free(riff_sizes);

    return 0;
}

int cdr_parse_json_style(CDR_Context_Loda *loda, const uint32_t tsize, const uint8_t *tdata)
{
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

int cdr_parse_chuck_bbox(CDR_Context *codec, CDR_Context_Bbox *bbox, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_4)
    {

        bbox->data_file_id = cdr_read_int(ptr + 0, 4);
        bbox->data_size = cdr_read_int(ptr + 4, 4);
        bbox->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->content_files[bbox->data_file_id].raw.data + bbox->data_offset;
    }

    int32_t raw_x1 = (int32_t)cdr_read_int(ptr + 0, 4);
    int32_t raw_y1 = (int32_t)cdr_read_int(ptr + 4, 4);
    int32_t raw_x2 = (int32_t)cdr_read_int(ptr + 8, 4);
    int32_t raw_y2 = (int32_t)cdr_read_int(ptr + 12, 4);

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

int cdr_parse_chuck_obbx(CDR_Context *codec, CDR_Context_OBBX *obbx, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_4)
    {
        obbx->data_file_id = cdr_read_int(ptr + 0, 4);
        obbx->data_size = cdr_read_int(ptr + 4, 4);
        obbx->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->content_files[obbx->data_file_id].raw.data + obbx->data_offset;
    }

    int32_t raw_x = cdr_read_int(ptr + 0, 4);
    int32_t raw_y = cdr_read_int(ptr + 4, 4);
    int32_t raw_w = cdr_read_int(ptr + 8, 4);
    int32_t raw_h = cdr_read_int(ptr + 12, 4);
    int32_t raw_angle = cdr_read_int(ptr + 16, 4);

    double x = raw_x;
    double y = raw_y;
    double w = raw_w;
    double h = raw_h;
    double angle = raw_angle;

    obbx->xmin = x;
    obbx->ymin = y;
    obbx->xmax = w;
    obbx->ymax = h;

    obbx->param1 = cdr_read_int(ptr + 20, 4);
    obbx->param2 = cdr_read_int(ptr + 24, 4);
    obbx->param3 = cdr_read_int(ptr + 28, 4);
    obbx->param4 = cdr_read_int(ptr + 32, 4);

    return 0;
}

int cdr_parse_chuck_spid(CDR_Context *codec, CDR_Context_Spid *spid, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_4)
    {
        spid->data_file_id = cdr_read_int(ptr + 0, 4);
        spid->data_size = cdr_read_int(ptr + 4, 4);
        spid->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->content_files[spid->data_file_id].raw.data + spid->data_offset;
    }

    memcpy(spid->guid, ptr, 16);

    return 0;
}

int cdr_parse_chuck_ftil(CDR_Context *context, CDR_Context_Ftil *ftil, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_4)
    {
        ftil->data_file_id = cdr_read_int(ptr + 0, 4);
        ftil->data_size = cdr_read_int(ptr + 4, 4);
        ftil->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = context->content_files[ftil->data_file_id].raw.data + ftil->data_offset;
    }

    memcpy(&ftil->data, ptr, sizeof(CDR_Context_Ftil_Data));

    // printf("ftil values  4 bytes");
    // for (int i = 0; i < ftil->data_size; i += 4)
    // {
    //     if ((i) % 16 == 0)
    //     {
    //         printf("\n");
    //     }
    //     printf("%d   ", cdr_read_int(ptr + i, 4));
    // }
    // printf("\n\n");
    // printf("ftil values  8 bytes");
    // for (int i = 0; i < ftil->data_size; i += 8)
    // {
    //     if ((i) % 16 == 0)
    //     {
    //         printf("\n");
    //     }
    //     printf("%d   ", cdr_read_int(ptr + i, 8));
    // }
    // printf("\n\n");
    return 0;
}

int cdr_parse_chuck_trfd(CDR_Context *context, CDR_Context_Trfd *trfd, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_4)
    {
        trfd->data_file_id = cdr_read_int(ptr + 0, 4);
        trfd->data_size = cdr_read_int(ptr + 4, 4);
        trfd->data_offset = cdr_read_int(ptr + 8, 4);

        ptr = context->content_files[trfd->data_file_id].raw.data + trfd->data_offset;
    }

    memcpy(&trfd->data, ptr, sizeof(CDR_Context_Trfd_Data));

    return 0;
}

int cdr_parse_chuck_txsm(CDR_Context *context, CDR_Context_Txsm *txsm, uint8_t *ptr)
{
    int pos = 0;

    if (current_gen == CDR_FORMAT_GEN_4)
    {
        txsm->data_file_id = cdr_read_int(ptr + 0, 4);
        txsm->data_size = cdr_read_int(ptr + 4, 4);
        txsm->data_offset = cdr_read_int(ptr + 8, 4);
        txsm->style_count = 0;
        ptr = context->content_files[txsm->data_file_id].raw.data + txsm->data_offset;
    }

    if (context->state->current_shape_type == CDR_LODA_TEXT)
    {

        int json_offset = 119;
        uint32_t json_size = cdr_read_int(ptr + json_offset, 4);

        if (context->version == 1600)
        {
            json_size *= 2;

            uint16_t *json_utf16 = malloc(json_size + sizeof(uint16_t));
            if (!json_utf16)
                return 1;

            memcpy(json_utf16, ptr + json_offset + 4, json_size);

            json_utf16[json_size / sizeof(uint16_t)] = 0;

            // cdr_string_set_utf16(&txsm->styles, json_utf16, json_size);

            // uint32_t text_size = cdr_read_int(ptr + json_offset + 4 + json_size + 20, 4);
            // text_size *= 2;

            // uint32_t text_size2 = cdr_read_int(
            //     ptr + json_offset + 4 + json_size + 20 + text_size + 4,
            //     4);

            // txsm->text = ptr + json_offset + 4 + json_size + 20 + text_size + 4 + (text_size2 * 8 + 8);
        }
        else
        {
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

            while (pos + json_pos < txsm->data_size)
            {

                if (CDR_MATCH(ptr + pos + json_pos, CDR_TXSM_OBJ, 2))
                {
                    pos += json_pos;

                    json_size = cdr_read_int(ptr + pos - 4, 4);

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

            uint32_t text_size = cdr_read_int(ptr + pos, 4);

            txsm->text = ptr + pos + (text_size * 8 + 8);
        }
    }

    return 0;
}

int cdr_parse_chuck_txtj(CDR_Context *context, CDR_Context_Txtj *txtj, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_4)
    {
        txtj->data_file_id = cdr_read_int(ptr + 0, 4);
        txtj->data_size = cdr_read_int(ptr + 4, 4);
        txtj->data_offset = cdr_read_int(ptr + 8, 4);

        ptr = context->content_files[txtj->data_file_id].raw.data + txtj->data_offset;
    }

    // for (int i = 0; i < txtj->size; i += 2)
    // {
    //     int value = cdr_read_int(ptr + i, 2);
    //     printf("  %d \n", value);
    // }

    return 0;
}

int cdr_parse_chuck_loda(CDR_Context *context, CDR_Context_Loda *loda, uint8_t *ptr)
{

    int pos = 0;

    if (current_gen == CDR_FORMAT_GEN_4)
    {
        loda->data_file_id = cdr_read_int(ptr + 0, 4);
        loda->data_size = cdr_read_int(ptr + 4, 4);
        loda->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = context->content_files[loda->data_file_id].raw.data + loda->data_offset;
    }


    if (context->version >= CDR_VER_600)
    {

        int size = cdr_read_int(ptr + pos, 4);
        pos += 4;

        loda->table_count = cdr_read_int(ptr + pos, 4);

        pos += 4;

        loda->table_offset = cdr_read_int(ptr + pos, 4);
        pos += 4;

        loda->table_size = cdr_read_int(ptr + pos, 4);
        pos += 4;

        loda->shape_type = cdr_read_int(ptr + pos, 4);
        pos += 4;

        loda->tables = calloc(loda->table_count + 1, sizeof(CDR_Context_Table));
        size_t table_count = 0;

        for (int i = 0; i < loda->table_size - loda->table_offset; i += 4)
        {
            loda->tables[table_count].offset = cdr_read_int(ptr + pos + i, 4);
            table_count++;
        }
        for (int i = 0; i < loda->table_count - 1; i++)
        {
            loda->tables[i].size = loda->tables[i + 1].offset - loda->tables[i].offset;
            loda->tables[i].data = ptr + loda->tables[i].offset;
        }
        pos += loda->table_size - loda->table_offset;

        int value4 = cdr_read_int(ptr + pos, 4);
        // printf("loda value4 %d\n", value4);
        pos += 4;

        int value5 = cdr_read_int(ptr + pos, 4);
        // printf("loda value5 %d\n", value5);
        pos += 4;

        int value6 = cdr_read_int(ptr + pos, 4);
        // printf("loda value6 %d\n", value6);
        pos += 4;

        int value7 = cdr_read_int(ptr + pos, 4);
        // printf("loda value7 %d\n", value7);
        pos += 4;

        int value8 = cdr_read_int(ptr + pos, 4);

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
                    cdr_parse_json_style(loda, tsize, tdata + 8);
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

                uint32_t node_count = cdr_read_int(tdata, 4);
                if (tsize == ((node_count * 2 * 4) + 4 + node_count))
                {
                    loda->data.polygon.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.polygon.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_int(coord_ptr, 4);
                        int32_t y = cdr_read_int(coord_ptr + 4, 4);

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

                    cdr_parse_json_style(loda, tsize, tdata + 8);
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
                    cdr_parse_json_style(loda, tsize, tdata + 8);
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

                uint32_t node_count = cdr_read_int(tdata, 4);

                int isNode = node_count * 8 + node_count + 4 == tsize;
                if (context->version == CDR_VER_1600 ||
                    context->version == CDR_VER_1500 ||
                    context->version == CDR_VER_1400)
                {
                    isNode = node_count * 8 + node_count + 4 + 8 == tsize;
                }

                if (isNode)
                {
                    loda->data.curve.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.curve.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_int(coord_ptr, 4);
                        int32_t y = cdr_read_int(coord_ptr + 4, 4);

                        coord_ptr += 8;

                        loda->data.curve.geometry.points[n].x = x;
                        loda->data.curve.geometry.points[n].y = y;
                        loda->data.curve.geometry.points[n].type = flag_ptr[n];
                    }
                }

                // JSON styles table
                if (ISJSON(p))
                {
                    if (context->version == CDR_VER_1600 ||
                        context->version == CDR_VER_1500 ||
                        context->version == CDR_VER_1400)
                    {

                        int json_size = tsize;

                        uint16_t *json_utf16 = malloc(json_size + sizeof(uint16_t));
                        if (!json_utf16)
                            return 1;

                        memcpy(json_utf16, tdata + 8, json_size);

                        json_utf16[json_size / sizeof(uint16_t)] = 0;

                        tdata = cdr_utf16le_to_utf8(json_utf16, json_size);

                        cdr_parse_json_style(loda, tsize, tdata);
                    }
                    else
                    {
                        cdr_parse_json_style(loda, tsize, tdata + 8);
                    }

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

                // check JSON
                if (ISJSON(p))
                {
                    cdr_parse_json_style(loda, tsize, tdata + 8);
                    continue;
                }
                if (loda->tables[i].size + loda->tables[i + 1].size + loda->tables[i + 2].size == 20)
                {

                    memcpy(&loda->data.text.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Text));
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
                    cdr_parse_json_style(loda, tsize, tdata + 8);
                    continue;
                }
            }

            break;

        case CDR_LODA_BITMAP:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;
                if (tsize == 125)
                {
                    memcpy(&loda->data.bitmap.setting,
                           tdata,
                           sizeof(CDR_Context_Loda_Setting_Bitmap));

                    uint32_t node_count = cdr_read_int(tdata + 18 * 4, 4);

                    loda->data.bitmap.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4 + 18 * 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.bitmap.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    for (uint32_t n = 0; n < node_count; n++)
                    {
                        int32_t x = cdr_read_int(coord_ptr, 4);
                        int32_t y = cdr_read_int(coord_ptr + 4, 4);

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
                    cdr_parse_json_style(loda, tsize, tdata + 8);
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
                    cdr_parse_json_style(loda, tsize, tdata + 8);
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

        int size = cdr_read_int(ptr + pos, 2);
        pos += 2;

        loda->table_count = cdr_read_int(ptr + pos, 2);

        pos += 2;

        loda->table_offset = cdr_read_int(ptr + pos, 2);
        pos += 2;

        loda->table_size = cdr_read_int(ptr + pos, 2);
        pos += 2;

        loda->shape_type = cdr_read_int(ptr + pos, 2);
        pos += 2;

        switch (loda->shape_type)
        {
            // case CDR_LODA_ELLIPSE:
            // for (int i = 0; i < loda->table_count - 1; i++)
            // {
            //     const uint32_t tsize = loda->tables[i].size;
            //     const uint8_t *tdata = loda->tables[i].data;

            //     // ---- Geometry (Ellipse) ----
            //     if (tsize == sizeof(CDR_Context_Loda_Geometry_Ellipse))
            //     {
            //         memcpy(&loda->data.ellipse.geometry,
            //                tdata,
            //                sizeof(CDR_Context_Loda_Geometry_Ellipse));
            //         continue;
            //     }

            //     // ---- JSON styles ----
            //     // skip whitespace

            //     const uint8_t *p = tdata + 8;

            //     // check JSON
            //     if (ISJSON(p))
            //     {
            //         cdr_parse_json_style(loda, tsize, tdata + 8);
            //         continue;
            //     }
            // }

            // break;

        // case CDR_LODA_POLYGON:
        //     for (int i = 0; i < loda->table_count - 1; i++)
        //     {
        //         const uint32_t tsize = loda->tables[i].size;
        //         const uint8_t *tdata = loda->tables[i].data;

        //         if (tsize == sizeof(CDR_Context_Loda_Setting_Polygon))
        //         {
        //             memcpy(&loda->data.polygon.setting,
        //                    tdata,
        //                    sizeof(CDR_Context_Loda_Setting_Polygon));
        //             continue;
        //         }

        //         uint32_t node_count = cdr_read_int(tdata, 4);
        //         if (tsize == ((node_count * 2 * 4) + 4 + node_count))
        //         {
        //             loda->data.polygon.geometry.point_count = node_count;

        //             const uint8_t *coord_ptr = tdata + 4;
        //             const uint8_t *flag_ptr = coord_ptr + node_count * 8;

        //             loda->data.polygon.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

        //             for (uint32_t n = 0; n < node_count; n++)
        //             {
        //                 int32_t x = cdr_read_int(coord_ptr, 4);
        //                 int32_t y = cdr_read_int(coord_ptr + 4, 4);

        //                 coord_ptr += 8;

        //                 loda->data.polygon.geometry.points[n].x = x;
        //                 loda->data.polygon.geometry.points[n].y = y;
        //                 loda->data.polygon.geometry.points[n].type = flag_ptr[n];
        //             }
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

        // case CDR_LODA_CURVE:
        // {
        //     // for (int i = 0; i < loda->table_count - 1; i++)
        //     // {
        //     //     uint32_t tsize = loda->tables[i].size;
        //     //     const uint8_t *tdata = loda->tables[i].data;

        //     //     const uint8_t *p = tdata + 8;

        //     //     uint32_t node_count = cdr_read_int(tdata, 4);

        //     //     int isNode = node_count * 8 + node_count + 4 == tsize;
        //     //     if (context->version == CDR_VER_1600 ||
        //     //         context->version == CDR_VER_1500 ||
        //     //         context->version == CDR_VER_1400)
        //     //     {
        //     //         isNode = node_count * 8 + node_count + 4 + 8 == tsize;
        //     //     }

        //     //     if (isNode)
        //     //     {
        //     //         loda->data.curve.geometry.point_count = node_count;

        //     //         const uint8_t *coord_ptr = tdata + 4;
        //     //         const uint8_t *flag_ptr = coord_ptr + node_count * 8;

        //     //         loda->data.curve.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

        //     //         for (uint32_t n = 0; n < node_count; n++)
        //     //         {
        //     //             int32_t x = cdr_read_int(coord_ptr, 4);
        //     //             int32_t y = cdr_read_int(coord_ptr + 4, 4);

        //     //             coord_ptr += 8;

        //     //             loda->data.curve.geometry.points[n].x = x;
        //     //             loda->data.curve.geometry.points[n].y = y;
        //     //             loda->data.curve.geometry.points[n].type = flag_ptr[n];
        //     //         }
        //     //     }

        //     //     // JSON styles table
        //     //     if (ISJSON(p))
        //     //     {
        //     //         if (context->version == CDR_VER_1600 ||
        //     //             context->version == CDR_VER_1500 ||
        //     //             context->version == CDR_VER_1400)
        //     //         {

        //     //             int json_size = tsize;

        //     //             uint16_t *json_utf16 = malloc(json_size + sizeof(uint16_t));
        //     //             if (!json_utf16)
        //     //                 return 1;

        //     //             memcpy(json_utf16, tdata + 8, json_size);

        //     //             json_utf16[json_size / sizeof(uint16_t)] = 0;

        //     //             tdata = cdr_utf16le_to_utf8(json_utf16, json_size);

        //     //             cdr_parse_json_style(loda, tsize, tdata);
        //     //         }
        //     //         else
        //     //         {
        //     //             cdr_parse_json_style(loda, tsize, tdata + 8);
        //     //         }

        //     //         continue;
        //     //     }
        //     // }
        // }
        // break;

        // case CDR_LODA_TEXT:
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

        //     break;

        // case CDR_LODA_BITMAP:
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

        //             uint32_t node_count = cdr_read_int(tdata + 18 * 4, 4);

        //             loda->data.bitmap.geometry.point_count = node_count;

        //             const uint8_t *coord_ptr = tdata + 4 + 18 * 4;
        //             const uint8_t *flag_ptr = coord_ptr + node_count * 8;

        //             loda->data.bitmap.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

        //             for (uint32_t n = 0; n < node_count; n++)
        //             {
        //                 int32_t x = cdr_read_int(coord_ptr, 4);
        //                 int32_t y = cdr_read_int(coord_ptr + 4, 4);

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

        //     break;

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

int cdr_parse_chuck_flgs(CDR_Context *context, CDR_Context_Flags *flags, uint8_t *ptr)
{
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

int cdr_parse_chuck_mcfg(CDR_Context *codec, CDR_Context_Mcfg *mcfg, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_4)
    {

        uint32_t file_id = cdr_read_int(ptr + 0, 4);
        uint32_t size = cdr_read_int(ptr + 4, 4);
        uint32_t offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->content_files[file_id].raw.data + offset;
        mcfg->width = cdr_read_int(ptr + 12, 4);
        mcfg->height = cdr_read_int(ptr + 16, 4);
    }

    else if (current_gen == CDR_FORMAT_GEN_3)
    {

        mcfg->width = cdr_read_int(ptr + 12, 4);
        mcfg->height = cdr_read_int(ptr + 16, 4);
    }
    else if (current_gen == CDR_FORMAT_GEN_2)
    {

        mcfg->width = cdr_read_int(ptr, 2);
        mcfg->height = cdr_read_int(ptr + 2, 2);
    }
}

int cdr_parse_chuck_outl(CDR_Context *codec, CDR_Context_Outl *mcfg, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_4)
    {

        uint32_t file_id = cdr_read_int(ptr + 0, 4);
        uint32_t size = cdr_read_int(ptr + 4, 4);
        uint32_t offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->content_files[file_id].raw.data + offset;
    }

    else if (current_gen == CDR_FORMAT_GEN_3)
    {
    }
    int pos = 0;

    int param1 = cdr_read_int(ptr + pos, 4);
    pos += 4;

    printf("param1 %d\n", param1);
}

int cdr_parse_list_obj(CDR_Context *context, CDR_Context_Object *obj, CDR_Riff_Node *node)
{

    while (node)
    {

        // cdr_riff_print_node(node);

        uint8_t *ptr = (uint8_t *)node->data;
        switch (node->token)
        {
        case CDR_TOKEN_SPID:
        {
            obj->spid.size = node->size;
            obj->spid.offset = node->offset;
            cdr_parse_chuck_spid(context, &obj->spid, ptr);
            obj->data_file_id = obj->spid.data_file_id;
            obj->data_size += obj->spid.data_size;
            obj->data_offset = obj->spid.data_offset;
            break;
        }
        case CDR_TOKEN_BBOX:
        {
            obj->bbox.size = node->size;
            obj->bbox.offset = node->offset;
            cdr_parse_chuck_bbox(context, &obj->bbox, ptr);
            obj->data_file_id = obj->bbox.data_file_id;
            obj->data_size += obj->bbox.data_size;
            break;
        }

        case CDR_TOKEN_OBBX:
        {
            obj->obbx.size = node->size;
            obj->obbx.offset = node->offset;
            cdr_parse_chuck_obbx(context, &obj->obbx, ptr);
            obj->data_file_id = obj->obbx.data_file_id;
            obj->data_size += obj->obbx.data_size;
            break;
        }

        case CDR_TOKEN_LODA:
        {

            obj->loda.size = node->size;
            obj->loda.offset = node->offset;
            cdr_parse_chuck_loda(context, &obj->loda, ptr);
            obj->data_file_id = obj->loda.data_file_id;
            obj->data_size += obj->loda.data_size;
            break;
        }
        case CDR_TOKEN_FTIL:
        {
            obj->ftil.size = node->size;
            obj->ftil.offset = node->offset;
            cdr_parse_chuck_ftil(context, &obj->ftil, ptr);
            obj->data_file_id = obj->ftil.data_file_id;
            obj->data_size += obj->ftil.data_size;
            break;
        }
        case CDR_TOKEN_TRFD:
        {
            obj->trfd.size = node->size;
            obj->trfd.offset = node->offset;
            cdr_parse_chuck_trfd(context, &obj->trfd, ptr);
            obj->data_file_id = obj->trfd.data_file_id;
            obj->data_size += obj->trfd.data_size;
            break;
        }
        case CDR_TOKEN_TXSM:
        {
            obj->txsm.size = node->size;
            obj->txsm.offset = node->offset;
            cdr_parse_chuck_txsm(context, &obj->txsm, ptr);
            obj->has_txsm = true;
            obj->data_file_id = obj->txsm.data_file_id;
            obj->data_size += obj->txsm.data_size;
            break;
        }
        case CDR_TOKEN_TXTJ:
        {
            obj->txtj.size = node->size;
            obj->txtj.offset = node->offset;
            cdr_parse_chuck_txtj(context, &obj->txtj, ptr);
            obj->has_txtj = true;
            obj->data_file_id = obj->txtj.data_file_id;
            obj->data_size += obj->txtj.data_size;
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

int cdr_parse_list_layr(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chuck_flgs(context, &lyr->flags, (uint8_t *)node->data);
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

int cdr_parse_list_otlt(CDR_Context *context, CDR_Context_Otlt *mcfg, uint8_t *ptr, CDR_Riff_Node *node)
{

    if (current_gen == CDR_FORMAT_GEN_4)
    {

        uint32_t file_id = cdr_read_int(ptr + 0, 4);
        uint32_t size = cdr_read_int(ptr + 4, 4);
        uint32_t offset = cdr_read_int(ptr + 8, 4);
        ptr = context->content_files[file_id].raw.data + offset;
    }

    else if (current_gen == CDR_FORMAT_GEN_3)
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

int cdr_parse_list_doc(CDR_Context *context, CDR_Riff_Node *node)
{

    while (node)
    {
        uint8_t *ptr = (uint8_t *)node->data;
        switch (node->token)
        {
        case CDR_TOKEN_MCFG:
        {
            cdr_parse_chuck_mcfg(context, &context->root->doc.mcfg, ptr);
            break;
        }
        case CDR_TOKEN_OTLT:
        {
            cdr_parse_list_otlt(context, &context->root->doc.otlt, ptr, node);
            break;
        }

        default:
        {
            if (node->children && node->token != CDR_TOKEN_OBJ)
                cdr_parse_list_doc(context, node->children);

            break;
        }
        }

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
            CDR_Riff *riff = calloc(1, sizeof(CDR_Riff));

            cdr_decode_cmpr(node, &riff);

            // cdr_riff_dump_raw_data(riff, "./adsadad.dat");

            context->riff = riff;

            if (riff && riff->root)
                cdr_parse_content_tree(context, context->riff->root);
        }

        else if (node->token == CDR_TOKEN_DOC)
        {
            cdr_parse_list_doc(context, node->children);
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
