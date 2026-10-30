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



int cdr_parse_chunk_outl(CDR_Context *context, CDR_Context_Outl *outl, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        outl->file_id = cdr_read_uint(ptr + 0, 4);
        outl->size = cdr_read_uint(ptr + 4, 4);
        outl->offset = cdr_read_uint(ptr + 8, 4);

        outl->root_size = node->size;
        outl->root_offset = node->offset;

        ptr = context->resources.content_files[outl->file_id].raw.data + outl->offset;
    }
    else
    {

        outl->size = node->size;
        outl->offset = node->offset;
    }

    if (context->generation == CDR_FORMAT_GEN_3)
    {
    }

    int pos = 0;
    outl->id = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("outl->id %d\n", outl->id);

    outl->param2 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    //  printf("outl->param2 %d\n", outl->param2);
    outl->param3 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("outl->param3 %d\n", outl->param3);

    pos = 37;
    if (context->version == CDR_VER_1200 ||
        context->version == CDR_VER_1100 ||
        context->version == CDR_VER_1000 ||
        context->version == CDR_VER_900 ||
        context->version == CDR_VER_800 ||
        context->version == CDR_VER_700 ||
        context->version == CDR_VER_600 ||
        context->version == CDR_VER_500)
        pos = 84;

    outl->c = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    //  printf("outl->c %d\n", outl->c);
    outl->m = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    //  printf("outl->m %d\n", outl->m);
    outl->y = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    //  printf("outl->y %d\n", outl->y);
    outl->k = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("outl->k %d\n", outl->k);

    pos = 81;
    if (context->version == CDR_VER_1200 ||
        context->version == CDR_VER_1100 ||
        context->version == CDR_VER_1000 ||
        context->version == CDR_VER_900 ||
        context->version == CDR_VER_800 ||
        context->version == CDR_VER_700 ||
        context->version == CDR_VER_600 ||
        context->version == CDR_VER_500)
        pos = 12;

    outl->width = cdr_read_int(ptr + pos, 4);
    // printf(" outl->width  %d\n", outl->width);
}