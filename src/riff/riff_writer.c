
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>

#include "codec.h"
#include "decode.h"
#include "utils.h"
#include "tokens.h"
#include "riff.h"
#include "riff_types.h"

static inline void write_fourcc(FILE *fp, const char id[4])
{
    fwrite(id, 1, 4, fp);
}

static inline void write_padding(FILE *fp, uint32_t size)
{
    if (size & 1)
    {
        fputc(0, fp);
    }
}

uint32_t cdr_riff_write_node(FILE *fp, CDR_Riff_Node *node)
{
    if (!node || !fp)
        return 0;

    long start = ftell(fp);

    if (node->type == CDR_RIFF_NODE_CHUNK)
    {
        write_fourcc(fp, node->id);
        fwrite(&node->size, 4, 1, fp);
        if (node->data && node->size > 0)
            fwrite(node->data, 1, node->size, fp);

        write_padding(fp, node->size);
    }
    else // LIST or RIFF
    {
        write_fourcc(fp, node->id);
        fwrite(&node->size, 4, 1, fp);
        write_fourcc(fp, node->name);

        for (CDR_Riff_Node *child = node->children; child; child = child->next)
        {
            cdr_riff_write_node(fp, child);
        }

        if (node->data)
        {
            uint32_t payload_to_write = 0;
            if (node->children == NULL)
            {
                payload_to_write = node->size - 4;
            }
            else
            {
                payload_to_write = node->data_size;
            }

            if (payload_to_write > 0)
            {
                fwrite(node->data, 1, payload_to_write, fp);
            }
        }

        write_padding(fp, node->size);
    }

    return (uint32_t)(ftell(fp) - start);
}

int cdr_riff_write_to_path(const char *path, const CDR_Riff *riff)
{
    if (!riff || !riff->root)
        return -1;

    FILE *fp = fopen(path, "wb");
    if (!fp)
    {
        perror("fopen");
        return -1;
    }

    CDR_Riff_Node *root = riff->root;

    if (!CDR_MATCH4(root->id, CDR_MAGIC_RIFF))
    {

        CDR_Riff_Node *riff_node =
            cdr_riff_create_riff("cmpr", riff->raw.size + 4);

        if (!riff_node)
        {
            fclose(fp);
            return -1;
        }

        cdr_riff_add_child(riff_node, root);

        root = riff_node;
    }

    CDR_Riff_Node *node = root;
    while (node)
    {

        cdr_riff_write_node(fp, node);
        node = node->next;
    }

    fclose(fp);
    return 0;
}
