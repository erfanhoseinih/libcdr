#ifndef CDR_FILL_H
#define CDR_FILL_H

#include <stddef.h>
#include <stdint.h>

#include "color.h"

typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_Fill_UNIFORM_UNKNOWN = -1,
    CDR_Fill_UNIFORM_COLOR,
    CDR_Fill_UNIFORM_PALETTE,
    CDR_Fill_UNIFORM_SPOT
} CDR_Fill_Uniform_Mode;

typedef struct CDR_Fill_Uniform
{

    CDR_Fill_Uniform_Mode mode;

    CDR_Color color;

    char source[16]; /* e.g. "USER" */
    char id[64];     /* GUID */
    char name[64];   /* spot/named color if available */

} CDR_Fill_Uniform;

/* ---------------- Gradient ---------------- */

typedef enum
{
    CDR_GRAD_KIND_NONE = 0,
    CDR_GRAD_KIND_LINEAR,
    CDR_GRAD_KIND_ELLIPTICAL,
    CDR_GRAD_KIND_CONICAL,
    CDR_GRAD_KIND_RECTANGULAR
} CDR_Gradient_Kind;

typedef enum
{
    CDR_GRAD_SPREAD_PAD = 0,
    CDR_GRAD_SPREAD_MIRROR = 1, /* SVG: reflect */
    CDR_GRAD_SPREAD_REPEAT = 3, /* SVG: repeat  */
    CDR_GRAD_SPREAD_REVERSE = 5 /* no SVG equivalent: reverse stops */
} CDR_Gradient_Spread;

typedef struct
{
    CDR_Color color; /* color.gradient is always NULL here */
    float offset;    /* 0..1 */
} CDR_Gradient_Stop;

typedef struct CDR_Fill_Gradient
{
    CDR_Gradient_Kind kind;
    float angle;    /* degrees */
    float midpoint; /* 0..1, default 0.5 */
    CDR_Gradient_Spread spread;
    size_t count;
    CDR_Gradient_Stop *stops;
} CDR_Fill_Gradient;

typedef enum
{
    CDR_FILL_NONE = 0,
    CDR_FILL_UNIFORM,
    CDR_FILL_GRADIENT,
    CDR_FILL_UNKNOWN
} CDR_Fill_Type;

typedef struct CDR_Fill
{
    CDR_Fill_Type type;

    CDR_Fill_Uniform *uniform;
    CDR_Fill_Gradient *gradient;

    float opacity;

} CDR_Fill;

/* Gradient memory management */

void cdr_fill_clear(CDR_Fill *f);
int cdr_fill_set_uniform_color(CDR_Fill *f, const CDR_Color *color);
int cdr_fill_set_uniform_palette(CDR_Fill *f, const CDR_Color *color,
                                 const char *guid, const char *name);
int cdr_fill_set_gradient(CDR_Fill *f, CDR_Gradient_Kind kind, float angle);
int cdr_fill_gradient_add_stop(CDR_Fill *f, const CDR_Color *color, float offset);
int cdr_fill_copy(CDR_Fill *dst, const CDR_Fill *src);

/* ---- Object ---- */
int cdr_object_set_fill(CDR_Object *obj, const CDR_Fill *fill);
int cdr_object_set_fill_color(CDR_Object *obj, const CDR_Color *color);
const CDR_Fill *cdr_object_get_fill(const CDR_Object *obj);

#endif
