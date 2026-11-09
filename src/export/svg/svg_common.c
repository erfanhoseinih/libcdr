#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include "context/context.h"
#include "cdr.h"
#include "cdr.h"

double svg_unit(double v)
{
    return (v / 10000);
}

static void write_rgb(FILE *f, const char *attr, CDR_Color col, CDR_Color_Engine *engine)
{
    /* CMYK -> sRGB با ICC */
    if (col.mode == CDR_COLOR_MODE_CMYK)
    {
        cdr_color_resolve(&col, engine);
        fprintf(f, "%s=\"rgb(%d,%d,%d)\" ", attr, col.r, col.g, col.b);
    //   fprintf(stderr, "%s: C=%.2f M=%.2f Y=%.2f K=%.2f -> rgb(%d,%d,%d)\n",
    //     attr, col.c, col.m, col.y, col.k, col.r, col.g, col.b);
 
    }
    else if (col.mode == CDR_COLOR_MODE_RGB)
    {
        fprintf(f, "%s=\"rgb(%d,%d,%d)\" ", attr, col.r, col.g, col.b);
          
    }
}

static void write_svg_gradient_def(FILE *f, const CDR_Fill_Gradient *g,
                                   CDR_Color_Engine *engine)
{
    if (g->kind == CDR_GRAD_KIND_LINEAR)
    {
        /* CDR خلاف عقربه‌ی ساعت، SVG محور Y برعکس: علامت زاویه را تست کنید */
        double rad = g->angle * 3.14159265358979 / 180.0;
        fprintf(f, "<linearGradient id=\"grad_%p\" x1=\"0\" y1=\"0\" "
                   "x2=\"%.4f\" y2=\"%.4f\">\n",
                (const void *)g, cos(rad), -sin(rad));
    }
    else
        fprintf(f, "<radialGradient id=\"grad_%p\">\n", (const void *)g);

    for (size_t i = 0; i < g->count; i++)
    {
        CDR_Color c = g->stops[i].color;
        cdr_color_resolve(&c, engine);
        fprintf(f, "  <stop offset=\"%.4f\" stop-color=\"rgb(%d,%d,%d)\"/>\n",
                g->stops[i].offset, c.r, c.g, c.b);
    }
    fprintf(f, g->kind == CDR_GRAD_KIND_LINEAR ? "</linearGradient>\n"
                                               : "</radialGradient>\n");
}

void write_svg_style(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile)
{
    const CDR_Fill *fill = &obj->fill;

    /* Fill */
    if (fill->type == CDR_FILL_UNIFORM && fill->uniform &&
        !cdr_color_is_none(&fill->uniform->color))
    {
        write_rgb(f, "fill", fill->uniform->color, color_profile->cmyk_icc);
        // fprintf(f, "fill-opacity=\"%.3f\" ", fill->opacity);
    }
    else if (fill->type == CDR_FILL_GRADIENT && fill->gradient)
    {
        /* defs باید قبلاً نوشته شده باشد؛ id را از شیء بسازید */
        fprintf(f, "fill=\"url(#grad_%p)\"   ",
                (const void *)fill->gradient );
    }
    else
    {
        fprintf(f, "fill=\"none\" ");
    }

    /* Stroke */
    const CDR_Outline *ol = &obj->outline;
    if (ol->type == CDR_OUTLINE_NONE || ol->width <= 0 ||
        cdr_color_is_none(&ol->color))
    {
        fprintf(f, "stroke=\"none\" ");
    }
    else
    {
        write_rgb(f, "stroke", ol->color, color_profile->cmyk_icc);
        fprintf(f, "stroke-width=\"%f\"  ",
                ol->width / 10000.0f );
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
