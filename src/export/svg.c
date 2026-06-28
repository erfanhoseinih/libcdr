#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>

#include "cdr.h"
#include "measure.h"

double svg_x;
double svg_y;
 
static double g_page_h;

static inline double svg_unit(double v)
{
    return (v / 10000);
}

static void write_svg_style(FILE *f, CDR_Object *obj)
{
    // Fill
    if (obj->style.fill.type == CDR_PAINT_NONE)
    {
        fprintf(f, "fill=\"none\" ");
    }
    else
    {
        fprintf(f, "fill=\"rgb(%d,%d,%d)\" fill-opacity=\"%f\" ",
                obj->style.fill.r, obj->style.fill.g, obj->style.fill.b,
                obj->style.fill_opacity > 0 ? obj->style.fill_opacity : 1.0);
    }

    // Stroke
    if (obj->style.stroke.type == CDR_PAINT_NONE || obj->style.stroke_width <= 0)
    {
        fprintf(f, "stroke=\"none\" ");
    }
    else
    {
        fprintf(f, "stroke=\"rgb(%d,%d,%d)\" stroke-width=\"%f\" stroke-opacity=\"%f\" ",
                obj->style.stroke.r, obj->style.stroke.g, obj->style.stroke.b,
                (obj->style.stroke_width / 10000),
                obj->style.stroke_opacity > 0 ? obj->style.stroke_opacity : 1.0);
    }
}

static void write_svg_transform(FILE *f, CDR_Object *obj)
{
    int wrote = 0;

    // if (obj->transform.translate_x != 0 || obj->transform.translate_y != 0)
    // {
    //     fprintf(f, "translate(%f,%f)",
    //             svg_unit(obj->transform.translate_x),
    //             svg_unit(obj->transform.translate_y));
    //     wrote = 1;
    // }

    // if (obj->transform.scale_x != 1.0 || obj->transform.scale_y != 1.0)
    // {
    //     if (wrote) fprintf(f, " ");
    //     fprintf(f, "transform=\"scale(%f,%f)\" ",
    //             obj->transform.scale_x,
    //             obj->transform.scale_y);

    //     wrote = 1;
    // }

    if (obj->transform.rotation != 0)
    {
        if (wrote)
            fprintf(f, " ");
        fprintf(f, "rotate(%f)", obj->transform.rotation);
        wrote = 1;
    }

    if (wrote)
        fprintf(f, " ");
}

static void svg_write_curve(FILE *f, CDR_Object *obj)
{
    if (obj->data.curve.node_count < 2)
        return;

    fprintf(f, "<path d=\"");
    for (size_t i = 0; i < obj->data.curve.node_count; i++)
    {
        CDR_Node *node = &obj->data.curve.nodes[i];

        if (i == 0)
            fprintf(f, "M %f %f ",
                    svg_unit(node->x),
                    svg_unit(node->y));
        else
            fprintf(f, "L %f %f ",
                    svg_unit(node->x),
                    svg_unit(node->y));
    }
    if (obj->data.curve.closed)
        fprintf(f, "Z");

    fprintf(f, "\" ");
    // write_svg_transform(f, obj);
    write_svg_style(f, obj);
    fprintf(f, "/>\n");
}



static void svg_write_rect(FILE *f, CDR_Object *obj)
{
    double w = svg_unit(obj->data.rect.width);
    double h = svg_unit(obj->data.rect.height);
    w = w * obj->transform.scale_x;
    h = h * obj->transform.scale_y;
    double x = svg_unit(obj->transform.x) - fabs(w / 2);
    double y = g_page_h - svg_unit(obj->transform.y) - fabs(h / 2);

    fprintf(f,
            "<rect x=\"%0.2f\" y=\"%0.2f\" width=\"%0.2f\" height=\"%0.2f\" ",
            x, y, fabs(w), fabs(h));

    if (obj->data.rect.rx > 0)
        fprintf(f, "rx=\"%f\" ry=\"%f\" ",
                svg_unit(obj->data.rect.rx),
                svg_unit(obj->data.rect.ry));

    // write_svg_transform(f, obj);
    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}

static void svg_write_ellipse(FILE *f, CDR_Object *obj)
{
    double w = svg_unit(obj->data.ellipse.width) / 2;
    double h = svg_unit(obj->data.ellipse.height) / 2;
    w = w * obj->transform.scale_x;
    h = h * obj->transform.scale_y;

    double x = svg_unit(obj->transform.x);
    double y = g_page_h - svg_unit(obj->transform.y);

    fprintf(f,
            "<ellipse cx=\"%f\" cy=\"%f\" rx=\"%f\" ry=\"%f\" ",
            x, y, fabs(w), fabs(h));

    write_svg_transform(f, obj);
    write_svg_style(f, obj);
    fprintf(f, "/>\n");
}

 

static void svg_write_polygon(FILE *f, CDR_Object *obj)
{
    CDR_Polygon *p = &obj->data.polygon;
    double w = svg_unit(obj->transform.w);
    double h = svg_unit(obj->transform.h);

    double xp = svg_unit(obj->transform.x);
    double yp = g_page_h - svg_unit(obj->transform.y);
    printf("transform x %f y %f\n", xp / 10, yp / 10);
    printf("transform w %f h %f\n", w / 10, h / 10);
    fprintf(f, "<polygon ");

    write_svg_style(f, obj);

    fprintf(f, "points=\"");

    double step = (2.0 * M_PI) / p->sides_count;

    CDR_Node *points = calloc(p->sides_count * p->node_count, sizeof(CDR_Node));
    size_t point_count = 0;

    double xmin = DBL_MAX;
    double xmax = -DBL_MAX;
    double ymin = DBL_MAX;
    double ymax = -DBL_MAX;

    for (int i = p->sides_count; i > 0; i--)
    {
        double angle = i * step;

        double s = sin(angle);
        double c = cos(angle);

        for (int j = 0; j < p->node_count; j++)
        {
            CDR_Node *n = &p->nodes[j];

            double x = (n->x) / 100000;
            double y = (n->y) / 100000;

            double rx = x * c - y * s;
            double ry = x * s + y * c;
            rx *= (w / 200);
            ry *= (h / 200);
            double fx = rx + xp;
            double fy = ry + yp;

            if (fx < xmin)
                xmin = fx;
            if (fx > xmax)
                xmax = fx;

            if (fy < ymin)
                ymin = fy;
            if (fy > ymax)
                ymax = fy;

            points[point_count].x = rx;
            points[point_count].y = ry;
            point_count++;
        }
    }

    for (int i = 0; i < point_count; i++)
    {

        fprintf(f, "%.4f,%.4f ",
                points[i].x * fabs(w / (xmax - xmin)) + xp,
                (points[i].y * fabs(h / (ymax - ymin)) + ((h - h * fabs(h / (ymax - ymin))) / 2)) + yp);
    }

    fprintf(f, "\" \n");
    printf("obj->transform.rotation %.2f\n", obj->transform.rotation);
    fprintf(f,
            " transform=\"rotate(%.2f %.4f %.4f)\" ", obj->transform.rotation,
            xp, yp);

    fprintf(f, " />\n");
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
    case CDR_OBJ_CURVE:
        svg_write_curve(f, obj);
        break;
    case CDR_OBJ_POLYGON:
        svg_write_polygon(f, obj);
        break;
    case CDR_OBJ_TEXT:
        fprintf(f, "<text x=\"%f\" y=\"%f\" font-family=\"%s\" font-size=\"%f\" ",
                obj->data.text.x, obj->data.text.y,
                obj->data.text.font_name ? obj->data.text.font_name : "Arial",
                obj->data.text.font_size);
        write_svg_transform(f, obj);
        write_svg_style(f, obj);
        fprintf(f, ">%s</text>\n", obj->data.text.text ? obj->data.text.text : "");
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

    double page_w = svg_unit(page->width);
    double page_h = svg_unit(page->height);
    g_page_h = page_h;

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

        fprintf(f, "<g id=\"layer_%zu\" name=\"%s\" opacity=\"%s\">\n",
                i,
                layer->name ? layer->name : "Layer",
                layer->locked ? "0.5" : "1.0");

        for (size_t j = layer->object_count; j-- > 0;)
        {
            svg_write_object(f, &layer->objects[j]);
        }

        fprintf(f, "</g>\n");
    }

    // fprintf(f, "</g>\n");
    fprintf(f, "</svg>\n");

    fclose(f);
    return 0;
}
