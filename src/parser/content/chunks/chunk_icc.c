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


int cdr_parse_chunk_iccd(
    CDR_Context *context,
    CDR_Context_Iccd *iccd,
    CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        iccd->file_id = cdr_read_uint(ptr + 0, 4);
        iccd->size = cdr_read_uint(ptr + 4, 4);
        iccd->offset = cdr_read_uint(ptr + 8, 4);

        iccd->root_size = node->size;
        iccd->root_offset = node->offset;

        if (iccd->file_id >= context->resources.content_file_count)
            return -1;

        uint8_t *raw = context->resources.content_files[iccd->file_id].raw.data;

        if (!raw)
            return -1;

        iccd->data = raw + iccd->offset;
    }
    else
    {
        iccd->size = node->size;
        iccd->offset = node->offset;
        iccd->data = node->data;
    }

    if (!iccd->data || iccd->size == 0)
        return -1;


    

    // context->resources.color->rgb_icc_data.data = iccd->data;
    // context->resources.color->rgb_icc_data.size = iccd->size;
}