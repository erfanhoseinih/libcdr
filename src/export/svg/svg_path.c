#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

/*
 * ============================================================
 * SVG PATH MODE
 * ============================================================
 */

#define SVG_USE_RELATIVE_PATH 0

static void svg_curve_transform_point(
    CDR_Object *obj,
    double lx,
    double ly,
    double *out_x,
    double *out_y)
{
    double a  = obj->transform.m[0];
    double b  = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d  = obj->transform.m[3];
    double e  = obj->transform.m[4];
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

/*
 * ============================================================
 * WRITE CUBIC BEZIER
 * ============================================================
 */

static void svg_write_cubic(
    FILE *f,
    double x1,
    double y1,
    double x2,
    double y2,
    double x3,
    double y3,
    double *current_x,
    double *current_y)
{
#if SVG_USE_RELATIVE_PATH

    double dx1 = x1 - *current_x;
    double dy1 = y1 - *current_y;

    double dx2 = x2 - *current_x;
    double dy2 = y2 - *current_y;

    double dx3 = x3 - *current_x;
    double dy3 = y3 - *current_y;

    fprintf(
        f,
        "c %.4f %.4f %.4f %.4f %.4f %.4f ",
        dx1, dy1,
        dx2, dy2,
        dx3, dy3);

#else

    fprintf(
        f,
        "C %.4f %.4f %.4f %.4f %.4f %.4f ",
        x1, y1,
        x2, y2,
        x3, y3);

#endif

    *current_x = x3;
    *current_y = y3;
}

/*
 * ============================================================
 * SVG PATH
 * ============================================================
 */

void svg_write_path(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile,CDR_Version version)
{
    CDR_Curve *c = &obj->data.curve;

    fprintf(f, "<path d=\"");

    bool in_subpath = false;

    double current_x = 0.0;
    double current_y = 0.0;

    for (int i = 0; i < c->node_count;)
    {
        /*
         * ====================================================
         * IGNORE CLOSE DUPLICATES
         * ====================================================
         */

        bool at_subpath_end =
            (i == c->node_count - 1) ||
            (cdr_node_is_subpath_start(
                c->nodes[i + 1].type));

        if (at_subpath_end &&
            cdr_node_is_close_duplicate(c->nodes[i].type))
        {
            i++;
            continue;
        }

        /*
         * ====================================================
         * SUBPATH START
         * ====================================================
         */

        if (cdr_node_is_subpath_start(
                c->nodes[i].type))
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
                "M %.4f %.4f ",
                x,
                y);

            current_x = x;
            current_y = y;

            in_subpath = true;

            i++;
            continue;
        }

        /*
         * ====================================================
         * BEZIER ANCHOR
         * ====================================================
         *
         * Pattern:
         *
         *   BEZIER_ANCHOR
         *   HANDLE
         *   HANDLE
         *   BEZIER_SEGMENT
         *
         * In the current CDR samples, the anchor itself
         * represents the beginning of a Bezier section.
         *
         * The following two handles are collected and the
         * following BEZIER_SEGMENT marks the transition.
         */

        if (c->nodes[i].type == CDR_NODE_BEZIER_ANCHOR)
        {
            /*
             * The anchor is an on-curve point.
             */
            double anchor_x;
            double anchor_y;

            svg_curve_transform_point(
                obj,
                c->nodes[i].x,
                c->nodes[i].y,
                &anchor_x,
                &anchor_y);

            /*
             * If we have two handles after the anchor,
             * keep them as the control pair.
             */
            if (i + 2 < c->node_count &&
                cdr_node_is_handle(c->nodes[i + 1].type) &&
                cdr_node_is_handle(c->nodes[i + 2].type))
            {
                /*
                 * For now the anchor is the current on-curve
                 * point and the two handles describe the next
                 * cubic section.
                 *
                 * We do not emit a cubic yet because the
                 * endpoint is represented by the following
                 * BEZIER_SEGMENT / following geometry node.
                 */

                i++;

                continue;
            }

            /*
             * No handle pair:
             * treat anchor as an ordinary on-curve point.
             */
            fprintf(
                f,
                "L %.4f %.4f ",
                anchor_x,
                anchor_y);

            current_x = anchor_x;
            current_y = anchor_y;

            i++;
            continue;
        }

        /*
         * ====================================================
         * BEZIER SEGMENT
         * ====================================================
         *
         * Pattern observed:
         *
         *   HANDLE
         *   HANDLE
         *   BEZIER_SEGMENT
         *   HANDLE
         *   HANDLE
         *   BEZIER_SEGMENT
         *
         * We need the two previous handles and the current
         * segment marker to determine the cubic transition.
         */

        if (c->nodes[i].type == CDR_NODE_BEZIER_SEGMENT)
        {
            /*
             * Current segment marker itself contains a point.
             *
             * In the observed CDR data this point is associated
             * with the Bezier segment.
             */
            double x3, y3;

            svg_curve_transform_point(
                obj,
                c->nodes[i].x,
                c->nodes[i].y,
                &x3,
                &y3);

            /*
             * Look backwards for the two handles.
             */
            if (i >= 2 &&
                cdr_node_is_handle(c->nodes[i - 2].type) &&
                cdr_node_is_handle(c->nodes[i - 1].type))
            {
                double x1, y1;
                double x2, y2;

                svg_curve_transform_point(
                    obj,
                    c->nodes[i - 2].x,
                    c->nodes[i - 2].y,
                    &x1,
                    &y1);

                svg_curve_transform_point(
                    obj,
                    c->nodes[i - 1].x,
                    c->nodes[i - 1].y,
                    &x2,
                    &y2);

                /*
                 * Emit cubic.
                 *
                 * IMPORTANT:
                 *
                 * current_x/current_y is the starting point.
                 *
                 * handle #1 = control point 1
                 * handle #2 = control point 2
                 * segment      = endpoint
                 */
                svg_write_cubic(
                    f,
                    x1,
                    y1,
                    x2,
                    y2,
                    x3,
                    y3,
                    &current_x,
                    &current_y);

                i++;
                continue;
            }

            /*
             * No handle pair.
             */
            fprintf(
                f,
                "L %.4f %.4f ",
                x3,
                y3);

            current_x = x3;
            current_y = y3;

            i++;
            continue;
        }

        /*
         * ====================================================
         * STANDARD HANDLE HANDLE END
         * ====================================================
         *
         * Existing generic cubic support.
         *
         * HANDLE
         * HANDLE
         * END / ANCHOR
         */

        if (i + 2 < c->node_count &&
            cdr_node_is_handle(c->nodes[i].type) &&
            cdr_node_is_handle(c->nodes[i + 1].type))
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

            svg_write_cubic(
                f,
                x1,
                y1,
                x2,
                y2,
                x3,
                y3,
                &current_x,
                &current_y);

            i += 3;
            continue;
        }

        /*
         * ====================================================
         * ANCHOR WITH HANDLE
         * ====================================================
         */

        if (c->nodes[i].type ==
            CDR_NODE_ANCHOR_WITH_HANDLE)
        {
            double x, y;

            svg_curve_transform_point(
                obj,
                c->nodes[i].x,
                c->nodes[i].y,
                &x,
                &y);

            /*
             * The anchor is an on-curve point.
             */
            fprintf(
                f,
                "L %.4f %.4f ",
                x,
                y);

            current_x = x;
            current_y = y;

            i++;
            continue;
        }

        /*
         * ====================================================
         * LINE / SMOOTH / OTHER ON-CURVE NODE
         * ====================================================
         */

        double x, y;

        svg_curve_transform_point(
            obj,
            c->nodes[i].x,
            c->nodes[i].y,
            &x,
            &y);

#if SVG_USE_RELATIVE_PATH

        double dx = x - current_x;
        double dy = y - current_y;

        fprintf(
            f,
            "l %.4f %.4f ",
            dx,
            dy);

#else

        fprintf(
            f,
            "L %.4f %.4f ",
            x,
            y);

#endif

        current_x = x;
        current_y = y;

        i++;
    }

    /*
     * ========================================================
     * NO AUTOMATIC CLOSE
     * ========================================================
     */

    fprintf(f, "\" ");

    fprintf(f, "fill-rule=\"evenodd\" ");

    write_svg_style(f, obj,color_profile);

    fprintf(f, "/>\n");
}