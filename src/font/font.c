
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include <fontconfig/fontconfig.h>

#include "font.h"
#include "cdr.h"

static inline double svg_unit(double v)
{
    return (v / 10000);
}

static void emit_point(GlyphCtx *ctx, double design_x, double design_y, char cmd)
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
    GlyphCtx *ctx = (GlyphCtx *)user;
    emit_point(ctx, to->x, to->y, 'M');
    return 0;
}

static int gly_line_to(const FT_Vector *to, void *user)
{
    GlyphCtx *ctx = (GlyphCtx *)user;
    emit_point(ctx, to->x, to->y, 'L');
    return 0;
}

static int gly_conic_to(const FT_Vector *control, const FT_Vector *to, void *user)
{
    GlyphCtx *ctx = (GlyphCtx *)user;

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
    GlyphCtx *ctx = (GlyphCtx *)user;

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

static int find_font_file(const char *family, int bold, int italic, char *out_path, size_t out_size)
{
    FcConfig *config = FcInitLoadConfigAndFonts();
    FcPattern *pattern = FcNameParse((const FcChar8 *)family);

    FcPatternAddInteger(pattern, FC_WEIGHT, bold ? FC_WEIGHT_BOLD : FC_WEIGHT_NORMAL);
    FcPatternAddInteger(pattern, FC_SLANT, italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);

    FcConfigSubstitute(config, pattern, FcMatchPattern);
    FcDefaultSubstitute(pattern);

    FcResult result;
    FcPattern *match = FcFontMatch(config, pattern, &result);

    int ok = 0;
    if (match)
    {
        FcChar8 *file = NULL;
        if (FcPatternGetString(match, FC_FILE, 0, &file) == FcResultMatch)
        {
            strncpy(out_path, (const char *)file, out_size - 1);
            out_path[out_size - 1] = '\0';
            ok = 1;
        }
        FcPatternDestroy(match);
    }

    FcPatternDestroy(pattern);
    FcConfigDestroy(config);
    return ok;
}
static const char *font_dirs[] =
    {
#ifdef _WIN32
        "C:/Windows/Fonts",
#else
        "/usr/share/fonts",
        "/usr/local/share/fonts",
        "/usr/share/fonts/truetype",
        "/usr/share/fonts/truetype/msttcorefonts",
        "/mnt/c/Windows/Fonts", // WSL
#endif
        NULL};

#include <sys/stat.h>

static int file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

static int find_font_by_name(const char *family,
                             char *out,
                             size_t out_size)
{
    static const char *exts[] =
        {
            ".ttf",
            ".TTF",
            ".otf",
            ".OTF",
            NULL};

    char path[1024];

    for (int d = 0; font_dirs[d]; d++)
    {
        for (int e = 0; exts[e]; e++)
        {
            snprintf(path,
                     sizeof(path),
                     "%s/%s%s",
                     font_dirs[d],
                     family,
                     exts[e]);

            if (file_exists(path))
            {
                strncpy(out, path, out_size);
                return 1;
            }
        }
    }

    return 0;
}

int cdr_font_open(const CDR_Text *text,
                  FT_Library *library,
                  FT_Face *face)
{
    char font_path[1024];

    if (!find_font_by_name(text->font_name, font_path, sizeof(font_path)))
    {
        if (!find_font_file(text->font_name,
                            text->bold,
                            text->italic,
                            font_path,
                            sizeof(font_path)))
            return 0;
    }

    if (FT_Init_FreeType(library))
        return 0;

    if (FT_New_Face(*library, font_path, 0, face))
    {
        FT_Done_FreeType(*library);
        return 0;
    }

    return 1;
}
void cdr_font_close(FT_Library library,
                    FT_Face face)
{
    FT_Done_Face(face);
    FT_Done_FreeType(library);
}
void cdr_font_init_context(GlyphCtx *ctx,
                           FILE *f,
                           const CDR_Text *text,
                           const CDR_Transform *tr,
                           double page_w,
                           double page_h,
                           FT_Face face)
{
    double units = face->units_per_EM;
    if (units <= 0)
        units = 1000.0;

    double font_size_raw = text->font_size * 254.0;
    double scale = font_size_raw / units * 55;

    ctx->f = f;
    ctx->scale = scale;
    ctx->pen_x_raw = 0.0;

    ctx->anchor_x = text->x;
    ctx->anchor_y = text->y;

    ctx->a = tr->m[0];
    ctx->b = tr->m[1];
    ctx->cc = tr->m[2];
    ctx->d = tr->m[3];
    ctx->e = tr->m[4];
    ctx->ff = tr->m[5];

    ctx->ox = page_w / 2.0;
    ctx->oy = page_h / 2.0;

    ctx->text = text->text;
}

void cdr_font_write_svg_path(
    FT_Face face,
    GlyphCtx *ctx)
{
    FT_Outline_Funcs funcs =
        {
            .move_to = gly_move_to,
            .line_to = gly_line_to,
            .conic_to = gly_conic_to,
            .cubic_to = gly_cubic_to,
            .shift = 0,
            .delta = 0};

    for (const unsigned char *p = (const unsigned char *)ctx->text; *p; ++p)
    {
        FT_UInt glyph = FT_Get_Char_Index(face, *p);

        if (!glyph)
            continue;

        if (FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE))
            continue;

        FT_Outline_Decompose(&face->glyph->outline,
                             &funcs,
                             ctx);

        ctx->pen_x_raw += face->glyph->advance.x * ctx->scale;
    }
}


































// static int cdr_font_try_embedded(CDR_Context *context, const char *font_name,
//                                  int bold, int italic, FT_Face *out_face)
// {
//     for (size_t i = 0; i < context->embed_count; i++)
//     {
//         CDR_Context_Embed *embed = &context->embeds[i];

//         if (!embed->font_data || embed->font_size == 0)
//             continue;

//         FT_Face face;
//         // نکته‌ی مهم: FreeType داده رو کپی نمی‌کنه، فقط pointer نگه می‌داره؛
//         // پس embed->font_data باید تا وقتی face بسته نشده زنده بمونه.
//         if (FT_New_Memory_Face(context->ft_library,
//                                embed->font_data, (FT_Long)embed->font_size,
//                                0, &face) != 0)
//             continue;

//         int name_match = face->family_name &&
//                          strcasecmp(face->family_name, font_name) == 0;

//         if (!name_match)
//         {
//             FT_Done_Face(face);
//             continue;
//         }

//         *out_face = face;
//         return 1;
//     }

//     return 0;
// }

// static int cdr_font_try_system(CDR_Context *context, const char *font_name,
//                                int bold, int italic, FT_Face *out_face)
// {
//     char font_path[1024];

//     if (!find_font_by_name(font_name, font_path, sizeof(font_path)))
//     {
//         if (!find_font_file(font_name, bold, italic, font_path, sizeof(font_path)))
//             return 0;
//     }

//     if (FT_New_Face(context->ft_library, font_path, 0, out_face) != 0)
//         return 0;

//     return 1;
// }

// /* تابع اصلی با cache: اول توی context->fonts دنبال میگرده،
//  * اگه پیدا نشد، اول embedded امتحان می‌کنه، بعد سیستم، و نتیجه رو cache می‌کنه */
// CDR_Font *cdr_font_get(CDR_Context *context, const char *font_name,
//                        int bold, int italic)
// {
//     // ۱. جستجو در cache
//     for (size_t i = 0; i < context->font_count; i++)
//     {
//         CDR_Font *f = &context->fonts[i];
//         if (strcasecmp(f->family_name, font_name) == 0 &&
//             f->bold == bold && f->italic == italic)
//             return f;
//     }

//     // ۲. اول تلاش برای فونت embedded
//     FT_Face face = NULL;
//     int is_embedded = cdr_font_try_embedded(context, font_name, bold, italic, &face);

//     // ۳. اگه نبود، fallback به فونت سیستمی
//     if (!is_embedded)
//     {
//         if (!cdr_font_try_system(context, font_name, bold, italic, &face))
//             return NULL; // هیچ‌جا پیدا نشد
//     }

//     // ۴. grow آرایه‌ی cache
//     if (context->font_count == context->font_capacity)
//     {
//         size_t new_capacity = context->font_capacity ? context->font_capacity * 2 : 4;
//         CDR_Font *tmp = realloc(context->fonts, new_capacity * sizeof(CDR_Font));
//         if (!tmp)
//         {
//             FT_Done_Face(face);
//             return NULL;
//         }
//         context->fonts = tmp;
//         context->font_capacity = new_capacity;
//     }

//     CDR_Font *entry = &context->fonts[context->font_count++];
//     entry->family_name = strdup(font_name);
//     entry->face = face;
//     entry->is_embedded = is_embedded;
//     entry->bold = bold;
//     entry->italic = italic;

//     return entry;
// }