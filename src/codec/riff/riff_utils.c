

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>

#include "context.h"
#include "parser.h"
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

void cdr_riff_dump_raw_data(const CDR_Riff *riff, const char *filename)
{
    if (!riff || !riff->raw.data || riff->raw.size == 0)
    {
        // fprintf(stderr, "[cdr_dump_raw_data] no data to dump\n");
        return;
    }

    FILE *fp = fopen(filename, "wb");
    if (!fp)
    {
        fprintf(stderr, "[cdr_dump_raw_data] failed to open '%s': %s\n",
                filename, strerror(errno));
        return;
    }

    size_t written = fwrite(riff->raw.data, 1, riff->raw.size, fp);
    fclose(fp);

    if (written != riff->raw.size)
    {
        fprintf(stderr, "[cdr_dump_raw_data] short write: %zu/%zu bytes\n",
                written, riff->raw.size);
        return;
    }

    // fprintf(stderr, "[cdr_dump_raw_data] wrote %zu bytes to '%s'\n",
    //         riff->raw.size, filename);
}

void cdr_riff_print_node(CDR_Riff_Node *node)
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
        printf(" token=%s", cdr_token_name(node->token));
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
        printf(" token=%s", cdr_token_name(node->token));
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

void cdr_print_riff_list(CDR_Riff_Node *list , int depth)
{
    const char *color = cdr_token_color(list->token);
    switch (list->token)
    {

    case CDR_TOKEN_CDR:
        printf("%s%.4s: type=%.4s (size=%u offset=%ld) \n%s", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_CMPR:
        printf("%s%.4s: cmpr (compressed) (size=%u offset=%ld)%s\n", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_STLT:
        printf("%s%.4s: stlt (styles) (size=%u offset=%ld)%s\n", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_INFO:
        printf("%s%.4s: info (size=%u offset=%ld)\n%s", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OBJ:
        printf("%s%.4s: %.4s (size=%u offset=%ld)%s \n", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;

    default:
        printf("%s%.4s: %.4s (size=%u offset=%ld)%s \n", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;
    }
}

void cdr_print_riff_chunk_data(CDR_Riff_Node *chunk)
{

    // int values_len = chunk->size < 4 ? 1 : chunk->size / 4;
    // uint32_t *values = calloc(values_len, sizeof(uint32_t));

    // for (int i = 0; i < values_len; i++)
    // {
    //     values[i] = cdr_read_int(chunk->data + i * 4, 4);
    // }

    // uint32_t size = chunk->size;
    // uint32_t offset = chunk->offset;

    // char **tags = calloc(3, sizeof(char *));
    // // tags[0] = "file_id";
    // // tags[1] = "size_object";
    // // tags[2] = "offset_object";

    // tags[0] = "value1";
    // tags[1] = "value2";
    // tags[2] = "value3";
    // printf("file_id=%d size_object=%d offset_object=%d value4=%d", values[0], values[1], values[2], values[3]);

    // free(values);
}

void cdr_print_riff_chunk(CDR_Riff_Node *chunk)
{
    CDR_TokenType token = chunk->token;

    const char *color = cdr_token_color(token);

    uint32_t size = chunk->size;
    uint32_t offset = chunk->offset;
    char *id = chunk->id;

    switch (token)
    {
    case CDR_TOKEN_LODA:
        printf("%sCHUNK: loda (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;
    case CDR_TOKEN_VRSN:
        printf("%sCHUNK: vrsn (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_DISP:
        printf("%sCHUNK: DISP (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_SPID:
        printf("%sCHUNK: spid (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_SUMI:
        printf("%sCHUNK: sumi (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FLGS:
        printf("%sCHUNK: flgs (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_BBOX:
        printf("%sCHUNK: bbox (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OBBX:
        printf("%sCHUNK: obbx (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_USDN:
        printf("%sCHUNK: usdn (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_TRFD:
        printf("%sCHUNK: trfd (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FTIL:
        printf("%sCHUNK: ftil (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_MCFG:
        printf("%sCHUNK: mcfg (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_PREF:
        printf("%sCHUNK: pref (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_PTRT:
        printf("%sCHUNK: ptrt (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FILD:
        printf("%sCHUNK: fild (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OUTL:
        printf("%sCHUNK: outl (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_STLT:
        printf("%sCHUNK: stlt (size=%u offset=%d) ", color, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;

    default:
        printf("%sCHUNK: %.4s (size=%u offset=%d) ", color, id, size, offset);
        cdr_print_riff_chunk_data(chunk);
        printf("%s\n", CDR_CLR_RESET);
        break;
    }
}

void cdr_riff_print_tree(CDR_Riff_Node *node, int depth)
{
    while (node)
    {
        print_indent(depth);

        if (node->type == CDR_RIFF_NODE_LIST)
            cdr_print_riff_list(node, depth);
        else
            cdr_print_riff_chunk(node);

        if (node->children)
            cdr_riff_print_tree(node->children, depth + 1);

        node = node->next;
    }
}

void cdr_riff_print(CDR_Riff *riff)
{
    printf("RIFF Structure\n");
    printf("Buffer Size: %lu\n", riff->raw.size);

    cdr_riff_print_tree(riff->root, 0);
}
