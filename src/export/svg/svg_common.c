#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"

double svg_unit(double v)
{
    return (v / 10000);
}

void write_svg_style(FILE *f, CDR_Object *obj)
{
    // Fill
    if (obj->style.fill.type == CDR_PAINT_NONE)
    {
        fprintf(f, "fill=\"none\" ");
    }
    else
    {
        fprintf(f, "fill=\"rgb(%d,%d,%d)\" fill-opacity=\"%f\" ",
                obj->style.fill.r, obj->style.fill.g, obj->style.fill.b,
                obj->style.fill_opacity > 0 ? obj->style.fill_opacity : 1.0);
    }

    // Stroke
    if (obj->style.stroke.type == CDR_PAINT_NONE || obj->style.stroke_width <= 0)
    {
        fprintf(f, "stroke=\"none\" ");
    }
    else
    {
        fprintf(f, "stroke=\"rgb(%d,%d,%d)\" stroke-width=\"%f\" stroke-opacity=\"%f\" ",
                obj->style.stroke.r, obj->style.stroke.g, obj->style.stroke.b,
                (obj->style.stroke_width / 10000),
                obj->style.stroke_opacity > 0 ? obj->style.stroke_opacity : 1.0);
    }
}

void write_svg_transform(FILE *f, CDR_Object *obj)
{
    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double c = obj->transform.m[2];
    double d = obj->transform.m[3];
    double e = svg_unit(obj->transform.m[4]);
    double ff = svg_unit(obj->transform.m[5]);

    /* اگر ماتریس برابر Identity باشد چیزی ننویس */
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

// static void write_svg_transform(FILE *f, CDR_Object *obj)
// {
//     int wrote = 0;

//     double a = obj->transform.m[0];
//     double b = obj->transform.m[1];
//     double cc = obj->transform.m[2];
//     double d = obj->transform.m[3];
//     double e = obj->transform.m[4];
//     double ff = obj->transform.m[5];

//     if (obj->transform.scale_x != 1.0 || obj->transform.scale_y != 1.0)
//     {
//         if (wrote) fprintf(f, " ");
//         fprintf(f, "transform=\"scale(%f,%f)\" ",
//                 obj->transform.scale_x,
//                 obj->transform.scale_y);

//         wrote = 1;
//     }

//     if (obj->transform.rotation != 0)
//     {
//         if (wrote)
//             fprintf(f, " ");
//         fprintf(f, "rotate(%f)", obj->transform.rotation);
//         wrote = 1;
//     }

//     if (wrote)
//         fprintf(f, " ");
// }