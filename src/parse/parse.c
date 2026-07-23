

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
#include "color.h"

#include "layout_loader.h"
#include "parse_chunks.h"
#include "parse_metadata.h"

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

int cdr_parse_obj_chunks(CDR_Codec *codec, CDR_Layout_Object *obj, CDR_Riff_Node *node)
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
        default:
            break;
        }

        if (node->children)
            cdr_parse_obj_chunks(codec, obj, node->children);

        node = node->next;
    }
    return 0;
}

int cdr_parse_layer_chunks(CDR_Codec *codec, CDR_Layout_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chuck_flgs(codec, &lyr->flags, (uint8_t *)node->data);
        }

        else if (node->token == CDR_TOKEN_OBJ)
        {

            CDR_Layout_Object *object = cdr_create_codec_object();
            object->size = node->size;
            object->offset = node->offset;
            codec->ctx->current_object = object;
            codec->ctx->node_parent = CDR_TOKEN_OBJ;

            cdr_parse_obj_chunks(codec, object, node->children);
            cdr_add_codec_object(codec->ctx->current_layer, object);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_page_chunks(CDR_Codec *codec, CDR_Layout_Page *page, CDR_Riff_Node *node)
{
    while (node)
    {
        switch (node->token)
        {
        case CDR_TOKEN_LAYR:
        {
            CDR_Layout_Layer *layer = cdr_create_codec_layer();

            codec->ctx->current_layer = layer;
            codec->ctx->node_parent = CDR_TOKEN_LAYR;

            cdr_parse_layer_chunks(codec, layer, node->children);

            cdr_add_codec_layer(codec->ctx->current_page, layer);

            codec->ctx->node_parent = CDR_TOKEN_PAGE;
            break;
        }

        default:
        {

            if (node->children && node->token != CDR_TOKEN_OBJ)
                cdr_parse_page_chunks(codec, page, node->children);

            break;
        }
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_riff_tree(CDR_Codec *codec, CDR_Riff_Node *node)
{
    while (node)
    {
        uint8_t *ptr = (uint8_t *)node->data;

        if (node->token == CDR_TOKEN_CMPR)
        {
            CDR_Riff *riff = calloc(1, sizeof(CDR_Riff));
            cdr_decode_cmpr(node, &riff);

            if (riff && riff->root)
                cdr_parse_riff_tree(codec, riff->root);
        }
        else if (node->token == CDR_TOKEN_MCFG)
        {
            cdr_parse_chuck_mcfg(codec, &codec->layout->doc.mcfg, ptr);
        }
        else if (node->token == CDR_TOKEN_PAGE)
        {

            CDR_Layout_Page *page = cdr_create_codec_page();
            codec->ctx->current_page = page;
            codec->ctx->node_parent = CDR_TOKEN_PAGE;

            cdr_parse_page_chunks(codec, page, node->children);

            cdr_add_codec_page(codec, page);

            node = node->next;
            continue;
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
    if (codec->raw.size < sizeof(CDR_Codec_WL))
        return -1;

    uint8_t *ptr = codec->raw.data;

    memcpy(codec->wl, ptr, sizeof(CDR_Codec_WL));

    printf("Magic: %.2s\n", codec->wl->magic);
    printf("Version: %d\n", codec->wl->version);

    return 0;
}

int cdr_extract(CDR *cdr)
{
    CDR_Zip_Archive *archive = &cdr->codec->archive;

    for (size_t i = 0; i < archive->num_entries; i++)
    {
        const char *name = cdr_zip_get_name(archive, i);

        if (!name)
            continue;

        if (!strstr(name, ".xml"))
            continue;

        if (!strstr(name, "metadata.xml"))
            continue;

        CDR_Buffer xml_file;
        if (cdr_zip_read_file(archive, name, &xml_file) != 0)
            return -1;

        cdr_read_xml(cdr, xml_file, name);

        free(xml_file.data);
        break;
    }

    return 0;
}

int cdr_parse_bitmaps(CDR_Codec *codec)
{
    /* find the Bitmaps.dat file in the whole array, not just index 0 */
    int file_index = -1;
    for (size_t i = 0; i < codec->file_count; i++)
    {
        if (strcmp(codec->files[i].filename, "Bitmaps.dat") == 0)
        {
            file_index = (int)i;
            break;
        }
    }

    if (file_index < 0)
        return -1; /* file not found */

    uint8_t *data = codec->files[file_index].raw.data;
    size_t size = codec->files[file_index].raw.size;

    size_t pos = 0;

    while (pos < size)
    {
        /* need at least 16 bytes of header (id + param1 + param2 + size) */
        if (pos + 16 > size)
        {
            fprintf(stderr, "cdr_parse_bitmaps: truncated data at offset %zu\n", pos);
            break;
        }

        CDR_Codec_Bitmap bitmap;

        bitmap.id = cdr_read_int(data + pos, 4);
        pos += 4;

        bitmap.param1 = cdr_read_int(data + pos, 4);
        pos += 4;

        bitmap.param2 = cdr_read_int(data + pos, 4);
        pos += 4;

        bitmap.size = cdr_read_int(data + pos, 4);
        pos += 4;

        /* size must be at least 8 (it includes part of the header itself) */
        if (bitmap.size < 8)
        {
            fprintf(stderr, "cdr_parse_bitmaps: invalid bitmap.size (%u) at offset %zu\n",
                    bitmap.size, pos);
            break;
        }

        size_t payload_size = (size_t)bitmap.size - 8;

        /* make sure the payload doesn't run past the end of the buffer */
        if (pos + payload_size > size)
        {
            fprintf(stderr, "cdr_parse_bitmaps: payload out of bounds at offset %zu\n", pos);
            break;
        }

        bitmap.data = data + pos - 16;

        bitmap.param3 = cdr_read_int(data + pos + 4, 4);
        bitmap.param4 = cdr_read_int(data + pos + 8, 4);
        bitmap.raw_image_size = cdr_read_int(data + pos + 26, 4);
        bitmap.width = cdr_read_int(data + pos + 46, 4);

        bitmap.height = cdr_read_int(data + pos + 50, 4);

        bitmap.pixel_count = cdr_read_int(data + pos + 66, 4);

        bitmap.pixels = data + pos + 102;

        if (CDR_MATCH2(data + pos + 102 + bitmap.pixel_count, "RI"))
        {

            bitmap.alphas = data + pos + 102 + bitmap.pixel_count + 78;
            bitmap.alpha_count = cdr_read_int(data + pos + 102 + bitmap.pixel_count + 2, 4) - 78;
            bitmap.has_alpha = true;
        }
        else
        {
            bitmap.alpha_count = 0;
            bitmap.has_alpha = false;
        }

        pos += payload_size;

        CDR_Codec_Bitmap *new_bitmaps = realloc(
            codec->bitmaps,
            (codec->bitmap_count + 1) * sizeof(CDR_Codec_Bitmap));

        if (!new_bitmaps)
        {
            fprintf(stderr, "cdr_parse_bitmaps: realloc failed\n");
            return -1; /* previous codec->bitmaps is still valid and untouched */
        }

        // printf("bitmap id %d size %d width %d height %d pixel_count %d raw_image_size %d param1 %d param2 %d param3 %d param4 %d  \n",
        //        bitmap.id, bitmap.size, bitmap.width, bitmap.height, bitmap.pixel_count, bitmap.raw_image_size, bitmap.param1, bitmap.param2, bitmap.param3, bitmap.param4);
        codec->bitmaps = new_bitmaps;
        codec->bitmaps[codec->bitmap_count] = bitmap;
        codec->bitmap_count++;
    }

    return 0;
}

int cdr_parse_color_profile(CDR_Codec *codec, CDR_Buffer icc_buffer)
{

    codec->color_ctx = cdr_icc_init(icc_buffer.data, icc_buffer.size);

    return 0;
}

int cdr_parse(CDR *cdr)
{

    CDR_Codec *codec = cdr->codec;
    // parse all xml files
    if (cdr->version > 1300 && cdr->codec->format == CDR_FORMAT_ZIP)
    {
        cdr_extract(cdr);
    }

    // decode riff file gen1
    if (cdr->version <= 200)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_1);
        current_gen = CDR_FORMAT_GEN_1;
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, codec->raw);
    }
    // decode riff file gen2
    if (cdr->version > 200 && cdr->version <= 1300)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_2);
        current_gen = CDR_FORMAT_GEN_2;
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, codec->raw);
    }

    // decode riff file gen3
    CDR_Buffer riff_buffer;
    CDR_Buffer icc_buffer;
    if (cdr->version > 1300 && cdr->version < 1600)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_3);
        current_gen = CDR_FORMAT_GEN_3;
        cdr_zip_read_file(&codec->archive, "content/riffData.cdr", &riff_buffer);
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, riff_buffer);
    }

    // decode riff file gen4
    if (cdr->version >= 1600)
    {
        cdr_set_codec_gen(codec, CDR_FORMAT_GEN_4);
        current_gen = CDR_FORMAT_GEN_4;
        cdr_init_codec_files(codec);
        cdr_zip_read_file(&codec->archive, "content/root.dat", &riff_buffer);
        codec->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(codec->riff, riff_buffer);

        if (cdr_zip_read_file(&codec->archive, "color/profiles/cmyk/uswebcoatedswop.icc", &icc_buffer) == 0)
        {
            cdr_parse_color_profile(codec, icc_buffer);
        }
        else
        {
            // fprintf(stderr, "cdr_parse: پروفایل ICC پیدا نشد، fallback به فرمول ساده\n");
            codec->color_ctx = cdr_icc_init(NULL, 0); /* explicit fallback */
        }
    }

    filename = cdr->file->filename;

    // WL and RIFF format parse section
    if (cdr->version > 200)
        cdr_parse_riff(codec);
    else
        cdr_parse_wl(codec);

    cdr_parse_bitmaps(codec);

    cdr_load_document(cdr);

    return 0;
}
