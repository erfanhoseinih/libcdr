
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
