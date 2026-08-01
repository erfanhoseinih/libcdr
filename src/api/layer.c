
 #include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"
#include "utils.h"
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
