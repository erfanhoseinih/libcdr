
#include <stdlib.h>
#include "cdr.h"

#include "context/context.h"

#include "riff/riff.h"
#include "deflate/deflate.h"
#include "zip.h"

#include "io.h"
#include "color.h"
#include "utils/utils.h"
#include "tokens.h"

#include "parser.h"

#include "root_loader.h"
#include "parser_chunks.h"
#include "parser_metadata.h"

#define CDR_EMBED_SKIP_BYTES 4

static int cdr_embed_read_section(CDR_Context_Embed *embed, size_t *offset, int type)
{
    uint32_t seg_size;

    memcpy(&seg_size, embed->data + *offset, sizeof(uint32_t));
    *offset += CDR_EMBED_SKIP_BYTES;

    // printf("[Section %d] offset %zu seg_size %u total %zu\n",
    //        type, *offset, seg_size, embed->size);

    if (embed->segment_count == embed->segment_capacity)
    {
        size_t new_capacity = embed->segment_capacity ? embed->segment_capacity * 2 : 8;
        CDR_Embed_Segment *tmp = realloc(embed->segments,
                                         new_capacity * sizeof(CDR_Embed_Segment));
        if (!tmp)
            return -1;

        embed->segments = tmp;
        embed->segment_capacity = new_capacity;
    }

    CDR_Embed_Segment *seg = &embed->segments[embed->segment_count];
    seg->size = seg_size;
    seg->offset = (uint32_t)*offset;
    seg->data = embed->data + *offset;

    embed->segment_count++;

    return 0;
}

static inline CDR_Embed_Segment *cdr_embed_last_segment(CDR_Context_Embed *embed)
{
    return &embed->segments[embed->segment_count - 1];
}

static int cdr_embed_parse_segments(CDR_Context_Embed *embed)
{
    size_t offset = 4; // skip 4-byte file-level header

    // --- section 0: header1 ---
    if (cdr_embed_read_section(embed, &offset, 0) != 0)
        return -1;
    offset += cdr_embed_last_segment(embed)->size;
    offset += 4;

    // --- section 1: header2 ---
    if (cdr_embed_read_section(embed, &offset, 1) != 0)
        return -1;
    offset += cdr_embed_last_segment(embed)->size;
    offset -= CDR_EMBED_SKIP_BYTES;
    offset += 4;

    // --- section 2: pre-font header ---
    if (cdr_embed_read_section(embed, &offset, 2) != 0)
        return -1;

    CDR_Embed_Segment *header3 = cdr_embed_last_segment(embed);

    uint32_t inner_size;
    memcpy(&inner_size, embed->data + (header3->offset),
           sizeof(uint32_t));

    embed->font_binary_size = inner_size; // <-- سایز واقعی فونت رو نگه می‌داریم

    size_t remaining_size = header3->size - inner_size;

    offset += remaining_size;
    offset -= 8;

    // printf("inner_size %u  offset %zu  remaining_size %zu\n",
    //        inner_size, offset, remaining_size);

    // --- section 3: شروع داده‌ی باینری فونت ---

    if (cdr_embed_read_section(embed, &offset, 3) != 0)
        return -1;

    offset += inner_size;
    // printf("embed->size %zu  offset %zu\n", embed->size, offset);
    embed->segments[embed->segment_count - 1].size = inner_size;

    return (offset == embed->size) ? 0 : -1;
}

static const char *cdr_font_type_name(CDR_Font_Type type)
{
    switch (type)
    {
    case CDR_FONT_TYPE_TRUETYPE:
        return "TrueType";
    case CDR_FONT_TYPE_OPENTYPE:
        return "OpenType (CFF)";
    case CDR_FONT_TYPE_TRUE:
        return "TrueType (legacy 'true')";
    case CDR_FONT_TYPE_COLLECTION:
        return "TrueType Collection";
    default:
        return "Unknown";
    }
}

static CDR_Font_Type cdr_font_detect_type(const uint8_t *data, size_t size)
{
    if (size < 4)
        return CDR_FONT_TYPE_UNKNOWN;

    if (memcmp(data, "\x00\x01\x00\x00", 4) == 0)
        return CDR_FONT_TYPE_TRUETYPE;

    if (memcmp(data, "OTTO", 4) == 0)
        return CDR_FONT_TYPE_OPENTYPE;

    if (memcmp(data, "true", 4) == 0)
        return CDR_FONT_TYPE_TRUE;

    if (memcmp(data, "ttcf", 4) == 0)
        return CDR_FONT_TYPE_COLLECTION;

    return CDR_FONT_TYPE_UNKNOWN;
}

static int cdr_embed_extract_font(CDR_Context_Embed *embed)
{
    if (embed->segment_count == 0)
        return -1;

    CDR_Embed_Segment *last = &embed->segments[embed->segment_count - 1];

    embed->font_size = embed->font_binary_size;

    if (embed->font_size == 0 || embed->font_size > last->size)
    {
        fprintf(stderr, "cdr_embed_extract_font: invalid font_binary_size (%zu) vs segment size (%u)\n",
                embed->font_size, last->size);
        return -1;
    }

    embed->font_data = malloc(embed->font_size); 
    if (!embed->font_data)
        return -1;

    for (size_t i = 0; i < embed->font_size; i++)
        embed->font_data[i] = last->data[i] ^ 0x50;

    CDR_Font_Type type = cdr_font_detect_type(embed->font_data, embed->font_size);

    if (type == CDR_FONT_TYPE_UNKNOWN)
    {
        fprintf(stderr,
                "cdr_embed_extract_font: unrecognized font header for '%s' "
                "(size=%zu, first bytes: %02X %02X %02X %02X)\n",
                embed->filename, embed->font_size,
                embed->font_size > 0 ? embed->font_data[0] : 0,
                embed->font_size > 1 ? embed->font_data[1] : 0,
                embed->font_size > 2 ? embed->font_data[2] : 0,
                embed->font_size > 3 ? embed->font_data[3] : 0);

        free(embed->font_data);
        embed->font_data = NULL;
        embed->font_size = 0;
        return -1;
    }

    embed->font_type = type;

    // printf("cdr_embed_extract_font: '%s' -> %s font (%zu bytes)\n",
    //        embed->filename, cdr_font_type_name(type), embed->font_size);

    return 0;
}

static void cdr_embed_free(CDR_Context_Embed *embed)
{
    free(embed->data);       // این هنوز جا افتاده (یادآوری قبلی)
    free(embed->segments);
    free(embed->font_data);  // فقط یک‌بار
    free(embed->filename);
}

int cdr_parse_embed(CDR_Context *context)
{
    int num_entries = cdr_zip_num_entries(&context->archive);

    for (int i = 0; i < num_entries; i++)
    {
        const char *filename = cdr_zip_get_name(&context->archive, i);
        if (!filename)
            continue;

        const char *base = cdr_path_basename(filename);

        // فقط فایل‌هایی که basename‌شون با "embedding" شروع میشه
        if (strncmp(base, "embedding", 9) != 0)
            continue;

        CDR_Buffer buffer;
        if (cdr_zip_read_entry(&context->archive, i, &buffer) != 0)
        {
            fprintf(stderr, "cdr_parse_embed: failed to read entry %s\n", filename);
            continue;
        }

        // grow آرایه‌ی embeds
        if (context->embed_count == context->embed_capacity)
        {
            size_t new_capacity = context->embed_capacity ? context->embed_capacity * 2 : 4;
            CDR_Context_Embed *tmp = realloc(context->embeds,
                                             new_capacity * sizeof(CDR_Context_Embed));
            if (!tmp)
                return -1;

            context->embeds = tmp;
            context->embed_capacity = new_capacity;
        }

        CDR_Context_Embed *embed = &context->embeds[context->embed_count];
        memset(embed, 0, sizeof(CDR_Context_Embed));

        embed->filename = strdup(base); // بهتره basename رو ذخیره کنی، نه کل مسیر
        embed->data = buffer.data;
        embed->size = buffer.size;

        if (cdr_embed_parse_segments(embed) != 0)
        {
            cdr_embed_free(embed);
            continue;
        }

        if (cdr_embed_extract_font(embed) != 0)
        {
            cdr_embed_free(embed);
            continue;
        }

        context->embed_count++;
    }

    return (context->embed_count > 0) ? 0 : -1;
}
