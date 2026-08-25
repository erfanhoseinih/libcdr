#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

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
 
static bool cdr_node_is_handle(CDR_Node_Type type)
{
    return type == CDR_NODE_HANDLE ||
           type == CDR_NODE_HANDLE_DUP;
}

 
static bool cdr_node_is_subpath_start(CDR_Node_Type type)
{
    return type == CDR_NODE_START ||
           type == CDR_NODE_START_CLOSE_DIRECT ||
           type == CDR_NODE_START_CLOSE_DUPLICATE ||
           type == CDR_NODE_START_CLOSE_CUSP;
}

 
static bool cdr_node_is_close_duplicate(CDR_Node_Type type)
{
    return type == CDR_NODE_START_CLOSE_DUPLICATE ||
           type == CDR_NODE_END_CLOSE_DUPLICATE ||
           type == CDR_NODE_ANCHOR_WITH_HANDLE_DUP;
}

void svg_write_path(FILE *f, CDR_Object *obj)
{
    CDR_Curve *c = &obj->data.curve;

    fprintf(f, "<path d=\"");

    bool in_subpath = false;

    for (int i = 0; i < c->node_count;)
    {
 
        bool at_subpath_end =
            (i == c->node_count - 1) ||
            (cdr_node_is_subpath_start(c->nodes[i + 1].type));

        if (at_subpath_end &&
            cdr_node_is_close_duplicate(c->nodes[i].type))
        {
            i++;
            continue;
        }
 
        if (cdr_node_is_subpath_start(c->nodes[i].type))
        {
            if (in_subpath)
                fprintf(f, "Z ");

            double x, y;

            svg_curve_transform_point(
                obj,
                c->nodes[i].x,
                c->nodes[i].y,
                &x,
                &y);

            fprintf(f, "M %.4f %.4f ", x, y);

            in_subpath = true;

            i++;
            continue;
        }

        /*
         * Bézier cubic:
         *
         * HANDLE
         * HANDLE
         * END/ANCHOR
         *
         *      h1       h2
         *       \       /
         *        \     /
         *         \   /
         *          end
         */
        if (i + 2 < c->node_count &&
            cdr_node_is_handle(c->nodes[i].type))
        {
            CDR_Node *h1 = &c->nodes[i];
            CDR_Node *h2 = &c->nodes[i + 1];
            CDR_Node *e2 = &c->nodes[i + 2];

            double x1, y1;
            double x2, y2;
            double x3, y3;

            svg_curve_transform_point(
                obj,
                h1->x,
                h1->y,
                &x1,
                &y1);

            svg_curve_transform_point(
                obj,
                h2->x,
                h2->y,
                &x2,
                &y2);

            svg_curve_transform_point(
                obj,
                e2->x,
                e2->y,
                &x3,
                &y3);

            fprintf(
                f,
                "C %.4f %.4f %.4f %.4f %.4f %.4f ",
                x1, y1,
                x2, y2,
                x3, y3);

            i += 3;
        }
        else
        {
 
            double x, y;

            svg_curve_transform_point(
                obj,
                c->nodes[i].x,
                c->nodes[i].y,
                &x,
                &y);

            fprintf(
                f,
                "L %.4f %.4f ",
                x,
                y);

            i++;
        }
    }

 
    if (in_subpath)
        fprintf(f, "Z");

    fprintf(f, "\" ");

    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}