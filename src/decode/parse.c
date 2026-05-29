
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#include "utils.h"
#include "zip.h"
#include "cdr.h"
#include "codec.h"
#include "xml.h"
#include "json.h"

#define ISJSON(p) (*p == '{' || *p == '[')

static void parse_iso8601(const char *src, CDR_Time *out)
{
    memset(out, 0, sizeof(CDR_Time));
    strptime(src, "%Y-%m-%dT%H:%M:%SZ", out);
    out->tm_year += 1900;
    out->tm_mon += 1;
}

static inline const char *xml_local_name(const char *name)
{
    const char *c = strchr(name, ':');
    return c ? c + 1 : name;
}

static inline int xml_name_is(CDR_XML_Node *node, const char *name)
{
    if (!node || !node->name || !name)
        return 0;

    const char *local = xml_local_name(node->name);

    return strcmp(local, name) == 0;
}

static void parse_metadata_tag(CDR_XML_Node *n, CDR *cdr)
{
    const char *txt = cdr_xml_node_text(n); // returns node->content or NULL
    if (!txt)
        return;

    if (xml_name_is(n, "CreateDate"))
    {
        parse_iso8601((char *)txt, &cdr->create_date);
        cdr->has_create_date = true;
    }
    else if (xml_name_is(n, "ModifyDate"))
    {
        parse_iso8601((char *)txt, &cdr->modify_date);
        cdr->has_modify_date = true;
    }
    else if (xml_name_is(n, "LastAuthor"))
    {
        cdr->author = strdup((char *)txt);
        cdr->has_author = true;
    }
    else if (xml_name_is(n, "CoreVersion"))
    {
        cdr->version = atoi((char *)txt);
    }
    else if (xml_name_is(n, "NumPages"))
    {
        // cdr->page_count = atoi((char *)txt);
    }
    else if (xml_name_is(n, "PageWidth"))
    {
        cdr->width = atoi((char *)txt);
    }
    else if (xml_name_is(n, "PageHeight"))
    {
        cdr->height = atoi((char *)txt);
    }
}

static void traverse_xml(CDR_XML_Node *node, CDR *cdr)
{
    for (CDR_XML_Node *n = node; n; n = n->next)
    {
        parse_metadata_tag(n, cdr); // always an element in miniXML

        if (n->children)
            traverse_xml(n->children, cdr);
    }
}

int cdr_read_xml(CDR *cdr, CDR_Buffer xml_file, const char *name)
{
    // xml_file.data MUST be null‑terminated or we must copy and append '\0'
    char *buffer = NULL;

    // Safety: ensure zero termination
    buffer = malloc(xml_file.size + 1);
    if (!buffer)
        return -1;

    memcpy(buffer, xml_file.data, xml_file.size);
    buffer[xml_file.size] = '\0';

    // printf("name: %s %d\n",name, xml_file.size);
    // Parse XML using our mini parser
    CDR_XML_Parser *xml = cdr_xml_parse(buffer);
    free(buffer);

    if (!xml)
        return -1;

    // Traverse the tree
    traverse_xml(xml->root, cdr);

    // Cleanup
    // xml_free(xml);
    return 0;
}

int cdr_parse(CDR *cdr)
{
    CDR_Zip_Archive *archive = &cdr->codec->archive;

    for (size_t i = 0; i < archive->num_entries; i++)
    {
        const char *name = cdr_zip_get_name(archive, i);

        if (!name)
            continue;

        if (!strstr(name, ".xml"))
            continue;

        if (!strstr(name, "metadata.xml"))
            continue;

        CDR_Buffer xml_file;
        if (cdr_zip_read_file(archive, name, &xml_file) != 0)
            return -1;

        cdr_read_xml(cdr, xml_file, name);

        free(xml_file.data);
        break;
    }

    return 0;
}

int cdr_parse_chuck_mcfg(CDR_Codec *codec, CDR_Layout_Mcfg *mcfg, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_3)
    {

        uint32_t file_id = cdr_read_int(ptr + 0, 4);
        uint32_t size = cdr_read_int(ptr + 4, 4);
        uint32_t offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->files[file_id].raw.data + offset;
        mcfg->width = cdr_read_int(ptr + 12, 4);
        mcfg->height = cdr_read_int(ptr + 16, 4);
    }

    else if(current_gen == CDR_FORMAT_GEN_1)
    {
        mcfg->width = cdr_read_int(ptr  , 2);
        mcfg->height = cdr_read_int(ptr + 2, 2);
    }
}

int cdr_parse_chuck_bbox(CDR_Codec *codec, CDR_Layout_Bbox *bbox, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_3)
    {

        bbox->data_file_id = cdr_read_int(ptr + 0, 4);
        bbox->data_size = cdr_read_int(ptr + 4, 4);
        bbox->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->files[bbox->data_file_id].raw.data + bbox->data_offset;
    }

    int32_t raw_x1 = (int32_t)cdr_read_int(ptr + 0, 4);
    int32_t raw_y1 = (int32_t)cdr_read_int(ptr + 4, 4);
    int32_t raw_x2 = (int32_t)cdr_read_int(ptr + 8, 4);
    int32_t raw_y2 = (int32_t)cdr_read_int(ptr + 12, 4);

    // convert to double with scale
    double x1 = raw_x1 / 100000.0;
    double y1 = raw_y1 / 100000.0;
    double x2 = raw_x2 / 100000.0;
    double y2 = raw_y2 / 100000.0;

    // normalized bbox (correct)
    bbox->xmin = (x1 < x2) ? x1 : x2;
    bbox->xmax = (x1 > x2) ? x1 : x2;
    bbox->ymin = (y1 < y2) ? y1 : y2;
    bbox->ymax = (y1 > y2) ? y1 : y2;

    double width = bbox->xmax - bbox->xmin;
    double height = bbox->ymax - bbox->ymin;
}

int cdr_parse_chuck_obbx(CDR_Codec *codec, CDR_Layout_OBBX *obbx, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_3)
    {
        obbx->data_file_id = cdr_read_int(ptr + 0, 4);
        obbx->data_size = cdr_read_int(ptr + 4, 4);
        obbx->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->files[obbx->data_file_id].raw.data + obbx->data_offset;
    }

    int32_t raw_cx = cdr_read_int(ptr + 0, 4);
    int32_t raw_cy = cdr_read_int(ptr + 4, 4);
    int32_t raw_w = cdr_read_int(ptr + 8, 4);
    int32_t raw_h = cdr_read_int(ptr + 12, 4);
    int32_t raw_angle = cdr_read_int(ptr + 16, 4);

    double cx = raw_cx / 100000.0;
    double cy = raw_cy / 100000.0;
    double w = raw_w / 100000.0;
    double h = raw_h / 100000.0;
    double angle = raw_angle / 100000.0;

    obbx->xmin = cx - (w / 2);
    obbx->ymin = cy - (h / 2);
    obbx->xmax = cx + (w / 2);
    obbx->ymax = cy + (h / 2);

    obbx->param1 = cdr_read_int(ptr + 20, 4);
    obbx->param2 = cdr_read_int(ptr + 24, 4);
    obbx->param3 = cdr_read_int(ptr + 28, 4);
    obbx->param4 = cdr_read_int(ptr + 32, 4);

    return 0;
}

int cdr_parse_chuck_spid(CDR_Codec *codec, CDR_Layout_Spid *spid, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_3)
    {
        spid->data_file_id = cdr_read_int(ptr + 0, 4);
        spid->data_size = cdr_read_int(ptr + 4, 4);
        spid->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->files[spid->data_file_id].raw.data + spid->data_offset;
    }

    memcpy(spid->guid, ptr, 16);

    return 0;
}

int cdr_parse_chuck_loda(CDR_Codec *codec, CDR_Layout_Loda *loda, uint8_t *ptr)
{

    int pos = 0;

    if (current_gen == CDR_FORMAT_GEN_3)
    {
        loda->data_file_id = cdr_read_int(ptr + 0, 4);
        loda->data_size = cdr_read_int(ptr + 4, 4);
        loda->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->files[loda->data_file_id].raw.data + loda->data_offset;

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

        loda->tables = calloc(loda->table_count + 1, sizeof(CDR_Codec_Table));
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

        printf("\n\n");
        switch (loda->shape_type)
        {
        case CDR_LODA_ELLIPSE_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                // ---- Geometry (Ellipse) ----
                if (tsize == sizeof(CDR_Layout_Loda_Geometry_Ellipse_v3))
                {
                    memcpy(&loda->data.ellipse.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Ellipse_v3));
                    continue;
                }

                // ---- JSON styles ----
                // skip whitespace

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    const uint8_t *p2 = tdata + 4;
                    uint32_t num1 = cdr_read_int(p2, 4);
                    if (num1 == tsize - 8)
                    {
                        // allocate buffer inside ellipse struct
                        loda->data.ellipse.styles = malloc(tsize + 1);

                        memcpy(loda->data.ellipse.styles, tdata + 8, tsize - 8);
                        loda->data.ellipse.styles[tsize] = 0; // null terminate

                        loda->data.ellipse.styles_size = tsize;
                    }

                    continue;
                }
            }

            break;

        case CDR_LODA_POLYGON_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (tsize == sizeof(CDR_Layout_Loda_Setting_Polygon_v3))
                {
                    memcpy(&loda->data.polygon.setting,
                           tdata,
                           sizeof(CDR_Layout_Loda_Setting_Polygon_v3));
                    continue;
                }

                if (tsize == (sizeof(CDR_Layout_Loda_Geometry_Polygon_v3) - 1))
                {
                    memcpy(&loda->data.polygon.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Polygon_v3));
                    continue;
                }

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside polygon struct
                    loda->data.polygon.styles = malloc(tsize + 1);
                    memcpy(loda->data.polygon.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.polygon.styles[tsize] = 0; // null terminate

                    loda->data.polygon.styles_size = tsize;

                    continue;
                }
            }

            break;
        case CDR_LODA_RECT_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (tsize == sizeof(CDR_Layout_Loda_Geometry_Rect_v3))
                {
                    memcpy(&loda->data.rect.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Rect_v3));
                    continue;
                }

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside rect struct
                    loda->data.rect.styles = malloc(tsize + 1);
                    memcpy(loda->data.rect.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.rect.styles[tsize] = 0; // null terminate

                    loda->data.rect.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_CURVE_v3:
        {
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                uint32_t node_count = cdr_read_int(tdata, 4);

                if (node_count * 8 + node_count + 4 == tsize)
                {
                    loda->data.curve.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.curve.geometry.points = malloc(sizeof(CDR_Point_v3) * node_count);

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
                    loda->data.curve.styles = malloc(tsize + 1);
                    memcpy(loda->data.curve.styles, tdata + 8, tsize - 8);
                    loda->data.curve.styles[tsize - 8] = 0;

                    loda->data.curve.styles_size = tsize - 8;
                    continue;
                }
            }
        }
        break;

        case CDR_LODA_TEXT_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside text struct
                    loda->data.text.styles = malloc(tsize + 1);
                    memcpy(loda->data.text.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.text.styles[tsize] = 0; // null terminate

                    loda->data.text.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_TABLE_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside table struct
                    loda->data.table.styles = malloc(tsize + 1);
                    memcpy(loda->data.table.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.table.styles[tsize] = 0; // null terminate

                    loda->data.table.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_BITMAP_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;
                if (tsize == 125)
                {
                    memcpy(&loda->data.bitmap.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Bitmap_v3));
                    continue;
                }
                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside table struct
                    loda->data.bitmap.styles = malloc(tsize + 1);
                    memcpy(loda->data.bitmap.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.bitmap.styles[tsize] = 0; // null terminate

                    loda->data.bitmap.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_COMMON_SHAPE_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside common_shape struct
                    loda->data.common_shape.styles = malloc(tsize + 1);
                    memcpy(loda->data.common_shape.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.common_shape.styles[tsize] = 0; // null terminate

                    loda->data.common_shape.styles_size = tsize;
                    continue;
                }
            }

            break;
        default:
            break;
        }

        // printf("\n\n");
        // for (int i = 0; i < loda->table_count - 1; i++)
        // {

        //     printf("loda table %d offset %ld size %ld\n", i, loda->tables[i].offset, loda->tables[i].size);

        //     for (int j = 0; j < loda->tables[i].size; j += 4)
        //     {
        //         int tablevalue = cdr_read_int(ptr + loda->tables[i].offset + j, 4);
        //         printf("  %d  %.2f\n", tablevalue, ((double)tablevalue / 100000));
        //     }
        // }
    }

    else if (current_gen == CDR_FORMAT_GEN_2)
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

        loda->tables = calloc(loda->table_count + 1, sizeof(CDR_Codec_Table));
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

        printf("\n\n");
        switch (loda->shape_type)
        {
        case CDR_LODA_ELLIPSE_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                // ---- Geometry (Ellipse) ----
                if (tsize == sizeof(CDR_Layout_Loda_Geometry_Ellipse_v3))
                {
                    memcpy(&loda->data.ellipse.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Ellipse_v3));
                    continue;
                }

                // ---- JSON styles ----
                // skip whitespace

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    const uint8_t *p2 = tdata + 4;
                    uint32_t num1 = cdr_read_int(p2, 4);
                    if (num1 == tsize - 8)
                    {
                        // allocate buffer inside ellipse struct
                        loda->data.ellipse.styles = malloc(tsize + 1);

                        memcpy(loda->data.ellipse.styles, tdata + 8, tsize - 8);
                        loda->data.ellipse.styles[tsize] = 0; // null terminate

                        loda->data.ellipse.styles_size = tsize;
                    }

                    continue;
                }
            }

            break;

        case CDR_LODA_POLYGON_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (tsize == sizeof(CDR_Layout_Loda_Setting_Polygon_v3))
                {
                    memcpy(&loda->data.polygon.setting,
                           tdata,
                           sizeof(CDR_Layout_Loda_Setting_Polygon_v3));
                    continue;
                }

                if (tsize == (sizeof(CDR_Layout_Loda_Geometry_Polygon_v3) - 1))
                {
                    memcpy(&loda->data.polygon.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Polygon_v3));
                    continue;
                }

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside polygon struct
                    loda->data.polygon.styles = malloc(tsize + 1);
                    memcpy(loda->data.polygon.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.polygon.styles[tsize] = 0; // null terminate

                    loda->data.polygon.styles_size = tsize;

                    continue;
                }
            }

            break;
        case CDR_LODA_RECT_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                if (tsize == sizeof(CDR_Layout_Loda_Geometry_Rect_v3))
                {
                    memcpy(&loda->data.rect.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Rect_v3));
                    continue;
                }

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside rect struct
                    loda->data.rect.styles = malloc(tsize + 1);
                    memcpy(loda->data.rect.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.rect.styles[tsize] = 0; // null terminate

                    loda->data.rect.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_CURVE_v3:
        {
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                uint32_t node_count = cdr_read_int(tdata, 4);

                if (node_count * 8 + node_count + 4 == tsize)
                {
                    loda->data.curve.geometry.point_count = node_count;

                    const uint8_t *coord_ptr = tdata + 4;
                    const uint8_t *flag_ptr = coord_ptr + node_count * 8;

                    loda->data.curve.geometry.points = malloc(sizeof(CDR_Point_v3) * node_count);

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
                    loda->data.curve.styles = malloc(tsize + 1);
                    memcpy(loda->data.curve.styles, tdata + 8, tsize - 8);
                    loda->data.curve.styles[tsize - 8] = 0;

                    loda->data.curve.styles_size = tsize - 8;
                    continue;
                }
            }
        }
        break;

        case CDR_LODA_TEXT_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside text struct
                    loda->data.text.styles = malloc(tsize + 1);
                    memcpy(loda->data.text.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.text.styles[tsize] = 0; // null terminate

                    loda->data.text.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_TABLE_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside table struct
                    loda->data.table.styles = malloc(tsize + 1);
                    memcpy(loda->data.table.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.table.styles[tsize] = 0; // null terminate

                    loda->data.table.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_BITMAP_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;
                if (tsize == 125)
                {
                    memcpy(&loda->data.bitmap.geometry,
                           tdata,
                           sizeof(CDR_Layout_Loda_Geometry_Bitmap_v3));
                    continue;
                }
                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside table struct
                    loda->data.bitmap.styles = malloc(tsize + 1);
                    memcpy(loda->data.bitmap.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.bitmap.styles[tsize] = 0; // null terminate

                    loda->data.bitmap.styles_size = tsize;
                    continue;
                }
            }

            break;

        case CDR_LODA_COMMON_SHAPE_v3:
            for (int i = 0; i < loda->table_count - 1; i++)
            {
                const uint32_t tsize = loda->tables[i].size;
                const uint8_t *tdata = loda->tables[i].data;

                const uint8_t *p = tdata + 8;

                // check JSON
                if (ISJSON(p))
                {
                    // allocate buffer inside common_shape struct
                    loda->data.common_shape.styles = malloc(tsize + 1);
                    memcpy(loda->data.common_shape.styles, tdata + 8, tsize - 8 - 1);
                    loda->data.common_shape.styles[tsize] = 0; // null terminate

                    loda->data.common_shape.styles_size = tsize;
                    continue;
                }
            }

            break;
        default:
            break;
        }

        printf("\n\n");
        for (int i = 0; i < loda->table_count - 1; i++)
        {

            printf("loda table %d offset %ld size %ld\n", i, loda->tables[i].offset, loda->tables[i].size);

            for (int j = 0; j < loda->tables[i].size; j += 4)
            {
                int tablevalue = cdr_read_int(ptr + loda->tables[i].offset + j, 4);
                printf("  %d  %.2f\n", tablevalue, ((double)tablevalue / 100000));
            }
        }
    }

    else if (current_gen == CDR_FORMAT_GEN_1)
    {
        pos += 2;
        pos += 2;
        pos += 2;
        pos += 2;
        loda->shape_type = cdr_read_int(ptr + pos, 2);
    }

    // printf("\n\n");
    // printf("%d\n", loda->size);
    // printf("\n\n");
    // for (int i = 0; i < loda->size; i += 4)
    // {
    //     // printf("%d\n", i);
    //     int value = cdr_read_int(ptr + i, 4);
    //     printf("  %d \n", value);
    // }
    // printf("\n\n");
    // for (int i = 0; i < loda->size; i += 2)
    // {
    //     // printf("%d\n", i);
    //     int value = cdr_read_int(ptr + i, 2);
    //     printf("  %d \n", value);
    // }

    // printf("\n\n");

    return 0;
}

int cdr_parse_chuck_ftil(CDR_Codec *codec, CDR_Layout_Ftil *ftil, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_3)
    {
        ftil->data_file_id = cdr_read_int(ptr + 0, 4);
        ftil->data_size = cdr_read_int(ptr + 4, 4);
        ftil->data_offset = cdr_read_int(ptr + 8, 4);
        ptr = codec->files[ftil->data_file_id].raw.data + ftil->data_offset;
    }

    memcpy(&ftil->data, ptr, sizeof(CDR_Layout_Ftil_Data));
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

int cdr_parse_chuck_trfd(CDR_Codec *codec, CDR_Layout_Trfd *trfd, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_3)
    {
        trfd->data_file_id = cdr_read_int(ptr + 0, 4);
        trfd->data_size = cdr_read_int(ptr + 4, 4);
        trfd->data_offset = cdr_read_int(ptr + 8, 4);

        ptr = codec->files[trfd->data_file_id].raw.data + trfd->data_offset;
    }

    memcpy(&trfd->data, ptr, sizeof(CDR_Layout_Trfd_Data));

    return 0;
}

int cdr_parse_chuck_txsm(CDR_Codec *codec, CDR_Layout_Txsm *txsm, uint8_t *ptr)
{
    if (current_gen == CDR_FORMAT_GEN_3)
    {
        txsm->data_file_id = cdr_read_int(ptr + 0, 4);
        txsm->data_size = cdr_read_int(ptr + 4, 4);
        txsm->data_offset = cdr_read_int(ptr + 8, 4);

        ptr = codec->files[txsm->data_file_id].raw.data + txsm->data_offset;
    }

    if (codec->ctx->current_shape_type == CDR_LODA_TEXT_v3)
    {
        int json_offset = 119;
        uint32_t json_size = cdr_read_int(ptr + json_offset, 4);
        // printf("json_size %d \n", json_size);
        // txsm->string = ptr + json_offset + 4;
        txsm->string = malloc(json_size + 1);
        memcpy(txsm->string, ptr + json_offset + 4, json_size);
        txsm->string[json_size] = 0; // null terminate

        txsm->string_size = json_size;
        // printf("%d \n", json_offset + 4 + json_size);
        uint32_t text_size = cdr_read_int(ptr + json_offset + 4 + json_size + 48, 4);
        // printf("text_size %d\n", text_size);
        txsm->text = ptr + json_offset + 4 + json_size + 48 + (text_size * 8 + 8);
        // printf("%c \n",txsm->text[0]);
    }

    return 0;
}

int cdr_parse_chuck_txtj(CDR_Codec *codec, CDR_Layout_Txtj *txtj, uint8_t *ptr)
{

    if (current_gen == CDR_FORMAT_GEN_3)
    {
        txtj->data_file_id = cdr_read_int(ptr + 0, 4);
        txtj->data_size = cdr_read_int(ptr + 4, 4);
        txtj->data_offset = cdr_read_int(ptr + 8, 4);

        ptr = codec->files[txtj->data_file_id].raw.data + txtj->data_offset;
    }
    return 0;
}