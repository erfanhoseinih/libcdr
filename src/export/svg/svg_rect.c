#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"
#include "context/context.h"

void write_svg_rect_transform(FILE *f, CDR_Object *obj)
{
    CDR_Transform *t = &obj->transform;

    double w = fabs(svg_unit(obj->data.rect.width));
    double h = fabs(svg_unit(obj->data.rect.height));

    double a = t->m[0];
    double b = t->m[1];
    double c = t->m[2];
    double d = t->m[3];

    double cx = svg_unit(t->x);
    double cy = g_page_h - svg_unit(t->y);

    double half_w = w / 2.0;
    double half_h = h / 2.0;

    double e = cx - (a * half_w + c * half_h);
    double ff = cy - (b * half_w + d * half_h);

    if (fabs(a - 1.0) < 1e-9 &&
        fabs(b) < 1e-9 &&
        fabs(c) < 1e-9 &&
        fabs(d - 1.0) < 1e-9 &&
        fabs(e) < 1e-9 &&
        fabs(ff) < 1e-9)
    {
        return;
    }

    fprintf(f,
            "transform=\"matrix(%0.10f %0.10f %0.10f %0.10f %0.10f %0.10f)\" ",
            a, b, c, d, e, ff);
}

static double clamp_radius(double r, double w, double h)
{
    double max = (w < h ? w : h) / 2.0;
    r = fabs(r);
    return r > max ? max : r;
}

/* یک گوشه‌ی مستطیل را به path اضافه می‌کند.
 * (cx,cy) = نقطه‌ی گوشه، (dx1,dy1) = جهت ورود، (dx2,dy2) = جهت خروج */
static void rect_corner(FILE *f, CDR_Rect_Corner_Type type, double r,
                        double cx, double cy,
                        double dx1, double dy1,
                        double dx2, double dy2)
{
    if (r <= 0)
    {
        fprintf(f, "L %.4f %.4f ", cx, cy);
        return;
    }

    /* نقطه‌ی شروع و پایان گوشه روی دو ضلع */
    double sx = cx - dx1 * r, sy = cy - dy1 * r;
    double ex = cx + dx2 * r, ey = cy + dy2 * r;

    fprintf(f, "L %.4f %.4f ", sx, sy);

    switch (type)
    {
    case CDR_RECT_CORNER_CHAMFERED:
        fprintf(f, "L %.4f %.4f ", ex, ey);
        break;

    case CDR_RECT_CORNER_SCALLOPED: /* قوس مقعر: sweep برعکس */
        fprintf(f, "A %.4f %.4f 0 0 0 %.4f %.4f ", r, r, ex, ey);
        break;

    case CDR_RECT_CORNER_ROUNDED:
    default:
        fprintf(f, "A %.4f %.4f 0 0 1 %.4f %.4f ", r, r, ex, ey);
        break;
    }
}

void svg_write_rect(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *engine, CDR_Version version)
{
    const CDR_Rect *r = &obj->data.rect;
    const CDR_Transform *t = &obj->transform;

    /* scale = طول ستون‌های ماتریس */
    double sx = hypot(t->m[0], t->m[1]);
    double sy = hypot(t->m[2], t->m[3]);
    if (sx < 1e-12)
        sx = 1.0;
    if (sy < 1e-12)
        sy = 1.0;

    double w = fabs(svg_unit(r->width)) * sx;
    double h = fabs(svg_unit(r->height)) * sy;

    /* scale روی شعاع گوشه‌ها (برای scale یکنواخت دقیق است) */
    double rs = sqrt(sx * sy) * 1.0;

    double tl, tr, br, bl;

    if (version > CDR_VER_1400)
    {
        tl = clamp_radius(svg_unit(r->tl) * rs, w, h);
        tr = clamp_radius(svg_unit(r->tr) * rs, w, h);
        br = clamp_radius(svg_unit(r->br) * rs, w, h);
        bl = clamp_radius(svg_unit(r->bl) * rs, w, h);
    }
    else
    {
        tl =  (svg_unit(r->tl) * rs );
        tr =  (svg_unit(r->tr) * rs );
        br =  (svg_unit(r->br) * rs );
        bl =  (svg_unit(r->bl) * rs );
    }

    int uniform_rounded = (r->corner == CDR_RECT_CORNER_ROUNDED) &&
                          tl == tr && tr == br && br == bl;

    if (uniform_rounded)
    {
        fprintf(f, "<rect width=\"%0.2f\" height=\"%0.2f\" ", w, h);
        if (tl > 0)
            fprintf(f, "rx=\"%f\" ry=\"%f\" ", tl, tl);
    }
    else
    {
        fprintf(f, "<path d=\"M %.4f 0 ", tl);
        rect_corner(f, r->corner, tr, w, 0, 1, 0, 0, 1);
        rect_corner(f, r->corner, br, w, h, 0, 1, -1, 0);
        rect_corner(f, r->corner, bl, 0, h, -1, 0, 0, -1);
        rect_corner(f, r->corner, tl, 0, 0, 0, -1, 1, 0);
        fprintf(f, "Z\" ");
    }

    /* ماتریس بدون scale (فقط rotation) */
    double a = t->m[0] / sx;
    double b = t->m[1] / sx;
    double c = t->m[2] / sy;
    double d = t->m[3] / sy;

    double cx = svg_unit(t->x);
    double cy = g_page_h - svg_unit(t->y);

    double e = cx - (a * w / 2.0 + c * h / 2.0);
    double ff = cy - (b * w / 2.0 + d * h / 2.0);

    if (!(fabs(a - 1.0) < 1e-9 && fabs(b) < 1e-9 &&
          fabs(c) < 1e-9 && fabs(d - 1.0) < 1e-9 &&
          fabs(e) < 1e-9 && fabs(ff) < 1e-9))
    {
        fprintf(f,
                "transform=\"matrix(%0.10f %0.10f %0.10f %0.10f %0.10f %0.10f)\" ",
                a, b, c, d, e, ff);
    }

    write_svg_style(f, obj, engine ,true);
    fprintf(f, "/>\n");
}