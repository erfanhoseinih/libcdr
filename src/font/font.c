

#include "font.h"

double cdr_font_render_run(
    FILE *f,
    const CDR_Text_Run *run,
    const CDR_Text *text,
    const CDR_Transform *tr,
    double page_w,
    double page_h,
    double pen_x)
{
    CDR_Font_Library library;
    CDR_Font_Face face;

    if (!cdr_font_open(run, &library, &face))
        return -1.0;

    CDR_Font_GlyphCtx ctx;
    cdr_font_init_context(&ctx, f, run, text, tr, page_w, page_h, face, pen_x);

    cdr_font_write_svg_path(face, &ctx);

    double new_pen_x = ctx.pen_x_raw;

    cdr_font_close(library, face);

    return new_pen_x;
}
 