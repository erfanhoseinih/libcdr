#include <string.h>

#include "cdr.h"                 /* CDR_VER_1500 */
#include "context/context.h"
#include "zip/zip.h"
#include "parser_color.h"
#include "io/io.h"

#define CDR_ICC_CMYK_PATH "color/profiles/cmyk/uswebcoatedswop.icc"

int cdr_parser_color(CDR_Context *context)
{
    CDR_Context_Color_Setting *color = context->resources.color;

   
    cdr_io_free(&color->cmyk_icc_data);
    memset(&color->cmyk_icc_data, 0, sizeof color->cmyk_icc_data);

    if (context->version < CDR_VER_1500)
        return 0;                                   

    CDR_Buffer buf;
    memset(&buf, 0, sizeof buf);

    if (cdr_zip_read_file(&context->source.archive, CDR_ICC_CMYK_PATH, &buf) != 0)
        return 0;       
 
    color->cmyk_icc_data = buf;                  
    return 0;
}