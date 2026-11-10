#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"

#include "svg_common.h"
#include "svg_ellipse.h"
#include "svg_image.h"
#include "svg_path.h"
#include "svg_polygon.h"
#include "svg_rect.h"
#include "svg_text.h"
#include "context/context.h"

double svg_x;
double svg_y;

double g_page_h, g_page_w;

static void svg_write_object(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile, CDR_Version version)
{
    switch (obj->type)
    {
    case CDR_OBJ_RECT:
        svg_write_rect(f, obj, color_profile, version);
        break;
    case CDR_OBJ_ELLIPSE:
        svg_write_ellipse(f, obj, color_profile, version);
        break;
    case CDR_OBJ_CURVE:
        svg_write_path(f, obj, color_profile, version);
        break;
    case CDR_OBJ_POLYGON:
        svg_write_polygon(f, obj, color_profile, version);
        break;
    case CDR_OBJ_TEXT:
        svg_write_text(f, obj, color_profile, version);
        break;
    case CDR_OBJ_BITMAP:
        svg_write_image(f, obj, color_profile, version);
        break;
    case CDR_OBJ_COMMON_SHAPE:
        svg_write_path(f, obj, color_profile, version);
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

    CDR_Version version = cdr->version;

    CDR_Context_Color_Setting *color_profile = cdr->context->resources.color;

    double page_w = svg_unit(page->width);
    double page_h = svg_unit(page->height);
    g_page_h = page_h;
    g_page_w = page_w;

    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(f,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" "
            "width=\"%.1fmm\" height=\"%.1fmm\" "
            "viewBox=\"0 0 %.6f %.6f\">\n",
            page_w,
            page_h,
            page_w,
            page_h);

    fprintf(f, "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n");

    // fprintf(f, "<g transform=\"scale(1,-1) translate(0,-%.6f)\">\n", page_h);

    for (size_t i = page->layer_count; i-- > 0;)
    {
        CDR_Layer *layer = &page->layers[i];

        if (!layer->visible)
            continue;

        fprintf(f, "<g id=\"layer_%zu\" name=\"%s\" >\n",
                i,
                layer->name ? layer->name : "Layer"); //,  layer->locked ? "0.5" : "1.0"

        for (size_t j = layer->object_count; j-- > 0;)
        {
            svg_write_object(f, &layer->objects[j], color_profile, version);
        }

        fprintf(f, "</g>\n");
    }

    // fprintf(f, "</g>\n");
    fprintf(f, "</svg>\n");

    fclose(f);
    return 0;
}
