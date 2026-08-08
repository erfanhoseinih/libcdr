#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

/* اعمال object transform روی یک نقطه‌ی محلی curve و نوشتن مختصات نهایی svg */
static void svg_curve_transform_point(
    CDR_Object *obj,
    double lx,
    double ly,
    double *out_x,
    double *out_y)
{
    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];
    double e = obj->transform.m[4];
    double ff = obj->transform.m[5];

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    double rx = a * lx - cc * ly + e;
    double ry = -b * lx + d * ly + ff;

    *out_x = svg_unit(rx) + ox;
    *out_y = oy - svg_unit(ry);
}

void svg_write_path(FILE *f, CDR_Object *obj)
{
    CDR_Curve *c = &obj->data.curve;

    fprintf(f, "<path d=\"");

    for (int i = 0; i < c->node_count;)
    {
        if (i == 0)
        {
            double x, y;
            svg_curve_transform_point(obj, c->nodes[0].x, c->nodes[0].y, &x, &y);

            fprintf(f, "M %.4f %.4f ", x, y);
            i++;
            continue;
        }

        if (i + 2 < c->node_count &&
            (c->nodes[i].type == CDR_NODE_HANDLE ||
             c->nodes[i].type == CDR_NODE_HANDLE_DUP))
        {
            CDR_Node *h1 = &c->nodes[i];
            CDR_Node *h2 = &c->nodes[i + 1];
            CDR_Node *e2 = &c->nodes[i + 2];

            double x1, y1, x2, y2, x3, y3;
            svg_curve_transform_point(obj, h1->x, h1->y, &x1, &y1);
            svg_curve_transform_point(obj, h2->x, h2->y, &x2, &y2);
            svg_curve_transform_point(obj, e2->x, e2->y, &x3, &y3);

            fprintf(f,
                    "C %.4f %.4f %.4f %.4f %.4f %.4f ",
                    x1, y1, x2, y2, x3, y3);

            i += 3;
        }
        else
        {
            double x, y;
            svg_curve_transform_point(obj, c->nodes[i].x, c->nodes[i].y, &x, &y);

            fprintf(f, "L %.4f %.4f ", x, y);
            i++;
        }
    }

    if (c->closed)
        fprintf(f, "Z");

    fprintf(f, "\" ");

    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}