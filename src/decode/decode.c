
#include <stdlib.h>
#include "cdr.h"
#include "utils.h"
#include "codec.h"
#include "parse.h"
#include "riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate.h"
#include "io.h"

// this is temrary for debuging
static const char *filename;
///////////////////////////////

CDR_Format_Generation current_gen;

int cdr_add_codec_file(CDR_Codec *codec, CDR_File file)
{

    CDR_File *tmp = realloc(
        codec->files,
        (codec->file_count + 1) * sizeof(CDR_File));

    if (!tmp)
        return -1;

    codec->files = tmp;

    codec->files[codec->file_count] = file;

    codec->file_count++;

    return 0;
}

int cdr_init_codec_files(CDR_Codec *codec)
{

    CDR_Buffer filelist_buffer;
    if (cdr_zip_read_file(&codec->archive, "content/dataFileList.dat", &filelist_buffer) != 0)
    {
        return -1;
    }

    size_t start = 0;

    for (size_t i = 0; i <= filelist_buffer.size; i++)
    {
        int is_end = (i == filelist_buffer.size);
        int is_newline =
            !is_end &&
            (filelist_buffer.data[i] == '\n' ||
             filelist_buffer.data[i] == '\r');

        if (is_end || is_newline)
        {
            size_t len = i - start;

            if (len > 0)
            {
                CDR_File file = {0};

                char *name = malloc(len + 1);
                memcpy(name, &filelist_buffer.data[start], len);
                name[len] = '\0';

                file.filename = name;

                char temp_path[256];
                snprintf(temp_path, sizeof(temp_path), "content/data/%s", name);

                file.path = strdup(temp_path);

                if (cdr_zip_read_file(&codec->archive,
                                      file.path,
                                      &file.raw) != 0)
                {
                    printf("error reading file: %s\n", file.path);
                    // free(file.filename);
                    // free(file.path);
                    continue;
                }

                cdr_add_codec_file(codec, file);
            }

            start = i + 1;
        }
    }

    return 0;
}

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
    uint8_t *ptr = node->data;

    uint32_t C1 = cdr_read_int(ptr + 0, 4);
    uint32_t U1 = cdr_read_int(ptr + 4, 4);
    uint32_t C2 = cdr_read_int(ptr + 8, 4);
    uint32_t U2 = cdr_read_int(ptr + 12, 4);

    uint8_t *cmp_part1 = ptr + 16 + 8;
    uint8_t *cmp_part2 = ptr + 16 + 8 + C1;

    CDR_Buffer part1;
    part1.data = malloc(U1);
    part1.size = U1;

    CDR_Buffer part2;
    part2.data = malloc(U2);
    part2.size = U2;

    cdr_deflate_decompress(cmp_part1, C1, &part1.data, &part1.size);
    cdr_deflate_decompress(cmp_part2, C2, &part2.data, &part2.size);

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
        cdr_riff_decode_with_sizes(riff, part1, riff_sizes);

        if (!CDR_MATCH4(riff->root->id, CDR_MAGIC_RIFF))
        {
            CDR_Riff_Node *riff_node = cdr_riff_create_riff("cmpr", riff->raw.size + 4);
            cdr_riff_add_child(riff_node, riff->root);
            riff->root = riff_node;
        }
        *out_riff = riff;
        char path[256];

        snprintf(path, sizeof(path),
                 "./%s.riff.dat", filename);
        cdr_riff_write_to_path(path, riff);
        cdr_print_riff(riff, current_gen);
        printf("\n\n");
    }

    free(part1.data);
    free(part2.data);
    free(riff_sizes);

    return 0;
}

int cdr_parse_list_obj(CDR_Codec *codec, CDR_Layout_Object *obj, CDR_Riff_Node *node)
{

    while (node)
    {

        // cdr_print_riff_node(node);

        uint8_t *ptr = (uint8_t *)node->data;
        switch (node->token)
        {
        case CDR_TOKEN_SPID:
        {
            cdr_parse_chuck_spid(codec, &obj->spid, ptr);
            obj->data_file_id = obj->spid.data_file_id;
            obj->data_size += obj->spid.data_size;
            obj->data_offset = obj->spid.data_offset;
            break;
        }
        case CDR_TOKEN_BBOX:
        {
            cdr_parse_chuck_bbox(codec, &obj->bbox, ptr);
            obj->data_file_id = obj->bbox.data_file_id;
            obj->data_size += obj->bbox.data_size;
            break;
        }

        case CDR_TOKEN_OBBX:
        {
            cdr_parse_chuck_obbx(codec, &obj->obbx, ptr);
            obj->data_file_id = obj->obbx.data_file_id;
            obj->data_size += obj->obbx.data_size;
            break;
        }

        case CDR_TOKEN_LODA:
        {
            obj->loda.size = node->size;
            obj->loda.offset = node->offset;
            cdr_parse_chuck_loda(codec, &obj->loda, ptr);
            obj->data_file_id = obj->loda.data_file_id;
            obj->data_size += obj->loda.data_size;
            break;
        }
        case CDR_TOKEN_FTIL:
        {
            cdr_parse_chuck_ftil(codec, &obj->ftil, ptr);
            obj->data_file_id = obj->ftil.data_file_id;
            obj->data_size += obj->ftil.data_size;
            break;
        }
        case CDR_TOKEN_TRFD:
        {
            cdr_parse_chuck_trfd(codec, &obj->trfd, ptr);
            obj->data_file_id = obj->trfd.data_file_id;
            obj->data_size += obj->trfd.data_size;
            break;
        }
        case CDR_TOKEN_TXSM:
        {
            cdr_parse_chuck_txsm(codec, &obj->txsm, ptr);
            obj->has_txsm = true;
            obj->data_file_id = obj->txsm.data_file_id;
            obj->data_size += obj->txsm.data_size;
            break;
        }
        case CDR_TOKEN_TXTJ:
        {

            cdr_parse_chuck_txtj(codec, &obj->txtj, ptr);
            obj->has_txtj = true;
            obj->data_file_id = obj->txtj.data_file_id;
            obj->data_size += obj->txtj.data_size;
            break;
        }
        }

        if (node->children)
            cdr_parse_list_obj(codec, obj, node->children);

        node = node->next;
    }
    return 0;
}

int cdr_chunk_decode(CDR_Codec *codec, CDR_Riff_Node *node)
{
    if (!codec || !node)
        return -1;

    uint8_t *ptr = (uint8_t *)node->data;

    switch (node->token)
    {

    case CDR_TOKEN_MCFG:
    {
        cdr_parse_chuck_mcfg(codec, &codec->layout->doc.mcfg, ptr);
        break;
    }

    case CDR_TOKEN_PAGE:
    {
        CDR_Layout_Page *page = cdr_create_codec_page();
        cdr_add_codec_page(codec, page);
        codec->ctx->current_page = page;
        break;
    }

    case CDR_TOKEN_LAYR:
    {
        CDR_Layout_Layer *layer = cdr_create_codec_layer();
        cdr_add_codec_layer(codec->ctx->current_page, layer);
        codec->ctx->current_layer = layer;
        break;
    }

    case CDR_TOKEN_OBJ:
    {
        CDR_Layout_Object *object = cdr_create_codec_object();
        object->size = node->size;
        object->offset = node->offset;

        cdr_parse_list_obj(codec, object, node->children);
        cdr_add_codec_object(codec->ctx->current_layer, object);
        codec->ctx->current_object = object;
        codec->ctx->current_shape_type = object->loda.shape_type;
        break;
    }
    }
}

int cdr_parse_riff_tree(CDR_Codec *codec, CDR_Riff_Node *node)
{
    while (node)
    {

        if (node->token == CDR_TOKEN_CMPR)
        {
            CDR_Riff *riff;
            cdr_decode_cmpr(node, &riff);
            cdr_parse_riff_tree(codec, riff->root);
        }
        else
        {
            cdr_chunk_decode(codec, node);
        }

        if (node->children)
            cdr_parse_riff_tree(codec, node->children);

        node = node->next;
    }
    return 0;
}

int cdr_parse_riff(CDR_Codec *codec)
{
    CDR_Riff_Node *root = codec->riff->root;
    cdr_parse_riff_tree(codec, root);
}

int cdr_parse_wl(CDR_Codec *codec)
{
    if (codec->raw.size < sizeof(CDR_Codec_WL)) return -1;

    uint8_t *ptr = codec->raw.data;
    
 
    memcpy(codec->wl, ptr, sizeof(CDR_Codec_WL));

 
    printf("Magic: %.2s\n", codec->wl->magic);
    printf("Version: %d\n", codec->wl->version[0], codec->wl->version[1]);

    return 0;
}


int cdr_decode(CDR *cdr)
{

    CDR_Codec *codec = cdr->codec;
    // parse all xml files
    if (cdr->version > 1300 && cdr->codec->format == CDR_FORMAT_ZIP)
    {
        cdr_parse(cdr);
    }

    // decode riff file gen1

    if (cdr->version <= 200)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_1);
        current_gen = CDR_FORMAT_GEN_1;
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, codec->raw);
    }

    if (cdr->version > 200 && cdr->version <= 1300)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_2);
        current_gen = CDR_FORMAT_GEN_1;
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, codec->raw);
    }

    // decode riff file gen2
    CDR_Buffer riff_buffer;
    if (cdr->version > 1300 && cdr->version < 1600)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_3);
        current_gen = CDR_FORMAT_GEN_2;
        cdr_zip_read_file(&codec->archive, "content/riffData.cdr", &riff_buffer);
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, riff_buffer);
    }

    // decode riff file gen3
    if (cdr->version >= 1600)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_4);
        current_gen = CDR_FORMAT_GEN_3;
        cdr_init_codec_files(codec);
        cdr_zip_read_file(&codec->archive, "content/root.dat", &riff_buffer);
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, riff_buffer);
    }

    filename = cdr->file->filename;

    if (cdr->version > 200)
    {
        cdr_parse_riff(codec);
    }
    else
    {
        // WL format parse section
        cdr_parse_wl(codec);
    }

    return 0;
}
