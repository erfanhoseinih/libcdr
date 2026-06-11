#include <stdio.h>
#include "cdr.h"

static void svg_write_rect(FILE *f, CDR_Object *obj)
{
    fprintf(f,
        "<rect x=\"%f\" y=\"%f\" width=\"%f\" height=\"%f\" "
        "fill=\"none\" stroke=\"black\" />\n",
        obj->data.rect.x,
        obj->data.rect.y,
        obj->data.rect.width,
        obj->data.rect.height);
}

static void svg_write_ellipse(FILE *f, CDR_Object *obj)
{
    fprintf(f,
        "<ellipse cx=\"%d\" cy=\"%d\" rx=\"%d\" ry=\"%d\" "
        "fill=\"none\" stroke=\"black\" />\n",
        obj->data.ellipse.width,
        obj->data.ellipse.height,
        obj->data.ellipse.start_angle,
        obj->data.ellipse.end_angle);
}

static void svg_write_text(FILE *f, CDR_Object *obj)
{
    const char *text = obj->data.text.text ? obj->data.text.text : "";

    fprintf(f,
        "<text x=\"%f\" y=\"%f\" font-size=\"%f\">%s</text>\n",
        obj->data.text.x,
        obj->data.text.y,
        obj->data.text.font_size,
        text);
}

static void svg_write_object(FILE *f, CDR_Object *obj)
{
    switch (obj->type)
    {
        case CDR_OBJ_RECT:
            svg_write_rect(f, obj);
            break;

        case CDR_OBJ_ELLIPSE:
            svg_write_ellipse(f, obj);
            break;

        case CDR_OBJ_TEXT:
            svg_write_text(f, obj);
            break;

        default:
            break;
    }
}

int cdr_export_svg(CDR *cdr, const char *filename)
{
    if (!cdr || cdr->page_count == 0)
        return -1;

    FILE *f = fopen(filename, "w");

    if (!f)
        return -1;

    CDR_Page *page = &cdr->pages[0];

    fprintf(f,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" "
        "width=\"%f\" height=\"%f\" "
        "viewBox=\"0 0 %f %f\">\n",
        page->width,
        page->height,
        page->width,
        page->height);

    for (size_t i = 0; i < page->layer_count; i++)
    {
        CDR_Layer *layer = &page->layers[i];

        if (!layer->visible)
            continue;

        fprintf(f, "<g id=\"%s\">\n",
            layer->name ? layer->name : "layer");

        for (size_t j = 0; j < layer->object_count; j++)
        {
            svg_write_object(f, &layer->objects[j]);
        }

        fprintf(f, "</g>\n");
    }

    fprintf(f, "</svg>\n");

    fclose(f);

    return 0;
}
