
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"

static void write_svg_run_style(
    FILE *f,
    const CDR_Text_Run *run)
{

    fprintf(
        f,
        "fill=\"rgb(%d,%d,%d)\" ",
        run->fill_color.r,
        run->fill_color.g,
        run->fill_color.b);

    if (run->bold)
    {
        fprintf(
            f,
            "font-weight=\"bold\" ");
    }

    if (run->italic)
    {
        fprintf(
            f,
            "font-style=\"italic\" ");
    }
}

static double svg_write_text_run(
    FILE *f,
    CDR_Object *obj,
    CDR_Text *t,
    CDR_Text_Run *run,
    FT_Library library,
    double pen_x)
{

    FT_Face face;

    if (!cdr_font_open(
            run,
            &library,
            &face))
        return pen_x;

    CDR_Font_GlyphCtx ctx;

    cdr_font_init_context(
        &ctx,
        f,
        run,
        t,
        &obj->transform,
        g_page_w,
        g_page_h,
        face,
        pen_x);

    fprintf(
        f,
        "<path d=\"");

    double advance =
        cdr_font_write_svg_path(
            face,
            &ctx);

    fprintf(
        f,
        "\" ");

    write_svg_run_style(
        f,
        run);

    fprintf(
        f,
        "/>\n");

    cdr_font_close(
        library,
        face);

    return pen_x + advance;
}

void svg_write_text(
    FILE *f,
    CDR_Object *obj)
{
    CDR_Text *t = &obj->data.text;

    if (!t ||
        !t->runs ||
        t->run_count == 0)
        return;

    FT_Library library;

    if (!cdr_font_init(&library))
        return;

    double pen_x = 0.0;

    for (size_t i = 0; i < t->run_count; i++)
    {

        CDR_Text_Run *run =
            &t->runs[i];

        // printf("run %d %d %d\n",run->fill_color.r,run->fill_color.g,run->fill_color.b);
        pen_x =
            svg_write_text_run(
                f,
                obj,
                t,
                run,
                library,
                pen_x);
    }

    cdr_font_done(
        &library);
}
