#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

void write_svg_rect_transform(FILE *f, CDR_Object *obj)
{
    CDR_Transform *t = &obj->transform;

    double w = fabs(svg_unit(obj->data.rect.width));
    double h = fabs(svg_unit(obj->data.rect.height));

    // double w = fabs(svg_unit(t->w));
    // double h = fabs(svg_unit(t->h));

    // printf("write_svg_rect_transform: w=%f h=%f  w=%f h=%f  w=%f h=%f\n", w, h,
    //        svg_unit(t->w), svg_unit(t->h),
    //        svg_unit(t->bbox_width), svg_unit(t->bbox_height));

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

void svg_write_rect(FILE *f, CDR_Object *obj)
{
    double w = fabs(svg_unit(obj->data.rect.width));
    double h = fabs(svg_unit(obj->data.rect.height));

    fprintf(f, "<rect ");
    fprintf(f, " width=\"%0.2f\" height=\"%0.2f\" ", w, h);

    if (obj->data.rect.rx > 0)
        fprintf(f, "rx=\"%f\" ry=\"%f\" ",
                svg_unit(obj->data.rect.rx),
                svg_unit(obj->data.rect.ry));

    write_svg_rect_transform(f, obj);
    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}