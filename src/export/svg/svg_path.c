 
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

void svg_write_path(FILE *f, CDR_Object *obj)
{
    CDR_Curve *c = &obj->data.curve;

    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];
    double e = obj->transform.m[4];
    double ff = obj->transform.m[5];

    double ox = g_page_w / 2.0; /* نصف عرض صفحه */
    double oy = g_page_h / 2.0; /* نصف ارتفاع صفحه */

    fprintf(f, "<path d=\"");

    for (int i = 0; i < c->node_count;)
    {
        if (i == 0)
        {
            double rx = a * c->nodes[0].x + cc * c->nodes[0].y + e;
            double ry = b * c->nodes[0].x + d * c->nodes[0].y + ff;

            double x = svg_unit(rx) + ox;
            double y = oy - svg_unit(ry);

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

            double rx1 = a * h1->x + cc * h1->y + e, ry1 = b * h1->x + d * h1->y + ff;
            double rx2 = a * h2->x + cc * h2->y + e, ry2 = b * h2->x + d * h2->y + ff;
            double rx3 = a * e2->x + cc * e2->y + e, ry3 = b * e2->x + d * e2->y + ff;

            fprintf(f,
                    "C %.4f %.4f %.4f %.4f %.4f %.4f ",
                    svg_unit(rx1) + ox, oy - svg_unit(ry1),
                    svg_unit(rx2) + ox, oy - svg_unit(ry2),
                    svg_unit(rx3) + ox, oy - svg_unit(ry3));

            i += 3;
        }
        else
        {
            double rx = a * c->nodes[i].x + cc * c->nodes[i].y + e;
            double ry = b * c->nodes[i].x + d * c->nodes[i].y + ff;

            fprintf(f, "L %.4f %.4f ", svg_unit(rx) + ox, oy - svg_unit(ry));
            i++;
        }
    }

    if (c->closed)
        fprintf(f, "Z");

    fprintf(f, "\" ");

    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}

 