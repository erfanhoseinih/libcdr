#ifndef CDR_LAYER_H
#define CDR_LAYER_H

#include "object.h"

typedef struct CDR_Page CDR_Page;

typedef struct CDR_Layer
{
    char *name;

    int visible;
    int locked;

    size_t object_count;
    CDR_Object *objects;

} CDR_Layer;

CDR_Layer *cdr_layer_add(CDR_Page *page, const char *name);


#endif