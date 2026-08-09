#include <ft2build.h>
#include FT_FREETYPE_H

#include "font.h"

/*
 * cdr_font_init_context
 *
 * یک CDR_Font_GlyphCtx را برای رسم یک run از متن آماده می‌کند: مقیاس
 * (design units فونت → واحد داخلی سند)، انکر (نقطه‌ی مرجع متن)، ماتریس
 * transform (با علامت b/c معکوس‌شده برای هماهنگی با Y-down هنگام
 * نوشتن به فرمت خروجی)، و موقعیت شروع قلم (pen_x) که بین run های
 * پی‌درپی منتقل می‌شود.
 */
void cdr_font_init_context(
    CDR_Font_GlyphCtx *ctx,
    FILE *f,
    const CDR_Text_Run *run,
    const CDR_Text *text,
    const CDR_Transform *tr,
    double page_w,
    double page_h,
    CDR_Font_Face face,
    double pen_x)
{
    double units = face->units_per_EM;

    if (units <= 0)
        units = 1000.0;

    double font_size_raw = run->font_size * 254.0;

    ctx->f = f;

    ctx->scale = font_size_raw / units * 55;

    /* pen_x ورودی، موقعیت شروع این run است (برای run های بعد از اولی) */
    ctx->pen_x_raw = pen_x;

    ctx->anchor_x = text->x;
    ctx->anchor_y = text->y;

    ctx->a = tr->m[0];
    ctx->b = -tr->m[1];
    ctx->cc = -tr->m[2];
    ctx->d = tr->m[3];
    ctx->e = tr->m[4];
    ctx->ff = tr->m[5];

    ctx->ox = page_w / 2.0;
    ctx->oy = page_h / 2.0;

    ctx->text = run->text;
    ctx->text_length = run->length;
}


// void cdr_font_init_context(
//     CDR_Font_GlyphCtx *ctx,
//     FILE *f,
//     const CDR_Text_Run *run,
//     const CDR_Text *text,
//     const CDR_Transform *tr,
//     double page_w,
//     double page_h,
//     CDR_Font_Face face,
//     double pen_x)
// {
//     double units = face->units_per_EM;

//     if (units <= 0)
//         units = 1000.0;

//     double font_size_raw =
//         run->font_size * 254.0;

//     ctx->f = f;

//     ctx->scale =
//         font_size_raw / units * 55;

//     ctx->pen_x_raw = 0.0;

//     ctx->anchor_x = text->x;
//     ctx->anchor_y = text->y;

//     ctx->a = tr->m[0];
//     ctx->b = -tr->m[1];
//     ctx->cc = -tr->m[2];
//     ctx->d = tr->m[3];
//     ctx->e = tr->m[4];
//     ctx->ff = tr->m[5];

//     ctx->ox = page_w / 2.0;
//     ctx->oy = page_h / 2.0;

//     ctx->text = run->text;
//     ctx->text_length = run->length;
// }