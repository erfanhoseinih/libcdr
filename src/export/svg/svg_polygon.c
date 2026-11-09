#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"
#include "context/context.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct
{
    CDR_Node *pts;
    size_t n;
    double xmin, xmax, ymin, ymax;
} PolyAcc;

static void poly_add(PolyAcc *acc, double x, double y, double angle)
{
    double s = sin(angle), c = cos(angle);
    double lx = x * c - y * s;
    double ly = x * s + y * c;

    if (lx < acc->xmin) acc->xmin = lx;
    if (lx > acc->xmax) acc->xmax = lx;
    if (ly < acc->ymin) acc->ymin = ly;
    if (ly > acc->ymax) acc->ymax = ly;

    acc->pts[acc->n].x = lx;
    acc->pts[acc->n].y = ly;
    acc->n++;
}

static int gcd_int(int a, int b)
{
    while (b)
    {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

/* گام چرخش بین دسته‌ها از روی نود اول و آخر (زاویه از محور بالا، ساعت‌گرد) */
static double polygon_repeat_step(const CDR_Polygon *p)
{
    double fallback = (2.0 * M_PI) / p->sides_count;

    if (p->node_count < 2)
        return fallback;

    const CDR_Node *first = &p->nodes[0];
    const CDR_Node *last = &p->nodes[p->node_count - 1];

    double d = atan2((double)last->x, (double)last->y) -
               atan2((double)first->x, (double)first->y);

    while (d <= 1e-6)
        d += 2.0 * M_PI;
    while (d > 2.0 * M_PI + 1e-6)
        d -= 2.0 * M_PI;

    return d < 1e-3 ? fallback : d;
}

/*
 * خروجی: آرایهٔ نقاط، زیرمسیرها پشت سر هم.
 * out_subpaths = تعداد زیرمسیرهای بسته؛ هر کدام out_per_sub نقطه دارد.
 */
static CDR_Node *compute_polygon_local_points(CDR_Object *obj,
                                              size_t *out_count,
                                              int *out_subpaths,
                                              size_t *out_per_sub)
{
    CDR_Polygon *p = &obj->data.polygon;
    *out_count = 0;
    *out_subpaths = 1;
    *out_per_sub = 0;

    if (p->sides_count <= 0 || p->node_count <= 0)
    {
        fprintf(stderr, "compute_polygon_local_points: invalid sides_count/node_count\n");
        return NULL;
    }

    size_t use = (p->node_count > 1) ? (size_t)p->node_count - 1 : 1;
    double step = polygon_repeat_step(p);
    double base = (2.0 * M_PI) / p->sides_count;

    int steps = (int)llround(step / base);
    if (steps < 1)
        steps = 1;

    int g = gcd_int(p->sides_count, steps);
    int per = p->sides_count / g;           /* دسته در هر زیرمسیر */

    PolyAcc acc;
    acc.n = 0;
    acc.xmin = acc.ymin = DBL_MAX;
    acc.xmax = acc.ymax = -DBL_MAX;
    acc.pts = malloc((size_t)p->sides_count * use * sizeof(CDR_Node));
    if (!acc.pts)
    {
        fprintf(stderr, "compute_polygon_local_points: malloc failed\n");
        return NULL;
    }

    /*
     * زیرمسیر s: دسته‌های s, s+g, s+2g, ...
     * دسته‌ی k با چرخش ساعت‌گرد k*step؛ اینجا k از شمارندهٔ «قدم» می‌آید:
     * دسته‌ی m ام زیرمسیر s در موقعیت زاویه‌ای (s + m*steps) * base قرار دارد.
     */
    for (int s = 0; s < g; s++)
    {
        for (int m = 0; m < per; m++)
        {
            double angle = -((double)s + (double)m * steps) * base;

            for (size_t j = 0; j < use; j++)
                poly_add(&acc, p->nodes[j].x, p->nodes[j].y, angle);
        }
    }

    double cx = (acc.xmin + acc.xmax) * 0.5;
    double cy = (acc.ymin + acc.ymax) * 0.5;

    for (size_t i = 0; i < acc.n; i++)
    {
        printf("p->scale_x %f p->scale_y %f\n",p->scale_x,p->scale_y);
        acc.pts[i].x = (acc.pts[i].x - cx) * p->scale_x;
        acc.pts[i].y = (acc.pts[i].y - cy) * p->scale_y;
    }

    *out_count = acc.n;
    *out_subpaths = g;
    *out_per_sub = (size_t)per * use;
    return acc.pts;
}

static void svg_polygon_point(FILE *f, CDR_Object *obj, double lx, double ly)
{
    double a = obj->transform.m[0];
    double b = -obj->transform.m[1];
    double cc = -obj->transform.m[2];
    double d = obj->transform.m[3];

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    double e = ox + svg_unit(obj->transform.origin_x);
    double ff = oy - svg_unit(obj->transform.origin_y);

    double slx = svg_unit(lx);
    double sly = svg_unit(ly);

    fprintf(f, "%.4f %.4f ", e + (a * slx + cc * sly), ff - (b * slx + d * sly));
}

void svg_write_polygon(FILE *f, CDR_Object *obj,
                       CDR_Context_Color_Setting *color_profile,
                       CDR_Version version)
{
    (void)version;

    size_t count = 0, per_sub = 0;
    int subpaths = 1;
    CDR_Node *pts = compute_polygon_local_points(obj, &count, &subpaths, &per_sub);

    if (!pts)
        return;

    /* چند زیرمسیر فقط با <path> ممکن است */
    fprintf(f, "<path ");
    write_svg_style(f, obj, color_profile);
    fprintf(f, "d=\"");

    for (int s = 0; s < subpaths; s++)
    {
        for (size_t i = 0; i < per_sub; i++)
        {
            fprintf(f, i == 0 ? "M " : "L ");
            svg_polygon_point(f, obj, pts[s * per_sub + i].x, pts[s * per_sub + i].y);
        }
        fprintf(f, "Z ");
    }

    fprintf(f, "\" />\n");
    free(pts);
}