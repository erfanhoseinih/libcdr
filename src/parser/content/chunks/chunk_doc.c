#include <stdlib.h>
#include "cdr.h"
#include "utils.h"

#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"
#include "icc.h"
#include "palette.h"

#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#include "utils.h"
#include "zip.h"
#include "cdr.h"
#include "context/context.h"
#include "xml/xml.h"
#include "json/json.h"
#include "content/content.h"

#include "math/measure.h"

#define ISJSON(p) (*p == '{' || *p == '[')



int cdr_parse_chunk_mcfg(CDR_Context *context, CDR_Context_Mcfg *mcfg, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        mcfg->file_id = cdr_read_uint(ptr + 0, 4);
        mcfg->size = cdr_read_uint(ptr + 4, 4);
        mcfg->offset = cdr_read_uint(ptr + 8, 4);

        mcfg->root_size = node->size;
        mcfg->root_offset = node->offset;

        ptr = context->resources.content_files[mcfg->file_id].raw.data + mcfg->offset;

        mcfg->width = cdr_read_uint(ptr + 12, 4);
        mcfg->height = cdr_read_uint(ptr + 16, 4);
    }
    else
    {

        mcfg->size = node->size;
        mcfg->offset = node->offset;
    }

    if (context->version >= CDR_VER_1300)
    {
        mcfg->width = cdr_read_uint(ptr + 12, 4);
        mcfg->height = cdr_read_uint(ptr + 16, 4);
    }

    else if (context->version == CDR_VER_600)
    {

        mcfg->width = cdr_read_uint(ptr + 28, 4);
        mcfg->height = cdr_read_uint(ptr + 32, 4);
    }
    else if (context->version == CDR_VER_700 || context->version == CDR_VER_800)
    {
        mcfg->width = cdr_read_uint(ptr + 0, 4);
        mcfg->height = cdr_read_uint(ptr + 4, 4);
    }

    else if (context->version == CDR_VER_900 || context->version == CDR_VER_1000 || context->version == CDR_VER_1100 || context->version == CDR_VER_1200)
    {
        mcfg->width = cdr_read_uint(ptr + 4, 4);
        mcfg->height = cdr_read_uint(ptr + 8, 4);
    }

    else // CDR_VER_500 , CDR_VER_400 , CDR_VER_300 , CDR_VER_200 , CDR_VER_100
    {
        mcfg->width = cdr_read_uint(ptr, 2);
        mcfg->width = cdr_in_to_cm(mcfg->width * 100);
        mcfg->height = cdr_read_uint(ptr + 2, 2);
        mcfg->height = cdr_in_to_cm(mcfg->height * 100);
    }
}
