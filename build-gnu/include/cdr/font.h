#ifndef CDR_FONT_H
#define CDR_FONT_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

#include "cdr.h"

typedef struct CDR_Text CDR_Text;
typedef struct CDR_Transform CDR_Transform;
struct FT_FaceRec_;
typedef struct FT_FaceRec_ *CDR_Font_Face;
typedef struct FT_LibraryRec_ *CDR_Font_Library;

#define CDR_FONT_AXIS_MAX_HINT 8

typedef struct CDR_Font
{
    char *family_name;

    CDR_Font_Face face;

    int is_embedded;

} CDR_Font;

typedef struct CDR_Font_GlyphCtx
{
    FILE *f;

    const char *text;
    size_t text_length;

    double scale;

    // offset شروع این run
    double pen_x_raw;

    double anchor_x;
    double anchor_y;

    double a, b, cc, d, e, ff;

    double ox, oy;

} CDR_Font_GlyphCtx;

typedef struct
{
    CDR_Font_Library library;
    CDR_Font_Face face;
} CDR_Font_Context;

int cdr_font_open(const CDR_Text_Run *run,
                  CDR_Font_Library *library,
                  CDR_Font_Face *face);

void cdr_font_close(CDR_Font_Library library,
                    CDR_Font_Face face);

void cdr_font_init_context(
    CDR_Font_GlyphCtx *ctx,
    FILE *f,
    const CDR_Text_Run *run,
    const CDR_Text *text,
    const CDR_Transform *tr,
    double page_w,
    double page_h,
    CDR_Font_Face face,
    double pen_x);

double cdr_font_write_svg_path(
    CDR_Font_Face face,
    CDR_Font_GlyphCtx *ctx);

int cdr_font_init(CDR_Font_Library *library);

int cdr_font_done(CDR_Font_Library *library);

int cdr_font_locate(const char *family, int bold, int italic, char *out_path, size_t out_size);
void cdr_font_apply_axes(CDR_Font_Library library, CDR_Font_Face face,
                          const CDR_Text_Axis *axes, size_t axes_count);
double cdr_font_render_run(FILE *f, const CDR_Text_Run *run, const CDR_Text *text,
                            const CDR_Transform *tr, double page_w, double page_h, double pen_x);

#endif