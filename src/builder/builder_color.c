/* builder_color.c */
#include <string.h>
#include "builder_color.h"
#include "color/icc.h"
#include "io/io.h"

int cdr_builder_color_init(CDR_Context_Color_Setting *color)
{
    if (!color)
        return -1;

    if (color->cmyk_icc)
    {
        cdr_icc_destroy(color->cmyk_icc);
        color->cmyk_icc = NULL;
    }

    if (color->cmyk_icc_data.data && color->cmyk_icc_data.size > 0)
        color->cmyk_icc = cdr_icc_init(color->cmyk_icc_data.data,
                                       color->cmyk_icc_data.size);

#if CDR_EMBED_ICC_SWOP
    if (!color->cmyk_icc)
        color->cmyk_icc = cdr_icc_init_default();
#endif

    return color->cmyk_icc ? 0 : -1;
}

void cdr_color_free(CDR_Context_Color_Setting *color)
{
    if (!color)
        return;

    if (color->rgb_icc)
        cdr_icc_destroy(color->rgb_icc);
    if (color->cmyk_icc)
        cdr_icc_destroy(color->cmyk_icc);
    if (color->gray_icc)
        cdr_icc_destroy(color->gray_icc);

    cdr_io_free(&color->rgb_icc_data);
    cdr_io_free(&color->cmyk_icc_data);
    cdr_io_free(&color->gray_icc_data);

    memset(color, 0, sizeof *color);
}