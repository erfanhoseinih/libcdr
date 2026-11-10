#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "cdr.h"
#include "svg_common.h"
#include "font.h"
#include "context/context.h"

static double svg_write_text_run(FILE *f, CDR_Object *obj, CDR_Text *t, CDR_Text_Run *run, double pen_x, CDR_Context_Color_Setting *color_profile)
{
    char *buf = NULL;
    size_t len = 0;

    FILE *mem = open_memstream(&buf, &len);
    if (!mem)
        return pen_x;

    double new_pen_x = cdr_font_render_run(mem, run, t, &obj->transform, g_page_w, g_page_h, pen_x);
    fclose(mem);

    if (new_pen_x >= 0.0 && len > 0)
    {
        fprintf(f, "<path d=\"%s\" ", buf);
        write_svg_style(f, obj, color_profile, true);
        fprintf(f, "/>\n");
    }

    free(buf);

    return new_pen_x < 0.0 ? pen_x : new_pen_x;
}

void svg_write_text(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile, CDR_Version version)
{
    CDR_Text *t = &obj->data.text;
    double pen_x = 0.0;

    (void)version;

    if (!t->runs || t->run_count == 0)
        return;

    for (size_t i = 0; i < t->run_count; i++)
        pen_x = svg_write_text_run(f, obj, t, &t->runs[i], pen_x, color_profile);
}