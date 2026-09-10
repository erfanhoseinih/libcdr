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
#include "./content.h"

#include "math/measure.h"

#define ISJSON(p) (*p == '{' || *p == '[')

uint32_t *cdr_cmpr_decode_sizes_part(const uint8_t *buf, size_t size, size_t *out_count)
{
    if (!buf || size < 4 || (size % 4) != 0)
        return NULL;

    size_t count = size / 4;

    uint32_t *table = malloc(count * sizeof(uint32_t));
    if (!table)
        return NULL;

    const uint8_t *p = buf;

    for (size_t i = 0; i < count; i++)
    {
        table[i] =
            ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
        p += 4;
    }

    if (out_count)
        *out_count = count;

    return table;
}

int cdr_decode_cmpr(CDR_Riff_Node *node, CDR_Riff **out_riff)
{
    int err;
    uint8_t *ptr = node->data;

    uint32_t C1 = cdr_read_uint(ptr + 0, 4);
    uint32_t U1 = cdr_read_uint(ptr + 4, 4);
    uint32_t C2 = cdr_read_uint(ptr + 8, 4);
    uint32_t U2 = cdr_read_uint(ptr + 12, 4);

    uint8_t *cmp_part1 = ptr + 16 + 8;
    uint8_t *cmp_part2 = ptr + 16 + 8 + C1;

    CDR_Buffer part1;
    part1.data = malloc(U1);
    part1.size = U1;

    CDR_Buffer part2;
    part2.data = malloc(U2);
    part2.size = U2;

    err = cdr_deflate_decompress(cmp_part1, C1, &part1.data, &part1.size);
    if (err)
    {
        printf("error deflate cmp_part1, err: %d\n", err);
        return 1;
    }
    err = cdr_deflate_decompress(cmp_part2, C2, &part2.data, &part2.size);
    if (err)
    {
        printf("error deflate cmp_part2, err: %d\n", err);
        return 1;
    }
    uint32_t *riff_sizes = NULL;

    if (part2.size > 0)
    {

        CDR_Riff *riff2 = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(riff2, part2);

        size_t riff_sizes_count;
        riff_sizes = cdr_cmpr_decode_sizes_part(part2.data, part2.size, &riff_sizes_count);
        // for (int i = 0; i < riff_sizes_count; i++)
        // {
        //     printf("%d : %d\n", i, riff_sizes[i]);
        // }
    }

    if (part1.size > 0)
    {

        CDR_Riff *riff = calloc(1, sizeof(CDR_Riff));
        //   printf("part1 %ld\n",part1.size);
        cdr_riff_decode_with_sizes(riff, part1, riff_sizes);

        if (!CDR_MATCH4(riff->root->id, CDR_MAGIC_RIFF))
        {
            CDR_Riff_Node *riff_node = cdr_riff_create_riff("CDR", riff->raw.size + 4);
            riff_node->token = CDR_TOKEN_CDR;
            cdr_riff_add_child(riff_node, riff->root);
            riff->root = riff_node;
        }

        *out_riff = riff;

        // char path[256];

        // snprintf(path, sizeof(path),
        //          "./%s.riff.dat", "sasdada");
        // cdr_riff_write_to_path(path, riff);
    }

    // free(part1.data);
    // free(part2.data);
    free(riff_sizes);

    return 0;
}

int cdr_parse_content_tree(CDR_Context *context, CDR_Riff_Node *node)
{
    while (node)
    {

        if (node->token == CDR_TOKEN_CMPR)
        {
            context->riffs_cmpr = realloc(
                context->riffs_cmpr,
                (context->riff_cmpr_count + 1) * sizeof(CDR_Riff *));

            CDR_Riff *riff_cmpr = calloc(1, sizeof(CDR_Riff));

            cdr_decode_cmpr(node, &riff_cmpr);


            
            char filename[64];
            snprintf(
                filename,
                sizeof(filename),
                "./riff_cmpr_%ld.dat",
                context->riff_cmpr_count);
            cdr_riff_dump_raw_data(riff_cmpr, filename);




            context->riffs_cmpr[context->riff_cmpr_count++] = riff_cmpr;

            if (riff_cmpr->root)
            {
                cdr_parse_content_tree(context, riff_cmpr->root);
                node = node->next;
                continue;
            }
        }

        else if (node->token == CDR_TOKEN_DOC)
        {
            cdr_parse_list_doc(context, node->children);

            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_PAGE)
        {

            CDR_Context_Page *page = cdr_create_context_page();
            context->state->current_page = page;
            context->state->node_parent = CDR_TOKEN_PAGE;

            cdr_parse_list_page(context, page, node->children);

            cdr_add_context_page(context, page);

            node = node->next;
            continue;
        }

        if (node->children)
            cdr_parse_content_tree(context, node->children);

        node = node->next;
    }

    return 0;
}

int cdr_parse_content(CDR_Context *context)
{
    CDR_Riff_Node *root = context->riff->root;
    cdr_parse_content_tree(context, root);
}
