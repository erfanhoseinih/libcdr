#include "pdf_internal.h"

void pdf_moveto(pdf_buf *b, double svg_x, double svg_y)
{
    buf_appendf(b, "%.4f %.4f m\n", PX(svg_x), PY(svg_y));
}

void pdf_lineto(pdf_buf *b, double svg_x, double svg_y)
{
    buf_appendf(b, "%.4f %.4f l\n", PX(svg_x), PY(svg_y));
}

void pdf_curveto(pdf_buf *b,
                 double x1, double y1,
                 double x2, double y2,
                 double x3, double y3)
{
    buf_appendf(b, "%.4f %.4f %.4f %.4f %.4f %.4f c\n",
                PX(x1), PY(y1), PX(x2), PY(y2), PX(x3), PY(y3));
}

void pdf_close(pdf_buf *b)
{
    buf_appendf(b, "h\n");
}

static bool pdf_color_to_rgb(CDR_Color col, double *r, double *g, double *b)
{
    if (col.mode == CDR_COLOR_MODE_CMYK)
        cdr_color_resolve(&col, g_pdf_color_profile ? g_pdf_color_profile->cmyk_icc : NULL);
    else if (col.mode != CDR_COLOR_MODE_RGB)
        return false;

    *r = col.r / 255.0;
    *g = col.g / 255.0;
    *b = col.b / 255.0;

    return true;
}

PaintFlags pdf_write_style(pdf_buf *b, CDR_Object *obj)
{
    PaintFlags pf = {0, 0};
    double r, g, bl;

    const CDR_Fill *fill = &obj->fill;

    if (fill->type == CDR_FILL_UNIFORM && fill->uniform &&
        !cdr_color_is_none(&fill->uniform->color) &&
        pdf_color_to_rgb(fill->uniform->color, &r, &g, &bl))
    {
        buf_appendf(b, "%.4f %.4f %.4f rg\n", r, g, bl);
        pf.has_fill = 1;
    }

    const CDR_Outline *ol = &obj->outline;

    if (ol->type != CDR_OUTLINE_NONE && ol->width > 0 &&
        !cdr_color_is_none(&ol->color) &&
        pdf_color_to_rgb(ol->color, &r, &g, &bl))
    {
        buf_appendf(b, "%.4f %.4f %.4f RG\n", r, g, bl);
        buf_appendf(b, "%.4f w\n", (ol->width / 10000.0) * PT_PER_MM);
        pf.has_stroke = 1;
    }

    return pf;
}

const char *pdf_paint_op(PaintFlags pf)
{
    if (pf.has_fill && pf.has_stroke)
        return "B";
    if (pf.has_fill)
        return "f";
    if (pf.has_stroke)
        return "S";
    return "n";
}