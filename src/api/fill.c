#include <stdlib.h>
#include <string.h>
#include "cdr/object.h"

static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

static void gradient_free(CDR_Fill_Gradient *g)
{
    if (!g) return;
    free(g->stops);
    free(g);
}

void cdr_fill_clear(CDR_Fill *f)
{
    if (!f) return;
    free(f->uniform);
    gradient_free(f->gradient);
    f->uniform = NULL;
    f->gradient = NULL;
    f->type = CDR_FILL_NONE;
}

static int set_uniform(CDR_Fill *f, CDR_Fill_Uniform_Mode mode, const CDR_Color *color,
                       const char *guid, const char *name)
{
    if (!f || !color) return -1;
    CDR_Fill_Uniform *u = calloc(1, sizeof *u);
    if (!u) return -1;
    u->mode = mode;
    u->color = *color;
    if (guid) strncpy(u->id, guid, sizeof u->id - 1);
    if (name) strncpy(u->name, name, sizeof u->name - 1);
    cdr_fill_clear(f);
    f->uniform = u;
    f->type = CDR_FILL_UNIFORM;
    return 0;
}

int cdr_fill_set_uniform_color(CDR_Fill *f, const CDR_Color *color)
{
    return set_uniform(f, CDR_Fill_UNIFORM_COLOR, color, NULL, NULL);
}

int cdr_fill_set_uniform_palette(CDR_Fill *f, const CDR_Color *color,
                                 const char *guid, const char *name)
{
    return set_uniform(f, CDR_Fill_UNIFORM_PALETTE, color, guid, name);
}

int cdr_fill_set_gradient(CDR_Fill *f, CDR_Gradient_Kind kind, float angle)
{
    if (!f) return -1;
    CDR_Fill_Gradient *g = calloc(1, sizeof *g);
    if (!g) return -1;
    g->kind = kind;
    g->angle = angle;
    g->midpoint = 0.5f;
    cdr_fill_clear(f);
    f->gradient = g;
    f->type = CDR_FILL_GRADIENT;
    return 0;
}

int cdr_fill_gradient_add_stop(CDR_Fill *f, const CDR_Color *color, float offset)
{
    if (!f || !color || f->type != CDR_FILL_GRADIENT || !f->gradient) return -1;
    CDR_Fill_Gradient *g = f->gradient;
    CDR_Gradient_Stop *p = realloc(g->stops, (g->count + 1) * sizeof *p);
    if (!p) return -1;
    g->stops = p;
    g->stops[g->count].color = *color;
    g->stops[g->count].offset = clamp01(offset);
    g->count++;
    return 0;
}

int cdr_fill_copy(CDR_Fill *dst, const CDR_Fill *src)
{
    if (!dst || !src) return -1;
    if (dst == src) return 0;

    CDR_Fill tmp = {0};
    tmp.type = src->type;
    tmp.opacity = clamp01(src->opacity);

    if (src->type == CDR_FILL_UNIFORM && src->uniform)
    {
        tmp.uniform = malloc(sizeof *tmp.uniform);
        if (!tmp.uniform) return -1;
        *tmp.uniform = *src->uniform;
    }
    else if (src->type == CDR_FILL_GRADIENT && src->gradient)
    {
        tmp.gradient = malloc(sizeof *tmp.gradient);
        if (!tmp.gradient) return -1;
        *tmp.gradient = *src->gradient;
        tmp.gradient->stops = NULL;
        if (src->gradient->count)
        {
            size_t n = src->gradient->count * sizeof *tmp.gradient->stops;
            tmp.gradient->stops = malloc(n);
            if (!tmp.gradient->stops) { free(tmp.gradient); return -1; }
            memcpy(tmp.gradient->stops, src->gradient->stops, n);
        }
    }
    else
        tmp.type = CDR_FILL_NONE;

    cdr_fill_clear(dst);
    *dst = tmp;
    return 0;
}

int cdr_object_set_fill(CDR_Object *obj, const CDR_Fill *fill)
{
    if (!obj) return -1;
    if (!fill) { cdr_fill_clear(&obj->fill); return 0; }
    return cdr_fill_copy(&obj->fill, fill);
}

int cdr_object_set_fill_color(CDR_Object *obj, const CDR_Color *color)
{
    return obj ? cdr_fill_set_uniform_color(&obj->fill, color) : -1;
}

const CDR_Fill *cdr_object_get_fill(const CDR_Object *obj)
{
    return obj ? &obj->fill : NULL;
}