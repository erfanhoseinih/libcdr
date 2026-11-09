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

PaintFlags pdf_write_style(pdf_buf *b, CDR_Object *obj)
{
    PaintFlags pf = {0, 0};

    if (obj->fill.type != CDR_FILL_NONE)
    {
        buf_appendf(b, "%.4f %.4f %.4f rg\n",
                    obj->fill.uniform->color.r / 255.0,
                    obj->fill.uniform->color.g / 255.0,
                    obj->fill.uniform->color.b / 255.0);
        pf.has_fill = 1;
    }

    if (obj->outline.type != CDR_OUTLINE_NONE && obj->outline.width > 0)
    {
        buf_appendf(b, "%.4f %.4f %.4f RG\n",
                    obj->outline.color.r / 255.0,
                    obj->outline.color.g / 255.0,
                    obj->outline.color.b / 255.0);
        buf_appendf(b, "%.4f w\n", (obj->outline.width / 10000.0) * PT_PER_MM);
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