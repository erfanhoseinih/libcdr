
#include <stdlib.h>
#include "utils.h"
#include "riff_utils.h"
#include "riff_types.h"

static void cdr_riff_parse_block(CDR_Riff_Node *parent, uint8_t *ptr, uint8_t *end, uint8_t *base)
{
    while (ptr + 8 <= end)
    {
        uint8_t id[4];
        memcpy(id, ptr, 4);
        ptr += 4;

        uint32_t size = cdr_read_uint(ptr, 4);
        ptr += 4;

        if (ptr + size > end)
        {
            return;
        }

        CDR_TokenType token_id = cdr_get_chunk_token(id);

        /* ================= LIST ================= */

        if (token_id == CDR_TOKEN_LIST)
        {
            CDR_Riff_Node *node = cdr_riff_node_create(CDR_RIFF_NODE_LIST);

            // set list id
            memcpy(node->id, id, 4);
            // set list size
            node->size = size;
            // set list offset
            node->offset = ptr - base - 8;
            // set list name
            memcpy(node->name, ptr, 4);
            ptr += 4;
            // set data pointer
            node->data = ptr;
            // set list token
            CDR_TokenType token_name = cdr_get_list_token(node->name);
            node->token = token_name;

            if (node->offset < parent->size + 8 + parent->offset)
            {
                cdr_riff_add_child(parent, node);
            }
            else
            {
                cdr_riff_add_sibling(parent, node);
            }

            uint8_t *list_end = ptr + size - 4;

            cdr_riff_parse_block(
                node,
                ptr,
                list_end,
                base);

            ptr = list_end;
        }

        /* ================= CHUNK ================= */

        else
        {
            CDR_Riff_Node *node = cdr_riff_node_create(CDR_RIFF_NODE_CHUNK);

            memcpy(node->id, id, 4);
            node->size = size;
            node->offset = ptr - base - 8;

            node->data = ptr;
            node->token = token_id;

            cdr_riff_add_child(parent, node);

            ptr += size;
        }

        if (size % 2)
            ptr++;
    }
}

const CDR_TokenType skipping_tokens[2] = {CDR_TOKEN_STLT, CDR_TOKEN_UIL};

static int cdr_riff_parse_block_with_sizes(CDR_Riff_Node *parent, uint8_t *ptr, uint8_t *end, uint8_t *base, uint32_t *riff_sizes)
{
    while (ptr + 8 <= end)
    {
        uint8_t id[4];
        memcpy(id, ptr, 4);
        ptr += 4;
        uint32_t size = riff_sizes[cdr_read_uint(ptr, 4)];
        memcpy(ptr, &size, sizeof(size));
        ptr += 4;
        if (ptr + size > end)
        {
            return 0;
        }
        CDR_TokenType token_id = cdr_get_chunk_token(id);
        // printf("[cdr_riff] chunk: id=\"%c%c%c%c\" offset=0x%08lx size=%u\n",
        //    id[0], id[1], id[2], id[3],
        //    (unsigned long)(ptr - base - 8),
        //    size);
        if (token_id == CDR_TOKEN_UNKNOWN)
        {
            /* chunk ناشناخته: فقط ازش رد می‌شیم و به سراغ بعدی می‌ریم */
            ptr += size;
            if (size % 2)
                ptr++;
            continue;
        }
        /* ================= LIST ================= */
        if (token_id == CDR_TOKEN_LIST)
        {
            CDR_Riff_Node *node = cdr_riff_node_create(CDR_RIFF_NODE_LIST);
            // set list id
            memcpy(node->id, id, 4);
            // set list size
            node->size = size;
            // set list offset
            node->offset = ptr - base - 8;
            // set list name
            memcpy(node->name, ptr, 4);
            ptr += 4;
            // set data pointer
            node->data = ptr;
            // set list token
            node->token = cdr_get_list_token(node->name);
            // printf("[cdr_riff] LIST name=\"%c%c%c%c\" token=%d offset=0x%08lx size=%u\n",
            //    node->name[0], node->name[1], node->name[2], node->name[3],
            //    node->token, (unsigned long)node->offset, node->size);

            uint8_t *list_end = ptr + size - 4;

            if (node->offset < parent->size + 8 + parent->offset)
            {
                cdr_riff_add_child(parent, node);
            }
            else
            {
                cdr_riff_add_sibling(parent, node);
            }

            /* peek: بدون جلو بردن ptr، ببین اولین چیز داخل LIST یه chunk id شناخته‌شده هست یا نه */
            int has_valid_first_chunk = 0;
            if (ptr + 4 <= list_end)
            {
                uint8_t peek_id[4];
                memcpy(peek_id, ptr, 4);
                CDR_TokenType peek_token = cdr_get_chunk_token(peek_id);
                has_valid_first_chunk = (peek_token != CDR_TOKEN_UNKNOWN);
            }

            if (has_valid_first_chunk)
            {
                cdr_riff_parse_block_with_sizes(
                    node,
                    ptr,
                    list_end,
                    base,
                    riff_sizes);
            }
            else
            {
                int is_skipping_token = 0;
                for (int j = 0; j < 2; j++)
                {
                    if (node->token == skipping_tokens[j])
                    {
                        is_skipping_token = 1;
                        break;
                    }
                }

                if (!is_skipping_token)
                {

                    printf("[cdr_riff] LIST \"%c%c%c%c\" -> no recognizable chunk at start, skipping whole list (size=%u) offset %lu\n",
                           node->name[0], node->name[1], node->name[2], node->name[3],
                           node->size,
                           node->offset);
                }
            }

            ptr = list_end;
        }
        /* ================= CHUNK ================= */
        else
        {
            CDR_Riff_Node *node = cdr_riff_node_create(CDR_RIFF_NODE_CHUNK);
            memcpy(node->id, id, 4);
            node->size = size;
            node->offset = ptr - base - 8;
            node->data = ptr;
            node->token = token_id;
            cdr_riff_add_child(parent, node);
            ptr += size;
        }
        if (size % 2)
            ptr++;
    }
    return 0;
}

int cdr_riff_decode(CDR_Riff *riff, CDR_Buffer buffer)
{
    if (!riff || !buffer.data || buffer.size < 12)
        return -1;

    uint8_t *ptr = buffer.data;
    uint8_t *base = buffer.data;
    uint8_t *end = ptr + buffer.size;

    riff->raw = buffer;

    memcpy(riff->header.magic, ptr, 4);
    ptr += 4;

    riff->header.size = cdr_read_uint(ptr, 4);

    ptr += 4;

    memcpy(riff->header.name, ptr, 4);
    ptr += 4;

    riff->root = cdr_riff_node_create(CDR_RIFF_NODE_LIST);

    riff->root->size = riff->header.size;
    riff->root->offset = 0;

    memcpy(riff->root->id, riff->header.magic, 4);
    memcpy(riff->root->name, riff->header.name, 4);

    cdr_riff_parse_block(
        riff->root,
        ptr,
        end,
        base);

    return 0;
}

int cdr_riff_decode_with_sizes(CDR_Riff *riff, CDR_Buffer buffer, uint32_t *riff_sizes)
{
    if (!riff || !buffer.data || buffer.size < 12)
        return -1;

    uint8_t *ptr = buffer.data;
    uint8_t *base = buffer.data;
    uint8_t *end = ptr + buffer.size;

    riff->raw = buffer;

    memcpy(riff->header.magic, ptr, 4);
    ptr += 4;

    riff->header.size = buffer.size;
    memcpy(ptr, &riff->header.size, sizeof(riff->header.size));
    ptr += 4;

    memcpy(riff->header.name, ptr, 4);

    ptr += 4;

    riff->root = cdr_riff_node_create(CDR_RIFF_NODE_LIST);

    riff->root->size = riff->header.size;
    riff->root->offset = 0;

    memcpy(riff->root->id, riff->header.magic, 4);
    memcpy(riff->root->name, riff->header.name, 4);
    if (!CDR_MATCH4(riff->root->id, CDR_LIST_DOC))
    {
        riff->root->token = CDR_TOKEN_DOC;
    }

    CDR_Riff_Node *node = riff->root;

    cdr_riff_parse_block_with_sizes(
        node,
        ptr,
        end,
        base,
        riff_sizes);

    return 0;
}

int cdr_riff_open(CDR_Riff *riff, const char *path)
{
    if (!riff || !path)
        return -1;

    FILE *fp = fopen(path, "rb");
    if (!fp)
    {
        perror("cdr_riff_open: fopen");
        return -1;
    }

    // get file size
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    if (size <= 0)
    {
        fclose(fp);
        return -1;
    }

    uint8_t *data = malloc(size);
    if (!data)
    {
        fclose(fp);
        return -1;
    }

    size_t read = fread(data, 1, size, fp);
    fclose(fp);

    if (read != (size_t)size)
    {
        free(data);
        return -1;
    }

    CDR_Buffer buffer = {
        .data = data,
        .size = size};

    return cdr_riff_decode(riff, buffer);
}
