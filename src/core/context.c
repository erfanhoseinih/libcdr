
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "codec.h"
#include "io.h"
#include "utils.h"

int cdr_open(CDR *cdr, const char *path)
{
    if (!path || !cdr)
        return -1;

    cdr->file = cdr_io_open(path);
    if (!cdr->file)
    {
        free(cdr);
        return -1;
    }

    cdr->file->path = strdup(path);
    cdr->file->filename = cdr_get_filename_from_path(path);

    
    cdr->codec = cdr_init_codec();

    if (!cdr->file->path)
    {
        fclose(cdr->file->fp);
        free(cdr);
        return -1;
    }

    return 0;
}

void cdr_close(CDR *cdr)
{
    if (!cdr)
        return;

    if (cdr->pages)
    {
        for (size_t i = 0; i < cdr->page_count; i++)
        {
            CDR_Page *page = &cdr->pages[i];

            for (size_t j = 0; j < page->layer_count; j++)
            {
                free(page->layers[j].objects);
                page->layers[j].objects = NULL;
            }

            free(page->layers);
            page->layers = NULL;
        }

        free(cdr->pages);
        cdr->pages = NULL;
    }
}
static const char *paint_type_name(CDR_PaintType type)
{
    switch (type)
    {
    case CDR_PAINT_NONE:
        return "none";

    case CDR_PAINT_COLOR:
        return "color";

    default:
        return "unknown";
    }
}

static void print_color_inline(const char *name, const CDR_Color *color)
{
    if (!color)
    {
        printf("%s=NULL", name);
        return;
    }

    if (color->type == CDR_PAINT_NONE)
    {
        printf("%s=none", name);
        return;
    }

    if (color->type == CDR_PAINT_COLOR)
    {
        printf("%s=#%02X%02X%02X", name, color->r, color->g, color->b);

        if (color->a != 255)
            printf(" alpha=%u", color->a);

        return;
    }

    printf("%s=%s", name, paint_type_name(color->type));
}

static void print_style(const CDR_Style *style, int indent)
{
    if (!style)
        return;

    print_indent(indent);

    printf("STYLE ");

    print_color_inline("fill", &style->fill);
    printf(" ");

    print_color_inline("stroke", &style->stroke);

    printf(" stroke_width=%.2f", style->stroke_width);
    printf(" opacity=%.2f", style->opacity);
    printf(" fill_opacity=%.2f", style->fill_opacity);
    printf(" stroke_opacity=%.2f", style->stroke_opacity);

    printf("\n");
}


static void print_object(CDR_Object *obj, int indent)
{
    if (!obj)
        return;

    print_indent(indent);

    switch (obj->type)
    {
    case CDR_OBJ_RECT:
        printf("RECT x=%.2f y=%.2f w=%.2f h=%.2f rx=%.2f ry=%.2f\n",
               obj->data.rect.x,
               obj->data.rect.y,
               obj->data.rect.width,
               obj->data.rect.height,
               obj->data.rect.rx,
               obj->data.rect.ry);
        break;

    case CDR_OBJ_ELLIPSE:
        printf("ELLIPSE width=%d height=%d start_angle=%d end_angle=%d\n",
               obj->data.ellipse.width,
               obj->data.ellipse.height,
               obj->data.ellipse.start_angle,
               obj->data.ellipse.end_angle);
        break;

    case CDR_OBJ_TEXT:
        printf("TEXT \"%s\" x=%.2f y=%.2f font=\"%s\" size=%.2f bold=%d italic=%d underline=%d\n",
               obj->data.text.text ? obj->data.text.text : "",
               obj->data.text.x,
               obj->data.text.y,
               obj->data.text.font_name ? obj->data.text.font_name : "",
               obj->data.text.font_size,
               obj->data.text.bold,
               obj->data.text.italic,
               obj->data.text.underline);
        break;

    case CDR_OBJ_BITMAP:
        printf("BITMAP size=%zu x=%.2f y=%.2f w=%.2f h=%.2f mime=\"%s\"\n",
               obj->data.bitmap.size,
               obj->data.bitmap.x,
               obj->data.bitmap.y,
               obj->data.bitmap.width,
               obj->data.bitmap.height,
               obj->data.bitmap.mime_type ? obj->data.bitmap.mime_type : "");
        break;

    case CDR_OBJ_CURVE:
        printf("CURVE nodes=%zu segments=%zu closed=%d\n",
               obj->data.curve.node_count,
               obj->data.curve.segment_count,
               obj->data.curve.closed);

        for (size_t i = 0; i < obj->data.curve.node_count; i++)
        {
            const CDR_Node *node = &obj->data.curve.nodes[i];

            print_indent(indent + 2);
            printf("NODE[%zu] x=%.2f y=%.2f type=%d type_hex=0x%X\n",
                   i,
                   node->x,
                   node->y,
                   node->type,
                   node->type);
        }

        for (size_t i = 0; i < obj->data.curve.segment_count; i++)
        {
            const CDR_Segment *segment = &obj->data.curve.segments[i];

            print_indent(indent + 2);
            printf("SEGMENT[%zu] start=%d end=%d\n",
                   i,
                   segment->start_node,
                   segment->end_node);
        }

        break;

    case CDR_OBJ_POLYGON:
        printf("POLYGON cx=%.2f\n",
               obj->data.polygon.cx);
        break;

    case CDR_OBJ_TABLE:
        printf("TABLE cx=%.2f\n",
               obj->data.table.cx);
        break;

    default:
        printf("UNKNOWN OBJECT type=%d\n", obj->type);
        break;
    }

    print_style(&obj->style, indent + 1);
}

void cdr_print(CDR *cdr)
{
    if (!cdr)
    {
        printf("CDR: NULL\n");
        return;
    }

    printf("CDR Document\n");
    printf("filename: %s\n", cdr->file->filename);
    printf("Path: %s\n", cdr->file->path);
    printf("Version: %d\n", cdr->version);
    printf("Pages: %zu\n", cdr->page_count);

    for (size_t i = 0; i < cdr->page_count; i++)
    {
        CDR_Page *page = &cdr->pages[i];

        print_indent(1);

        printf("Page %zu (%.2f x %.2f)\n",
               i,
               page->width,
               page->height);

        for (size_t j = 0; j < page->layer_count; j++)
        {

            CDR_Layer *layer = &page->layers[j];

            print_indent(2);
            printf("Layer %zu \"%s\" visible=%d locked=%d\n",
                   j,
                   layer->name ? layer->name : "",
                   layer->visible,
                   layer->locked);

            for (size_t k = 0; k < layer->object_count; k++)
            {
                print_object(&layer->objects[k], 3);
            }
        }
    }
}
