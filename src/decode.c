

#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "structs.h"
#include "decode.h"
#include "utils.h"
#include "tokens.h"

static uint32_t read_u32(uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

void cdr_riff_free_chunk(CDR_Riff_Chunk *chunk)
{
    if (chunk && chunk->data)
    {
        free(chunk->data);
        chunk->data = NULL;
    }
}

static void print_indent(int depth)
{
    for (int i = 0; i < depth * 2; i++)
        printf(" ");
}

static void cdr_riff_parse_block(
    CDR_Root *root,
    uint8_t *ptr,
    uint8_t *end,
    uint8_t *base,
    int depth)
{
    while (ptr + 8 <= end)
    {
        uint8_t id[4];
        memcpy(id, ptr, 4);
        ptr += 4;

        uint32_t size = read_u32(ptr);
        ptr += 4;

        if (ptr + size > end)
        {
            print_indent(depth);
            printf("Invalid chunk size\n");
            return;
        }

        CDR_TokenType token = cdr_get_chunk_token(id);

        /* ================= LIST ================= */
        if (token == CDR_TOKEN_LIST)
        {
            CDR_Riff_List *list = &root->lists[root->list_count++];

            memcpy(list->id, id, 4);
            list->size = size;

            memcpy(list->name, ptr, 4);
            ptr += 4;

            list->offset = ptr - base;

            CDR_TokenType list_token = cdr_get_list_token(list->name);

            const char *color = cdr_token_color(list_token);

            print_indent(depth);

            switch (list_token)
            {
            case CDR_TOKEN_CMPR:
                printf("%sLIST: cmpr (compressed) size=%u%s\n", color, size, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_STLT:
                printf("%sLIST: stlt (styles) size=%u%s\n", color, size, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_INFO:
                printf("%sLIST: info size=%u\n%s", color, size, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_OBJ:
                printf("%sLIST: %.4s (size=%u) (offset=%ld)%s \n", color, list->name, size, list->offset, CDR_CLR_RESET);
                break;

            default:
                printf("%sLIST: %.4s (size=%u) (offset=%ld)%s \n", color, list->name, size, list->offset, CDR_CLR_RESET);
                break;
            }

            uint8_t *list_end = ptr + size - 4;

            /* recursion */
            cdr_riff_parse_block(root, ptr, list_end, base, depth + 1);

            ptr = list_end;
        }
        /* ================= CHUNK ================= */
        else
        {
            CDR_Riff_Chunk *chunk = &root->chunks[root->chunk_count++];

            memcpy(chunk->id, id, 4);
            chunk->size = size;
            chunk->offset = ptr - base;

            chunk->data = malloc(size);
            memcpy(chunk->data, ptr, size);

            print_indent(depth);
            uint32_t num1 = read_u32(chunk->data);
            uint32_t num2 = read_u32(chunk->data + 4);
            uint32_t num3 = read_u32(chunk->data + 8);

            const char *color = cdr_token_color(token);

            switch (token)
            {
            case CDR_TOKEN_LODA:
                if (num1 == 1)
                {
                    printf("%sCHUNK: loda (geometry) (size=%u) (offset=%ld) (masterPage.dat file_id=%u) object_id=%u offset_id=%u %s   \n", color,
                           size, chunk->offset, num1, num2, num3, CDR_CLR_RESET);
                }
                else if (num1 == 2)
                {
                    printf("%sCHUNK: loda (geometry) (size=%u) (offset=%ld) (page1.dat file_id=%u) object_id=%u offset_id=%u %s   \n", color,
                           size, chunk->offset, num1, num2, num3, CDR_CLR_RESET);
                }
                break;
            case CDR_TOKEN_VRSN:
                printf("%sCHUNK: vrsn (version) (size=%u) num3=%u %s\n", color, size, num3, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_DISP:
                printf("%sCHUNK: DISP (preview) (size=%u)%s\n", color, size, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_SPID:
                printf("%sCHUNK: spid (spid) (size=%u) (offset=%ld) offset_object=%u num1=%u num2=%u %s \n", color,
                       size, chunk->offset, num3, num1, num2, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_SUMI:
                printf("%sCHUNK: sumi (summary) (size=%u) %s\n", color, size, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_FLGS:
                printf("%sCHUNK: flgs (size=%u) (num2=%d)%s\n", color, size, num2, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_BBOX:
                printf("%sCHUNK: bbox (size=%u) (num3=%d)%s\n", color, size, num3, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_USDN:
                printf("%sCHUNK: usdn (size=%u) (num1=%d) (num2=%d) (num3=%d)%s\n", color, size, num1, num2, num3, CDR_CLR_RESET);
                break;

            case CDR_TOKEN_TRFD:
                printf("%sCHUNK: trfd (size=%u) (num1=%d) (num2=%d) (num3=%d)%s\n", color, size, num1, num2, num3, CDR_CLR_RESET);
                break;

            default:
                printf("%sCHUNK: %.4s (size=%u)%s\n", color, chunk->id, size, CDR_CLR_RESET);
                break;
            }

            ptr += size;
        }

        /* padding */
        if (size % 2 == 1)
            ptr++;
    }
}

int cdr_riff_decode(CDR *cdr, CDR_File_Buffer root_file)
{
    if (!root_file.buffer || root_file.size < 12)
        return -1;

    CDR_Root *root = calloc(1, sizeof(CDR_Root));
    if (!root)
        return -1;

    cdr->root = root;

    uint8_t *ptr = root_file.buffer;
    uint8_t *base = root_file.buffer;
    uint8_t *end = ptr + root_file.size;

    /* -------- HEADER -------- */
    memcpy(root->header.magic, ptr, 4);
    ptr += 4;

    root->header.size = read_u32(ptr);
    ptr += 4;

    memcpy(root->header.format, ptr, 4);
    ptr += 4;

    if (!CDR_MATCH4(root->header.magic, CDR_MAGIC_RIFF))
    {
        printf("Not RIFF\n");
        return -1;
    }

    printf("RIFF\n");
    printf("Size: %u\n", root->header.size);
    printf("Format: %.4s\n", root->header.format);

    /* allocate */
    root->chunks = calloc(1024, sizeof(CDR_Riff_Chunk));
    root->lists = calloc(1024, sizeof(CDR_Riff_List));

    if (!root->chunks || !root->lists)
        return -1;

    /* -------- PARSE -------- */
    cdr_riff_parse_block(root, ptr, end, base, 0);

    return 0;
}

int cdr_decode(CDR *cdr)
{
    if (!cdr)
        return -1;

    CDR_File_Buffer root_file;

    if (cdr_read_archive_file(cdr, &root_file, "content/root.dat") != 0)
    {
        printf("Failed to read root.dat\n");
        return -1;
    }

    if (cdr_riff_decode(cdr, root_file) != 0)
    {
        free(root_file.buffer);
        return -1;
    }

    free(root_file.buffer);
    return 0;
}