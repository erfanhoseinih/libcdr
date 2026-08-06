
#ifndef CDR_BUILDER_COMMON_H
#define CDR_BUILDER_COMMON_H

#include <stdio.h>
#include <stdint.h>

#include "cdr.h"
#include "context/context.h"

int cdr_builder_get_bbox(
    const CDR_Context_Object *o, float *x, float *y, float *w, float *h);

CDR_ObjectType cdr_builder_map_shape_type(CDR_Context_Shape_Type shape_type);

#endif