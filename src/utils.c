
#include "../include/cdr_types.h"

void cdr_print(Cdr cdr)
{
    printf("File Name: %s\n", cdr.name);
    printf("CDR Entries Files: %d\n", cdr.num_entries);

    for (zip_int64_t i = 0; i < cdr.num_entries; i++)
    {
        const char *name = zip_get_name(cdr.data, i, 0);
        if (name)
        {
            struct zip_stat st;
            zip_stat_init(&st);

            if (zip_stat(cdr.data, name, 0, &st) == 0)
            {
                printf("File: %s, Size: %llu bytes\n", st.name, (unsigned long long)st.size);
            }
        }
    }
}



void riff_chunk_print(RiffChunk chunk)
{

    printf("Chunk ID: %.4s\n", chunk.id);
    printf("Chunk Size: %u bytes\n", chunk.size);
    printf("Chunk Offset: %ld bytes\n", chunk.offset);
    printf("Chunk Layer Number: %d \n", chunk.layer_num);
    printf("\n");
}

void riff_list_print(RiffList list)
{
    printf("LIST ID: %.4s\n", list.name);
    printf("LIST Size: %u bytes\n", list.size);
    printf("LIST Offset: %ld bytes\n", list.offset);
    printf("LIST Layer Number: %d \n", list.layer_num);
    printf("\n");
}


void cdr_riff_print(CdrRiff RIFFcdr)
{
    for (int i = 0; i < RIFFcdr.chunk_count; i++)
    {
        riff_chunk_print(RIFFcdr.chunks[i]);
    }
}