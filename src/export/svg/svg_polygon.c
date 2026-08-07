 
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

void svg_write_polygon(FILE *f, CDR_Object *obj)
{
    CDR_Polygon *p = &obj->data.polygon;

    // printf("p->param1 %f p->param2 %f p->param3 %d p->param4 %d\n", p->param1, p->param2, p->param3, p->param4);

    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    if (p->sides_count <= 0 || p->node_count <= 0)
    {
        fprintf(stderr, "svg_write_polygon: sides_count/node_count نامعتبر\n");
        return;
    }

    double step = (2.0 * M_PI) / p->sides_count;

    size_t total_points = (size_t)p->sides_count * (size_t)p->node_count;
    CDR_Node *points = malloc(total_points * sizeof(CDR_Node));
    if (!points)
    {
        fprintf(stderr, "svg_write_polygon: malloc شکست خورد\n");
        return;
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

            if (lx < xmin)
                xmin = lx;
            if (lx > xmax)
                xmax = lx;
            if (ly < ymin)
                ymin = ly;
            if (ly > ymax)
                ymax = ly;

            points[point_count].x = lx;
            points[point_count].y = ly;
            point_count++;
        }
    }

    double src_w = xmax - xmin;
    double src_h = ymax - ymin;
    if (src_w == 0)
        src_w = 1;
    if (src_h == 0)
        src_h = 1;

    double sx = p->param1;
    double sy = p->param2;

    // printf("sx %f sy %f\n", sx, sy);

    double cx = (xmin + xmax) * 0.5;
    double cy = (ymin + ymax) * 0.5;

    double origin_x = obj->transform.origin_x;
    double origin_y = obj->transform.origin_y;

    fprintf(f, "<polygon ");
    write_svg_style(f, obj);
    fprintf(f, "points=\"");

    for (size_t i = 0; i < point_count; i++)
    {
        double lx = (points[i].x - cx) * sx;
        double ly = (points[i].y - cy) * sy;

        double rx = a * lx + cc * ly + origin_x;
        double ry = b * lx + d * ly + origin_y;

        double fx = svg_unit(rx) + ox;
        double fy = oy - svg_unit(ry);

        fprintf(f, "%.4f,%.4f ", fx, fy);
    }

    fprintf(f, "\" />\n");

    free(points);
}