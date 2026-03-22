
#include <stdio.h>
#include <stdlib.h>
#include <zip.h>

#include "structs.h"
#include "decode.h"
#include "utils.h"
#include "parse.h"

int cdr_extract(CDR *cdr)
{
    int err = 0;

    zip_t *archive = zip_open(cdr->path, ZIP_RDONLY, &err);

    if (!archive)
    {
        fprintf(stderr, "Failed to open CDR file\n");
        return -1;
    }

    cdr->archive.zip = archive;
    cdr->archive.num_entries = zip_get_num_entries(archive, 0);


    return 0;
}

void cdr_close(CDR *cdr)
{
    if (!cdr)
        return;

    if (cdr->archive.zip)
    {
        zip_close(cdr->archive.zip);
        cdr->archive.zip = NULL;
    }

    if (cdr->root)
    {
        free(cdr->root->chunks);
        free(cdr->root->lists);
        free(cdr->root);
        cdr->root = NULL;
    }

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

void cdr_destroy(CDR *cdr)
{
    if (!cdr)
        return;

    cdr_close(cdr);
    free(cdr);
}

CDR *cdr_open(const char *path)
{
    CDR *cdr = calloc(1, sizeof(CDR));
    if (!cdr)
        return NULL;

    cdr->path = path;
    cdr->root = calloc(1, sizeof(CDR_Root));

    if (cdr_extract(cdr) != 0)
    {
        free(cdr);
        return NULL;
    }

    if (cdr_parse(cdr) != 0)
    {
        cdr_close(cdr);
        free(cdr);
        return NULL;
    }

    if (cdr_decode(cdr) != 0)
    {
        cdr_destroy(cdr);
        return NULL;
    }

    return cdr;
}