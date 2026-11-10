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
           type == CDR_NODE_START_CLOSE_FLAG ||     // جدید: شروع common shape
           type == CDR_NODE_START_CLOSE_DIRECT ||
           type == CDR_NODE_START_CLOSE_DUPLICATE ||
           type == CDR_NODE_START_CLOSE_CUSP;
}

// جدید: نقاط کمکی common shape (وسط ضلع‌ها) که جزو مسیر نیستند
static bool cdr_node_is_aux(CDR_Node_Type type)
{
    return type == CDR_NODE_NONE;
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
static void svg_node_point(CDR_Object *obj, const CDR_Node *n, double *x, double *y)
{
    svg_curve_transform_point(obj, n->x, n->y, x, y);
}

static bool cdr_subpath_is_closed(const CDR_Node *n, int count, int start)
{
    for (int k = start; k < count; k++)
    {
        if (k > start && cdr_node_is_subpath_start(n[k].type))
            break;

        if (n[k].type & 0x08)
            return true;
    }

    return false;
}

static void cdr_curve_scan_closed(const CDR_Curve *c, bool *has_closed, bool *has_open)
{
    *has_closed = false;
    *has_open = false;

    for (int i = 0; i < c->node_count; i++)
    {
        if (i != 0 && !cdr_node_is_subpath_start(c->nodes[i].type))
            continue;

        if (cdr_subpath_is_closed(c->nodes, c->node_count, i))
            *has_closed = true;
        else
            *has_open = true;
    }
}

static void svg_write_path_data(FILE *f, CDR_Object *obj, bool want_closed)
{
    CDR_Curve *c = &obj->data.curve;
    CDR_Node *n = c->nodes;

    bool skip = false;
    bool in_common_subpath = false;

    double current_x = 0.0, current_y = 0.0;
    double start_x = 0.0, start_y = 0.0;

    for (int i = 0; i < c->node_count;)
    {
        CDR_Node_Type type = n[i].type;
        double x, y, x1, y1, x2, y2, x3, y3;

        /* decide per subpath whether it belongs to this pass */
        if (i == 0 || cdr_node_is_subpath_start(type))
            skip = cdr_subpath_is_closed(n, c->node_count, i) != want_closed;

        if (skip || cdr_node_is_aux(type))
        {
            i++;
            continue;
        }

        /* ignore close duplicates */
        bool at_subpath_end = (i == c->node_count - 1) || cdr_node_is_subpath_start(n[i + 1].type);

        if (at_subpath_end && cdr_node_is_close_duplicate(type))
        {
            i++;
            continue;
        }

        /* subpath start */
        if (cdr_node_is_subpath_start(type))
        {
            svg_node_point(obj, &n[i], &x, &y);
            fprintf(f, "M %.4f %.4f ", x, y);

            current_x = start_x = x;
            current_y = start_y = y;
            in_common_subpath = (type == CDR_NODE_START_CLOSE_FLAG);

            i++;
            continue;
        }

        /* common shape close: last node duplicates the start point */
        if (in_common_subpath && type == CDR_NODE_END_CLOSE_DIRECT)
        {
            fprintf(f, "Z ");

            current_x = start_x;
            current_y = start_y;
            in_common_subpath = false;

            i++;
            continue;
        }

        /* bezier anchor: skipped when followed by two handles */
        if (type == CDR_NODE_BEZIER_ANCHOR)
        {
            if (i + 2 < c->node_count && cdr_node_is_handle(n[i + 1].type) && cdr_node_is_handle(n[i + 2].type))
            {
                i++;
                continue;
            }

            svg_node_point(obj, &n[i], &x, &y);
            fprintf(f, "L %.4f %.4f ", x, y);

            current_x = x;
            current_y = y;

            i++;
            continue;
        }

        /* bezier segment: uses the two previous handles */
        if (type == CDR_NODE_BEZIER_SEGMENT)
        {
            svg_node_point(obj, &n[i], &x3, &y3);

            if (i >= 2 && cdr_node_is_handle(n[i - 2].type) && cdr_node_is_handle(n[i - 1].type))
            {
                svg_node_point(obj, &n[i - 2], &x1, &y1);
                svg_node_point(obj, &n[i - 1], &x2, &y2);
                svg_write_cubic(f, x1, y1, x2, y2, x3, y3, &current_x, &current_y);
            }
            else
            {
                fprintf(f, "L %.4f %.4f ", x3, y3);
                current_x = x3;
                current_y = y3;
            }

            i++;
            continue;
        }

        /* handle, handle, end */
        if (i + 2 < c->node_count && cdr_node_is_handle(type) && cdr_node_is_handle(n[i + 1].type))
        {
            svg_node_point(obj, &n[i], &x1, &y1);
            svg_node_point(obj, &n[i + 1], &x2, &y2);
            svg_node_point(obj, &n[i + 2], &x3, &y3);
            svg_write_cubic(f, x1, y1, x2, y2, x3, y3, &current_x, &current_y);

            i += 3;
            continue;
        }

        /* line / smooth / anchor with handle / other on-curve node */
        svg_node_point(obj, &n[i], &x, &y);

#if SVG_USE_RELATIVE_PATH
        fprintf(f, "l %.4f %.4f ", x - current_x, y - current_y);
#else
        fprintf(f, "L %.4f %.4f ", x, y);
#endif

        current_x = x;
        current_y = y;

        i++;
    }
}

void svg_write_path(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile, CDR_Version version)
{
    bool has_closed, has_open;
    cdr_curve_scan_closed(&obj->data.curve, &has_closed, &has_open);

    for (int pass = 0; pass < 2; pass++)
    {
        bool closed = (pass == 0);

        if (closed ? !has_closed : !has_open)
            continue;

        fprintf(f, "<path d=\"");
        svg_write_path_data(f, obj, closed);
        fprintf(f, "\" fill-rule=\"evenodd\" ");
        write_svg_style(f, obj, color_profile, closed);
        fprintf(f, "/>\n");
    }
}