#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"
#include "utils/utils.h"


void cdr_page_clear(CDR_Page *page)
{
    if (!page)
        return;

    if (page->layers)
    {
        for (size_t i = 0; i < page->layer_count; i++)
        {
            CDR_Layer *layer = &page->layers[i];

            if (layer->name)
            {
                free(layer->name);
                layer->name = NULL;
            }

            if (layer->objects)
            {

                for (size_t j = 0; j < layer->object_count; j++)
                {
                    /* cdr_object_clear(&layer->objects[j]); */
                }
                free(layer->objects);
                layer->objects = NULL;
            }
        }
        free(page->layers);
        page->layers = NULL;
    }

    page->layer_count = 0;
}

CDR_Page *cdr_master_page_set(CDR *cdr, float width, float height)
{
    if (!cdr)
        return NULL;

    if (cdr->has_master_page)
    {
        cdr_page_clear(&cdr->master_page);
    }

    memset(&cdr->master_page, 0, sizeof(CDR_Page));

    cdr->master_page.index = -1;
    cdr->master_page.width = width;
    cdr->master_page.height = height;

    cdr->has_master_page = true;

    return &cdr->master_page;
}

CDR_Page *cdr_page_add(CDR *cdr, float width, float height)
{
    if (!cdr)
        return NULL;

    size_t new_count = cdr->page_count + 1;

    CDR_Page *pages = cdr_realloc_array(
        cdr->pages,
        new_count,
        sizeof(CDR_Page));

    if (!pages)
        return NULL;

    cdr->pages = pages;

    CDR_Page *page = &cdr->pages[cdr->page_count];

    memset(page, 0, sizeof(CDR_Page));

    page->index = (int)cdr->page_count;
    page->width = width;
    page->height = height;

    cdr->page_count = new_count;

    return page;
}
