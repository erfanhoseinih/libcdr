#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <stdio.h>

#include "font.h"

static inline double svg_unit(double v)
{
    return (v / 10000.0);
}

static void emit_point(CDR_Font_GlyphCtx *ctx, double design_x, double design_y, char cmd)
{
    double local_x = ctx->anchor_x + ctx->pen_x_raw + design_x * ctx->scale;
    double local_y = ctx->anchor_y + design_y * ctx->scale;

    double rx = ctx->a * local_x + ctx->cc * local_y + ctx->e;
    double ry = ctx->b * local_x + ctx->d * local_y + ctx->ff;

    double fx = svg_unit(rx) + ctx->ox;
    double fy = ctx->oy - svg_unit(ry);

    fprintf(ctx->f, "%c %.4f %.4f ", cmd, fx, fy);
}

static int gly_move_to(const FT_Vector *to, void *user)
{
    emit_point((CDR_Font_GlyphCtx *)user, to->x, to->y, 'M');
    return 0;
}

static int gly_line_to(const FT_Vector *to, void *user)
{
    emit_point((CDR_Font_GlyphCtx *)user, to->x, to->y, 'L');
    return 0;
}

static int gly_conic_to(const FT_Vector *control, const FT_Vector *to, void *user)
{
    CDR_Font_GlyphCtx *ctx = (CDR_Font_GlyphCtx *)user;

    double local_cx = ctx->anchor_x + ctx->pen_x_raw + control->x * ctx->scale;
    double local_cy = ctx->anchor_y + control->y * ctx->scale;
    double local_ex = ctx->anchor_x + ctx->pen_x_raw + to->x * ctx->scale;
    double local_ey = ctx->anchor_y + to->y * ctx->scale;

    double rcx = ctx->a * local_cx + ctx->cc * local_cy + ctx->e;
    double rcy = ctx->b * local_cx + ctx->d * local_cy + ctx->ff;
    double rex = ctx->a * local_ex + ctx->cc * local_ey + ctx->e;
    double rey = ctx->b * local_ex + ctx->d * local_ey + ctx->ff;

    fprintf(ctx->f, "Q %.4f %.4f %.4f %.4f ",
            svg_unit(rcx) + ctx->ox, ctx->oy - svg_unit(rcy),
            svg_unit(rex) + ctx->ox, ctx->oy - svg_unit(rey));
    return 0;
}

static int gly_cubic_to(const FT_Vector *c1, const FT_Vector *c2, const FT_Vector *to, void *user)
{
    CDR_Font_GlyphCtx *ctx = (CDR_Font_GlyphCtx *)user;

    double lx1 = ctx->anchor_x + ctx->pen_x_raw + c1->x * ctx->scale;
    double ly1 = ctx->anchor_y + c1->y * ctx->scale;
    double lx2 = ctx->anchor_x + ctx->pen_x_raw + c2->x * ctx->scale;
    double ly2 = ctx->anchor_y + c2->y * ctx->scale;
    double lx3 = ctx->anchor_x + ctx->pen_x_raw + to->x * ctx->scale;
    double ly3 = ctx->anchor_y + to->y * ctx->scale;

    double rx1 = ctx->a * lx1 + ctx->cc * ly1 + ctx->e, ry1 = ctx->b * lx1 + ctx->d * ly1 + ctx->ff;
    double rx2 = ctx->a * lx2 + ctx->cc * ly2 + ctx->e, ry2 = ctx->b * lx2 + ctx->d * ly2 + ctx->ff;
    double rx3 = ctx->a * lx3 + ctx->cc * ly3 + ctx->e, ry3 = ctx->b * lx3 + ctx->d * ly3 + ctx->ff;

    fprintf(ctx->f, "C %.4f %.4f %.4f %.4f %.4f %.4f ",
            svg_unit(rx1) + ctx->ox, ctx->oy - svg_unit(ry1),
            svg_unit(rx2) + ctx->ox, ctx->oy - svg_unit(ry2),
            svg_unit(rx3) + ctx->ox, ctx->oy - svg_unit(ry3));
    return 0;
}

/*
 * cdr_font_write_svg_path
 *
 * روی کاراکترهای run حلقه می‌زند، outline هر گلیف را (از طریق
 * FT_Outline_Decompose) به مسیر SVG تبدیل و مستقیم در ctx->f می‌نویسد.
 * pen_x_raw را جلو می‌برد تا برای run بعدی (اگر بود) قابل استفاده باشد.
 *
 * برمی‌گرداند: طول کل پیشروی قلم (advance) برای این run.
 */
double cdr_font_write_svg_path(CDR_Font_Face face, CDR_Font_GlyphCtx *ctx)
{
    FT_Outline_Funcs funcs =
        {
            .move_to = gly_move_to,
            .line_to = gly_line_to,
            .conic_to = gly_conic_to,
            .cubic_to = gly_cubic_to,
            .shift = 0,
            .delta = 0};

    double start_x = ctx->pen_x_raw;
    size_t len = ctx->text_length;

    for (size_t i = 0; i < len; i++)
    {
        unsigned char c = ctx->text[i];

        FT_UInt glyph = FT_Get_Char_Index(face, c);
        if (!glyph)
            continue;

        if (FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE))
            continue;

        FT_Outline_Decompose(&face->glyph->outline, &funcs, ctx);

        ctx->pen_x_raw += face->glyph->advance.x * ctx->scale;
    }

    return ctx->pen_x_raw - start_x;
}