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

int cdr_parse_chunk_bbox(CDR_Context *context, CDR_Context_Bbox *bbox, CDR_Riff_Node *node)
{

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        bbox->file_id = cdr_read_uint(ptr + 0, 4);
        bbox->size = cdr_read_uint(ptr + 4, 4);
        bbox->offset = cdr_read_uint(ptr + 8, 4);

        bbox->root_size = node->size;
        bbox->root_offset = node->offset;

        ptr = context->resources.content_files[bbox->file_id].raw.data + bbox->offset;
    }
    else
    {

        bbox->size = node->size;
        bbox->offset = node->offset;
    }

    int32_t raw_x1 = (int32_t)cdr_read_uint(ptr + 0, 4);
    int32_t raw_y1 = (int32_t)cdr_read_uint(ptr + 4, 4);
    int32_t raw_x2 = (int32_t)cdr_read_uint(ptr + 8, 4);
    int32_t raw_y2 = (int32_t)cdr_read_uint(ptr + 12, 4);

    // convert to double with scale
    double x1 = raw_x1;
    double y1 = raw_y1;
    double x2 = raw_x2;
    double y2 = raw_y2;

    // normalized bbox (correct)
    bbox->xmin = (x1 < x2) ? x1 : x2;
    bbox->xmax = (x1 > x2) ? x1 : x2;
    bbox->ymin = (y1 < y2) ? y1 : y2;
    bbox->ymax = (y1 > y2) ? y1 : y2;

    double width = bbox->xmax - bbox->xmin;
    double height = bbox->ymax - bbox->ymin;
}

int cdr_parse_chunk_obbx(CDR_Context *context, CDR_Context_OBBX *obbx, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        obbx->file_id = cdr_read_uint(ptr + 0, 4);
        obbx->size = cdr_read_uint(ptr + 4, 4);
        obbx->offset = cdr_read_uint(ptr + 8, 4);

        obbx->root_size = node->size;
        obbx->root_offset = node->offset;

        ptr = context->resources.content_files[obbx->file_id].raw.data + obbx->offset;
    }
    else
    {

        obbx->size = node->size;
        obbx->offset = node->offset;
    }

    int32_t raw_x = cdr_read_uint(ptr + 0, 4);
    int32_t raw_y = cdr_read_uint(ptr + 4, 4);
    int32_t raw_w = cdr_read_uint(ptr + 8, 4);
    int32_t raw_h = cdr_read_uint(ptr + 12, 4);
    int32_t raw_angle = cdr_read_uint(ptr + 16, 4);

    double x = raw_x;
    double y = raw_y;
    double w = raw_w;
    double h = raw_h;
    double angle = raw_angle;

    obbx->xmin = x;
    obbx->ymin = y;
    obbx->xmax = w;
    obbx->ymax = h;

    obbx->param1 = cdr_read_uint(ptr + 20, 4);
    obbx->param2 = cdr_read_uint(ptr + 24, 4);
    obbx->param3 = cdr_read_uint(ptr + 28, 4);
    obbx->param4 = cdr_read_uint(ptr + 32, 4);

    return 0;
}

int cdr_parse_chunk_spid(CDR_Context *context, CDR_Context_Spid *spid, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        spid->file_id = cdr_read_uint(ptr + 0, 4);
        spid->size = cdr_read_uint(ptr + 4, 4);
        spid->offset = cdr_read_uint(ptr + 8, 4);

        spid->root_size = node->size;
        spid->root_offset = node->offset;

        ptr = context->resources.content_files[spid->file_id].raw.data + spid->offset;
    }
    else
    {

        spid->size = node->size;
        spid->offset = node->offset;
    }

    memcpy(spid->guid, ptr, 16);

    return 0;
}

int cdr_parse_chunk_flgs(CDR_Context *context, CDR_Context_Flgs *flgs, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    uint8_t locked = ptr[8];
    uint8_t visible = ptr[9];
    // for (int i = 0; i < 16; i++)
    // {
    //     printf("%d   ", ptr[i]);
    // }
    // printf(" \n");
    // printf("%d   ", visible);
    // printf(" \n");
    flgs->visible = visible ? 0 : 1;
    flgs->locked = locked == 16 ? 1 : 0;
}