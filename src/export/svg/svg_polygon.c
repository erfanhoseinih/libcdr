#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

/* تولید نقاط محلی polygon/star، بدون اعمال object transform */
static CDR_Node *compute_polygon_local_points(
    CDR_Object *obj,
    size_t *out_count)
{
    CDR_Polygon *p = &obj->data.polygon;

    if (p->sides_count <= 0 || p->node_count <= 0)
    {
        fprintf(stderr, "compute_polygon_local_points: sides_count/node_count نامعتبر\n");
        *out_count = 0;
        return NULL;
    }

    double step = (2.0 * M_PI) / p->sides_count;

    size_t total_points = (size_t)p->sides_count * (size_t)p->node_count;
    CDR_Node *points = malloc(total_points * sizeof(CDR_Node));
    if (!points)
    {
        fprintf(stderr, "compute_polygon_local_points: malloc شکست خورد\n");
        *out_count = 0;
        return NULL;
    }

    size_t point_count = 0;
    double xmin = DBL_MAX, xmax = -DBL_MAX;
    double ymin = DBL_MAX, ymax = -DBL_MAX;

    for (int i = p->sides_count; i > 0; i--)
    {
        double angle = i * step;
        double s = sin(angle);
        double c = cos(angle);

        for (int j = 0; j < p->node_count; j++)
        {
            CDR_Node *n = &p->nodes[j];

            double lx = n->x * c - n->y * s;
            double ly = n->x * s + n->y * c;

            if (lx < xmin) xmin = lx;
            if (lx > xmax) xmax = lx;
            if (ly < ymin) ymin = ly;
            if (ly > ymax) ymax = ly;

            points[point_count].x = lx;
            points[point_count].y = ly;
            point_count++;
        }
    }

    /* centering + scale داخل همین تابع اعمال می‌شه چون بخشی از هندسه‌ی محلیه */
    double cx = (xmin + xmax) * 0.5;
    double cy = (ymin + ymax) * 0.5;
    double sx = p->param1;
    double sy = p->param2;

    for (size_t i = 0; i < point_count; i++)
    {
        points[i].x = (points[i].x - cx) * sx;
        points[i].y = (points[i].y - cy) * sy;
    }

    *out_count = point_count;
    return points;
}

 
static void write_svg_polygon_transform_point(
    FILE *f,
    CDR_Object *obj,
    double lx,
    double ly)
{
    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];

    double origin_x = obj->transform.origin_x;
    double origin_y = obj->transform.origin_y;

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    double e = ox + svg_unit(origin_x);
    double ff = oy - svg_unit(origin_y);

    double slx = svg_unit(lx);
    double sly = svg_unit(ly);

    double fx = e - (a * slx + cc * sly);
    double fy = ff - (b * slx + d * sly);

    fprintf(f, "%.4f,%.4f ", fx, fy);
}


void svg_write_polygon(FILE *f, CDR_Object *obj)
{
    size_t point_count = 0;
    CDR_Node *points = compute_polygon_local_points(obj, &point_count);

    if (!points)
        return;

    fprintf(f, "<polygon ");
    write_svg_style(f, obj);
    fprintf(f, "points=\"");

    for (size_t i = 0; i < point_count; i++)
        write_svg_polygon_transform_point(f, obj, points[i].x, points[i].y);

    fprintf(f, "\" />\n");

    free(points);
}