#include <sys/stat.h>
#include <string.h>
#include <stdio.h>

#ifndef CDR_NO_FONTCONFIG
#include <fontconfig/fontconfig.h>
#endif

#include "font.h"

static const char *font_dirs[] =
    {
#ifdef _WIN32
        "C:/Windows/Fonts",
#else
#ifdef CDR_NO_FONTCONFIG
        "/fonts", /* WASM: virtual FS (--preload-file fonts@/fonts) */
#endif
        "/usr/share/fonts",
        "/usr/local/share/fonts",
        "/usr/share/fonts/truetype",
        "/usr/share/fonts/truetype/msttcorefonts",
        "/mnt/c/Windows/Fonts", /* WSL */
#endif
        NULL};

static int file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

static int cdr_font_locate_by_filename(const char *family, char *out, size_t out_size)
{
    static const char *exts[] = {".ttf", ".TTF", ".otf", ".OTF", NULL};
    char path[1024];

    for (int d = 0; font_dirs[d]; d++)
    {
        for (int e = 0; exts[e]; e++)
        {
            snprintf(path, sizeof(path), "%s/%s%s", font_dirs[d], family, exts[e]);

            if (file_exists(path))
            {
                strncpy(out, path, out_size - 1);
                out[out_size - 1] = '\0';
                return 1;
            }
        }
    }

    return 0;
}

#ifndef CDR_NO_FONTCONFIG

static int cdr_font_locate_by_fontconfig(const char *family, int bold, int italic,
                                         char *out, size_t out_size)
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
            strncpy(out, (const char *)file, out_size - 1);
            out[out_size - 1] = '\0';
            ok = 1;
        }
        FcPatternDestroy(match);
    }

    FcPatternDestroy(pattern);
    FcConfigDestroy(config);
    return ok;
}

#else /* CDR_NO_FONTCONFIG */

/* بدون fontconfig: یک فونت پیش‌فرض ثابت (در صورت وجود در virtual FS) */
static int cdr_font_locate_fallback(int bold, int italic, char *out, size_t out_size)
{
    static const char *candidates[] = {
        "/fonts/default.ttf",
        "/fonts/default.otf",
        NULL};

    (void)bold;
    (void)italic;

    for (int i = 0; candidates[i]; i++)
    {
        if (file_exists(candidates[i]))
        {
            strncpy(out, candidates[i], out_size - 1);
            out[out_size - 1] = '\0';
            return 1;
        }
    }

    return 0;
}

#endif

int cdr_font_locate(const char *family, int bold, int italic, char *out_path, size_t out_size)
{
    if (!family || !out_path || out_size == 0)
        return 0;

    if (cdr_font_locate_by_filename(family, out_path, out_size))
        return 1;

#ifndef CDR_NO_FONTCONFIG
    return cdr_font_locate_by_fontconfig(family, bold, italic, out_path, out_size);
#else
    return cdr_font_locate_fallback(bold, italic, out_path, out_size);
#endif
}