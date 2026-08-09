// #include <ft2build.h>
// #include FT_FREETYPE_H
// #include FT_OUTLINE_H
// #include FT_MULTIPLE_MASTERS_H

// #include <fontconfig/fontconfig.h>
// #include <string.h>
// #include <stdlib.h>
// #include <sys/stat.h>

// #include "font.h"
// #include "object.h"

// static const char *font_dirs[] =
//     {
// #ifdef _WIN32
//         "C:/Windows/Fonts",
// #else
//         "/usr/share/fonts",
//         "/usr/local/share/fonts",
//         "/usr/share/fonts/truetype",
//         "/usr/share/fonts/truetype/msttcorefonts",
//         "/mnt/c/Windows/Fonts", // WSL
// #endif
//         NULL};

// #include <sys/stat.h>

// static inline double svg_unit(double v)
// {
//     return (v / 10000);
// }

// static void emit_point(CDR_Font_GlyphCtx *ctx, double design_x, double design_y, char cmd)
// {
//     double local_x = ctx->anchor_x + ctx->pen_x_raw + design_x * ctx->scale;
//     double local_y = ctx->anchor_y + design_y * ctx->scale;

//     double rx = ctx->a * local_x + ctx->cc * local_y + ctx->e;
//     double ry = ctx->b * local_x + ctx->d * local_y + ctx->ff;

//     double fx = svg_unit(rx) + ctx->ox;
//     double fy = ctx->oy - svg_unit(ry);

//     fprintf(ctx->f, "%c %.4f %.4f ", cmd, fx, fy);
// }

// static int gly_move_to(const FT_Vector *to, void *user)
// {
//     CDR_Font_GlyphCtx *ctx = (CDR_Font_GlyphCtx *)user;
//     emit_point(ctx, to->x, to->y, 'M');
//     return 0;
// }

// static int gly_line_to(const FT_Vector *to, void *user)
// {
//     CDR_Font_GlyphCtx *ctx = (CDR_Font_GlyphCtx *)user;
//     emit_point(ctx, to->x, to->y, 'L');
//     return 0;
// }

// static int gly_conic_to(const FT_Vector *control, const FT_Vector *to, void *user)
// {
//     CDR_Font_GlyphCtx *ctx = (CDR_Font_GlyphCtx *)user;

//     double local_cx = ctx->anchor_x + ctx->pen_x_raw + control->x * ctx->scale;
//     double local_cy = ctx->anchor_y + control->y * ctx->scale;
//     double local_ex = ctx->anchor_x + ctx->pen_x_raw + to->x * ctx->scale;
//     double local_ey = ctx->anchor_y + to->y * ctx->scale;

//     double rcx = ctx->a * local_cx + ctx->cc * local_cy + ctx->e;
//     double rcy = ctx->b * local_cx + ctx->d * local_cy + ctx->ff;
//     double rex = ctx->a * local_ex + ctx->cc * local_ey + ctx->e;
//     double rey = ctx->b * local_ex + ctx->d * local_ey + ctx->ff;

//     fprintf(ctx->f, "Q %.4f %.4f %.4f %.4f ",
//             svg_unit(rcx) + ctx->ox, ctx->oy - svg_unit(rcy),
//             svg_unit(rex) + ctx->ox, ctx->oy - svg_unit(rey));
//     return 0;
// }

// static int gly_cubic_to(const FT_Vector *c1, const FT_Vector *c2, const FT_Vector *to, void *user)
// {
//     CDR_Font_GlyphCtx *ctx = (CDR_Font_GlyphCtx *)user;

//     double lx1 = ctx->anchor_x + ctx->pen_x_raw + c1->x * ctx->scale;
//     double ly1 = ctx->anchor_y + c1->y * ctx->scale;
//     double lx2 = ctx->anchor_x + ctx->pen_x_raw + c2->x * ctx->scale;
//     double ly2 = ctx->anchor_y + c2->y * ctx->scale;
//     double lx3 = ctx->anchor_x + ctx->pen_x_raw + to->x * ctx->scale;
//     double ly3 = ctx->anchor_y + to->y * ctx->scale;

//     double rx1 = ctx->a * lx1 + ctx->cc * ly1 + ctx->e, ry1 = ctx->b * lx1 + ctx->d * ly1 + ctx->ff;
//     double rx2 = ctx->a * lx2 + ctx->cc * ly2 + ctx->e, ry2 = ctx->b * lx2 + ctx->d * ly2 + ctx->ff;
//     double rx3 = ctx->a * lx3 + ctx->cc * ly3 + ctx->e, ry3 = ctx->b * lx3 + ctx->d * ly3 + ctx->ff;

//     fprintf(ctx->f, "C %.4f %.4f %.4f %.4f %.4f %.4f ",
//             svg_unit(rx1) + ctx->ox, ctx->oy - svg_unit(ry1),
//             svg_unit(rx2) + ctx->ox, ctx->oy - svg_unit(ry2),
//             svg_unit(rx3) + ctx->ox, ctx->oy - svg_unit(ry3));
//     return 0;
// }

// static int find_font_file(const char *family, int bold, int italic, char *out_path, size_t out_size)
// {
//     FcConfig *config = FcInitLoadConfigAndFonts();
//     FcPattern *pattern = FcNameParse((const FcChar8 *)family);

//     FcPatternAddInteger(pattern, FC_WEIGHT, bold ? FC_WEIGHT_BOLD : FC_WEIGHT_NORMAL);
//     FcPatternAddInteger(pattern, FC_SLANT, italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);

//     FcConfigSubstitute(config, pattern, FcMatchPattern);
//     FcDefaultSubstitute(pattern);

//     FcResult result;
//     FcPattern *match = FcFontMatch(config, pattern, &result);

//     int ok = 0;
//     if (match)
//     {
//         FcChar8 *file = NULL;
//         if (FcPatternGetString(match, FC_FILE, 0, &file) == FcResultMatch)
//         {
//             strncpy(out_path, (const char *)file, out_size - 1);
//             out_path[out_size - 1] = '\0';
//             ok = 1;
//         }
//         FcPatternDestroy(match);
//     }

//     FcPatternDestroy(pattern);
//     FcConfigDestroy(config);
//     return ok;
// }

// static int file_exists(const char *path)
// {
//     struct stat st;
//     return stat(path, &st) == 0;
// }

// static int find_font_by_name(const char *family,
//                              char *out,
//                              size_t out_size)
// {
//     static const char *exts[] =
//         {
//             ".ttf",
//             ".TTF",
//             ".otf",
//             ".OTF",
//             NULL};

//     char path[1024];

//     for (int d = 0; font_dirs[d]; d++)
//     {
//         for (int e = 0; exts[e]; e++)
//         {
//             snprintf(path,
//                      sizeof(path),
//                      "%s/%s%s",
//                      font_dirs[d],
//                      family,
//                      exts[e]);

//             if (file_exists(path))
//             {
//                 strncpy(out, path, out_size);
//                 return 1;
//             }
//         }
//     }

//     return 0;
// }

// int cdr_font_open(
//     const CDR_Text_Run *run,
//     CDR_Font_Library *library,
//     CDR_Font_Face *face)
// {

//     if (!run || !run->font_name)
//     {
//         printf("NO FONT NAME\n");
//         return 0;
//     }

//     char font_path[1024];

//     if (!find_font_by_name(
//             run->font_name,
//             font_path,
//             sizeof(font_path)))
//     {

//         printf("fontconfig failed, fallback\n");

//         if (!find_font_file(
//                 run->font_name,
//                 run->weight >= 700,
//                 run->italic,
//                 font_path,
//                 sizeof(font_path)))
//         {
//             printf("FONT NOT FOUND\n");
//             return 0;
//         }
//     }

//     if (FT_Init_FreeType(library))
//     {
//         printf("FT INIT FAILED\n");
//         return 0;
//     }

//     if (FT_New_Face(
//             *library,
//             font_path,
//             0,
//             face))
//     {
//         printf("FT NEW FACE FAILED\n");

//         FT_Done_FreeType(*library);
//         return 0;
//     }
//     /* اعمال axes روی instance فونت (variable fonts) */
//     if (run->text_axes && run->text_axis_count > 0 &&
//         FT_HAS_MULTIPLE_MASTERS(*face))
//     {
//         FT_MM_Var *mm_var = NULL;

//         if (FT_Get_MM_Var(*face, &mm_var) == 0)
//         {
//             FT_Fixed *coords = malloc(sizeof(FT_Fixed) * mm_var->num_axis);

//             for (FT_UInt i = 0; i < mm_var->num_axis; i++)
//             {
//                 coords[i] = mm_var->axis[i].def;

//                 for (size_t j = 0; j < run->text_axis_count; j++)
//                 {
//                     if (run->text_axes[j].tag == (uint32_t)mm_var->axis[i].tag)
//                     {
//                         coords[i] = (FT_Fixed)(run->text_axes[j].current_value * 65536.0);
//                         break;
//                     }
//                 }
//             }

//             FT_Set_Var_Design_Coordinates(*face, mm_var->num_axis, coords);

//             free(coords);
//             FT_Done_MM_Var(*library, mm_var);
//         }
//     }

//     return 1;
// }

// void cdr_font_close(CDR_Font_Library library,
//                     CDR_Font_Face face)
// {
//     FT_Done_Face(face);
//     FT_Done_FreeType(library);
// }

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

// double cdr_font_write_svg_path(
//     CDR_Font_Face face,
//     CDR_Font_GlyphCtx *ctx)
// {
//     FT_Outline_Funcs funcs =
//         {
//             .move_to = gly_move_to,
//             .line_to = gly_line_to,
//             .conic_to = gly_conic_to,
//             .cubic_to = gly_cubic_to,
//             .shift = 0,
//             .delta = 0};

//     double start_x = ctx->pen_x_raw;

//     size_t len = ctx->text_length;

//     for (size_t i = 0; i < len; i++)
//     {
//         unsigned char c = ctx->text[i];

//         FT_UInt glyph =
//             FT_Get_Char_Index(face, c);

//         if (!glyph)
//             continue;

//         if (FT_Load_Glyph(
//                 face,
//                 glyph,
//                 FT_LOAD_NO_SCALE))
//             continue;

//         FT_Outline_Decompose(
//             &face->glyph->outline,
//             &funcs,
//             ctx);

//         ctx->pen_x_raw +=
//             face->glyph->advance.x * ctx->scale;
//     }

//     return ctx->pen_x_raw - start_x;
// }

// int cdr_font_init(CDR_Font_Library *library)
// {
//     if (!library)
//         return 0;

//     *library = NULL;

//     FT_Error err = FT_Init_FreeType(library);

//     return err == 0;
// }

// int cdr_font_done(CDR_Font_Library *library)
// {
//     if (!library || !*library)
//         return 0;

//     FT_Error err = FT_Done_FreeType(*library);

//     *library = NULL;

//     return err == 0;
// }









#include "font.h"

/*
 * cdr_font_render_run
 *
 * نقطه‌ی ورود سطح بالا برای رسم یک CDR_Text_Run: فونت را پیدا و باز
 * می‌کند (با اعمال axes اگر variable باشد)، context رسم را می‌سازد،
 * مسیر SVG هر گلیف را می‌نویسد، و در پایان face را می‌بندد.
 *
 * pen_x: موقعیت شروع قلم برای این run (۰ برای اولین run؛ برای run های
 *        بعدی، مقدار برگشتی همین تابع از run قبلی).
 *
 * برمی‌گرداند: مقدار جدید pen_x (برای پاس دادن به run بعدی)، یا -1.0
 *              اگر فونت باز نشد.
 */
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