

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"

#include "svg_common.h"

#include "context/context.h"


void write_svg_ellipse_transform(FILE *f, CDR_Object *obj)
{
    CDR_Transform *t = &obj->transform;

    double a = t->m[0];
    double b = t->m[1];
    double c = t->m[2];
    double d = t->m[3];

    double e = svg_unit(t->x);
    double ff = g_page_h - svg_unit(t->y);

    if (fabs(a - 1.0) < 1e-9 &&
        fabs(b) < 1e-9 &&
        fabs(c) < 1e-9 &&
        fabs(d - 1.0) < 1e-9 &&
        fabs(e) < 1e-9 &&
        fabs(ff) < 1e-9)
    {
        return;
    }

    fprintf(f, "transform=\"matrix(%0.10f %0.10f %0.10f %0.10f %0.10f %0.10f)\" ",
            a, b, c, d, e, ff);
}

void svg_write_ellipse(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting * color_profile,CDR_Version version)
{
    double w = fabs(svg_unit(obj->data.ellipse.width)) / 2;
    double h = fabs(svg_unit(obj->data.ellipse.height)) / 2;

    double x = svg_unit(obj->transform.x);
    double y = g_page_h - svg_unit(obj->transform.y);

    fprintf(f,
            "<ellipse rx=\"%f\" ry=\"%f\" ",
            fabs(w), fabs(h));

    // write_svg_transform(f, obj);
    write_svg_ellipse_transform(f, obj);
    write_svg_style(f, obj, color_profile ,true);
    fprintf(f, "/>\n");
}