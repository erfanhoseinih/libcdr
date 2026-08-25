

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

 
#include "parser_content.h"
#include "parser_metadata.h"
#include "parser_embed.h"
#include "parser_bitmaps.h"
#include "parser_font_table.h"
#include "parser_color.h"
#include "parser_wl.h"

// this is temrary for debuging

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

    // WL and RIFF format parse section
    if (cdr->version > 200)
        cdr_parse_content(context);
    else
        cdr_parse_wl(context);

    cdr_parse_bitmaps(context);

    cdr_parser_fontTable(context);

    cdr_parse_embed(context);

    return 0;
}
