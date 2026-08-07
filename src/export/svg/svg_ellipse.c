
 
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"

#include "svg_common.h"

void svg_write_ellipse(FILE *f, CDR_Object *obj)
{
    double w = svg_unit(obj->data.ellipse.width) / 2;
    double h = svg_unit(obj->data.ellipse.height) / 2;
    w = w * obj->transform.scale_x;
    h = h * obj->transform.scale_y;

    double x = svg_unit(obj->transform.x);
    double y = g_page_h - svg_unit(obj->transform.y);

    fprintf(f,
            "<ellipse cx=\"%f\" cy=\"%f\" rx=\"%f\" ry=\"%f\" ",
            x, y, fabs(w), fabs(h));

    write_svg_transform(f, obj);
    write_svg_style(f, obj);
    fprintf(f, "/>\n");
}