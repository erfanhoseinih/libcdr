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

        ptr = context->resources.content_files[loda->file_id].raw.data + loda->offset;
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