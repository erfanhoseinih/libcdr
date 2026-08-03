

#include <stdlib.h>
#include "cdr.h"

#include "context/context.h"

#include "riff/riff.h"
#include "deflate/deflate.h"
#include "zip/zip.h"

#include "io.h"
#include "color.h"
#include "utils.h"
#include "tokens.h"

#include "parser.h"

#include "root_loader.h"
#include "parser_chunks.h"
#include "parser_metadata.h"
#include "parser_embed.h"
#include "parser_bitmaps.h"
#include "parser_font_table.h"
#include "parser_color.h"

// this is temrary for debuging
static const char *filename;
///////////////////////////////

CDR_Context_Generation current_gen;

int cdr_parser_init_files(CDR_Context *context)
{
    CDR_Zip_Archive *archive = &context->archive;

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

        cdr_read_xml(context, xml_file, name);

        free(xml_file.data);
        break;
    }

    return 0;
}

int cdr_parser_init_content_files(CDR_Context *context)
{

    CDR_Buffer filelist_buffer;
    if (cdr_zip_read_file(&context->archive, "content/dataFileList.dat", &filelist_buffer) != 0)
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

                if (cdr_zip_read_file(&context->archive,
                                      file.path,
                                      &file.raw) != 0)
                {
                    printf("error reading file: %s\n", file.path);
                    // free(file.filename);
                    // free(file.path);
                    continue;
                }

                cdr_context_add_file(context, file);
            }

            start = i + 1;
        }
    }

    return 0;
}

int cdr_parse_obj_chunks(CDR_Context *context, CDR_Context_Object *obj, CDR_Riff_Node *node)
{

    while (node)
    {

        // cdr_print_riff_node(node);

        uint8_t *ptr = (uint8_t *)node->data;
        switch (node->token)
        {
        case CDR_TOKEN_SPID:
        {
            cdr_parse_chuck_spid(context, &obj->spid, ptr);
            obj->data_file_id = obj->spid.data_file_id;
            obj->data_size += obj->spid.data_size;
            obj->data_offset = obj->spid.data_offset;
            break;
        }
        case CDR_TOKEN_BBOX:
        {
            cdr_parse_chuck_bbox(context, &obj->bbox, ptr);
            obj->data_file_id = obj->bbox.data_file_id;
            obj->data_size += obj->bbox.data_size;
            break;
        }

        case CDR_TOKEN_OBBX:
        {
            cdr_parse_chuck_obbx(context, &obj->obbx, ptr);
            obj->data_file_id = obj->obbx.data_file_id;
            obj->data_size += obj->obbx.data_size;
            break;
        }

        case CDR_TOKEN_LODA:
        {
            obj->loda.size = node->size;
            obj->loda.offset = node->offset;
            cdr_parse_chuck_loda(context, &obj->loda, ptr);
            obj->data_file_id = obj->loda.data_file_id;
            obj->data_size += obj->loda.data_size;
            break;
        }
        case CDR_TOKEN_FTIL:
        {
            cdr_parse_chuck_ftil(context, &obj->ftil, ptr);
            obj->data_file_id = obj->ftil.data_file_id;
            obj->data_size += obj->ftil.data_size;
            break;
        }
        case CDR_TOKEN_TRFD:
        {
            cdr_parse_chuck_trfd(context, &obj->trfd, ptr);
            obj->data_file_id = obj->trfd.data_file_id;
            obj->data_size += obj->trfd.data_size;
            break;
        }
        case CDR_TOKEN_TXSM:
        {
            cdr_parse_chuck_txsm(context, &obj->txsm, ptr);
            obj->has_txsm = true;
            obj->data_file_id = obj->txsm.data_file_id;
            obj->data_size += obj->txsm.data_size;
            break;
        }
        case CDR_TOKEN_TXTJ:
        {

            cdr_parse_chuck_txtj(context, &obj->txtj, ptr);
            obj->has_txtj = true;
            obj->data_file_id = obj->txtj.data_file_id;
            obj->data_size += obj->txtj.data_size;
            break;
        }
        default:
            break;
        }

        if (node->children)
            cdr_parse_obj_chunks(context, obj, node->children);

        node = node->next;
    }
    return 0;
}

int cdr_parse_layer_chunks(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chuck_flgs(context, &lyr->flags, (uint8_t *)node->data);
        }

        else if (node->token == CDR_TOKEN_OBJ)
        {

            CDR_Context_Object *object = cdr_create_context_object();
            object->size = node->size;
            object->offset = node->offset;
            context->state->current_object = object;
            context->state->node_parent = CDR_TOKEN_OBJ;

            cdr_parse_obj_chunks(context, object, node->children);
            cdr_add_context_object(context->state->current_layer, object);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_page_chunks(CDR_Context *context, CDR_Context_Page *page, CDR_Riff_Node *node)
{
    while (node)
    {
        switch (node->token)
        {
        case CDR_TOKEN_LAYR:
        {
            CDR_Context_Layer *layer = cdr_create_context_layer();

            context->state->current_layer = layer;
            context->state->node_parent = CDR_TOKEN_LAYR;

            cdr_parse_layer_chunks(context, layer, node->children);

            cdr_add_context_layer(context->state->current_page, layer);

            context->state->node_parent = CDR_TOKEN_PAGE;
            break;
        }

        default:
        {

            if (node->children && node->token != CDR_TOKEN_OBJ)
                cdr_parse_page_chunks(context, page, node->children);

            break;
        }
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_riff_tree(CDR_Context *context, CDR_Riff_Node *node)
{
    while (node)
    {
        uint8_t *ptr = (uint8_t *)node->data;

        if (node->token == CDR_TOKEN_CMPR)
        {
            CDR_Riff *riff = calloc(1, sizeof(CDR_Riff));
            cdr_decode_cmpr(node, &riff);

            if (riff && riff->root)
                cdr_parse_riff_tree(context, riff->root);
        }
        else if (node->token == CDR_TOKEN_MCFG)
        {
            cdr_parse_chuck_mcfg(context, &context->root->doc.mcfg, ptr);
        }
        else if (node->token == CDR_TOKEN_PAGE)
        {

            CDR_Context_Page *page = cdr_create_context_page();
            context->state->current_page = page;
            context->state->node_parent = CDR_TOKEN_PAGE;

            cdr_parse_page_chunks(context, page, node->children);

            cdr_add_context_page(context, page);

            node = node->next;
            continue;
        }

        if (node->children)
            cdr_parse_riff_tree(context, node->children);

        node = node->next;
    }

    return 0;
}

int cdr_parse_riff(CDR_Context *context)
{
    CDR_Riff_Node *root = context->riff->root;
    cdr_parse_riff_tree(context, root);
}

int cdr_parse_wl(CDR_Context *context)
{
    if (context->raw.size < sizeof(CDR_Context_WL))
        return -1;

    uint8_t *ptr = context->raw.data;

    memcpy(context->wl, ptr, sizeof(CDR_Context_WL));

    printf("Magic: %.2s\n", context->wl->magic);
    printf("Version: %d\n", context->wl->version);

    return 0;
}

int cdr_parse(CDR *cdr)
{

    CDR_Context *context = cdr->context;
    // parse all xml files
    if (cdr->version > 1300 && cdr->context->format == CDR_FORMAT_ZIP)
    {
        cdr_parser_init_files(context);
    }

    // decode riff file gen1
    if (cdr->version <= 200)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_1);
        current_gen = CDR_FORMAT_GEN_1;
        context->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(context->riff, context->raw);
    }
    // decode riff file gen2
    if (cdr->version > 200 && cdr->version <= 1300)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_2);
        current_gen = CDR_FORMAT_GEN_2;
        context->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(context->riff, context->raw);
    }

    // decode riff file gen3
    CDR_Buffer riff_buffer;
    CDR_Buffer icc_buffer;
    if (cdr->version > 1300 && cdr->version < 1600)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_3);
        current_gen = CDR_FORMAT_GEN_3;
        cdr_zip_read_file(&context->archive, "content/riffData.cdr", &riff_buffer);
        context->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(context->riff, riff_buffer);
    }

    // decode riff file gen4
    if (cdr->version >= 1600)
    {
        cdr_set_context_gen(context, CDR_FORMAT_GEN_4);
        current_gen = CDR_FORMAT_GEN_4;
        cdr_parser_init_content_files(context);
        cdr_zip_read_file(&context->archive, "content/root.dat", &riff_buffer);
        context->riff = calloc(1, sizeof(CDR_Riff));
        cdr_riff_decode(context->riff, riff_buffer);

        if (cdr_zip_read_file(&context->archive, "color/profiles/cmyk/uswebcoatedswop.icc", &icc_buffer) == 0)
        {
            cdr_parse_color_profile(context, icc_buffer);
        }
        else
        {
            // fprintf(stderr, "cdr_parse: پروفایل ICC پیدا نشد، fallback به فرمول ساده\n");
            context->color->icc = cdr_icc_init(NULL, 0); /* explicit fallback */
        }
    }

    filename = cdr->file->filename;

    // WL and RIFF format parse section
    if (cdr->version > 200)
        cdr_parse_riff(context);
    else
        cdr_parse_wl(context);

    cdr_parse_bitmaps(context);

    cdr_parser_fontTable(context);

    cdr_parse_embed(context);

    cdr_load_document(cdr);

    return 0;
}
