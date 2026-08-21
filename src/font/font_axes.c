#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H

#include <stdlib.h>

#include "font.h"

 
void cdr_font_apply_axes(CDR_Font_Library library, CDR_Font_Face face,
                          const CDR_Text_Axis *axes, size_t axes_count)
{
    if (!axes || axes_count == 0 || !FT_HAS_MULTIPLE_MASTERS(face))
        return;

    FT_MM_Var *mm_var = NULL;

    if (FT_Get_MM_Var(face, &mm_var) != 0)
        return;

    FT_Fixed *coords = malloc(sizeof(FT_Fixed) * mm_var->num_axis);
    if (!coords)
    {
        FT_Done_MM_Var(library, mm_var);
        return;
    }

    for (FT_UInt i = 0; i < mm_var->num_axis; i++)
    {
        coords[i] = mm_var->axis[i].def;  

        for (size_t j = 0; j < axes_count; j++)
        {
            if (axes[j].tag == (uint32_t)mm_var->axis[i].tag)
            {
                coords[i] = (FT_Fixed)(axes[j].current_value * 65536.0);
                break;
            }
        }
    }

    FT_Set_Var_Design_Coordinates(face, mm_var->num_axis, coords);

    free(coords);
    FT_Done_MM_Var(library, mm_var);
}