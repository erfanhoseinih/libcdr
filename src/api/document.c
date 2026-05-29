#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"

#define INITIAL_CAPACITY 4

static void *cdr_realloc_array(void *ptr, size_t new_count, size_t size)
{
    void *p = realloc(ptr, new_count * size);
    return p;
}

static char *cdr_strdup(const char *s)
{
    if (!s) return NULL;

    size_t len = strlen(s) + 1;
    char *d = malloc(len);

    if (!d) return NULL;

    memcpy(d, s, len);
    return d;
}

/* ----------------------------- document ----------------------------- */

CDR *cdr_create(void)
{
    CDR *cdr = calloc(1, sizeof(CDR));

    if (!cdr)
        return NULL;

 
    cdr->version = CDR_VER_2700;

    return cdr;
}

void cdr_destroy(CDR *cdr)
{
    if (!cdr)
        return;

    cdr_close(cdr);
    free(cdr);
}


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
                /* اگر اشیاء داخل لایه هم منابع پوینتری (مثل متن یا مسیر) دارند، اینجا باید آزاد شوند */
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

    /* اگر از قبل صفحه مستر تنظیم شده بود، محتوای داینامیک آن (لایه‌ها/آبجکت‌ها) را آزاد می‌کنیم */
    if (cdr->has_master_page)
    {
        cdr_page_clear(&cdr->master_page);
    }

    /* ریست کردن ساختار تعبیه شده */
    memset(&cdr->master_page, 0, sizeof(CDR_Page));

    cdr->master_page.index = -1; /* ایندکس خاص برای مشخص کردن صفحه مستر */
    cdr->master_page.width = width;
    cdr->master_page.height = height;

    /* فعال کردن فلگ وجود صفحه مستر */
    cdr->has_master_page = true;

    /* بازگرداندن اشاره‌گر به این فیلد تعبیه شده */
    return &cdr->master_page;
}


/* ----------------------------- page --------------------------------- */

CDR_Page *cdr_page_add(CDR *cdr, float width, float height)
{
    if (!cdr)
        return NULL;

    size_t new_count = cdr->page_count + 1;

    CDR_Page *pages = cdr_realloc_array(
        cdr->pages,
        new_count,
        sizeof(CDR_Page)
    );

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

/* ----------------------------- layer -------------------------------- */

CDR_Layer *cdr_layer_add(CDR_Page *page, const char *name)
{
    if (!page)
        return NULL;

    size_t new_count = page->layer_count + 1;

    CDR_Layer *layers = cdr_realloc_array(
        page->layers,
        new_count,
        sizeof(CDR_Layer)
    );

    if (!layers)
        return NULL;

    page->layers = layers;

    CDR_Layer *layer = &page->layers[page->layer_count];

    memset(layer, 0, sizeof(CDR_Layer));

    layer->name = cdr_strdup(name);
    layer->visible = 1;
    layer->locked = 0;

    page->layer_count = new_count;

    return layer;
}

/* ----------------------------- object ------------------------------- */

CDR_Object *cdr_object_add(CDR_Layer *layer, CDR_ObjectType type)
{
    if (!layer)
        return NULL;

    size_t new_count = layer->object_count + 1;

    CDR_Object *objects = cdr_realloc_array(
        layer->objects,
        new_count,
        sizeof(CDR_Object)
    );

    if (!objects)
        return NULL;

    layer->objects = objects;

    CDR_Object *obj = &layer->objects[layer->object_count];

    memset(obj, 0, sizeof(CDR_Object));

    obj->type = type;

    layer->object_count = new_count;

    return obj;
}

/* ----------------------------- rectangle ---------------------------- */

CDR_Object *cdr_rect(
    CDR_Layer *layer,
    float x,
    float y,
    float width,
    float height)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_RECT);

    if (!obj)
        return NULL;

    obj->data.rect.x = x;
    obj->data.rect.y = y;
    obj->data.rect.width = width;
    obj->data.rect.height = height;

    obj->data.rect.rx = 0;
    obj->data.rect.ry = 0;

    return obj;
}

/* ----------------------------- ellipse ------------------------------ */

CDR_Object *cdr_ellipse(
    CDR_Layer *layer,
    float cx,
    float cy,
    float rx,
    float ry)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_ELLIPSE);

    if (!obj)
        return NULL;

    obj->data.ellipse.cx = cx;
    obj->data.ellipse.cy = cy;
    obj->data.ellipse.rx = rx;
    obj->data.ellipse.ry = ry;

    return obj;
}

/* ----------------------------- text -------------------------------- */

CDR_Object *cdr_text(
    CDR_Layer *layer,
    const char *text,
    float x,
    float y)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_TEXT);

    if (!obj)
        return NULL;

    obj->data.text.text = cdr_strdup(text);
    obj->data.text.x = x;
    obj->data.text.y = y;

    obj->data.text.font_name = NULL;
    obj->data.text.font_size = 12.0f;

    obj->data.text.bold = 0;
    obj->data.text.italic = 0;
    obj->data.text.underline = 0;

    return obj;
}

/* ----------------------------- bitmap ------------------------------- */

CDR_Object *cdr_bitmap(
    CDR_Layer *layer,
    const void *data,
    size_t size,
    float x,
    float y,
    float width,
    float height)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_BITMAP);

    if (!obj)
        return NULL;

    obj->data.image.data = malloc(size);

    if (!obj->data.image.data)
        return NULL;

    memcpy(obj->data.image.data, data, size);

    obj->data.image.size = size;

    obj->data.image.x = x;
    obj->data.image.y = y;

    obj->data.image.width = width;
    obj->data.image.height = height;

    obj->data.image.mime_type = NULL;

    return obj;
}


