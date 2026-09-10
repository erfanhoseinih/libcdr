
#ifndef CDR_BUILDER_STYLE_H
#define CDR_BUILDER_STYLE_H

#include <stdio.h>
#include <stdint.h>

#include "cdr.h"
#include "context/context.h"

typedef struct
{
    int enabled;
    CDR_Color color;
} CDR_Fill_Style;

typedef struct
{
    int enabled;
    CDR_Color color;
    float width;
} CDR_Outline_Style;

CDR_Fill_Style cdr_get_fill_style(
    CDR_JSON *styles,
    CDR_Context_Color_Setting *color_ctx);

void cdr_builder_style(
    CDR_Object *object,
    CDR_Context_Object *src_obj,
    CDR_Context_Color_Setting *color_ctx,
    CDR_ObjectType obj_type,
    CDR_Context_Filt filt,
    CDR_Context_Otlt otlt,
    CDR_Version version);

int cdr_builder_transform(
    CDR_Object *object,
    CDR_Context_Object *obj,
    float page_w,
    float page_h);

#endif