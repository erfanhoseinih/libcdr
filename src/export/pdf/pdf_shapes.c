#include <math.h>
#include <float.h>
#include <stdio.h>

#include "pdf_internal.h"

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

void pdf_write_curve(pdf_buf *content, CDR_Object *obj)
{
    CDR_Curve *c = &obj->data.curve;
    CDR_Transform *t = &obj->transform;

    double a = t->m[0];
    double b = -t->m[1];
    double cc = -t->m[2];
    double d = t->m[3];
    double e = t->m[4];
    double ff = t->m[5];

    double ox = g_pdf_page_w / 2.0;
    double oy = g_pdf_page_h / 2.0;

#define TP(nx, ny, ox_out, oy_out)            \
    do                                        \
    {                                         \
        *(ox_out) = a * (nx) + cc * (ny) + e; \
        *(oy_out) = b * (nx) + d * (ny) + ff; \
    } while (0)

    PaintFlags pf = pdf_write_style(content, obj);

    bool in_subpath = false;

    for (int i = 0; i < c->node_count;)
    {
        /* نودِ آخر که فقط تکرارِ نقطه‌ی شروعِ همین زیرمسیر است -- رد کن،
           چون pdf_close() پایین همین کار را می‌کند. */
        bool at_subpath_end = (i == c->node_count - 1) ||
                               cdr_node_is_subpath_start(c->nodes[i + 1].type);
        if (at_subpath_end && cdr_node_is_close_duplicate(c->nodes[i].type))
        {
            i++;
            continue;
        }

        /* شروعِ یک زیرمسیرِ تازه: اول قبلی را ببند، بعد moveto جدید بزن. */
        if (cdr_node_is_subpath_start(c->nodes[i].type))
        {
            if (in_subpath)
                pdf_close(content);

            double rx, ry;
            TP(c->nodes[i].x, c->nodes[i].y, &rx, &ry);

            double x = svg_unit(rx) + ox;
            double y = oy - svg_unit(ry);
            pdf_moveto(content, x, y);

            in_subpath = true;
            i++;
            continue;
        }

        if (i + 2 < c->node_count && cdr_node_is_handle(c->nodes[i].type))
        {
            CDR_Node *h1 = &c->nodes[i];
            CDR_Node *h2 = &c->nodes[i + 1];
            CDR_Node *e2 = &c->nodes[i + 2];

            double rx1, ry1, rx2, ry2, rx3, ry3;
            TP(h1->x, h1->y, &rx1, &ry1);
            TP(h2->x, h2->y, &rx2, &ry2);
            TP(e2->x, e2->y, &rx3, &ry3);

            pdf_curveto(content,
                        svg_unit(rx1) + ox, oy - svg_unit(ry1),
                        svg_unit(rx2) + ox, oy - svg_unit(ry2),
                        svg_unit(rx3) + ox, oy - svg_unit(ry3));
            i += 3;
        }
        else
        {
            double rx, ry;
            TP(c->nodes[i].x, c->nodes[i].y, &rx, &ry);
            pdf_lineto(content, svg_unit(rx) + ox, oy - svg_unit(ry));
            i++;
        }
    }

#undef TP

    if (in_subpath)
        pdf_close(content);

    buf_appendf(content, "%s\n", pdf_paint_op(pf));
}

#define TP(lx, ly, ox, oy)                  \
    do                                      \
    {                                       \
        *(ox) = (a * (lx) + c * (ly)) + e;  \
        *(oy) = (b * (lx) + d * (ly)) + ff; \
    } while (0)

void pdf_write_rect(pdf_buf *content, CDR_Object *obj)
{
    CDR_Transform *t = &obj->transform;

    double w = fabs(svg_unit(obj->data.rect.width));
    double h = fabs(svg_unit(obj->data.rect.height));

    double a = t->m[0];
    double b = t->m[1];
    double c = t->m[2];
    double d = t->m[3];

    double cx = svg_unit(t->x);
    double cy = g_pdf_page_h - svg_unit(t->y);

    double half_w = w / 2.0;
    double half_h = h / 2.0;

    double e = cx - (a * half_w + c * half_h);
    double ff = cy - (b * half_w + d * half_h);

    double rx = obj->data.rect.rx > 0 ? svg_unit(obj->data.rect.rx) : 0;
    double ry = obj->data.rect.ry > 0 ? svg_unit(obj->data.rect.ry) : 0;
    if (rx > w / 2)
        rx = w / 2;
    if (ry > h / 2)
        ry = h / 2;

 
#define TP(lx, ly, ox, oy)                  \
    do                                      \
    {                                       \
        *(ox) = (a * (lx) + c * (ly)) + e;  \
        *(oy) = (b * (lx) + d * (ly)) + ff; \
    } while (0)

    PaintFlags pf = pdf_write_style(content, obj);

    if (rx <= 0 || ry <= 0)
    {
        double px, py;
        TP(0, 0, &px, &py);
        pdf_moveto(content, px, py);
        TP(w, 0, &px, &py);
        pdf_lineto(content, px, py);
        TP(w, h, &px, &py);
        pdf_lineto(content, px, py);
        TP(0, h, &px, &py);
        pdf_lineto(content, px, py);
        pdf_close(content);
    }
    else
    {
        const double k = 0.5522847498;
        double px, py, cx1, cy1, cx2, cy2;

        TP(rx, 0, &px, &py);
        pdf_moveto(content, px, py);

        TP(w - rx, 0, &px, &py);
        pdf_lineto(content, px, py);
        TP(w - rx + k * rx, 0, &cx1, &cy1);
        TP(w, ry - k * ry, &cx2, &cy2);
        TP(w, ry, &px, &py);
        pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

        TP(w, h - ry, &px, &py);
        pdf_lineto(content, px, py);
        TP(w, h - ry + k * ry, &cx1, &cy1);
        TP(w - rx + k * rx, h, &cx2, &cy2);
        TP(w - rx, h, &px, &py);
        pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

        TP(rx, h, &px, &py);
        pdf_lineto(content, px, py);
        TP(rx - k * rx, h, &cx1, &cy1);
        TP(0, h - ry + k * ry, &cx2, &cy2);
        TP(0, h - ry, &px, &py);
        pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

        TP(0, ry, &px, &py);
        pdf_lineto(content, px, py);
        TP(0, ry - k * ry, &cx1, &cy1);
        TP(rx - k * rx, 0, &cx2, &cy2);
        TP(rx, 0, &px, &py);
        pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

        pdf_close(content);
    }

#undef TP

    buf_appendf(content, "%s\n", pdf_paint_op(pf));
}

void pdf_write_ellipse(pdf_buf *content, CDR_Object *obj)
{
    CDR_Transform *t = &obj->transform;

    double w = fabs(svg_unit(obj->data.ellipse.width) / 2.0);
    double h = fabs(svg_unit(obj->data.ellipse.height) / 2.0);

    double a = t->m[0];
    double b = t->m[1];
    double c = t->m[2];
    double d = t->m[3];

    double cx = svg_unit(t->x);
    double cy = g_pdf_page_h - svg_unit(t->y);
 
    double e = cx;
    double ff = cy;

    const double k = 0.5522847498;

#define TP(lx, ly, ox, oy)                  \
    do                                      \
    {                                       \
        *(ox) = (a * (lx) + c * (ly)) + e;  \
        *(oy) = (b * (lx) + d * (ly)) + ff; \
    } while (0)

    PaintFlags pf = pdf_write_style(content, obj);

    double px, py, cx1, cy1, cx2, cy2;

    TP(w, 0, &px, &py);
    pdf_moveto(content, px, py);

    TP(w, -k * h, &cx1, &cy1);
    TP(k * w, -h, &cx2, &cy2);
    TP(0, -h, &px, &py);
    pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

    TP(-k * w, -h, &cx1, &cy1);
    TP(-w, -k * h, &cx2, &cy2);
    TP(-w, 0, &px, &py);
    pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

    TP(-w, k * h, &cx1, &cy1);
    TP(-k * w, h, &cx2, &cy2);
    TP(0, h, &px, &py);
    pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

    TP(k * w, h, &cx1, &cy1);
    TP(w, k * h, &cx2, &cy2);
    TP(w, 0, &px, &py);
    pdf_curveto(content, cx1, cy1, cx2, cy2, px, py);

    pdf_close(content);

#undef TP

    buf_appendf(content, "%s\n", pdf_paint_op(pf));
}

void pdf_write_polygon(pdf_buf *content, CDR_Object *obj)
{
    CDR_Polygon *p = &obj->data.polygon;

    double a = obj->transform.m[0];
    double b = -obj->transform.m[1];   
    double cc = -obj->transform.m[2];  
    double d = obj->transform.m[3];

    double ox = g_pdf_page_w / 2.0;
    double oy = g_pdf_page_h / 2.0;

    if (p->sides_count <= 0 || p->node_count <= 0)
    {
        fprintf(stderr, "pdf_write_polygon: invalid sides_count/node_count\n");
        return;
    }

    double step = (2.0 * M_PI) / p->sides_count;
    size_t total_points = (size_t)p->sides_count * (size_t)p->node_count;
    CDR_Node *points = malloc(total_points * sizeof(CDR_Node));
    if (!points)
    {
        fprintf(stderr, "pdf_write_polygon: malloc failed\n");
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

    double sx = p->param1;
    double sy = p->param2;
    double cx = (xmin + xmax) * 0.5;
    double cy = (ymin + ymax) * 0.5;

    double origin_x = obj->transform.origin_x;
    double origin_y = obj->transform.origin_y;

    PaintFlags pf = pdf_write_style(content, obj);

    for (size_t i = 0; i < point_count; i++)
    {
        double lx = (points[i].x - cx) * sx;
        double ly = (points[i].y - cy) * sy;

        double rx = a * lx + cc * ly + origin_x;
        double ry = b * lx + d * ly + origin_y;

        double fx = svg_unit(rx) + ox;
        double fy = oy - svg_unit(ry);

        if (i == 0)
            pdf_moveto(content, fx, fy);
        else
            pdf_lineto(content, fx, fy);
    }

    pdf_close(content);
    buf_appendf(content, "%s\n", pdf_paint_op(pf));

    free(points);
}