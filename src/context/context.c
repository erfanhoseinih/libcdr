

#include <stdlib.h>
#include "context/context.h"

CDR_Context *cdr_init_context()
{

    CDR_Context *context = (CDR_Context *)calloc(1, sizeof(CDR_Context));
    if (!context)
    {
        fprintf(stderr, "cdr_init_context: cannot allocate context\n");
        return NULL;
    }

    context->root = (CDR_Context_Root *)calloc(1, sizeof(CDR_Context_Root));
    if (!context->root)
    {
        fprintf(stderr, "cdr_init_context: cannot allocate root\n");
        free(context);
        return NULL;
    }

    context->state = (CDR_Context_State *)calloc(1, sizeof(CDR_Context_State));
    if (!context->state)
    {
        fprintf(stderr, "cdr_init_context: cannot allocate decode context\n");
        free(context->root);
        free(context);
        return NULL;
    }

    context->source.wl = (CDR_Context_WL *)calloc(1, sizeof(CDR_Context_WL));
    if (!context->source.wl)
    {
        fprintf(stderr, "cdr_init_context: cannot allocate decode context\n");
        free(context->root);
        free(context);
        return NULL;
    }

    context->resources.color = calloc(1, sizeof(CDR_Context_Color_Setting));
    if (!context->resources.color)
    {
        free(context);
        return NULL;
    }

    context->resources.font_table = calloc(1, sizeof(CDR_Context_FontTable));
    if (!context->resources.font_table)
    {
        free(context);
        return NULL;
    }

    context->source.riff_cmpr_count = 0;
    context->source.riffs_cmpr = NULL;

    context->resources.content_files = NULL;
    context->resources.content_file_count = 0;

    context->source.raw.data = NULL;
    context->source.raw.size = 0;

    context->resources.color->cmyk_icc = NULL;
    context->resources.color->rgb_icc = NULL;
    context->resources.color->gray_icc = NULL;

    context->generation = 0;

    return context;
}

CDR_Context_Page *cdr_create_context_page()
{
    CDR_Context_Page *page = malloc(sizeof(CDR_Context_Page));

    if (!page)
        return NULL;

    memset(page, 0, sizeof(CDR_Context_Page));

    page->layer_count = 0;
    page->layers = NULL;

    return page;
}

int cdr_add_context_page(CDR_Context *context, CDR_Context_Page *page)
{
    CDR_Context_Root *root = context->root;
    if (!root)
        return -1;

    size_t count = root->page_count;

    CDR_Context_Page **tmp = realloc(root->pages, (count + 1) * sizeof(CDR_Context_Page *));
    if (!tmp)
        return -1;

    root->pages = tmp;

    root->pages[count] = page;
    root->page_count++;

    return 0;
}

CDR_Context_Layer *cdr_create_context_layer()
{
    CDR_Context_Layer *layer = malloc(sizeof(CDR_Context_Layer));

    if (!layer)
        return NULL;

    memset(layer, 0, sizeof(CDR_Context_Layer));

    layer->object_count = 0;
    layer->objects = NULL;

    return layer;
}

int cdr_add_context_layer(CDR_Context_Page *page, CDR_Context_Layer *layer)
{

    if (!page)
        return -1;

    size_t count = page->layer_count;

    CDR_Context_Layer **tmp = realloc(page->layers, (count + 1) * sizeof(CDR_Context_Layer *));
    if (!tmp)
        return -1;

    page->layers = tmp;
    page->layers[count] = layer;
    page->layer_count++;

    return 0;
}

CDR_Context_Object *cdr_create_context_object()
{
    CDR_Context_Object *object = malloc(sizeof(CDR_Context_Object));

    if (!object)
        return NULL;

    memset(object, 0, sizeof(CDR_Context_Object));

    object->root_size = 0;

    return object;
}

int cdr_add_context_object(CDR_Context_Layer *layer, CDR_Context_Object *obj)
{
    size_t count = layer->object_count;

    CDR_Context_Object **tmp = realloc(layer->objects, (count + 1) * sizeof(CDR_Context_Object *));

    if (!tmp)
        return -1;

    layer->objects = tmp;

    layer->objects[count] = obj;
    layer->object_count++;

    return 0;
}

int cdr_set_context_gen(CDR_Context *context, CDR_Context_Generation gen)
{
    context->generation = gen;
}

int cdr_context_bitmap_get_by_id(CDR_Context *context, int id, CDR_Context_Bitmap **out_bitmap)
{
    for (int i = 0; i < context->resources.bitmap_count; i++)
    {
        if (context->resources.bitmaps[i].id == id)
        {
            (*out_bitmap) = &context->resources.bitmaps[i];
            return 0;
        }
    }

    return -1;
}

int cdr_context_add_file(CDR_Context *context, CDR_File file)
{

    CDR_File *tmp = realloc(
        context->resources.content_files,
        (context->resources.content_file_count + 1) * sizeof(CDR_File));

    if (!tmp)
        return -1;

    context->resources.content_files = tmp;

    context->resources.content_files[context->resources.content_file_count] = file;

    context->resources.content_file_count++;

    return 0;
}

CDR_Context_Filc *cdr_realloc_context_filc(CDR_Context_Filc *filc, size_t old_count, size_t count)
{
    CDR_Context_Filc *tmp = realloc(filc, (count + 1) * sizeof(CDR_Context_Filc));
    if (!tmp)
        return NULL;
    filc = tmp;

    if (count + 1 > old_count)
        memset(filc + old_count, 0, (count + 1 - old_count) * sizeof(CDR_Context_Filc));

    return filc;
}

CDR_Context_Filc *cdr_init_context_filc(void)
{
    CDR_Context_Filc *filc = calloc(1, sizeof(CDR_Context_Filc));
    return filc; // calloc خودش صفر می‌کنه، نیازی به memset جدا نیست
}

int cdr_add_context_filc(CDR_Context *context, CDR_Context_Filc entry)
{
    CDR_Context_Root *root = context->root;
    if (!root)
        return -1;

    size_t count = root->doc.filt.filc_count;

    CDR_Context_Filc *tmp = realloc(root->doc.filt.filc, (count + 1) * sizeof(CDR_Context_Filc));
    if (!tmp)
        return -1;

    root->doc.filt.filc = tmp;
    root->doc.filt.filc[count] = entry;
    root->doc.filt.filc_count++;

    return 0;
}



 
CDR_Context_Outl *cdr_init_context_outl(void)
{
    CDR_Context_Outl *outl = calloc(1, sizeof(CDR_Context_Outl));
    return outl;  
}

CDR_Context_Outl *cdr_realloc_context_outl(CDR_Context_Outl *outl, size_t old_count, size_t count)
{
    CDR_Context_Outl *tmp = realloc(outl, (count + 1) * sizeof(CDR_Context_Outl));
    if (!tmp)
        return NULL;
    outl = tmp;

    if (count + 1 > old_count)
        memset(outl + old_count, 0, (count + 1 - old_count) * sizeof(CDR_Context_Outl));

    return outl;
}





CDR_Context_Fill *cdr_realloc_context_fill(CDR_Context_Fill *fill, size_t old_count, size_t count)
{
    CDR_Context_Fill *tmp = realloc(fill, (count + 1) * sizeof(CDR_Context_Fill));
    if (!tmp)
        return NULL;
    fill = tmp;

    if (count + 1 > old_count)
        memset(fill + old_count, 0, (count + 1 - old_count) * sizeof(CDR_Context_Fill));

    return fill;
}

CDR_Context_Fill *cdr_init_context_fill(void)
{
    CDR_Context_Fill *fill = calloc(1, sizeof(CDR_Context_Fill));
    return fill; 
}





CDR_Context_Iccd *cdr_realloc_context_iccd(CDR_Context_Iccd *iccd, size_t old_count, size_t count)
{
    CDR_Context_Iccd *tmp = realloc(iccd, (count + 1) * sizeof(CDR_Context_Iccd));
    if (!tmp)
        return NULL;
    iccd = tmp;

    if (count + 1 > old_count)
        memset(iccd + old_count, 0, (count + 1 - old_count) * sizeof(CDR_Context_Iccd));

    return iccd;
}

CDR_Context_Iccd *cdr_init_context_iccd(void)
{
    CDR_Context_Iccd *iccd = calloc(1, sizeof(CDR_Context_Iccd));
    return iccd;  
}


CDR_Context_Bmp *cdr_realloc_context_bmp(CDR_Context_Bmp *bmp, size_t old_count, size_t count)
{
    CDR_Context_Bmp *tmp = realloc(bmp, (count + 1) * sizeof(CDR_Context_Bmp));
    if (!tmp)
        return NULL;
    bmp = tmp;

    if (count + 1 > old_count)
        memset(bmp + old_count, 0, (count + 1 - old_count) * sizeof(CDR_Context_Bmp));

    return bmp;
}

CDR_Context_Bmp *cdr_init_context_bmp(void)
{
    CDR_Context_Bmp *bmp = calloc(1, sizeof(CDR_Context_Bmp));
    return bmp;  
}
