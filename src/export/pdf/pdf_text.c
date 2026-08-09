#define _POSIX_C_SOURCE 200809L

#include <string.h>
#include <ctype.h>

#include "pdf_internal.h"

/*
 * از cdr_font_write_svg_path() بدون تغییر استفاده می‌کنیم. خروجی
 * SVG-path اون ("M x y", "L x y", "C x1 y1 x2 y2 x3 y3", "Z") از طریق
 * open_memstream() تو یه رشته گرفته می‌شه، بعد به عملگرهای PDF ترجمه
 * می‌شه. این فرض می‌کنه دستورات M/L/C/Z مطلق و با حروف بزرگن؛ اگه
 * font.c بخواد دستورات نسبی (m/l/c) یا کمان (A) بده، پارسر پایین باید
 * گسترش پیدا کنه.
 */

static void pdf_quad_to_cubic(pdf_buf *out,
                              double cx0, double cy0,
                              double qx, double qy,
                              double ex, double ey)
{
    double c1x = cx0 + (2.0 / 3.0) * (qx - cx0);
    double c1y = cy0 + (2.0 / 3.0) * (qy - cy0);
    double c2x = ex + (2.0 / 3.0) * (qx - ex);
    double c2y = ey + (2.0 / 3.0) * (qy - ey);
    pdf_curveto(out, c1x, c1y, c2x, c2y, ex, ey);
}

static void pdf_convert_svg_path_string(pdf_buf *out, const char *svgpath)
{
    if (!svgpath)
        return;

    const char *p = svgpath;
    char cmd = 0;
    double nums[6];

    double curx = 0, cury = 0;
    double startx = 0, starty = 0;

    while (*p)
    {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
            p++;
        if (!*p)
            break;

        if (isalpha((unsigned char)*p))
        {
            cmd = *p;
            p++;
            continue;
        }

        int n = 0;
        switch (cmd)
        {
        case 'M':
        case 'L': n = 2; break;
        case 'Q': n = 4; break;
        case 'C': n = 6; break;
        default:  n = 0; break;
        }

        if (n == 0)
        {
            if (cmd == 'Z' || cmd == 'z')
            {
                pdf_close(out);
                curx = startx;
                cury = starty;
            }
            p++;
            continue;
        }

        for (int i = 0; i < n; i++)
        {
            char *end;
            nums[i] = strtod(p, &end);
            if (end == p) { n = 0; break; }
            p = end;
            while (*p == ' ' || *p == ',')
                p++;
        }
        if (n == 0)
        {
            p++;
            continue;
        }

        switch (cmd)
        {
        case 'M':
            pdf_moveto(out, nums[0], nums[1]);
            curx = startx = nums[0];
            cury = starty = nums[1];
            break;
        case 'L':
            pdf_lineto(out, nums[0], nums[1]);
            curx = nums[0];
            cury = nums[1];
            break;
        case 'Q':
            pdf_quad_to_cubic(out, curx, cury, nums[0], nums[1], nums[2], nums[3]);
            curx = nums[2];
            cury = nums[3];
            break;
        case 'C':
            pdf_curveto(out, nums[0], nums[1], nums[2], nums[3], nums[4], nums[5]);
            curx = nums[4];
            cury = nums[5];
            break;
        }
    }
}

static double pdf_write_text_run(pdf_buf *content, CDR_Object *obj,
                                  CDR_Text *t, CDR_Text_Run *run, double pen_x)
{
    CDR_Font_Library library;
    CDR_Font_Face face;

    if (!cdr_font_open(run, &library, &face))
        return pen_x;

    char *path_str = NULL;
    size_t path_len = 0;
    FILE *memf = open_memstream(&path_str, &path_len);

    if (!memf)
    {
        cdr_font_close(library, face);
        return pen_x;
    }

    CDR_Font_GlyphCtx ctx;
    cdr_font_init_context(&ctx, memf, run, t, &obj->transform, g_pdf_page_w, g_pdf_page_h, face, pen_x);

    double advance = cdr_font_write_svg_path(face, &ctx);

    fclose(memf);

    PaintFlags pf = pdf_write_style(content, obj);
    pdf_convert_svg_path_string(content, path_str);
    buf_appendf(content, "%s\n", pdf_paint_op(pf));

    free(path_str);
    cdr_font_close(library, face);

    return pen_x + advance;
}

void pdf_write_text(pdf_buf *content, CDR_Object *obj)
{
    CDR_Text *t = &obj->data.text;

    if (!t || !t->runs || t->run_count == 0)
        return;

    double pen_x = 0.0;

    for (size_t i = 0; i < t->run_count; i++)
    {
        CDR_Text_Run *run = &t->runs[i];
        pen_x = pdf_write_text_run(content, obj, t, run, pen_x);
    }
}