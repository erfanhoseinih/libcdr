#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"
#include "font.h"
#include "context/context.h"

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
        fprintf(f, "font-weight=\"bold\" ");
    }

    if (run->italic)
    {
        fprintf(f, "font-style=\"italic\" ");
    }
}

static double svg_write_text_run(
    FILE *f,
    CDR_Object *obj,
    CDR_Text *t,
    CDR_Text_Run *run,
    double pen_x)
{
    fprintf(f, "<path d=\"");

    double new_pen_x = cdr_font_render_run(
        f,
        run,
        t,
        &obj->transform,
        g_page_w,
        g_page_h,
        pen_x);

    if (new_pen_x < 0.0)
    {
        fprintf(f, "\" />\n");
        return pen_x;
    }

    fprintf(f, "\" ");

    write_svg_run_style(f, run);

    fprintf(f, "/>\n");

    return new_pen_x;
}

void svg_write_text(
    FILE *f,
    CDR_Object *obj,
    CDR_Context_Color_Setting * color_profile,CDR_Version version)
{
    CDR_Text *t = &obj->data.text;

    if (!t || !t->runs || t->run_count == 0)
        return;

    double pen_x = 0.0;

    for (size_t i = 0; i < t->run_count; i++)
    {
        CDR_Text_Run *run = &t->runs[i];

        pen_x = svg_write_text_run(f, obj, t, run, pen_x);
    }
}