
 
#include "../include/cdr_utils.h"
#include "../include/cdr_types.h"

void riff_free_chunk(RiffChunk *chunk)
{
    free(chunk->data);
}

int riff_read_chunk(FILE *file, RiffChunk *chunk)
{

    char id[4];

    fread(id, sizeof(id), 1, file);
 
    if (strncmp(id, "LIST", 4) != 0)
    {
        chunk->offset = ftell(file) + 4;
        memcpy(chunk->id, id, 4);
        fread(&chunk->size, sizeof(chunk->size), 1, file);
        chunk->data = (byte *)malloc(chunk->size);
        fread(chunk->data, 1, chunk->size, file);
        chunk->layer_num = 0;

        return 1;
    }
    else
    { 
        long current_position = ftell(file);
        fseek(file, current_position - sizeof(id), SEEK_SET);
    }
    return 0;
}

int riff_read_list(FILE *file, RiffList *list)
{

    char id[4];

   
    fread(id, sizeof(id), 1, file);

    if (strncmp(id, "LIST", 4) == 0)
    {

        list->offset = ftell(file) + 4;
        memcpy(list->id, id, 4);
        fread(&list->size, sizeof(list->size), 1, file);
        fread(&list->name, sizeof(list->name), 1, file);
        list->layer_num = 0;

        return 1;
    }
    else
    {
        long current_position = ftell(file);
        fseek(file, current_position - sizeof(id), SEEK_SET);
    }

    return 0;
}

CdrRiff cdr_riff_decode(CdrRiffFile RIFFcdrfile)
{

    CdrRiff RIFFcdr;
    RiffHeader header;

    RIFFcdr.format = (char *)malloc(100 * sizeof(char));

    fread(&header, sizeof(RiffHeader), 1, RIFFcdrfile.data);

    if (strncmp(header.riff_id, "RIFF", 4) != 0)
    {
        printf("Not a RIFF file!\n");
        fclose(RIFFcdrfile.data);
        return;
    }

    RIFFcdr.filename = RIFFcdrfile.filename;
    RIFFcdr.size = header.file_size + 8;
    RIFFcdr.format = header.format;
    RIFFcdr.chunk_layer_max = 0;
    RIFFcdr.list_layer_max = 0;

    RIFFcdr.chunks = malloc(sizeof(RiffChunk) * 1024);
    RIFFcdr.lists = malloc(sizeof(RiffList) * 1024);
    RIFFcdr.chunk_count = 0;
    RIFFcdr.list_count = 0;

    while (ftell(RIFFcdrfile.data) < header.file_size)
    {
        RiffChunk chunk;
        RiffList list;

        if (riff_read_chunk(RIFFcdrfile.data, &chunk))
        {
        
            RIFFcdr.chunks[RIFFcdr.chunk_count] = chunk;
            RIFFcdr.chunk_count++;
            // printRIFFChunk(chunk);
            // free_chunk(&chunk);
        }

        if (riff_read_list(RIFFcdrfile.data, &list))
        {
            RIFFcdr.lists[RIFFcdr.list_count] = list;
            RIFFcdr.list_count++;
            // printRIFFList(list);
        }
    }

    for (int i = 0; i < RIFFcdr.list_count; i++)
    {
        for (int j = 0; j < RIFFcdr.list_count; j++)
        {
            int minNum = RIFFcdr.lists[j].offset;
            int maxNum = RIFFcdr.lists[j].offset + RIFFcdr.lists[j].size;

            if (i != j && RIFFcdr.lists[i].offset > minNum && RIFFcdr.lists[i].offset < maxNum)
            {
                RIFFcdr.lists[i].layer_num++;
             
                if (RIFFcdr.list_layer_max < RIFFcdr.lists[i].layer_num)
                {
                    RIFFcdr.list_layer_max = RIFFcdr.lists[i].layer_num;
                }
            }
        }
    }

    for (int i = 0; i < RIFFcdr.chunk_count; i++)
    {
        for (int j = 0; j < RIFFcdr.list_count; j++)
        {
            int minNum = RIFFcdr.lists[j].offset;
            int maxNum = RIFFcdr.lists[j].offset + RIFFcdr.lists[j].size;

            if (i != j && RIFFcdr.chunks[i].offset > minNum && RIFFcdr.chunks[i].offset < maxNum)
            {
                RIFFcdr.chunks[i].layer_num++;
                if (RIFFcdr.chunk_layer_max < RIFFcdr.chunks[i].layer_num)
                {
                    RIFFcdr.chunk_layer_max = RIFFcdr.chunks[i].layer_num;
                }
            }
        }
    }

    return RIFFcdr;
}
