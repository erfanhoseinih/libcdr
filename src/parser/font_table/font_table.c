

#include "cdr.h"
#include "context/context.h"
#include "utils/utils.h"
 

int cdr_parser_fontTable(CDR_Context *context)
{

    int num_entries = cdr_zip_num_entries(&context->source.archive);

    for (int i = 0; i < num_entries; i++)
    {
        const char *filename = cdr_zip_get_name(&context->source.archive, i);
        if (!filename)
            continue;

        const char *base = cdr_path_basename(filename);

        if (strncmp(base, "fontTable.dat", 13) != 0)
            continue;

        CDR_Buffer buffer;
        if (cdr_zip_read_entry(&context->source.archive, i, &buffer) != 0)
        {
            fprintf(stderr, "cdr_parse_fontTable: failed to read entry %s\n", filename);
            continue;
        }

        context->resources.font_table->id = cdr_read_uint(buffer.data, 4);
        context->resources.font_table->size = cdr_read_uint(buffer.data + 4, 4);

        // printf("FontTable id %d size %d\n", context->font_table->id, context->font_table->size);
    }
}
