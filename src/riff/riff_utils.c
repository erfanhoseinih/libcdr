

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


static void print_fourcc(const char s[4])
{

    char buf[5];
    memcpy(buf, s, 4);
    buf[4] = '\0';
    printf("%s", buf);
}

static void print_hex_preview(const uint8_t *data, uint32_t size, uint32_t max_bytes)
{
    if (!data || size == 0)
        return;
    uint32_t n = (size < max_bytes) ? size : max_bytes;
    for (uint32_t i = 0; i < n; ++i)
    {
        printf("%02X", data[i]);
        if (i + 1 < n)
            printf(" ");
    }
    if (size > max_bytes)
        printf(" ...");
}

void cdr_print_riff_node(CDR_Riff_Node *node)
{
    if (!node)
    {
        printf("(null node)\n");
        return;
    }

    if (node->type == CDR_RIFF_NODE_LIST)
    {

        printf("LIST: id=");
        print_fourcc((const char *)node->id);
        printf(" type=");
        print_fourcc((const char *)node->name);
        printf(" size=%" PRIu32, node->size);
        printf(" offset=%" PRIu64, (uint64_t)node->offset);

        printf("\n");
    }
    else
    {

        printf("CHUNK: id=");
        print_fourcc((const char *)node->id);
        printf(" size=%" PRIu32, node->size);
        printf(" offset=%" PRIu64, (uint64_t)node->offset);

        if (node->data && node->size > 0)
        {
            printf(" | data[0..]: ");
            print_hex_preview(node->data, node->size, 8);
        }
        printf("\n");
    }
}

CDR_Riff_Node *cdr_riff_node_create(CDR_Riff_Node_Type type)
{
    CDR_Riff_Node *node = calloc(1, sizeof(CDR_Riff_Node));
    if (!node)
        return NULL;

    node->type = type;
    return node;
}

CDR_Riff_Node *cdr_riff_create_list(const uint8_t id[4], const uint8_t name[4], uint32_t size, uint64_t offset)
{
    CDR_Riff_Node *node = calloc(1, sizeof(CDR_Riff_Node));
    if (!node)
        return NULL;

    node->type = CDR_RIFF_NODE_LIST;

    memcpy(node->id, id, 4);
    memcpy(node->name, name, 4);

    node->size = size;
    node->offset = offset;

    return node;
}

CDR_Riff_Node *cdr_riff_create_chunk(const uint8_t id[4], uint32_t size, uint64_t offset, uint8_t *data)
{
    CDR_Riff_Node *node = calloc(1, sizeof(CDR_Riff_Node));
    if (!node)
        return NULL;

    node->type = CDR_RIFF_NODE_CHUNK;

    memcpy(node->id, id, 4);

    node->size = size;
    node->offset = offset;
    node->data = data;

    return node;
}

CDR_Riff_Node *cdr_riff_create_riff(const uint8_t name[4], uint32_t size)
{
    CDR_Riff_Node *node = calloc(1, sizeof(CDR_Riff_Node));
    if (!node)
        return NULL;

    node->type = CDR_RIFF_NODE_LIST;

    memcpy(node->id, "RIFF", 4);
    memcpy(node->name, name, 4);

    node->size = size;
    node->offset = 0;

    return node;
}

void cdr_riff_add_child(CDR_Riff_Node *parent, CDR_Riff_Node *child)
{
    if (!parent || !child)
        return;

    child->parent = parent;

    if (!parent->children)
    {
        parent->children = child;
        return;
    }

    CDR_Riff_Node *n = parent->children;

    while (n->next)
        n = n->next;

    n->next = child;
    child->prev = n;
}

void cdr_riff_add_sibling(CDR_Riff_Node *node, CDR_Riff_Node *sibling)
{
    if (!node || !sibling)
        return;

    while (node->next)
        node = node->next;

    node->next = sibling;
    sibling->prev = node;
}

void cdr_riff_prepend_node(CDR_Riff *riff, CDR_Riff_Node *node)
{
    node->next = riff->root;
    node->prev = NULL;

    if (riff->root)
        riff->root->prev = node;

    riff->root = node;
}

CDR_Riff_Node *cdr_riff_find(CDR_Riff_Node *node, CDR_TokenType token)
{
    while (node)
    {
        if (node->token == token)
            return node;

        if (node->children)
        {
            CDR_Riff_Node *r = cdr_riff_find(node->children, token);
            if (r)
                return r;
        }

        node = node->next;
    }

    return NULL;
}

void cdr_riff_free_tree(CDR_Riff_Node *node)
{
    while (node)
    {
        CDR_Riff_Node *next = node->next;

        if (node->children)
            cdr_riff_free_tree(node->children);

        free(node);

        node = next;
    }
}

void cdr_riff_close(CDR_Riff *riff)
{
    if (!riff)
        return;

    if (riff->root)
        cdr_riff_free_tree(riff->root);

    free(riff->raw.data);
}
