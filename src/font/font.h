#ifndef CDR_FONT_H
#define CDR_FONT_H

#include <stdio.h>
#include <stddef.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <fontconfig/fontconfig.h>

#include "cdr.h"

#ifdef __cplusplus
extern "C"
{
#endif

    // font.h

    typedef struct CDR_Font
    {
        char *family_name; // اسم فونت (از text->font_name یا از خودِ face)
        FT_Face face;
        int is_embedded; // 1 اگه از embed اومده، 0 اگه سیستمیه
        int bold;
        int italic;
    } CDR_Font;

    typedef struct
    {
        FILE *f;

        const char *text;

        double scale;
        double pen_x_raw;

        double anchor_x;
        double anchor_y;

        double a, b, cc, d, e, ff;

        double ox, oy;

    } GlyphCtx;

    int cdr_font_open(const CDR_Text *text,
                      FT_Library *library,
                      FT_Face *face);

    void cdr_font_close(FT_Library library,
                        FT_Face face);

    void cdr_font_init_context(GlyphCtx *ctx,
                               FILE *f,
                               const CDR_Text *text,
                               const CDR_Transform *transform,
                               double page_w,
                               double page_h,
                               FT_Face face);

    void cdr_font_write_svg_path(
        FT_Face face,
        GlyphCtx *ctx);
#ifdef __cplusplus
}
#endif

#endif