

#include <stdlib.h>
#include "cdr.h"

#include "context/context.h"

#include "riff/riff.h"
#include "deflate/deflate.h"
#include "zip/zip.h"

#include "io.h"
#include "color.h"
#include "utils.h"
#include "tokens.h"

#include "parser.h"

#include "./content/content.h"
#include "./metadata/metadata.h"
#include "./embed/embed.h"
#include "./bitmaps/bitmaps.h"
#include "./font_table/font_table.h"
#include "./color/parser_color.h"
#include "./wl/wl.h"

int cdr_parser_generation(CDR_Context *context)
{

    // decode riff file gen1
    if (context->version <= 200)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_1);
    }
    // decode riff file gen2
    if (context->version > 200 && context->version <= 1300)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_2);
    }

    if (context->version > 1300 && context->version < 1600)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_3);
    }

    // decode riff file gen4
    if (context->version >= CDR_VER_1600)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_4);
    }
}

int cdr_parser(CDR *cdr)
{

    CDR_Context *context = cdr->context;

    cdr_parser_generation(context);

    if (cdr->version > 200)
        cdr_parser_content(context);
    else
        cdr_parser_wl(context);

    cdr_parser_color(context);

    cdr_parser_bitmaps(context);

    cdr_parser_fontTable(context);

    cdr_parser_embed(context);

    return 0;
}
