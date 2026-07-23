#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"

#define INITIAL_CAPACITY 4

static void *cdr_realloc_array(void *ptr, size_t new_count, size_t size)
{
    void *p = realloc(ptr, new_count * size);
    return p;
}

static char *cdr_strdup(const char *s)
{
    if (!s)
        return NULL;

    size_t len = strlen(s) + 1;
    char *d = malloc(len);

    if (!d)
        return NULL;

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

/* ----------------------------- page --------------------------------- */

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

/* ----------------------------- layer -------------------------------- */

CDR_Layer *cdr_layer_add(CDR_Page *page, const char *name)
{
    if (!page)
        return NULL;

    size_t new_count = page->layer_count + 1;

    CDR_Layer *layers = cdr_realloc_array(
        page->layers,
        new_count,
        sizeof(CDR_Layer));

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
        sizeof(CDR_Object));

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

    obj->transform.x = x;
    obj->transform.y = y;
    obj->data.rect.width = width;
    obj->data.rect.height = height;

    obj->data.rect.rx = 0;
    obj->data.rect.ry = 0;

    return obj;
}

/* ----------------------------- ellipse ------------------------------ */

CDR_Object *cdr_ellipse(
    CDR_Layer *layer,
    float width,
    float height,
    float start_angle,
    float end_angle)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_ELLIPSE);

    if (!obj)
        return NULL;

    obj->data.ellipse.width = width;
    obj->data.ellipse.height = height;
    obj->data.ellipse.start_angle = start_angle;
    obj->data.ellipse.end_angle = end_angle;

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
    const uint8_t *pixels,
    size_t pixel_count,
    const uint8_t *alphas,
    size_t alpha_count,
    float x,
    float y,
    int width,
    int height,
    CDR_Bitmap_Channel channel)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_BITMAP);

    if (!obj)
        return NULL;

    obj->data.bitmap.pixels = malloc(pixel_count);

    if (!obj->data.bitmap.pixels)
        return NULL;

    memcpy(obj->data.bitmap.pixels, pixels, pixel_count);

    obj->data.bitmap.pixel_count = pixel_count;



    obj->data.bitmap.alphas = malloc(alpha_count);

    if (!obj->data.bitmap.alphas)
        return NULL;

    memcpy(obj->data.bitmap.alphas, alphas, alpha_count);

    obj->data.bitmap.alpha_count = alpha_count;

    obj->data.bitmap.x = x;
    obj->data.bitmap.y = y;

    obj->data.bitmap.width = width;
    obj->data.bitmap.height = height;

    obj->data.bitmap.channel = channel;

    return obj;
}

/* ----------------------------- polygon ------------------------------- */

CDR_Object *cdr_polygon(
    CDR_Layer *layer,
    int sides_count, int sharpness)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_POLYGON);
    if (!obj)
        return NULL;

    obj->data.polygon.sides_count = sides_count;
    obj->data.polygon.sharpness = sharpness;
    obj->data.polygon.node_count = 0;

    return obj;
}

int cdr_polygon_add_node(CDR_Object *obj, float x, float y, int type)
{
    if (!obj || obj->type != CDR_OBJ_POLYGON)
        return -1;

    CDR_Polygon *polygon = &obj->data.polygon;
    size_t new_count = polygon->node_count + 1;

    CDR_Node *new_nodes = (CDR_Node *)cdr_realloc_array(
        polygon->nodes,
        new_count,
        sizeof(CDR_Node));

    if (!new_nodes)
        return -1;

    polygon->nodes = new_nodes;
    polygon->nodes[polygon->node_count].x = x;
    polygon->nodes[polygon->node_count].y = y;
    polygon->nodes[polygon->node_count].type = type;
    polygon->node_count = new_count;

    return 0;
}

/* ----------------------------- curve ------------------------------- */

CDR_Object *cdr_curve(CDR_Layer *layer)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_CURVE);
    if (!obj)
        return NULL;

    obj->data.curve.nodes = NULL;
    obj->data.curve.node_count = 0;
    obj->data.curve.segments = NULL;
    obj->data.curve.segment_count = 0;
    obj->data.curve.closed = 0;

    return obj;
}

int cdr_curve_add_node(CDR_Object *obj, float x, float y, int type)
{
    if (!obj || obj->type != CDR_OBJ_CURVE)
        return -1;

    CDR_Curve *curve = &obj->data.curve;
    size_t new_count = curve->node_count + 1;

    CDR_Node *new_nodes = (CDR_Node *)cdr_realloc_array(
        curve->nodes,
        new_count,
        sizeof(CDR_Node));

    if (!new_nodes)
        return -1;

    curve->nodes = new_nodes;
    curve->nodes[curve->node_count].x = x;
    curve->nodes[curve->node_count].y = y;
    curve->nodes[curve->node_count].type = type;
    curve->node_count = new_count;

    return 0;
}

/* ----------------------------- table ------------------------------- */

CDR_Object *cdr_table(
    CDR_Layer *layer,
    float cx)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_TABLE);
    if (!obj)
        return NULL;

    obj->data.table.num = cx;
    return obj;
}

static CDR_Color cdr_color_none(void)
{
    CDR_Color c;

    c.type = CDR_PAINT_NONE;
    c.r = 0;
    c.g = 0;
    c.b = 0;
    c.a = 255;

    return c;
}

static CDR_Color cdr_color_rgba(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    CDR_Color c;

    c.type = CDR_PAINT_SOLID;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;

    return c;
}

static CDR_Style cdr_style_default(void)
{
    CDR_Style style;

    style.fill = cdr_color_none();
    style.stroke = cdr_color_rgba(0, 0, 0, 255);

    style.stroke_width = 1.0f;

    style.opacity = 1.0f;
    style.fill_opacity = 1.0f;
    style.stroke_opacity = 1.0f;

    return style;
}

void cdr_object_set_fill(CDR_Object *obj, const char *hex)
{
    if (!obj)
        return;

    if (!cdr_hex_to_color(hex, &obj->style.fill))
        obj->style.fill = cdr_color_none();
}

void cdr_object_set_no_fill(CDR_Object *obj)
{
    if (!obj)
        return;

    obj->style.fill = cdr_color_none();
}

void cdr_object_set_stroke(CDR_Object *obj, const char *hex, float width)
{
    if (!obj)
        return;

    if (!cdr_hex_to_color(hex, &obj->style.stroke))
        obj->style.stroke = cdr_color_none();

    obj->style.stroke_width = width;
}

void cdr_object_set_no_stroke(CDR_Object *obj)
{
    if (!obj)
        return;

    obj->style.stroke = cdr_color_none();
    obj->style.stroke_width = 0.0f;
}

static float cdr_clamp01(float v)
{
    if (v < 0.0f)
        return 0.0f;

    if (v > 1.0f)
        return 1.0f;

    return v;
}

void cdr_object_set_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->style.opacity = cdr_clamp01(opacity);
}

void cdr_object_set_fill_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->style.fill_opacity = cdr_clamp01(opacity);
}

void cdr_object_set_stroke_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->style.stroke_opacity = cdr_clamp01(opacity);
}
