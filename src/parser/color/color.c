
#include <stdlib.h>
#include "cdr.h"

#include "context/context.h"

#include "riff/riff.h"
#include "deflate/deflate.h"
#include "zip.h"

#include "io.h"
#include "color.h"
#include "utils/utils.h"
#include "tokens.h"

#include "parser.h"

int cdr_parse_color_profile(CDR_Context *context, CDR_Buffer icc_buffer)
{
    context->color->icc = cdr_icc_init(icc_buffer.data, icc_buffer.size);
    return 0;
}

int cdr_parse_color(CDR_Context *context)
{
    if (context->version >= CDR_VER_1500)
    {
        CDR_Buffer icc_buffer;
        if (cdr_zip_read_file(&context->archive, "color/profiles/cmyk/uswebcoatedswop.icc", &icc_buffer) == 0)
        {
            cdr_parse_color_profile(context, icc_buffer);
        }
        else
        {
            context->color->icc = cdr_icc_init(NULL, 0); /* explicit fallback */
        }
    }

    return 0;
}
