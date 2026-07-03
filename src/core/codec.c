

#include <stdlib.h>
#include "codec.h"

CDR_Codec *cdr_init_codec()
{

    CDR_Codec *codec = (CDR_Codec *)calloc(1, sizeof(CDR_Codec));
    if (!codec)
    {
        fprintf(stderr, "cdr_init_codec: cannot allocate codec\n");
        return NULL;
    }

    codec->layout = (CDR_Layout_Root *)calloc(1, sizeof(CDR_Layout_Root));
    if (!codec->layout)
    {
        fprintf(stderr, "cdr_init_codec: cannot allocate layout\n");
        free(codec);
        return NULL;
    }

    codec->ctx = (CDR_Codec_Context *)calloc(1, sizeof(CDR_Codec_Context));
    if (!codec->ctx)
    {
        fprintf(stderr, "cdr_init_codec: cannot allocate decode context\n");
        free(codec->layout);
        free(codec);
        return NULL;
    }

    codec->wl = (CDR_Codec_WL *)calloc(1, sizeof(CDR_Codec_WL));
    if (!codec->wl)
    {
        fprintf(stderr, "cdr_init_codec: cannot allocate decode context\n");
        free(codec->layout);
        free(codec);
        return NULL;
    }

    codec->files = NULL;
    codec->file_count = 0;

    codec->raw.data = NULL;
    codec->raw.size = 0;

    codec->generation = 0;

    return codec;
}

CDR_Layout_Page *cdr_create_codec_page()
{
    CDR_Layout_Page *page = malloc(sizeof(CDR_Layout_Page));

    if (!page)
        return NULL;

    memset(page, 0, sizeof(CDR_Layout_Page));

    page->layer_count = 0;
    page->layers = NULL;

    return page;
}

int cdr_add_codec_page(CDR_Codec *codec, CDR_Layout_Page *page)
{
    CDR_Layout_Root *layout = codec->layout;
    if (!layout)
        return -1;

    size_t count = layout->page_count;

    CDR_Layout_Page **tmp = realloc(layout->pages, (count + 1) * sizeof(CDR_Layout_Page *));
    if (!tmp)
        return -1;

    layout->pages = tmp;

    layout->pages[count] = page;
    layout->page_count++;

    return 0;
}

CDR_Layout_Layer *cdr_create_codec_layer()
{
    CDR_Layout_Layer *layer = malloc(sizeof(CDR_Layout_Layer));

    if (!layer)
        return NULL;

    memset(layer, 0, sizeof(CDR_Layout_Layer));

    layer->object_count = 0;
    layer->objects = NULL;

    return layer;
}

int cdr_add_codec_layer(CDR_Layout_Page *page, CDR_Layout_Layer *layer)
{

    if (!page)
        return -1;

    size_t count = page->layer_count;

    CDR_Layout_Layer **tmp = realloc(page->layers, (count + 1) * sizeof(CDR_Layout_Layer *));
    if (!tmp)
        return -1;

    page->layers = tmp;
    page->layers[count] = layer;
    page->layer_count++;

    return 0;
}

CDR_Layout_Object *cdr_create_codec_object()
{
    CDR_Layout_Object *object = malloc(sizeof(CDR_Layout_Object));

    if (!object)
        return NULL;

    memset(object, 0, sizeof(CDR_Layout_Object));

    object->data_size = 0;

    return object;
}

int cdr_add_codec_object(CDR_Layout_Layer *layer, CDR_Layout_Object *obj)
{
    size_t count = layer->object_count;

    CDR_Layout_Object **tmp = realloc(layer->objects, (count + 1) * sizeof(CDR_Layout_Object *));

    if (!tmp)
        return -1;

    layer->objects = tmp;

    layer->objects[count] = obj;
    layer->object_count++;

    return 0;
}

int cdr_set_codec_gen(CDR_Codec *codec, CDR_Format_Generation gen)
{
    codec->generation = gen;
}

int cdr_codec_bitmap_get_by_id(CDR_Codec *codec, int id, CDR_Codec_Bitmap **out_bitmap)
{
    for (int i = 0; i < codec->bitmap_count; i++)
    {
        if (codec->bitmaps[i].id == id)
        {
            (*out_bitmap) = &codec->bitmaps[i];
            return 0;
        }
    }

    return -1;
}
