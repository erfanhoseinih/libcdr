#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "decode.h"
#include "utils.h"
#include "tokens.h"
#include "codec.h"


const char *cdr_get_filename_from_path(const char *path)
{
    if (!path)
        return NULL;

    const char *slash1 = strrchr(path, '/');
    const char *slash2 = strrchr(path, '\\');

    const char *p = slash1;
    if (slash2 && (!p || slash2 > p))
        p = slash2;

    return p ? p + 1 : path;
}

uint32_t cdr_read_int(const unsigned char *buf, int size)
{
    uint32_t value = 0;

    for (int i = 0; i < size; i++)
    {
        value |= ((uint32_t)buf[i]) << (8 * i);
    }

    return value;
}

double cdr_read_double(const unsigned char *buf)
{
    double value;
    memcpy(&value, buf, 8);
    return value;
}

static void print_indent(int depth)
{
    for (int i = 0; i < depth * 2; i++)
        printf(" ");
}

void print_guid(uint8_t *guid)
{
    printf("%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x\n",
           guid[0], guid[1], guid[2], guid[3],
           guid[4], guid[5],
           guid[6], guid[7],
           guid[8], guid[9],
           guid[10], guid[11], guid[12], guid[13], guid[14], guid[15]);
}

void cdr_print_riff_list(CDR_Riff_Node *list, CDR_Format_Generation gen, int depth)
{
    const char *color = cdr_token_color(list->token);
    switch (list->token)
    {

    case CDR_TOKEN_CDR:
        printf("%s%.4s: type=%.4s (size=%u offset=%ld) \n%s", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_CMPR:
        printf("%s%.4s: cmpr (compressed) (size=%u offset=%ld)%s\n", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_STLT:
        printf("%s%.4s: stlt (styles) (size=%u offset=%ld)%s\n", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_INFO:
        printf("%s%.4s: info (size=%u offset=%ld)\n%s", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OBJ:
        printf("%s%.4s: %.4s (size=%u offset=%ld)%s \n", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;

    default:
        printf("%s%.4s: %.4s (size=%u offset=%ld)%s \n", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;
    }
}

void cdr_print_riff_chunk_data(CDR_Riff_Node *chunk, CDR_Format_Generation gen)
{

    int values_len = chunk->size < 4 ? 1 : chunk->size / 4;
    uint32_t *values = calloc(values_len, sizeof(uint32_t));

    for (int i = 0; i < values_len; i++)
    {
        values[i] = cdr_read_int(chunk->data + i * 4, 4);
    }

    uint32_t size = chunk->size;
    uint32_t offset = chunk->offset;

    // char **tags = calloc(3, sizeof(char *));
    // // tags[0] = "file_id";
    // // tags[1] = "size_object";
    // // tags[2] = "offset_object";

    // tags[0] = "value1";
    // tags[1] = "value2";
    // tags[2] = "value3";
    if (gen == CDR_FORMAT_GEN_3)
    {
        printf("file_id=%d size_object=%d offset_object=%d value4=%d", values[0], values[1], values[2], values[3]);
    }
    else
    {
        // printf("value1=%d value2=%d value3=%d value4=%d", values[0], values[1], values[2], values[3]);
    }

    free(values);
}

void cdr_print_riff_chunk(CDR_Riff_Node *chunk, CDR_Format_Generation gen)
{
    CDR_TokenType token = chunk->token;

    const char *color = cdr_token_color(token);

    uint32_t size = chunk->size;
    uint32_t offset = chunk->offset;
    char *id = chunk->id;

    switch (token)
    {
    case CDR_TOKEN_LODA:
        printf("%sCHUNK: loda (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;
    case CDR_TOKEN_VRSN:
        printf("%sCHUNK: vrsn (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_DISP:
        printf("%sCHUNK: DISP (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_SPID:
        printf("%sCHUNK: spid (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_SUMI:
        printf("%sCHUNK: sumi (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FLGS:
        printf("%sCHUNK: flgs (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_BBOX:
        printf("%sCHUNK: bbox (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OBBX:
        printf("%sCHUNK: obbx (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_USDN:
        printf("%sCHUNK: usdn (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_TRFD:
        printf("%sCHUNK: trfd (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FTIL:
        printf("%sCHUNK: ftil (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_MCFG:
        printf("%sCHUNK: mcfg (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_PREF:
        printf("%sCHUNK: pref (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_PTRT:
        printf("%sCHUNK: ptrt (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FILD:
        printf("%sCHUNK: fild (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OUTL:
        printf("%sCHUNK: outl (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_STLT:
        printf("%sCHUNK: stlt (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    default:
        printf("%sCHUNK: %.4s (size=%u offset=%d) ", color, id, size, offset);
        cdr_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;
    }
}

void cdr_riff_print_tree(CDR_Riff_Node *node, CDR_Format_Generation gen, int depth)
{
    while (node)
    {
        print_indent(depth);

        if (node->type == CDR_RIFF_NODE_LIST)
            cdr_print_riff_list(node, gen, depth);
        else
            cdr_print_riff_chunk(node, gen);

        if (node->children)
            cdr_riff_print_tree(node->children, gen, depth + 1);

        node = node->next;
    }
}

void cdr_print_riff(CDR_Riff *riff, CDR_Format_Generation gen)
{
    printf("RIFF Structure\n");
    printf("Buffer Size: %lu\n", riff->raw.size);

    cdr_riff_print_tree(riff->root, gen, 0);
}

void cdr_print_trfd(CDR_Layout_Trfd *trfd)
{
    double a = trfd->data.param10;
    double b = trfd->data.param11;
    double c = trfd->data.param13;
    double d = trfd->data.param14;

    double posX = trfd->data.param12;
    double posY = trfd->data.param15;

    // -----------------------------------------
    // 1) Scale
    // -----------------------------------------
    double sx = sqrt(a * a + b * b);
    double sy = sqrt(c * c + d * d);

    if (sx < 1e-9)
        sx = 0.0;
    if (sy < 1e-9)
        sy = 0.0;

    //  
    double norm_a = (sx != 0) ? (a / sx) : 1.0;
    double norm_b = (sx != 0) ? (b / sx) : 0.0;
    double norm_c = (sy != 0) ? (c / sy) : 0.0;
    double norm_d = (sy != 0) ? (d / sy) : 1.0;

    // -----------------------------------------
    // 2) Rotation
    // -----------------------------------------
    double angle_rad = atan2(norm_b, norm_a);
    double angle_deg = angle_rad * 180.0 / M_PI;

    // -----------------------------------------
    // 3) Flip
    // -----------------------------------------
    double cos_a = cos(-angle_rad);
    double sin_a = sin(-angle_rad);

    double pure_flip_x = norm_a * cos_a - norm_b * sin_a;
    double pure_flip_y = norm_c * sin_a + norm_d * cos_a;

    bool flipX = (pure_flip_x < 0);
    bool flipY = (pure_flip_y < 0);

    // -----------------------------------------
    // PRINT
    // -----------------------------------------

    printf("            Offset       : %u\n", trfd->data_offset);
    printf("            Size         : %u\n", trfd->data_size);

    printf("            Scale X      : %.6f (%.2f%%)\n", sx, sx * 100);
    printf("            Scale Y      : %.6f (%.2f%%)\n", sy, sy * 100);
    printf("            Rotation     : %.6f deg\n", angle_deg);

    printf("            Flip X       : %s\n", flipX ? "YES" : "NO");
    printf("            Flip Y       : %s\n", flipY ? "YES" : "NO");

    printf("            Position X   : %.6f\n", posX);
    printf("            Position Y   : %.6f\n", posY);

    printf("            Matrix       :");
    printf(" [ %.6f  %.6f ]\n", a, b);
    printf("                           [ %.6f  %.6f ]\n", c, d);

    printf("            Param1       : %u\n", trfd->data.param1);
    printf("            Param2       : %u\n", trfd->data.param2);
    printf("            Param3       : %u\n", trfd->data.param3);
    printf("            Param4       : %u\n", trfd->data.param4);
    printf("            Param5       : %u\n", trfd->data.param5);
    printf("            Param6       : %u\n", trfd->data.param6);
    printf("            Param7       : %u\n", trfd->data.param7);
    printf("            Param8       : %u\n", trfd->data.param8);
    printf("            Param9       : %f\n", trfd->data.param9);
    printf("            Param16      : %f\n", trfd->data.param16);

    printf("\n");
}

#include <stdio.h>

void cdr_print_node_type(unsigned char type)
{
    switch (type)
    {
    case CDR_NODE_START:
        printf("CDR_NODE_START (0x04)\n");
        break;

    case CDR_NODE_START_CLOSE_DIRECT:
        printf("CDR_NODE_START_CLOSE_DIRECT (0x0C)\n");
        break;

    case CDR_NODE_START_CLOSE_DUPLICATE:
        printf("CDR_NODE_START_CLOSE_DUPLICATE (0x0D)\n");
        break;

    case CDR_NODE_SMOOTH:
        printf("CDR_NODE_SMOOTH (0x44)\n");
        break;

    case CDR_NODE_END_CLOSE_DIRECT:
        printf("CDR_NODE_END_CLOSE_DIRECT (0x48)\n");
        break;

    case CDR_NODE_END_CLOSE_DUPLICATE:
        printf("CDR_NODE_END_CLOSE_DUPLICATE (0x49)\n");
        break;

    case CDR_NODE_ANCHOR_WITH_HANDLE:
        printf("CDR_NODE_ANCHOR_WITH_HANDLE (0x84)\n");
        break;

    case CDR_NODE_ANCHOR_WITH_HANDLE_DUP:
        printf("CDR_NODE_ANCHOR_WITH_HANDLE_DUP (0x85)\n");
        break;

    case CDR_NODE_CUSP_WITH_HANDLE:
        printf("CDR_NODE_CUSP_WITH_HANDLE (0x94)\n");
        break;

    case CDR_NODE_HANDLE:
        printf("CDR_NODE_HANDLE (0xC0)\n");
        break;

    case CDR_NODE_HANDLE_DUP:
        printf("CDR_NODE_HANDLE_DUP (0xC5)\n");
        break;

    default:
        printf("UNKNOWN NODE TYPE: 0x%02X\n", type);
        break;
    }
}

void cdr_print_info(CDR *cdr)
{
    printf("\n");
    printf("filename: %s\n", cdr->file->filename);
    printf("Path: %s\n", cdr->file->path);
    printf("Format: %s\n", cdr->codec->format == CDR_FORMAT_RIFF ? "RIFF" : "ZIP (xml , riff)");
    printf("Version: %d\n", cdr->version);
    if (cdr->has_create_date)
    {
        struct tm cd = cdr->create_date;
        printf("CreateDate: %d-%d-%dT%d:%d:%d\n", cd.tm_year, cd.tm_mon, cd.tm_mday, cd.tm_hour, cd.tm_min, cd.tm_sec);
    }
    if (cdr->has_modify_date)
    {
        struct tm md = cdr->modify_date;
        printf("ModifyDate: %d-%d-%dT%d:%d:%d\n", md.tm_year, md.tm_mon, md.tm_mday, md.tm_hour, md.tm_min, md.tm_sec);
    }
    if (cdr->has_author)
    {
        printf("Author: %s\n", cdr->author);
    }

    if (cdr->codec->generation == CDR_FORMAT_GEN_3)
    {
        printf("Width: %d (%.2f cm)\n", cdr->codec->layout->doc.mcfg.width, ((double)(cdr->codec->layout->doc.mcfg.width) / 100000));
        printf("Height: %d (%.2f cm)\n", cdr->codec->layout->doc.mcfg.height, ((double)(cdr->codec->layout->doc.mcfg.height) / 100000));
    }

    else if (cdr->codec->generation == CDR_FORMAT_GEN_1)
    {
        printf("Width: %d (%.3f inches)\n", cdr->codec->layout->doc.mcfg.width, ((double)(cdr->codec->layout->doc.mcfg.width) / 1000));
        printf("Height: %d (%.3f inches)\n", cdr->codec->layout->doc.mcfg.height, ((double)(cdr->codec->layout->doc.mcfg.height) / 1000));
    }
    printf("NumPages: %ld\n", cdr->page_count);

    printf("Pages: %ld\n", cdr->codec->layout->page_count - 1);
    printf("\n");

    if (cdr->codec->file_count > 0)
    {
        printf("Embedded Files (%zu):\n", cdr->codec->file_count);
        printf("-----------------------------------------------\n");
        printf("%-4s %-40s %10s\n", "#", "Filename", "Size");
        printf("-----------------------------------------------\n");

        for (size_t i = 0; i < cdr->codec->file_count; i++)
        {
            printf("%-4zu %-40s %10ld\n",
                   i,
                   cdr->codec->files[i].filename,
                   cdr->codec->files[i].raw.size);
        }

        printf("\n");
    }

    // riff print section
    if (cdr->codec->riff != NULL)
        cdr_print_riff(cdr->codec->riff, cdr->codec->generation);

    CDR_Layout_Root *root = cdr->codec->layout;

    printf("CDR Root Pages: %ld\n", root->page_count);

    for (int i = 0; i < root->page_count; i++)
    {
        CDR_Layout_Layer **layers = root->pages[i]->layers;
        size_t layer_count = root->pages[i]->layer_count;

        printf("    Page: \n");

        for (int j = 0; j < layer_count; j++)
        {
            CDR_Layout_Object **objects = layers[j]->objects;
            size_t object_count = layers[j]->object_count;

            printf("      Layer: \n");
            for (int k = 0; k < object_count; k++)
            {
                CDR_Layout_Object *object = objects[k];

                printf("        Object\n");
                printf("        -----------------------------------\n");
                printf("          Size        : %d\n", object->size);
                printf("          Offset      : %d\n", object->offset);
                if (cdr->codec->generation == CDR_FORMAT_GEN_3)
                {
                    printf("\n          Data\n");
                    printf("            File       : %s\n", cdr->codec->files[object->data_file_id].filename);
                    printf("            Offset     : %u\n", object->data_offset);
                    printf("            Size       : %u\n", object->data_size);
                }

                printf("\n          SPID\n");
                printf("            Size       : %d\n", object->spid.data_size);
                printf("            Offset     : %d\n", object->spid.data_offset);
                printf("            GUID       : ");
                print_guid(object->spid.guid);

                printf("\n          BBOX\n");
                printf("            Size       : %d\n", object->bbox.data_size);
                printf("            Offset     : %d\n", object->bbox.data_offset);
                printf("            xmin       : %f\n", object->bbox.xmin);
                printf("            xmax       : %f\n", object->bbox.xmax);
                printf("            ymin       : %f\n", object->bbox.ymin);
                printf("            ymax       : %f\n", object->bbox.ymax);

                printf("\n          OBBX\n");
                printf("            Size       : %d\n", object->obbx.data_size);
                printf("            Offset     : %d\n", object->obbx.data_offset);
                printf("            xmin       : %f\n", object->obbx.xmin);
                printf("            xmax       : %f\n", object->obbx.xmax);
                printf("            ymin       : %f\n", object->obbx.ymin);
                printf("            ymax       : %f\n", object->obbx.ymax);
                printf("            Param1     : %f\n", object->obbx.param1);
                printf("            Param2     : %f\n", object->obbx.param2);
                printf("            Param3     : %f\n", object->obbx.param3);
                printf("            Param4     : %f\n", object->obbx.param4);

                printf("\n          LODA\n");
                printf("            Offset     : %u\n", object->loda.data_offset);
                printf("            Size       : %u\n", object->loda.data_size);
                printf("            Type       : %u\n", object->loda.shape_type);

                switch (object->loda.shape_type)
                {
                case CDR_LODA_ELLIPSE_v3:
                {
                    CDR_Layout_Loda_Ellipse_v3 *e = &object->loda.data.ellipse;
                    printf("            ---- Ellipse ----\n");
                    printf("            Width       : %d (%.3f cm)\n", e->geometry.width, fabs((double)e->geometry.width / 100000));
                    printf("            Height      : %d (%.3f cm)\n", e->geometry.height, fabs((double)e->geometry.height / 100000));
                    double start_angle = 360 - ((double)e->geometry.start_angle / 1000000.0);
                    start_angle = start_angle == 360 ? 0 : start_angle;
                    printf("            Start Angle : %d (%.2f deg)\n", e->geometry.start_angle, start_angle);
                    double end_angle = 360 - ((double)e->geometry.end_angle / 1000000.0);
                    end_angle = end_angle == 360 ? 0 : end_angle;
                    printf("            End Angle   : %d (%.2f deg)\n", e->geometry.end_angle, end_angle);
                    printf("            Param1      : %d\n", e->geometry.num1);
                    if (e->styles && e->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", e->styles);
                    }
                    break;
                }

                case CDR_LODA_RECT_v3:
                {
                    CDR_Layout_Loda_Rect_v3 *r = &object->loda.data.rect;

                    printf("            ---- Rectangle ----\n");
                    printf("            Width        : %f (%.3f cm)\n", r->geometry.width, r->geometry.width / 100000);
                    printf("            Height       : %f (%.3f cm)\n", r->geometry.height, -r->geometry.height / 100000);
                    printf("            Param1       : %f \n", r->geometry.param1);
                    printf("            Param2       : %f \n", r->geometry.param2);
                    printf("            Param3       : %d \n", r->geometry.param3);
                    printf("            Param4       : %d \n", r->geometry.param4);
                    printf("            corneradius1 : %f \n", r->geometry.corneradius1);
                    printf("            cornermode1  : %d \n", r->geometry.cornermode1);
                    printf("            Param6       : %d \n", r->geometry.param6);

                    printf("            Param7       : %d \n", r->geometry.param7);
                    printf("            Param8       : %d \n", r->geometry.param8);
                    printf("            corneradius2 : %f \n", r->geometry.corneradius2);
                    printf("            cornermode2  : %d \n", r->geometry.cornermode2);
                    printf("            Param9       : %d \n", r->geometry.param9);

                    printf("            Param10      : %d \n", r->geometry.param10);
                    printf("            Param11      : %d \n", r->geometry.param11);
                    printf("            corneradius3 : %f \n", r->geometry.corneradius3);
                    printf("            cornermode3  : %d \n", r->geometry.cornermode3);
                    printf("            Param12      : %d \n", r->geometry.param12);

                    printf("            Param13      : %d \n", r->geometry.param13);
                    printf("            Param14      : %d \n", r->geometry.param14);
                    printf("            corneradius4 : %f \n", r->geometry.corneradius4);
                    printf("            cornermode4  : %d \n", r->geometry.cornermode4);
                    printf("            Param15      : %d \n", r->geometry.param15);
                    if (r->styles && r->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", r->styles);
                    }
                    break;
                }

                case CDR_LODA_CURVE_v3:
                {
                    CDR_Layout_Loda_Curve_v3 *c = &object->loda.data.curve;
                    printf("            ---- Curve ----\n");
                    printf("            Point count   : %u\n", c->geometry.point_count);
                    if (c->geometry.points)
                    {
                        for (uint32_t i = 0; i < c->geometry.point_count; i++)
                        {
                            printf("              Point %u: (%d, %d)  type=",
                                   i, c->geometry.points[i].x, c->geometry.points[i].y);
                            cdr_print_node_type(c->geometry.points[i].type);
                        }
                        printf("\n");
                    }
                    else
                    {
                        printf("              (no point data)\n");
                    }

                    if (c->styles && c->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", c->styles);
                    }
                    break;
                }

                case CDR_LODA_TEXT_v3:
                {
                    CDR_Layout_Loda_Text_v3 *t = &object->loda.data.text;
                    printf("            ---- Text ----\n");
                    // printf("%ld\n", t->styles_size);
                    if (t->styles && t->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", t->styles);
                    }
                    break;
                }
                case CDR_LODA_TABLE_v3:
                {
                    CDR_Layout_Loda_Table_v3 *t = &object->loda.data.table;
                    printf("            ---- Table ----\n");
                    if (t->styles && t->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", t->styles);
                    }
                    break;
                }

                case CDR_LODA_POLYGON_v3:
                {
                    CDR_Layout_Loda_Polygon_v3 *p = &object->loda.data.polygon;

                    printf("            ---- Polygon ----\n");
                    printf("            Sides count  : %u\n", p->setting.sides_count);
                    printf("            Param1       : %u\n", p->setting.param1);
                    printf("            Param2       : %u\n", p->setting.param2);
                    printf("            Param3       : %u\n", p->setting.param3);
                    printf("            Param4       : %d\n", p->setting.param4);
                    printf("            Param5       : %f\n", p->setting.param5);
                    printf("            Param6       : %f\n", p->setting.param6);
                    printf("            Param7       : %f\n", p->setting.param7);
                    printf("            Param8       : %u\n", p->setting.param8);
                    printf("            Param9       : %u\n", p->setting.param9);
                    printf("            Sharpness    : %u\n", p->setting.param10);
                    printf("            Param11      : %u\n", p->setting.param11);
                    printf("            Point count  : %u\n", p->geometry.point_count);
                    printf("            Point x1     : %u\n", p->geometry.px1);
                    printf("            Point y1     : %u\n", p->geometry.py1);
                    printf("            Point x2     : %u\n", p->geometry.px2);
                    printf("            Point y2     : %u\n", p->geometry.py2);
                    printf("            Point x3     : %u\n", p->geometry.px3);
                    printf("            Point y3     : %u\n", p->geometry.py3);
                    if (p->styles && p->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", p->styles);
                    }

                    break;
                }

                case CDR_LODA_COMMON_SHAPE_v3:
                {
                    CDR_Layout_Loda_Common_Shape_v3 *p = &object->loda.data.common_shape;

                    printf("            ---- Common Shape ----\n");

                    if (p->styles && p->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", p->styles);
                    }

                    break;
                }

                case CDR_LODA_BITMAP_v3:
                {
                    CDR_Layout_Loda_Bitmap_v3 *p = &object->loda.data.bitmap;

                    printf("            ---- Bitmap ----\n");
                    printf("            Param1       : %u\n", p->geometry.param1);
                    printf("            Param2       : %u\n", p->geometry.param2);
                    printf("            Param3       : %u\n", p->geometry.param3);
                    printf("            Param4       : %d\n", p->geometry.param4);
                    printf("            Param5       : %d\n", p->geometry.param5);
                    printf("            Param6       : %d\n", p->geometry.param6);
                    printf("            Param7       : %d\n", p->geometry.param7);
                    printf("            Param8       : %u\n", p->geometry.param8);
                    printf("            Param9       : %u\n", p->geometry.param9);
                    printf("            width        : %u\n", p->geometry.width);
                    printf("            height       : %u\n", p->geometry.height);
                    printf("            Param12      : %u\n", p->geometry.param12);
                    printf("            id           : %u\n", p->geometry.id);
                    printf("            Param14      : %u\n", p->geometry.param14);
                    printf("            Param15      : %u\n", p->geometry.param15);
                    printf("            Param16      : %u\n", p->geometry.param16);
                    printf("            Param17      : %u\n", p->geometry.param17);
                    printf("            Param18      : %u\n", p->geometry.param18);
                    printf("            Param19      : %u\n", p->geometry.param19);
                    printf("            Param20      : %u\n", p->geometry.param20);
                    printf("            Param21      : %u\n", p->geometry.param21);
                    printf("            Param22      : %u\n", p->geometry.param22);
                    printf("            Param23      : %u\n", p->geometry.param23);
                    printf("            Param24      : %u\n", p->geometry.param24);
                    printf("            Param25      : %u\n", p->geometry.param25);
                    printf("            Param26      : %u\n", p->geometry.param26);
                    printf("            Param27      : %u\n", p->geometry.param27);
                    printf("            Param28      : %u\n", p->geometry.param28);
                    printf("            Param29      : %u\n", p->geometry.param29);
                    printf("            Param30      : %u\n", p->geometry.param30);

                    if (p->styles && p->styles_size > 0)
                    {
                        printf("            Styles JSON  : %s\n", p->styles);
                    }

                    break;
                }
                default:
                    printf("            ---- Unknown shape type ----\n");
                    break;
                }

                printf("\n          FTIL\n");
                printf("            Offset       : %u\n", object->ftil.data_offset);
                printf("            Size         : %u\n", object->ftil.data_size);
                printf("            Param1       : %f\n", object->ftil.data.param1);
                printf("            Param2       : %f\n", object->ftil.data.param2);
                printf("            Param3       : %f\n", object->ftil.data.param3);
                printf("            Param4       : %f\n", object->ftil.data.param4);
                printf("            Param5       : %f\n", object->ftil.data.param5);
                printf("            Param6       : %f\n", object->ftil.data.param6);

                printf("\n          TRFD\n");
                cdr_print_trfd(&object->trfd);

                if (object->has_txsm)
                {
                    printf("\n          TXSM\n");
                    printf("            Offset       : %u\n", object->txsm.data_offset);
                    printf("            Size         : %u\n", object->txsm.data_size);
                    printf("            Data         : %s\n", object->txsm.string);
                    printf("            Text         : %s\n", object->txsm.text);
                }

                if (object->has_txtj)
                {
                    printf("\n          TXTJ\n");
                    printf("            Offset       : %u\n", object->txtj.data_offset);
                    printf("            Size         : %u\n", object->txtj.data_size);
                }

                printf("\n");
            }
        }
    }
}










 
static void print_object(CDR_Object *obj, int indent)
{
    print_indent(indent);

    switch (obj->type)
    {
        case CDR_OBJ_RECT:
            printf("RECT x=%.2f y=%.2f w=%.2f h=%.2f\n",
                obj->data.rect.x,
                obj->data.rect.y,
                obj->data.rect.width,
                obj->data.rect.height);
            break;

        case CDR_OBJ_ELLIPSE:
            printf("ELLIPSE cx=%.2f cy=%.2f rx=%.2f ry=%.2f\n",
                obj->data.ellipse.cx,
                obj->data.ellipse.cy,
                obj->data.ellipse.rx,
                obj->data.ellipse.ry);
            break;

        case CDR_OBJ_TEXT:
            printf("TEXT \"%s\" x=%.2f y=%.2f\n",
                obj->data.text.text ? obj->data.text.text : "",
                obj->data.text.x,
                obj->data.text.y);
            break;

        case CDR_OBJ_IMAGE:
            printf("IMAGE size=%zu x=%.2f y=%.2f w=%.2f h=%.2f\n",
                obj->data.image.size,
                obj->data.image.x,
                obj->data.image.y,
                obj->data.image.width,
                obj->data.image.height);
            break;

        case CDR_OBJ_PATH:
            printf("PATH\n");
            break;

        default:
            printf("UNKNOWN OBJECT\n");
            break;
    }
}

void cdr_print(CDR *cdr)
{
    if (!cdr)
    {
        printf("CDR: NULL\n");
        return;
    }

    printf("CDR Document\n");
    printf("Version: %d\n", cdr->version);
    printf("Pages: %zu\n", cdr->page_count);

    for (size_t i = 0; i < cdr->page_count; i++)
    {
        CDR_Page *page = &cdr->pages[i];

        print_indent(1);
        printf("1\n");
        // printf("Page %zu (%.2f x %.2f)\n",
        //     i,
        //     page->width,
        //     page->height);

    
        printf("%ld \n ", page->layer_count);
        for (size_t j = 0; j < page->layer_count; j++)
        {
                printf("3\n");
            CDR_Layer *layer = &page->layers[j];

            print_indent(2);
            printf("Layer %zu \"%s\" visible=%d locked=%d\n",
                j,
                layer->name ? layer->name : "",
                layer->visible,
                layer->locked);
    printf("4\n");
            for (size_t k = 0; k < layer->object_count; k++)
            {
                print_object(&layer->objects[k], 3);
                    printf("5\n");
            }
        }
    }
}
