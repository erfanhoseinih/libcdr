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

int cdr_parse_chunk_ftil(CDR_Context *context, CDR_Context_Ftil *ftil, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        ftil->file_id = cdr_read_uint(ptr + 0, 4);
        ftil->size = cdr_read_uint(ptr + 4, 4);
        ftil->offset = cdr_read_uint(ptr + 8, 4);

        ftil->root_size = node->size;
        ftil->root_offset = node->offset;

        ptr = context->resources.content_files[ftil->file_id].raw.data + ftil->offset;
    }
    else
    {

        ftil->size = node->size;
        ftil->offset = node->offset;
    }

    memcpy(&ftil->data, ptr, sizeof(CDR_Context_Ftil_Data));

    // printf("ftil values  4 bytes");
    // for (int i = 0; i < ftil->root_size; i += 4)
    // {
    //     if ((i) % 16 == 0)
    //     {
    //         printf("\n");
    //     }
    //     printf("%d   ", cdr_read_uint(ptr + i, 4));
    // }
    // printf("\n\n");
    // printf("ftil values  8 bytes");
    // for (int i = 0; i < ftil->root_size; i += 8)
    // {
    //     if ((i) % 16 == 0)
    //     {
    //         printf("\n");
    //     }
    //     printf("%d   ", cdr_read_uint(ptr + i, 8));
    // }
    // printf("\n\n");
    return 0;
}

int cdr_parse_chunk_trfd(CDR_Context *context, CDR_Context_Trfd *trfd, CDR_Riff_Node *node)
{
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        trfd->file_id = cdr_read_uint(ptr + 0, 4);
        trfd->size = cdr_read_uint(ptr + 4, 4);
        trfd->offset = cdr_read_uint(ptr + 8, 4);

        trfd->root_size = node->size;
        trfd->root_offset = node->offset;

        ptr = context->resources.content_files[trfd->file_id].raw.data + trfd->offset;
    }
    else
    {

        trfd->size = node->size;
        trfd->offset = node->offset;
    }

    if (context->version > CDR_VER_1200)
    {
        memcpy(&trfd->data, ptr, sizeof(CDR_Context_Trfd_Data));
    }
    else if (context->version <= CDR_VER_1200 && context->version >= CDR_VER_600)
    {

        int pos = 0;
        pos += 32;

        trfd->data.matrix_a = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.matrix_b = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.translate_x = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.matrix_c = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.matrix_d = cdr_read_double(ptr + pos);
        pos += 8;
        trfd->data.translate_y = cdr_read_double(ptr + pos);
        pos += 8;
    }
    else if (context->version < CDR_VER_600)
    {
        if (trfd->size < 64)
            return -1;

        int pos = (trfd->size == 64 ? 16 : 18);

 
        double a = cdr_read_double(ptr + pos);
        double c = cdr_read_double(ptr + pos + 8);
        double tx = cdr_read_double(ptr + pos + 16);
        double b = cdr_read_double(ptr + pos + 24);
        double d = cdr_read_double(ptr + pos + 32);
        double ty = cdr_read_double(ptr + pos + 40);

 
        if (!isfinite(a) || !isfinite(b) || !isfinite(c) || !isfinite(d) ||
            !isfinite(tx) || !isfinite(ty))
            return -1;

        trfd->data.matrix_a = a;
        trfd->data.matrix_b = b;
        trfd->data.matrix_c = c;
        trfd->data.matrix_d = d;

 
        trfd->data.translate_x = tx * 254.0;
        trfd->data.translate_y = ty * 254.0;
    }

    return 0;
}
