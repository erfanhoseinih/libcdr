
#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"
#include "utils/utils.h"
#include "object.h"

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


 

/* ---------- کپی عمیق یک run (برای split لازمه) ---------- */

static CDR_Text_Run cdr_text_run_clone(const CDR_Text_Run *src)
{
    CDR_Text_Run r = *src;

    r.font_name = src->font_name ? cdr_strdup(src->font_name) : NULL;

    // if (src->font_axis_count > 0 && src->font_axes)
    // {
    //     r.font_axes = (CDR_Font_Axis *)malloc(sizeof(CDR_Font_Axis) * src->font_axis_count);
    //     if (r.font_axes)
    //         memcpy(r.font_axes, src->font_axes, sizeof(CDR_Font_Axis) * src->font_axis_count);
    //     else
    //         r.font_axis_count = 0;
    // }
    // else
    // {
    //     r.font_axes = NULL;
    //     r.font_axis_count = 0;
    // }

    return r;
}

/* ---------- درج یک run در ایندکس مشخص از آرایه ---------- */

static int cdr_text_insert_run(CDR_Text *t, size_t idx, CDR_Text_Run run)
{
    CDR_Text_Run *new_runs =
        (CDR_Text_Run *)realloc(t->runs, sizeof(CDR_Text_Run) * (t->run_count + 1));

    if (!new_runs)
        return 0;

    t->runs = new_runs;

    memmove(&t->runs[idx + 1], &t->runs[idx],
            sizeof(CDR_Text_Run) * (t->run_count - idx));

    t->runs[idx] = run;
    t->run_count++;
    return 1;
}

/* ---------- اطمینان از وجود مرز run دقیقاً در index ---------- */

static int cdr_text_split_run_at(CDR_Text *t, size_t index)
{
    size_t total_len = strlen(t->text);

    if (index == 0 || index >= total_len)
        return 1;   // مرز طبیعی ابتدا/انتهای متن، نیازی به split نیست

    for (size_t i = 0; i < t->run_count; i++)
    {
        CDR_Text_Run *r = &t->runs[i];
        size_t r_start = r->start_index;
        size_t r_end   = r->start_index + r->length;

        if (index == r_start || index == r_end)
            return 1;   // مرز از قبل وجود داره

        if (index > r_start && index < r_end)
        {
            size_t left_len  = index - r_start;
            size_t right_len = r_end - index;

            CDR_Text_Run right = cdr_text_run_clone(r);
            right.start_index = index;
            right.length      = right_len;
            right.text        = t->text + index;

            r->length = left_len;   // run اصلی کوتاه می‌شه، تکستش دست‌نخورده می‌مونه

            return cdr_text_insert_run(t, i + 1, right);
        }
    }

    return 0;   // index خارج از محدوده‌ی همه‌ی run هاست (نباید پیش بیاد)
}


static void cdr_text_run_init_default(
    CDR_Text_Run *run,
    char *text,
    size_t length)
{
    memset(run, 0, sizeof(CDR_Text_Run));

    run->text = text;
    run->start_index = 0;
    run->length = length;

    run->font = NULL;

    run->font_size = 12.0f;

    run->weight = 400;

    run->fill_color = (CDR_Color){0,0,0,255};
}


/* ---------- اعمال استایل روی یک بازه‌ی دلخواه از متن ---------- */

int cdr_text_set_style_range(CDR_Text *t, size_t start, size_t length,
                              const CDR_Text_Style *style)
{
    if (!t || !style || length == 0)
        return 0;

    size_t total_len = strlen(t->text);
    if (start >= total_len)
        return 0;

    size_t end = start + length;
    if (end > total_len)
        end = total_len;

    if (!cdr_text_split_run_at(t, start))
        return 0;
    if (!cdr_text_split_run_at(t, end))
        return 0;

    for (size_t i = 0; i < t->run_count; i++)
    {
        CDR_Text_Run *r = &t->runs[i];

        if (r->start_index >= start && (r->start_index + r->length) <= end)
        {
            if (style->mask & CDR_STYLE_BOLD)      r->bold      = style->bold;
            if (style->mask & CDR_STYLE_ITALIC)    r->italic    = style->italic;
            if (style->mask & CDR_STYLE_UNDERLINE) r->underline = style->underline;
            if (style->mask & CDR_STYLE_STRIKEOUT) r->strikeout = style->strikeout;
            if (style->mask & CDR_STYLE_OVERLINE)  r->overline  = style->overline;
            if (style->mask & CDR_STYLE_WEIGHT)    r->weight    = style->weight;
            if (style->mask & CDR_STYLE_FONT_SIZE) r->font_size = style->font_size;

            if (style->mask & CDR_STYLE_FONT_NAME)
            {
                free(r->font_name);
                r->font_name = style->font_name ? cdr_strdup(style->font_name) : NULL;
            }

            if (style->mask & CDR_STYLE_FILL_COLOR) r->fill_color = style->fill_color;
            if (style->mask & CDR_STYLE_H_SHIFT)    r->h_shift    = style->h_shift;
            if (style->mask & CDR_STYLE_V_SHIFT)    r->v_shift    = style->v_shift;
        }
    }

    return 1;
}




void cdr_text_free(CDR_Text *t)
{
    if (!t)
        return;

    if (t->runs)
    {
        for (size_t i = 0; i < t->run_count; i++)
        {
            free(t->runs[i].font_name);
            free(t->runs[i].text_axes);
            // توجه: run->text چیزی جدا از t->text نیست (اشاره‌گر داخل همون بافره)
            // پس اینجا free نکنید، وگرنه double-free می‌شه
        }
        free(t->runs);
        t->runs = NULL;
    }

    free(t->text);
    t->text = NULL;
    t->run_count = 0;
}

CDR_Object *cdr_text(
    CDR_Layer *layer,
    const char *text,
    float x,
    float y)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_TEXT);
    if (!obj)
        return NULL;

    CDR_Text *t = &obj->data.text;

    t->text = cdr_strdup(text);
    if (!t->text)
    {
        // اینجا فرض بر اینه که cdr_object_add خودش obj رو مدیریت می‌کنه
        // اگر لازم بود آزادسازی obj رو هم اضافه کن
        return NULL;
    }

    t->x = x;
    t->y = y;
    // t->transform = cdr_transform_identity(); // اگر همچین تابعی دارید

    size_t len = strlen(t->text);

    t->runs = (CDR_Text_Run *)malloc(sizeof(CDR_Text_Run));
    if (!t->runs)
    {
        free(t->text);
        t->text = NULL;
        return NULL;
    }
    t->run_count = 1;

    // run متنش رو مستقل نگه می‌داره یا به t->text اشاره می‌کنه؟
    // پیشنهاد: run->text = t->text (بدون strdup جدا) چون کل متن یکیه
    cdr_text_run_init_default(&t->runs[0], t->text, len);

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