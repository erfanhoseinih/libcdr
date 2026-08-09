#include <ft2build.h>
#include FT_FREETYPE_H

#include <stdio.h>

#include "font.h"

int cdr_font_open(const CDR_Text_Run *run, CDR_Font_Library *library, CDR_Font_Face *face)
{
    if (!run || !run->font_name)
    {
        fprintf(stderr, "cdr_font_open: no font name\n");
        return 0;
    }

    char font_path[1024];

    if (!cdr_font_locate(run->font_name, run->weight >= 700, run->italic,
                          font_path, sizeof(font_path)))
    {
        fprintf(stderr, "cdr_font_open: font not found: %s\n", run->font_name);
        return 0;
    }

    if (FT_Init_FreeType(library))
    {
        fprintf(stderr, "cdr_font_open: FT_Init_FreeType failed\n");
        return 0;
    }

    if (FT_New_Face(*library, font_path, 0, face))
    {
        fprintf(stderr, "cdr_font_open: FT_New_Face failed: %s\n", font_path);
        FT_Done_FreeType(*library);
        return 0;
    }

    cdr_font_apply_axes(*library, *face, run->text_axes, run->text_axis_count);

    return 1;
}

void cdr_font_close(CDR_Font_Library library, CDR_Font_Face face)
{
    FT_Done_Face(face);
    FT_Done_FreeType(library);
}

int cdr_font_init(CDR_Font_Library *library)
{
    if (!library)
        return 0;

    *library = NULL;

    return FT_Init_FreeType(library) == 0;
}

int cdr_font_done(CDR_Font_Library *library)
{
    if (!library || !*library)
        return 0;

    FT_Error err = FT_Done_FreeType(*library);
    *library = NULL;

    return err == 0;
}