
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "codec.h"
#include "io.h"
#include "utils.h"

int cdr_open(CDR *cdr, const char *path)
{
    if (!path || !cdr)
        return -1;

    cdr->file = cdr_io_open(path);
    if (!cdr->file)
    {
        free(cdr);
        return -1;
    }

    cdr->file->path = strdup(path);
    cdr->file->filename = cdr_get_filename_from_path(path);

    
    cdr->codec = cdr_init_codec();

    if (!cdr->file->path)
    {
        fclose(cdr->file->fp);
        free(cdr);
        return -1;
    }

    return 0;
}

void cdr_close(CDR *cdr)
{
    if (!cdr)
        return;

    if (cdr->pages)
    {
        for (size_t i = 0; i < cdr->page_count; i++)
        {
            CDR_Page *page = &cdr->pages[i];

            for (size_t j = 0; j < page->layer_count; j++)
            {
                free(page->layers[j].objects);
                page->layers[j].objects = NULL;
            }

            free(page->layers);
            page->layers = NULL;
        }

        free(cdr->pages);
        cdr->pages = NULL;
    }
}
