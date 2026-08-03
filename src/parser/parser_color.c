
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

#include "root_loader.h"
#include "parser_chunks.h"
#include "parser_metadata.h"


int cdr_parse_color_profile(CDR_Context *context, CDR_Buffer icc_buffer)
{
    context->color->icc = cdr_icc_init(icc_buffer.data, icc_buffer.size);
    return 0;
}

