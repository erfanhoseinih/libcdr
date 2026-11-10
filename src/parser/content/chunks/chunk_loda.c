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

int cdr_parse_chunk_loda_fill_id(CDR_Context *context, CDR_Context_Loda *loda, CDR_Context_Table table)
{
    int version = context->version;
    if (version >= CDR_VER_700)
    {
        CDR_Context_Filt filt = context->root->doc.filt;

        int fill_id = cdr_read_uint(table.data, 4);

        for (int i = 0; i < filt.filc_count; i++)
        {
            // printf("filt.filc[i].fild.id %d fill_id %d\n", filt.filc[i].fild.id, fill_id);
            if (filt.filc[i].fild.id == fill_id)
            {

                if (loda->shape_type == CDR_LODA_RECT)
                {
                    loda->data.rect.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_ELLIPSE)
                {
                    loda->data.ellipse.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_CURVE)
                {
                    loda->data.curve.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_TEXT)
                {
                    loda->data.text.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_TEXT)
                {
                    loda->data.text.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_BITMAP)
                {
                    loda->data.bitmap.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_TABLE)
                {
                    loda->data.table.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_POLYGON)
                {
                    loda->data.polygon.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_COMMON_SHAPE)
                {
                    loda->data.common_shape.fill_id = fill_id;
                }

                return 1;
            }
            else
            {
                continue;
            }
        }
    }
    else if (version <= CDR_VER_600)
    {

        CDR_Context_Filt filt = context->root->doc.filt;

        int fill_id = cdr_read_uint(table.data, 4);

        for (int i = 0; i < filt.fill_count; i++)
        {

            if (filt.fill[i].id == fill_id)
            {
                // printf("filt.filc[i].fild.id %d fill_id %d\n", filt.fill[i].id, fill_id);
                if (loda->shape_type == CDR_LODA_RECT)
                {
                    loda->data.rect.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_ELLIPSE)
                {
                    loda->data.ellipse.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_CURVE)
                {
                    loda->data.curve.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_TEXT)
                {
                    loda->data.text.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_TEXT)
                {
                    loda->data.text.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_BITMAP)
                {
                    loda->data.bitmap.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_TABLE)
                {
                    loda->data.table.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_POLYGON)
                {
                    loda->data.polygon.fill_id = fill_id;
                }
                else if (loda->shape_type == CDR_LODA_COMMON_SHAPE)
                {
                    loda->data.common_shape.fill_id = fill_id;
                }

                return 1;
            }
            else
            {
                continue;
            }
        }
    }

    return 0;
}

int cdr_parse_chunk_loda_outline_id(CDR_Context *context, CDR_Context_Loda *loda, CDR_Context_Table table)
{

    int version = context->version;
    if (version >= CDR_VER_500)
    {
        CDR_Context_Otlt otlt = context->root->doc.otlt;

        int outline_id = cdr_read_uint(table.data, 4);

        for (int i = 0; i < otlt.outl_count; i++)
        {

            if (otlt.outl[i].id == outline_id)
            {
                // printf("otlt.outl[i].id %d outline_id %d\n", otlt.outl[i].id, outline_id);
                if (loda->shape_type == CDR_LODA_RECT)
                {
                    loda->data.rect.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_ELLIPSE)
                {
                    loda->data.ellipse.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_CURVE)
                {
                    loda->data.curve.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_TEXT)
                {
                    loda->data.text.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_TEXT)
                {
                    loda->data.text.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_BITMAP)
                {
                    loda->data.bitmap.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_TABLE)
                {
                    loda->data.table.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_POLYGON)
                {
                    loda->data.polygon.outline_id = outline_id;
                }
                else if (loda->shape_type == CDR_LODA_COMMON_SHAPE)
                {
                    loda->data.common_shape.outline_id = outline_id;
                }
                return 1;
            }
            else
            {
                continue;
            }
        }
    }

    return 0;
}

int cdr_parse_chunk_loda_init_table(CDR_Context *context, CDR_Context_Loda *loda, CDR_Riff_Node *node)
{
    return 0;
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

        // printf("loda->table_count %d loda->table_offset %d loda->table_size %d\n", loda->table_count, loda->table_offset, loda->table_size);
        loda->tables = calloc(loda->table_count + 1, sizeof(CDR_Context_Table));
        size_t table_count = 0;

        for (int i = 0; i < loda->table_size - loda->table_offset; i += 4)
        {
            loda->tables[table_count].offset = cdr_read_uint(ptr + loda->table_offset + i, 4);
            table_count++;
        }
        for (int i = 0; i < loda->table_count; i++)
        {
            loda->tables[i].size = loda->tables[i + 1].offset - loda->tables[i].offset;
            loda->tables[i].data = ptr + loda->tables[i].offset;
            loda->tables[i].type = cdr_read_uint(ptr + loda->table_size + ((loda->table_count - i - 1) * 4), 4);
            // printf("loda->tables[i].type %d offset %ld size %ld\n", loda->tables[i].type, loda->tables[i].offset, loda->tables[i].size);
        }

        pos += loda->table_size - loda->table_offset;

        int has_fill_id = 0, has_outline_id = 0;
        switch (loda->shape_type)
        {
        case CDR_LODA_ELLIPSE:
            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                // ---- Geometry (Ellipse) ----
                if (type == 30) // Geometry Ellipse Type 30
                {
                    // printf("CDR_Context_Loda_Geometry_Ellipse type %d\n", type);
                    memcpy(&loda->data.ellipse.geometry, tdata, sizeof(CDR_Context_Loda_Geometry_Ellipse));
                    continue;
                }

                // ---- JSON styles ----
                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Ellipse type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_POLYGON:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 11000) //  Setting Polygon Type 11000
                {
                    // printf("CDR_Context_Loda_Setting_Polygon type %d\n", type);

                    if (version < 1300)
                    {
                        loda->data.polygon.setting.sides_count = cdr_read_uint(tdata + 4, 4);

                        loda->data.polygon.setting.sharpness = 0;
                        loda->data.polygon.setting.scale_x = cdr_read_double(tdata + 16);
                        loda->data.polygon.setting.scale_y = cdr_read_double(tdata + 24);
                    }
                    else
                    {
                        memcpy(&loda->data.polygon.setting, tdata, sizeof(CDR_Context_Loda_Setting_Polygon));
                    }
                    continue;
                }

                if (type == 30) // Geometry Polygon Type 30
                {
                    uint32_t node_count;
                    int node_count_size;
                    if (version < 1400)
                    {
                        node_count_size = 2;
                    }
                    else
                    {
                        node_count_size = 4;
                    }
                    node_count = cdr_read_uint(tdata, node_count_size);
                    // printf("CDR_Context_Loda_Geometry_Polygon node_count %d\n", node_count);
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

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Polygon type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;
        case CDR_LODA_RECT:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 30)
                {
                    if (version > CDR_VER_1400)
                    {
                        memcpy(&loda->data.rect.geometry,
                               tdata, sizeof(CDR_Context_Loda_Geometry_Rect));
                    }
                    else if (version <= CDR_VER_1400 && version >= CDR_VER_900)
                    {
                        loda->data.rect.geometry.width = cdr_read_uint(tdata, 4);
                        loda->data.rect.geometry.height = cdr_read_uint(tdata + 4, 4);
                        loda->data.rect.geometry.corneradius1 = cdr_read_uint(tdata + 8, 4);
                        loda->data.rect.geometry.corneradius2 = cdr_read_uint(tdata + 12, 4);
                        loda->data.rect.geometry.corneradius3 = cdr_read_uint(tdata + 16, 4);
                        loda->data.rect.geometry.corneradius4 = cdr_read_uint(tdata + 20, 4);
                    }
                    else if (version <= CDR_VER_800)
                    {
                        loda->data.rect.geometry.width = cdr_read_uint(tdata, 4);
                        loda->data.rect.geometry.height = cdr_read_uint(tdata + 4, 4);
                        loda->data.rect.geometry.corneradius1 = cdr_read_uint(tdata + 8, 4);
                        loda->data.rect.geometry.corneradius2 = loda->data.rect.geometry.corneradius1;
                        loda->data.rect.geometry.corneradius3 = loda->data.rect.geometry.corneradius1;
                        loda->data.rect.geometry.corneradius4 = loda->data.rect.geometry.corneradius1;
                    }

                    continue;
                }

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Polygon type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_CURVE:

            for (int i = 0; i < loda->table_count; i++)
            {
                uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 30) // Geometry Curve Type 30
                {
                    uint32_t node_count = cdr_read_uint(tdata, 4);
                    // printf("CDR_Context_Loda_Geometry_Curve type %d\n", type);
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

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_TEXT:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }
                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Polygon type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }

                if (loda->tables[i].size + loda->tables[i + 1].size + loda->tables[i + 2].size == 20)
                {
                    // printf("CDR_Context_Loda_Setting_Text type %d\n", type);
                    memcpy(&loda->data.text.setting, tdata, sizeof(CDR_Context_Loda_Setting_Text));
                }
            }

            break;

        case CDR_LODA_TABLE:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Polygon type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_BITMAP:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                CDR_Context_Table_Type type = loda->tables[i].type;

                // printf("CDR_Context_Loda Bitmap  offset %ld type %d\n", loda->tables[i].offset, type);

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 30)
                {

                    memcpy(&loda->data.bitmap.setting, tdata, sizeof(CDR_Context_Loda_Setting_Bitmap));
                    // printf("loda->data.bitmap.setting.id %d\n",loda->data.bitmap.setting.id);
                    // const int geo_pos = version < CDR_VER_900 ? 64 : 72;  // 8v . 64 , 7v . 70 , 9v . 72,
                    // uint32_t node_count = cdr_read_uint(tdata + geo_pos, 4);
                    // printf("CDR_Context_Loda_Setting_Bitmap  node_count %d\n", node_count);

                    // loda->data.bitmap.geometry.point_count = node_count;

                    // const uint8_t *coord_ptr = tdata + 4 + geo_pos;
                    // const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    // loda->data.bitmap.geometry.points = malloc(sizeof(CDR_Context_Point) * node_count);

                    // for (uint32_t n = 0; n < node_count; n++)
                    // {
                    //     int32_t x = cdr_read_uint(coord_ptr, 4);
                    //     int32_t y = cdr_read_uint(coord_ptr + 4, 4);

                    //     coord_ptr += 8;

                    //     loda->data.bitmap.geometry.points[n].x = x;
                    //     loda->data.bitmap.geometry.points[n].y = y;
                    //     loda->data.bitmap.geometry.points[n].type = flag_ptr[n];
                    // }

                    continue;
                }

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Polygon type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;

        case CDR_LODA_COMMON_SHAPE:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 30)
                {
                    // printf("CDR_Context_Loda_Geometry_common_shape type %d\n", type);

                    CDR_Context_Loda_Geometry_Common_Shape *g = &loda->data.common_shape.geometry;

                    if (tsize < 24)
                        return -1;

                    g->id = cdr_read_uint(tdata, 4);
                    g->point_count = cdr_read_uint(tdata + 4, 2);
                    g->handle_count = cdr_read_uint(tdata + 6, 2);

                    uint32_t total = g->point_count + g->handle_count;

                    const uint8_t *coord_ptr = tdata + 24;
                    const uint8_t *flag_ptr = coord_ptr + (size_t)total * 8; // بعد از دستگیره‌ها

                    if ((size_t)(flag_ptr - tdata) + g->point_count > tsize)
                        return -1;

                    g->points = malloc(sizeof(CDR_Context_Point) * total);
                    if (!g->points)
                        return -1;

                    for (uint32_t n = 0; n < total; n++)
                    {
                        g->points[n].x = (int32_t)cdr_read_uint(coord_ptr, 4);
                        g->points[n].y = (int32_t)cdr_read_uint(coord_ptr + 4, 4);
                        g->points[n].type = (n < g->point_count) ? flag_ptr[n] : 0;
                        coord_ptr += 8;
                    }

                    // پایان مسیر: اولین نقطه (بعد از نقطهٔ اول) با فلگ بستن 0x08
                    g->path_count = g->point_count;
                    for (uint32_t n = 1; n < g->point_count; n++)
                    {
                        if (g->points[n].type & 0x08)
                        {
                            g->path_count = n + 1;
                            break;
                        }
                    }
                }

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {
                    // printf("json Polygon type %d\n", type);

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

            break;
        default:
            break;
        }
    }

    else if (version < CDR_VER_600 && version >= CDR_VER_300) // 5 .. 3
    {

        int size = cdr_read_uint(ptr + pos, 2);
        pos += 2;
        loda->table_count = cdr_read_uint(ptr + pos, 2);
        pos += 2;
        loda->table_offset = cdr_read_uint(ptr + pos, 2);
        pos += 2;
        loda->table_size = cdr_read_uint(ptr + pos, 2);
        pos += 2;
        loda->shape_type = cdr_read_uint(ptr + pos, 2);
        pos += 2;

        loda->tables = calloc(loda->table_count + 1, sizeof(CDR_Context_Table));
        size_t table_count = 0;

        for (int i = 0; i < loda->table_size - loda->table_offset; i += 2)
        {
            loda->tables[table_count].offset = cdr_read_uint(ptr + pos + i, 2);
            table_count++;
        }

        for (int i = 0; i < loda->table_count; i++)
        {
            loda->tables[i].size = loda->tables[i + 1].offset - loda->tables[i].offset;
            loda->tables[i].data = ptr + loda->tables[i].offset;
            loda->tables[i].type = cdr_read_uint(ptr + loda->table_size + ((loda->table_count - i - 1) * 2), 2);
            // printf("loda->tables[i].type %d offset %d\n", loda->tables[i].type, loda->table_size + ((loda->table_count - i - 1) * 2));
        }

        switch (loda->shape_type)
        {
        case CDR_LODA_ELLIPSE:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                // ---- Geometry (Ellipse) ----
                if (type == 30)
                {

                    loda->data.ellipse.geometry.width = cdr_read_int(tdata, 2);
                    loda->data.ellipse.geometry.height = cdr_read_int(tdata + 2, 2);
                    loda->data.ellipse.geometry.start_angle = cdr_read_int(tdata + 4, 2);
                    loda->data.ellipse.geometry.end_angle = cdr_read_int(tdata + 6, 2);

                    continue;
                }
            }
            break;

        case CDR_LODA_RECT:

            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                // ---- Geometry (Ellipse) ----
                if (type == 30)
                {

                    loda->data.rect.geometry.width = cdr_read_int(tdata, 2);
                    loda->data.rect.geometry.height = cdr_read_int(tdata + 2, 2);
                    const CDR_Context_Loda_Geometry_Rect *g = &loda->data.rect.geometry;

                    continue;
                }
            }
            break;

        case CDR_LODA_CURVE:

            for (int i = 0; i < loda->table_count; i++)
            {
                uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;
                CDR_Context_Table_Type type = loda->tables[i].type;

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 30) // Geometry Curve Type 30
                {
                    uint32_t node_count = cdr_read_uint(tdata, 4);
                    // printf("CDR_Context_Loda_Geometry_Curve type %d\n", type);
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

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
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
            for (int i = 0; i < loda->table_count; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                CDR_Context_Table_Type type = loda->tables[i].type;

                // printf("CDR_Context_Loda Bitmap  offset %ld type %d\n", loda->tables[i].offset, type);

                if (type == CDR_CCONTEXT_TABLE_FILL)
                {
                    cdr_parse_chunk_loda_fill_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == CDR_CCONTEXT_TABLE_OUTLINE)
                {
                    cdr_parse_chunk_loda_outline_id(context, loda, loda->tables[i]);
                    continue;
                }

                if (type == 30)
                {

                    loda->data.bitmap.setting.display_width = cdr_read_int(tdata, 2);
                    loda->data.bitmap.setting.display_height = cdr_read_int(tdata + 2, 2);

                    loda->data.bitmap.setting.pixel_width = cdr_read_int(tdata + 8, 2);
                    loda->data.bitmap.setting.pixel_height = cdr_read_int(tdata + 10, 2);
                    loda->data.bitmap.setting.id = cdr_read_int(tdata + 12, 2);
                    // printf("loda->data.bitmap.setting.id %d\n",loda->data.bitmap.setting.id);

                    continue;
                }

                if (type == CDR_CONTEXT_TABLE_JSON_STYLE) // JSON styles Type 201
                {

                    cdr_parse_json_style(context, loda, tsize, tdata);
                    continue;
                }
            }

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