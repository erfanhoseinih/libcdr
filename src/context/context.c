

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

    context->wl = (CDR_Context_WL *)calloc(1, sizeof(CDR_Context_WL));
    if (!context->wl)
    {
        fprintf(stderr, "cdr_init_context: cannot allocate decode context\n");
        free(context->root);
        free(context);
        return NULL;
    }

    context->color = calloc(1, sizeof(CDR_Context_Color_Setting));
    if (!context->color)
    {
        free(context);
        return NULL;
    }

    context->font_table = calloc(1, sizeof(CDR_Context_FontTable));
    if (!context->font_table)
    {
        free(context);
        return NULL;
    }

    context->content_files = NULL;
    context->content_file_count = 0;

    context->raw.data = NULL;
    context->raw.size = 0;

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
    for (int i = 0; i < context->bitmap_count; i++)
    {
        if (context->bitmaps[i].id == id)
        {
            (*out_bitmap) = &context->bitmaps[i];
            return 0;
        }
    }

    return -1;
}

int cdr_context_add_file(CDR_Context *context, CDR_File file)
{

    CDR_File *tmp = realloc(
        context->content_files,
        (context->content_file_count + 1) * sizeof(CDR_File));

    if (!tmp)
        return -1;

    context->content_files = tmp;

    context->content_files[context->content_file_count] = file;

    context->content_file_count++;

    return 0;
}
